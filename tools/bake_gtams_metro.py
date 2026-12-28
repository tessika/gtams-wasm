#!/usr/bin/env python3
"""Bake the GTAMS M-01 metro table: underground station halls the base pass skips.

OSM maps Amsterdam metro stations as one huge building=transportation footprint.
bake_gtams_base.py skips it because extruding it would wall off the square; the
engine then leaves the lot empty. This pass emits the outline, a stairwell hole
where OSM maps the steps way, and every above-ground stop on the covered strips,
so the kit can fill each station with a plaza, a glass pavilion and the GVB logo.

Output: src/gtams/metro_data.inc
"""
from __future__ import annotations

import json
import math
import os
import re
from importlib.machinery import SourceFileLoader

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
OUT = os.path.join(ROOT, "src", "gtams", "metro_data.inc")
CACHE = os.path.join(ROOT, "data", "gtams", "base_osm.json")
STOP_CACHE = os.path.join(ROOT, "data", "gtams", "stops_osm.json")
A01 = SourceFileLoader("bake_gtams_a01", os.path.join(ROOT, "tools", "bake_gtams_a01.py")).load_module()

# Same projection as bake_gtams_base.py / bake_gtams_greens.py.
LAT0 = 52.37273788629033
LON0 = 4.900350012096773
MLAT = 111132.92 - 559.82 * math.cos(2 * math.radians(LAT0))
MLON = 111412.84 * math.cos(math.radians(LAT0)) - 93.5 * math.cos(3 * math.radians(LAT0))
MAP = (-320.0, 320.0, -340.0, 360.0)  # x0, x1, z0, z1 covered by the base bake


def xz(lat: float, lon: float) -> tuple[float, float]:
    return ((lon - LON0) * MLON, -(lat - LAT0) * MLAT)


def clean(pts, close=True, min_step=0.15):
    out = []
    for p in pts:
        if not out or abs(p[0] - out[-1][0]) > min_step or abs(p[1] - out[-1][1]) > min_step:
            out.append(p)
    if close and len(out) > 2 and abs(out[0][0] - out[-1][0]) < min_step and abs(out[0][1] - out[-1][1]) < min_step:
        out.pop()
    return out


def earclip_ring(poly):
    """Earclip a simple ring, returned with the input winding preserved."""
    pts = list(poly)
    idx = list(range(len(pts)))
    tris = []

    def cross(a, b, c):
        return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])

    def inside(a, b, c, p):
        c1, c2, c3 = cross(a, b, p), cross(b, c, p), cross(c, a, p)
        return c1 >= -1e-8 and c2 >= -1e-8 and c3 >= -1e-8

    guard = 0
    while len(idx) > 3 and guard < 10000:
        guard += 1
        cut = False
        for i in range(len(idx)):
            i0, i1, i2 = idx[(i - 1) % len(idx)], idx[i], idx[(i + 1) % len(idx)]
            a, b, c = pts[i0], pts[i1], pts[i2]
            if cross(a, b, c) <= 1e-8:
                continue
            if any(inside(a, b, c, pts[j]) for j in idx if j not in (i0, i1, i2)):
                continue
            tris.append((i0, i1, i2))
            del idx[i]
            cut = True
            break
        if not cut:
            break
    if len(idx) == 3:
        tris.append(tuple(idx))
    return tris


def hole_tris(hole):
    """Triangulate a stairwell hole, walked CW so its triangles face the pit."""
    pts = list(hole)
    if A01.area(pts) > 0:
        pts = list(reversed(pts))
    return earclip_ring(pts)


def dist_to_ring(p, poly):
    best = 1e18
    for i in range(len(poly)):
        a, b = poly[i], poly[(i + 1) % len(poly)]
        dx, dz = b[0] - a[0], b[1] - a[1]
        L2 = dx * dx + dz * dz or 1
        t = max(0.0, min(1.0, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dz) / L2))
        best = min(best, math.hypot(p[0] - (a[0] + dx * t), p[1] - (a[1] + dz * t)))
    return best


def fmt_pts(name, pts):
    body = ",\n".join("  {" + ", ".join(f"{v:.2f}f" for v in p) + "}" for p in pts)
    return f"static const vec2 {name}[] = {{\n{body}\n}};"


def fmt_tris(name, tris):
    body = ",\n".join("  {" + ", ".join(str(v) for v in t) + "}" for t in tris)
    return f"static const int {name}[][3] = {{\n{body}\n}};"


def latlon(x: float, z: float) -> tuple[float, float]:
    return LAT0 - z / MLAT, LON0 + x / MLON


def fetch_stops():
    """Bus bays and tram platforms over the whole map, via Overpass with a cache.

    base_osm.json only carries ways; the stop nodes come from a small dedicated
    query so the bus bay on Prins Hendrikkade is not missed."""
    if os.path.exists(STOP_CACHE):
        try:
            return json.load(open(STOP_CACHE)).get("elements", [])
        except Exception:
            pass
    import urllib.request

    s, w = latlon(MAP[0] - 20, MAP[3] + 20)  # south-west corner
    n, e = latlon(MAP[1] + 20, MAP[2] - 20)  # north-east corner
    box = f"{s:.5f},{w:.5f},{n:.5f},{e:.5f}"
    q = (
        "[out:json][timeout:60];"
        "("
        f"node({box})[\"highway\"=\"bus_stop\"];"
        f"node({box})[\"railway\"=\"tram_stop\"];"
        f"way({box})[\"railway\"=\"platform\"][\"tram\"=\"yes\"];"
        ");out center;"
    )
    req = urllib.request.Request(
        "https://overpass-api.de/api/interpreter",
        data=q.encode(),
        headers={"User-Agent": "gridlock-metro-bake/1.0"},
    )
    try:
        with urllib.request.urlopen(req, timeout=90) as r:
            els = json.load(r).get("elements", [])
    except Exception as ex:
        print("overpass failed, using cached stops only:", ex)
        els = []
    if els:
        os.makedirs(os.path.dirname(STOP_CACHE), exist_ok=True)
        json.dump({"elements": els}, open(STOP_CACHE, "w"))
    return els


def main() -> None:
    osm = json.load(open(CACHE))
    # Masses already built on the ground: a hall under them needs no plaza.
    built = []
    if os.path.exists(os.path.join(ROOT, "src", "gtams", "base_data.inc")):
        src = open(os.path.join(ROOT, "src", "gtams", "base_data.inc")).read()
        for m in re.finditer(r"static const vec2 (GTAMS_MASS_\d+)\[\] = \{(.*?)\};", src, re.S):
            pts = [tuple(map(float, p)) for p in re.findall(r"\{(-?[\d.]+)f?,\s*(-?[\d.]+)f?\}", m.group(2))]
            if len(pts) >= 3:
                built.append(pts)

    metros = []
    for el in osm["elements"]:
        if el.get("type") != "way":
            continue
        tags = el.get("tags") or {}
        if tags.get("building") != "transportation" and tags.get("station") != "subway":
            continue
        pts = clean([xz(p["lat"], p["lon"]) for p in el["geometry"]])
        if len(pts) < 3:
            continue
        xs = [p[0] for p in pts]
        zs = [p[1] for p in pts]
        if max(xs) < MAP[0] or min(xs) > MAP[1] or max(zs) < MAP[2] or min(zs) > MAP[3]:
            continue
        # Stair openings: steps ways that reach into the hall. The metro steps
        # way touches the footprint at one vertex; extend it toward the hall
        # interior so the pit swallows the whole entrance structure.
        holes = []
        for el2 in osm["elements"]:
            if el2.get("type") != "way":
                continue
            t2 = el2.get("tags") or {}
            if t2.get("highway") != "steps" or not el2.get("geometry") or len(el2["geometry"]) < 2:
                continue
            sp = [xz(p["lat"], p["lon"]) for p in el2["geometry"]]
            # Walk inward from whichever endpoint touches the hall.
            a, b = sp[0], sp[-1]
            touch_a = A01.point_in(a, pts)
            touch_b = A01.point_in(b, pts)
            if not (touch_a or touch_b):
                # Nearest endpoint within a few metres still counts as touching.
                da, db = dist_to_ring(a, pts), dist_to_ring(b, pts)
                if min(da, db) > 3.0:
                    continue
                touch_a, touch_b = da < db, db <= da
            if touch_a:
                mouth, inner = a, b
            else:
                mouth, inner = b, a
            d = (inner[0] - mouth[0], inner[1] - mouth[1])
            L = math.hypot(*d) or 1
            u = (d[0] / L, d[1] / L)
            # Extend from the mouth 9 m into the hall; the quad gets clipped below.
            a2 = (mouth[0] + u[0] * 9, mouth[1] + u[1] * 9)
            n = (-u[1], u[0])
            hw = 2.6  # entrance building half width around the steps
            quad = [
                (mouth[0] + n[0] * hw, mouth[1] + n[1] * hw),
                (mouth[0] - n[0] * hw, mouth[1] - n[1] * hw),
                (a2[0] - n[0] * hw, a2[1] - n[1] * hw),
                (a2[0] + n[0] * hw, a2[1] + n[1] * hw),
            ]
            cx = sum(p[0] for p in quad) / 4
            cz = sum(p[1] for p in quad) / 4
            if not all(A01.point_in(p, pts) for p in quad):
                quad = [(cx + (p[0] - cx) * 0.9, cz + (p[1] - cz) * 0.9) for p in quad]
            holes.append(quad)
        # Skip halls that already carry buildings above ground: the northern
        # Nieuwmarkt hall (Koningsstraat side) is roofed by the 1980s block,
        # only the southern hall is the open lot next to the square. Measure
        # coverage by sampling a grid over the hall, not by counting vertices.
        xs = [p[0] for p in pts]
        zs = [p[1] for p in pts]
        gx0, gx1, gz0, gz1 = min(xs), max(xs), min(zs), max(zs)
        nx = max(2, int((gx1 - gx0) / 4) + 1)
        nz = max(2, int((gz1 - gz0) / 4) + 1)
        inside_n = covered_n = 0
        for iz in range(nz):
            for ix in range(nx):
                sx = gx0 + (gx1 - gx0) * ix / (nx - 1)
                sz = gz0 + (gz1 - gz0) * iz / (nz - 1)
                if not A01.point_in((sx, sz), pts):
                    continue
                inside_n += 1
                if any(A01.point_in((sx, sz), b) for b in built):
                    covered_n += 1
        frac = covered_n / inside_n if inside_n else 0
        if frac >= 0.5:
            print(f"  skip {el['id']} {tags.get('name','')}: {frac:.0%} of the hall is already built over")
            continue
        metros.append({"id": el["id"], "name": tags.get("name", ""), "pts": pts, "holes": holes})

    # Above-ground stops on covered streets (bus bays / tram platforms).
    stops = []
    for el in fetch_stops():
        if el.get("type") != "node":
            continue
        t = el.get("tags") or {}
        kind = None
        name = t.get("name", "")
        if t.get("highway") == "bus_stop":
            kind = 0
        elif t.get("railway") == "platform" or t.get("railway") == "tram_stop":
            kind = 1
        if kind is None:
            continue
        c = el.get("center") or {"lat": el.get("lat"), "lon": el.get("lon")}
        if not c or not c.get("lat"):
            continue
        x, z = xz(c["lat"], c["lon"])
        if x < MAP[0] or x > MAP[1] or z < MAP[2] or z > MAP[3]:
            continue
        stops.append({"x": x, "z": z, "kind": kind, "name": name})

    with open(OUT, "w") as f:
        f.write("// ---- GTAMS M-01: Amsterdam metro stations over the covered strips ----\n")
        f.write("// Generated by tools/bake_gtams_metro.py. Do not edit by hand.\n")
        f.write("// Underground halls that bake_gtams_base.py skips, plus above-ground stops.\n")
        f.write(
            "struct GtamsMetro {\n"
            "  const vec2 *p; int n; const int (*tri)[3]; int tn; float cx, cz;\n"
            "  const vec2 *const *hole; int holeN; const int *(const *holeTri)[3]; const int *holeTn;\n"
            "};\n\n"
        )
        for i, m in enumerate(metros):
            pts = m["pts"]
            tris = A01.earclip(pts)
            cx = sum(p[0] for p in pts) / len(pts)
            cz = sum(p[1] for p in pts) / len(pts)
            f.write(fmt_pts(f"METRO_{i}", pts) + "\n")
            f.write(f"static const int METRO_{i}_N = {len(pts)};\n")
            f.write(fmt_tris(f"METRO_{i}_TRI", tris) + "\n")
            f.write(f"static const int METRO_{i}_TRI_N = {len(tris)};\n")
            holes = m["holes"]
            for j, h in enumerate(holes):
                ht = hole_tris(h)
                f.write(f"// Stair opening {j}: OSM steps way inside the hall.\n")
                f.write(fmt_pts(f"METRO_{i}_HOLE{j}", h) + "\n")
                f.write(f"static const int METRO_{i}_HOLE{j}_N = {len(h)};\n")
                f.write(fmt_tris(f"METRO_{i}_HOLE{j}_TRI", ht) + "\n")
                f.write(f"static const int METRO_{i}_HOLE{j}_TRI_N = {len(ht)};\n")
            if holes:
                f.write(
                    f"static const vec2 *const METRO_{i}_HOLE[] = {{ {', '.join(f'METRO_{i}_HOLE{j}' for j in range(len(holes)))} }};\n"
                    f"static const int *(const METRO_{i}_HOLE_TRIS[])[3] = {{ {', '.join(f'METRO_{i}_HOLE{j}_TRI' for j in range(len(holes)))} }};\n"
                    f"static const int METRO_{i}_HOLE_TNS[] = {{ {', '.join(f'METRO_{i}_HOLE{j}_TRI_N' for j in range(len(holes)))} }};\n"
                )
            f.write(
                f"static const GtamsMetro GTAMS_METRO_{i} = {{METRO_{i}, METRO_{i}_N, METRO_{i}_TRI, METRO_{i}_TRI_N, {cx:.1f}f, {cz:.1f}f, "
                f"{f'METRO_{i}_HOLE' if holes else 'nullptr'}, {len(holes)}, "
                f"{f'METRO_{i}_HOLE_TRIS' if holes else 'nullptr'}, {f'METRO_{i}_HOLE_TNS' if holes else 'nullptr'}}};\n\n"
            )
        f.write("static const GtamsMetro *GTAMS_METROS[] = {\n")
        for i in range(len(metros)):
            f.write(f"  &GTAMS_METRO_{i},\n")
        f.write("};\n")
        f.write(f"static const int GTAMS_METROS_N = {len(metros)};\n\n")
        f.write("struct GtamsStop {\n  float x, z; int kind; const char *name;\n};\n")
        f.write("// kind: 0 = bus bay (post + sign), 1 = tram platform (shelter + boards)\n")
        f.write("static const GtamsStop GTAMS_STOPS[] = {\n")
        for s in stops:
            f.write(f"  {{{s['x']:.1f}f, {s['z']:.1f}f, {s['kind']}, \"{s['name']}\"}},\n")
        f.write("};\n")
        f.write(f"static const int GTAMS_STOPS_N = {len(stops)};\n")

    print(f"wrote {OUT}")
    print(f"metros {len(metros)} stops {len(stops)}")
    for m in metros:
        print(f"  {m['id']} {m['name']}: {len(m['pts'])} pts, {len(m['holes'])} holes")


if __name__ == "__main__":
    main()