#!/usr/bin/env python3
"""GTAms retail placement helper.

Parses the baked .inc street data (GTAMS / C01 / C02 / C03), mirrors the engine's
gtamsStreetCorridor gate and the 18 m mass snap, and places real Amsterdam chain
entries on street blocks.

Data file: data/gtams/retail_placements.json — a list of proposals
    {"id","brand","address","sign","street","x","z","coverage","status","keep"}
`keep: true` pins a historically-researched entry in place (its real address is kept).

This tool snaps each proposal to the nearest carriageway centreline (optionally the
named one), measures the corridor, requires a baked mass within 18 m (the engine's
snap radius), enforces the per-street chain limit, and writes src/gtams/retail.inc.
Entries that fail are reported as deferred and stay in data/gtams/retail.json —
they are not lost, they just do not render yet.

Usage:
  python3 tools/gtams_place.py            # rebuild retail.inc from placements.json
"""
from __future__ import annotations

import json
import math
import os
import re
import sys
from collections import defaultdict

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
DATA = os.path.join(ROOT, "data", "gtams", "retail_placements.json")
INC = os.path.join(ROOT, "src", "gtams", "retail.inc")

# Live map bounds, kept in sync with src/gtams.cpp MAP_*.
MAP_X0, MAP_X1, MAP_Z0, MAP_Z1 = -6080.0, 760.0, -1760.0, 2840.0

# The hard rule from DEV.md: storefronts need at least this much corridor.
CORRIDOR_MIN = 6.2
# The engine snaps a retail entry onto the nearest building face within this reach
# (gtamsRetailFronts `float best = 34.f`), and the joinery needs an edge this long.
FRONT_REACH = 34.0
FRONT_MIN_SPAN = 4.2
CELL = 24.0  # mass grid cell, metres

COVERAGE = {"current_slice": 0, "around_slice": 1, "next_west_north": 2, "later_south": 3}

# Same-chain repetition limits per street. AH is ubiquitous in the real city; the game
# block is only ~100-300 m, so cap the visible repeats rather than the real count.
PER_STREET_LIMIT = {
    "Albert Heijn": 2, "AH to go": 2, "Jumbo": 1, "Jumbo City": 1, "Etos": 1, "Kruidvat": 1,
    "Gall & Gall": 1, "McDonald's": 1, "KFC": 1, "Burger King": 1, "FEBO": 1, "HEMA": 1,
    "SPAR city": 1, "Primera": 1, "Bruna": 1, "Holland & Barrett": 1, "Rituals": 1,
    "Primark": 1, "De Bijenkorf": 1, "C&A": 1,
}

# Street name aliases: several baked ways carry fragments of one real street.
STREET_ALIAS = {}


def parse_inc(path: str, prefix: str):
    """Parse ways and masses out of a baked .inc file."""
    if not os.path.exists(path):
        return [], []
    src = open(path).read()
    verts = {}
    for wm in re.finditer(r"static const vec2 " + prefix + r"_WAY_(\d+)\[\] = \{(.*?)\};", src, re.S):
        verts[int(wm.group(1))] = [(float(a), float(b)) for a, b in re.findall(r"\{([-\d.]+)f, ([-\d.]+)f\}", wm.group(2))]
    ways = []
    mm = re.search(r"static const GtamsWay " + prefix + r"_WAYS\[\] = \{(.*?)\};", src, re.S)
    if mm:
        for r in re.finditer(r"\{" + prefix + r"_WAY_(\d+), " + prefix + r"_WAY_\d+_N, ([\d.]+)f, ([-\d.]+)f, (\d+), \"([^\"]*)\"\}", mm.group(1)):
            ways.append({"pts": verts[int(r.group(1))], "width": float(r.group(2)), "offset": float(r.group(3)),
                         "kind": int(r.group(4)), "name": r.group(5)})
    polys = {}
    for wm in re.finditer(r"static const vec2 " + prefix + r"_MASS_(\d+)\[\] = \{(.*?)\};", src, re.S):
        polys[int(wm.group(1))] = [(float(a), float(b)) for a, b in re.findall(r"\{([-\d.]+)f, ([-\d.]+)f\}", wm.group(2))]
    masses = []
    mm = re.search(r"static const GtamsMass " + prefix + r"_MASSES\[\] = \{(.*?)\};", src, re.S)
    if mm:
        for r in re.finditer(r"\{" + prefix + r"_MASS_(\d+), " + prefix + r"_MASS_\d+_N, " + prefix + r"_MASS_\d+_TRI, " +
                             prefix + r"_MASS_\d+_TRI_N, ([\d.]+)f, ([-\d.]+)f, ([-\d.]+)f, (\d+)\}", mm.group(1)):
            i = int(r.group(1))
            if i in polys:
                masses.append({"pts": polys[i], "h": float(r.group(2)), "cx": float(r.group(3)), "cz": float(r.group(4))})
    return ways, masses


class MassGrid:
    """Spatial index over baked masses for fast inside / distance queries."""

    def __init__(self, masses):
        self.masses = masses
        self.cells = defaultdict(list)
        for i, m in enumerate(masses):
            pts = m["pts"]
            x0 = min(p[0] for p in pts)
            x1 = max(p[0] for p in pts)
            z0 = min(p[1] for p in pts)
            z1 = max(p[1] for p in pts)
            for cx in range(int(x0 // CELL), int(x1 // CELL) + 1):
                for cz in range(int(z0 // CELL), int(z1 // CELL) + 1):
                    self.cells[(cx, cz)].append(i)
        self._memo = {}

    def nearby(self, x, z, rad):
        key = (int(x // CELL), int(z // CELL), rad)
        hit = self._memo.get(key)
        if hit is not None:
            return hit
        out = set()
        cr = int(rad // CELL) + 1
        cx, cz = int(x // CELL), int(z // CELL)
        for ix in range(cx - cr, cx + cr + 1):
            for iz in range(cz - cr, cz + cr + 1):
                out.update(self.cells.get((ix, iz), ()))
        self._memo[key] = out
        return out

    def inside(self, x, z):
        for i in self.nearby(x, z, 2.0):
            if point_in(x, z, self.masses[i]["pts"]):
                return True
        return False

    def dist(self, x, z, rad):
        best = 1e9
        for i in self.nearby(x, z, rad):
            pts = self.masses[i]["pts"]
            n = len(pts)
            for k in range(n):
                d, _ = seg_dist(x, z, pts[k], pts[(k + 1) % n])
                if d < best:
                    best = d
        return best


def load_baked():
    ways, masses = [], []
    for prefix, path in [("GTAMS", "src/gtams/base_data.inc"), ("C01", "src/gtams/c01_data.inc"),
                         ("C02", "src/gtams/c02_data.inc"), ("C03", "src/gtams/c03_data.inc"),
                         ("C04", "src/gtams/c04_data.inc"), ("C05", "src/gtams/c05_data.inc"),
                         ("C08", "src/gtams/c08_data.inc"), ("C09", "src/gtams/c09_data.inc")]:
        w, m = parse_inc(os.path.join(ROOT, path), prefix)
        ways += w
        masses += m
    return ways, masses


def load_waters():
    """Water polygons, for the canal-wall stop in the corridor mirror."""
    polys = []
    for prefix, path in [("GTAMS", "src/gtams/base_data.inc"), ("C01", "src/gtams/c01_data.inc"),
                         ("C02", "src/gtams/c02_data.inc"), ("C03", "src/gtams/c03_data.inc"),
                         ("C04", "src/gtams/c04_data.inc"), ("C05", "src/gtams/c05_data.inc"),
                         ("C08", "src/gtams/c08_data.inc"), ("C09", "src/gtams/c09_data.inc")]:
        full = os.path.join(ROOT, path)
        if not os.path.exists(full):
            continue
        src = open(full).read()
        for wm in re.finditer(r"static const vec2 " + prefix + r"_WATER_(\d+)\[\] = \{(.*?)\};", src, re.S):
            polys.append([(float(a), float(b)) for a, b in re.findall(r"\{([-\d.]+)f, ([-\d.]+)f\}", wm.group(2))])
    return polys


def point_in(x, z, poly):
    inside = False
    n = len(poly)
    j = n - 1
    for i in range(n):
        ax, az = poly[i]
        bx, bz = poly[j]
        if (az > z) != (bz > z) and x < (bx - ax) * (z - az) / (bz - az + 1e-8) + ax:
            inside = not inside
        j = i
    return inside


def seg_dist(x, z, a, b):
    dx, dz = b[0] - a[0], b[1] - a[1]
    L2 = dx * dx + dz * dz
    t = 0.0 if L2 < 1e-6 else max(0.0, min(1.0, ((x - a[0]) * dx + (z - a[1]) * dz) / L2))
    qx, qz = a[0] + dx * t, a[1] + dz * t
    return math.hypot(x - qx, z - qz), t


def carriage(kind):
    return kind in (0, 3, 4)


def shopStreet(w):
    """Mirror of the engine's corridor gate: wide pedestrian ways (Nieuwendijk, Kalverstraat,
    the Rokin promenade) count for storefront placement too, not just carriageways."""
    return w["kind"] == 2 and w["width"] >= 3.2


def street_corridor(x, z, ways, grid, waters, reach=10.0):
    """Mirror of gtamsStreetCorridor: carriageway width plus the real gap to facades and canal walls."""
    best, best_d, direction = 0.0, 1e9, (0.0, 1.0)
    for w in ways:
        if not carriage(w["kind"]) and not shopStreet(w):
            continue
        pts = w["pts"]
        for i in range(len(pts) - 1):
            a, b = pts[i], pts[i + 1]
            L = math.hypot(b[0] - a[0], b[1] - a[1])
            if L < 1e-3:
                continue
            d, _ = seg_dist(x, z, a, b)
            if d < best_d:
                best_d = d
                direction = (-(b[1] - a[1]) / L, (b[0] - a[0]) / L)
                best = w["width"]
    if best_d > 26.0:
        return 0.0  # the engine's reach (query.inc gtamsStreetCorridor): wide streets set walls ~20 m out

    def blocked(px, pz):
        if grid.inside(px, pz):
            return True
        for poly in waters:
            if point_in(px, pz, poly):
                return True
        return False

    steps = [0.4 + 0.4 * i for i in range(int((reach - 0.4) / 0.4) + 1)]
    extra = 0.0
    for s in steps:
        if blocked(x + direction[0] * s, z + direction[1] * s):
            break
        extra = s
    for s in steps:
        if blocked(x - direction[0] * s, z - direction[1] * s):
            break
        extra += s
    return best + extra


def street_name_match(have, want):
    """The engine's ways carry the official street name ("Burgemeester De Vlugtlaan"); a query or a
    placement row may use the short one ("De Vlugtlaan"). Match exactly, by alias, or by whole words at
    the end of either — never by a loose substring inside a word."""
    if have == want or STREET_ALIAS.get(have, have) == want or STREET_ALIAS.get(want, want) == have:
        return True
    a, b = have.split(), want.split()
    return (len(a) >= len(b) and a[-len(b):] == b) or (len(b) >= len(a) and b[-len(a):] == a)


def nearest_street_point(x, z, ways, name):
    best = (1e9, None, None, None, None)
    for w in ways:
        if (not carriage(w["kind"]) and not shopStreet(w)) or not w["name"]:
            continue
        if name and not street_name_match(w["name"], name):
            continue
        pts = w["pts"]
        for i in range(len(pts) - 1):
            d, t = seg_dist(x, z, pts[i], pts[i + 1])
            if d < best[0]:
                best = (d, pts[i], pts[i + 1], t, w)
    if best[4] is None:
        return None
    d, a, b, t, w = best
    return {"x": a[0] + (b[0] - a[0]) * t, "z": a[1] + (b[1] - a[1]) * t, "name": w["name"], "way": w, "t": t}


def cstr(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def retail_front(x, z, ways, masses, grid, waters):
    """Mirror of the engine's gtamsRetailFronts snap: the nearest building face within
    FRONT_REACH whose outward side has corridor >= CORRIDOR_MIN and a joinery-spanning
    edge >= FRONT_MIN_SPAN. Returns the winning face info, or None when the engine
    would skip this entry."""
    best, win = FRONT_REACH, None
    for m in masses:
        pts = m["pts"]
        n = len(pts)
        cx, cz = m["cx"], m["cz"]
        reach = max(math.hypot(p[0] - cx, p[1] - cz) for p in pts)
        if abs(cx - x) > reach + 26.0 or abs(cz - z) > reach + 26.0:
            continue
        area = 0.0
        for k in range(n):
            p0, p1 = pts[k], pts[(k + 1) % n]
            area += p0[0] * p1[1] - p1[0] * p0[1]
        for e in range(n):
            a, b = pts[e], pts[(e + 1) % n]
            w = math.hypot(b[0] - a[0], b[1] - a[1])
            if w < 3.0:
                continue
            d, t = seg_dist(x, z, a, b)
            if d >= best:
                continue
            tl = ((b[0] - a[0]) / w, (b[1] - a[1]) / w)
            inn = (-tl[1], tl[0])
            if area < 0:
                inn = (-inn[0], -inn[1])
            mx, mz = a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t
            ox, oz = mx - inn[0] * 2.1, mz - inn[1] * 2.1
            if grid.inside(ox, oz) or any(point_in(ox, oz, poly) for poly in waters):
                continue
            cor = min(street_corridor(mx, mz, ways, grid, waters), street_corridor(ox, oz, ways, grid, waters))
            if cor < CORRIDOR_MIN:
                continue
            best = d
            win = {"mid": (mx, mz), "corridor": cor, "span": w, "dist": d}
    if win is None or win["span"] < FRONT_MIN_SPAN:
        return None
    return win


def main():
    if not os.path.exists(DATA):
        raise SystemExit(f"missing {DATA}")
    proposals = json.load(open(DATA))
    ways, masses = load_baked()
    waters = load_waters()
    grid = MassGrid(masses)

    rows, deferred = [], []
    per_street = {}
    used_ids = set()

    for p in proposals:
        pid = p["id"]
        brand = p["brand"]
        if pid in used_ids:
            deferred.append((pid, brand, "duplicate id"))
            continue
        used_ids.add(pid)
        x, z = float(p["x"]), float(p["z"])
        inside = int(p.get("inside", 1))
        coverage = COVERAGE.get(p.get("coverage", "current_slice"), 0)
        keep = bool(p.get("keep"))
        if keep:
            # Research-verified rows pass through verbatim. The engine re-checks the
            # corridor gate and the map bounds at render time, so nothing unsafe
            # can be drawn even if a row sits outside the live slice.
            rows.append({
                "id": pid, "brand": brand, "address": p["address"], "sign": p["sign"],
                "x": round(x, 3), "z": round(z, 3),
                "inside": inside, "coverage": coverage,
                "status": int(p.get("status", 0)), "street": p.get("street", ""),
                "corridor": -1.0,
            })
            continue
        snap = nearest_street_point(x, z, ways, p.get("street"))
        if snap is not None:
            x, z = snap["x"], snap["z"]
            street = snap["name"]
        else:
            street = p.get("street", "")
        why = None
        front = None
        if not (MAP_X0 + 4 <= x <= MAP_X1 - 4 and MAP_Z0 + 4 <= z <= MAP_Z1 - 4):
            why = f"outside live MAP at {x:.1f},{z:.1f}"
        else:
            key = (brand, street)
            per_street[key] = per_street.get(key, 0) + 1
            limit = PER_STREET_LIMIT.get(brand, 2)
            # The engine draws a front from the anchor onto the nearest building face;
            # mirror that gate exactly so a row is only kept when it will render.
            front = retail_front(x, z, ways, masses, grid, waters)
            if front is None:
                dmass = grid.dist(x, z, FRONT_REACH + 4)
                if dmass > FRONT_REACH:
                    why = f"nearest mass {dmass:.1f} m > {FRONT_REACH:.0f} m front reach"
                else:
                    why = f"no building face within {FRONT_REACH:.0f} m passes corridor {CORRIDOR_MIN} m / span {FRONT_MIN_SPAN} m"
            elif per_street[key] > limit:
                why = f"{per_street[key]}th {brand} on {street} exceeds limit {limit}"
        if why:
            # Deferred rows stay in the table with status 2 so the research is not
            # lost; the engine skips status != 0 and never draws them.
            deferred.append((pid, brand, why))
            rows.append({
                "id": pid, "brand": brand, "address": p["address"], "sign": p["sign"],
                "x": round(x, 3), "z": round(z, 3),
                "inside": inside, "coverage": coverage,
                "status": 2, "street": street, "corridor": -1.0,
            })
            continue
        rows.append({
            "id": pid, "brand": brand, "address": p["address"], "sign": p["sign"],
            "x": round(x, 3), "z": round(z, 3),
            "inside": inside, "coverage": coverage,
            "status": 0, "street": street,
            "corridor": round(street_corridor(x, z, ways, grid, waters), 2),
        })

    with open(INC, "w") as f:
        f.write("// Generated by tools/gtams_place.py from data/gtams/retail_placements.json. Do not edit by hand.\n")
        f.write("// Real Amsterdam businesses on the baked streets. Origin: Waag OSM centroid\n")
        f.write("// 52.37273789 N, 4.90035001 E. x east, z south.\n")
        f.write("// coverage: 0 current_slice, 1 around_slice, 2 next_west_north, 3 later_south\n")
        f.write("// status: 0 operating, 1 moved/former, 2 ambiguous/unverified\n\n")
        f.write("struct GtamsRetail {\n")
        f.write("  const char *id;\n  const char *brand;\n  const char *address;\n  const char *sign;\n")
        f.write("  float x, z;\n  int inside;\n  int coverage;\n  int status;\n};\n\n")
        f.write("static const GtamsRetail GTAMS_RETAIL[] = {\n")
        for r in rows:
            f.write("  {%s, %s, %s, %s, %sf, %sf, %d, %d, %d},\n" %
                    (cstr(r["id"]), cstr(r["brand"]), cstr(r["address"]), cstr(r["sign"]),
                     r["x"], r["z"], r["inside"], r["coverage"], r["status"]))
        f.write("};\n")
        f.write("static const int GTAMS_RETAIL_N = %d;\n" % len(rows))

    print(f"wrote {INC}: {len(rows)} placed, {len(deferred)} deferred")
    for pid, brand, why in deferred:
        print(f"  DEFER {pid} {brand}: {why}")
    with open(os.path.join(ROOT, "data", "gtams", "retail_placed.json"), "w") as f:
        json.dump({"rows": rows, "deferred": deferred}, f, indent=1)
        f.write("\n")


if __name__ == "__main__":
    main()