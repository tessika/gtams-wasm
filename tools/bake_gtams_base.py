#!/usr/bin/env python3
"""Bake the GTAMS Nieuwmarkt baseline: streets, bike paths, canals, bridges, simple masses.

This pass builds city feeling, not a 1:1 replica. Footprints and alignments come from
OpenStreetMap. Building heights use OSM height tags when present. Bridge decks use
published Amsterdam clearances above the game water surface.

Output: src/gtams/base_data.inc
"""
from __future__ import annotations

import json
import math
import os
from importlib.machinery import SourceFileLoader

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
OUT = os.path.join(ROOT, "src", "gtams", "base_data.inc")
SOURCES = os.path.join(ROOT, "data", "gtams", "base_sources.json")
CACHE = os.path.join(ROOT, "data", "gtams", "base_osm.json")
A01 = SourceFileLoader("bake_gtams_a01", os.path.join(ROOT, "tools", "bake_gtams_a01.py")).load_module()

# Next Binnenstad ring around the Nieuwmarkt: north to Prins Hendrikkade,
# west toward Damrak / Warmoesstraat, south past Damstraat, east toward Waterlooplein.
MAP = (-320.0, 320.0, -340.0, 360.0)
OSM_BBOX = (52.3692, 4.8952, 52.3761, 4.9055)  # south, west, north, east
WAAG_WAY = 57857390
WATER_Y = -2.2
DECK = 0.42

# Published doorvaarthoogte, metres above normal canal water. Width from the same records.
CLEARANCE = {
    "Bantammerbrug": (2.40, 8.0),
    "Bushuissluis": (1.89, 5.6),
    "Oudekerksbrug": (2.78, 11.59),
    "Majoor Bosshardtbrug": (2.77, 5.55),
    "Bet van Beerenbrug": (2.29, 6.23),
    "Armeensebrug": (2.20, 5.5),
    "Auke Bijlsmabrug": (2.23, 8.5),
    "Stoofbrug": (2.42, 8.75),
    "Waalseilandbrug": (3.25, 6.76),
    "Geurt Brinkgrevebrug": (2.20, 5.7),
    "Recht Boomssloot": (2.20, 7.2),
    "Geldersekade": (2.20, 8.0),
    "Aluminiumbrug": (2.10, 6.94),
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


# Slice profiles, modern Binnenstad:
# quiet quay and side streets share one brick carriageway;
# the Nieuwmarkt fietsroute shares that carriageway and adds a contraflow red lane;
# distributor edges keep asphalt and a red cycle lane on both sides.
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
        # Shared carriageway with traffic, contraflow fietsstrook on the positive side.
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


def a01_canals() -> list[list[tuple[float, float]]]:
    osm = json.load(open(os.path.join(ROOT, "data", "gtams", "a01_osm.json")))
    ways = {el["id"]: el for el in osm["elements"] if el.get("type") == "way"}
    return [ring(ways[74083121]), ring(ways[74080814])]


def fetch_osm() -> dict:
    os.makedirs(os.path.dirname(CACHE), exist_ok=True)
    south, west, north, east = OSM_BBOX
    stamp = f"{south:.4f},{west:.4f},{north:.4f},{east:.4f}"
    stale = True
    if os.path.exists(CACHE):
        cached = json.load(open(CACHE))
        stale = cached.get("gtams_bbox") != stamp
        if not stale:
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
  relation["natural"="water"]({south},{west},{north},{east});
  relation["water"]({south},{west},{north},{east});
  relation["waterway"="canal"]({south},{west},{north},{east});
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


def in_map(x, z, pad=12.0) -> bool:
    x0, x1, z0, z1 = MAP
    return x0 - pad <= x <= x1 + pad and z0 - pad <= z <= z1 + pad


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


def overlaps_map(pts) -> bool:
    return any(in_map(x, z, 20.0) for x, z in pts)


def fmt_pts(name: str, pts) -> str:
    body = ",\n".join(f"    {{{x:.3f}f, {z:.3f}f}}" for x, z in pts)
    return f"static const vec2 {name}[] = {{\n{body}\n}};\nstatic const int {name}_N = {len(pts)};\n"


def fmt_tris(name: str, tris) -> str:
    body = ",\n".join(f"    {{{a}, {b}, {c}}}" for a, b, c in tris)
    return f"static const int {name}[][3] = {{\n{body}\n}};\nstatic const int {name}_N = {len(tris)};\n"


def main() -> None:
    osm = fetch_osm()
    canals = a01_canals()
    ways = []
    centres = []
    bridges = []
    waters = []
    masses = []
    skip_water = {74083121, 74080814}  # already drawn by A-01

    street_ids = []  # emitted street ids, for base_sources.json
    for el in osm["elements"]:
        if el.get("type") != "way":
            continue
        tags = el.get("tags") or {}
        if tags.get("bridge") in ("yes", "movable"):
            pts = line(el)
            if len(pts) < 2 or not overlaps_map(pts):
                continue
            name = tags.get("name") or ""
            clear, width = CLEARANCE.get(name, (2.20, 8.0 if tags.get("highway") != "footway" else 3.4))
            if tags.get("highway") in ("path", "footway", "cycleway"):
                width = min(width, 3.6)
            bridges.append({"id": el["id"], "name": name or "BRIDGE", "pts": pts, "width": width, "clear": clear})
            continue
        if tags.get("highway") in STREET_W:
            pts = line(el)
            if len(pts) < 2 or not overlaps_map(pts):
                continue
            # Centreline first, so the later street-block test does not treat a sidewalk as the road.
            centres.append(pts)
            street_ids.append(el["id"])
            ways.extend(profile(pts, tags))
            continue
        if tags.get("natural") == "water" or tags.get("water"):  # never waterway=canal: that is a centre line (audit_fake_waters.py)
            if el["id"] in skip_water:
                continue
            pts = ring(el)
            if len(pts) < 3:
                # canal centreline: skip, water polygons carry the surface
                continue
            if abs(A01.area(pts)) < 8 or not overlaps_map(pts):
                continue
            tris = A01.earclip(pts)
            if len(tris) < 1:
                continue
            waters.append({"id": el["id"], "pts": pts, "tris": tris})
            continue
        if "building" in tags:
            if el["id"] == WAAG_WAY:
                continue
            # #33: this footprint capped the Huidenvettersloot footway in a dead end against a wall.
            # Retired by the user's decision on 2027-01-01 so the alley opens east through to
            # Nieuwmarkt street instead of ending on a facade. See DEV.md section 1.7, issue #33.
            if el["id"] == 267091501:
                continue
            # The Nieuwmarkt metro hall is mapped as one huge transportation footprint.
            # Extruding it would wall off the square and trap the player.
            if tags.get("building") in ("transportation", "train_station", "roof") or tags.get("name") == "Nieuwmarkt":
                continue
            pts = ring(el)
            if len(pts) < 3 or abs(A01.area(pts)) < 12:
                continue
            cx, cz = centroid(pts)
            if not in_map(cx, cz, 0):
                continue
            # Keep the Waag as the landmark; skip footprints sitting on it.
            if math.hypot(cx, cz) < 16:
                continue
            if A01.point_in((0.0, 28.0), pts) or A01.point_in((0.0, 0.0), pts):
                continue
            if any(A01.point_in((cx, cz), canal) for canal in canals):
                continue
            tris = A01.earclip(pts)
            if len(tris) < 1:
                continue
            masses.append(
                {
                    "id": el["id"],
                    "pts": pts,
                    "tris": tris,
                    "h": height_of(tags),
                    "cx": cx,
                    "cz": cz,
                    "seed": el["id"] % 97,
                }
            )

    # Drop masses whose centre sits in a canal polygon, including canals beyond the A-01 pair.
    masses = [mass for mass in masses if not any(A01.point_in((mass["cx"], mass["cz"]), water["pts"]) for water in waters)]

    # Keep streets walkable. A footprint that swallows a centreline would seal a route.
    kept = []
    for mass in masses:
        blocked = False
        for pts in centres:
            for i in range(len(pts) - 1):
                mx = (pts[i][0] + pts[i + 1][0]) * 0.5
                mz = (pts[i][1] + pts[i + 1][1]) * 0.5
                if A01.point_in((mx, mz), mass["pts"]):
                    blocked = True
                    break
            if blocked:
                break
        if not blocked:
            kept.append(mass)
    masses = kept

    with open(OUT, "w") as f:
        f.write("// Generated by tools/bake_gtams_base.py. Do not edit by hand.\n")
        f.write("// Nieuwmarkt baseline: OSM streets, bike paths, canals, bridges, simple masses.\n")
        f.write(f"static const float GTAMS_BASE_X0 = {MAP[0]:.1f}f, GTAMS_BASE_X1 = {MAP[1]:.1f}f;\n")
        f.write(f"static const float GTAMS_BASE_Z0 = {MAP[2]:.1f}f, GTAMS_BASE_Z1 = {MAP[3]:.1f}f;\n")
        f.write(f"static const float GTAMS_BRIDGE_DECK = {DECK:.2f}f;\n\n")

        f.write("struct GtamsWay { const vec2 *p; int n; float width; float offset; int kind; const char *name; };\n")
        f.write("struct GtamsBridge { const vec2 *p; int n; float width; float clear; };\n")
        # These lines were once hand-added to the generated file; they live here now so a re-bake
        # keeps them (a re-bake used to delete them and break the build).
        f.write("// Rails off: the Stationsplein bridge at Centraal reads open in every photo — one broad\n")
        f.write("// stone deck, no metal. Baked bridges in this box skip their rail cylinders.\n")
        f.write("static inline bool gtamsRailFreeBridge(float cx, float cz) {\n")
        f.write("  return cx > -140.f && cx < 40.f && cz > -600.f && cz < -500.f;\n")
        f.write("}\n")
        f.write("struct GtamsWater { const vec2 *p; int n; const int (*tri)[3]; int tn; };\n")
        f.write("// stage: how far a block has been taken. 0 skeleton shell, 1 street-dressed, 2 shops/fronts, 3 landmark/custom.\n")
        f.write("// Strips baked before this field defaults to 0 via designated initialisers in the newer bakers.\n")
        f.write("struct GtamsMass { const vec2 *p; int n; const int (*tri)[3]; int tn; float h, cx, cz; int seed; int stage = 0; };\n\n")

        for i, w in enumerate(ways):
            f.write(fmt_pts(f"GTAMS_WAY_{i}", w["pts"]) + "\n")
        f.write(f"static const GtamsWay GTAMS_WAYS[] = {{\n")
        for i, w in enumerate(ways):
            f.write(
                f"    {{GTAMS_WAY_{i}, GTAMS_WAY_{i}_N, {w['width']:.2f}f, {w.get('offset', 0):.2f}f, {w['kind']}, \"{w.get('name', '').replace(chr(34), '')}\"}},\n"
            )
        f.write("};\n")
        f.write(f"static const int GTAMS_WAYS_N = {len(ways)};\n\n")

        for i, b in enumerate(bridges):
            f.write(fmt_pts(f"GTAMS_BRIDGE_{i}", b["pts"]) + "\n")
        f.write("static const GtamsBridge GTAMS_BRIDGES[] = {\n")
        for i, b in enumerate(bridges):
            f.write(f"    {{GTAMS_BRIDGE_{i}, GTAMS_BRIDGE_{i}_N, {b['width']:.2f}f, {b['clear']:.2f}f}},\n")
        f.write("};\n")
        f.write(f"static const int GTAMS_BRIDGES_N = {len(bridges)};\n\n")

        for i, w in enumerate(waters):
            f.write(fmt_pts(f"GTAMS_WATER_{i}", w["pts"]) + "\n")
            f.write(fmt_tris(f"GTAMS_WATER_{i}_TRI", w["tris"]) + "\n")
        f.write("static const GtamsWater GTAMS_WATERS[] = {\n")
        for i, w in enumerate(waters):
            f.write(f"    {{GTAMS_WATER_{i}, GTAMS_WATER_{i}_N, GTAMS_WATER_{i}_TRI, GTAMS_WATER_{i}_TRI_N}},\n")
        f.write("};\n")
        f.write(f"static const int GTAMS_WATERS_N = {len(waters)};\n\n")

        for i, m in enumerate(masses):
            f.write(fmt_pts(f"GTAMS_MASS_{i}", m["pts"]) + "\n")
            f.write(fmt_tris(f"GTAMS_MASS_{i}_TRI", m["tris"]) + "\n")
        f.write("static const GtamsMass GTAMS_MASSES[] = {\n")
        for i, m in enumerate(masses):
            f.write(
                f"    {{GTAMS_MASS_{i}, GTAMS_MASS_{i}_N, GTAMS_MASS_{i}_TRI, GTAMS_MASS_{i}_TRI_N, "
                f"{m['h']:.2f}f, {m['cx']:.3f}f, {m['cz']:.3f}f, {m['seed']}}},\n"
            )
        f.write("};\n")
        f.write(f"static const int GTAMS_MASSES_N = {len(masses)};\n")

    # What base ACTUALLY emitted (after every guard), so the strip bakers can tell "base drew this"
    # from "base merely fetched it". Treating the whole fetched extract as claimed dropped real
    # buildings everyone assumed someone else had drawn: the Damrak west facade had two holes.
    with open(SOURCES, "w") as f:
        json.dump(
            {
                "unit": "base",
                "box": list(MAP),
                "osm_way_ids": {
                    "masses_emitted": sorted({m["id"] for m in masses}),
                    "streets_emitted": sorted(set(street_ids)),
                    "waters_emitted": sorted({w["id"] for w in waters}),
                    "bridges_emitted": sorted({b["id"] for b in bridges}),
                },
            },
            f,
            indent=1,
        )
        f.write("\n")
    print(f"wrote {SOURCES}")
    print(f"wrote {OUT}")
    print(f"ways {len(ways)} bridges {len(bridges)} waters {len(waters)} masses {len(masses)}")
    for b in bridges:
        deck = WATER_Y + b["clear"] + DECK
        print(f"  bridge {b['name']}: clear {b['clear']:.2f} deck {deck:.2f} width {b['width']:.1f}")


if __name__ == "__main__":
    main()
