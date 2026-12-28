#!/usr/bin/env python3
"""Spawn-area empty report.

Lists every real OSM building and green polygon inside the live map that has no
representation in the baked world, sorted by distance from the spawn point
{x:0, z:28}. This is the authoritative 'what is empty near the start' list:
unbuilt blocks, empty plazas, and missing parks, each with the street it belongs
to and the lat/lon for a street-view reference.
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

SPAWN = (0.0, 28.0)
RADIUS = 400.0
MAP_X0, MAP_X1, MAP_Z0, MAP_Z1 = -560.0, 320.0, -800.0, 360.0


def xz(lat, lon):
    return ((lon - LON0) * MLON, -(lat - LAT0) * MLAT)


def latlon(x, z):
    return LAT0 - z / MLAT, LON0 + x / MLON


def baked():
    out = []
    for path in sorted(glob.glob(os.path.join(DATA, "*_data.inc"))):
        src = open(path, encoding="utf-8").read()
        for m in re.finditer(r"\{\s*(\w*MASS_\d+),\s*\w+_N,\s*\w*_TRI,\s*\w*_TRI_N,\s*[\d.]+f?,\s*(-?[\d.]+)f?,\s*(-?[\d.]+)f?", src):
            out.append((float(m.group(2)), float(m.group(3))))
    return out


def area(pts):
    a = 0.0
    for i, p in enumerate(pts):
        q = pts[(i + 1) % len(pts)]
        a += p[0] * q[1] - q[0] * p[1]
    return abs(a) * 0.5


def main():
    bs = baked()
    d = json.load(open(OSM))
    rows = []
    for e in d["elements"]:
        if e.get("type") != "way":
            continue
        t = e.get("tags", {})
        pts = [xz(p["lat"], p["lon"]) for p in e["geometry"]]
        if len(pts) < 3:
            continue
        cx = sum(p[0] for p in pts) / len(pts)
        cz = sum(p[1] for p in pts) / len(pts)
        dist = math.hypot(cx - SPAWN[0], cz - SPAWN[1])
        if dist > RADIUS:
            continue
        if not (MAP_X0 - 20 <= cx <= MAP_X1 + 20 and MAP_Z0 - 20 <= cz <= MAP_Z1 + 20):
            continue
        if "building" in t and t["building"] not in ("houseboat", "roof", "transportation", "train_station"):
            if area(pts) < 15:
                continue
            if any((bx - cx) ** 2 + (bz - cz) ** 2 < 196 for bx, bz in bs):
                continue
            rows.append((dist, "building", t.get("building"), cx, cz, t.get("addr:street", ""), t.get("name", ""), t.get("height", "") or t.get("building:levels", "")))
        kind = t.get("leisure") or t.get("landuse")
        if kind in ("park", "garden", "grass", "recreation_ground", "playground", "pitch", "common", "village_green"):
            rows.append((dist, "green", kind, cx, cz, t.get("name", ""), "", f"{area(pts):.0f}m2"))

    rows.sort()
    print(f"unbuilt / empty features within {RADIUS:.0f} m of spawn: {len(rows)}\n")
    print(f"{'dist':>5} {'kind':9} {'what':12} {'x':>6} {'z':>6}  street / name")
    for dist, kind, what, cx, cz, street, name, extra in rows:
        lat, lon = latlon(cx, cz)
        label = street or name or ""
        print(f"{dist:5.0f} {kind:9} {str(what):12} {cx:6.0f} {cz:6.0f}  {label[:36]:36} [{lat:.5f},{lon:.5f}] {extra}")


if __name__ == "__main__":
    main()