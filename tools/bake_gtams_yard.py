#!/usr/bin/env python3
"""Food Center Amsterdam (the Centrale Markt): what the strips skipped because OSM calls it private. data/gtams/yard_osm.json
((c) OpenStreetMap contributors) -> src/gtams/yard_data.inc (unit YARD): its service roads, the asphalt, trucks at the loading
walls (game dressing, on the real walls) and the building site on the cleared land. Drawn by yard.inc."""
import glob, importlib.util, json, math, os, random, re
from shapely.geometry import LineString, Point, Polygon, box
from shapely.ops import unary_union

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
D = lambda *p: os.path.join(ROOT, *p)
sp = importlib.util.spec_from_file_location("a01", D("tools/bake_gtams_a01.py")); A01 = importlib.util.module_from_spec(sp); sp.loader.exec_module(A01)
E = json.load(open(D("data/gtams/yard_osm.json")))
xz = lambda e: [A01.xz(p["lat"], p["lon"]) for p in e["geometry"]]
built = unary_union([box(q["x0"], q["z0"], q["x1"], q["z1"]) for q in (json.load(open(f)).get("strip") for f in glob.glob(D("data/gtams/*_sources.json"))) if isinstance(q, dict)])
site = Polygon(next(xz(e) for e in E if e["id"] == 440072127)).buffer(0).intersection(built)
bare = Polygon(next(xz(e) for e in E if e["id"] == 440072130)).buffer(0).intersection(site)
near = site.buffer(40)
mass, water, green, ways = [], [], [], []
for f in glob.glob(D("src/gtams/*_data.inc")):
    if f.endswith("yard_data.inc") or f.endswith("rail_data.inc"): continue
    s = open(f).read()
    for m in re.finditer(r"static const vec2 (\w+)\[\] = \{([^;]*)\};", s):
        p = [(float(a), float(b)) for a, b in re.findall(r"\{(-?[\d.]+)f?, (-?[\d.]+)f?\}", m[2])]
        if len(p) < 2 or not (-2700 < p[0][0] < -2050 and -1350 < p[0][1] < -250): continue
        if "WAY" in m[1]: ways.append(LineString(p))
        elif len(p) > 2: (water if "WATER" in m[1] else green if "GREEN" in m[1] or "greens" in f else mass).append(Polygon(p).buffer(0))
M, W, G = unary_union(mass), unary_union(water), unary_union(green)
print(f"site {site.area:.0f} m2, {len(mass)} buildings near, {len(ways)} streets near, {len(green)} greens")
# roads: whole service ways of the site, cut at buildings and water, not twice where a street already lies
old = unary_union(ways).buffer(3) if ways else Point(0, 0).buffer(0)
roads = []
for e in E:
    if (e.get("tags") or {}).get("highway") != "service": continue
    l = LineString(xz(e))
    if not l.intersects(site): continue
    w = 4.0 if e["tags"].get("service") in ("alley", "parking_aisle", "driveway") else 5.6
    c = l.intersection(built).difference(M.buffer(w / 2 + .4)).difference(W.buffer(w / 2 + .5))
    for g in getattr(c, "geoms", [c]):
        if g.geom_type == "LineString" and g.length > 9 and g.intersection(old).length < .6 * g.length: roads.append((g.simplify(.2), w))
R = unary_union([g.buffer(w / 2) for g, w in roads] + [l.buffer(3) for l in ways])
# trucks: backed up to the long walls
random.seed(7); trucks = []; T = Point(0, 0).buffer(0)
for p in mass:
    if p.area < 500 or not site.contains(p.representative_point()): continue
    c = list(p.exterior.simplify(.8).coords)
    for a, b in zip(c, c[1:]):
        L = math.dist(a, b)
        if L < 22: continue
        u = ((b[0] - a[0]) / L, (b[1] - a[1]) / L); n = (-u[1], u[0]); mid = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
        if p.contains(Point(mid[0] + n[0], mid[1] + n[1])): n = (-n[0], -n[1])
        s = 6.0
        while s < L - 6:
            if random.random() < .34:
                o = (a[0] + u[0] * s, a[1] + u[1] * s)
                foot = LineString([(o[0] + n[0] * .8, o[1] + n[1] * .8), (o[0] + n[0] * 9.4, o[1] + n[1] * 9.4)]).buffer(1.5, cap_style=2)
                if not foot.intersects(R) and not foot.intersects(M) and not foot.intersects(W) and not foot.intersects(G) and not foot.intersects(T) and not foot.intersects(bare) and site.contains(foot):
                    trucks.append((o, n)); T = T.union(foot)
            s += 4.4
ground = site.difference(W.buffer(.4)).difference(G).buffer(-.3).buffer(.3)
def tris(g):
    out, todo = [], [g]
    while todo:
        q = todo.pop()
        if q.geom_type != "Polygon": todo += [k for k in q.geoms if k.geom_type == "Polygon"]; continue
        if q.area < 6: continue
        if q.interiors:
            x = Polygon(q.interiors[0]).representative_point().x; b = q.bounds
            todo += [q.intersection(box(b[0], b[1], x, b[3])), q.intersection(box(x, b[1], b[2], b[3]))]; continue
        q = q.simplify(.4); p = list(q.exterior.coords)[:-1]; p = p if q.exterior.is_ccw else p[::-1]
        out += [[p[i] for i in t] for t in A01.earclip(p)]
    return out
asphalt, sand = tris(ground.difference(bare)), tris(ground.intersection(bare))
free = bare.buffer(-9).difference(R.buffer(5)).difference(M.buffer(6))
frames = []
for g in sorted(getattr(free, "geoms", [free]), key=lambda g: -g.area):  # concrete frames of the new blocks, along the site
    for t in range(400):
        if len(frames) >= 4: break
        b = g.bounds; x, z = random.uniform(b[0], b[2]), random.uniform(b[1], b[3]); yaw = math.atan2(.975, .221)
        ax, az = math.cos(yaw), math.sin(yaw); r = Polygon([(x + ax * i * 17 - az * j * 7.5, z + az * i * 17 + ax * j * 7.5) for i, j in ((1, 1), (-1, 1), (-1, -1), (1, -1))])
        if g.contains(r) and all(r.distance(q[0]) > 16 for q in frames): frames.append((r, x, z, yaw))
F = lambda v: f"{v:.2f}f"
with open(D("src/gtams/yard_data.inc"), "w") as f:
    f.write("// Food Center Amsterdam (OSM, (c) OpenStreetMap contributors). tools/bake_gtams_yard.py. Do not edit.\n")
    for k, (g, w) in enumerate(roads): f.write(f"static const vec2 YARD_WAY_{k}[] = {{" + ", ".join(f"{{{F(x)}, {F(z)}}}" for x, z in g.coords) + "};\n")
    f.write("static const GtamsWay YARD_WAYS[] = {\n" + "".join(f'    {{YARD_WAY_{k}, {len(g.coords)}, {F(w)}, 0.00f, 0, "Food Center"}},\n' for k, (g, w) in enumerate(roads)) + f"}};\nstatic const int YARD_WAYS_N = {len(roads)};\n")
    for n, t in (("ASPHALT", asphalt), ("SAND", sand)):
        f.write(f"static const vec2 YARD_{n}[][3] = {{\n" + "".join("  {" + ", ".join(f"{{{F(x)}, {F(z)}}}" for x, z in q) + "},\n" for q in t) + f"}};\nstatic const int YARD_{n}_N = {len(t)};\n")
    f.write("static const vec2 YARD_TRUCKS[][2] = {  // point on the wall, way out\n" + "".join(f"  {{{{{F(o[0])}, {F(o[1])}}}, {{{F(n[0])}, {F(n[1])}}}}},\n" for o, n in trucks) + f"}};\nstatic const int YARD_TRUCKS_N = {len(trucks)};\n")
    f.write("static const float YARD_FRAMES[][3] = {" + ", ".join(f"{{{F(x)}, {F(z)}, {y:.4f}f}}" for r, x, z, y in frames) + f"}};\nstatic const int YARD_FRAMES_N = {len(frames)};\n")
print(f"yard: {len(roads)} roads ({sum(g.length for g, w in roads):.0f} m), {len(trucks)} trucks, {len(asphalt)}+{len(sand)} ground triangles, {len(frames)} frames")
