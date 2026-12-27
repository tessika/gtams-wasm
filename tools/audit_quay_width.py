#!/usr/bin/env python3
"""Audit quay and canal-street widths on the baked data.

Parses src/gtams/base_data.inc and c01_data.inc, then for every quiet carriageway
(kind 0 or 4) measures the real corridor between building masses across the
centreline, and simulates the parkQuay kerb row from src/gtams.cpp.

Reports streets where the kerb row plus the facades leave less than a car-width
lane — the "parking with no entry/exit" defect.
"""
from __future__ import annotations

import math
import os
import re

from shapely.geometry import LineString, Point, Polygon
from shapely.strtree import STRtree

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
NUM = re.compile(r"\{(-?[\d.]+)f, (-?[\d.]+)f\}")


def parse_pts(text, name):
    m = re.search(rf"static const vec2 {name}\[\] = \{{(.*?)\}};", text, re.S)
    if not m:
        return None
    return [(float(a), float(b)) for a, b in NUM.findall(m.group(1))]


def parse_table(text, table):
    m = re.search(rf"static const Gtams\w+ {table}\[\] = \{{(.*?)\n\}};", text, re.S)
    if not m:
        return []
    return [l.strip().rstrip(",") for l in m.group(1).splitlines() if l.strip() and not l.strip().startswith("//")]


def load(path, way_table, mass_table):
    text = open(path).read()
    ways = []
    for row in parse_table(text, way_table):
        m = re.match(r"\{(\w+), \w+_N, ([\d.]+)f, (-?[\d.]+)f, (\d+), \"(.*)\"\}", row)
        if not m:
            continue
        arr, width, offset, kind, name = m.groups()
        pts = parse_pts(text, arr)
        if pts and len(pts) >= 2:
            ways.append({"pts": pts, "width": float(width), "offset": float(offset), "kind": int(kind), "name": name})
    masses = []
    for row in parse_table(text, mass_table):
        m = re.match(r"\{(\w+), \w+_N, \w+, \w+, ([\d.]+)f, (-?[\d.]+)f, (-?[\d.]+)f, (\d+)\}", row)
        if not m:
            continue
        arr = m.group(1)
        pts = parse_pts(text, arr)
        if pts:
            masses.append(Polygon(pts))
    return ways, masses


def facade_dist(x, z, dx, dz, tree, polys, reach=16.0):
    """Distance along ray (dx,dz) to the first mass boundary, or None."""
    line = LineString([(x, z), (x + dx * reach, z + dz * reach)])
    hits = tree.query(line)
    best = None
    for i in hits:
        inter = line.intersection(polys[i])
        if inter.is_empty:
            continue
        d = inter.distance(Point(x, z))
        if best is None or d < best:
            best = d
    return best


def kerb_park(width, car_half):
    return max(car_half + 0.28, width * 0.5 - car_half - 0.12)


def main():
    ways_a, masses_a = load(os.path.join(ROOT, "src/gtams/base_data.inc"), "GTAMS_WAYS", "GTAMS_MASSES")
    ways_b, masses_b = load(os.path.join(ROOT, "src/gtams/c01_data.inc"), "C01_WAYS", "C01_MASSES")
    ways = ways_a + ways_b
    masses = masses_a + masses_b
    tree = STRtree(masses)
    print(f"ways {len(ways)} masses {len(masses)}")

    rows = []
    for w in ways:
        if w["kind"] not in (0, 4):
            continue
        pts, width = w["pts"], w["width"]
        worst = None
        for i in range(len(pts) - 1):
            ax, az = pts[i]
            bx, bz = pts[i + 1]
            L = math.hypot(bx - ax, bz - az)
            if L < 1e-6:
                continue
            tx, tz = (bx - ax) / L, (bz - az) / L
            nx, nz = -tz, tx
            s = 0.0
            while s <= L:
                px, pz = ax + tx * s, az + tz * s
                dL = facade_dist(px, pz, nx, nz, tree, masses)
                dR = facade_dist(px, pz, -nx, -nz, tree, masses)
                eff = (dL if dL is not None else 16.0) + (dR if dR is not None else 16.0)
                if worst is None or eff < worst[0]:
                    worst = (eff, px, pz, dL, dR)
                s += 4.0
        if worst is None:
            continue
        eff, px, pz, dL, dR = worst
        # Simulate parkQuay after the fix: a car row only where the kerb row leaves
        # >= 1.35 m beside it; scooters may still take the kerb gap.
        free = None
        if dL is not None and dR is not None:
            best_free = -1.0
            for car_half in (0.84, 0.97):
                if width - car_half * 2 < 2.7:
                    continue
                kerb = kerb_park(width, car_half)
                # Row tucked against one facade; the free lane is the opposite
                # facade distance minus how far the body reaches past the centreline.
                for dside, dother in ((dL, dR), (dR, dL)):
                    lane = dother - max(0.0, kerb - car_half)
                    best_free = max(best_free, lane)
            free = best_free if best_free >= 0 else None
        rows.append((eff, width, w["name"] or "?", px, pz, dL, dR, free))

    rows.sort()
    print(f"\n{'effW':>6} {'roadW':>6} {'freeLane':>8}  name @ x,z (dL,dR)")
    bad = tight = 0
    for eff, width, name, px, pz, dL, dR, free in rows:
        flag = ""
        if free is not None and free < 2.3:
            flag = "  <== BLOCKED"
            bad += 1
        elif free is not None and free < 2.9:
            flag = "  (tight)"
            tight += 1
        f = f"{free:8.2f}" if free is not None else "     n/a"
        dl = f"{dL:.1f}" if dL is not None else "--"
        dr = f"{dR:.1f}" if dR is not None else "--"
        print(f"{eff:6.2f} {width:6.2f} {f}  {name} @ {px:.0f},{pz:.0f} ({dl},{dr}){flag}")
    print(f"\nblocked: {bad}  tight: {tight}  total quiet carriageways: {len(rows)}")


if __name__ == "__main__":
    main()