#!/usr/bin/env python3
"""Real buildings (OSM) inside the built strips that no unit drew: a strip skips a building it thinks its neighbour has, and the
neighbour does the same. --bake writes them to src/gtams/fill_data.inc (unit FILL, no strip of its own). Offline; needs shapely."""
import glob, json, math, os, re, sys
from shapely.geometry import LineString, Polygon, box
from shapely.ops import unary_union
from shapely.strtree import STRtree
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, os.path.join(ROOT, "tools"))
import bake_gtams_a01 as A01
NIEUWMARKT = box(-130, -130, 130, 130)   # the reference square is right as it is
OUT = os.path.join(ROOT, "src/gtams/fill_data.inc")
masses, roads, waters, strips = [], [], [], []
for f in sorted(glob.glob(os.path.join(ROOT, "src/gtams/*_data.inc"))):
    if f == OUT: continue
    s = open(f).read()
    P = {m[1]: [(float(a), float(b)) for a, b in re.findall(r"\{(-?[\d.]+)f?,\s*(-?[\d.]+)f?\}", m[2])] for m in re.finditer(r"static const vec2 (\w+)\[\] = \{(.*?)\};", s, re.S)}
    for n, p in P.items():
        if len(p) > 2 and re.search(r"MASS_\d+$|^RING_\d+$", n): masses.append(Polygon(p).buffer(0))
        if len(p) > 2 and re.search(r"WATER_\d+$", n): waters.append(Polygon(p).buffer(0))
    for m in re.finditer(r"\{(\w*WAY_\d+), \w+, ([\d.]+)f, (-?[\d.]+)f, (\d)", s):
        if len(P.get(m[1], [])) > 1:
            l = LineString(P[m[1]]); o = float(m[3])
            if abs(o) > .01: l = l.offset_curve(-o) if l.length > .5 else l
            if not l.is_empty: roads.append(l.buffer(float(m[2]) / 2, cap_style=2))
    m = re.search(r"C\d\d_X0 = (-?[\d.]+)f?, C\d\d_X1 = (-?[\d.]+)f?;\s*static const float C\d\d_Z0 = (-?[\d.]+)f?, C\d\d_Z1 = (-?[\d.]+)", s)
    if m: x0, x1, z0, z1 = map(float, m.groups()); strips.append(box(x0, z0, x1, z1))
built = unary_union(strips); TM, TR, TW = STRtree(masses), STRtree(roads), STRtree(waters)
def share(p, tree, src):
    g = [src[i].intersection(p) for i in tree.query(p)]
    return unary_union([x for x in g if x.area > 0]).area / p.area if g else 0
seen, miss, why = set(), [], {}
for f in sorted(glob.glob(os.path.join(ROOT, "data/gtams/*_osm.json"))):
    d = json.load(open(f))
    for e in d.get("elements", []) if isinstance(d, dict) else d:
        if not isinstance(e, dict): continue
        t = e.get("tags") or {}; g = e.get("geometry") or []
        if not t.get("building") or e["id"] in seen or len(g) < 4 or e.get("type") != "way": continue
        seen.add(e["id"])
        if t["building"] in ("houseboat", "roof", "bridge", "no", "canopy", "ruins", "construction") or str(t.get("layer", "0")).startswith("-") or t.get("location") == "underground": continue
        p = Polygon([A01.xz(q["lat"], q["lon"]) for q in g]).buffer(0)
        if p.geom_type != "Polygon" or p.area < 25 or not built.contains(p.representative_point()) or p.intersects(NIEUWMARKT): continue
        m = share(p, TM, masses)
        if m > .25: continue
        r, w = share(p, TR, roads), share(p, TW, waters)
        k = "on a street" if r > .12 else "in the water" if w > .05 else "missing"
        why[k] = why.get(k, 0) + 1
        if k == "missing": miss.append((e["id"], t, p))
print(why, "missing area", round(sum(p.area for _, _, p in miss)), "m2")
cl = unary_union([p.buffer(6) for *_, p in miss]); L = []
for c in getattr(cl, "geoms", [cl]):
    q = [p for *_, p in miss if p.intersects(c)]; L.append((sum(p.area for p in q), len(q), round(c.centroid.x), round(c.centroid.y)))
for a, n, x, z in sorted(L, reverse=True)[:45]: print(f"{a:7.0f} m2 {n:3d} buildings at ({x}, {z})")
print(len(L), "places")
if "--bake" not in sys.argv: sys.exit()
from gtams_heights import guess, GUESS
greens = [Polygon([A01.xz(q["lat"], q["lon"]) for q in e["geometry"]]).buffer(0) for f in glob.glob(os.path.join(ROOT, "data/gtams/*greens*osm.json")) for e in json.load(open(f)).get("elements", [])
          if (e.get("tags") or {}).get("leisure") == "park" and len(e.get("geometry") or []) > 3]
LEAVE = {741634696, 57857054, 940729263, 266648771, 266934461, 266934434}  # inside Centraal and Industria, the squares, a wall of the Oudezijds; the Vondelparkpaviljoen, with a path through i, 276234718}  # the block at the Bos en Lommerplein corridor mouth: an open pathway to the plaza (user report 2026-12-31), not a shop block
rows, names = [], []
clear = lambda p: unary_union([roads[i] for i in TR.query(p)] + [masses[i] for i in TM.query(p)]).buffer(.3)
taken = []
for i, t, p in sorted(miss, key=lambda m: m[0]):
    if i in LEAVE: continue
    q = p.difference(clear(p)).difference(unary_union([x for x in taken if x.intersects(p)])).buffer(-.4).buffer(.4, join_style=2)
    for g in getattr(q, "geoms", [q]):
        if g.is_empty or g.area < max(20, p.area * .2): continue
        g = Polygon(g.exterior).simplify(.12)
        pts = [(round(x, 3), round(z, 3)) for x, z in g.exterior.coords[:-1]]
        pts = pts if g.exterior.is_ccw else pts[::-1]
        h = guess(t, g.area, any(k.contains(g.representative_point()) for k in greens))
        if h == GUESS and g.area > 1500: h = 9.0  # a market hall, a depot
        try: tri = A01.earclip(pts)
        except Exception as e: print("skipped", i, e); continue
        if len(tri) != len(pts) - 2: print("odd triangles", i, len(pts), len(tri))
        c = g.representative_point(); taken.append(g); rows.append((i, pts, tri, h, c))
with open(OUT, "w") as f:
    f.write("// Real buildings (OSM, (c) OpenStreetMap contributors) that fell between two strips. tools/find_missing_buildings.py --bake. Do not edit.\n")
    for k, (i, p, t, h, c) in enumerate(rows):
        f.write(f"static const vec2 FILL_MASS_{k}[] = {{" + ", ".join(f"{{{x:.3f}f, {z:.3f}f}}" for x, z in p) + "};\n")
        f.write(f"static const int FILL_MASS_{k}_TRI[][3] = {{" + ", ".join("{%d, %d, %d}" % tuple(q) for q in t) + "};\n")
    f.write("static const GtamsMass FILL_MASSES[] = {\n")
    for k, (i, p, t, h, c) in enumerate(rows): f.write(f"    {{FILL_MASS_{k}, {len(p)}, FILL_MASS_{k}_TRI, {len(t)}, {h:.2f}f, {c.x:.3f}f, {c.y:.3f}f, {i % 97}}},\n")
    f.write(f"}};\nstatic const int FILL_MASSES_N = {len(rows)};\n")
print(f"fill: {len(rows)} buildings")
