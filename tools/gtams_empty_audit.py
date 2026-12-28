#!/usr/bin/env python3
"""Raster audit: find empty blocks inside the live MAP bounds.

Reads the baked mass polygons straight out of the *_data.inc files, rasterises
them into a 2 m occupancy grid over the live map, then reports connected empty
regions that are large enough to matter (an unbuilt block or plaza, not a
steeg). Prints the region centre in world metres and in lat/lon so the area can
be looked up against the real city.
"""
from __future__ import annotations

import glob
import math
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
DATA = os.path.join(ROOT, "src", "gtams")

LAT0 = 52.37273788629033
LON0 = 4.900350012096773
MLAT = 111132.92 - 559.82 * math.cos(2 * math.radians(LAT0))
MLON = 111412.84 * math.cos(math.radians(LON0 * math.pi / 180)) - 93.5 * math.cos(
    3 * math.radians(LON0 * math.pi / 180)
)

# Live bounds, kept in sync with MAP_* in src/gtams.cpp.
MAP_X0, MAP_X1, MAP_Z0, MAP_Z1 = -560.0, 320.0, -800.0, 360.0

CELL = 1.0  # metres per occupancy cell
MIN_AREA = 400.0  # m^2 — report holes at least this big


def latlon(x: float, z: float) -> tuple[float, float]:
    return LAT0 - z / MLAT, LON0 + x / MLON


def polygons(path: str) -> list[tuple[str, list[tuple[float, float]]]]:
    """Pull every `static const vec2 NAME[] = { {x, z}, ... };` footprint ring."""
    src = open(path, encoding="utf-8").read()
    out = []
    for m in re.finditer(r"static const vec2 (\w*(?:MASS|WATER|SQUARE|GREEN)[A-Z0-9_]*)\s*\[\]\s*=\s*\{(.*?)\n\};", src, re.S):
        name, body = m.group(1), m.group(2)
        pts = []
        for v in re.finditer(r"\{\s*(-?[\d.]+)f?\s*,\s*(-?[\d.]+)f?\s*\}", body):
            pts.append((float(v.group(1)), float(v.group(2))))
        if len(pts) >= 3:
            out.append((name, pts))
    return out


def ways(path: str) -> list[list[tuple[float, float]]]:
    """Every way centreline polyline in a data file."""
    src = open(path, encoding="utf-8").read()
    out = []
    for m in re.finditer(r"static const vec2 (\w*WAY[A-Z0-9_]*)\s*\[\]\s*=\s*\{(.*?)\n\};", src, re.S):
        body = m.group(2)
        pts = []
        for v in re.finditer(r"\{\s*(-?[\d.]+)f?\s*,\s*(-?[\d.]+)f?\s*\}", body):
            pts.append((float(v.group(1)), float(v.group(2))))
        if len(pts) >= 2:
            out.append(pts)
    return out


def dist_seg(px, py, a, b) -> float:
    ax, ay = a
    bx, by = b
    dx, dy = bx - ax, by - ay
    L2 = dx * dx + dy * dy
    if L2 < 1e-12:
        return math.hypot(px - ax, py - ay)
    t = max(0.0, min(1.0, ((px - ax) * dx + (py - ay) * dy) / L2))
    return math.hypot(px - (ax + t * dx), py - (ay + t * dy))


def near_way(x: float, z: float, polys: list[list[tuple[float, float]]], r: float) -> bool:
    r2 = r * r
    for poly in polys:
        for i in range(len(poly) - 1):
            if dist_seg(x, z, poly[i], poly[i + 1]) <= r:
                return True
    return False


def inpoly(px, py, poly) -> bool:
    inside = False
    n = len(poly)
    j = n - 1
    for i in range(n):
        xi, yi = poly[i]
        xj, yj = poly[j]
        if (yi > py) != (yj > py) and px < (xj - xi) * (py - yi) / (yj - yi) + xi:
            inside = not inside
        j = i
    return inside


def main() -> int:
    rings: list[tuple[str, list[tuple[float, float]]]] = []
    for path in sorted(glob.glob(os.path.join(DATA, "*_data.inc"))):
        polys = polygons(path)
        if polys:
            print(f"{os.path.basename(path):22s} {len(polys):5d} rings")
        rings.extend(polys)
    print(f"total rings: {len(rings)}")

    nx = int((MAP_X1 - MAP_X0) / CELL) + 1
    nz = int((MAP_Z1 - MAP_Z0) / CELL) + 1
    # 0 unknown/outside, 1 built, 2 water, 3 empty
    grid = bytearray([3]) * (nx * nz)
    for name, poly in rings:
        water = "WATER" in name or "SQUARE" in name
        xs = [p[0] for p in poly]
        zs = [p[1] for p in poly]
        i0 = max(0, int((min(xs) - MAP_X0) / CELL) - 1)
        i1 = min(nx - 1, int((max(xs) - MAP_X0) / CELL) + 1)
        j0 = max(0, int((min(zs) - MAP_Z0) / CELL) - 1)
        j1 = min(nz - 1, int((max(zs) - MAP_Z0) / CELL) + 1)
        val = 2 if water else 1
        for j in range(j0, j1 + 1):
            z = MAP_Z0 + (j + 0.5) * CELL
            for i in range(i0, i1 + 1):
                x = MAP_X0 + (i + 0.5) * CELL
                if inpoly(x, z, poly):
                    grid[j * nx + i] = val

    # Connected components of empty cells.
    seen = bytearray(nx * nz)
    regions = []
    stack: list[int] = []
    for start in range(nx * nz):
        if seen[start] or grid[start] != 3:
            continue
        stack.append(start)
        seen[start] = 1
        cells = []
        while stack:
            k = stack.pop()
            cells.append(k)
            i, j = k % nx, k // nx
            for di, dj in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                a, b = i + di, j + dj
                if 0 <= a < nx and 0 <= b < nz:
                    nk = b * nx + a
                    if not seen[nk] and grid[nk] == 3:
                        seen[nk] = 1
                        stack.append(nk)
        if len(cells) * CELL * CELL >= MIN_AREA:
            xs = [MAP_X0 + (k % nx + .5) * CELL for k in cells]
            zs = [MAP_Z0 + (k // nx + .5) * CELL for k in cells]
            # Interior cells: every 4-neighbour is built or water. These are the real holes;
            # the rest of the region is just open sky beyond the map edge.
            inner = [
                k
                for k in cells
                if all(
                    0 <= (k % nx) + di < nx and 0 <= (k // nx) + dj < nz and grid[(k // nx + dj) * nx + (k % nx) + di] != 3
                    for di, dj in ((1, 0), (-1, 0), (0, 1), (0, -1))
                )
            ]
            regions.append(
                {
                    "area": len(cells) * CELL * CELL,
                    "inner": len(inner) * CELL * CELL,
                    "cells": inner or cells,
                    "cx": sum(xs) / len(xs),
                    "cz": sum(zs) / len(zs),
                    "x0": min(xs),
                    "x1": max(xs),
                    "z0": min(zs),
                    "z1": max(zs),
                }
            )
    regions.sort(key=lambda r: -r["inner"])

    print(f"\nempty regions >= {MIN_AREA:.0f} m^2: {len(regions)}   (interior = fully enclosed by built land)\n")
    print(f"{'total':>8} {'interior':>8} {'centre x':>9} {'centre z':>9}  {'lat':>10} {'lon':>10}  extent")
    for r in regions[:60]:
        lat, lon = latlon(r["cx"], r["cz"])
        print(
            f"{r['area']:8.0f} {r['inner']:8.0f} {r['cx']:9.1f} {r['cz']:9.1f}  {lat:10.5f} {lon:10.5f}  "
            f"x[{r['x0']:.0f},{r['x1']:.0f}] z[{r['z0']:.0f},{r['z1']:.0f}]"
        )

    # Coarse ASCII map of the live area, spawn at the centre.
    STEP = 8
    print("\nlive map (8 m cells, spawn at x=0 z=28 marked @, # built, ~ water, o way corridor, . empty):\n")
    all_ways: list[list[tuple[float, float]]] = []
    for path in sorted(glob.glob(os.path.join(DATA, "*_data.inc"))):
        all_ways.extend(ways(path))
    print("        " + "".join(str(int(abs((MAP_X0 + i * STEP) / 100)) % 10) if (MAP_X0 + i * STEP) % 100 == 0 else " " for i in range(0, nx, STEP)))
    for j in range(0, nz, STEP):
        z = MAP_Z0 + j * CELL
        row = f"{z:6.0f} "
        for i in range(0, nx, STEP):
            x = MAP_X0 + i * CELL
            k = j * nx + i
            ch = {1: "#", 2: "~", 3: "."}[grid[k]]
            if grid[k] == 3 and near_way(x, z, all_ways, 4.0):
                ch = "o"
            if abs(x) < CELL * STEP / 2 and abs(z - 28) < CELL * STEP / 2:
                ch = "@"
            row += ch
        print(row)
    return 0


if __name__ == "__main__":
    sys.exit(main())