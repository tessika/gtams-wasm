#!/usr/bin/env python3
"""Bake GTAMS work unit C-04: Jordaan east — the Singel canal ring west of C-03.

This pass fills the large empty pocket north of C-05 and west of C-03: the Jordaan
east, the Singel / Brouwersgracht canal ring, the steegs between the canal houses,
and the Westerdokse dock corner at the north. Every edge snaps to an existing seam:

  east  x = -380  (C-03 west edge, z -780..-230)
  south z = -230  (C-05 / C-02 / C-01 north edge)
  west  x = -560  (live MAP_X0)
  north z = -800  (live MAP_Z0)

Corridor guard: every public way is treated as a corridor, not a midpoint. A footprint
that overlaps a corridor is clipped away from it (tools/gtams_corridor.py); a footprint
that is mostly corridor is dropped whole. Steegs and sidewalk ribbons stay open.

Seam streets: a way that a prior unit already emitted but that crosses into this strip
(Prins Hendrikkade, Nieuwezijds Voorburgwal, Nieuwezijds Kolk, ...) is emitted again
clipped to this strip only — the prior unit owns the complementary half, so the two
halves meet exactly at the seam with no gap and no double ribbon.

Sources:
  - Same Waag origin and projection as tools/bake_gtams_a01.py
  - OSM Overpass extract cached at data/gtams/c04_osm.json
  - Baseline ids in data/gtams/base_osm.json, emitted ids in the c01/c02/c03/c05/c06
    sources files so this unit does not restack what they emit

Output: src/gtams/c04_data.inc
"""
from __future__ import annotations

import json
import sys as _psys
_psys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from gtams_passages import apply_building_passages
from gtams_bridges import merge_parallel_decks, cover_water_crossings
from gtams_relations import add_building_relations
import math
import os
from importlib.machinery import SourceFileLoader

import gtams_corridor as corridor
from shapely.geometry import Polygon

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
import sys as _sys_w
_sys_w.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gtams_waters import is_area  # a waterway centre line is no canal
OUT = os.path.join(ROOT, "src", "gtams", "c04_data.inc")
CACHE = os.path.join(ROOT, "data", "gtams", "c04_osm.json")
SOURCES = os.path.join(ROOT, "data", "gtams", "c04_sources.json")
BASE_OSM = os.path.join(ROOT, "data", "gtams", "base_osm.json")
BASE_SOURCES = os.path.join(ROOT, "data", "gtams", "base_sources.json")
C01_SOURCES = os.path.join(ROOT, "data", "gtams", "c01_sources.json")
C02_SOURCES = os.path.join(ROOT, "data", "gtams", "c02_sources.json")
C03_SOURCES = os.path.join(ROOT, "data", "gtams", "c03_sources.json")
C05_SOURCES = os.path.join(ROOT, "data", "gtams", "c05_sources.json")
C06_SOURCES = os.path.join(ROOT, "data", "gtams", "c06_sources.json")
A01 = SourceFileLoader("bake_gtams_a01", os.path.join(ROOT, "tools", "bake_gtams_a01.py")).load_module()

# Jordaan east: west of C-03, north of C-05, inside the live map bounds.
# East edge x = -380 is exactly C-03's west seam; south edge z = -230 is exactly the
# C-05 / C-02 / C-01 north seam; west and north are the live MAP_X0 / MAP_Z0.
STRIP = (-560.0, -380.0, -800.0, -230.0)
# Margin around the strip so ways crossing a seam are fetched whole and can be
# clipped exactly at the seam edge (~45 m of margin on every side).
OSM_BBOX = (52.37440, 4.89153, 52.38033, 4.89537)  # south, west, north, east

# Baseline map bounds: a way whose centroid falls here belongs to the Nieuwmarkt
# baseline, which emitted whole ways; this strip never restacks them.
BASE_X0, BASE_X1, BASE_Z0, BASE_Z1 = -320.0, 320.0, -340.0, 360.0

# Jordaan canal bridges carry no published clearance in OSM; the engine default
# (2.20 m crown, 8 m deck, foot bridges narrower) is what every other unit uses.
CLEARANCE = {}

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

# Prins Hendrikkade must keep the exact distributor profile C-03 gives it, or the
# seam at x = -380 would meet a different ribbon class on each side.
DISTRIBUTOR = {"Prins Hendrikkade"}
FIETSROUTE: set[str] = set()

# Beurspassage is an indoor shopping passage (c03 skips it for the same reason).
SKIP_STREET_NAMES = {"Beurspassage"}


def add_way(ways, pts, width, kind, offset=0.0, name=""):
    ways.append({"pts": pts, "width": width, "kind": kind, "offset": offset, "name": name})


def is_indoor_way(tags: dict) -> bool:
    """True for ways that are not outdoor public routes: indoor halls, covered
    passages, tunnels, elevated decks (layer != 0) and underground levels. Emitting
    them as street ribbons would bury pavement inside a solid mass (the sealed-route
    defect), so they stay out of the street graph, the corridor guard and the audit."""
    if tags.get("_building_passage"):  # a public route under a building: outdoor (gtams_passages.py)
        return False
    if tags.get("indoor") == "yes":
        return True
    if tags.get("covered") == "building_passage":
        return True
    if tags.get("tunnel") == "yes":
        return True
    layer = tags.get("layer")
    if layer not in (None, "0", 0):
        return True
    return False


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
[out:json][timeout:120];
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
  way["public_transport"="platform"]({south},{west},{north},{east});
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


def load_emitted_ids(*paths) -> set[int]:
    """Union of every osm_way_ids group in the prior units' sources files."""
    ids: set[int] = set()
    for path in paths:
        if not os.path.exists(path):
            continue
        data = json.load(open(path))
        for group in (data.get("osm_way_ids") or {}).values():
            ids.update(group)
    return ids


def load_base_ids() -> set[int]:
    # Base owns only what it emitted (base_sources.json), not its whole fetched extract: treating
    # the extract as claimed dropped real buildings nobody drew (the Damrak facade holes).
    if os.path.exists(BASE_SOURCES):
        ids: set[int] = set()
        for group in (json.load(open(BASE_SOURCES)).get("osm_way_ids") or {}).values():
            ids.update(group)
        return ids
    if not os.path.exists(BASE_OSM):
        return set()
    data = json.load(open(BASE_OSM))
    return {el["id"] for el in data.get("elements", []) if el.get("type") == "way"}


def main() -> None:
    osm = fetch_osm()
    # Public routes under buildings: open them and split the buildings they cross (tools/gtams_passages.py).
    # Building relations (multipolygon landmarks), fetched into their own cache so the original
    # extract stays byte-identical (tools/gtams_relations.py).
    osm = add_building_relations(osm, CACHE.replace("_osm.json", "_rel_osm.json"), OSM_BBOX)
    osm = apply_building_passages(osm)
    base_ids = load_base_ids()
    prior_ids = load_emitted_ids(C01_SOURCES, C02_SOURCES, C03_SOURCES, C05_SOURCES, C06_SOURCES)

    ways = []
    centres = []
    outdoor_centres = []
    bridges = []
    waters = []
    masses = []
    skipped = []
    seam_continuations = []
    source_ways = []
    source_bridges = []
    source_waters = []
    source_masses = []

    # Collect outdoor street centrelines for the swallow guard.
    for el in osm["elements"]:
        if el.get("type") != "way":
            continue
        tags = el.get("tags", {}) or {}
        if tags.get("highway") in STREET_W and tags.get("area") != "yes":
            if is_indoor_way(tags):
                continue
            pts = line(el)
            if len(pts) >= 2:
                outdoor_centres.append(pts)

    # ---- streets, bike and foot ways ----
    for el in osm["elements"]:
        if el.get("type") != "way":
            continue
        tags = el.get("tags", {}) or {}
        if tags.get("highway") not in STREET_W:
            continue
        if tags.get("area") == "yes":
            continue
        name = tags.get("name") or ""
        if is_indoor_way(tags):
            skipped.append(("street-indoor", el["id"], name))
            continue
        if name in SKIP_STREET_NAMES:
            skipped.append(("street-skip", el["id"], name))
            continue
        pts = line(el)
        if len(pts) < 2 or not (overlaps_box(pts, STRIP, 4.0) or clip_line(pts, STRIP)):  # a long straight street has no mapped point near a strip it crosses
            continue
        cx, cz = centroid(pts)
        if el["id"] in base_ids:
            # The baseline emitted whole ways inside its own map; anything of it that
            # reaches this strip is already drawn. Restacking would double the ribbon.
            skipped.append(("street-base", el["id"], name))
            continue
        if el["id"] in prior_ids:
            # Seam continuation: a prior unit emitted this way but it crosses into this
            # strip. Emit the clipped half; the prior half meets it at the seam edge.
            inner = (STRIP[0] + 0.5, STRIP[1] - 0.5, STRIP[2] + 0.5, STRIP[3] - 0.5)
            if not any(line_len(q) > 1.5 for q in clip_line(pts, inner)):  # by length inside, not by mapped points: a street cutting a corner has none there
                skipped.append(("street-prior", el["id"], name))
                continue
            seam_continuations.append(el["id"])
        clipped = clip_line(pts, STRIP)
        emitted = False
        for part in clipped:
            if line_len(part) < 1.2:
                continue
            centres.append(part)
            ways.extend(profile(part, tags))
            source_ways.append(el["id"])
            emitted = True
        if not emitted and overlaps_box(pts, STRIP, 4.0):
            skipped.append(("street-strip", el["id"], name))

    # ---- canal bridges ----
    for el in osm["elements"]:
        if el.get("type") != "way":
            continue
        tags = el.get("tags", {}) or {}
        if tags.get("bridge") not in ("yes", "movable"):
            continue
        if tags.get("highway") == "construction":
            skipped.append(("bridge-construction", el["id"], tags.get("name") or ""))
            continue
        # A bridge way carries bridge=yes; its layer=1 simply says the deck rises over the
        # water, which is exactly what a welfbrug does. Only skip a layer!=0 deck that is NOT
        # tagged as a bridge (those are elevated walkways / ramps, not canal crossings).
        if tags.get("bridge") not in ("yes", "movable") and tags.get("layer") not in (None, "0", 0):
            skipped.append(("bridge-layer", el["id"], tags.get("name") or ""))
            continue
        pts = line(el)
        if len(pts) < 2 or not (overlaps_box(pts, STRIP, 8.0) or clip_line(pts, STRIP)):
            continue
        if el["id"] in base_ids or el["id"] in prior_ids:
            skipped.append(("bridge-prior", el["id"], tags.get("name") or ""))
            continue
        name = tags.get("name") or ""
        if name in SKIP_STREET_NAMES:
            skipped.append(("bridge-skip", el["id"], name))
            continue
        clear, width = CLEARANCE.get(name, (2.20, 8.0 if tags.get("highway") != "footway" else 3.4))
        if tags.get("highway") in ("path", "footway", "cycleway"):
            width = min(width, 3.6)
        for part in clip_line(pts, STRIP):
            if line_len(part) < 2.0:
                continue
            bridges.append({"id": el["id"], "name": name or "BRIDGE", "pts": part, "width": width, "clear": clear})
            source_bridges.append(el["id"])

    # ---- water ----
    for el in osm["elements"]:
        if el.get("type") != "way":
            continue
        tags = el.get("tags", {}) or {}
        if not (tags.get("natural") == "water" or tags.get("water") or tags.get("waterway") == "canal") or not is_area(el):
            continue
        pts = ring(el)
        if len(pts) < 3:
            continue
        if abs(A01.area(pts)) < 8 or not (overlaps_box(pts, STRIP, 8.0) or clip_line(pts, STRIP)):  # a long straight canal has no corner point in the strip
            continue
        if el["id"] in base_ids or el["id"] in prior_ids:
            skipped.append(("water-prior", el["id"], tags.get("name") or ""))
            continue
        tris = A01.earclip(pts)
        if len(tris) < 1:
            continue
        waters.append({"id": el["id"], "pts": pts, "tris": tris})
        source_waters.append(el["id"])

    # No street of this strip crosses open water without a deck (locks, quay crossings): tools/gtams_bridges.py.
    bridges = cover_water_crossings(ways, waters, bridges, osm=osm)
    bridges = merge_parallel_decks(bridges)

    # ---- masses, with the corridor guard ----
    guard_corridors, _pieces = corridor.build_corridors(ways)
    guard = corridor.CorridorGuard(guard_corridors)

    for el in osm["elements"]:
        if el.get("type") != "way":
            continue
        tags = el.get("tags", {}) or {}
        if "building" not in tags:
            continue
        if tags.get("building") in ("transportation", "roof"):
            skipped.append(("building-kind", el["id"], tags.get("building")))
            continue
        pts = ring(el)
        if len(pts) < 3 or abs(A01.area(pts)) < 12:
            continue
        cx, cz = centroid(pts)
        # Centroid strictly inside this strip: the east and south seam edges belong to
        # C-03 and C-05/C-02 (they claim cx <= -380 / cz >= -230 inclusively).
        if not (STRIP[0] <= cx < STRIP[1] and STRIP[2] <= cz < STRIP[3]):
            continue
        if el["id"] in base_ids or el["id"] in prior_ids:
            skipped.append(("building-prior", el["id"], tags.get("name") or ""))
            continue
        # Corridor guard: clip the footprint away from every public way corridor.
        kept, reason = guard.keep(pts)
        if reason in ("dropped", "thin"):
            skipped.append(("building-corridor-" + reason, el["id"], tags.get("name") or ""))
            continue
        # Swallow guard: no way centre may sit inside a mass.
        if swallows_centre(kept, outdoor_centres):
            skipped.append(("building-street", el["id"], tags.get("name") or ""))
            continue
        tris = A01.earclip(kept)
        if len(tris) < 1:
            skipped.append(("building-earclip", el["id"], ""))
            continue
        masses.append(
            {
                "id": el["id"],
                "pts": kept,
                "tris": tris,
                "h": height_of(tags),
                "cx": cx,
                "cz": cz,
                "seed": el["id"] % 97,
                "clip": reason,
            }
        )
        source_masses.append(el["id"])

    masses = [mass for mass in masses if not any(A01.point_in((mass["cx"], mass["cz"]), water["pts"]) for water in waters)]

    with open(OUT, "w") as f:
        f.write("// Generated by tools/bake_gtams_c04.py. Do not edit by hand.\n")
        f.write("// C-04: Jordaan east — Singel canal ring west of C-03. OSM skeleton with corridor guard.\n")
        f.write(f"static const float C04_X0 = {STRIP[0]:.1f}f, C04_X1 = {STRIP[1]:.1f}f;\n")
        f.write(f"static const float C04_Z0 = {STRIP[2]:.1f}f, C04_Z1 = {STRIP[3]:.1f}f;\n\n")

        for i, w in enumerate(ways):
            f.write(fmt_pts(f"C04_WAY_{i}", w["pts"]) + "\n")
        f.write("static const GtamsWay C04_WAYS[] = {\n")
        if ways:
            for i, w in enumerate(ways):
                f.write(
                    f"    {{C04_WAY_{i}, C04_WAY_{i}_N, {w['width']:.2f}f, {w.get('offset', 0):.2f}f, {w['kind']}, \"{w.get('name', '').replace(chr(34), '')}\"}},\n"
                )
        else:
            f.write("    {nullptr, 0, 0.f, 0.f, 0, \"\"},\n")
        f.write("};\n")
        f.write(f"static const int C04_WAYS_N = {len(ways)};\n\n")

        for i, b in enumerate(bridges):
            f.write(fmt_pts(f"C04_BRIDGE_{i}", b["pts"]) + "\n")
        f.write("static const GtamsBridge C04_BRIDGES[] = {\n")
        if bridges:
            for i, b in enumerate(bridges):
                f.write(f"    {{C04_BRIDGE_{i}, C04_BRIDGE_{i}_N, {b['width']:.2f}f, {b['clear']:.2f}f}},\n")
        else:
            f.write("    {nullptr, 0, 0.f, 0.f},\n")
        f.write("};\n")
        f.write(f"static const int C04_BRIDGES_N = {len(bridges)};\n\n")

        for i, w in enumerate(waters):
            f.write(fmt_pts(f"C04_WATER_{i}", w["pts"]) + "\n")
            f.write(fmt_tris(f"C04_WATER_{i}_TRI", w["tris"]) + "\n")
        f.write("static const GtamsWater C04_WATERS[] = {\n")
        if waters:
            for i, w in enumerate(waters):
                f.write(f"    {{C04_WATER_{i}, C04_WATER_{i}_N, C04_WATER_{i}_TRI, C04_WATER_{i}_TRI_N}},\n")
        else:
            f.write("    {nullptr, 0, nullptr, 0},\n")
        f.write("};\n")
        f.write(f"static const int C04_WATERS_N = {len(waters)};\n\n")

        for i, m in enumerate(masses):
            f.write(fmt_pts(f"C04_MASS_{i}", m["pts"]) + "\n")
            f.write(fmt_tris(f"C04_MASS_{i}_TRI", m["tris"]) + "\n")
        f.write("static const GtamsMass C04_MASSES[] = {\n")
        if masses:
            for i, m in enumerate(masses):
                f.write(
                    f"    {{C04_MASS_{i}, C04_MASS_{i}_N, C04_MASS_{i}_TRI, C04_MASS_{i}_TRI_N, "
                    f"{m['h']:.2f}f, {m['cx']:.3f}f, {m['cz']:.3f}f, {m['seed']}}},\n"
                )
        else:
            f.write("    {nullptr, 0, nullptr, 0, 0.f, 0.f, 0.f, 0},\n")
        f.write("};\n")
        f.write(f"static const int C04_MASSES_N = {len(masses)};\n")

    # Macro-block provenance: the Jordaan canal ring is one coherent block group;
    # record the OSM ids per class so every massing decision stays traceable.
    canal_ring = sorted({w["name"] for w in ways if w["name"] in ("Singel", "Brouwersgracht", "Herengracht")})
    sources = {
        "unit": "C-04",
        "part": 4,
        "origin": {"lat": A01.LAT0, "lon": A01.LON0, "note": "De Waag OSM centroid, unchanged"},
        "osm_bbox_swne": list(OSM_BBOX),
        "strip": {"x0": STRIP[0], "x1": STRIP[1], "z0": STRIP[2], "z1": STRIP[3]},
        "seams": {
            "east": "x = -380 (C-03 west edge)",
            "south": "z = -230 (C-05 / C-02 / C-01 north edge)",
            "west": "x = -560 (live MAP_X0)",
            "north": "z = -800 (live MAP_Z0)",
        },
        "seam_continuation_way_ids": sorted(set(seam_continuations)),
        "osm_way_ids": {
            "streets_emitted": sorted(set(source_ways)),
            "bridges_emitted": sorted(set(source_bridges)),
            "waters_emitted": sorted(set(source_waters)),
            "masses_emitted": sorted(set(source_masses)),
        },
        "canal_ring_streets": canal_ring,
        "skipped": [{"reason": a, "id": b, "name": c} for a, b, c in skipped],
        "clearance_m": CLEARANCE,
        "corridor_guard": {
            "module": "tools/gtams_corridor.py",
            "clearance_m": corridor.CLEARANCE,
            "drop_fraction": corridor.DROP_FRACTION,
            "min_area": corridor.MIN_AREA,
        },
        "notes": [
            "Jordaan east: the Singel canal ring west of C-03, north of C-05, inside the live map bounds.",
            "Ways already emitted by base/c01/c02/c03/c05/c06 are not restacked, except seam continuations: a prior way crossing into this strip is re-emitted clipped to this strip only, meeting the prior half exactly at the seam.",
            "Prins Hendrikkade keeps the C-03 distributor profile so both seam halves carry the same ribbon class.",
            "Indoor, covered, tunnel and elevated ways stay out of the street graph (sealed-route defect).",
            "Masses use the corridor guard: footprints are clipped away from public way corridors and dropped when mostly corridor.",
            "Swallow guard: no street centreline may sit inside a mass.",
            "Visual references: real Jordaan geography — Singelgracht canal ring, narrow canal-house plots 3-6 m wide, steeg network between blocks, low brick canal bridges (OSM ways listed above; Wikimedia/OSM street-level character: dark green doors, no front gardens, stoops on the quay).",
        ],
    }
    with open(SOURCES, "w") as f:
        json.dump(sources, f, indent=2)
        f.write("\n")

    # ---- re-audit baked output: no way centre may sit inside a mass ----
    audit_ways = [{"pts": w["pts"], "width": w["width"], "offset": w.get("offset", 0.0), "kind": w["kind"], "name": w.get("name")} for w in ways]
    audit_masses = [{"poly": Polygon(m["pts"]), "id": m["id"]} for m in masses]
    bad = corridor.audit(audit_ways, audit_masses, label=" C-04")

    xs = [p[0] for group in (ways, bridges) for item in group for p in item["pts"]]
    zs = [p[1] for group in (ways, bridges) for item in group for p in item["pts"]]
    if masses:
        xs.extend(m["cx"] for m in masses)
        zs.extend(m["cz"] for m in masses)
    print(f"wrote {OUT}")
    print(f"ways {len(ways)} bridges {len(bridges)} waters {len(waters)} masses {len(masses)}")
    print(f"seam continuations: {len(set(seam_continuations))} prior ways re-emitted clipped")
    if xs:
        print(f"emitted x[{min(xs):.1f},{max(xs):.1f}] z[{min(zs):.1f},{max(zs):.1f}]")
    clipped = sum(1 for m in masses if m.get("clip") == "clipped")
    print(f"masses clipped by corridor guard: {clipped}")
    for b in bridges:
        deck = -2.2 + b["clear"] + 0.42
        print(f"  bridge {b['name']}: clear {b['clear']:.2f} deck {deck:.2f} width {b['width']:.1f}")
    print(f"skipped {len(skipped)}")
    raise SystemExit(1 if bad else 0)


if __name__ == "__main__":
    main()