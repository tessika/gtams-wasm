#!/usr/bin/env python3
"""Bake GTAMS work unit C-06a: Amsterdam Centraal silhouette masses.

This pass replaces the C-03 monolith (C03_MASS_0, OSM way 57856845 extruded flat
to 40 m) with three straight-extrusion masses that read as the station at game
scale: the facade block along Stationsplein, the clock tower (Kuip) as its own
tall mass, and the train shed roof behind the facade. Facade detail, kit props
and forecourt ways are later blocks and build on these masses.

The C-03 emission is edited to skip the monolith (see bake_gtams_c03.py) so the
station does not double-block. The C-06 facade+shed footprints tile the same ring
the monolith used, so gtamsOpenGround still finds open ground around the station
doors and the arrival circles stay walkable.

Style notes (Wikipedia "Amsterdam Centraal station" + the OSM ring of way 57856845):
  - Cuypers 1889, Gothic/Renaissance revival; hall ~30 m and tower ~85 m real,
    kept here at 22 / 60 m so the Kuip stays the tallest thing on the waterfront.
  - Symmetrical facade with a central passage; the ring's front edge recesses
    survive the split, so the extrusion keeps that rhythm readable.
  - Cast-iron barrel shed over the platforms, span ~40-45 m; one low 28 m mass
    behind the facade reads as the shed rising just above it.
  - Later detail palette: grey-blue slate shed, brick/brownstone facade, dark
    green belfry. This block emits plain extrusions only.

Geometry method:
  - The facade is the long front edge of the ring (the chord between the two
    front corners, idx 21 and 174), walking Stationsplein. The station sits
    rotated ~33 deg to the map axes, so the split follows that chord, not the
    map z bands. Two half-plane clips parallel to the chord cut a facade strip
    at the city end and the shed behind it, overlapping by SHED_FROM metres so
    the union tiles the old monolith footprint with no seam and no gap. No
    vertex moves unless an edge crosses a cut, so the front edge keeps its
    recesses (gtamsOpenGround is unaffected).
  - The Kuip is a square over the middle third of the front edge, standing a
    few metres proud of it like the real tower.

Output: src/gtams/c06_data.inc  (provenance: data/gtams/c06_sources.json)
"""
from __future__ import annotations

import json
import math
import os
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import bake_gtams_a01 as A01  # noqa: E402  (projection + earclip + ring helpers)

OUT = os.path.join(ROOT, "src", "gtams", "c06_data.inc")
SOURCES = os.path.join(ROOT, "data", "gtams", "c06_sources.json")
C03_OSM = os.path.join(ROOT, "data", "gtams", "c03_osm.json")

CENTRAAL_WAY = 57856845

# Facade line: the chord between the two front corners of the cleaned ring
# (verified against the c03 cache): idx 21 (147.2, -536.3) north-east corner,
# idx 174 (-133.3, -732.0) south-west corner. The front edge between them walks
# Stationsplein; the half-plane clips below keep that exact edge, recesses and
# all.
FACADE_A = 21
FACADE_B = 174
FACADE_DEPTH = 42.0  # facade block reaches this far behind the facade line
SHED_FROM = 38.0     # shed starts 4 m before the facade ends: overlap, never a gap
TOWER_HALF = 9.0     # Kuip footprint half-size, metres (18 x 18 m)
TOWER_PROUD = 3.0    # the Kuip front face stands this far proud of the front edge
TOWER_H = 60.0       # real tower ~85 m; game scale keeps it readable, not to scale
FACADE_H = 22.0      # within the 20-25 m band: below the shed crown and the Kuip
SHED_H = 28.0        # low barrel reading, ~30 m band

# Zone box the kit gates on; the station sits well inside the C-03 strip.
ZONE = (-180.0, 210.0, -895.0, -495.0)


def centroid(pts):
    return (sum(p[0] for p in pts) / len(pts), sum(p[1] for p in pts) / len(pts))


def fmt_pts(name: str, pts) -> str:
    body = ",\n".join(f"    {{{x:.3f}f, {z:.3f}f}}" for x, z in pts)
    return f"static const vec2 {name}[] = {{\n{body}\n}};\nstatic const int {name}_N = {len(pts)};\n"


def fmt_tris(name: str, tris) -> str:
    body = ",\n".join(f"    {{{a}, {b}, {c}}}" for a, b, c in tris)
    return f"static const int {name}[][3] = {{\n{body}\n}};\nstatic const int {name}_N = {len(tris)};\n"


def clip_half(pts, a, b, nx, nz, limit, keep_less):
    """Sutherland-Hodgman clip of a ring against the half-plane
    n.(p - a) <= limit (keep_less) or >= limit. Front-edge vertices are never
    moved unless an edge actually crosses the line, so the Stationsplein edge
    and its recesses survive the split exactly."""
    out = []
    n = len(pts)
    for i in range(n):
        p, q = pts[i], pts[(i + 1) % n]
        sp = nx * (p[0] - a[0]) + nz * (p[1] - a[1]) - limit
        sq = nx * (q[0] - a[0]) + nz * (q[1] - a[1]) - limit
        pin = sp <= 0 if keep_less else sp >= 0
        qin = sq <= 0 if keep_less else sq >= 0
        if pin:
            out.append(p)
        if pin != qin:
            t = sp / (sp - sq)
            out.append((p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t))
    dedup = []
    for p in out:
        if not dedup or math.hypot(p[0] - dedup[-1][0], p[1] - dedup[-1][1]) > 0.05:
            dedup.append(p)
    if len(dedup) > 1 and math.hypot(dedup[0][0] - dedup[-1][0], dedup[0][1] - dedup[-1][1]) < 0.05:
        dedup.pop()
    return dedup


def square_on(a, b, t, half, nx, nz, s):
    """Square footprint centred on the facade line at parameter t, axis-aligned
    to it, shifted s metres along the inward normal (negative = proud of the
    front edge, toward Stationsplein). The Kuip stands over the central
    passage, its face near the front edge like the real tower."""
    dx, dz = b[0] - a[0], b[1] - a[1]
    L = math.hypot(dx, dz)
    tx, tz = dx / L, dz / L
    cx, cz = a[0] + dx * t + nx * s, a[1] + dz * t + nz * s
    ring = []
    for lx, lz in ((-half, -half), (half, -half), (half, half), (-half, half)):
        ring.append((cx + lx * tx + lz * nx, cz + lx * tz + lz * nz))
    return ring


def main() -> None:
    osm = json.load(open(C03_OSM))
    way = next((e for e in osm["elements"] if e.get("type") == "way" and e["id"] == CENTRAAL_WAY), None)
    if way is None:
        raise SystemExit(f"Amsterdam Centraal way {CENTRAAL_WAY} missing from c03_osm.json")
    ring = A01.clean(A01.ring_from_way(way))
    if len(ring) < 3:
        raise SystemExit("Centraal ring degenerate")

    a, b = ring[FACADE_A], ring[FACADE_B]
    dx, dz = b[0] - a[0], b[1] - a[1]
    L = math.hypot(dx, dz)
    if L < 50:
        raise SystemExit("facade chord degenerate")
    # inward normal: points to the side of the ring bulk (platforms / shed).
    # A single probe point is too weak near the facade bend (both sides are
    # inside there), so anchor on the ring centroid: it is always on the
    # interior side of the facade chord.
    nx, nz = dz / L, -dx / L
    cx0 = sum(p[0] for p in ring) / len(ring)
    cz0 = sum(p[1] for p in ring) / len(ring)
    if nx * (cx0 - a[0]) + nz * (cz0 - a[1]) < 0:
        nx, nz = -nx, -nz

    # Facade block: the ring clipped to the strip in front of the shed line.
    # Keeps the whole Stationsplein edge, including the central-passage recess.
    facade_ring = clip_half(ring, a, b, nx, nz, FACADE_DEPTH, keep_less=True)
    # Train shed: the ring bulk behind, overlapping the facade strip by 4 m so
    # the union tiles the old monolith footprint with no seam and no gap.
    shed_pts = clip_half(ring, a, b, nx, nz, SHED_FROM, keep_less=False)
    # Clock tower: own mass over the middle of the facade. The chord cuts across
    # the facade bend, so anchor on the most plaza-side front vertex of the
    # middle third and let the square stand TOWER_PROUD metres in front of it.
    best, edge_s = None, 0.0
    for p in ring:
        u = (p[0] - a[0]) * dx / L + (p[1] - a[1]) * dz / L
        if 0.35 * L <= u <= 0.65 * L:
            sv = nx * (p[0] - a[0]) + nz * (p[1] - a[1])
            if best is None or sv < edge_s:
                best, edge_s = p, sv
    tower = square_on(a, b, 0.5, TOWER_HALF, nx, nz, edge_s + TOWER_HALF - TOWER_PROUD)

    tris_f = A01.earclip(facade_ring)
    tris_s = A01.earclip(shed_pts)
    tris_t = A01.earclip(tower)
    if not tris_f or not tris_s or not tris_t:
        raise SystemExit("earclip failed on a C-06 mass")

    masses = [
        {"name": "FACADE", "pts": facade_ring, "tris": tris_f, "h": FACADE_H},
        {"name": "TOWER", "pts": tower, "tris": tris_t, "h": TOWER_H},
        {"name": "SHED", "pts": shed_pts, "tris": tris_s, "h": SHED_H},
    ]

    with open(OUT, "w") as f:
        f.write("// Generated by tools/bake_gtams_c06.py. Do not edit by hand.\n")
        f.write("// C-06a: Amsterdam Centraal silhouette masses — facade block, clock tower, train shed.\n")
        f.write("// Straight extrusions only; the facade detail kit is a later block. Supersedes C03_MASS_0.\n")
        f.write(f"static const float C06_X0 = {ZONE[0]:.1f}f, C06_X1 = {ZONE[1]:.1f}f;\n")
        f.write(f"static const float C06_Z0 = {ZONE[2]:.1f}f, C06_Z1 = {ZONE[3]:.1f}f;\n\n")
        f.write(f"static const float C06_FACADE_H = {FACADE_H:.2f}f;\n")
        f.write(f"static const float C06_TOWER_H = {TOWER_H:.2f}f;\n")
        f.write(f"static const float C06_SHED_H = {SHED_H:.2f}f;\n\n")
        for i, m in enumerate(masses):
            f.write(fmt_pts(f"C06_MASS_{i}", m["pts"]) + "\n")
            f.write(fmt_tris(f"C06_MASS_{i}_TRI", m["tris"]) + "\n")
        f.write("static const GtamsMass C06_MASSES[] = {\n")
        for i, m in enumerate(masses):
            cxm, czm = centroid(m["pts"])
            f.write(
                f"    {{C06_MASS_{i}, C06_MASS_{i}_N, C06_MASS_{i}_TRI, C06_MASS_{i}_TRI_N, "
                f"{m['h']:.2f}f, {cxm:.3f}f, {czm:.3f}f, {i * 31 + 7}}},\n"
            )
        f.write("};\n")
        f.write(f"static const int C06_MASSES_N = {len(masses)};\n")

    sources = {
        "unit": "C-06a",
        "part": 6,
        "origin": {"lat": A01.LAT0, "lon": A01.LON0, "note": "De Waag OSM centroid, unchanged"},
        "supersedes": {"c03_mass": "C03_MASS_0", "osm_way": CENTRAAL_WAY},
        "heights_m": {"facade": FACADE_H, "tower": TOWER_H, "shed": SHED_H},
        "osm_way_ids": {"masses_from": [CENTRAAL_WAY]},
        "notes": [
            "Silhouette-only pass: three straight extrusions replacing the C-03 monolith.",
            "C-03 emission edited to skip way 57856845 so the station does not double-block.",
            "Facade+shed footprints tile the old monolith ring, so gtamsOpenGround reachability is unchanged.",
        ],
    }
    with open(SOURCES, "w") as f:
        json.dump(sources, f, indent=2)
        f.write("\n")

    print(f"wrote {OUT}")
    for m in masses:
        xs = [p[0] for p in m["pts"]]
        zs = [p[1] for p in m["pts"]]
        cxm, czm = centroid(m["pts"])
        print(f"  {m['name']:6s} h={m['h']:.1f} verts={len(m['pts'])} tris={len(m['tris'])} "
              f"x[{min(xs):.1f},{max(xs):.1f}] z[{min(zs):.1f},{max(zs):.1f}] centroid=({cxm:.1f},{czm:.1f})")


if __name__ == "__main__":
    main()