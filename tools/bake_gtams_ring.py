#!/usr/bin/env python3
"""The A10 ring road: a closed structure on its embankment (nobody can drive on it), from OSM's motorway lines. It climbs away from the
Bos en Lommerplein, where buildings stand over it, dips under the Jan van Galenstraat, and crosses the streets on viaducts. Output: src/gtams/ring_data.inc, drawn by ring.inc.
After a new strip that touches the A10: widen AREA, add its viaducts to DECKS and run again. Offline; needs shapely."""
import glob, json, math, os, re, sys
from shapely.geometry import LineString, Point, Polygon, box
from shapely.ops import unary_union
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, os.path.join(ROOT, "tools"))
import bake_gtams_a01 as A01
AREA = unary_union([box(-3920, -800, -3120, -320), box(-4720, -480, -3860, 480)])  # the strips built so far that the road runs through
PLEINS = [(-604, -545), (12, 97)]        # no road drawn between these: the square, and the Jan van Galenstraat, lie on top of it
RAMP = [(-715, 5.8), (-622, 0.1), (-530, 0.1), (-345, 5.8), (-215, 5.8), (-70, 0.1), (165, 0.1), (318, 5.8)]  # (z, height): level outside, straight between
DECKS = [(-762, -738), (-330, -256), (334, 404)]  # open underneath: Leeuwendalersweg, Erasmusgracht, Jan Evertsenstraat and its canal
STEP = 20.0

def height(z):
    if z <= RAMP[0][0]: return RAMP[0][1]
    for (a, h), (b, k) in zip(RAMP, RAMP[1:]):
        if z <= b: return h + (k - h) * (z - a) / (b - a)
    return RAMP[-1][1]

ways, seen = [], set()
for f in sorted(glob.glob(os.path.join(ROOT, "data/gtams/c*_osm.json"))):
    d = json.load(open(f))
    for e in d.get("elements", []) if isinstance(d, dict) else d:
        t = e.get("tags") or {} if isinstance(e, dict) else {}
        if t.get("highway") not in ("motorway", "motorway_link") or e["id"] in seen or len(e.get("geometry") or []) < 2: continue
        l = LineString([A01.xz(p["lat"], p["lon"]) for p in e["geometry"]])
        if l.intersects(AREA): seen.add(e["id"]); ways.append((e["id"], int(t.get("lanes", 1)), l))
ways.sort(key=lambda w: w[0])
masses = []
for f in sorted(glob.glob(os.path.join(ROOT, "src/gtams/*_data.inc"))):
    if "ring_data" in f: continue
    for m in re.finditer(r"static const vec2 \w+MASS_\d+\[\] = \{(.*?)\};", open(f).read(), re.S):
        p = Polygon([(float(a), float(b)) for a, b in re.findall(r"\{(-?[\d.]+)f?,\s*(-?[\d.]+)f?\}", m[1])]).buffer(0)
        if p.intersects(AREA): masses.append(p)
houses = unary_union(masses)
road = unary_union([l.buffer(n * 1.75 + 1.4, cap_style=2) for _, n, l in ways]).buffer(4, join_style=2).buffer(-4, join_style=2)
road = road.intersection(AREA).difference(unary_union([box(-9999, a, 9999, b) for a, b in PLEINS])).difference(houses.buffer(.35, join_style=2))
road = unary_union([Polygon(g.exterior) for g in getattr(road, "geoms", [road]) if g.area > 60]).simplify(.15)
cuts = sorted({AREA.bounds[1], AREA.bounds[3], *[z for p in PLEINS for z in p], *[z for z, _ in RAMP], *[z for d in DECKS for z in d]})
zs = []
for a, b in zip(cuts, cuts[1:]):
    n = max(1, math.ceil((b - a) / STEP)); zs += [a + (b - a) * i / n for i in range(n)]
zs.append(cuts[-1])
slabs, edges = [], []
for a, b in zip(zs, zs[1:]):
    g = road.intersection(box(-9999, a, 9999, b))
    deck = any(d[0] <= a and b <= d[1] for d in DECKS)
    for p in getattr(g, "geoms", [g]):
        if p.geom_type != "Polygon" or p.area < 4: continue
        pts = [(round(x, 3), round(y, 3)) for x, y in p.exterior.coords[:-1]]
        if not p.exterior.is_ccw: pts.reverse()
        slabs.append((pts, A01.earclip(pts), deck, max(height(a), height(b))))
        for u, v in zip(pts, pts[1:] + pts[:1]):
            if math.dist(u, v) < .05: continue
            mid = Point((u[0] + v[0]) / 2, (u[1] + v[1]) / 2)
            dx, dy = (v[1] - u[1]) / math.dist(u, v), (u[0] - v[0]) / math.dist(u, v)  # outward
            beyond = Point(mid.x + dx * .3, mid.y + dy * .3)
            if road.contains(beyond):
                other = any(d[0] < beyond.y < d[1] for d in DECKS)
                if other and not deck: edges.append((u, v, 2))   # the abutment beside an opening
                continue
            kind = 3 if houses.distance(mid) < .6 or any(abs(mid.y - z) < .3 for z in PLEINS[1]) else 1 if deck else 0  # a tunnel mouth, the deck's side, a wall
            edges.append((u, v, kind))
marks = []
for _, n, l in ways:
    for k in range(n + 1):
        o = l.offset_curve((k - n / 2) * 3.5).intersection(road.buffer(-.6))
        for g in getattr(o, "geoms", [o]):
            if g.geom_type == "LineString" and g.length > 6:
                g = g.segmentize(12); marks.append((list(g.coords), 0 if k in (0, n) else 1))
piers = []
for a, b in DECKS:
    for z in (a + 4, b - 4):
        for g in getattr(c := road.intersection(LineString([(-9999, z), (9999, z)])), "geoms", [c]):
            x0, _, x1, _ = g.bounds; n = max(1, round((x1 - x0) / 9)); piers += [(x0 + (x1 - x0) * (i + .5) / n, z) for i in range(n)]
mids = [l for _, n, l in ways if n >= 3 and l.length > 30]
lamps = [p for l in mids for p in [l.interpolate(d) for d in range(15, int(l.length), 50)] if road.buffer(-3).contains(p)]
keep = []
for p in lamps:
    if all(p.distance(q) > 40 for q in keep): keep.append(p)
with open(os.path.join(ROOT, "src/gtams/ring_data.inc"), "w") as f:
    f.write("// The A10 (OSM, (c) OpenStreetMap contributors), baked by tools/bake_gtams_ring.py. Drawn by ring.inc. Do not edit.\n")
    for i, (p, t, _, _) in enumerate(slabs):
        f.write(f"static const vec2 RING_{i}[] = {{" + ", ".join(f"{{{x:.3f}f, {y:.3f}f}}" for x, y in p) + "};\n")
        f.write(f"static const int RING_{i}_T[][3] = {{" + ", ".join("{%d, %d, %d}" % tuple(q) for q in t) + "};\n")
    f.write("static const GtamsMass RING_MASSES[] = {  // the height is the top of the screens; stage 1: a deck, open underneath\n")
    solid = [i for i, s in enumerate(slabs) if not s[2]]; order = solid + [i for i, s in enumerate(slabs) if s[2]]
    for i in order:
        p, t, d, h = slabs[i]; c = Polygon(p).representative_point()
        f.write(f"    {{RING_{i}, {len(p)}, RING_{i}_T, {len(t)}, {h + 3.1:.2f}f, {c.x:.3f}f, {c.y:.3f}f, {i}, {int(d)}}},\n")
    f.write(f"}};\nstatic const int RING_ALL_N = {len(slabs)}, RING_MASSES_N = {len(solid)};  // the decks come last: a street runs under them\n")
    f.write("struct GtamsRingEdge { vec2 a, b; int kind; };  // 0 wall, 1 deck side, 2 abutment, 3 tunnel mouth\nstatic const GtamsRingEdge RING_EDGES[] = {\n")
    for u, v, k in edges: f.write(f"    {{{{{u[0]:.3f}f, {u[1]:.3f}f}}, {{{v[0]:.3f}f, {v[1]:.3f}f}}, {k}}},\n")
    f.write("};\nstatic const vec3 RING_MARKS[] = {  // lines on the road; z of the vector: 0 solid, 1 dashed, -1 the line ends here\n")
    for c, k in marks: f.write("    " + ", ".join(f"{{{x:.2f}f, {y:.2f}f, {-1 if i == len(c) - 1 else k}}}" for i, (x, y) in enumerate(c)) + ",\n")
    f.write("};\nstatic const vec2 RING_PIERS[] = {" + ", ".join(f"{{{x:.2f}f, {y:.2f}f}}" for x, y in piers) + "};\n")
    f.write("static const vec2 RING_LAMPS[] = {" + ", ".join(f"{{{p.x:.2f}f, {p.y:.2f}f}}" for p in keep) + "};\n")
    f.write("static float gtamsRingY(float z) {\n")
    f.write(f"  if (z <= {RAMP[0][0]:.1f}f) return {RAMP[0][1]:.2f}f;\n")
    for (a, h), (b, k) in zip(RAMP, RAMP[1:]): f.write(f"  if (z <= {b:.1f}f) return {h:.2f}f + (z - {a:.1f}f) * {(k - h) / (b - a):.6f}f;\n")
    f.write(f"  return {RAMP[-1][1]:.2f}f;\n}}\n")
print(f"ring: {len(ways)} OSM ways, {len(slabs)} slabs ({len(slabs) - len(solid)} decks), {len(edges)} edges, {len(marks)} lines, {len(piers)} piers, {len(keep)} lamps, {road.area:.0f} m2")
