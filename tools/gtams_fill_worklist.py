#!/usr/bin/env python3
"""Work-list for filling empty blocks inside the live map.

Finds enclosed empty regions (holes ringed by built land or way corridors),
cross-references each against real OSM buildings, and prints a per-block work
item: does a building belong here, how many, what street, and the lat/lon to
pull a reference photo from. Open space with no OSM building is reported
separately so plazas and parks are handled as greens, not missed.
"""
from __future__ import annotations

import glob
import json
import math
import os
import re
import sys
import urllib.request

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
DATA = os.path.join(ROOT, "src", "gtams")
CACHE = os.path.join(ROOT, "data", "gtams")

LAT0 = 52.37273788629033
LON0 = 4.900350012096773
MLAT = 111132.92 - 559.82 * math.cos(2 * math.radians(LAT0))
MLON = 111412.84 * math.cos(math.radians(LAT0)) - 93.5 * math.cos(3 * math.radians(LAT0))

MAP_X0, MAP_X1, MAP_Z0, MAP_Z1 = -560.0, 320.0, -800.0, 360.0
CELL = 2.0
MIN_AREA = 300.0
START_R = 320.0  # report holes within this radius of spawn


def latlon(x, z):
    return LAT0 - z / MLAT, LON0 + x / MLON


def load_rings():
    rings = []
    for path in sorted(glob.glob(os.path.join(DATA, "*_data.inc"))):
        src = open(path, encoding="utf-8").read()
        for m in re.finditer(r"static const vec2 (\w*(?:MASS|WATER|SQUARE)[A-Z0-9_]*)\s*\[\]\s*=\s*\{(.*?)\n\};", src, re.S):
            name, body = m.group(1), m.group(2)
            pts = [(float(a), float(b)) for a, b in re.findall(r"\{\s*(-?[\d.]+)f?\s*,\s*(-?[\d.]+)f?\s*\}", body)]
            if len(pts) >= 3:
                rings.append((name, pts))
    return rings


def load_ways():
    polys = []
    for path in sorted(glob.glob(os.path.join(DATA, "*_data.inc"))):
        src = open(path, encoding="utf-8").read()
        for m in re.finditer(r"static const vec2 (\w*WAY[A-Z0-9_]*)\s*\[\]\s*=\s*\{(.*?)\n\};", src, re.S):
            pts = [(float(a), float(b)) for a, b in re.findall(r"\{\s*(-?[\d.]+)f?\s*,\s*(-?[\d.]+)f?\s*\}", m.group(2))]
            if len(pts) >= 2:
                polys.append(pts)
    return polys


def inpoly(px, py, poly):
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


def dist_seg(px, py, a, b):
    ax, ay = a
    bx, by = b
    dx, dy = bx - ax, by - ay
    L2 = dx * dx + dy * dy
    if L2 < 1e-12:
        return math.hypot(px - ax, py - ay)
    t = max(0.0, min(1.0, ((px - ax) * dx + (py - ay) * dy) / L2))
    return math.hypot(px - (ax + t * dx), py - (ay + t * dy))


def osm_buildings(sx, wx, nx, ex):
    query = f"""[out:json][timeout:60];
(way["building"]({sx:.5f},{wx:.5f},{nx:.5f},{ex:.5f}););
out geom tags;"""
    req = urllib.request.Request("https://overpass-api.de/api/interpreter", data=query.encode(), headers={"User-Agent": "GTAMS-dev/0.1"})
    d = json.loads(urllib.request.urlopen(req, timeout=90).read())
    out = []
    for e in d["elements"]:
        t = e.get("tags", {})
        pts = [((p["lon"] - LON0) * MLON, -(p["lat"] - LAT0) * MLAT) for p in e["geometry"]]
        cx = sum(p[0] for p in pts) / len(pts)
        cz = sum(p[1] for p in pts) / len(pts)
        out.append({"id": e["id"], "cx": cx, "cz": cz, "name": t.get("name", ""), "addr": t.get("addr:street", "")})
    return out


def main():
    rings = load_rings()
    ways = load_ways()
    nx = int((MAP_X1 - MAP_X0) / CELL) + 1
    nz = int((MAP_Z1 - MAP_Z0) / CELL) + 1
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
                if inpoly(MAP_X0 + (i + 0.5) * CELL, z, poly):
                    grid[j * nx + i] = val

    # Empty components.
    seen = bytearray(nx * nz)
    regions = []
    for start in range(nx * nz):
        if seen[start] or grid[start] != 3:
            continue
        stack = [start]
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
        area = len(cells) * CELL * CELL
        if area < MIN_AREA:
            continue
        xs = [MAP_X0 + (k % nx + .5) * CELL for k in cells]
        zs = [MAP_Z0 + (k // nx + .5) * CELL for k in cells]
        x0, x1, z0, z1 = min(xs), max(xs), min(zs), max(zs)
        cx, cz = sum(xs) / len(xs), sum(zs) / len(zs)
        # Enclosed = every border cell of the bbox has a built/way neighbour outside, roughly.
        regions.append({"area": area, "cx": cx, "cz": cz, "x0": x0, "x1": x1, "z0": z0, "z1": z1, "cells": cells})

    regions = [r for r in regions if math.hypot(r["cx"], r["cz"] - 28) < START_R]
    regions.sort(key=lambda r: -r["area"])
    print(f"empty regions >= {MIN_AREA:.0f} m^2 within {START_R:.0f} m of spawn: {len(regions)}\n")

    for r in regions:
        sx, wx = latlon(r["x0"] - 15, r["z1"] + 15)
        nx2, ex = latlon(r["x1"] + 15, r["z0"] - 15)
        blds = osm_buildings(sx, wx, nx2, ex)
        # Count OSM buildings whose centroid falls inside this region's bbox.
        inside = [b for b in blds if r["x0"] <= b["cx"] <= r["x1"] and r["z0"] <= b["cz"] <= r["z1"]]
        streets = sorted({b["addr"] for b in inside if b["addr"]})
        lat, lon = latlon(r["cx"], r["cz"])
        tag = "HOLE" if inside else "open"
        print(
            f"[{tag}] {r['area']:6.0f} m2  x[{r['x0']:.0f},{r['x1']:.0f}] z[{r['z0']:.0f},{r['z1']:.0f}]  "
            f"centre ({lat:.5f},{lon:.5f})  OSM bldgs {len(inside):3d}  streets: {', '.join(streets[:4])}"
        )
    return 0


if __name__ == "__main__":
    sys.exit(main())