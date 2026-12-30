#!/usr/bin/env python3
"""Fake water: OSM maps a canal both as an area and as an open centre line (waterway=canal). A line
closed into a ring is a false canal over real streets (30 of them until 2026-12-30: Herengracht,
Groenburgwal...). Lists every baked water ring that is such a line and how much of the line real
water covers. Exit 1 when any is left. Bakers must take closed ways and relations only
(gtams_waters.is_area)."""
import glob, json, math, os, re, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
L0, O0, r = 52.37273788629033, 4.900350012096773, math.radians
MLA = 111132.92 - 559.82 * math.cos(2 * r(L0)); MLO = 111412.84 * math.cos(r(L0)) - 93.5 * math.cos(3 * r(L0))
def inside(x, z, p):
    c, j = False, len(p) - 1
    for i in range(len(p)):
        (a, b), (d, e) = p[i], p[j]
        if (b > z) != (e > z) and x < (d - a) * (z - b) / (e - b) + a: c = not c
        j = i
    return c
rings, lines = {}, []
for f in sorted(glob.glob(os.path.join(ROOT, "src/gtams/*data.inc"))):
    s = open(f).read()
    for m in re.finditer(r"static const vec2 (\w*(?:WATER_\d+|GELDERSEKADE|KLOVENIERSBURGWAL))\[\] = \{(.*?)\};", s, re.S):
        rings[m.group(1)] = [(float(a), float(b)) for a, b in re.findall(r"\{(-?[\d.]+)f?,\s*(-?[\d.]+)f?\}", m.group(2))]
seen = set()
for f in glob.glob(os.path.join(ROOT, "data/gtams/*_osm.json")):
    d = json.load(open(f))
    if not isinstance(d, dict): continue  # retail_osm.json is a plain list of businesses
    N = {e["id"]: (e["lon"], e["lat"]) for e in d["elements"] if e["type"] == "node"}
    for e in d["elements"]:
        if e["type"] != "way" or "waterway" not in e.get("tags", {}) or e["id"] in seen: continue
        g = [(p["lon"], p["lat"]) for p in e.get("geometry") or [] if p] or [N[n] for n in e.get("nodes", []) if n in N]
        if len(g) < 2 or g[0] == g[-1]: continue
        seen.add(e["id"]); lines.append((e["id"], e["tags"].get("name"), [((x - O0) * MLO, -(y - L0) * MLA) for x, y in g]))
fake = {}
for n, p in rings.items():
    for i, nm, g in lines:
        if sum(1 for q in p if min(math.dist(q, h) for h in g) < .8) >= max(2, len(p) * .6): fake[n] = (i, nm, p); break
for n, (i, nm, p) in fake.items():
    pts = [(a[0] + (b[0] - a[0]) * k / 8, a[1] + (b[1] - a[1]) * k / 8) for a, b in zip(p, p[1:]) for k in range(9)]
    cov = sum(any(inside(*q, rr) for m, rr in rings.items() if m not in fake) for q in pts) / len(pts)
    print(f"{n:14} way {i} {nm}: real water on {cov:.0%} of the line")
print("fake waters:", len(fake)); sys.exit(1 if fake else 0)
