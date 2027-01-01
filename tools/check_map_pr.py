#!/usr/bin/env python3
"""Checks a map PR: is every new strip complete, connected and harmless to what is already built?

  python3 tools/check_map_pr.py [--base origin/main]   check what this branch changes
  python3 tools/check_map_pr.py --unit C32             check one built strip as if it were new
Runs in GitHub Actions on every PR (.github/workflows/map-checks.yml). FAIL lines block the PR; WARN lines
must be explained in it. Add a rule here for every new kind of mistake found. Needs shapely.

A PR that adds no new strip (engine, tools, docs) is not a strip PR: the hard rules still apply (no
deleted files, never the web bundle, no edits to built-zone data) but the "a strip only adds" line
limits and the shared-file warnings are for strip PRs only.
"""
import argparse, collections, glob, json, math, os, re, subprocess, sys
from shapely.geometry import LineString, Point, Polygon, box
from shapely.ops import unary_union
from shapely.strtree import STRtree
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
fails, warns = [], []
def FAIL(rule, msg): fails.append(f"FAIL {rule}: {msg}")
def WARN(rule, msg): warns.append(f"WARN {rule}: {msg}")
def git(*a): return subprocess.run(["git", *a], cwd=ROOT, capture_output=True, text=True)
CAR = (0, 3, 4)

# ---- the baked data -------------------------------------------------------------------------------
PT = re.compile(r"\{(-?[\d.]+)f?,\s*(-?[\d.]+)f?\}")
class Unit: pass
def load(tag):
    f = {"BASE": "base"}.get(tag, tag.lower()); p = os.path.join(ROOT, f"src/gtams/{f}_data.inc")
    s = open(p, encoding="utf-8").read(); u = Unit(); u.tag = tag
    P = {m[1]: [(float(a), float(b)) for a, b in PT.findall(m[2])] for m in re.finditer(r"static const vec2 (\w+)\[\] = \{(.*?)\};", s, re.S)}
    u.ways = [(m[1], P[m[1]], float(m[2]), float(m[3]), int(m[4]), m[5]) for m in re.finditer(r'\{(\w*WAY_\d+), \w+, ([\d.]+)f, (-?[\d.]+)f, (\d), "([^"]*)"', s)]
    u.bridges = [(m[1], P[m[1]], float(m[2])) for m in re.finditer(r"\{(\w*BRIDGE_\d+), \w+, ([\d.]+)f, [\d.]+f\}", s)]
    u.waters = [(n, p) for n, p in P.items() if re.search(r"WATER_\d+$", n) and len(p) >= 3]
    u.masses = [(m[1], P[m[1]], float(m[2])) for m in re.finditer(r"\{(\w*MASS_\d+), \w+, \w+, \w+, (?:\.h = )?([\d.]+)f", s) if len(P.get(m[1], [])) >= 3]
    return u
def strip_of(tag):
    if tag == "BASE": return (-320.0, 320.0, -340.0, 360.0)
    try: s = json.load(open(os.path.join(ROOT, f"data/gtams/{tag.lower()}_sources.json"))).get("strip")
    except OSError: return None
    return (s["x0"], s["x1"], s["z0"], s["z1"]) if s else None
def poly(p):
    g = Polygon(p); return g if g.is_valid else g.buffer(0)
def all_tags(): return ["BASE"] + sorted(os.path.basename(f)[:3].upper() for f in glob.glob(os.path.join(ROOT, "src/gtams/c[0-9][0-9]_data.inc")))
def at(p, n=5): return f"({p[0]:.0f}, {p[1]:.0f})"


# ---- 1. nothing that exists is touched ---------------------------------------------------------------
NEW_OK = re.compile(r"^(src/gtams/c\d\d_(data|kit)\.inc|tools/bake_gtams_c\d\d\.py|data/gtams/c\d\d_(osm|rel_osm|sources)\.json|docs/briefs/C-\d\d\.md|DEV-C\d\d\.md)$")
ADD_ONLY = {"src/gtams/query.inc": 6, "src/gtams.cpp": 40, "src/gtams/travel.inc": 6, "src/gtams/transit.inc": 25, "src/gtams/metro_kit.inc": 12, "src/gtams/landmarks_registry.inc": 12,
            "src/gtams/landmarks.inc": 400, "src/gtams/kit.inc": 12, "data/gtams/retail_placements.json": 3000, "src/gtams/retail.inc": 3000, "data/gtams/zones.json": 8, "src/gtams/zones_data.inc": 8,
            "MAP_EXTEND.md": 40, "tools/gtams_place.py": 2, "tools/bake_gtams_greens.py": 2, "tools/harness/kit_stub.h": 10, "src/gtams/greens_data.inc": 10 ** 6, "data/gtams/greens_ext_osm.json": 10 ** 6}
MAY_REPLACE = {"src/gtams.cpp": 2, "tools/gtams_place.py": 1, "tools/bake_gtams_greens.py": 1, "data/gtams/zones.json": 8, "src/gtams/zones_data.inc": 8, "MAP_EXTEND.md": 4, "src/gtams/retail.inc": 2, "src/gtams/kit.inc": 0,
               "src/gtams/greens_data.inc": 10 ** 6}  # lines a PR may change (the map bounds line, its zone row)
def changed_files(base):
    mb = git("merge-base", base, "HEAD").stdout.strip()
    if not mb: sys.exit(f"check_map_pr: cannot find {base}")
    ents = []
    for l in git("diff", "--name-status", "--no-renames", mb).stdout.splitlines() + ["A\t" + f for f in git("ls-files", "-o", "--exclude-standard", "src", "tools", "data", "docs").stdout.split()]:
        st, f = l.split("\t", 1)
        if f.startswith(".claude") or "/.claude/" in f: continue
        ents.append((st, f))
    # A strip PR is one that adds a new strip's data file. Only then do the strip bookkeeping rules
    # ("a strip only adds", the shared-file line limits, the warnings) apply. Any other PR (engine,
    # tools, docs) is judged by the hard rules below and by the gates that run after this script.
    new = [os.path.basename(f)[:3].upper() for st, f in ents if st == "A" and NEW_OK.match(f) and f.endswith("_data.inc")]
    strip = bool(new)
    for st, f in ents:
        if st == "A" and NEW_OK.match(f):
            continue
        elif st == "A":
            if strip: WARN("files", f"new file outside the strip's own set: {f}")
        elif st == "D": FAIL("existing files", f"{f} deleted")
        elif f.startswith("web/"): FAIL("existing files", f"{f}: never commit the bundle, the maintainer builds it")
        elif re.match(r"src/gtams/.*_data\.inc|data/gtams/c\d\d_", f) and f not in ADD_ONLY: FAIL("existing zones", f"{f} belongs to a built zone and was changed: restore it (git checkout origin/main -- {f})")
        elif strip and f in ADD_ONLY:
            n = git("diff", "--numstat", mb, "--", f).stdout.split()
            add, rem = int(n[0]), int(n[1])
            if rem > MAY_REPLACE.get(f, 0): FAIL("existing files", f"{f}: {rem} existing lines removed or changed (at most {MAY_REPLACE.get(f, 0)}); a strip only adds")
            if add > ADD_ONLY[f]: WARN("existing files", f"{f}: {add} lines added, expected at most {ADD_ONLY[f]}")
        elif strip: WARN("files", f"{f} changed: a strip PR should not need this")
    if new:  # the maps, the wall and the gates are core: they follow GTAMS_UNITS by themselves, a strip never edits them
        for f in git("diff", "--name-only", mb).stdout.split():
            if f in CORE or (f.startswith("tools/harness/") and f not in ADD_ONLY): FAIL("core", f"{f} is part of the game's core: a strip PR must not change it, new strips appear on the maps by themselves")
    return sorted(set(new))
CORE = {"src/gtams/chart.inc", "web/index.html", "tools/check_map_pr.py", "tools/new_strip.py", ".github/workflows/map-checks.yml"}


# ---- 2. the strip itself ------------------------------------------------------------------------------
def check(tag):
    u, S = load(tag), strip_of(tag)
    if not S: FAIL("strip", f"data/gtams/{tag.lower()}_sources.json has no strip"); return
    x0, x1, z0, z1 = S; B = box(x0, z0, x1, z1); O = [load(t) for t in all_tags() if t != tag]
    R = {t: strip_of(t) for t in all_tags() if t != tag}
    print(f"== {tag} x [{x0:.0f}, {x1:.0f}] z [{z0:.0f}, {z1:.0f}]: {len(u.ways)} ways, {len(u.bridges)} bridges, {len(u.waters)} waters, {len(u.masses)} buildings")
    for t, r in R.items():
        if r and min(x1, r[1]) - max(x0, r[0]) > 0 and min(z1, r[3]) - max(z0, r[2]) > 0: FAIL("overlap", f"the strip overlaps {t} {r}")
    reg = open(os.path.join(ROOT, "src/gtams/query.inc"), encoding="utf-8").read(); rows = re.findall(r'\{"(\w+)", (\d+),', reg)
    slots = collections.Counter(n for _, n in rows)
    if tag not in [t for t, _ in rows]: FAIL("hook", f"{tag} has no row in GTAMS_UNITS: run python3 tools/new_strip.py hook {tag}")
    for n, c in slots.items():
        if c > 1: FAIL("hook", f"slot {n} is used {c} times")
    g = open(os.path.join(ROOT, "src/gtams.cpp"), encoding="utf-8").read()
    if tag != "BASE":
        for what, n in ((f"k.gtams{tag}Near(", 2), (f"k.gtams{tag}Far(", 1), (f'"gtams/{tag.lower()}_data.inc"', 1), (f'"gtams/{tag.lower()}_kit.inc"', 1)):
            if g.count(what) != n: FAIL("hook", f"src/gtams.cpp has {g.count(what)} x {what} (needs {n}): use tools/new_strip.py hook, not hand edits")
    b = [float(v) for v in re.search(r"static constexpr float MAP_X0 = (-?\d+), MAP_X1 = (-?\d+), MAP_Z0 = (-?\d+), MAP_Z1 = (-?\d+);", g).groups()]
    if x0 < b[0] or x1 > b[1] or z0 < b[2] or z1 > b[3]: FAIL("hook", "the strip lies outside MAP_X0..MAP_Z1: python3 tools/new_strip.py hook sets the bounds")
    A = [r for r in [S, *R.values()] if r]; want = [min(r[0] for r in A), max(r[1] for r in A), min(r[2] for r in A), max(r[3] for r in A)]
    if b != want: FAIL("hook", f"MAP_X0..MAP_Z1 are {b}, but the built strips span {want}: do not type them, python3 tools/new_strip.py hook sets them")

    # sizes and shapes
    for n, p, w, o, k, nm in u.ways:
        if not 1.2 <= w <= 16: FAIL("sizes", f"{n} {nm} is {w} m wide")
        if not all(math.isfinite(c) for q in p for c in q): FAIL("sizes", f"{n} has broken coordinates")
        if len(p) > 1 and not LineString(p).intersects(B.buffer(12)): FAIL("sizes", f"{n} {nm} at {at(p[0])} lies outside the strip")
    for n, p, w in u.bridges:
        L = LineString(p).length if len(p) > 1 else 0
        if not 1.5 <= w <= 35 or not 2 <= L <= 130: FAIL("bridges", f"{n} at {at(p[0])} is {w} m wide and {L:.0f} m long")
    M = []
    for n, p, h in u.masses:
        q = poly(p)
        if not 2.5 <= h <= 110: FAIL("sizes", f"{n} at {at(p[0])} is {h} m high")
        if q.area < 6: WARN("sizes", f"{n} at {at(p[0])} is only {q.area:.0f} m2")
        if q.area > 30000: FAIL("sizes", f"{n} at {at(p[0])} covers {q.area:.0f} m2")
        if not q.intersects(B.buffer(8)): FAIL("sizes", f"{n} at {at(p[0])} lies outside the strip")
        M.append((n, q))

    # buildings: not in each other, not in a neighbour's, not in water, not on a street
    T = STRtree([q for _, q in M]) if M else None; stacked = 0
    def clash(name, q, tree, items, own=False):
        for i in tree.query(q):
            m, r = items[i]
            if own and m <= name: continue
            a = q.intersection(r).area
            if a > max(6, .25 * min(q.area, r.area)): yield m, a
    for n, q in M:
        for m, a in clash(n, q, T, M, True): stacked += 1; stacked <= 6 and WARN("buildings", f"{n} and {m} overlap by {a:.0f} m2 near {at(q.centroid.coords[0])}")
    ext = [(m, poly(p)) for o in O for m, p, _ in o.masses if strip_of(o.tag) or o.tag == "BASE"]; ET = STRtree([q for _, q in ext])
    for n, q in M:
        for m, a in clash(n, q, ET, ext): FAIL("buildings", f"{n} stands on {m} of a built zone ({a:.0f} m2) near {at(q.centroid.coords[0])}")
    aw = [(n, poly(p)) for o in [u] + O for n, p in o.waters]; WT = STRtree([q for _, q in aw])
    ab = [(n, LineString(p).buffer(w / 2 + .4, cap_style=2)) for o in [u] + O for n, p, w in o.bridges if len(p) > 1]; BT = STRtree([q for _, q in ab])
    wet = lambda p: any(aw[i][1].contains(p) for i in WT.query(p)); deck = lambda p: any(ab[i][1].buffer(.6).contains(p) for i in BT.query(p))
    for n, q in M:
        a = sum(q.intersection(aw[i][1]).area for i in WT.query(q))
        if a > .35 * q.area and a > 25: WARN("buildings", f"{n} near {at(q.centroid.coords[0])} stands {a:.0f} m2 in water (a houseboat or a quay house?)")
    inb = 0; lost = 0; L0 = 0
    for n, p, w, o, k, nm in u.ways:
        if abs(o) > .01 or len(p) < 2: continue
        l = LineString(p); steps = max(1, int(l.length / 2)); bw = 0; bm = 0
        for i in range(steps + 1):
            q = l.interpolate(l.length * i / steps)
            if T is not None and any(M[j][1].contains(q) and M[j][1].exterior.distance(q) > .8 for j in T.query(q)): bm += 1; where = q
            if wet(q) and not deck(q): bw += 1; wq = q
        L0 += l.length
        if bm: inb += bm; FAIL("streets", f"{n} {nm} runs through a building near {at(where.coords[0])}")
        if bw * 2 > 5: lost += bw * 2; (FAIL if k in CAR else WARN)("water", f"{n} {nm or '(path)'} runs {bw * 2} m over open water near {at(wq.coords[0])}: a bridge is missing or the water is wrong")

    # connections across every seam
    def ends(v, kinds): return [(q, n, nm) for n, p, w, o, k, nm in v.ways if abs(o) < .01 and k in kinds and len(p) > 1 for q in (p[0], p[-1])]
    def lines(v, kinds): return [LineString(p) for n, p, w, o, k, nm in v.ways if abs(o) < .01 and k in kinds and len(p) > 1]
    joined = 0
    for o in O:
        r = R.get(o.tag)
        if not r: continue
        if (x0 == r[1] or x1 == r[0]) and min(z1, r[3]) - max(z0, r[2]) > 0: sx = x0 if x0 == r[1] else x1; on = lambda p, sx=sx, r=r: abs(p[0] - sx) < 1.2 and max(z0, r[2]) - 1 <= p[1] <= min(z1, r[3]) + 1
        elif (z0 == r[3] or z1 == r[2]) and min(x1, r[1]) - max(x0, r[0]) > 0: sz = z0 if z0 == r[3] else z1; on = lambda p, sz=sz, r=r: abs(p[1] - sz) < 1.2 and max(x0, r[0]) - 1 <= p[0] <= min(x1, r[1]) + 1
        else: continue
        for a, c, who in ((o, u, o.tag), (u, o, tag)):
            for kinds, lvl in ((CAR, FAIL), ((1, 2), WARN)):
                far = lines(c, CAR + (1, 2)); FT = STRtree(far) if far else None
                for q, n, nm in ends(a, kinds):
                    if not on(q): continue
                    pt = Point(q)
                    if FT is not None and any(far[i].distance(pt) <= 3.5 for i in FT.query(pt.buffer(4))): joined += kinds == CAR
                    else: lvl("connections", f"{nm or '(unnamed)'} ({n}) reaches the seam between {o.tag} and {tag} at {at(q)} and stops: nothing continues on the {'new' if a is o else 'old'} side")
    # one network: how much of the strip's streets hangs together with the rest
    seg = [(LineString(p), n, nm) for n, p, w, o, k, nm in u.ways if abs(o) < .01 and k in CAR and len(p) > 1]
    if seg:
        G = STRtree([s[0] for s in seg]); par = list(range(len(seg)))
        def root(i):
            while par[i] != i: par[i] = par[par[i]]; i = par[i]
            return i
        for i, (l, _, _) in enumerate(seg):
            for q in (l.coords[0], l.coords[-1]):
                for j in G.query(Point(q).buffer(2)):
                    if seg[j][0].distance(Point(q)) < 1.8: par[root(i)] = root(int(j))
        size = collections.Counter()
        out = [LineString(p) for o in O for n, p, w, of, k, nm in o.ways if abs(of) < .01 and k in CAR and len(p) > 1]; OT = STRtree(out); tied = set()
        for i, (l, _, _) in enumerate(seg):
            size[root(i)] += l.length
            if any(out[j].distance(Point(q)) < 3.5 for q in (l.coords[0], l.coords[-1]) for j in OT.query(Point(q).buffer(4))): tied.add(root(i))
        tot = sum(size.values()); ok = sum(v for r_, v in size.items() if r_ in tied)
        (print if ok >= .6 * tot else lambda m: FAIL("connections", m))(f"   {ok / tot:.0%} of {tot:.0f} m of carriageway hangs together with the built city; {joined} street ends meet across the seams")
        if .6 * tot <= ok < .9 * tot: WARN("connections", f"{tot - ok:.0f} m of street is not joined to the rest")
    # OSM bridges all have a deck
    LA, LO, r_ = 52.37273788629033, 4.900350012096773, math.radians
    A, W = 111132.92 - 559.82 * math.cos(2 * r_(LA)), 111412.84 * math.cos(r_(LA)) - 93.5 * math.cos(3 * r_(LA)); f = os.path.join(ROOT, f"data/gtams/{tag.lower()}_osm.json")
    if os.path.exists(f):
        for e in json.load(open(f))["elements"]:
            t = e.get("tags") or {}
            if e["type"] != "way" or t.get("bridge") not in ("yes", "movable") or t.get("highway") not in ("primary", "secondary", "tertiary", "residential", "unclassified", "living_street", "pedestrian", "cycleway") or len(e.get("geometry") or []) < 2: continue
            m = LineString([((q["lon"] - LO) * W, -(q["lat"] - LA) * A) for q in e["geometry"]]).interpolate(.5, normalized=True)
            if B.contains(m) and wet(m) and not deck(m): FAIL("bridges", f"OSM bridge {e['id']} {t.get('name', '')} at {at(m.coords[0])} has no deck")
    # every canal OSM draws through the strip has water under its centre line
    if os.path.exists(f):
        dry = collections.Counter(); spot = {}
        for e in json.load(open(f))["elements"]:
            t = e.get("tags") or {}; q = e.get("geometry") or []
            if e["type"] != "way" or t.get("waterway") not in ("canal", "river") or t.get("tunnel") or len(q) < 2 or q[0] == q[-1]: continue
            l = LineString([((c["lon"] - LO) * W, -(c["lat"] - LA) * A) for c in q]).intersection(B)
            for i in range(int(l.length / 3)):
                m = l.interpolate(i * 3 + 1.5)
                if not wet(m) and not deck(m): dry[t.get("name", "(unnamed)")] += 3; spot[t.get("name", "(unnamed)")] = m
        for n, d in dry.items():
            if d > 15: (FAIL if d > 40 else WARN)("water", f"{n}: {d} m of canal has no water, near {at(spot[n].coords[0])}")
    if len(u.masses) < B.area / 1e4 * 2: WARN("content", f"only {len(u.masses)} buildings on {B.area / 1e4:.0f} hectares: a park or water, or a failed bake?")
    if stacked > 6: WARN("buildings", f"{stacked} pairs of buildings overlap in all")


if __name__ == "__main__":
    a = argparse.ArgumentParser(); a.add_argument("--base", default="origin/main"); a.add_argument("--unit", action="append"); o = a.parse_args()
    units = [x.upper().replace("-", "") for x in o.unit] if o.unit else changed_files(o.base)
    if len(units) > 1 and not o.unit: FAIL("scope", f"{len(units)} new strips in one PR ({', '.join(units)}): one strip per PR")
    for t in units: check(t)
    if not units: print("no new strip in this branch: engine/tooling PR, shared hard rules checked")
    print("\n".join(fails + warns)); print(f"check_map_pr: {len(fails)} failures, {len(warns)} warnings"); sys.exit(1 if fails else 0)
