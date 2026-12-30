#!/usr/bin/env python3
"""Bake GTAMS work unit C-01 part 1: one west strip toward Damstraat / Damrak.

This pass grows the Nieuwmarkt skeleton contiguously west of MAP_X0 = -320.
It stops at the east lip of Dam Square and does not continue north to Centraal.

Sources:
  - Same Waag origin and projection as tools/bake_gtams_a01.py
  - OSM Overpass extract cached at data/gtams/c01_osm.json
  - Existing Nieuwmarkt bake ids in data/gtams/base_osm.json, so this unit does
    not restack streets, canals, or bridges the baseline already emitted
  - Bridge clearances: Wikipedia Oudezijds Voorburgwal; Water&Wind / GrachtAlert
    for Varkenssluis (brug 204), Sint-Jansbrug (brug 205), Lommertbrug (brug 203)

Output: src/gtams/c01_data.inc
"""
from __future__ import annotations

import json
import sys as _psys
_psys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from gtams_passages import apply_building_passages
from gtams_relations import add_building_relations
import math
import os
from importlib.machinery import SourceFileLoader

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
import sys as _sys_w
_sys_w.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gtams_waters import is_area  # a waterway centre line is no canal
OUT = os.path.join(ROOT, "src", "gtams", "c01_data.inc")
CACHE = os.path.join(ROOT, "data", "gtams", "c01_osm.json")
SOURCES = os.path.join(ROOT, "data", "gtams", "c01_sources.json")
BASE_OSM = os.path.join(ROOT, "data", "gtams", "base_osm.json")
A01 = SourceFileLoader("bake_gtams_a01", os.path.join(ROOT, "tools", "bake_gtams_a01.py")).load_module()

# Contiguous west strip. East overlap stitches to the live Nieuwmarkt map.
# West edge sits on the Dam Square east lip (OSM way 94756489 reaches x ≈ -398.9).
# North edge keeps Damrak mid and Beursplein. South edge stops before Nes / Grimburgwal.
STRIP = (-400.0, -300.0, -230.0, 180.0)
BASE_MAP = (-320.0, 320.0, -340.0, 360.0)
OSM_BBOX = (52.37070, 4.89340, 52.37500, 4.89640)  # south, west, north, east
OLD_WEST_EDGE = -320.0
WATER_Y = -2.2
DECK = 0.42

# OSM ids recorded for this part.
DAM_SQUARE_WAY = 94756489
BEURSPLEIN_SQUARE_WAY = 10503781
SPLIT_OURS = {266639557}  # Primark, Damrak 77, over the Beurspassage
HEIGHTS = {266639557: 27.0}  # 3DBAG's 38.9 m is the top of the roof plant; the front lines up with its 24 to 26 m neighbours
SKIP_SQUARES = {DAM_SQUARE_WAY, BEURSPLEIN_SQUARE_WAY}

# Published doorvaarthoogte, metres above canal water. Width from the same records.
CLEARANCE = {
    "Varkenssluis": (2.06, 5.18),
    "Sint-Jansbrug": (2.68, 15.99),
    "Sint Jansbrug": (2.68, 15.99),
    "Lommertbrug": (1.94, 6.60),
}

STREET_W = {
    "residential": 7.0,
    "unclassified": 7.0,
    "tertiary": 8.0,
    "secondary": 9.0,
    "living_street": 6.0,
    "pedestrian": 5.5,
    "cycleway": 2.6,
    "footway": 2.4,
    "path": 2.2,
    "steps": 2.0,
}

DISTRIBUTOR = {
    "Jodenbreestraat",
    "Prins Hendrikkade",
    "Valkenburgerstraat",
    "Mr. Visserplein",
    "Meester Visserplein",
}
FIETSROUTE = {
    "Geldersekade",
    "Sint Antoniesbreestraat",
    "Nieuwmarkt",
}

# Dam Square streets stay for a later part.
SKIP_STREET_NAMES = {"Dam", "Rokin-plein", "Beurspassage"}


def add_way(ways, pts, width, kind, offset=0.0, name=""):
    ways.append({"pts": pts, "width": width, "kind": kind, "offset": offset, "name": name})


def profile(pts, tags) -> list[dict]:
    kind = tags["highway"]
    name = tags.get("name") or ""
    out: list[dict] = []
    if kind in ("footway", "path", "steps", "pedestrian"):
        add_way(out, pts, 3.4 if kind == "pedestrian" else 2.3, 2, 0.0, name)
        if tags.get("bicycle") in ("yes", "designated") or kind == "cycleway":
            add_way(out, pts, 2.2, 1, 0.0, name)
        return out
    if kind == "cycleway":
        add_way(out, pts, 2.6, 1, 0.0, name)
        return out
    distributor = name in DISTRIBUTOR or kind in ("secondary", "primary", "trunk")
    fiets = name in FIETSROUTE
    if distributor:
        road_w = 6.8 if kind in ("secondary", "primary", "trunk") else 6.4
        bike_w, walk_w = 2.0, 2.5
        add_way(out, pts, road_w, 3, 0.0, name)
        for side in (-1.0, 1.0):
            bike_off = side * (road_w * 0.5 + 0.08 + bike_w * 0.5)
            walk_off = side * (abs(bike_off) + bike_w * 0.5 + 0.16 + walk_w * 0.5)
            add_way(out, pts, bike_w, 1, bike_off, name)
            add_way(out, pts, walk_w, 2, walk_off, name)
        return out
    if fiets:
        road_w, bike_w, walk_w = 4.8, 2.0, 2.1
        add_way(out, pts, road_w, 4, 0.0, name)
        bike_off = road_w * 0.5 + 0.06 + bike_w * 0.5
        add_way(out, pts, bike_w, 1, bike_off, name)
        add_way(out, pts, walk_w, 2, bike_off + bike_w * 0.5 + 0.16 + walk_w * 0.5, name)
        add_way(out, pts, walk_w, 2, -(road_w * 0.5 + 0.16 + walk_w * 0.5), name)
        return out
    road_w = 4.8 if kind == "living_street" else 5.2
    walk_w = 2.0
    add_way(out, pts, road_w, 0, 0.0, name)
    walk_off = road_w * 0.5 + 0.14 + walk_w * 0.5
    for side in (-1.0, 1.0):
        add_way(out, pts, walk_w, 2, side * walk_off, name)
    return out


def fetch_osm() -> dict:
    os.makedirs(os.path.dirname(CACHE), exist_ok=True)
    south, west, north, east = OSM_BBOX
    stamp = f"{south:.4f},{west:.4f},{north:.4f},{east:.4f}"
    if os.path.exists(CACHE):
        cached = json.load(open(CACHE))
        if cached.get("gtams_bbox") == stamp and cached.get("elements"):
            return cached
    query = f"""
[out:json][timeout:90];
(
  way["highway"]({south},{west},{north},{east});
  way["waterway"]({south},{west},{north},{east});
  way["natural"="water"]({south},{west},{north},{east});
  way["water"]({south},{west},{north},{east});
  way["bridge"]({south},{west},{north},{east});
  way["building"]({south},{west},{north},{east});
  way["leisure"="park"]({south},{west},{north},{east});
  way["place"="square"]({south},{west},{north},{east});
  way["area:highway"]({south},{west},{north},{east});
  relation["natural"="water"]({south},{west},{north},{east});
  relation["water"]({south},{west},{north},{east});
  relation["waterway"="canal"]({south},{west},{north},{east});
  relation["place"="square"]({south},{west},{north},{east});
);
out geom tags;
"""
    A01.fetch("https://overpass-api.de/api/interpreter", CACHE, query.encode())
    data = json.load(open(CACHE))
    data["gtams_bbox"] = stamp
    with open(CACHE, "w") as f:
        json.dump(data, f)
    return data


def ring(way: dict) -> list[tuple[float, float]]:
    return A01.clean(A01.ring_from_way(way))


def line(way: dict) -> list[tuple[float, float]]:
    pts = [A01.xz(p["lat"], p["lon"]) for p in way.get("geometry") or []]
    out: list[tuple[float, float]] = []
    for p in pts:
        if not out or math.hypot(p[0] - out[-1][0], p[1] - out[-1][1]) > 0.05:
            out.append(p)
    return out


def centroid(pts):
    return (sum(p[0] for p in pts) / len(pts), sum(p[1] for p in pts) / len(pts))


def in_box(x, z, box, pad=0.0) -> bool:
    x0, x1, z0, z1 = box
    return x0 - pad <= x <= x1 + pad and z0 - pad <= z <= z1 + pad


def overlaps_box(pts, box, pad=0.0) -> bool:
    return any(in_box(x, z, box, pad) for x, z in pts)


def height_of(tags: dict) -> float:
    raw = tags.get("height")
    if raw:
        try:
            return max(3.2, float(str(raw).split()[0]))
        except ValueError:
            pass
    levels = tags.get("building:levels")
    if levels:
        try:
            return max(3.2, float(str(levels).split()[0]) * 3.1)
        except ValueError:
            pass
    return 14.9


def fmt_pts(name: str, pts) -> str:
    body = ",\n".join(f"    {{{x:.3f}f, {z:.3f}f}}" for x, z in pts)
    return f"static const vec2 {name}[] = {{\n{body}\n}};\nstatic const int {name}_N = {len(pts)};\n"


def fmt_tris(name: str, tris) -> str:
    body = ",\n".join(f"    {{{a}, {b}, {c}}}" for a, b, c in tris)
    return f"static const int {name}[][3] = {{\n{body}\n}};\nstatic const int {name}_N = {len(tris)};\n"


def clip_seg(a, b, box):
    x0, x1, z0, z1 = box
    dx, dz = b[0] - a[0], b[1] - a[1]
    t0, t1 = 0.0, 1.0

    def edge(p, q):
        nonlocal t0, t1
        if abs(p) < 1e-12:
            return q >= 0
        r = q / p
        if p < 0:
            if r > t1:
                return False
            if r > t0:
                t0 = r
        else:
            if r < t0:
                return False
            if r < t1:
                t1 = r
        return True

    if not edge(-dx, a[0] - x0) or not edge(dx, x1 - a[0]) or not edge(-dz, a[1] - z0) or not edge(dz, z1 - a[1]):
        return None
    na = (a[0] + t0 * dx, a[1] + t0 * dz)
    nb = (a[0] + t1 * dx, a[1] + t1 * dz)
    if math.hypot(nb[0] - na[0], nb[1] - na[1]) < 0.05:
        return None
    return na, nb


def clip_line(pts, box) -> list[list[tuple[float, float]]]:
    parts: list[list[tuple[float, float]]] = []
    cur: list[tuple[float, float]] = []
    for i in range(len(pts) - 1):
        hit = clip_seg(pts[i], pts[i + 1], box)
        if not hit:
            if len(cur) >= 2:
                parts.append(cur)
            cur = []
            continue
        a, b = hit
        if not cur:
            cur = [a, b]
        elif math.hypot(cur[-1][0] - a[0], cur[-1][1] - a[1]) > 0.05:
            if len(cur) >= 2:
                parts.append(cur)
            cur = [a, b]
        else:
            cur.append(b)
    if len(cur) >= 2:
        parts.append(cur)
    return parts


def line_len(pts) -> float:
    return sum(math.hypot(pts[i + 1][0] - pts[i][0], pts[i + 1][1] - pts[i][1]) for i in range(len(pts) - 1))


def swallows_centre(pts, centres) -> bool:
    for line_pts in centres:
        for i in range(len(line_pts) - 1):
            mx = (line_pts[i][0] + line_pts[i + 1][0]) * 0.5
            mz = (line_pts[i][1] + line_pts[i + 1][1]) * 0.5
            if A01.point_in((mx, mz), pts):
                return True
    return False


def covers_square(pts, squares) -> bool:
    cx, cz = centroid(pts)
    for sq in squares:
        if A01.point_in((cx, cz), sq):
            return True
        sx, sz = centroid(sq)
        if A01.point_in((sx, sz), pts):
            return True
    return False


def main() -> None:
    osm = fetch_osm()
    # Public routes under buildings: open them and split the buildings they cross (tools/gtams_passages.py).
    # Building relations (multipolygon landmarks), fetched into their own cache so the original
    # extract stays byte-identical (tools/gtams_relations.py).
    osm = add_building_relations(osm, CACHE.replace("_osm.json", "_rel_osm.json"), OSM_BBOX)
    osm = apply_building_passages(osm)
    base_ids = set()
    if os.path.exists(BASE_OSM):
        base_ids = {el["id"] for el in json.load(open(BASE_OSM)).get("elements", []) if el.get("type") == "way"}

    ways = []
    centres = []
    all_centres = []
    bridges = []
    waters = []
    masses = []
    squares = []
    skipped = []
    source_ways = []
    source_bridges = []
    source_waters = []
    source_masses = []

    for el in osm["elements"]:
        if el.get("type") != "way":
            continue
        tags = el.get("tags") or {}
        if el["id"] in SKIP_SQUARES or tags.get("place") == "square":
            pts = ring(el)
            if len(pts) >= 3:
                squares.append(pts)

    for el in osm["elements"]:
        if el.get("type") != "way":
            continue
        tags = el.get("tags") or {}
        if tags.get("highway") in STREET_W and tags.get("area") != "yes":
            pts = line(el)
            if len(pts) >= 2:
                all_centres.append(pts)

    for el in osm["elements"]:
        if el.get("type") != "way":
            continue
        tags = el.get("tags") or {}
        geom_pts = line(el)
        already_base = el["id"] in base_ids and bool(geom_pts) and overlaps_box(geom_pts, BASE_MAP, 20.0)

        if tags.get("bridge") in ("yes", "movable"):
            pts = line(el)
            if len(pts) < 2 or not overlaps_box(pts, STRIP, 8.0):
                continue
            if already_base:
                skipped.append(("bridge-base", el["id"], tags.get("name") or ""))
                continue
            name = tags.get("name") or ""
            if name in SKIP_STREET_NAMES:
                continue
            clipped = clip_line(pts, STRIP)
            clear, width = CLEARANCE.get(name, (2.20, 8.0 if tags.get("highway") != "footway" else 3.4))
            if tags.get("highway") in ("path", "footway", "cycleway"):
                width = min(width, 3.6)
            for part in clipped:
                if line_len(part) < 2.0:
                    continue
                bridges.append({"id": el["id"], "name": name or "BRIDGE", "pts": part, "width": width, "clear": clear})
                source_bridges.append(el["id"])
            continue

        if tags.get("highway") in STREET_W:
            if tags.get("area") == "yes":
                continue
            name = tags.get("name") or ""
            if name in SKIP_STREET_NAMES or tags.get("tunnel") == "yes":
                skipped.append(("street-skip", el["id"], name))
                continue
            pts = line(el)
            if len(pts) < 2 or not overlaps_box(pts, STRIP, 4.0):
                continue
            if already_base:
                skipped.append(("street-base", el["id"], name))
                continue
            clipped = clip_line(pts, STRIP)
            for part in clipped:
                if line_len(part) < 1.2:
                    continue
                centres.append(part)
                ways.extend(profile(part, tags))
                source_ways.append(el["id"])
            continue

        if (tags.get("natural") == "water" or tags.get("water") or tags.get("waterway") == "canal") and is_area(el):
            pts = ring(el)
            if len(pts) < 3:
                continue
            if abs(A01.area(pts)) < 8 or not (overlaps_box(pts, STRIP, 8.0) or clip_line(pts, STRIP)):  # a long straight canal has no corner point in the strip
                continue
            if already_base:
                skipped.append(("water-base", el["id"], tags.get("name") or ""))
                continue
            tris = A01.earclip(pts)
            if len(tris) < 1:
                continue
            waters.append({"id": el["id"], "pts": pts, "tris": tris})
            source_waters.append(el["id"])
            continue

        if "building" in tags:
            if tags.get("building") in ("transportation", "train_station", "roof"):
                skipped.append(("building-kind", el["id"], tags.get("building")))
                continue
            pts = ring(el)
            if len(pts) < 3 or abs(A01.area(pts)) < 12:
                continue
            cx, cz = centroid(pts)
            # Only masses the Nieuwmarkt bake skipped: centroid west of the live west edge.
            # A building split by a passage stays whole here when one of its pieces is ours: the other strips skip its id.
            if el["id"] not in SPLIT_OURS and not (STRIP[0] <= cx < OLD_WEST_EDGE and STRIP[2] <= cz <= STRIP[3]):
                continue
            if covers_square(pts, squares):
                skipped.append(("building-square", el["id"], tags.get("name") or ""))
                continue
            if swallows_centre(pts, all_centres):
                skipped.append(("building-street", el["id"], tags.get("name") or ""))
                continue
            tris = A01.earclip(pts)
            if len(tris) < 1:
                skipped.append(("building-earclip", el["id"], ""))
                continue
            masses.append(
                {
                    "id": el["id"],
                    "pts": pts,
                    "tris": tris,
                    "h": HEIGHTS.get(el["id"]) or height_of(tags),
                    "cx": cx,
                    "cz": cz,
                    "seed": el["id"] % 97,
                }
            )
            source_masses.append(el["id"])

    masses = [mass for mass in masses if not any(A01.point_in((mass["cx"], mass["cz"]), water["pts"]) for water in waters)]

    with open(OUT, "w") as f:
        f.write("// Generated by tools/bake_gtams_c01.py. Do not edit by hand.\n")
        f.write("// C-01 part 1: west strip toward Damstraat / Damrak. OSM skeleton only.\n")
        f.write(f"static const float C01_X0 = {STRIP[0]:.1f}f, C01_X1 = {STRIP[1]:.1f}f;\n")
        f.write(f"static const float C01_Z0 = {STRIP[2]:.1f}f, C01_Z1 = {STRIP[3]:.1f}f;\n")
        f.write(f"static const float C01_OLD_WEST = {OLD_WEST_EDGE:.1f}f;\n\n")

        for i, w in enumerate(ways):
            f.write(fmt_pts(f"C01_WAY_{i}", w["pts"]) + "\n")
        f.write("static const GtamsWay C01_WAYS[] = {\n")
        if ways:
            for i, w in enumerate(ways):
                f.write(
                    f"    {{C01_WAY_{i}, C01_WAY_{i}_N, {w['width']:.2f}f, {w.get('offset', 0):.2f}f, {w['kind']}, \"{w.get('name', '').replace(chr(34), '')}\"}},\n"
                )
        else:
            f.write("    {nullptr, 0, 0.f, 0.f, 0, \"\"},\n")
        f.write("};\n")
        f.write(f"static const int C01_WAYS_N = {len(ways)};\n\n")

        for i, b in enumerate(bridges):
            f.write(fmt_pts(f"C01_BRIDGE_{i}", b["pts"]) + "\n")
        f.write("static const GtamsBridge C01_BRIDGES[] = {\n")
        if bridges:
            for i, b in enumerate(bridges):
                f.write(f"    {{C01_BRIDGE_{i}, C01_BRIDGE_{i}_N, {b['width']:.2f}f, {b['clear']:.2f}f}},\n")
        else:
            f.write("    {nullptr, 0, 0.f, 0.f},\n")
        f.write("};\n")
        f.write(f"static const int C01_BRIDGES_N = {len(bridges)};\n\n")

        for i, w in enumerate(waters):
            f.write(fmt_pts(f"C01_WATER_{i}", w["pts"]) + "\n")
            f.write(fmt_tris(f"C01_WATER_{i}_TRI", w["tris"]) + "\n")
        f.write("static const GtamsWater C01_WATERS[] = {\n")
        if waters:
            for i, w in enumerate(waters):
                f.write(f"    {{C01_WATER_{i}, C01_WATER_{i}_N, C01_WATER_{i}_TRI, C01_WATER_{i}_TRI_N}},\n")
        else:
            f.write("    {nullptr, 0, nullptr, 0},\n")
        f.write("};\n")
        f.write(f"static const int C01_WATERS_N = {len(waters)};\n\n")

        for i, m in enumerate(masses):
            f.write(fmt_pts(f"C01_MASS_{i}", m["pts"]) + "\n")
            f.write(fmt_tris(f"C01_MASS_{i}_TRI", m["tris"]) + "\n")
        f.write("static const GtamsMass C01_MASSES[] = {\n")
        if masses:
            for i, m in enumerate(masses):
                f.write(
                    f"    {{C01_MASS_{i}, C01_MASS_{i}_N, C01_MASS_{i}_TRI, C01_MASS_{i}_TRI_N, "
                    f"{m['h']:.2f}f, {m['cx']:.3f}f, {m['cz']:.3f}f, {m['seed']}}},\n"
                )
        else:
            f.write("    {nullptr, 0, nullptr, 0, 0.f, 0.f, 0.f, 0},\n")
        f.write("};\n")
        f.write(f"static const int C01_MASSES_N = {len(masses)};\n")

    sources = {
        "unit": "C-01",
        "part": 1,
        "origin": {"lat": A01.LAT0, "lon": A01.LON0, "note": "De Waag OSM centroid, unchanged"},
        "osm_bbox_swne": list(OSM_BBOX),
        "strip": {"x0": STRIP[0], "x1": STRIP[1], "z0": STRIP[2], "z1": STRIP[3]},
        "squares": {"dam": DAM_SQUARE_WAY, "beursplein": BEURSPLEIN_SQUARE_WAY},
        "osm_way_ids": {
            "streets_emitted": sorted(set(source_ways)),
            "bridges_emitted": sorted(set(source_bridges)),
            "waters_emitted": sorted(set(source_waters)),
            "masses_emitted": sorted(set(source_masses)),
        },
        "skipped": [{"reason": a, "id": b, "name": c} for a, b, c in skipped],
        "clearance_m": CLEARANCE,
        "notes": [
            "Ways already present in data/gtams/base_osm.json and overlapping the live Nieuwmarkt map are not re-emitted.",
            "Dam Square OSM way 94756489 is recorded and left unbuilt.",
            "Varkenssluis and Sint-Jansbrug stay with the baseline bake.",
        ],
    }
    with open(SOURCES, "w") as f:
        json.dump(sources, f, indent=2)
        f.write("\n")

    xs = [p[0] for group in (ways, bridges) for item in group for p in item["pts"]]
    zs = [p[1] for group in (ways, bridges) for item in group for p in item["pts"]]
    if masses:
        xs.extend(m["cx"] for m in masses)
        zs.extend(m["cz"] for m in masses)
    print(f"wrote {OUT}")
    print(f"ways {len(ways)} bridges {len(bridges)} waters {len(waters)} masses {len(masses)}")
    if xs:
        print(f"emitted x[{min(xs):.1f},{max(xs):.1f}] z[{min(zs):.1f},{max(zs):.1f}]")
    print(f"skipped {len(skipped)}")
    for reason, oid, name in skipped:
        if reason.startswith("building"):
            print(f"  skip {reason} {oid} {name}")
    for b in bridges:
        deck = WATER_Y + b["clear"] + DECK
        print(f"  bridge {b['name']}: clear {b['clear']:.2f} deck {deck:.2f} width {b['width']:.1f}")


if __name__ == "__main__":
    main()
