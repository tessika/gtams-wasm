#!/usr/bin/env python3
"""Bake Amsterdam street furniture for the current GTAMS map bounds.

Positions come from the municipal waste-container register and OpenStreetMap.
The game uses these as placement references, not as a surveyed replica.

Output: src/gtams/street_data.inc
Cache: data/gtams/street_osm.json, data/gtams/street_bins.json
"""
from __future__ import annotations

import json
import os
import urllib.request
from importlib.machinery import SourceFileLoader

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
OUT = os.path.join(ROOT, "src", "gtams", "street_data.inc")
OSM_CACHE = os.path.join(ROOT, "data", "gtams", "street_osm.json")
BIN_CACHE = os.path.join(ROOT, "data", "gtams", "street_bins.json")
A01 = SourceFileLoader("bake_gtams_a01", os.path.join(ROOT, "tools", "bake_gtams_a01.py")).load_module()

MAP = (-320.0, 320.0, -340.0, 360.0)
OSM_BBOX = (52.3692, 4.8952, 52.3761, 4.9055)  # south, west, north, east
UA = {"User-Agent": "gtams-street-bake"}


def fetch(url: str, dest: str, data: bytes | None = None) -> dict:
    if os.path.exists(dest) and data is None:
        with open(dest) as f:
            return json.load(f)
    req = urllib.request.Request(url, data=data, headers=UA)
    with urllib.request.urlopen(req, timeout=90) as r:
        raw = r.read()
    os.makedirs(os.path.dirname(dest), exist_ok=True)
    with open(dest, "wb") as f:
        f.write(raw)
    return json.loads(raw)


def inside(x: float, z: float) -> bool:
    return MAP[0] + 2 <= x <= MAP[1] - 2 and MAP[2] + 2 <= z <= MAP[3] - 2


def load_bins() -> list[dict]:
    if os.path.exists(BIN_CACHE):
        with open(BIN_CACHE) as f:
            return json.load(f)
    rows = []
    page = 1
    while True:
        url = (
            "https://api.data.amsterdam.nl/v1/huishoudelijkafval/container/"
            f"?_format=json&_pageSize=500&status=1&page={page}"
        )
        req = urllib.request.Request(url, headers=UA)
        with urllib.request.urlopen(req, timeout=90) as r:
            payload = json.loads(r.read())
        batch = payload.get("_embedded", {}).get("container", [])
        if not batch:
            break
        for c in batch:
            if c.get("verwijderdDp"):
                continue
            geom = c.get("geometrie") or {}
            coords = geom.get("coordinates") or []
            if len(coords) < 2:
                continue
            lat, lon = A01.rd_to_wgs(float(coords[0]), float(coords[1]))
            x, z = A01.xz(lat, lon)
            if not inside(x, z):
                continue
            frac = str(c.get("fractieCode") or "1")
            rows.append({"x": round(x, 3), "z": round(z, 3), "frac": frac, "id": c.get("idNummer") or ""})
        if "next" not in payload.get("_links", {}):
            break
        page += 1
        if page > 80:
            break
    rows.sort(key=lambda r: (r["z"], r["x"]))
    os.makedirs(os.path.dirname(BIN_CACHE), exist_ok=True)
    with open(BIN_CACHE, "w") as f:
        json.dump(rows, f)
    return rows


def load_osm() -> dict:
    query = f"""[out:json][timeout:60];
(
  node["highway"="traffic_signals"]({OSM_BBOX[0]},{OSM_BBOX[1]},{OSM_BBOX[2]},{OSM_BBOX[3]});
  node["highway"="street_lamp"]({OSM_BBOX[0]},{OSM_BBOX[1]},{OSM_BBOX[2]},{OSM_BBOX[3]});
  node["amenity"="bicycle_parking"]({OSM_BBOX[0]},{OSM_BBOX[1]},{OSM_BBOX[2]},{OSM_BBOX[3]});
  node["amenity"="waste_basket"]({OSM_BBOX[0]},{OSM_BBOX[1]},{OSM_BBOX[2]},{OSM_BBOX[3]});
  way["highway"]["name"]({OSM_BBOX[0]},{OSM_BBOX[1]},{OSM_BBOX[2]},{OSM_BBOX[3]});
);
out body;
>;
out skel qt;
"""
    return fetch("https://overpass-api.de/api/interpreter", OSM_CACHE, query.encode())


def cstr(s: str) -> str:
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def main() -> None:
    bins = load_bins()
    osm = load_osm()
    nodes = {e["id"]: e for e in osm["elements"] if e["type"] == "node"}
    lamps, signals, racks, baskets = [], [], [], []
    names: list[str] = []
    plates = []
    for e in osm["elements"]:
        if e["type"] != "node":
            continue
        tags = e.get("tags") or {}
        x, z = A01.xz(e["lat"], e["lon"])
        if not inside(x, z):
            continue
        item = {"x": round(x, 3), "z": round(z, 3)}
        if tags.get("highway") == "street_lamp":
            lamps.append(item)
        elif tags.get("highway") == "traffic_signals":
            signals.append(item)
        elif tags.get("amenity") == "bicycle_parking":
            racks.append(item)
        elif tags.get("amenity") == "waste_basket":
            baskets.append(item)
    for e in osm["elements"]:
        if e["type"] != "way":
            continue
        name = (e.get("tags") or {}).get("name")
        if not name or name in names:
            continue
        pts = []
        for nid in e.get("nodes") or []:
            n = nodes.get(nid)
            if not n:
                continue
            pts.append(A01.xz(n["lat"], n["lon"]))
        if len(pts) < 2:
            continue
        mid = pts[len(pts) // 2]
        if not inside(mid[0], mid[1]):
            continue
        names.append(name)
        plates.append({"x": round(mid[0], 3), "z": round(mid[1], 3), "name": len(names) - 1})
    names_out = names

    def emit_pts(label: str, rows: list[dict]) -> None:
        out.write(f"static const vec2 {label}[] = {{\n")
        if not rows:
            out.write("    {0, 0}\n")
        for r in rows:
            out.write(f"    {{{r['x']:.3f}f, {r['z']:.3f}f}},\n")
        out.write("};\n")
        out.write(f"static const int {label}_N = {len(rows)};\n\n")

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w") as out:
        out.write("// Generated by tools/bake_gtams_street.py. Do not edit by hand.\n")
        out.write("// Underground containers: Amsterdam huishoudelijkafval register.\n")
        out.write("// Lamps, signals, racks, baskets, and street plates: OpenStreetMap.\n\n")
        out.write("static const vec2 GTAMS_BIN[] = {\n")
        if not bins:
            out.write("    {0, 0}\n")
        for r in bins:
            out.write(f"    {{{r['x']:.3f}f, {r['z']:.3f}f}},\n")
        out.write("};\n")
        out.write(f"static const int GTAMS_BIN_N = {len(bins)};\n")
        out.write("static const unsigned char GTAMS_BIN_FRAC[] = {\n")
        if not bins:
            out.write("    1\n")
        for r in bins:
            code = r["frac"] if r["frac"].isdigit() else "1"
            out.write(f"    {int(code)},\n")
        out.write("};\n\n")
        emit_pts("GTAMS_LAMP", lamps)
        emit_pts("GTAMS_SIGNAL", signals)
        emit_pts("GTAMS_RACK", racks)
        emit_pts("GTAMS_BASKET", baskets)
        out.write("static const char *GTAMS_PLATE_NAME[] = {\n")
        if not names_out:
            out.write('    ""\n')
        for n in names_out:
            out.write(f"    {cstr(n)},\n")
        out.write("};\n")
        out.write(f"static const int GTAMS_PLATE_NAME_N = {len(names_out)};\n\n")
        out.write("struct GtamsPlate { vec2 p; int name; };\n")
        out.write("static const GtamsPlate GTAMS_PLATE[] = {\n")
        if not plates:
            out.write("    {{0, 0}, 0}\n")
        for p in plates:
            out.write(f"    {{{{{p['x']:.3f}f, {p['z']:.3f}f}}, {p['name']}}},\n")
        out.write("};\n")
        out.write(f"static const int GTAMS_PLATE_N = {len(plates)};\n")
    print(f"bins {len(bins)} lamps {len(lamps)} signals {len(signals)} racks {len(racks)} baskets {len(baskets)} plates {len(plates)}")


if __name__ == "__main__":
    main()
