#!/usr/bin/env python3
"""Open ground that no street, building, green, water, car park or rail bed uses: little squares, corners, quays behind the road.
Where streets touch them they get what an Amsterdam square has: trees in rows, benches under them, bicycle racks along the edge, a planter now and then
. Shut in by houses they are the gardens inside a block: grass, a tree, shrubs. Between the tracks they are ballast. (Game dressing; the free ground itself is what OSM leaves). -> src/gtams/plazas_data.inc {x, z, yaw, kind}, drawn by gtamsPlazas (yard.inc)."""
import glob, json, math, os, random, re, sys
from shapely.affinity import rotate
from shapely.geometry import LineString, Point, Polygon, box
from shapely.ops import unary_union
from shapely.strtree import STRtree
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..")); D = lambda *p: os.path.join(ROOT, *p)
sys.path.insert(0, D("tools"))
import bake_gtams_a01 as A01
# squares furnished by hand: Nieuwmarkt, Dam, Beursplein, Leidseplein, Stationsplein, Waterlooplein, Museumplein, Rembrandtplein, Torensluis, Bloemenmarkt
HAND = [(0, 0, 150), (-540, -60, 130), (-352, -180, 42), (-1290, 960, 110), (-60, -540, 130), (-1180, 1560, 260), (-620, -200, 30), (-760, -130, 45)]
HAND += [(160, 640, 120), (-5368, -822, 60), (-5385, -790, 45), (-5350, -735, 42), (-5385, -735, 38)]  # and Plein '40-'45
b = [float(v) for v in re.search(r"MAP_X0 = (-?\d+), MAP_X1 = (-?\d+), MAP_Z0 = (-?\d+), MAP_Z1 = (-?\d+);", open(D("src/gtams.cpp")).read()).groups()]
strips = [box(-320, -340, 320, 360)]
for f in glob.glob(D("data/gtams/c*_sources.json")):
    q = json.load(open(f)).get("strip")
    if isinstance(q, dict): strips.append(box(q["x0"], q["z0"], q["x1"], q["z1"]))
built = unary_union(strips).intersection(box(b[0] + 14, b[2] + 14, b[1] - 14, b[3] - 14)).difference(unary_union([Point(x, z).buffer(r) for x, z, r in HAND]))
used, roads, rails = [], [], []
for f in glob.glob(D("src/gtams/*_data.inc")):
    if "plazas" in f: continue
    s = open(f).read()
    P = {m[1]: [(float(a), float(c)) for a, c in re.findall(r"\{(-?[\d.]+)f?,\s*(-?[\d.]+)f?\}", m[2])] for m in re.finditer(r"static const vec2 (\w+)\[\] = \{(.*?)\};", s, re.S)}
    seen = set()
    for m in re.finditer(r"\{(\w*(?:WAY|BRIDGE)_\d+), \w+, ([\d.]+)f, (-?[\d.]+)f", s):
        p = P.get(m[1], []); seen.add(m[1])
        if len(p) > 1:
            l = LineString(p); o = float(m[3]) if "WAY" in m[1] else 0
            if abs(o) > .01: l = l.offset_curve(-o)
            if not l.is_empty: used.append(l.buffer(float(m[2]) / 2)); roads.append(used[-1])
    for n, p in P.items():
        if n in seen or re.search("FENCE|PIER|LAMP", n): continue
        if "RAIL" in n and len(p) > 1: used.append(LineString(p).buffer(2.6)); rails.append(used[-1])
        elif len(p) > 2: used.append(Polygon(p).buffer(0))
    for m in re.finditer(r"static const vec2 \w+\[\]\[3\] = \{(.*?)\n\};", s, re.S):
        for t in re.finditer(r"\{\{(-?[\d.]+)f?, (-?[\d.]+)f?\}, \{(-?[\d.]+)f?, (-?[\d.]+)f?\}, \{(-?[\d.]+)f?, (-?[\d.]+)f?\}\}", m[1]):
            v = list(map(float, t.groups())); used.append(Polygon([v[:2], v[2:4], v[4:]]).buffer(.05))
q = open(D("src/gtams/rail_data.inc")).read()  # its points in one list, a track a (first, count)
pt = [(float(a), float(c)) for a, c in re.findall(r"\{(-?[\d.]+)f?, (-?[\d.]+)f?", q[q.index("RAIL_PTS[]"):q.index("RAIL_TRACKS[]")])]
for a, n in re.findall(r"\{(\d+), (\d+)\}", q[q.index("RAIL_TRACKS[]"):q.index("RAIL_TRACKS_N")]):
    if int(n) > 1: rails.append(LineString(pt[int(a):int(a) + int(n)]).buffer(2.6)); used.append(rails[-1])
used = [u for u in used if not u.is_empty]; T, TR, TL = STRtree(used), STRtree(roads), STRtree(rails)
def tris(g):
    r, todo = [], [g]
    while todo:
        q = todo.pop()
        if q.geom_type != "Polygon": todo += [k for k in getattr(q, "geoms", []) if k.geom_type == "Polygon"]; continue
        if q.area < 5: continue
        if q.interiors:
            x = Polygon(q.interiors[0]).representative_point().x; w = q.bounds
            todo += [q.intersection(box(w[0], w[1], x, w[3])), q.intersection(box(x, w[1], w[2], w[3]))]; continue
        p = list(q.simplify(.5).exterior.coords)[:-1]; p = p if Polygon(p).exterior.is_ccw else p[::-1]
        if len(p) > 2: r += [[p[i] for i in t] for t in A01.earclip(p)]
    return r
def along(g, tree, src, d):  # share of the outline within d of any of these
    e = g.exterior; k = [src[i] for i in tree.query(g.buffer(d))]
    return e.intersection(unary_union(k).buffer(d)).length / e.length if k else 0
out, places, area = [], 0, 0
step = 200  # in tiles of its own, so no union is too big; a square cut by a tile line is two halves of the same grid
regions = []
for i in range(int(b[0] // step), int(b[1] // step) + 1):
    for j in range(int(b[2] // step), int(b[3] // step) + 1):
        c = box(i * step, j * step, (i + 1) * step, (j + 1) * step).intersection(built)
        if c.is_empty: continue
        fr = c.difference(unary_union([used[k] for k in T.query(c)]).buffer(1.3)).buffer(-1.2).buffer(1.2)
        regions += [g for g in getattr(fr, "geoms", [fr]) if g.geom_type == "Polygon" and g.area > 110]
TREE, BENCH, RACK, PLANT, SHRUB = 0, 1, 2, 3, 4
caps = {"GARDEN": [], "BALLAST": []}; n_g = 0
rnd = random.Random(1054)
for g in regions:
    if g.area / g.length < 1.7: continue  # a sliver between two paths
    if along(g, TL, rails, 3) > .22: caps["BALLAST"] += tris(g.buffer(1.4, join_style=2)); continue
    if along(g, TR, roads, 2.2) < .12 or (g.centroid.x < -3942 and g.area > 180):  # nobody can walk in from the street; or the lawns between the flats of the garden city
        caps["GARDEN"] += tris(g.buffer(1.2, join_style=2)); n_g += 1; w = g.bounds
        for size, kind in ((160, TREE), (70, SHRUB)):
            for _ in range(int(g.area / size + rnd.random())):
                q = Point(rnd.uniform(w[0], w[2]), rnd.uniform(w[1], w[3]))
                if g.buffer(-1.2).contains(q): out.append((q.x, q.y, rnd.random() * 6, kind))
        continue
    places += 1; area += g.area
    c = list(g.minimum_rotated_rectangle.exterior.coords); a, k = (c[0], c[1]) if math.dist(c[0], c[1]) > math.dist(c[1], c[2]) else (c[1], c[2])
    ang = math.atan2(k[1] - a[1], k[0] - a[0]); o = g.centroid; fl = rotate(g, -math.degrees(ang), origin=o); x0, z0, x1, z1 = fl.bounds
    put = lambda x, z, yaw, kind: (lambda q: out.append((q.x, q.y, (yaw + ang) % (2 * math.pi), kind)))(rotate(Point(x, z), math.degrees(ang), origin=o))
    inner = fl.buffer(-.6); wide = z1 - z0
    rows = max(1, int(wide // 10)); taken = []
    for r in range(rows):
        z = z0 + wide * (r + .5) / rows; n = max(1, int((x1 - x0) // 8.5))
        for q in range(n):
            x = x0 + (x1 - x0) * (q + .5) / n
            if inner.contains(Point(x, z)) and rnd.random() < .86: put(x, z, rnd.random() * 6, TREE); taken.append((x, z))
            if q % 2 == r % 2 and inner.contains(box(x + 3.2, z - .6, x + 5.4, z + .6)): put(x + 4.25, z, 0 if rnd.random() < .5 else math.pi, BENCH); taken.append((x + 4.25, z))
    # racks and planters along the rim
    ring = fl.buffer(-1.1)
    ring = max(getattr(ring, "geoms", [ring]), key=lambda h: h.area) if not ring.is_empty else None
    if ring is None or ring.is_empty: continue
    L = ring.exterior.length; s = rnd.uniform(2, 9)
    while s < L:
        p, p2 = ring.exterior.interpolate(s), ring.exterior.interpolate(min(L, s + .5))
        if all(math.dist((p.x, p.y), t) > 3 for t in taken):
            put(p.x, p.y, math.atan2(p2.y - p.y, p2.x - p.x), RACK if rnd.random() < .7 else PLANT); taken.append((p.x, p.y))
        s += rnd.uniform(14, 30)
was = open(D("src/gtams/plazas_data.inc")).read()
was = int(re.search(r"PLAZA_PROPS_N = (\d+)", was)[1])
if len(out) < was * .8 and "--force" not in sys.argv: sys.exit(f"plazas: {len(out)} pieces, {was} before: something covers the free ground (--force if meant)")
with open(D("src/gtams/plazas_data.inc"), "w") as f:
    f.write("// Furniture of the little squares and corners. tools/bake_gtams_plazas.py. Do not edit.\nstruct GtamsPlazaProp {\n  float x, z, yaw;\n  int kind;  // 0 tree, 1 bench, 2 bicycle rack, 3 planter, 4 shrub\n};\nstatic const GtamsPlazaProp PLAZA_PROPS[] = {\n")
    f.write("".join(f"  {{{x:.2f}f, {z:.2f}f, {y:.3f}f, {k}}},\n" for x, z, y, k in out) + f"}};\nstatic const int PLAZA_PROPS_N = {len(out)};\n")
    for n, t in caps.items(): f.write(f"static const vec2 PLAZA_{n}[][3] = {{\n" + "".join("  {" + ", ".join(f"{{{x:.2f}f, {z:.2f}f}}" for x, z in q) + "},\n" for q in t) + f"}};\nstatic const int PLAZA_{n}_N = {len(t)};\n")
print(f"gardens: {n_g}; triangles:", {k: len(v) for k, v in caps.items()})
print(f"plazas: {places} places, {area:.0f} m2, {len(out)} pieces", {n: sum(o[3] == i for o in out) for i, n in enumerate(("trees", "benches", "racks", "planters", "shrubs"))})
if "-v" in sys.argv:
    for g in [g for g in sorted(regions, key=lambda g: -g.area) if along(g, TL, rails, 3) <= .22 and along(g, TR, roads, 2.2) >= .12][:40]: print(round(g.area), round(g.centroid.x), round(g.centroid.y))
