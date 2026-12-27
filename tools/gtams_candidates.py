#!/usr/bin/env python3
"""List valid retail placement spots along named streets.

For each named carriageway, walks the centreline in ~4 m steps and reports where the
engine gates would accept a storefront: corridor >= 6.2 m, a baked mass within 18 m,
inside the live MAP. Prints metre-along-street positions so real addresses can be
matched to geometry.

Usage: python3 tools/gtams_candidates.py "Warmoesstraat" "Damrak" ...
"""
from __future__ import annotations

import math
import sys

sys.path.insert(0, __file__.rsplit("/", 1)[0])
import gtams_place as gp


def main():
    names = sys.argv[1:] or ["Warmoesstraat"]
    ways, masses = gp.load_baked()
    waters = gp.load_waters()
    grid = gp.MassGrid(masses)

    for name in names:
        polys = [w for w in ways if w["name"] == name and gp.carriage(w["kind"])]
        if not polys:
            print(f"== {name}: NOT FOUND ==\n")
            continue
        print(f"== {name} ==")
        for w in polys:
            pts = w["pts"]
            walked = 0.0
            last = None
            for i in range(len(pts) - 1):
                a, b = pts[i], pts[i + 1]
                L = math.hypot(b[0] - a[0], b[1] - a[1])
                steps = max(1, int(L // 4))
                for k in range(steps + 1):
                    t = k / steps
                    x = a[0] + (b[0] - a[0]) * t
                    z = a[1] + (b[1] - a[1]) * t
                    s = walked + L * t
                    if last is not None and abs(s - last) < 3.5:
                        continue
                    last = s
                    if not (gp.MAP_X0 + 4 <= x <= gp.MAP_X1 - 4 and gp.MAP_Z0 + 4 <= z <= gp.MAP_Z1 - 4):
                        continue
                    cor = gp.street_corridor(x, z, ways, grid, waters)
                    dm = grid.dist(x, z, 20)
                    ok = cor >= gp.CORRIDOR_MIN and dm <= gp.MASS_SNAP
                    flag = "OK " if ok else "no "
                    print(f"  {flag}{s:6.1f}m  x={x:8.2f} z={z:8.2f}  cor={cor:6.2f} mass={dm:5.1f}")
                walked += L
        print()


if __name__ == "__main__":
    main()