#!/usr/bin/env python3
"""The harbour basins the strips left as bare land: Open Havenfront, IJ and Oosterdok round Centraal -> src/gtams/harbour_data.inc
(unit HARB). The OSM water ((c) OpenStreetMap contributors, data/gtams/harbour_osm.json) inside the built strips, minus water that is
there already, buildings and every street that is not on a bridge deck. `--list` prints missing water for the WHOLE map and writes nothing."""
import glob, importlib.util, json, math, os, re, sys, urllib.parse, urllib.request
from shapely.geometry import LineString, Polygon, box
from shapely.ops import polygonize, unary_union

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
D = lambda *p: os.path.join(ROOT, *p)
sys.path.insert(0, D("tools"))
sp = importlib.util.spec_from_file_location("a01", D("tools/bake_gtams_a01.py")); A01 = importlib.util.module_from_spec(sp); sp.loader.exec_module(A01)
OUT, SRC = D("src/gtams/harbour_data.inc"), D("data/gtams/harbour_osm.json")
KEEP = {8387516, 108364844, 8878552, 74080316, 55343296, 55343312, 55343293}  # Open Havenfront, IJ, Oosterdok, Westertoegang, Tolhuiskanaal, Sixhaven
LIST = "--list" in sys.argv


def fetch(what):
    q = f"[out:json][timeout:90];({what});out geom;"
    r = urllib.request.Request("https://overpass-api.de/api/interpreter", urllib.parse.urlencode({"data": q}).encode(), {"User-Agent": "gtams-baker"})
    return json.load(urllib.request.urlopen(r, timeout=100))["elements"]


def shape(e):
    ln = lambda g: LineString([A01.xz(p["lat"], p["lon"]) for p in g])
    if e["type"] == "way": return Polygon(ln(e["geometry"]).coords).buffer(0)
    part = lambda r: unary_union(list(polygonize(unary_union([ln(m["geometry"]) for m in e["members"] if m["type"] == "way" and m["role"] == r and m.get("geometry")] or [LineString()]))))
    return part("outer").difference(part("inner"))


strips = [box(-320, -340, 320, 360), box(-560, -1000, 320, -500)]  # the base map; Centraal (C-06) and the waterside behind it
for f in glob.glob(D("data/gtams/*_sources.json")):
    q = json.load(open(f)).get("strip")
    if isinstance(q, dict): strips.append(box(q["x0"], q["z0"], q["x1"], q["z1"]))
    elif q: strips.append(box(q[0], q[2], q[1], q[3]))
strips = unary_union(strips)
water, mass, ways, decks = [], [], [], []
for f in glob.glob(D("src/gtams/*_data.inc")):
    if f == OUT: continue
    s = open(f).read()
    P = {m[1]: [(float(a), float(b)) for a, b in re.findall(r"\{(-?[\d.]+)f?, (-?[\d.]+)f?\}", m[2])] for m in re.finditer(r"static const vec2 (\w+)\[\] = \{([^;]*)\};", s)}
    for n, p in P.items():
        if "WATER" in n and len(p) > 2: water.append(Polygon(p).buffer(0))
        elif re.search(r"MASS", n) and len(p) > 2: mass.append(Polygon(p).buffer(0))
    for m in re.finditer(r"\{(\w*WAY_\d+), \w+, ([\d.]+)f, (-?[\d.]+)f", s):
        if len(P.get(m[1], [])) > 1:
            c = LineString(P[m[1]]); o = float(m[3])
            ways.append((c.parallel_offset(abs(o), "left" if o > 0 else "right") if abs(o) > .01 else c).buffer(float(m[2]) / 2 + 1.4))
    for m in re.finditer(r"\{(\w*BRIDGE_\d+), \w+, ([\d.]+)f", s):
        if len(P.get(m[1], [])) > 1: decks.append(LineString(P[m[1]]).buffer(float(m[2]) / 2 + .8, cap_style=2))
have = unary_union(water)
if LIST:
    a, b = (LAT := A01.LAT0) - 1700 / 111250, A01.LAT0 + 1300 / 111250
    E = fetch(f'way["natural"="water"]({a},4.8425,{b},4.9054);relation["natural"="water"]({a},4.8425,{b},4.9054);')
elif os.path.exists(SRC): E = json.load(open(SRC))["elements"]
else:  # ("pieces": water C-10 had baked in the same basins; it belongs to this unit now, so no quay wall runs between them)
    E = fetch("".join(f"way({i});relation({i});" for i in sorted(KEEP)))
    E = [e for e in E if e["id"] in KEEP and (e.get("tags") or {}).get("natural") == "water"]
    json.dump({"elements": E}, open(SRC, "w"))
if not LIST:  # one basin, whatever it was cut from; .6 m closes the hairlines between the pieces
    basin = unary_union([shape(e).intersection(strips) for e in E] + [Polygon(p).buffer(0) for p in json.load(open(SRC)).get("pieces", [])]).buffer(.6).buffer(-.6)
    E = [{"id": 0, "basin": basin}]
parts = []
land = None if LIST else unary_union([m.buffer(1.0) for m in mass] + [unary_union(ways).difference(unary_union(decks))])
for e in E:
    try: g = e["basin"] if "basin" in e else shape(e)
    except Exception as x: print("skipped", e["id"], x); continue
    g = g.intersection(strips).difference(have.buffer(.5 if LIST else .02))
    if land is not None: g = g.difference(land)
    g = g.buffer(-1.2).buffer(1.2, join_style=2)
    for p in getattr(g, "geoms", [g]):
        if p.area < (60 if LIST else 120): continue
        if LIST: print(round(p.area), "m2", e["id"], (e.get("tags") or {}).get("name", ""), [round(v) for v in p.bounds]); continue
        todo = [p.simplify(.25)]  # no holes in a water polygon: cut through each
        while todo:
            q = todo.pop()
            if q.geom_type != "Polygon": todo += [k for k in q.geoms if k.geom_type == "Polygon"]; continue
            if q.interiors:
                x = Polygon(q.interiors[0]).representative_point().x; b = q.bounds
                todo += [q.intersection(box(b[0], b[1], x, b[3])), q.intersection(box(x, b[1], b[2], b[3]))]
            elif q.area > 40: parts.append(q)
if LIST: sys.exit()
rows = []
for q in parts:
    p = [(round(x, 3), round(z, 3)) for x, z in q.exterior.coords[:-1]]
    p = p if q.exterior.is_ccw else p[::-1]
    t = A01.earclip(p)
    if len(t) != len(p) - 2: print("odd triangles", len(p), len(t))
    rows.append((p, t))
with open(OUT, "w") as f:
    f.write("// Harbour water round Centraal (OSM, (c) OpenStreetMap contributors). tools/bake_gtams_harbour.py. Do not edit.\n")
    for k, (p, t) in enumerate(rows):
        f.write(f"static const vec2 HARB_WATER_{k}[] = {{" + ", ".join(f"{{{x:.3f}f, {z:.3f}f}}" for x, z in p) + "};\n")
        f.write(f"static const int HARB_WATER_{k}_TRI[][3] = {{" + ", ".join("{%d, %d, %d}" % tuple(q) for q in t) + "};\n")
    f.write("static const GtamsWater HARB_WATERS[] = {\n")
    for k, (p, t) in enumerate(rows): f.write(f"    {{HARB_WATER_{k}, {len(p)}, HARB_WATER_{k}_TRI, {len(t)}}},\n")
    f.write(f"}};\nstatic const int HARB_WATERS_N = {len(rows)};\n")
    # the same water past the edge of the map, for the horizon (`horizon` in gtams.cpp)
    b = [float(v) for v in re.search(r"MAP_X0 = (-?\d+), MAP_X1 = (-?\d+), MAP_Z0 = (-?\d+), MAP_Z1 = (-?\d+);", open(D("src/gtams.cpp")).read()).groups()]
    far = unary_union([shape(e) for e in json.load(open(SRC))["elements"]]).buffer(4).intersection(box(b[0] - 1500, b[2] - 1500, b[1] + 1800, b[3])).difference(box(b[0], b[2], b[1], b[3])).simplify(3)
    tri, todo = [], [far]
    while todo:
        q = todo.pop()
        if q.geom_type != "Polygon": todo += [k for k in q.geoms if k.geom_type == "Polygon"]; continue
        if q.area < 300: continue
        if q.interiors:
            x = Polygon(q.interiors[0]).representative_point().x; w = q.bounds
            todo += [q.intersection(box(w[0], w[1], x, w[3])), q.intersection(box(x, w[1], w[2], w[3]))]; continue
        p = list(q.exterior.coords)[:-1]; p = p if q.exterior.is_ccw else p[::-1]
        tri += [[p[i] for i in t] for t in A01.earclip(p)]
    f.write("static const vec2 HARB_FAR[][3] = {\n" + "".join("  {" + ", ".join(f"{{{x:.0f}, {z:.0f}}}" for x, z in t) + "},\n" for t in tri) + f"}};\nstatic const int HARB_FAR_N = {len(tri)};\n")
print(f"harbour: {len(tri)} triangles past the edge")
print(f"harbour: {len(rows)} pieces, {sum(q.area for q in parts):.0f} m2")
