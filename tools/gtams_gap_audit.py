#!/usr/bin/env python3
"""Ground-truth gap audit for the live map.

Matches every real OSM building and green polygon inside the live MAP bounds
against the baked mass centroids from all *_data.inc files. Reports what is
missing (unbuilt blocks) and what green space exists but has no representation
in the game. This is the authoritative work-list; the raster empty-region
audit over-reports because empty cells thread between buildings.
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

MAP_X0, MAP_X1, MAP_Z0, MAP_Z1 = -560.0, 320.0, -800.0, 360.0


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


def ring_pts(e):
    return [xz(p["lat"], p["lon"]) for p in e["geometry"]]


def centroid(pts):
    return sum(p[0] for p in pts) / len(pts), sum(p[1] for p in pts) / len(pts)


def area(pts):
    a = 0.0
    for i, p in enumerate(pts):
        q = pts[(i + 1) % len(pts)]
        a += p[0] * q[1] - q[0] * p[1]
    return abs(a) * 0.5


def main():
    baked = baked_centroids()
    print(f"baked mass centroids: {len(baked)}")
    d = json.load(open(OSM))

    def near(x, z, r):
        r2 = r * r
        return any((bx - x) ** 2 + (bz - z) ** 2 < r2 for bx, bz in baked)

    missing_b = []
    greens = []
    for e in d["elements"]:
        if e.get("type") != "way":
            continue
        t = e.get("tags", {})
        pts = ring_pts(e)
        if len(pts) < 3:
            continue
        cx, cz = centroid(pts)
        if not (MAP_X0 - 20 <= cx <= MAP_X1 + 20 and MAP_Z0 - 20 <= cz <= MAP_Z1 + 20):
            continue
        if "building" in t:
            if t.get("building") in ("houseboat", "roof", "transportation", "train_station"):
                continue
            if area(pts) < 15:
                continue
            if not near(cx, cz, 14):
                missing_b.append({"id": e["id"], "cx": cx, "cz": cz, "h": t.get("height", ""), "levels": t.get("building:levels", ""), "name": t.get("name", ""), "addr": t.get("addr:street", "")})
        kind = t.get("leisure") or t.get("landuse") or ("wood" if t.get("natural") == "wood" else None)
        if kind in ("park", "garden", "grass", "recreation_ground", "meadow", "village_green", "forest", "playground", "pitch", "common"):
            greens.append({"id": e["id"], "cx": cx, "cz": cz, "kind": kind, "name": t.get("name", ""), "area": area(pts)})

    print(f"\nOSM buildings inside live map with no baked mass within 14 m: {len(missing_b)}")
    # Cluster missing buildings by 30 m cell.
    cells = Counter()
    detail = {}
    for b in missing_b:
        key = (round(b["cx"] / 30) * 30, round(b["cz"] / 30) * 30)
        cells[key] += 1
        detail.setdefault(key, []).append(b)
    print(f"{'count':>5}  {'centre x':>8} {'centre z':>8}  {'lat':>9} {'lon':>9}  sample streets")
    for (cx, cz), n in cells.most_common(40):
        ds = detail[(cx, cz)]
        streets = sorted({b["addr"] for b in ds if b["addr"]})[:3]
        lat, lon = latlon(cx, cz)
        print(f"{n:5d}  {cx:8.0f} {cz:8.0f}  {lat:9.5f} {lon:9.5f}  {', '.join(streets)}")

    print(f"\ngreens inside live map: {len(greens)}")
    for g in sorted(greens, key=lambda g: -g["area"]):
        lat, lon = latlon(g["cx"], g["cz"])
        print(f"  {g['kind']:12s} {g['area']:7.0f} m2  ({lat:.5f},{lon:.5f}) x~{g['cx']:.0f} z~{g['cz']:.0f}  {g['name']}")


if __name__ == "__main__":
    main()