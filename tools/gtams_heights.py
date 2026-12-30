#!/usr/bin/env python3
"""Heights OSM does not give. The bakers fall back to a canal house (14.9 m), which put five storeys on sheds,
toilets and the open-air theatre in the Vondelpark. This gives those buildings a sensible height. Real tags
(height, building:levels) always win. Every new strip's baker runs it; for all strips: python3 tools/gtams_heights.py"""
import glob
import json
import math
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GUESS = 14.9
LOW = {"shed", "garage", "garages", "greenhouse", "outbuilding", "service", "kiosk", "toilets", "roof", "hut", "boathouse", "carport", "stable", "cabin", "container", "bunker", "shelter"}
HOMES = {"apartments", "house", "residential", "terrace", "office", "hotel", "church", "school", "commercial", "industrial", "hospital"}


def guess(t, area, park):
    for k, f in (("height", 1), ("building:levels", 3.1)):
        try:
            return max(3.2, float(str(t[k]).split()[0]) * f)
        except (KeyError, ValueError, IndexError):
            pass
    if t.get("building") in LOW or t.get("amenity") in LOW or area < 30:
        return 3.2
    if park and t.get("building") not in HOMES:
        return 5.2 if t.get("amenity") == "theatre" else 4.4
    return GUESS


def fix(units, log=print):
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    from importlib.machinery import SourceFileLoader
    from shapely.geometry import Point, Polygon
    A01 = SourceFileLoader("a01h", os.path.join(ROOT, "tools", "bake_gtams_a01.py")).load_module()
    pol = lambda e: Polygon([A01.xz(p["lat"], p["lon"]) for p in e["geometry"]]).buffer(0)
    parks = []
    for e in json.load(open(os.path.join(ROOT, "data/gtams/greens_ext_osm.json")))["elements"]:
        if (e.get("tags") or {}).get("leisure") in ("park", "garden"):
            for g in ([e] if e.get("geometry") else [m for m in e.get("members", []) if m.get("role") != "inner"]):
                if len(g.get("geometry") or []) >= 4 and g["geometry"][0] == g["geometry"][-1] and (q := pol(g)).area > 1500:
                    parks.append(q)
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    from gtams_relations import _join
    for e in json.load(open(os.path.join(ROOT, "data/gtams/greens_ext_osm.json")))["elements"]:
        if e.get("type") == "relation":
            for r in _join([m.get("geometry") or [] for m in e.get("members", []) if m.get("type") == "way" and m.get("role", "outer") in ("outer", "")]):
                if len(r) >= 4:
                    parks.append(pol({"geometry": r}))
    n = 0
    for u in units:
        f, o = os.path.join(ROOT, f"src/gtams/{u}_data.inc"), os.path.join(ROOT, f"data/gtams/{u}_osm.json")
        if not os.path.exists(f) or not os.path.exists(o):
            continue
        B = []
        for e in json.load(open(o))["elements"]:
            t = e.get("tags") or {}
            if e.get("type") == "way" and (t.get("building") or t.get("building:part")) and len(e.get("geometry") or []) >= 4:
                B.append((pol(e), t))
        s = open(f, encoding="utf-8").read()
        P = {m.group(1): [(float(a), float(b)) for a, b in re.findall(r"\{(-?[\d.]+)f?,\s*(-?[\d.]+)f?\}", m.group(2))]
             for m in re.finditer(r"static const vec2 (\w*MASS_\d+)\[\] = \{(.*?)\};", s, re.S)}

        def row(m):
            nonlocal n
            if abs(float(m.group(3)) - GUESS) > .001 or len(P.get(m.group(2), [])) < 3:
                return m.group(0)
            q = Polygon(P[m.group(2)]).buffer(0)
            hit = [(q.symmetric_difference(b).area, t) for b, t in B if abs(b.area - q.area) < .5 * q.area and b.intersects(q)]
            if not hit:
                return m.group(0)
            d, t = min(hit, key=lambda v: v[0])
            h = guess(t, q.area, any(p.contains(q.centroid) for p in parks)) if d < .35 * q.area else GUESS
            if abs(h - GUESS) < .01:
                return m.group(0)
            n += 1
            log(f"  {m.group(2)} {q.area:.0f} m2 at ({q.centroid.x:.0f},{q.centroid.y:.0f}): {GUESS} -> {h:.1f} {t.get('name') or t.get('amenity') or t.get('building')}")
            return f"{m.group(1)}{h:.2f}f, "
        s2 = re.sub(r"(\{(\w*MASS_\d+), \w+, \w+, \w+, )([\d.]+)f, ", row, s)
        if s2 != s:
            open(f, "w", encoding="utf-8").write(s2)
    log(f"heights: {n} corrected")


if __name__ == "__main__":
    fix(sys.argv[1:] or sorted(os.path.basename(p)[:3] for p in glob.glob(os.path.join(ROOT, "src/gtams/c[1-9][0-9]_data.inc"))))
