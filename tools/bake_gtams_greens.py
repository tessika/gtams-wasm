#!/usr/bin/env python3
"""Bake GTAMS green spaces (G-01): every park, garden, grass and playground polygon
OSM records inside the live map bounds gets a surface the engine draws.

The gap audit found 32 green polygons in the live map and zero rendered. This pass
fixes that without touching building masses:

  - parks / gardens / grass  -> M_GRASS cap at y = 0.035
  - playgrounds              -> sand cap, trees around the rim, a slide mound with
                                collision, benches and racks inside
  - sports pitches           -> playing-surface cap by OSM surface tag:
                                asphalt -> court tone, paving_stones -> gravel,
                                grass/no surface -> a lighter mown green
  - basketball pitch         -> painted key markings baked in as white quads

Everything is a flat cap above the ground plane; no roads are blocked, no collision
is added except the slide mound. Trees, benches and racks are placed by the kit with
the deterministic Rng so rebuilds do not jitter.

Sources:
  - data/gtams/greens_osm.json (Overpass: leisure/landuse/natural in live bounds)
  - data/gtams/live_map_osm.json (leisure=pitch polygons, same bounds)
  - Waag origin and projection identical to tools/bake_gtams_a01.py

Output: src/gtams/greens_data.inc
"""
from __future__ import annotations

import json
import math
import os
import re
from importlib.machinery import SourceFileLoader

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
OUT = os.path.join(ROOT, "src", "gtams", "greens_data.inc")
GREENS = os.path.join(ROOT, "data", "gtams", "greens_osm.json")
LIVE = os.path.join(ROOT, "data", "gtams", "live_map_osm.json")
# The map grew past the original greens extract (C-11..C-31): a second extract for the whole live
# map, merged by OSM id after the first, so greens already baked keep their exact geometry.
GREENS_EXT = os.path.join(ROOT, "data", "gtams", "greens_ext_osm.json")
GREENS_MORE = os.path.join(ROOT, "data", "gtams", "greens_more_osm.json")  # woods, shrubbery, cemeteries, flower beds, meadows (and car parks: bake_gtams_lots.py)
GREENS_EXT_BBOX = (52.35762, 4.83050, 52.39100, 4.90501)  # south, west, north, east: the whole route to Station Sloterdijk (docs/briefs/ROUTE.md); delete the extract when this grows


def fetch_ext():
    if os.path.exists(GREENS_EXT):
        return json.load(open(GREENS_EXT))
    s_, w_, n_, e_ = GREENS_EXT_BBOX
    q = f"""[out:json][timeout:120];
(
  way["leisure"~"^(park|garden|playground|pitch|recreation_ground)$"]({s_},{w_},{n_},{e_});
  way["landuse"~"^(grass|recreation_ground)$"]({s_},{w_},{n_},{e_});
  way["natural"="grass"]({s_},{w_},{n_},{e_});
  relation["leisure"~"^(park|garden|recreation_ground)$"]({s_},{w_},{n_},{e_});
);
out geom;
"""
    A01.fetch("https://overpass-api.de/api/interpreter", GREENS_EXT, q.encode())
    return json.load(open(GREENS_EXT))


def relations_as_ways(osm):
    """Park multipolygons (the Vondelpark) as one way-like ring per outer ring."""
    import sys as _s
    _s.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from gtams_relations import _join
    out = []
    for e in osm.get("elements", []):
        if e.get("type") != "relation":
            continue
        t = e.get("tags") or {}
        outers = [m.get("geometry") or [] for m in e.get("members", []) if m.get("type") == "way" and m.get("role", "outer") in ("outer", "")]
        for k, ring_ in enumerate(_join(outers)):
            out.append({"type": "way", "id": -int(e["id"]) * 10 - k, "tags": {kk: v for kk, v in t.items() if kk != "type"}, "geometry": ring_})
    return out
A01 = SourceFileLoader("bake_gtams_a01", os.path.join(ROOT, "tools", "bake_gtams_a01.py")).load_module()

LAT0 = 52.37273788629033
LON0 = 4.900350012096773
MLAT = 111132.92 - 559.82 * math.cos(2 * math.radians(LAT0))
MLON = 111412.84 * math.cos(math.radians(LAT0)) - 93.5 * math.cos(3 * math.radians(LAT0))

MAP_X0, MAP_X1, MAP_Z0, MAP_Z1 = -6080.0, 320.0, -1400.0, 1680.0  # the live map (src/gtams.cpp MAP_*)
OLD_MAP_X0 = -1640.0  # the map's west edge before C-33; greens east of it are kept as they were
import sys as _sys
_sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gtams_waters import built_strips as _built
BUILT = _built((-2440.0, -1640.0, 1200.0, 1680.0))


def xz(lat, lon):
    return ((lon - LON0) * MLON, -(lat - LAT0) * MLAT)


def ring(e):
    pts = [xz(p["lat"], p["lon"]) for p in e["geometry"]]
    pts = A01.clean(pts)
    if pts and math.dist(pts[0], pts[-1]) < 0.3:
        pts.pop()
    return pts


def centroid(pts):
    return sum(p[0] for p in pts) / len(pts), sum(p[1] for p in pts) / len(pts)


def bbox(pts):
    xs = [p[0] for p in pts]
    zs = [p[1] for p in pts]
    return min(xs), min(zs), max(xs), max(zs)


def bbox_overlap(a, b, pad=0.0):
    return not (a[2] + pad < b[0] or b[2] + pad < a[0] or a[3] + pad < b[1] or b[3] + pad < a[1])


def load_mass_rings():
    """Every baked building mass ring, so greens that sit fully inside a building
    footprint (inner gardens already implied by walls) stay out."""
    rings = []
    src_dir = os.path.join(ROOT, "src", "gtams")
    for fn in sorted(os.listdir(src_dir)):
        if not fn.endswith("_data.inc"):
            continue
        src = open(os.path.join(src_dir, fn), encoding="utf-8").read()
        for m in re.finditer(r"static const vec2 (\w*MASS\w*)\[\] = \{(.*?)\};", src, re.S):
            pts = [(float(a), float(b)) for a, b in re.findall(r"\{(-?[\d.]+)f?,\s*(-?[\d.]+)f?\}", m.group(2))]
            if len(pts) >= 3:
                rings.append((fn, m.group(1), pts, bbox(pts)))
    return rings


def ponds_out(greens):
    """A lawn is one flat cap: drawn over a pond it hid the water (every pond of the Vondelpark). The water of
    the map is cut out of any green it reaches into."""
    from shapely.geometry import Polygon
    from shapely.ops import unary_union
    from shapely.strtree import STRtree
    from gtams_waters import _simple, baked_waters
    W = baked_waters()
    T, out = STRtree(W), []
    for g in greens:
        P = Polygon(g["pts"]).buffer(0)
        wet = [W[i] for i in map(int, T.query(P))]
        wet = unary_union([w for w in wet if w.intersects(P)]) if wet else Polygon()
        if g["kind"] in (2, 3) or P.intersection(wet).area < 12:
            out.append(g)
            continue
        for q in _simple(P.difference(wet).buffer(-.05).buffer(.05).simplify(.05)):
            pts = [(float(a), float(b)) for a, b in list(q.exterior.coords)[:-1]]
            if q.area < 6 or len(pts) < 3:
                continue
            if A01.area(pts) < 0:
                pts.reverse()
            tris = A01.earclip(pts)
            if tris:
                c = q.representative_point()
                out.append({**g, "pts": pts, "tris": tris, "cx": c.x, "cz": c.y, "area": q.area})
    return out


FENCED = {"Vondelpark"}  # parks inside an iron fence, open only where a street or path goes in


def park_fences(ext):
    """The fence of each FENCED park: its outline, less every way through it (plus elbow room), water, houses and
    land that is not built yet. Piers stand where a way wide enough for a carriage passes. Returns
    ([segments a, b], [pier points])."""
    from shapely.geometry import LineString, Point, Polygon, box
    from shapely.ops import linemerge, unary_union
    from shapely.strtree import STRtree
    from gtams_waters import baked_waters
    ways, houses = [], []
    for fn in sorted(os.listdir(os.path.join(ROOT, "src", "gtams"))):
        if not re.fullmatch(r"(c\d\d|base)_data\.inc", fn):
            continue
        src = open(os.path.join(ROOT, "src", "gtams", fn), encoding="utf-8").read()
        P = {m.group(1): [(float(a), float(b)) for a, b in re.findall(r"\{(-?[\d.]+)f?,\s*(-?[\d.]+)f?\}", m.group(2))]
             for m in re.finditer(r"static const vec2 (\w*WAY_\d+)\[\] = \{(.*?)\};", src, re.S)}
        for m in re.finditer(r"\{(\w*WAY_\d+), \w+, ([\d.]+)f, (-?[\d.]+)f, (\d+), ", src):
            if len(P.get(m.group(1), [])) > 1 and abs(float(m.group(3))) < .01:
                ways.append((LineString(P[m.group(1)]), float(m.group(2))))
    houses = [Polygon(r[2]).buffer(.8) for r in load_mass_rings() if r[0][:1] == "c"]
    live = unary_union([box(b[0], b[2], b[1], b[3]) for b in BUILT])
    WT, HT, waters = STRtree([w[0] for w in ways]), STRtree(houses), baked_waters()
    segs, piers = [], []
    for e in relations_as_ways(ext):
        if (e.get("tags") or {}).get("name") not in FENCED:
            continue
        ring_ = Polygon(ring(e)).buffer(-.6).exterior
        near = [ways[i] for i in map(int, WT.query(ring_.buffer(8)))]
        # a way that goes through the line opens it; one that only runs alongside moves nothing
        cross = [(w, r, ring_.intersection(w)) for w, r in near if ring_.intersects(w)]
        openings = []
        for w, r, hit in cross:
            for h in getattr(hit, "geoms", [hit]):
                c = h.representative_point()
                openings.append((c, r, c.buffer(r / 2 + 1.0)))
        cut = [o[2] for o in openings] + [w.buffer(.4) for w in waters if w.intersects(ring_)]
        cut += [w.buffer(r / 2 + .1, cap_style=2) for w, r in near]  # a path brushing along it
        cut += [houses[i] for i in map(int, HT.query(ring_))]
        left = ring_.intersection(live).difference(unary_union(cut))
        left = linemerge(left) if left.geom_type != "LineString" else left
        for l in getattr(left, "geoms", [left]):
            l = l.simplify(.15)
            if l.length < 2:
                continue
            q = list(l.coords)
            segs += [(a, b) for a, b in zip(q, q[1:]) if math.dist(a, b) > .3]
            for end in (q[0], q[-1]):
                if any(r >= 3 and Point(end).distance(c) < r / 2 + 2.2 for c, r, _ in openings) and all(math.dist(end, o) > 1.2 for o in piers):
                    piers.append(end)
        total = sum(math.dist(*x) for x in segs)
        print(f"  fence {e['tags']['name']}: {total:.0f} m of {ring_.intersection(live).length:.0f} m, {len(openings)} ways through, {len(piers)} piers")
    return segs, piers


def main():
    greens = json.load(open(GREENS))
    known = {e["id"] for e in greens["elements"]}
    OLD = (-560.0, 320.0, -800.0, 360.0)  # the original extract's bounds: what lies there stays as baked

    def beyond_old(e):
        pts = ring(e)
        if len(pts) < 3:
            return False
        cx, cz = centroid(pts)
        return not (OLD[0] <= cx <= OLD[1] and OLD[2] <= cz <= OLD[3])

    ext = fetch_ext()
    ext_ways = [e for e in ext["elements"] if e.get("type") == "way"] + relations_as_ways(ext)
    greens["elements"] += [e for e in ext_ways if e["id"] not in known and beyond_old(e)]
    live = json.load(open(LIVE))
    mass_rings = load_mass_rings()

    # kind -> surface id used by the kit. 0 grass, 1 sand (playground),
    # 2 court (asphalt pitch), 3 gravel (paving pitch), 4 pitch grass.
    out = []
    skipped = []
    seen = set()
    ux0 = ux1 = uz0 = uz1 = 0.0

    def consider(e, kind, surface, name):
        pts = ring(e)
        if len(pts) < 3:
            skipped.append((e["id"], "thin", name))
            return
        area = abs(A01.area(pts))
        if area < 4.0:
            skipped.append((e["id"], "tiny", f"{name} {area:.1f}m2"))
            return
        cx, cz = centroid(pts)
        bb = bbox(pts)
        # kept when it reaches into the live map at all: a big park (the Vondelpark) has its
        # middle far outside and its east end inside; tiles draw only what lies in them
        if bb[2] < MAP_X0 or bb[0] > MAP_X1 or bb[3] < MAP_Z0 or bb[1] > MAP_Z1:
            skipped.append((e["id"], "outside", name))
            return
        # Wholly west of the old map edge (x < -1640) the map grows strip by strip: a green there is kept
        # only where it reaches a built strip, so no lawn lies out on empty land ahead of its streets.
        if bb[2] < OLD_MAP_X0 and not any(bb[2] >= st[0] and bb[0] <= st[1] and bb[3] >= st[2] and bb[1] <= st[3] for st in BUILT):
            skipped.append((e["id"], "unbuilt", name))
            return
        # A green fully inside a baked building footprint is a courtyard the
        # mass already covers; leave it out. Overlapping (partly outside) stays.
        under = any(
            bbox_overlap(bb, mr[3], -0.5) and all(A01.point_in(p, mr[2]) for p in pts)
            for mr in mass_rings
        )
        if under:
            skipped.append((e["id"], "under-mass", name))
            return
        key = (round(cx, 1), round(cz, 1), kind)
        if key in seen:
            skipped.append((e["id"], "dup", name))
            return
        seen.add(key)
        tris = A01.earclip(pts)
        if len(tris) < 1:
            skipped.append((e["id"], "earclip", name))
            return
        # Normalise winding: CCW (+) so the cap triangles face up like GTAMS_SQUARE.
        if A01.area(pts) < 0:
            pts = list(reversed(pts))
            n = len(pts)
            tris = [(n - 1 - a, n - 1 - c, n - 1 - b) for a, b, c in tris]
        out.append({"id": e["id"], "pts": pts, "tris": tris, "cx": cx, "cz": cz, "area": area, "kind": surface, "name": name})

    for e in greens["elements"]:
        if e.get("type") != "way":
            continue
        t = e.get("tags") or {}
        kind = t.get("leisure") or t.get("landuse") or t.get("natural")
        name = (t.get("name") or "").replace('"', "'")
        if kind in ("park", "garden", "grass"):
            consider(e, kind, 0, name or kind)
        elif kind == "playground":
            consider(e, "playground", 1, name or "playground")
        elif kind in ("recreation_ground", "pitch"):
            consider(e, kind, 4, name or kind)
        # residential/retail/commercial landuse are block fills, not greenery.

    # Woods (5) and cemeteries (6), and the grass nobody had asked for: each less the greens that lie there already.
    from shapely.geometry import Polygon as _P, box as _box
    from shapely.strtree import STRtree as _T
    from gtams_waters import _simple
    more = json.load(open(GREENS_MORE))
    have = [_P(g["pts"]).buffer(0) for g in out] + [_box(-130, -130, 130, 130)]
    for order in (("cemetery", "grave_yard"), ("forest", "wood", "scrub", "shrubbery"), ("flowerbed", "grassland", "meadow", "village_green", "greenfield", "dog_park", "allotments")):
        for e in [e for e in more["elements"] if e.get("type") == "way"] + relations_as_ways(more):
            t = e.get("tags") or {}
            kind = t.get("landuse") or t.get("natural") or t.get("leisure") or t.get("amenity")
            if kind not in order or len(e.get("geometry") or []) < 4 or t.get("indoor") == "yes" or str(t.get("layer", "0")).startswith("-"):
                continue
            q = _P(ring(e)).buffer(0)
            if q.bounds[2] < MAP_X0 or q.bounds[0] > MAP_X1 or q.bounds[3] < MAP_Z0 or q.bounds[1] > MAP_Z1:
                continue
            tree = _T(have)
            for i in tree.query(q):
                q = q.difference(have[i])
            for part in _simple(q.buffer(-.15).buffer(.15).simplify(.1)) if q.area > 6 else []:
                if part.area < 6:
                    continue
                n0 = len(out)
                pts = [(float(a), float(b)) for a, b in list(part.exterior.coords)[:-1]]
                consider({"id": e["id"], "geometry": [{"lat": LAT0 - b / MLAT, "lon": LON0 + a / MLON} for a, b in pts]}, kind, {"cemetery": 6, "forest": 5}.get(order[0], 0), (t.get("name") or kind).replace('"', "'"))
                if len(out) > n0:
                    have.append(part)

    for e in live["elements"]:
        if e.get("type") != "way":
            continue
        t = e.get("tags") or {}
        if t.get("leisure") != "pitch":
            continue
        surf = t.get("surface")
        surface = 2 if surf == "asphalt" else 3 if surf in ("paving_stones", "artificial_turf") else 4
        consider(e, "pitch", surface, (t.get("sport") or "pitch") + (" " + surf if surf else ""))

    out = ponds_out(out)
    fences, gates = park_fences(ext)
    out.sort(key=lambda g: (g["cz"], g["cx"]))

    ux0 = min(bbox(g["pts"])[0] for g in out)
    uz0 = min(bbox(g["pts"])[1] for g in out)
    ux1 = max(bbox(g["pts"])[2] for g in out)
    uz1 = max(bbox(g["pts"])[3] for g in out)

    # ---- court markings for the asphalt basketball pitch (way 863586635) ----
    marks = []
    for g in out:
        if g["kind"] != 2:
            continue
        x0, z0, x1, z1 = bbox(g["pts"])
        if x1 - x0 > z1 - z0:  # assume long axis east-west
            marks.append((g["id"], "box", x0 + 1.5, (z0 + z1) / 2 - 2.4, x0 + 5.7, (z0 + z1) / 2 + 2.4))
            marks.append((g["id"], "box", x1 - 5.7, (z0 + z1) / 2 - 2.4, x1 - 1.5, (z0 + z1) / 2 + 2.4))
            marks.append((g["id"], "box", (x0 + x1) / 2 - 0.1, z0 + 1.2, (x0 + x1) / 2 + 0.1, z1 - 1.2))
        else:
            marks.append((g["id"], "box", (x0 + x1) / 2 - 2.4, z0 + 1.5, (x0 + x1) / 2 + 2.4, z0 + 5.7))
            marks.append((g["id"], "box", (x0 + x1) / 2 - 2.4, z1 - 5.7, (x0 + x1) / 2 + 2.4, z1 - 1.5))
            marks.append((g["id"], "box", x0 + 1.2, (z0 + z1) / 2 - 0.1, x1 - 1.2, (z0 + z1) / 2 + 0.1))

    with open(OUT, "w", encoding="utf-8") as f:
        f.write("// Generated by tools/bake_gtams_greens.py. Do not edit by hand.\n")
        f.write("// G-01: green spaces over the live map - parks, gardens, grass, playgrounds,\n")
        f.write("// pitches. kind: 0 grass, 1 playground sand, 2 asphalt court, 3 gravel pitch,\n")
        f.write("// 4 mown pitch, 5 woodland, 6 cemetery. Flat caps only; the kit dresses them with trees and benches.\n\n")
        f.write(f"static constexpr float GREENS_X0 = {ux0:.1f}f, GREENS_X1 = {ux1:.1f}f;\n")
        f.write(f"static constexpr float GREENS_Z0 = {uz0:.1f}f, GREENS_Z1 = {uz1:.1f}f;\n\n")
        for i, g in enumerate(out):
            f.write(f"static const vec2 GREENS_{i}[] = {{\n")
            for x, z in g["pts"]:
                f.write(f"    {{{x:.3f}f, {z:.3f}f}},\n")
            f.write("};\n")
            body = ",\n".join(f"    {{{a}, {b}, {c}}}" for a, b, c in g["tris"])
            f.write(f"static const int GREENS_{i}_TRI[][3] = {{\n{body}\n}};\n")
            f.write(f"static const int GREENS_{i}_TRI_N = {len(g['tris'])};\n\n")
        f.write("static const GtamsMass GREENS[] = {\n")
        for i, g in enumerate(out):
            f.write(
                f"    {{GREENS_{i}, {len(g['pts'])}, GREENS_{i}_TRI, GREENS_{i}_TRI_N, 0.f, "
                f"{g['cx']:.3f}f, {g['cz']:.3f}f, {g['id'] % 97}, {g['kind']}}},\n"
            )
        f.write("};\n")
        f.write(f"static const int GREENS_N = {len(out)};\n\n")
        f.write("// The iron fence of the parks that have one: a, b per stretch; then the stone piers of its gates.\n")
        for nm, q in (("GREENS_FENCE", [p for sg in fences for p in sg]), ("GREENS_PIER", gates)):
            f.write(f"static const vec2 {nm}[] = {{\n" + "".join(f"    {{{x:.2f}f, {z:.2f}f}},\n" for x, z in q or [(0, 0)]) + f"}};\nstatic const int {nm}_N = {len(q)};\n")
        if marks:
            f.write("static const vec2 GREENS_MARK[] = {\n")
            for _, _, xa, za, xb, zb in marks:
                f.write(f"    {{{xa:.2f}f, {za:.2f}f}}, {{{xb:.2f}f, {zb:.2f}f}},\n")
            f.write("};\n")
            f.write(f"static const int GREENS_MARK_N = {len(marks) * 2};\n")
        else:
            f.write("static const int GREENS_MARK_N = 0;\n")

    print(f"wrote {OUT}: {len(out)} greens")
    from collections import Counter
    print(" by kind:", dict(Counter(g["kind"] for g in out)))
    for s in skipped:
        print(" skipped:", s)
    big = sorted(out, key=lambda g: -g["area"])[:8]
    for g in big:
        print(f"  {g['id']:>11} kind={g['kind']} area={g['area']:7.1f}m2 at ({g['cx']:.0f},{g['cz']:.0f}) {g['name']}")


if __name__ == "__main__":
    main()