#!/usr/bin/env python3
"""Bake GTAMS work unit A-02, first north block: bouwblok YA58.

YA58 is the Nieuwmarkt / Zeedijk corner block on the north-west of the square.
Coffeeshop The Jolly Joker occupies BAG pand 0363100012177902 (Nieuwmarkt 4A /
Zeedijk 138, bouwjaar 1805).

Sources, in this order:
  1. Gemeente Amsterdam bouwblok YA58, id 03630012096393.
  2. BAG pand footprints and verblijfsobject addresses from PDOK WFS.
  3. 3DBAG LoD2.2 wall and roof surfaces, plus maaiveld / eave / nok / peak.
  4. OSM building ways and shop nodes as a measured cross-check.

Output: src/gtams/a02_data.inc
"""
from __future__ import annotations

import json
import math
import os
import sys
import time
import urllib.parse
import urllib.request

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
OUT = os.path.join(ROOT, "src", "gtams", "a02_data.inc")
CACHE = os.path.join(ROOT, "data", "gtams")
sys.path.insert(0, os.path.dirname(__file__))
import bake_gtams_a01 as a01  # same origin, projection, RD polynomial, ear clip

LAT0 = a01.LAT0
LON0 = a01.LON0
UA = "GTAMS-dev/0.1 (local bake)"

BOUWBLOK_ID = "03630012096393"
BOUWBLOK_CODE = "YA58"
JOLLY_PAND = "0363100012177902"

KIND_WALL = 0
KIND_ROOF = 1


def fetch(url: str, dest: str, data: bytes | None = None, headers: dict | None = None) -> None:
    os.makedirs(os.path.dirname(dest), exist_ok=True)
    hdrs = {"User-Agent": UA}
    if headers:
        hdrs.update(headers)
    req = urllib.request.Request(url, data=data, headers=hdrs)
    with urllib.request.urlopen(req, timeout=90) as r:
        body = r.read()
    with open(dest, "wb") as f:
        f.write(body)


def xz(lat: float, lon: float) -> tuple[float, float]:
    return a01.xz(lat, lon)


def rd_to_wgs(x: float, y: float) -> tuple[float, float]:
    return a01.rd_to_wgs(x, y)


def xz_rd(x: float, y: float) -> tuple[float, float]:
    lat, lon = rd_to_wgs(x, y)
    return xz(lat, lon)


def ring_from_rd(coords) -> list[tuple[float, float]]:
    pts = [xz_rd(p[0], p[1]) for p in coords]
    if len(pts) > 1 and math.hypot(pts[0][0] - pts[-1][0], pts[0][1] - pts[-1][1]) < 0.05:
        pts = pts[:-1]
    return a01.clean(pts)


def centroid(poly):
    return (sum(p[0] for p in poly) / len(poly), sum(p[1] for p in poly) / len(poly))


def bouwblok_rd_bbox(bb: dict, pad: float) -> tuple[float, float, float, float]:
    ring = bb["geometrie"]["coordinates"][0]
    xs = [p[0] for p in ring]
    ys = [p[1] for p in ring]
    return min(xs) - pad, min(ys) - pad, max(xs) + pad, max(ys) + pad


def wfs_url(type_name: str, bbox: tuple[float, float, float, float], count: int) -> str:
    params = {
        "service": "WFS",
        "version": "2.0.0",
        "request": "GetFeature",
        "typeName": type_name,
        "outputFormat": "application/json",
        "count": str(count),
        "bbox": f"{bbox[0]:.3f},{bbox[1]:.3f},{bbox[2]:.3f},{bbox[3]:.3f}",
        "crs": "EPSG:28992",
        "srsName": "EPSG:28992",
    }
    return "https://service.pdok.nl/lv/bag/wfs/v2_0?" + urllib.parse.urlencode(params)


def bag_pand_features(bag_pand: dict) -> list[dict]:
    return bag_pand.get("features") or []


def pand_ring(feat: dict) -> list[tuple[float, float]]:
    geom = feat["geometry"]
    if geom["type"] == "Polygon":
        rings = geom["coordinates"]
    elif geom["type"] == "MultiPolygon":
        rings = geom["coordinates"][0]
    else:
        raise RuntimeError(f"unsupported BAG geometry {geom['type']}")
    if len(rings) != 1:
        raise RuntimeError("BAG pand has holes; baker does not invent a stand-in")
    return ring_from_rd(rings[0])


def ensure_sources() -> dict:
    os.makedirs(CACHE, exist_ok=True)
    paths = {
        "bouwblok": os.path.join(CACHE, "a02_bouwblok_YA58.json"),
        "osm": os.path.join(CACHE, "a02_osm.json"),
        "bag_pand": os.path.join(CACHE, "a02_bag_panden.json"),
        "bag_vbo": os.path.join(CACHE, "a02_bag_vbo_YA58.json"),
        "bag3d": os.path.join(CACHE, "a02_3dbag.json"),
    }
    if not os.path.exists(paths["bouwblok"]):
        fetch(
            f"https://api.data.amsterdam.nl/v1/gebieden/bouwblokken/{BOUWBLOK_ID}?_format=json&volgnummer=1",
            paths["bouwblok"],
        )
    bb = json.load(open(paths["bouwblok"]))
    block = ring_from_rd(bb["geometrie"]["coordinates"][0])
    bbox = bouwblok_rd_bbox(bb, 6.0)

    if not os.path.exists(paths["osm"]):
        query = """
[out:json][timeout:60];
(
  way["building"](52.37295,4.89895,52.37370,4.90030);
  relation["building"](52.37295,4.89895,52.37370,4.90030);
  node["amenity"](52.37295,4.89895,52.37370,4.90030);
  node["shop"](52.37295,4.89895,52.37370,4.90030);
  node["addr:housenumber"](52.37295,4.89895,52.37370,4.90030);
  way["highway"](52.37290,4.89890,52.37375,4.90035);
  node["name"~"Jolly|Rock-It|Tyson|Voyagers|Gelderse",i](52.37280,4.89880,52.37400,4.90150);
);
out geom;
"""
        fetch("https://overpass-api.de/api/interpreter", paths["osm"], query.encode())

    if not os.path.exists(paths["bag_pand"]):
        fetch(wfs_url("bag:pand", bbox, 200), paths["bag_pand"])
    if not os.path.exists(paths["bag_vbo"]):
        fetch(wfs_url("bag:verblijfsobject", bbox, 500), paths["bag_vbo"])

    bag_pand = json.load(open(paths["bag_pand"]))
    inside_ids = []
    for feat in bag_pand_features(bag_pand):
        ring = pand_ring(feat)
        if a01.point_in(centroid(ring), block):
            inside_ids.append(str(feat["properties"]["identificatie"]))
    inside_ids = sorted(set(inside_ids))

    bag3d = {}
    if os.path.exists(paths["bag3d"]):
        bag3d = json.load(open(paths["bag3d"]))
        # Previous YD12 bake stored a FeatureCollection. Discard that shape.
        if "features" in bag3d and JOLLY_PAND not in bag3d:
            bag3d = {}
    missing = [pid for pid in inside_ids if pid not in bag3d]
    for i, pid in enumerate(missing):
        url = f"https://api.3dbag.nl/latest/features/collections/pand/items/NL.IMBAG.Pand.{pid}"
        tmp = os.path.join(CACHE, f"_a02_3dbag_{pid}.json")
        fetch(url, tmp)
        bag3d[pid] = json.load(open(tmp))
        os.remove(tmp)
        if i + 1 < len(missing):
            time.sleep(0.12)
    json.dump(bag3d, open(paths["bag3d"], "w"))

    return {
        "bouwblok": bb,
        "osm": json.load(open(paths["osm"])),
        "bag_pand": bag_pand,
        "bag_vbo": json.load(open(paths["bag_vbo"])),
        "bag3d": bag3d,
        "inside_ids": inside_ids,
        "block": block,
    }


def heights_from_attrs(attrs: dict) -> dict:
    ground = attrs.get("b3_z_maaiveld")
    if ground is None:
        ground = attrs.get("b3_h_maaiveld")
    zmax = attrs.get("b3_z_max")
    dak = attrs.get("b3_z_dak_min")
    nok_z = attrs.get("b3_z_nok")
    h_nok = attrs.get("b3_h_nok")
    if dak is None and attrs.get("b3_h_dak_min") is not None and ground is not None:
        dak = float(attrs["b3_h_dak_min"]) + float(ground)
    if ground is None or zmax is None or dak is None:
        raise RuntimeError(f"missing 3DBAG heights: maaiveld={ground} zmax={zmax} dak_min={dak}")
    if h_nok is None and nok_z is not None:
        h_nok = nok_z - ground
    eave = float(dak) - float(ground)
    nok = float(h_nok) if h_nok is not None else float(zmax) - float(ground)
    peak = float(zmax) - float(ground)
    # 3DBAG b3_h_nok can sit a few decimetres above b3_z_max. Collision uses the
    # higher measured envelope so the ridge stays solid.
    envelope = max(peak, nok)
    return {
        "maaiveld": float(ground),
        "eave": eave,
        "nok": nok,
        "peak": peak,
        "envelope": envelope,
        "has_nok": h_nok is not None,
        "year": attrs.get("oorspronkelijkbouwjaar"),
        "osm_note": None,
    }


def bag_mesh(item: dict, ground: float):
    """LoD2.2 walls and roofs in local metres, y above this pand maaiveld."""
    feat = item["feature"]
    raw = a01.bag_vertices(item)
    pts = [(x, z_nap - ground, z) for x, z, z_nap in raw]
    walls, roofs = [], []
    used = set()
    holes = 0
    parts = 0
    for obj in feat["CityObjects"].values():
        geoms = [g for g in (obj.get("geometry") or []) if str(g.get("lod")) == "2.2"]
        if not geoms:
            continue
        parts += 1
        for geom in geoms:
            shells = geom.get("boundaries") or []
            if geom.get("type") == "Solid":
                faces = shells[0] if shells else []
                values = ((geom.get("semantics") or {}).get("values") or [[]])[0]
            else:
                faces = shells
                values = (geom.get("semantics") or {}).get("values") or []
            surfs = (geom.get("semantics") or {}).get("surfaces") or []
            for i, face in enumerate(faces):
                if len(face) > 1:
                    holes += 1
                kind_i = values[i] if i < len(values) else None
                kind = surfs[kind_i]["type"] if kind_i is not None and kind_i < len(surfs) else None
                if kind == "GroundSurface" or kind not in ("WallSurface", "RoofSurface"):
                    continue
                tris = a01.triangulate_face(face, pts)
                dest = walls if kind == "WallSurface" else roofs
                dest.extend(tris)
                for t in tris:
                    used.update(t)
    if not used:
        raise RuntimeError("3DBAG LoD2.2 produced no wall or roof triangles")
    cx = sum(pts[i][0] for i in used) / len(used)
    cz = sum(pts[i][2] for i in used) / len(used)
    c3 = (cx, 0.0, cz)
    remap = {}
    verts = []
    for i in sorted(used):
        remap[i] = len(verts)
        verts.append(pts[i])
    walls = [tuple(remap[k] for k in a01.orient_tri(pts, t, "wall", c3)) for t in walls]
    roofs = [tuple(remap[k] for k in a01.orient_tri(pts, t, "roof", c3)) for t in roofs]
    return verts, walls, roofs, holes, parts


def addresses_for_pand(vbo: dict, pand_id: str) -> list[str]:
    rows = []
    for f in vbo.get("features") or []:
        p = f.get("properties") or {}
        if str(p.get("pandidentificatie")) != str(pand_id):
            continue
        street = p.get("openbare_ruimte") or ""
        hn = p.get("huisnummer")
        hl = p.get("huisletter") or ""
        tv = p.get("toevoeging") or ""
        label = f"{street} {hn}{hl}"
        if tv:
            label += f"-{tv}"
        label = label.strip()
        if label and label not in rows:
            rows.append(label)
    return rows


def osm_buildings_in_block(osm, block):
    found = []
    for e in osm.get("elements") or []:
        if e.get("type") != "way":
            continue
        tags = e.get("tags") or {}
        if "building" not in tags:
            continue
        geom = e.get("geometry") or []
        if len(geom) < 3:
            continue
        pts = a01.clean([xz(p["lat"], p["lon"]) for p in geom])
        if len(pts) < 3:
            continue
        c = centroid(pts)
        if a01.point_in(c, block):
            found.append((e["id"], c, pts, tags))
    return found


def fmt_vec2_array(name, poly) -> str:
    lines = [f"static const vec2 {name}[] = {{"]
    for x, z in poly:
        lines.append(f"    {{{x:.3f}f, {z:.3f}f}},")
    lines.append("};")
    lines.append(f"static const int {name}_N = {len(poly)};")
    return "\n".join(lines)


def fmt_tris(name, tris) -> str:
    lines = [f"static const int {name}[][3] = {{"]
    for a, b, c in tris:
        lines.append(f"    {{{a}, {b}, {c}}},")
    lines.append("};")
    lines.append(f"static const int {name}_N = {len(tris)};")
    return "\n".join(lines)


def winding_report(mesh_v, mesh_t, mesh_k, buildings) -> tuple[int, int]:
    """Count wall triangles whose normal points toward the building centroid."""
    inward = 0
    checked = 0
    # Reconstruct per-triangle building by nearest footprint centroid is unnecessary:
    # after orient_tri, a wall normal should point away from that mesh centroid.
    # Check globally per building mesh chunk is already oriented; sample each tri
    # against the nearest building centroid.
    cents = [b["centroid"] for b in buildings]
    for (i0, i1, i2), kind in zip(mesh_t, mesh_k):
        if kind != KIND_WALL:
            continue
        a, b, c = mesh_v[i0], mesh_v[i1], mesh_v[i2]
        n = a01.vcross(a01.vsub(b, a), a01.vsub(c, a))
        mid = ((a[0] + b[0] + c[0]) / 3, (a[1] + b[1] + c[1]) / 3, (a[2] + b[2] + c[2]) / 3)
        cx, cz = min(cents, key=lambda p: (p[0] - mid[0]) ** 2 + (p[1] - mid[2]) ** 2)
        outward = (mid[0] - cx, 0.0, mid[2] - cz)
        checked += 1
        if a01.vdot(n, outward) < 0:
            inward += 1
    return inward, checked


def main() -> None:
    src = ensure_sources()
    block = src["block"]
    block_c = centroid(block)

    bag_by_id = {}
    bag_year = {}
    for feat in bag_pand_features(src["bag_pand"]):
        pid = str(feat["properties"]["identificatie"])
        bag_by_id[pid] = pand_ring(feat)
        bag_year[pid] = feat["properties"].get("bouwjaar")

    buildings = []
    gaps = []
    for pand_id in src["inside_ids"]:
        item = src["bag3d"].get(pand_id)
        if not item:
            gaps.append(f"{pand_id}: 3DBAG item missing")
            continue
        objs = item["feature"]["CityObjects"]
        building = None
        bid = None
        for k, o in objs.items():
            if o.get("type") == "Building":
                building, bid = o, k
                break
        if not building:
            gaps.append(f"{pand_id}: 3DBAG Building object missing")
            continue
        attrs = building.get("attributes") or {}
        try:
            h = heights_from_attrs(attrs)
        except RuntimeError as exc:
            gaps.append(f"{bid}: {exc}")
            continue
        footprint = bag_by_id.get(pand_id)
        if not footprint:
            gaps.append(f"{bid}: BAG footprint missing")
            continue
        tris = a01.earclip(footprint)
        if len(tris) < len(footprint) - 2:
            gaps.append(f"{bid}: footprint ear clip incomplete ({len(tris)} tris for {len(footprint)} pts)")
        try:
            verts, walls, roofs, holes, parts = bag_mesh(item, h["maaiveld"])
        except RuntimeError as exc:
            gaps.append(f"{bid}: {exc}")
            continue
        mesh_peak = max(v[1] for v in verts)
        h_gebouw = attrs.get("b3_h_gebouw")
        h["mesh_peak"] = mesh_peak
        h["h_gebouw"] = float(h_gebouw) if h_gebouw is not None else None
        # Collision follows the visible LoD2.2 roof, not a taller OSM tag.
        h["envelope"] = max(h["peak"], h["nok"], mesh_peak)
        if holes:
            gaps.append(f"{bid}: {holes} LoD2.2 faces have inner rings; outer ring triangulated only")
        addrs = addresses_for_pand(src["bag_vbo"], pand_id)
        c = centroid(footprint)
        buildings.append(
            {
                "id": bid,
                "pand": pand_id,
                "centroid": c,
                "footprint": footprint,
                "tris": tris,
                "heights": h,
                "mesh": verts,
                "walls": walls,
                "roofs": roofs,
                "addrs": addrs,
                "year": bag_year.get(pand_id) or h.get("year"),
                "parts": parts,
            }
        )

    buildings.sort(key=lambda b: (b["centroid"][1], b["centroid"][0]))
    osm_hits = osm_buildings_in_block(src["osm"], block)
    osm_bags = {str((tags.get("ref:bag") or "")) for _, _, _, tags in osm_hits}
    baked_ids = {b["pand"] for b in buildings}
    for pid in sorted(set(src["inside_ids"]) - baked_ids):
        gaps.append(f"{pid}: BAG pand inside YA58 was not baked")
    for bag in sorted(osm_bags - baked_ids):
        if bag:
            gaps.append(f"OSM ref:bag {bag} sits in YA58 but was not baked")

    mesh_v: list[tuple[float, float, float]] = []
    mesh_t: list[tuple[int, int, int]] = []
    mesh_k: list[int] = []
    for b in buildings:
        base = len(mesh_v)
        mesh_v.extend(b["mesh"])
        for kind, tris in ((KIND_WALL, b["walls"]), (KIND_ROOF, b["roofs"])):
            for i0, i1, i2 in tris:
                a, c, d = b["mesh"][i0], b["mesh"][i1], b["mesh"][i2]
                n = a01.vcross(a01.vsub(c, a), a01.vsub(d, a))
                if a01.vdot(n, n) < 1e-10:
                    continue
                mesh_t.append((base + i0, base + i1, base + i2))
                mesh_k.append(kind)

    inward, checked = winding_report(mesh_v, mesh_t, mesh_k, buildings)

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w") as f:
        f.write("// Generated by tools/bake_gtams_a02.py. Do not edit by hand.\n")
        f.write("// Work unit A-02: bouwblok YA58, Nieuwmarkt / Zeedijk north-west corner.\n")
        f.write(f"// Origin: Waag OSM centroid {LAT0:.8f} N, {LON0:.8f} E. x east, z south.\n\n")
        f.write(f"static const vec2 A02_CENTROID = {{{block_c[0]:.3f}f, {block_c[1]:.3f}f}};\n")
        f.write(f"static const int A02_BUILDINGS_N = {len(buildings)};\n\n")
        f.write(fmt_vec2_array("A02_BLOK", block) + "\n\n")

        f.write("static const vec3 A02_MESH_V[] = {\n")
        for x, y, z in mesh_v:
            f.write(f"    {{{x:.3f}f, {y:.3f}f, {z:.3f}f}},\n")
        f.write("};\n")
        f.write(f"static const int A02_MESH_V_N = {len(mesh_v)};\n\n")
        f.write("static const int A02_MESH_T[][3] = {\n")
        for a, b, c in mesh_t:
            f.write(f"    {{{a}, {b}, {c}}},\n")
        f.write("};\n")
        f.write("static const unsigned char A02_MESH_K[] = {\n")
        row = []
        for knd in mesh_k:
            row.append(str(int(knd)))
            if len(row) == 24:
                f.write("    " + ", ".join(row) + ",\n")
                row = []
        if row:
            f.write("    " + ", ".join(row) + ",\n")
        f.write("};\n")
        f.write(f"static const int A02_MESH_T_N = {len(mesh_t)};\n\n")

        f.write("struct A02Building {\n")
        f.write("    const vec2 *p; int n;\n")
        f.write("    const int (*tri)[3]; int tn;\n")
        f.write("    float eave, nok, peak;\n")
        f.write("    float cx, cz;\n")
        f.write("};\n")

        for i, b in enumerate(buildings):
            name = f"A02_B{i:02d}"
            year = b["year"] if b["year"] is not None else "?"
            f.write(f"// {b['id']}  year {year}  {' | '.join(b['addrs'][:8])}\n")
            f.write(fmt_vec2_array(name, b["footprint"]) + "\n")
            f.write(fmt_tris(name + "_TRI", b["tris"]) + "\n\n")

        f.write("static const A02Building A02_BUILDINGS[] = {\n")
        for i, b in enumerate(buildings):
            name = f"A02_B{i:02d}"
            h = b["heights"]
            f.write(
                f"    {{{name}, {name}_N, {name}_TRI, {name}_TRI_N, "
                f"{h['eave']:.3f}f, {h['nok']:.3f}f, {h['envelope']:.3f}f, "
                f"{b['centroid'][0]:.3f}f, {b['centroid'][1]:.3f}f}},\n"
            )
        f.write("};\n")

    xs = [p[0] for b in buildings for p in b["footprint"]]
    zs = [p[1] for b in buildings for p in b["footprint"]]
    mx = [p[0] for p in mesh_v]
    mz = [p[2] for p in mesh_v]
    print(f"wrote {OUT}")
    print(f"bouwblok {BOUWBLOK_CODE} {BOUWBLOK_ID} centroid {block_c[0]:.3f},{block_c[1]:.3f} n={len(block)}")
    print(f"buildings {len(buildings)} osm_in_block {len(osm_hits)} mesh_v {len(mesh_v)} mesh_t {len(mesh_t)}")
    print(f"footprint AABB x[{min(xs):.3f},{max(xs):.3f}] z[{min(zs):.3f},{max(zs):.3f}]")
    print(f"mesh AABB x[{min(mx):.3f},{max(mx):.3f}] z[{min(mz):.3f},{max(mz):.3f}] y[{min(p[1] for p in mesh_v):.3f},{max(p[1] for p in mesh_v):.3f}]")
    print(f"block AABB x[{min(p[0] for p in block):.3f},{max(p[0] for p in block):.3f}] z[{min(p[1] for p in block):.3f},{max(p[1] for p in block):.3f}]")
    print(f"wall winding inward {inward}/{checked}")
    jolly = next((b for b in buildings if b["pand"] == JOLLY_PAND), None)
    if jolly:
        h = jolly["heights"]
        print(
            f"Jolly Joker pand {JOLLY_PAND} centroid {jolly['centroid'][0]:.3f},{jolly['centroid'][1]:.3f} "
            f"fp {len(jolly['footprint'])} eave/nok/peak {h['eave']:.3f}/{h['nok']:.3f}/{h['peak']:.3f} "
            f"maaiveld {h['maaiveld']:.3f} year {jolly['year']} addrs {jolly['addrs']}"
        )
    else:
        print("Jolly Joker pand missing from bake")
    if gaps:
        print("GAPS:")
        for g in gaps:
            print(" ", g)
    for b in buildings:
        h = b["heights"]
        print(
            f"  {b['pand']} c=({b['centroid'][0]:7.2f},{b['centroid'][1]:7.2f}) "
            f"eave/nok/peak/env {h['eave']:.2f}/{h['nok']:.2f}/{h['peak']:.2f}/{h['envelope']:.2f} "
            f"fp {len(b['footprint']):2d} mesh {len(b['mesh']):3d} "
            f"walls {len(b['walls']):3d} roofs {len(b['roofs']):3d} "
            f"year {b['year']} {'; '.join(b['addrs'][:3])}"
        )


if __name__ == "__main__":
    main()
