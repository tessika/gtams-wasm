#!/usr/bin/env python3
"""The railway through the built map: OSM tracks ((c) OpenStreetMap contributors, data/gtams/rail_osm.json) -> src/gtams/rail_data.inc,
drawn by gtamsRail (rail.inc). Tracks are cut at buildings; each step knows what is under it (ballast, a street, water).
Also places standing trains: car by car on long clear stretches, never over a street or water."""
import glob, importlib.util, json, math, os, re
from shapely.geometry import LineString, Point, Polygon, box
from shapely.ops import linemerge, unary_union
from shapely.prepared import prep

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
D = lambda *p: os.path.join(ROOT, *p)
sp = importlib.util.spec_from_file_location("a01", D("tools/bake_gtams_a01.py")); A01 = importlib.util.module_from_spec(sp); sp.loader.exec_module(A01)
STEP, CAR, TRAINS = 9.0, 26.4, 9
strips = [box(-320, -340, 320, 360), box(-560, -1000, 320, -500)]  # the base map; Centraal (C-06) and the waterside behind it
for f in glob.glob(D("data/gtams/*_sources.json")):
    q = json.load(open(f)).get("strip")
    if isinstance(q, dict): strips.append(box(q["x0"], q["z0"], q["x1"], q["z1"]))
    elif q: strips.append(box(q[0], q[2], q[1], q[3]))
strips = unary_union(strips).buffer(-3)
north = box(-9999, -9999, 9999, -500)
water, mass, ways = [], [], []
for f in glob.glob(D("src/gtams/*_data.inc")):
    if f.endswith("rail_data.inc"): continue
    s = open(f).read()
    P = {m[1]: [(float(a), float(b)) for a, b in re.findall(r"\{(-?[\d.]+)f?, (-?[\d.]+)f?\}", m[2])] for m in re.finditer(r"static const vec2 (\w+)\[\] = \{([^;]*)\};", s)}
    for n, p in P.items():
        if len(p) < 3 or min(z for x, z in p) > -450: continue
        if "WATER" in n: water.append(Polygon(p).buffer(0))
        elif "MASS" in n and "GREEN" not in n: mass.append(Polygon(p).buffer(1.8))
    for m in re.finditer(r"\{(\w*WAY_\d+), \w+, ([\d.]+)f, (-?[\d.]+)f, (\d)", s):
        p = P.get(m[1], [])
        if len(p) > 1 and min(z for x, z in p) < -450:
            o = float(m[3]); c = LineString(p)
            ways.append((c.parallel_offset(abs(o), "left" if o > 0 else "right") if abs(o) > .01 else c).buffer(float(m[2]) / 2 + .3))
water, mass, ways = unary_union(water), unary_union(mass), unary_union(ways)
lines = []
for e in json.load(open(D("data/gtams/rail_osm.json")))["elements"]:
    t = e["tags"]
    if t["railway"] != "rail" or t.get("tunnel") == "yes" or (t.get("layer") or "0").startswith("-"): continue
    lines.append(LineString([A01.xz(p["lat"], p["lon"]) for p in e["geometry"]]))
net = linemerge(unary_union(lines)).intersection(strips).intersection(north).difference(mass)
net = [l for l in getattr(net, "geoms", [net]) if l.length > 12]
W, R = prep(water), prep(ways)
kind = lambda p: 2 if W.contains(p) else 1 if R.contains(p) else 0
pts, tracks, clear = [], [], []
for l in net:
    l = l.simplify(.15); n = max(2, int(math.ceil(l.length / STEP)) + 1); at = len(pts)
    for i in range(n):
        s = l.length * i / (n - 1); p = l.interpolate(s)
        k = max((kind(l.interpolate(min(l.length, s + d))) for d in (0, STEP * .25, STEP * .5, STEP * .75)), key=lambda v: (v == 2, v))
        pts.append((p.x, p.y, k))
    tracks.append((at, n)); clear.append(l)
# trains: the longest free stretches, at least 9 m from one another
trains, used = [], []
for l in sorted(clear, key=lambda l: -l.length):
    s = 6.0
    while s + CAR * 4 < l.length and len(used) < TRAINS:
        cars = [(l.interpolate(s + CAR * i), l.interpolate(s + CAR * (i + 1) - .7)) for i in range(4)]
        body = LineString([p for c in cars for p in c])
        if not body.buffer(2.2).intersects(ways) and not body.buffer(2.2).intersects(water) and not body.buffer(2.2).intersects(mass) and strips.contains(body) and all(body.distance(u) > 9 for u in used):
            used.append(body); trains.append(cars); break
        s += 20
with open(D("src/gtams/rail_data.inc"), "w") as f:
    f.write("// Railway tracks (OSM, (c) OpenStreetMap contributors). tools/bake_gtams_rail.py. Do not edit. k: 0 ballast, 1 street, 2 water.\n")
    f.write("struct GtamsRailPt { float x, z; uint8_t k; };\nstatic const GtamsRailPt RAIL_PTS[] = {\n")
    for i in range(0, len(pts), 8): f.write("  " + " ".join(f"{{{x:.2f}f, {z:.2f}f, {k}}}," for x, z, k in pts[i : i + 8]) + "\n")
    f.write("};\nstatic const int RAIL_TRACKS[][2] = {" + ", ".join(f"{{{a}, {n}}}" for a, n in tracks) + "};\n")
    f.write(f"static const int RAIL_TRACKS_N = {len(tracks)};\n// One row per car: front end, back end, number in its train (0 and 3 have a cab).\n")
    f.write("struct GtamsRailCar { vec2 a, b; uint8_t i, kind; };\nstatic const GtamsRailCar RAIL_CARS[] = {\n")
    for t, c in enumerate(trains):
        for i, (a, b) in enumerate(c): f.write(f"  {{{{{a.x:.2f}f, {a.y:.2f}f}}, {{{b.x:.2f}f, {b.y:.2f}f}}, {i}, {t % 2}}},\n")
    f.write(f"}};\nstatic const int RAIL_CARS_N = {len(trains) * 4};\n")
print(f"rail: {len(tracks)} tracks, {sum(l.length for l in net) / 1000:.1f} km, {len(trains)} trains at", [(round(t[0][0].x), round(t[0][0].y)) for t in trains])
