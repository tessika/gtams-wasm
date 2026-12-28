#!/usr/bin/env python3
"""Bake GTAMS work unit A-01: bouwblok YA75 (De Waag) and the Nieuwmarkt square it stands on.

Sources, in this order:
  1. OpenStreetMap footprints for the Waag, Nieuwmarkt square, Geldersekade and Kloveniersburgwal.
  2. 3DBAG LoD2.2 heights and roof peaks for NL.IMBAG.Pand.0363100012171850.
  3. Gemeente Amsterdam bouwblok YA75, used as the official block identity.

Output: src/gtams/a01_data.inc
"""
from __future__ import annotations

import json
import math
import os
import urllib.request

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
OUT = os.path.join(ROOT, "src", "gtams", "a01_data.inc")
CACHE = os.path.join(ROOT, "data", "gtams")

# Waag OSM centroid, computed from way 57857390. x east, z south, metres.
LAT0 = 52.37273788629033
LON0 = 4.900350012096773

UA = "GTAMS-dev/0.1 (local bake)"


def fetch(url: str, dest: str, data: bytes | None = None) -> None:
    os.makedirs(os.path.dirname(dest), exist_ok=True)
    req = urllib.request.Request(url, data=data, headers={"User-Agent": UA})
    with urllib.request.urlopen(req, timeout=60) as r:
        body = r.read()
    with open(dest, "wb") as f:
        f.write(body)


def ensure_sources() -> tuple[dict, dict]:
    osm_path = os.path.join(CACHE, "a01_osm.json")
    bag_path = os.path.join(CACHE, "waag_3dbag.json")
    if not os.path.exists(osm_path):
        query = """
[out:json][timeout:40];
(
  way(57857390);
  way(123643479);
  way(74083121);
  way(74080814);
);
out geom;
"""
        fetch("https://overpass-api.de/api/interpreter", osm_path, query.encode())
    if not os.path.exists(bag_path):
        fetch(
            "https://api.3dbag.nl/latest/features/collections/pand/items/NL.IMBAG.Pand.0363100012171850",
            bag_path,
        )
    return json.load(open(osm_path)), json.load(open(bag_path))


def xz(lat: float, lon: float) -> tuple[float, float]:
    mlat = 111132.92 - 559.82 * math.cos(2 * math.radians(LAT0))
    mlon = 111412.84 * math.cos(math.radians(LAT0)) - 93.5 * math.cos(3 * math.radians(LAT0))
    return (lon - LON0) * mlon, -(lat - LAT0) * mlat


def rd_to_wgs(x: float, y: float) -> tuple[float, float]:
    dX = (x - 155000.0) * 1e-5
    dY = (y - 463000.0) * 1e-5
    lat = 52.15517440 + (
        3235.65389 * dY
        - 32.58297 * dX * dX
        - 0.24750 * dY * dY
        - 0.84978 * dX * dX * dY
        - 0.06550 * dY * dY * dY
        - 0.01709 * dX * dX * dY * dY
        - 0.00738 * dX
        + 0.00530 * dX**4
        - 0.00039 * dX * dX * dY**3
        + 0.00033 * dX**4 * dY
        - 0.00012 * dX * dY
    ) / 3600
    lon = 5.38720621 + (
        5260.52916 * dX
        + 105.94684 * dX * dY
        + 2.45656 * dX * dY * dY
        - 0.81885 * dX**3
        + 0.05594 * dX * dY**3
        - 0.05607 * dX**3 * dY
        + 0.01199 * dY
        - 0.00256 * dX**3 * dY * dY
        + 0.00128 * dX * dY**4
        + 0.00022 * dY * dY
        - 0.00022 * dX * dX
        + 0.00026 * dX**5
    ) / 3600
    return lat, lon


def ring_from_way(way: dict) -> list[tuple[float, float]]:
    pts = [xz(p["lat"], p["lon"]) for p in way["geometry"]]
    if len(pts) > 1 and math.hypot(pts[0][0] - pts[-1][0], pts[0][1] - pts[-1][1]) < 0.05:
        pts = pts[:-1]
    return pts


def area(poly: list[tuple[float, float]]) -> float:
    a = 0.0
    for i, p in enumerate(poly):
        q = poly[(i + 1) % len(poly)]
        a += p[0] * q[1] - q[0] * p[1]
    return a * 0.5


def clean(poly: list[tuple[float, float]], eps: float = 0.04) -> list[tuple[float, float]]:
    out: list[tuple[float, float]] = []
    for p in poly:
        if not out or math.hypot(p[0] - out[-1][0], p[1] - out[-1][1]) > eps:
            out.append(p)
    if len(out) > 1 and math.hypot(out[0][0] - out[-1][0], out[0][1] - out[-1][1]) < eps:
        out.pop()
    return out


def earclip(poly: list[tuple[float, float]]) -> list[tuple[int, int, int]]:
    pts = list(poly)
    if area(pts) < 0:
        pts = list(reversed(pts))
        rev = True
    else:
        rev = False
    idx = list(range(len(pts)))
    tris: list[tuple[int, int, int]] = []

    def cross(a, b, c):
        return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])

    def inside(a, b, c, p):
        c1 = cross(a, b, p)
        c2 = cross(b, c, p)
        c3 = cross(c, a, p)
        return c1 >= -1e-8 and c2 >= -1e-8 and c3 >= -1e-8

    guard = 0
    while len(idx) > 3 and guard < 10000:
        guard += 1
        ear = False
        n = len(idx)
        for i in range(n):
            i0, i1, i2 = idx[(i - 1) % n], idx[i], idx[(i + 1) % n]
            a, b, c = pts[i0], pts[i1], pts[i2]
            if cross(a, b, c) <= 1e-8:
                continue
            if any(inside(a, b, c, pts[j]) for j in idx if j not in (i0, i1, i2)):
                continue
            tris.append((i0, i1, i2))
            del idx[i]
            ear = True
            break
        if not ear:
            break
    if len(idx) == 3:
        tris.append((idx[0], idx[1], idx[2]))
    if rev:
        # Map triangle indices back onto the original reversed ring.
        n = len(poly)
        tris = [(n - 1 - a, n - 1 - c, n - 1 - b) for a, b, c in tris]
    return tris


def point_in(pt, poly) -> bool:
    x, z = pt
    inside = False
    for i, a in enumerate(poly):
        b = poly[(i + 1) % len(poly)]
        if ((a[1] > z) != (b[1] > z)) and (x < (b[0] - a[0]) * (z - a[1]) / (b[1] - a[1] + 1e-12) + a[0]):
            inside = not inside
    return inside


def clip_poly_bbox(poly, x0, x1, z0, z1):
    # Keep the original ring; the runtime treats water only inside the map.
    return poly


def bag_vertices(bag: dict):
    feat = bag["feature"]
    tr = bag["metadata"]["transform"]
    scale, trans = tr["scale"], tr["translate"]
    pts = []
    for v in feat["vertices"]:
        rd = (v[0] * scale[0] + trans[0], v[1] * scale[1] + trans[1], v[2] * scale[2] + trans[2])
        lat, lon = rd_to_wgs(rd[0], rd[1])
        x, z = xz(lat, lon)
        pts.append((x, z, rd[2]))
    return pts


# OSM way 57857390 splits the Waag into six tower arcs, cut by the hall corners.
# Ranges are inclusive vertex indices on the cleaned ring.
TOWER_ARCS = (
    (0, 25),     # north-east
    (26, 51),    # east
    (52, 76),    # south
    (77, 104),   # west
    (105, 112),  # north-west
    (113, 120),  # north
)


def tower_centres(waag, bag_pts):
    z0 = min(p[2] for p in bag_pts)
    towers = []
    for a, b in TOWER_ARCS:
        arc = waag[a : b + 1]
        # Keep the outer half of the arc so hall walls do not drag the tower centre inward.
        ranked = sorted(arc, key=lambda p: math.hypot(p[0], p[1]), reverse=True)
        outer = ranked[: max(3, len(ranked) // 2)]
        cx = sum(p[0] for p in outer) / len(outer)
        cz = sum(p[1] for p in outer) / len(outer)
        radius = max(math.hypot(p[0] - cx, p[1] - cz) for p in outer)
        nearby = [p[2] - z0 for p in bag_pts if math.hypot(p[0] - cx, p[1] - cz) < radius + 1.2]
        tip = max(nearby) if nearby else 18.0
        towers.append((cx, cz, radius, tip))
    return towers, z0


def fmt_poly(name: str, poly) -> str:
    lines = [f"static const vec2 {name}[] = {{"]
    for x, z in poly:
        lines.append(f"    {{{x:.3f}f, {z:.3f}f}},")
    lines.append("};")
    lines.append(f"static const int {name}_N = {len(poly)};")
    return "\n".join(lines)


def fmt_tris(name: str, tris) -> str:
    lines = [f"static const int {name}[][3] = {{"]
    for a, b, c in tris:
        lines.append(f"    {{{a}, {b}, {c}}},")
    lines.append("};")
    lines.append(f"static const int {name}_N = {len(tris)};")
    return "\n".join(lines)


def vsub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def vadd(a, b):
    return (a[0] + b[0], a[1] + b[1], a[2] + b[2])


def vdot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def vcross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def vlen(a):
    return math.sqrt(vdot(a, a))


def newell(pts):
    n = [0.0, 0.0, 0.0]
    for i, p in enumerate(pts):
        q = pts[(i + 1) % len(pts)]
        n[0] += (p[1] - q[1]) * (p[2] + q[2])
        n[1] += (p[2] - q[2]) * (p[0] + q[0])
        n[2] += (p[0] - q[0]) * (p[1] + q[1])
    return tuple(n)


def clean_ring_idx(ring, pts, eps=0.02):
    out = []
    for i in ring:
        if out and vlen(vsub(pts[i], pts[out[-1]])) < eps:
            continue
        out.append(i)
    if len(out) > 1 and vlen(vsub(pts[out[0]], pts[out[-1]])) < eps:
        out.pop()
    return out


def project_ring(pts3):
    n = newell(pts3)
    ax, ay, az = abs(n[0]), abs(n[1]), abs(n[2])
    if ay >= ax and ay >= az:
        return [(p[0], p[2]) for p in pts3]
    if ax >= az:
        return [(p[2], p[1]) for p in pts3]
    return [(p[0], p[1]) for p in pts3]


def bridge_hole(outer, hole, pts):
    best = None
    for i, a in enumerate(outer):
        for j, b in enumerate(hole):
            d = vlen(vsub(pts[a], pts[b]))
            if best is None or d < best[0]:
                best = (d, i, j)
    _, i, j = best
    hole_walk = hole[j:] + hole[: j + 1]
    return outer[: i + 1] + hole_walk + outer[i:]


def triangulate_face(rings, pts):
    cleaned = [clean_ring_idx(r, pts) for r in rings if len(r) >= 3]
    cleaned = [r for r in cleaned if len(r) >= 3]
    if not cleaned:
        return []
    ring = cleaned[0]
    for hole in cleaned[1:]:
        ring = bridge_hole(ring, hole, pts)
    pts3 = [pts[i] for i in ring]
    flat = project_ring(pts3)
    local = earclip(flat)
    return [(ring[a], ring[b], ring[c]) for a, b, c in local]


def orient_tri(pts, tri, kind, centroid):
    a, b, c = pts[tri[0]], pts[tri[1]], pts[tri[2]]
    n = vcross(vsub(b, a), vsub(c, a))
    mid = ((a[0] + b[0] + c[0]) / 3, (a[1] + b[1] + c[1]) / 3, (a[2] + b[2] + c[2]) / 3)
    if kind == "roof":
        if n[1] < 0:
            return (tri[0], tri[2], tri[1])
        return tri
    outward = (mid[0] - centroid[0], 0.0, mid[2] - centroid[2])
    if vdot(n, outward) < 0:
        return (tri[0], tri[2], tri[1])
    return tri


def bag_mesh(bag, ground):
    feat = bag["feature"]
    obj = feat["CityObjects"]["NL.IMBAG.Pand.0363100012171850-0"]
    geom = [g for g in obj["geometry"] if g.get("lod") == "2.2"][0]
    shell = geom["boundaries"][0]
    vals = geom["semantics"]["values"][0]
    surfs = geom["semantics"]["surfaces"]
    raw = bag_vertices(bag)
    pts = [(x, z_nap - ground, z) for x, z, z_nap in raw]
    walls, roofs = [], []
    used = set()
    for i, face in enumerate(shell):
        kind = surfs[vals[i]]["type"]
        if kind == "GroundSurface":
            continue
        tris = triangulate_face(face, pts)
        dest = walls if kind == "WallSurface" else roofs
        dest.extend(tris)
        for t in tris:
            used.update(t)
    if not used:
        raise RuntimeError("3DBAG LoD2.2 produced no Waag wall or roof triangles")
    cx = sum(pts[i][0] for i in used) / len(used)
    cz = sum(pts[i][2] for i in used) / len(used)
    centroid = (cx, 0.0, cz)
    remap = {}
    verts = []
    for i in sorted(used):
        remap[i] = len(verts)
        verts.append(pts[i])
    walls = [tuple(remap[k] for k in orient_tri(pts, t, "wall", centroid)) for t in walls]
    roofs = [tuple(remap[k] for k in orient_tri(pts, t, "roof", centroid)) for t in roofs]
    return verts, walls, roofs


def fmt_mesh(name, verts) -> str:
    lines = [f"static const vec3 {name}[] = {{"]
    for x, y, z in verts:
        lines.append(f"    {{{x:.3f}f, {y:.3f}f, {z:.3f}f}},")
    lines.append("};")
    lines.append(f"static const int {name}_N = {len(verts)};")
    return "\n".join(lines)


def main() -> None:
    osm, bag = ensure_sources()
    ways = {e["id"]: e for e in osm["elements"] if e["type"] == "way"}
    waag = clean(ring_from_way(ways[57857390]))
    square = clean(ring_from_way(ways[123643479]))
    gelder = clean(ring_from_way(ways[74083121]))
    kloven = clean(ring_from_way(ways[74080814]))
    bag_pts = bag_vertices(bag)
    attrs = bag["feature"]["CityObjects"]["NL.IMBAG.Pand.0363100012171850"]["attributes"]
    ground = attrs.get("b3_z_maaiveld") or attrs.get("b3_h_maaiveld") or 1.949
    zmax = attrs.get("b3_z_max")
    h_building = (zmax - ground) if zmax else attrs.get("b3_h_gebouw", 23.77)
    if attrs.get("b3_z_dak_min") is not None:
        h_eave = attrs["b3_z_dak_min"] - ground
    elif attrs.get("b3_h_dak_min") is not None:
        h_eave = attrs["b3_h_dak_min"]
    else:
        h_eave = 11.01
    h_nok = attrs.get("b3_h_nok")
    if h_nok is None and attrs.get("b3_z_nok") is not None:
        h_nok = attrs["b3_z_nok"] - ground
    if h_nok is None:
        h_nok = 20.71
    towers, _ = tower_centres(waag, bag_pts)
    peak = max(bag_pts, key=lambda p: p[2])
    spawn = (23.583, 63.571)  # by the Nieuwmarkt metro entrance, facing the ROADIE RUN beacon (-6, 22)
    if not point_in(spawn, square) or point_in(spawn, waag):
        spawn = (0.0, 24.0)

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w") as f:
        f.write("// Generated by tools/bake_gtams_a01.py. Do not edit by hand.\n")
        f.write("// Work unit A-01: bouwblok YA75, De Waag, Nieuwmarkt 4.\n")
        f.write(f"// Origin: Waag OSM centroid {LAT0:.8f} N, {LON0:.8f} E. x east, z south.\n\n")
        f.write(f"static const float GTAMS_WAAG_EAVE = {h_eave:.3f}f;\n")
        f.write(f"static const float GTAMS_WAAG_NOK = {h_nok:.3f}f;\n")
        f.write(f"static const float GTAMS_WAAG_PEAK = {h_building:.3f}f;\n")
        f.write(f"static const vec2 GTAMS_WAAG_SPIRE = {{{peak[0]:.3f}f, {peak[1]:.3f}f}};\n")
        f.write(f"static const vec3 GTAMS_SPAWN = {{{spawn[0]:.3f}f, 0.f, {spawn[1]:.3f}f}};\n")
        f.write(f"static const float GTAMS_SPAWN_YAW = {-2.41540122:.8f}f;  // yaw 0 faces east; looks along the plaza at the ROADIE RUN beacon\n\n")
        f.write(fmt_poly("GTAMS_WAAG", waag) + "\n\n")
        f.write(fmt_tris("GTAMS_WAAG_TRI", earclip(waag)) + "\n\n")
        f.write(fmt_poly("GTAMS_SQUARE", square) + "\n\n")
        f.write(fmt_tris("GTAMS_SQUARE_TRI", earclip(square)) + "\n\n")
        f.write(fmt_poly("GTAMS_GELDERSEKADE", gelder) + "\n\n")
        f.write(fmt_poly("GTAMS_KLOVENIERSBURGWAL", kloven) + "\n\n")
        f.write("struct GtamsTower { float x, z, r, tip; };\n")
        f.write("static const GtamsTower GTAMS_TOWERS[] = {\n")
        for x, z, r, tip in towers:
            f.write(f"    {{{x:.3f}f, {z:.3f}f, {r:.3f}f, {tip:.3f}f}},\n")
        f.write("};\n")
        f.write(f"static const int GTAMS_TOWERS_N = {len(towers)};\n\n")
        verts, walls, roofs = bag_mesh(bag, ground)
        f.write("// 3DBAG LoD2.2 walls and roofs, projected to the Waag origin. y is metres above maaiveld.\n")
        f.write(fmt_mesh("GTAMS_WAAG_MESH", verts) + "\n\n")
        f.write(fmt_tris("GTAMS_WAAG_WALLTRI", walls) + "\n\n")
        f.write(fmt_tris("GTAMS_WAAG_ROOFTRI", roofs) + "\n")
    print(f"wrote {OUT}")
    print(f"3dbag mesh {len(verts)} verts, {len(walls)} wall tris, {len(roofs)} roof tris")
    print(f"waag {len(waag)} pts, square {len(square)} pts, towers {len(towers)}")
    for t in towers:
        print(" tower", tuple(round(v, 2) for v in t))
    print(" eave/nok/peak", round(h_eave, 2), round(h_nok, 2), round(h_building, 2))
    print(" spawn", spawn)


if __name__ == "__main__":
    main()
