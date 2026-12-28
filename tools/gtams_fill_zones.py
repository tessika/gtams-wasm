#!/usr/bin/env python3
"""Cluster the missing buildings from gtams_gap_audit into contiguous fill zones.

Outputs named zones with bounding boxes, building counts, and the street names
that run through each, so expansion agents can claim whole zones instead of
chasing individual buildings.
"""
from __future__ import annotations

import glob
import json
import math
import os
import re
from collections import Counter

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
DATA = os.path.join(ROOT, "src", "gtams")
OSM = os.path.join(ROOT, "data", "gtams", "live_map_osm.json")

LAT0 = 52.37273788629033
LON0 = 4.900350012096773
MLAT = 111132.92 - 559.82 * math.cos(2 * math.radians(LAT0))
MLON = 111412.84 * math.cos(math.radians(LAT0)) - 93.5 * math.cos(3 * math.radians(LAT0))

CELL = 60.0  # bucket size for clustering


def xz(lat, lon):
    return ((lon - LON0) * MLON, -(lat - LAT0) * MLAT)


def latlon(x, z):
    return LAT0 - z / MLAT, LON0 + x / MLON


def baked_centroids():
    out = []
    for path in sorted(glob.glob(os.path.join(DATA, "*_data.inc"))):
        src = open(path, encoding="utf-8").read()
        for m in re.finditer(r"\{\s*(\w*MASS_\d+),\s*\w+_N,\s*\w*_TRI,\s*\w*_TRI_N,\s*[\d.]+f?,\s*(-?[\d.]+)f?,\s*(-?[\d.]+)f?", src):
            out.append((float(m.group(2)), float(m.group(3))))
    return out


def main():
    baked = baked_centroids()
    d = json.load(open(OSM))
    miss = []
    for e in d["elements"]:
        if e.get("type") != "way":
            continue
        t = e.get("tags", {})
        if "building" not in t or t["building"] in ("houseboat", "roof", "transportation", "train_station"):
            continue
        pts = [xz(p["lat"], p["lon"]) for p in e["geometry"]]
        cx = sum(p[0] for p in pts) / len(pts)
        cz = sum(p[1] for p in pts) / len(pts)
        if not (-580 <= cx <= 340 and -820 <= cz <= 380):
            continue
        if any((bx - cx) ** 2 + (bz - cz) ** 2 < 196 for bx, bz in baked):
            continue
        miss.append((cx, cz, t.get("addr:street", ""), e["id"]))

    # Flood-fill occupied 60m buckets into zones.
    occ = Counter()
    for cx, cz, _, _ in miss:
        occ[(round(cx / CELL), round(cz / CELL))] += 1
    seen = set()
    zones = []
    for start in list(occ):
        if start in seen:
            continue
        stack = [start]
        seen.add(start)
        comp = []
        while stack:
            k = stack.pop()
            comp.append(k)
            i, j = k
            for di in (-1, 0, 1):
                for dj in (-1, 0, 1):
                    nk = (i + di, j + dj)
                    if nk in occ and nk not in seen:
                        seen.add(nk)
                        stack.append(nk)
        xs = [k[0] * CELL for k in comp]
        zs = [k[1] * CELL for k in comp]
        n = sum(occ[k] for k in comp)
        zones.append({"n": n, "x0": min(xs) - CELL / 2, "x1": max(xs) + CELL / 2, "z0": min(zs) - CELL / 2, "z1": max(zs) + CELL / 2})

    zones.sort(key=lambda z: -z["n"])
    print(f"missing buildings: {len(miss)}   zones: {len(zones)}\n")
    print(f"{'bldgs':>6}  {'x range':>16} {'z range':>16}  streets")
    for z in zones:
        if z["n"] < 8:
            continue
        streets = sorted({s for cx, cz, s, _ in miss if z["x0"] <= cx <= z["x1"] and z["z0"] <= cz <= z["z1"] and s})
        lat, lon = latlon((z["x0"] + z["x1"]) / 2, (z["z0"] + z["z1"]) / 2)
        print(f"{z['n']:6d}  x[{z['x0']:6.0f},{z['x1']:6.0f}] z[{z['z0']:6.0f},{z['z1']:6.0f}]  ({lat:.4f},{lon:.4f})  {', '.join(streets[:6])}")


if __name__ == "__main__":
    main()