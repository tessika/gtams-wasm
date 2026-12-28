#!/usr/bin/env python3
"""Split missing buildings into interior holes (fill now) vs frontier (expand later).

For each cluster of unbuilt OSM buildings inside the live map, measure how
enclosed it is: the fraction of the cluster's bounding-box perimeter that sits
next to already-baked land. Highly enclosed clusters are holes the player is
surrounded by and should be filled now. Clusters on the edge of built territory
are the westward frontier and belong to the expansion strips, not the fill pass.
"""
from __future__ import annotations

import glob
import json
import math
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
DATA = os.path.join(ROOT, "src", "gtams")
OSM = os.path.join(ROOT, "data", "gtams", "live_map_osm.json")

LAT0 = 52.37273788629033
LON0 = 4.900350012096773
MLAT = 111132.92 - 559.82 * math.cos(2 * math.radians(LAT0))
MLON = 111412.84 * math.cos(math.radians(LAT0)) - 93.5 * math.cos(3 * math.radians(LAT0))

MAP_X0, MAP_X1, MAP_Z0, MAP_Z1 = -560.0, 320.0, -800.0, 360.0
CELL = 25.0


def xz(lat, lon):
    return ((lon - LON0) * MLON, -(lat - LAT0) * MLAT)


def latlon(x, z):
    return LAT0 - z / MLAT, LON0 + x / MLON


def baked_boxes():
    """Bounding boxes of every baked mass, as (x0,x1,z0,z1)."""
    boxes = []
    for path in sorted(glob.glob(os.path.join(DATA, "*_data.inc"))):
        src = open(path, encoding="utf-8").read()
        for m in re.finditer(r"static const vec2 (\w*MASS_\d+)\[\] = \{(.*?)\n\};", src, re.S):
            pts = [(float(a), float(b)) for a, b in re.findall(r"\{\s*(-?[\d.]+)f?\s*,\s*(-?[\d.]+)f?\s*\}", m.group(2))]
            if len(pts) < 3:
                continue
            xs = [p[0] for p in pts]
            zs = [p[1] for p in pts]
            boxes.append((min(xs), max(xs), min(zs), max(zs)))
    return boxes


def main():
    boxes = baked_boxes()
    print(f"baked mass boxes: {len(boxes)}")
    d = json.load(open(OSM))
    miss = []
    for e in d["elements"]:
        if e.get("type") != "way":
            continue
        t = e.get("tags", {})
        if "building" not in t or t["building"] in ("houseboat", "roof", "transportation", "train_station"):
            continue
        pts = [xz(p["lat"], p["lon"]) for p in e["geometry"]]
        if len(pts) < 3:
            continue
        a = abs(sum(pts[i][0] * pts[(i + 1) % len(pts)][1] - pts[(i + 1) % len(pts)][0] * pts[i][1] for i in range(len(pts)))) / 2
        if a < 15:
            continue
        cx = sum(p[0] for p in pts) / len(pts)
        cz = sum(p[1] for p in pts) / len(pts)
        if not (MAP_X0 - 20 <= cx <= MAP_X1 + 20 and MAP_Z0 - 20 <= cz <= MAP_Z1 + 20):
            continue
        # already baked? nearest box within 14 m
        near = anynot = False
        for bx0, bx1, bz0, bz1 in boxes:
            dx = max(bx0 - cx, 0, cx - bx1)
            dz = max(bz0 - cz, 0, cz - bz1)
            if dx * dx + dz * dz < 196:
                near = True
                break
        if near:
            continue
        miss.append((cx, cz, t.get("addr:street", ""), e["id"]))

    print(f"unbuilt buildings inside live map: {len(miss)}")

    # Cluster by 25 m buckets, flood-fill.
    occ = {}
    for cx, cz, s, oid in miss:
        occ.setdefault((round(cx / CELL), round(cz / CELL)), []).append((cx, cz, s, oid))
    seen = set()
    clusters = []
    for start in list(occ):
        if start in seen:
            continue
        stack = [start]
        seen.add(start)
        comp = []
        while stack:
            k = stack.pop()
            comp.extend(occ[k])
            i, j = k
            for di in (-1, 0, 1):
                for dj in (-1, 0, 1):
                    nk = (i + di, j + dj)
                    if nk in occ and nk not in seen:
                        seen.add(nk)
                        stack.append(nk)
        xs = [p[0] for p in comp]
        zs = [p[1] for p in comp]
        x0, x1, z0, z1 = min(xs) - 8, max(xs) + 8, min(zs) - 8, max(zs) + 8
        # Enclosure: sample the bbox perimeter, fraction near a baked box.
        per = 0
        hit = 0
        step = 10.0
        for x in _range(x0, x1, step):
            for z in (z0, z1):
                per += 1
                hit += 1 if _near_box(x, z, boxes, 20) else 0
        for z in _range(z0, z1, step):
            for x in (x0, x1):
                per += 1
                hit += 1 if _near_box(x, z, boxes, 20) else 0
        enc = hit / per if per else 0
        streets = sorted({s for _, _, s, _ in comp if s})
        clusters.append({"n": len(comp), "x0": x0, "x1": x1, "z0": z0, "z1": z1, "enc": enc, "streets": streets})

    clusters.sort(key=lambda c: -c["n"])
    print(f"\n{'bldgs':>6} {'enc':>5}  {'x range':>16} {'z range':>16}  class  streets")
    for c in clusters:
        if c["n"] < 4:
            continue
        cls = "HOLE" if c["enc"] >= 0.6 else ("edge" if c["enc"] >= 0.35 else "frontier")
        lat, lon = latlon((c["x0"] + c["x1"]) / 2, (c["z0"] + c["z1"]) / 2)
        print(f"{c['n']:6d} {c['enc']:5.2f}  x[{c['x0']:6.0f},{c['x1']:6.0f}] z[{c['z0']:6.0f},{c['z1']:6.0f}]  {cls:8}  {', '.join(c['streets'][:5])}")


def _range(a, b, step):
    x = a
    while x <= b:
        yield x
        x += step


def _near_box(x, z, boxes, r):
    r2 = r * r
    for bx0, bx1, bz0, bz1 in boxes:
        dx = max(bx0 - x, 0, x - bx1)
        dz = max(bz0 - z, 0, z - bz1)
        if dx * dx + dz * dz < r2:
            return True
    return False


if __name__ == "__main__":
    main()