#!/usr/bin/env python3
"""Car parks on the ground and along the street: OSM amenity=parking (data/gtams/greens_more_osm.json, (c) OpenStreetMap contributors) ->
src/gtams/lots_data.inc: the asphalt, and one bay for each car (x, z, yaw), clear of buildings, water, streets and each other. Every bay
is a parking space of the traffic system (Traffic::park in gtams.cpp); gtamsLots (yard.inc) draws asphalt and lines."""
import glob, json, math, os, re, sys
from shapely.affinity import rotate
from shapely.geometry import LineString, Point, Polygon, box
from shapely.ops import unary_union
from shapely.strtree import STRtree
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..")); D = lambda *p: os.path.join(ROOT, *p)
sys.path.insert(0, D("tools"))
import bake_gtams_a01 as A01
from gtams_waters import built_strips
b = [float(v) for v in re.search(r"MAP_X0 = (-?\d+), MAP_X1 = (-?\d+), MAP_Z0 = (-?\d+), MAP_Z1 = (-?\d+);", open(D("src/gtams.cpp")).read()).groups()]
strips = [box(-320, -340, 320, 360)]
for f in glob.glob(D("data/gtams/c*_sources.json")):
    q = json.load(open(f)).get("strip")
    if isinstance(q, dict): strips.append(box(q["x0"], q["z0"], q["x1"], q["z1"]))
built = unary_union(strips).intersection(box(b[0] + 6, b[2] + 6, b[1] - 6, b[3] - 6)).difference(box(-130, -130, 130, 130))
solid, ways = [], []
for f in glob.glob(D("src/gtams/*_data.inc")):
    if re.search(r"(lots|rail|greens)_data", f): continue
    s = open(f).read()
    P = {m[1]: [(float(a), float(c)) for a, c in re.findall(r"\{(-?[\d.]+)f?,\s*(-?[\d.]+)f?\}", m[2])] for m in re.finditer(r"static const vec2 (\w+)\[\] = \{(.*?)\};", s, re.S)}
    solid += [Polygon(p).buffer(0) for n, p in P.items() if len(p) > 2 and re.search(r"(MASS|WATER|RING|SOLID)_\d+$", n)]
    for m in re.finditer(r"\{(\w*WAY_\d+), \w+, ([\d.]+)f, (-?[\d.]+)f", s):
        p = P.get(m[1], [])
        if len(p) > 1:
            l = LineString(p); o = float(m[3])
            if abs(o) > .01: l = l.offset_curve(-o)
            if not l.is_empty: ways.append(l.buffer(float(m[2]) / 2, cap_style=2))
TS, TW = STRtree(solid), STRtree(ways)
near = lambda T, S, p: unary_union([S[i] for i in T.query(p)])
def tris(g):
    out, todo = [], [g]
    while todo:
        q = todo.pop()
        if q.geom_type != "Polygon": todo += [k for k in getattr(q, "geoms", []) if k.geom_type == "Polygon"]; continue
        if q.area < 4: continue
        if q.interiors:
            x = Polygon(q.interiors[0]).representative_point().x; w = q.bounds
            todo += [q.intersection(box(w[0], w[1], x, w[3])), q.intersection(box(x, w[1], w[2], w[3]))]; continue
        p = list(q.simplify(.15).exterior.coords)[:-1]; p = p if Polygon(p).exterior.is_ccw else p[::-1]
        out += [[p[i] for i in t] for t in A01.earclip(p)]
    return out
ground, bays, n = [], [], 0
for e in json.load(open(D("data/gtams/greens_more_osm.json")))["elements"]:
    t = e.get("tags") or {}
    if e["type"] != "way" or t.get("amenity") != "parking" or t.get("parking") in ("underground", "multi-storey", "rooftop") or str(t.get("layer", "0")).startswith("-") or len(e.get("geometry") or []) < 4: continue
    g = Polygon([A01.xz(q["lat"], q["lon"]) for q in e["geometry"]]).buffer(0).intersection(built)
    if g.area < 10: continue
    hard = near(TS, solid, g).buffer(.35); g0 = g.difference(hard)
    free = g0.difference(near(TW, ways, g).buffer(.05))
    if g0.area < 10: continue
    n += 1; ground += tris(g0)
    r = g.minimum_rotated_rectangle
    c = list(r.exterior.coords); a, k = (c[0], c[1]) if math.dist(c[0], c[1]) > math.dist(c[1], c[2]) else (c[1], c[2])
    ang = math.degrees(math.atan2(k[1] - a[1], k[0] - a[0])); o = r.centroid
    fl = rotate(free, -ang, origin=o); x0, z0, x1, z1 = fl.bounds; W = z1 - z0
    # rows in the lot's own frame: (middle, depth, nose direction); a narrow strip parks along it, a wide one in double rows
    if W < 3.9: rows, step, size = [((z0 + z1) / 2, 0)], 5.9, (2.35, .95)
    else:
        step, size, rows, z = 2.6, (.98, 2.35), [], z0 + 2.5
        while z + 2.4 <= z1: rows.append((z, 90)); z += 11 if len(rows) % 2 else 5
    for z, y in rows:
        x = x0 + step / 2
        while x < x1:
            car = box(x - size[0], z - size[1], x + size[0], z + size[1])
            if fl.buffer(.12).contains(car):
                q = rotate(Point(x, z), ang, origin=o); bays.append((q.x, q.y, math.radians(ang + y))); x += step
            else: x += .4
F = lambda v: f"{v:.2f}f"
with open(D("src/gtams/lots_data.inc"), "w") as f:
    f.write("// Car parks (OSM, (c) OpenStreetMap contributors). tools/bake_gtams_lots.py. Do not edit.\nstatic const vec2 LOTS_GROUND[][3] = {\n")
    f.write("".join("  {" + ", ".join(f"{{{F(x)}, {F(z)}}}" for x, z in t) + "},\n" for t in ground) + f"}};\nstatic const int LOTS_GROUND_N = {len(ground)};\nstatic const vec3 LOTS_BAYS[] = {{  // x, z, yaw\n")
    f.write("".join(f"  {{{F(x)}, {F(z)}, {y % (2 * math.pi):.3f}f}},\n" for x, z, y in bays) + f"}};\nstatic const int LOTS_BAYS_N = {len(bays)};\n")
print(f"lots: {n} car parks, {len(ground)} triangles, {len(bays)} bays")
