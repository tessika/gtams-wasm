#!/usr/bin/env python3
"""The ring railway and metro 50 west of the A10, on their dyke: OSM tracks ((c) OpenStreetMap contributors, data/gtams/rail_west_osm.json)
-> src/gtams/dyke_data.inc, drawn by dyke.inc. Streets of the built strips pass under it: the baker finds them and leaves a deck there.
Re-run after every strip the line runs through (x -4550 to -4100). Offline; needs shapely."""
import glob, json, math, os, re, sys
from shapely.geometry import LineString, Point, Polygon, box
from shapely.ops import linemerge, unary_union
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, os.path.join(ROOT, "tools"))
import bake_gtams_a01 as A01
D = lambda *p: os.path.join(ROOT, *p)
H, SLOPE, ZONE = 5.4, 6.5, box(-4580, -1700, -4100, 500)
STATIONS = ["De Vlugtlaan", "Jan van Galenstraat"]  # their boards: tMetroAt[4], [5] (gtams.cpp)
strips = []
for f in glob.glob(D("data/gtams/*_sources.json")):
    q = json.load(open(f)).get("strip")
    if isinstance(q, dict): strips.append(box(q["x0"], q["z0"], q["x1"], q["z1"]))
built = unary_union(strips).intersection(ZONE)
lines, metro, plat = [], [], []
for e in json.load(open(D("data/gtams/rail_west_osm.json")))["elements"]:
    t, g = e["tags"], [A01.xz(p["lat"], p["lon"]) for p in e.get("geometry", [])]
    if t.get("railway") in ("rail", "subway"): (metro if t["railway"] == "subway" else lines).append(LineString(g))
    elif t.get("railway") == "platform" and t.get("name") in STATIONS and Polygon(g).intersects(built): plat.append((STATIONS.index(t["name"]), Polygon(g)))
names, plat = zip(*sorted(plat, key=lambda p: p[0]))
water, mass, ways = [], [], []
for f in glob.glob(D("src/gtams/*_data.inc")):
    if "dyke_data" in f: continue
    s = open(f).read()
    P = {m[1]: [(float(a), float(b)) for a, b in re.findall(r"\{(-?[\d.]+)f?, (-?[\d.]+)f?\}", m[2])] for m in re.finditer(r"static const vec2 (\w+)\[\] = \{([^;]*)\};", s)}
    P = {n: p for n, p in P.items() if len(p) > 1 and LineString(p).intersects(ZONE)}
    for n, p in P.items():
        if len(p) < 3: continue
        if "WATER" in n: water.append(Polygon(p).buffer(0))
        elif "MASS" in n and "GREEN" not in n: mass.append(Polygon(p).buffer(0))
    for m in re.finditer(r"\{(\w*WAY_\d+), \w+, ([\d.]+)f, (-?[\d.]+)f, (\d)", s):
        if m[1] in P:
            o, c = float(m[3]), LineString(P[m[1]])
            ways.append((c.parallel_offset(abs(o), "left" if o > 0 else "right") if abs(o) > .01 else c).buffer(float(m[2]) / 2, cap_style=2))
water, mass, ways = map(unary_union, (water, mass, ways))
crown = unary_union([l.buffer(2.7) for l in lines + metro] + [p.buffer(.6) for p in plat]).buffer(5).buffer(-5).intersection(built).difference(mass.buffer(.5)).simplify(.25)
crown = unary_union([Polygon(g.exterior) for g in getattr(crown, "geoms", [crown]) if g.area > 150])
under = unary_union([ways.buffer(.8), water]).intersection(crown.buffer(.5)).buffer(5)
decks = []
for g in getattr(under, "geoms", [under]):
    if g.is_empty or g.area < 90: continue
    a, b = g.bounds[1] + 2.5, g.bounds[3] - 2.5
    decks.append([a, b])
decks.sort(); merged = []
for a, b in decks:
    if merged and a < merged[-1][1] + 8: merged[-1][1] = max(b, merged[-1][1])
    else: merged.append([a, b])
decks = merged
isdeck = lambda z: any(a <= z <= b for a, b in decks)
stop = unary_union([ways.buffer(.5), mass.buffer(.4), water.buffer(.4)])
# the slope: out from the crown's edge as far as there is room
skirt, quads = [], []
for g in getattr(crown, "geoms", [crown]):
    r = list(g.exterior.segmentize(6).coords)[:-1]; n = len(r)
    if not g.exterior.is_ccw: r.reverse()
    foot = []
    for i in range(n):
        a, b = r[i - 1], r[(i + 1) % n]; L = math.dist(a, b) or 1; o = ((b[1] - a[1]) / L, (a[0] - b[0]) / L); p = r[i]
        ray = LineString([p, (p[0] + o[0] * SLOPE, p[1] + o[1] * SLOPE)]); hit = ray.intersection(stop)
        d = SLOPE if hit.is_empty else max(.25, Point(p).distance(hit) - .1)
        if not built.buffer(-.5).contains(Point(p)): d = .02
        foot.append((p[0] + o[0] * d, p[1] + o[1] * d))
    for i in range(n):
        j = (i + 1) % n; a, b = r[i], r[j]
        cut = sorted({0, 1, *[t for z in sum(decks, []) if (b[1] - a[1]) and 0 < (t := (z - a[1]) / (b[1] - a[1])) < 1]})
        at = lambda u, v, t: (u[0] + (v[0] - u[0]) * t, u[1] + (v[1] - u[1]) * t)
        for s, t in zip(cut, cut[1:]):
            q = [at(a, b, s), at(a, b, t), at(foot[i], foot[j], t), at(foot[i], foot[j], s)]
            k = int(isdeck((q[0][1] + q[1][1]) / 2)); skirt.append((*q, k))
            if not k and (p := Polygon(q)).is_valid and p.area > .02: quads.append(p)
body = unary_union([crown] + quads).buffer(.02).simplify(.1)
cuts = sorted({built.bounds[1], built.bounds[3], *sum(decks, [])}); zs = []
for a, b in zip(cuts, cuts[1:]):
    n = max(1, math.ceil((b - a) / 20)); zs += [a + (b - a) * i / n for i in range(n)]
zs.append(cuts[-1])
def pieces(shape, want):
    out = []
    for a, b in zip(zs, zs[1:]):
        if isdeck((a + b) / 2) != want: continue
        g = shape.intersection(box(-9999, a, 9999, b))
        for p in getattr(g, "geoms", [g]):
            if p.geom_type != "Polygon" or p.area < 3: continue
            pts = [(round(x, 3), round(y, 3)) for x, y in p.exterior.coords[:-1]]
            if not p.exterior.is_ccw: pts.reverse()
            out.append((pts, A01.earclip(pts)))
    return out
solid, top, deck = pieces(body, False), pieces(crown, False), pieces(crown, True)
piers, ends = [], []
for a, b in decks:
    for z in (a, b):  # the abutments
        c = crown.intersection(LineString([(-9999, z), (9999, z)]))
        for g in getattr(c, "geoms", [c]):
            if g.length > 1: ends.append((g.bounds[0], g.bounds[2], z, 1 if z == a else -1))
    for z in [a + (b - a) * k / 3 for k in (1, 2)] if b - a > 30 else []:
        c = crown.intersection(LineString([(-9999, z), (9999, z)]))
        for g in getattr(c, "geoms", [c]):
            n = max(1, round(g.length / 7))
            for i in range(n):
                p = g.interpolate((i + .5) / n, normalized=True)
                if ways.distance(p) > .7 and water.distance(p) > .5 and mass.distance(p) > 1: piers.append((p.x, p.y))
def track(ls, kind):
    m = linemerge(unary_union(ls)).intersection(crown.buffer(-1)); out = []
    for l in getattr(m, "geoms", [m]):
        if l.length > 15: out.append((list(l.simplify(.1).segmentize(10).coords), kind, l))
    return out
tracks = track(lines, 0) + track(metro, 1)
cars, used = [], []
for kind, want, at in ((1, 2, 0), (1, 1, 1), (0, 2, 0)):  # standing trains: metros at the platform, trains further on
    for _, k, l in sorted(tracks, key=lambda t: -t[2].length):
        if k != kind or want == 0: continue
        n, C = (3, 19.5) if kind else (4, 26.4); L = n * C
        s0 = l.project(plat[at].centroid) - L / 2 if kind else 12
        while s0 + L < l.length:
            t = [(l.interpolate(s0 + C * i), l.interpolate(s0 + C * (i + 1) - .7)) for i in range(n)]; b = LineString([p for c in t for p in c])
            if s0 > 0 and all(b.distance(u) > 4 for u in used): used.append(b); cars += [(c, i, n, kind) for i, c in enumerate(t)]; want -= 1; break
            if kind: break
            s0 += 25
F = lambda v: f"{v:.2f}f"; V = lambda p: f"{{{p[0]:.3f}f, {p[1]:.3f}f}}"
with open(D("src/gtams/dyke_data.inc"), "w") as f:
    f.write("// The ring railway's dyke (OSM, (c) OpenStreetMap contributors). tools/bake_gtams_dyke.py. Do not edit.\n")
    f.write(f"static const float DYKE_H = {H}f;\n")
    for tag, S in (("SOLID", solid), ("TOP", top), ("DECK", deck)):
        for i, (p, t) in enumerate(S):
            f.write(f"static const vec2 DYKE_{tag}_{i}[] = {{" + ", ".join(map(V, p)) + "};\n")
            f.write(f"static const int DYKE_{tag}_{i}_T[][3] = {{" + ", ".join("{%d, %d, %d}" % tuple(q) for q in t) + "};\n")
        f.write(f"static const GtamsMass DYKE_{tag}S[] = {{\n")
        for i, (p, t) in enumerate(S):
            c = Polygon(p).representative_point(); f.write(f"    {{DYKE_{tag}_{i}, {len(p)}, DYKE_{tag}_{i}_T, {len(t)}, {H:.2f}f, {c.x:.3f}f, {c.y:.3f}f, {i}, 0}},\n")
        f.write(f"}};\nstatic const int DYKE_{tag}S_N = {len(S)};\n")
    f.write("struct GtamsDykeEdge { vec2 a, b, fb, fa; int deck; };  // the crown's edge, and the foot of the slope under it\nstatic const GtamsDykeEdge DYKE_EDGES[] = {\n")
    for a, b, c, d, k in skirt: f.write(f"    {{{V(a)}, {V(b)}, {V(c)}, {V(d)}, {k}}},\n")
    f.write("};\nstatic const vec4 DYKE_ENDS[] = {" + ", ".join(f"{{{a:.2f}f, {b:.2f}f, {z:.2f}f, {s}}}" for a, b, z, s in ends) + "};  // x from, to, z, which way the deck lies\n")
    f.write("static const vec2 DYKE_PIERS[] = {" + ", ".join(map(V, piers)) + "};\n")
    f.write("static const vec3 DYKE_TRACKS[] = {  // z of the vector: 0 train, 1 metro, -1 the track ends here\n")
    for c, k, _ in tracks: f.write("    " + ", ".join(f"{{{x:.2f}f, {y:.2f}f, {-1 if i == len(c) - 1 else k}}}" for i, (x, y) in enumerate(c)) + ",\n")
    f.write("};\nstruct GtamsDykeCar { vec2 a, b; int i, n, metro; };\nstatic const GtamsDykeCar DYKE_CARS[] = {\n")
    for (a, b), i, n, k in cars: f.write(f"    {{{V((a.x, a.y))}, {V((b.x, b.y))}, {i}, {n}, {k}}},\n")
    f.write("};\n")
    f.write("struct GtamsDykePlatform { vec2 a, b; float w; int board; };  // the middle line, the width\nstatic const GtamsDykePlatform DYKE_PLATFORMS[] = {\n")
    for k, r in zip(names, plat):
        q = list(r.minimum_rotated_rectangle.exterior.coords)
        a, b = ((q[0][0] + q[3][0]) / 2, (q[0][1] + q[3][1]) / 2), ((q[1][0] + q[2][0]) / 2, (q[1][1] + q[2][1]) / 2); w = math.dist(q[0], q[3])
        if math.dist(q[0], q[1]) < w: a, b, w = ((q[0][0] + q[1][0]) / 2, (q[0][1] + q[1][1]) / 2), ((q[2][0] + q[3][0]) / 2, (q[2][1] + q[3][1]) / 2), math.dist(q[0], q[1])
        f.write(f"    {{{V(a)}, {V(b)}, {w:.2f}f, {k}}},\n")
    f.write("};\n")
print("dyke: decks", [[round(v) for v in d] for d in decks], f"{len(solid)} solid {len(deck)} deck slabs, {len(skirt)} edges, {len(tracks)} tracks, {len(cars)} cars, {len(piers)} piers, crown {crown.area:.0f} m2, platform width {w:.1f}")
