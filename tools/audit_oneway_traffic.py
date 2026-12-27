#!/usr/bin/env python3
"""One-way audit for GTAms street traffic.

Mirrors the engine's lane assignment in src/gtams/roads.inc exactly, including the corridor
measure it actually uses:

    corW = gtamsCorridor(mid, normal)      # two raymarches, capped at 9 m reach
    half = max(1.2, corW * 0.5 - 1.05)
    lane = min(1.15 if width < 5.4 else 1.65, half)
    oneWay = corW < 4.4

`gtamsCorridor` (facade and canal edge to facade and canal edge) is NOT the same as
`gtamsStreetCorridor` (the retail gate); the road graph uses the former. Auditing with the wrong
one reports absurd corridors such as 134 m down the middle of the city, which an earlier draft of
this file did.

A street that is two-way in a corridor too narrow to pass two vehicles is the head-on holdup: two
cars meet and neither can back up.

Usage:
  python3 tools/audit_oneway_traffic.py
"""
from __future__ import annotations

import math
import os
import sys
from collections import defaultdict

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, ROOT + "/tools")

from gtams_place import MassGrid, carriage, load_baked, load_waters, point_in  # noqa: E402

REACH = 9.0             # gtamsCorridor reach, engine default
STEP = 0.3              # raymarch step
ONEWAY_CORRIDOR = 4.4   # below this roads.inc drops the back lane
PASS_MIN = 5.6          # below this two cars cannot pass comfortably even head in

MAP_X0, MAP_X1, MAP_Z0, MAP_Z1 = -470.0, 320.0, -800.0, 360.0


def make_corridor(grid, waters):
    """Mirror of gtamsCorridor: distance from a point to the nearest facade or canal wall."""

    def ray(x, z, sx, sz):
        s = STEP
        while s <= REACH:
            px, pz = x + sx * s, z + sz * s
            if grid.inside(px, pz):
                return s
            for poly in waters:
                if point_in(px, pz, poly):
                    return s
            s += STEP
        return REACH

    def corridor(x, z, nx, nz):
        return ray(x, z, nx, nz) + ray(x, z, -nx, -nz)

    return corridor


def main():
    ways, masses = load_baked()
    waters = load_waters()
    grid = MassGrid(masses)
    corridor = make_corridor(grid, waters)

    per_street = defaultdict(list)
    for w in ways:
        if not carriage(w["kind"]):
            continue
        pts = w["pts"]
        for i in range(len(pts) - 1):
            a, b = pts[i], pts[i + 1]
            L = math.hypot(b[0] - a[0], b[1] - a[1])
            if L < 6.0:
                continue
            n = max(1, int(L // 6))
            for k in range(n):
                t = (k + 0.5) / n
                x = a[0] + (b[0] - a[0]) * t
                z = a[1] + (b[1] - a[1]) * t
                if not (MAP_X0 + 4 <= x <= MAP_X1 - 4 and MAP_Z0 + 4 <= z <= MAP_Z1 - 4):
                    continue
                # roads.inc measures perpendicular to the segment through its midpoint.
                dx, dz = b[0] - a[0], b[1] - a[1]
                ll = math.hypot(dx, dz) or 1.0
                mx, mz = (a[0] + b[0]) * 0.5, (a[1] + b[1]) * 0.5
                cor = corridor(mx, mz, -dz / ll, dx / ll)
                per_street[w["name"] or "(unnamed)"].append((round(x, 1), round(z, 1), round(cor, 2)))

    bad = []
    print(f"{'STREET':30s} {'n':>4s} {'tight2w':>7s} {'oneW':>5s} {'minCor':>7s} {'maxCor':>7s}  verdict")
    print("-" * 92)
    for name in sorted(per_street, key=lambda s: s.lower()):
        rows = per_street[name]
        cors = [r[2] for r in rows]
        lo, hi = min(cors), max(cors)
        oneway = [r for r in rows if r[2] < ONEWAY_CORRIDOR]
        tight = [r for r in rows if ONEWAY_CORRIDOR <= r[2] < PASS_MIN]
        if tight:
            verdict = "TIGHT AND TWO-WAY -> head-on risk"
            bad.append((name, tight))
        elif lo >= PASS_MIN:
            verdict = "comfortable two-way ok"
        else:
            verdict = "narrow, one-way ok"
        print(f"{name[:30]:30s} {len(rows):4d} {len(tight):7d} {len(oneway):5d} {lo:7.2f} {hi:7.2f}  {verdict}")

    print()
    if bad:
        print(f"{len(bad)} street(s) carry two-way traffic in a corridor too narrow to pass:")
        for name, rows in bad:
            ex = " ".join(f"({r[0]},{r[1]} cor {r[2]})" for r in rows[:5])
            print(f"  {name}: {len(rows)} sample(s)  {ex}")
        return 1
    print("No two-way carriageway sits in a corridor too narrow for two vehicles to pass.")
    return 0


if __name__ == "__main__":
    sys.exit(main())