#!/usr/bin/env python3
"""Start and hook a new map strip without hand work. Read docs/briefs/BUILDER_PROMPT.md first.

  python3 tools/new_strip.py start C16 --strip X0 X1 Z0 Z1 --area "Brouwersgracht"
      Checks the strip (no overlap with any built one, a whole side shared with at least one, on the
      40 m tile grid), makes a workspace of its own (../gtams-builders/c16, branch city/c16 from
      origin/main) and writes there: the baker, the kit and docs/briefs/C-16.md.
  python3 tools/new_strip.py hook C16        (in that workspace, after the baker ran)
      Makes every engine edit: includes, registry row and slot, tile passes, map bounds. Safe to repeat.
  python3 tools/new_strip.py list            Built strips, free slots, map bounds.
"""
import argparse, glob, json, math, os, re, subprocess, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TEMPLATE = "c42"  # the newest strip: the baker and kit are copied from it
BASE = (-320.0, 320.0, -340.0, 360.0)
LAT0, LON0 = 52.37273788629033, 4.900350012096773
MLAT = 111132.92 - 559.82 * math.cos(2 * math.radians(LAT0))
MLON = 111412.84 * math.cos(math.radians(LAT0)) - 93.5 * math.cos(3 * math.radians(LAT0))


def die(m): sys.exit("new_strip: " + m)
def rd(p): return open(os.path.join(ROOT, p), encoding="utf-8").read()
def sh(*a, cwd=ROOT): return subprocess.run(a, cwd=cwd, check=True, capture_output=True, text=True).stdout.strip()


def strips():
    out = {"BASE": BASE}
    for f in sorted(glob.glob(os.path.join(ROOT, "data/gtams/c*_sources.json"))):
        s = json.load(open(f)).get("strip")
        if s: out[os.path.basename(f)[:3].upper()] = (s["x0"], s["x1"], s["z0"], s["z1"])
    return out


def bounds():
    m = re.search(r"static constexpr float MAP_X0 = (-?\d+), MAP_X1 = (-?\d+), MAP_Z0 = (-?\d+), MAP_Z1 = (-?\d+);", rd("src/gtams.cpp"))
    return [float(v) for v in m.groups()]


def off_grid(box, built):
    xs, zs = {v for b in built.values() for v in b[:2]}, {v for b in built.values() for v in b[2:]}
    return any(v % 40 and v not in xs for v in box[:2]) or any(v % 40 and v not in zs for v in box[2:])


def shared(a, b):
    """Metres of side two strips share (0: they do not touch)."""
    h = min(a[3], b[3]) - max(a[2], b[2]) if a[0] == b[1] or a[1] == b[0] else 0
    w = min(a[1], b[1]) - max(a[0], b[0]) if a[2] == b[3] or a[3] == b[2] else 0
    return max(0.0, h, w)


def start(u, box, area, here=False):
    x0, x1, z0, z1 = box
    built = strips()
    if not re.fullmatch(r"C\d\d", u): die("unit names look like C16")
    if u in built or os.path.exists(os.path.join(ROOT, f"src/gtams/{u.lower()}_data.inc")): die(f"{u} is already built: never rebuild or change an existing strip")
    if not (x0 < x1 and z0 < z1): die("give X0 < X1 and Z0 < Z1")
    if off_grid(box, built): die("every edge must be a multiple of 40, or line up with the edge of a built strip")
    if (x1 - x0) * (z1 - z0) > (1000 * 560 if here else 800 * 480): die("too big for one PR: at most 800 x 480 m")
    for n, b in built.items():
        if min(x1, b[1]) - max(x0, b[0]) > 0 and min(z1, b[3]) - max(z0, b[2]) > 0: die(f"overlaps {n} {b}: existing zones are never overwritten")
    L = json.load(open(os.path.join(ROOT, "data/gtams/zones.json")))["limit"]  # the game area the user drew
    def inside(x, z): return sum((a[1] > z) != (b[1] > z) and x < (b[0] - a[0]) * (z - a[1]) / (b[1] - a[1]) + a[0] for a, b in zip(L, L[1:] + L[:1])) % 2 == 1
    share = sum(inside(x0 + (x1 - x0) * (i + .5) / 20, z0 + (z1 - z0) * (j + .5) / 20) for i in range(20) for j in range(20)) / 400
    if share < .4: die(f"only {share:.0%} of the strip lies in the game area (limit in data/gtams/zones.json): that part of the city is off the plan")
    seams = {n: shared(box, b) for n, b in built.items() if shared(box, b) > 0}
    if not seams: die("touches no built strip: a strip grows from the city, sharing a side with it")
    ws = ROOT if here else os.path.join(os.path.dirname(ROOT), "gtams-builders", u.lower())  # --here: the maintainer, straight on main
    if not here and os.path.exists(ws): die(f"workspace {ws} exists: work there, or ask the maintainer to remove it")
    br = "city/" + u.lower()
    if not here:
        sh("git", "fetch", "-q", "origin", "main")
        sh("git", "worktree", "add", "-q", "-b", br, ws, "origin/main")
    # the baker, from the newest strip's
    T, t = TEMPLATE.upper(), TEMPLATE
    s = open(os.path.join(ws, f"tools/bake_gtams_{t}.py"), encoding="utf-8").read()

    def one(pat, rep, flags=re.S):
        nonlocal s
        s, n = re.subn(pat, lambda m: rep, s, count=1, flags=flags)
        if n != 1: die(f"template changed: {pat[:50]!r} not found (tell the maintainer)")
    lat = lambda z: LAT0 - z / MLAT
    lon = lambda x: LON0 + x / MLON
    one(r'"""Bake GTAMS work unit.*?"""', f'"""Bake GTAMS work unit {u[0]}-{u[1:]}: {area}.\n\nx [{x0:.0f}, {x1:.0f}] z [{z0:.0f}, {z1:.0f}], seams with {", ".join(seams)}. Written by tools/new_strip.py from {t}.\nOutput: src/gtams/{u.lower()}_data.inc, data/gtams/{u.lower()}_sources.json\n"""')
    one(r"PRIOR_SOURCES = \[(?:p for [^\n]*\n[^\n]*_sources\.json\"\]|.*?\n\])", 'PRIOR_SOURCES = [p for p in sorted(__import__("glob").glob(os.path.join(ROOT, "data", "gtams", "c*_sources.json")))\n                 if os.path.basename(p) != "%s_sources.json"]' % u.lower())
    one(r"\nSTRIP = \([^\n]*\)", f"\nSTRIP = ({x0}, {x1}, {z0}, {z1})")
    one(r"\nOSM_BBOX = \([^\n]*", f"\nOSM_BBOX = ({lat(z1 + 45):.5f}, {lon(x0 - 45):.5f}, {lat(z0 - 45):.5f}, {lon(x1 + 45):.5f})  # strip + 45 m")
    if "owns_mass(cx" not in s: one(r"        touches_map = [^\n]*\n        if not \([^\n]*\):", "        if not owns_mass(cx, cz, xs, zs, STRIP, EDGE_ALLOW):  # gtams_waters.py: seams from every built strip")
    if "import is_area, owns_mass" not in s: s = s.replace("from gtams_waters import is_area", "from gtams_waters import is_area, owns_mass", 1)
    s = s.replace(T, u).replace(t, u.lower()).replace(f"C-{T[1:]}", f"C-{u[1:]}")
    open(os.path.join(ws, f"tools/bake_gtams_{u.lower()}.py"), "w", encoding="utf-8").write(s)
    k = open(os.path.join(ws, f"src/gtams/{t}_kit.inc"), encoding="utf-8").read().replace(T, u).replace(t, u.lower()).replace(f"C-{T[1:]}", f"C-{u[1:]}")
    k = re.sub(r"^// ---- [^\n]*", f"// ---- GTAMS C-{u[1:]}: {area} ----", k, count=1)
    open(os.path.join(ws, f"src/gtams/{u.lower()}_kit.inc"), "w", encoding="utf-8").write(k)
    if here: print(f"files written for {u}; seams {seams}"); return
    b = open(os.path.join(ws, "docs/briefs/BUILDER_PROMPT.md"), encoding="utf-8").read().split("<!-- TEMPLATE -->", 1)[-1].strip()
    for a, v in {"{UNIT}": u, "{unit}": u.lower(), "{NN}": u[1:], "{AREA}": area, "{X0}": f"{x0:.0f}", "{X1}": f"{x1:.0f}", "{Z0}": f"{z0:.0f}", "{Z1}": f"{z1:.0f}",
                 "{WORKSPACE}": ws, "{SEAMS}": ", ".join(f"{n} ({m:.0f} m)" for n, m in seams.items()), "{PORT}": str(8800 + int(u[1:]))}.items():
        b = b.replace(a, v)
    open(os.path.join(ws, f"docs/briefs/C-{u[1:]}.md"), "w", encoding="utf-8").write(b + "\n")
    print(f"workspace {ws}\nbranch    {br}\nseams     {seams}\nNext: cd {ws} && follow docs/briefs/C-{u[1:]}.md from step 2")


def hook(u):
    l = u.lower()
    if not os.path.exists(os.path.join(ROOT, f"src/gtams/{l}_data.inc")): die(f"run python3 tools/bake_gtams_{l}.py first")
    q, g = rd("src/gtams/query.inc"), rd("src/gtams.cpp")
    if f'{{"{u}",' in q: print("already hooked"); return
    rows = re.findall(r'^    \{"([A-Z]+\d*)", (\d+),', q, re.M)
    slot = max(int(n) for _, n in rows) + 1
    if slot > 127: die("the box index is full (128 slots): tell the maintainer")
    end, last = rows[-1][0], [n for n, _ in rows if re.fullmatch(r"C\d\d", n)][-1]  # the last row, and the last strip (HAND has no kit of its own)

    def after(txt, pat, new, what, count=1):
        ms = list(re.finditer(pat, txt, re.M))
        if len(ms) != count: die(f"{what}: expected {count} places, found {len(ms)} (tell the maintainer, do not edit by hand)")
        for m in reversed(ms): txt = txt[:m.end()] + new(m) + txt[m.end():]
        return txt
    br = f"{u}_BRIDGES, {u}_BRIDGES_N"
    q = after(q, rf'^    \{{"{end}", [^\n]*\n', lambda m: f'    {{"{u}", {slot}, {u}_MASSES, {u}_MASSES_N, {u}_WAYS, {u}_WAYS_N, {br}, {u}_WATERS, {u}_WATERS_N, true, 24.f, 1 << 30}},\n', "registry row")
    g = after(g, rf'^#include "gtams/{last.lower()}_data\.inc"[^\n]*\n', lambda m: f'#include "gtams/{l}_data.inc"\n', "data include")
    g = after(g, rf'^#include "gtams/{last.lower()}_kit\.inc"[^\n]*\n', lambda m: f'#include "gtams/{l}_kit.inc"\n', "kit include")
    g = after(g, rf"^( +)k\.gtams{last}Near\(t\.x0, t\.x1, t\.z0, t\.z1\);\n", lambda m: f"{m.group(1)}k.gtams{u}Near(t.x0, t.x1, t.z0, t.z1);\n", "near passes", 2)
    g = after(g, rf"^( +)k\.gtams{last}Far\(t\.x0, t\.x1, t\.z0, t\.z1\);\n", lambda m: f"{m.group(1)}k.gtams{u}Far(t.x0, t.x1, t.z0, t.z1);\n", "far pass")
    x0, x1, z0, z1 = strips()[u]
    b = bounds()
    n = [min(b[0], x0), max(b[1], x1), min(b[2], z0), max(b[3], z1)]
    if n != b:
        f = lambda v: "%d" % v
        g = re.sub(r"static constexpr float MAP_X0 = -?\d+, MAP_X1 = -?\d+, MAP_Z0 = -?\d+, MAP_Z1 = -?\d+;", f"static constexpr float MAP_X0 = {f(n[0])}, MAP_X1 = {f(n[1])}, MAP_Z0 = {f(n[2])}, MAP_Z1 = {f(n[3])};", g)
        for p in ("tools/gtams_place.py", "tools/bake_gtams_greens.py"):
            t = re.sub(r"MAP_X0, MAP_X1, MAP_Z0, MAP_Z1 = [-\d., ]+", f"MAP_X0, MAP_X1, MAP_Z0, MAP_Z1 = {n[0]}, {n[1]}, {n[2]}, {n[3]}" + ("  " if "greens" in p else ""), rd(p), count=1)
            open(os.path.join(ROOT, p), "w", encoding="utf-8").write(t)
    open(os.path.join(ROOT, "src/gtams/query.inc"), "w", encoding="utf-8").write(q)
    open(os.path.join(ROOT, "src/gtams.cpp"), "w", encoding="utf-8").write(g)
    print(f"hooked {u} in slot {slot}; map bounds {n}")


if __name__ == "__main__":
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    s = a.add_subparsers(dest="cmd", required=True)
    p = s.add_parser("start"); p.add_argument("unit"); p.add_argument("--strip", nargs=4, type=float, required=True, metavar=("X0", "X1", "Z0", "Z1")); p.add_argument("--area", required=True); p.add_argument("--here", action="store_true", help="maintainer only: no workspace, files go in this checkout")
    p = s.add_parser("hook"); p.add_argument("unit")
    s.add_parser("list")
    o = a.parse_args()
    if o.cmd == "start": start(o.unit.upper().replace("-", ""), tuple(o.strip), o.area, o.here)
    elif o.cmd == "hook": hook(o.unit.upper().replace("-", ""))
    else:
        for n, b in strips().items(): print(f"{n:5} x [{b[0]:.0f}, {b[1]:.0f}]  z [{b[2]:.0f}, {b[3]:.0f}]")
        print("map bounds", bounds())
