"""Water the centroid rule misses (shared by the bakers).

A strip bakes a water way when its centroid lies in the strip. Two kinds of water slip through:
  - water mapped as a multipolygon RELATION (the Amstel, the IJ, big basins): never a way;
  - a big water WAY whose centroid lies outside every strip (a river reach longer than a strip).
Both are clipped to the strip box and returned as extra water pieces. The caller records the ids
it emitted in its sources file (`waters_emitted`), so a later strip skips what is already baked:
the next strip clips its own part of a relation (relations are not recorded as owned whole).

Usage (after the strip's own water loop):
    extra = strip_waters(osm, STRIP, owned_ids, log=print)
    for w in extra: waters.append(w); source_waters.append(w["id"])
"""
from __future__ import annotations

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from shapely.geometry import LineString, Polygon, box
from shapely.ops import polygonize, unary_union


def is_area(el):
    """Only a closed way (or a relation) outlines water. OSM also maps each canal as an open centre
    line (waterway=canal); closing one into a ring laid false canals over streets and drew railings
    and decks there (tools/audit_fake_waters.py must find none)."""
    if el.get("type") == "relation":
        return True
    g = el.get("geometry") or []
    if len(g) >= 4:
        return abs(g[0]["lat"] - g[-1]["lat"]) < 1e-7 and abs(g[0]["lon"] - g[-1]["lon"]) < 1e-7
    n = el.get("nodes") or []
    return len(n) >= 4 and n[0] == n[-1]


def _is_water(t):
    return t.get("natural") == "water" or bool(t.get("water")) or t.get("waterway") in ("canal", "riverbank", "river")


import glob
import json


def built_strips(strip):
    """Every strip already built (from data/gtams/*_sources.json) plus the Nieuwmarkt base and
    this strip: a water way centred in one of them belongs to that strip (its centroid loop)."""
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    out = [(-320.0, 320.0, -340.0, 360.0), tuple(strip)]  # the base box, this strip
    for f in glob.glob(os.path.join(root, "data", "gtams", "*_sources.json")):
        try:
            st = json.load(open(f)).get("strip")
        except Exception:
            st = None
        if st:
            out.append((st["x0"], st["x1"], st["z0"], st["z1"]))
    return out


def emitted_elsewhere(strip):
    """Water ids that other strips list as baked (whole, or only their slice)."""
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    out = set()
    for f in glob.glob(os.path.join(root, "data", "gtams", "*_sources.json")):
        try:
            d = json.load(open(f))
        except Exception:
            continue
        st = d.get("strip")
        if st and tuple(map(float, (st["x0"], st["x1"], st["z0"], st["z1"]))) != tuple(map(float, strip)):
            out |= set((d.get("osm_way_ids") or {}).get("waters_emitted") or [])
    return out


def owns_mass(cx, cz, xs, zs, strip, allow):
    """Does a strip bake this building? Yes when its centre is in the strip (half-open edges); never when
    the centre is in another built strip; and on an open side of the city (no strip there yet) also when
    it straddles the edge with its centre at most `allow` metres out, so the facade has no gap."""
    inside = lambda b: b[0] <= cx < b[1] and b[2] <= cz < b[3]
    if inside(strip):
        return True
    if any(inside(b) for b in built_strips(strip)):
        return False
    near = strip[0] - allow <= cx < strip[1] + allow and strip[2] - allow <= cz < strip[3] + allow
    return near and max(xs) > strip[0] and min(xs) < strip[1] and max(zs) > strip[2] and min(zs) < strip[3]


def strip_waters(osm, strip, owned_ids, xz, earclip, centroid, log=print):
    """strip: (x0, x1, z0, z1). owned_ids: ids already emitted by this or earlier units.
    xz(lat, lon) -> (x, z); earclip(pts) -> tris; centroid(pts) -> (cx, cz)."""
    x0, x1, z0, z1 = strip
    clipbox = box(x0, z0, x1, z1)
    owners = built_strips(strip)
    rings = []  # (id, pts)
    whole = []  # (id, polygon) not clipped to this strip
    others = [b for b in owners if b != tuple(map(float, strip)) and b != tuple(strip)]
    sliced = emitted_elsewhere(strip) & set(owned_ids)
    for e in osm.get("elements", []):
        t = e.get("tags") or {}
        if not _is_water(t):
            continue
        if e.get("type") == "relation":
            # Faces of the members' noded linework (shapely polygonize), outers minus inners:
            # robust where members branch or a loose end hangs (a plain end-to-end join of the
            # Keizersgracht relation found no ring at all).
            def lines(role_ok):
                out_ = []
                for m in e.get("members", []):
                    g = m.get("geometry") or []
                    if m.get("type") == "way" and len(g) >= 2 and role_ok(m.get("role", "outer")):
                        out_.append(LineString([xz(p["lat"], p["lon"]) for p in g]))
                return out_
            outer_l, inner_l = lines(lambda r: r in ("outer", "")), lines(lambda r: r == "inner")
            if not outer_l:
                continue
            area = unary_union(list(polygonize(unary_union(outer_l))))
            if inner_l:
                area = area.difference(unary_union(list(polygonize(unary_union(inner_l)))))
            polys = [area] if area.geom_type == "Polygon" else [g for g in getattr(area, "geoms", []) if g.geom_type == "Polygon"]
            for k, g in enumerate(polys):
                rings.append((-int(e["id"]) * 100 - k, g))
        elif e.get("type") == "way" and e.get("geometry") and is_area(e) and e["id"] in sliced:
            # Its centre is here, but a strip built earlier baked its own slice and listed the id:
            # this strip, the owner, bakes all the rest.
            pts = [xz(p["lat"], p["lon"]) for p in e["geometry"]]
            cx, cz = centroid(pts) if len(pts) >= 3 else (1e9, 1e9)
            if x0 <= cx < x1 and z0 <= cz < z1:
                g = Polygon(pts).buffer(0).difference(unary_union([box(a0, b0, a1, b1) for a0, a1, b0, b1 in others]))
                for part in [g] if g.geom_type == "Polygon" else [q for q in getattr(g, "geoms", []) if q.geom_type == "Polygon"]:
                    whole.append((e["id"], part))
        elif e.get("type") == "way" and e.get("geometry") and is_area(e) and e["id"] not in owned_ids:
            pts = [xz(p["lat"], p["lon"]) for p in e["geometry"]]
            if len(pts) >= 3:
                cx, cz = centroid(pts)
                # only water no built strip owns: a way centred in a strip is that strip's (its
                # centroid loop); taking it here stole it from its owner (the Lijnbaansgracht)
                if not any(a0 <= cx < a1 and b0 <= cz < b1 for a0, a1, b0, b1 in owners):
                    rings.append((e["id"], pts))
    out = []
    for rid, pts, clip in [(i, p, True) for i, p in rings] + [(i, p, False) for i, p in whole]:
        # a relation (negative pseudo id) is clipped by every strip it crosses: an earlier strip
        # recording its own slice must not hide the rest of the river (the Amstel past C-13)
        if (clip and rid > 0 and rid in owned_ids) or (not hasattr(pts, 'geom_type') and len(pts) < 3):
            continue
        try:
            poly = pts if hasattr(pts, "geom_type") else Polygon(pts).buffer(0)
        except Exception:
            continue
        piece = poly.intersection(clipbox) if clip else poly
        if piece.is_empty or piece.area < 8:
            continue
        geoms = [piece] if piece.geom_type == "Polygon" else [g for g in getattr(piece, "geoms", []) if g.geom_type == "Polygon"]
        for g in geoms:
            ring = [(float(x), float(z)) for x, z in list(g.exterior.coords)[:-1]]
            if len(ring) < 3 or g.area < 8:
                continue
            tris = earclip(ring)
            if tris:
                out.append({"id": rid, "pts": ring, "tris": tris})
    if out:
        log(f"  strip waters: {len(out)} clipped pieces of relations / big waters ({sum(1 for _ in out)} rings)")
    return out
