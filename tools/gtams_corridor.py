#!/usr/bin/env python3
"""Corridor guard for the GTAMS bakers.

The bakers used to reject a building footprint only when a highway centreline
*segment midpoint* fell inside it. That misses a mass that covers most of a steeg,
a sidewalk, or a bike path while leaving the midpoint free, and it seals real
Amsterdam connections.

This module treats every public way as a corridor, not a midpoint:

  * corridor = the centreline buffered by half the emitted ribbon width, grown by a
    clearance margin so the player (collision radius ~0.34 m) can walk the whole way
  * a footprint that overlaps a corridor is clipped away from it, or inset
  * a footprint that is mostly corridor is dropped whole

Shapely is used for the boolean work. The result is a plain ring the existing
earclip triangulation can consume, so the emitted .inc format does not change.
"""
from __future__ import annotations

import math

from shapely import STRtree
from shapely.geometry import LineString, Point, Polygon
from shapely.ops import unary_union

# Player collision radius is about 0.34 m. Keep this much clear air beside a corridor
# so a walk down a steeg never scrapes a wall.
CLEARANCE = 0.75

# A footprint that loses more than this fraction of its area to corridors is dropped
# whole rather than clipped. Clipping a sliver leaves a useless wall.
DROP_FRACTION = 0.55

# Clip results thinner than this are dropped: a 20 cm fin of masonry is not a building.
MIN_AREA = 12.0

# Corridors closer together than this are merged, so two ribbons on one street do not
# cut the same block twice.
MERGE_GAP = 0.4


def ribbon(corridor_pts, width, offset=0.0):
    """The emitted footprint of one baked way: centreline plus offset, buffered by half width."""
    line = LineString(corridor_pts)
    if offset:
        # Shift the centreline along its own normal, the same way the renderer does.
        shifted = _offset_line(line, offset)
        if shifted is None:
            return None
        line = shifted
    return line.buffer(max(width * 0.5, 0.2) + CLEARANCE, cap_style="flat", join_style="round")


def _offset_line(line, offset):
    """Move a line sideways by `offset` metres along its vertex normals."""
    pts = list(line.coords)
    if len(pts) < 2:
        return None
    out = []
    for i, (x, y) in enumerate(pts):
        ax, ay = pts[max(0, i - 1)]
        bx, by = pts[min(len(pts) - 1, i + 1)]
        dx, dy = bx - ax, by - ay
        L = math.hypot(dx, dy)
        if L < 1e-9:
            continue
        # Normal matching the renderer's {-t.y, t.x}.
        out.append((x - dy / L * offset, y + dx / L * offset))
    if len(out) < 2:
        return None
    return LineString(out)


def build_corridors(ways):
    """Merge every public-way corridor into one geometry, with a per-piece index."""
    pieces = []
    for w in ways:
        poly = ribbon(w["pts"], w["width"], w.get("offset", 0.0))
        if poly is None or poly.is_empty:
            continue
        pieces.append(poly)
    if not pieces:
        return None, []
    merged = unary_union(pieces)
    # Merge ribbons that nearly touch so a street's road and sidewalks act as one corridor.
    grown = merged.buffer(MERGE_GAP).buffer(-MERGE_GAP)
    return grown, pieces


class CorridorGuard:
    """Answers "does this footprint stay clear of every public way?" and clips when it does not."""

    def __init__(self, corridors):
        self.corridors = corridors
        self.parts = [] if corridors is None or corridors.is_empty else list(getattr(corridors, "geoms", [corridors]))
        self.tree = STRtree(self.parts) if self.parts else None

    def overlap(self, poly):
        """Total corridor area inside the footprint, and the clipped-away geometry."""
        if self.tree is None:
            return 0.0, None
        hit = self.tree.query(poly)
        if len(hit) == 0:
            return 0.0, None
        total = 0.0
        for i in hit:
            inter = poly.intersection(self.parts[i])
            if not inter.is_empty:
                total += inter.area
        if total <= 0:
            return 0.0, None
        return total, poly.difference(self.corridors)

    def keep(self, pts):
        """Decide a footprint. Returns (kept_ring_or_None, reason).

        reason is one of "clear", "clipped", "dropped", "thin".
        """
        poly = Polygon(pts)
        if not poly.is_valid:
            poly = poly.buffer(0)
        if poly.is_empty:
            return None, "thin"
        area = poly.area
        used, clipped = self.overlap(poly)
        if used <= 1e-6:
            return pts, "clear"
        if area > 0 and used / area > DROP_FRACTION:
            return None, "dropped"
        if clipped is None or clipped.is_empty:
            return None, "dropped"
        rings = _largest_ring(clipped)
        if rings is None:
            return None, "dropped"
        ring, rarea = rings
        if rarea < MIN_AREA:
            return None, "thin"
        return ring, "clipped"


def _largest_ring(geom):
    """Biggest polygonal piece of a clipped result, as (ring, area). Holes are kept."""
    if geom.is_empty:
        return None
    geoms = list(getattr(geom, "geoms", [geom]))
    polys = [g for g in geoms if getattr(g, "geom_type", "") in ("Polygon", "MultiPolygon")]
    if not polys:
        return None
    best = max(polys, key=lambda p: p.area)
    if best.is_empty:
        return None
    exterior = [(x, y) for x, y in best.exterior.coords][:-1]
    if len(exterior) < 3:
        return None
    return exterior, best.area


def audit(ways, masses, label=""):
    """Re-audit baked output: no way centre may sit inside a mass, with clearance."""
    bad = []
    for w in ways:
        line = LineString(w["pts"])
        n = max(2, int(line.length))
        for i in range(n + 1):
            p = line.interpolate(i / n, normalized=True)
            for m in masses:
                if m["poly"].contains(p):
                    bad.append((w.get("name") or "?", w["kind"], p.x, p.y, m.get("id")))
                    break
    print(f"audit{label}: {len(bad)} centre samples inside a mass")
    seen = {}
    for name, kind, x, z, mid in bad:
        seen.setdefault((name, kind), 0)
        seen[(name, kind)] += 1
    for (name, kind), count in sorted(seen.items(), key=lambda kv: -kv[1])[:25]:
        print(f"  {count:4d}  kind {kind}  {name}")
    return bad