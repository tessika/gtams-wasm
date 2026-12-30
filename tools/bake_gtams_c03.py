#!/usr/bin/env python3
"""Bake GTAMS work unit C-03: Damrak north to Amsterdam Centraal.

This pass grows the C-02 west / north column contiguously from the C-02 north edge
(z = -230) up the Damrak frontage to Prins Hendrikkade and the station square.
It reaches Amsterdam Centraal and the reachable station square in front of it.
It does not fill Dam Square (OSM way 94756489) and it does not run Nieuwendijk.

Corridor guard: every public way is treated as a corridor, not a midpoint. A footprint
that overlaps a corridor is clipped away from it (tools/gtams_corridor.py); a footprint
that is mostly corridor is dropped whole. This is the fix DEV.md 'Open defect: sealed
routes' asks for; C-01 / C-02 / baseline keep their midpoint guard for now.

Sources:
  - Same Waag origin and projection as tools/bake_gtams_a01.py
  - OSM Overpass extract cached at data/gtams/c03_osm.json
  - Baseline ids in data/gtams/base_osm.json, C-01 ids in data/gtams/c01_sources.json,
    C-02 ids in data/gtams/c02_sources.json, so this unit does not restack what they emit
  - Dam Square OSM way 94756489 stays unfilled
  - Amsterdam Centraal main hall OSM way 27853172, closed landmark shell

Output: src/gtams/c03_data.inc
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

import gtams_corridor as corridor
from gtams_bridges import merge_parallel_decks, cover_water_crossings
from shapely.geometry import Polygon

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
import sys as _sys_w
_sys_w.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gtams_waters import is_area  # a waterway centre line is no canal
OUT = os.path.join(ROOT, "src", "gtams", "c03_data.inc")
CACHE = os.path.join(ROOT, "data", "gtams", "c03_osm.json")
SOURCES = os.path.join(ROOT, "data", "gtams", "c03_sources.json")
BASE_OSM = os.path.join(ROOT, "data", "gtams", "base_osm.json")
BASE_SOURCES = os.path.join(ROOT, "data", "gtams", "base_sources.json")
C01_SOURCES = os.path.join(ROOT, "data", "gtams", "c01_sources.json")
C02_SOURCES = os.path.join(ROOT, "data", "gtams", "c02_sources.json")
A01 = SourceFileLoader("bake_gtams_a01", os.path.join(ROOT, "tools", "bake_gtams_a01.py")).load_module()

# Contiguous north continuation of C-02 along the Damrak frontage.
# South edge stitches into C-02's north edge (z = -230). North edge reaches past the
# station frontage toward the IJ (z ~ -780). East edge x = 60 covers the station square
# and the front of Centraal. West edge x = -380 matches the C-02 / C-01 column.
STRIP = (-380.0, 60.0, -780.0, -230.0)
OSM_BBOX = (52.36950, 4.89320, 52.37920, 4.90420)  # south, west, north, east
OLD_NORTH_EDGE = -230.0
WATER_Y = -2.2
DECK = 0.42

DAM_SQUARE_WAY = 94756489
BEURSPLEIN_SQUARE_WAY = 10503781
CENTRAAL_WAY = 57856845
SKIP_SQUARES = {DAM_SQUARE_WAY, BEURSPLEIN_SQUARE_WAY}

# No canal bridge sits on this stretch: the Damrak here is the filled former harbour
# and Prins Hendrikkade runs on the north bank of the IJ. Keep the C-01/C-02 records
# for the log only.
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
    "busway": 8.0,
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

# Dam Square stays unfilled. Nieuwendijk waits until a later west part. Beurspassage is
# an indoor passage.
SKIP_STREET_NAMES = {"Dam", "Rokin", "Rokin-plein", "Nieuwendijk", "Beurspassage"}
INDOOR_STREET_NAMES = {"Beurspassage"}


def add_way(ways, pts, width, kind, offset=0.0, name=""):
    ways.append({"pts": pts, "width": width, "kind": kind, "offset": offset, "name": name})


def is_indoor_way(tags: dict) -> bool:
    """True for ways that are not outdoor public routes: indoor halls, covered passages,
    tunnels, elevated decks (layer != 0), and underground levels. The station concourse,
    the IJ tunnels and the station steps all live inside the Centraal shell; emitting them
    as street ribbons would create unreachable pavement inside a solid mass (the sealed-route
    defect). They stay out of the street graph, the corridor guard, and the swallow audit."""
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


def _lerp(a, b, t):
    return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)


def _boundary_t(inside_pt, outside_pt, square) -> float:
    lo, hi = 0.0, 1.0
    for _ in range(28):
        mid = (lo + hi) * 0.5
        p = _lerp(inside_pt, outside_pt, mid)
        if A01.point_in(p, square):
            lo = mid
        else:
            hi = mid
    return hi


def clip_seg_outside_square(a, b, square):
    a_in = A01.point_in(a, square)
    b_in = A01.point_in(b, square)
    mid = ((a[0] + b[0]) * 0.5, (a[1] + b[1]) * 0.5)
    if a_in and b_in:
        return None
    if not a_in and not b_in:
        if A01.point_in(mid, square):
            return None
        return a, b
    if a_in:
        t = min(1.0, _boundary_t(a, b, square) + 0.02)
        na = _lerp(a, b, t)
        if A01.point_in(na, square) or math.hypot(b[0] - na[0], b[1] - na[1]) < 0.05:
            return None
        return na, b
    t = min(1.0, _boundary_t(b, a, square) + 0.02)
    nb = _lerp(b, a, t)
    if A01.point_in(nb, square) or math.hypot(nb[0] - a[0], nb[1] - a[1]) < 0.05:
        return None
    return a, nb


def drop_square_parts(parts, square) -> list[list[tuple[float, float]]]:
    """Clip street pieces so no stored vertex sits inside Dam Square."""
    kept: list[list[tuple[float, float]]] = []
    for pts in parts:
        cur: list[tuple[float, float]] = []
        for i in range(len(pts) - 1):
            hit = clip_seg_outside_square(pts[i], pts[i + 1], square)
            if not hit:
                if len(cur) >= 2:
                    kept.append(cur)
                cur = []
                continue
            a, b = hit
            if not cur:
                cur = [a, b]
            elif math.hypot(cur[-1][0] - a[0], cur[-1][1] - a[1]) > 0.05:
                if len(cur) >= 2:
                    kept.append(cur)
                cur = [a, b]
            else:
                cur.append(b)
        if len(cur) >= 2:
            kept.append(cur)
    return kept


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


def load_id_set(path: str, key: str | None = None) -> set[int]:
    if not os.path.exists(path):
        return set()
    data = json.load(open(path))
    if key:
        ids = set()
        for group in data.get("osm_way_ids", {}).values():
            ids.update(group)
        return ids
    return {el["id"] for el in data.get("elements", []) if el.get("type") == "way"}


def main() -> None:
    osm = fetch_osm()
    # Public routes under buildings: open them and split the buildings they cross (tools/gtams_passages.py).
    # Building relations (multipolygon landmarks), fetched into their own cache so the original
    # extract stays byte-identical (tools/gtams_relations.py).
    osm = add_building_relations(osm, CACHE.replace("_osm.json", "_rel_osm.json"), OSM_BBOX)
    osm = apply_building_passages(osm)
    # Base OWNS only what it emitted (base_sources.json), not everything in its fetched extract.
    # The old rule (every id in base_osm.json) dropped real buildings nobody drew: two holes in the
    # Damrak west facade line. Fall back to the extract only if base has never written its sources.
    base_ids = load_id_set(BASE_SOURCES, "sources") if os.path.exists(BASE_SOURCES) else load_id_set(BASE_OSM)
    prior_ids = load_id_set(C01_SOURCES, "sources") | load_id_set(C02_SOURCES, "sources")
    c01_streets = set()
    c01_masses = set()
    c02_masses = set()
    if os.path.exists(C01_SOURCES):
        c01 = json.load(open(C01_SOURCES))
        c01_streets = set(c01.get("osm_way_ids", {}).get("streets_emitted", []))
        c01_masses = set(c01.get("osm_way_ids", {}).get("masses_emitted", []))
    if os.path.exists(C02_SOURCES):
        c02 = json.load(open(C02_SOURCES))
        c02_masses = set(c02.get("osm_way_ids", {}).get("masses_emitted", []))

    ways = []
    centres = []
    outdoor_centres = []
    bridges = []
    waters = []
    masses = []
    squares = []
    dam_square = None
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
                if el["id"] == DAM_SQUARE_WAY:
                    dam_square = pts

    if dam_square is None:
        raise SystemExit("Dam Square OSM way 94756489 missing from c03_osm.json")

    # The Centraal shell footprint. Interior circulation (platform footways, entrance
    # steps, passages) is clipped out of the street emit so no ribbon is buried inside
    # the landmark mass. Forecourt and Stationsplein ways sit outside the footprint and
    # stay untouched.
    centraal_ring = None
    for el in osm["elements"]:
        if el.get("type") == "way" and el["id"] == CENTRAAL_WAY:
            centraal_ring = ring(el)
            break
    if not centraal_ring or len(centraal_ring) < 3:
        raise SystemExit(f"Amsterdam Centraal way {CENTRAAL_WAY} missing from c03_osm.json")

    for el in osm["elements"]:
        if el.get("type") != "way":
            continue
        tags = el.get("tags") or {}
        if tags.get("highway") in STREET_W and tags.get("area") != "yes":
            # Indoor halls, covered passages, tunnels, elevated and underground levels
            # are not outdoor public ways. They legitimately sit inside the Centraal
            # shell and must not trigger the swallow guard against it.
            if is_indoor_way(tags):
                continue
            pts = line(el)
            if len(pts) >= 2:
                outdoor_centres.append(pts)

    # ---- streets and bike / foot ways ----
    for el in osm["elements"]:
        if el.get("type") != "way":
            continue
        tags = el.get("tags") or {}

        if tags.get("bridge") in ("yes", "movable"):
            pts = line(el)
            if len(pts) < 2 or not overlaps_box(pts, STRIP, 8.0):
                continue
            if el["id"] in base_ids or el["id"] in prior_ids:
                skipped.append(("bridge-prior", el["id"], tags.get("name") or ""))
                continue
            name = tags.get("name") or ""
            if name in SKIP_STREET_NAMES:
                skipped.append(("bridge-skip", el["id"], name))
                continue
            clipped = drop_square_parts(clip_line(pts, STRIP), dam_square)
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
            if is_indoor_way(tags):
                skipped.append(("street-indoor", el["id"], name))
                continue
            if name in SKIP_STREET_NAMES:
                skipped.append(("street-skip", el["id"], name))
                continue
            pts = line(el)
            if len(pts) < 2 or not overlaps_box(pts, STRIP, 4.0):
                continue
            if el["id"] in base_ids:
                skipped.append(("street-base", el["id"], name))
                continue
            if el["id"] in prior_ids:
                skipped.append(("street-prior", el["id"], name))
                continue
            clipped = drop_square_parts(clip_line(pts, STRIP), dam_square)
            # Drop any piece that runs through the Centraal shell: interior station
            # circulation must not be emitted as a street ribbon inside a solid mass.
            # drop_square_parts clips a grazing piece at the shell boundary instead of
            # dropping it whole, so a footway that only touches the forecourt edge keeps
            # its outdoor half.
            clipped = drop_square_parts(clipped, centraal_ring)
            emitted = False
            for part in clipped:
                if line_len(part) < 1.2:
                    continue
                centres.append(part)
                ways.extend(profile(part, tags))
                source_ways.append(el["id"])
                emitted = True
            if not emitted and overlaps_box(pts, STRIP, 4.0):
                skipped.append(("street-square", el["id"], name))
            continue

        if (tags.get("natural") == "water" or tags.get("water") or tags.get("waterway") == "canal") and is_area(el):
            pts = ring(el)
            if len(pts) < 3:
                continue
            if abs(A01.area(pts)) < 8 or not (overlaps_box(pts, STRIP, 8.0) or clip_line(pts, STRIP)):  # a long straight canal has no corner point in the strip
                continue
            if el["id"] in base_ids or el["id"] in prior_ids:
                skipped.append(("water-prior", el["id"], tags.get("name") or ""))
                continue
            if covers_square(pts, [dam_square]):
                skipped.append(("water-square", el["id"], tags.get("name") or ""))
                continue
            tris = A01.earclip(pts)
            if len(tris) < 1:
                continue
            waters.append({"id": el["id"], "pts": pts, "tris": tris})
            source_waters.append(el["id"])
            continue

    # One wide crossing = one deck. OSM lanes of the same bridge baked as separate arches made false
    # floors and a cage of side walls (Stationsplein, Sint Nicolaasbrug). See tools/gtams_bridges.py.
    bridges = merge_parallel_decks(bridges)

    # No street of this strip crosses open water without a deck (locks, quay crossings): tools/gtams_bridges.py.
    bridges = cover_water_crossings(ways, waters, bridges, osm=osm)
    bridges = merge_parallel_decks(bridges)

    # ---- masses, with the corridor guard ----
    guard_corridors, _pieces = corridor.build_corridors(ways)
    guard = corridor.CorridorGuard(guard_corridors)

    for el in osm["elements"]:
        if el.get("type") != "way":
            continue
        tags = el.get("tags") or {}
        if "building" not in tags:
            continue
        if tags.get("building") in ("transportation", "roof") and el["id"] != CENTRAAL_WAY:
            skipped.append(("building-kind", el["id"], tags.get("building")))
            continue
        pts = ring(el)
        if len(pts) < 3 or abs(A01.area(pts)) < 12:
            continue
        cx, cz = centroid(pts)
        # Only masses north of the C-02 north edge and inside the strip.
        if not (STRIP[0] <= cx <= STRIP[1] and STRIP[2] <= cz <= STRIP[3]):
            continue
        if el["id"] in c01_masses or el["id"] in c02_masses or el["id"] in base_ids:
            skipped.append(("building-prior", el["id"], tags.get("name") or ""))
            continue
        if covers_square(pts, squares):
            skipped.append(("building-square", el["id"], tags.get("name") or ""))
            continue
        # Corridor guard: clip the footprint away from every public way corridor.
        # The Centraal landmark shell is exempt: station forecourt footways and steps
        # run up to its walls, and clipping the shell against them would bury those
        # approaches inside the landmark (the sealed-route defect). The shell stays a
        # closed landmark mass; the approaches stay open pavement in front of it.
        if el["id"] == CENTRAAL_WAY:
            kept, reason = pts, "clear"
        else:
            kept, reason = guard.keep(pts)
        if reason in ("dropped", "thin"):
            skipped.append(("building-corridor-" + reason, el["id"], tags.get("name") or ""))
            continue
        # The Centraal landmark shell is exempt from the swallow guard: its footprint
        # legitimately contains the station interior, platforms, and the IJ tunnels.
        # Ordinary blocks keep the guard.
        if el["id"] != CENTRAAL_WAY and swallows_centre(kept, outdoor_centres):
            skipped.append(("building-street", el["id"], tags.get("name") or ""))
            continue
        tris = A01.earclip(kept)
        if len(tris) < 1:
            skipped.append(("building-earclip", el["id"], ""))
            continue
        h = height_of(tags)
        if el["id"] == CENTRAAL_WAY:
            h = 40.0
        masses.append(
            {
                "id": el["id"],
                "pts": kept,
                "tris": tris,
                "h": h,
                "cx": cx,
                "cz": cz,
                "seed": el["id"] % 97,
                "clip": reason,
            }
        )
        source_masses.append(el["id"])

    masses = [mass for mass in masses if not any(A01.point_in((mass["cx"], mass["cz"]), water["pts"]) for water in waters)]

    if CENTRAAL_WAY not in source_masses:
        raise SystemExit("Amsterdam Centraal way 27853172 was not emitted; refuse to ship this strip without the station")

    with open(OUT, "w") as f:
        f.write("// Generated by tools/bake_gtams_c03.py. Do not edit by hand.\n")
        f.write("// C-03: Damrak north toward Amsterdam Centraal. OSM skeleton with corridor guard.\n")
        f.write(f"static const float C03_X0 = {STRIP[0]:.1f}f, C03_X1 = {STRIP[1]:.1f}f;\n")
        f.write(f"static const float C03_Z0 = {STRIP[2]:.1f}f, C03_Z1 = {STRIP[3]:.1f}f;\n")
        f.write(f"static const float C03_OLD_NORTH = {OLD_NORTH_EDGE:.1f}f;\n\n")

        for i, w in enumerate(ways):
            f.write(fmt_pts(f"C03_WAY_{i}", w["pts"]) + "\n")
        f.write("static const GtamsWay C03_WAYS[] = {\n")
        if ways:
            for i, w in enumerate(ways):
                f.write(
                    f"    {{C03_WAY_{i}, C03_WAY_{i}_N, {w['width']:.2f}f, {w.get('offset', 0):.2f}f, {w['kind']}, \"{w.get('name', '').replace(chr(34), '')}\"}},\n"
                )
        else:
            f.write("    {nullptr, 0, 0.f, 0.f, 0, \"\"},\n")
        f.write("};\n")
        f.write(f"static const int C03_WAYS_N = {len(ways)};\n\n")

        for i, b in enumerate(bridges):
            f.write(fmt_pts(f"C03_BRIDGE_{i}", b["pts"]) + "\n")
        f.write("static const GtamsBridge C03_BRIDGES[] = {\n")
        if bridges:
            for i, b in enumerate(bridges):
                f.write(f"    {{C03_BRIDGE_{i}, C03_BRIDGE_{i}_N, {b['width']:.2f}f, {b['clear']:.2f}f}},\n")
        else:
            f.write("    {nullptr, 0, 0.f, 0.f},\n")
        f.write("};\n")
        f.write(f"static const int C03_BRIDGES_N = {len(bridges)};\n\n")

        for i, w in enumerate(waters):
            f.write(fmt_pts(f"C03_WATER_{i}", w["pts"]) + "\n")
            f.write(fmt_tris(f"C03_WATER_{i}_TRI", w["tris"]) + "\n")
        f.write("static const GtamsWater C03_WATERS[] = {\n")
        if waters:
            for i, w in enumerate(waters):
                f.write(f"    {{C03_WATER_{i}, C03_WATER_{i}_N, C03_WATER_{i}_TRI, C03_WATER_{i}_TRI_N}},\n")
        else:
            f.write("    {nullptr, 0, nullptr, 0},\n")
        f.write("};\n")
        f.write(f"static const int C03_WATERS_N = {len(waters)};\n\n")

        for i, m in enumerate(masses):
            f.write(fmt_pts(f"C03_MASS_{i}", m["pts"]) + "\n")
            f.write(fmt_tris(f"C03_MASS_{i}_TRI", m["tris"]) + "\n")
        f.write("static const GtamsMass C03_MASSES[] = {\n")
        if masses:
            for i, m in enumerate(masses):
                f.write(
                    f"    {{C03_MASS_{i}, C03_MASS_{i}_N, C03_MASS_{i}_TRI, C03_MASS_{i}_TRI_N, "
                    f"{m['h']:.2f}f, {m['cx']:.3f}f, {m['cz']:.3f}f, {m['seed']}}},\n"
                )
        else:
            f.write("    {nullptr, 0, nullptr, 0, 0.f, 0.f, 0.f, 0},\n")
        f.write("};\n")
        f.write(f"static const int C03_MASSES_N = {len(masses)};\n")

    sources = {
        "unit": "C-03",
        "part": 3,
        "origin": {"lat": A01.LAT0, "lon": A01.LON0, "note": "De Waag OSM centroid, unchanged"},
        "osm_bbox_swne": list(OSM_BBOX),
        "strip": {"x0": STRIP[0], "x1": STRIP[1], "z0": STRIP[2], "z1": STRIP[3]},
        "squares": {"dam": DAM_SQUARE_WAY, "beursplein": BEURSPLEIN_SQUARE_WAY},
        "landmarks": {"centraal": CENTRAAL_WAY},
        "osm_way_ids": {
            "streets_emitted": sorted(set(source_ways)),
            "bridges_emitted": sorted(set(source_bridges)),
            "waters_emitted": sorted(set(source_waters)),
            "masses_emitted": sorted(set(source_masses)),
        },
        "skipped": [{"reason": a, "id": b, "name": c} for a, b, c in skipped],
        "clearance_m": CLEARANCE,
        "corridor_guard": {
            "module": "tools/gtams_corridor.py",
            "clearance_m": corridor.CLEARANCE,
            "drop_fraction": corridor.DROP_FRACTION,
            "min_area": corridor.MIN_AREA,
        },
        "notes": [
            "Ways already present in base/c01/c02 extracts are not re-emitted.",
            "Dam Square OSM way 94756489 is recorded and left unbuilt. Street segments whose midpoint sits inside that square are dropped.",
            "Nieuwendijk is skipped so this part does not run that shopping street through Dam Square.",
            "Amsterdam Centraal way 27853172 is emitted as a closed landmark shell at 40 m.",
            "Masses use the corridor guard: footprints are clipped away from public way corridors and dropped when mostly corridor.",
        ],
    }
    with open(SOURCES, "w") as f:
        json.dump(sources, f, indent=2)
        f.write("\n")

    # ---- re-audit baked output: no way centre may sit inside a mass ----
    audit_ways = [{"pts": w["pts"], "width": w["width"], "offset": w.get("offset", 0.0), "kind": w["kind"], "name": w.get("name")} for w in ways]
    audit_masses = [{"poly": Polygon(m["pts"]), "id": m["id"]} for m in masses]
    bad = corridor.audit(audit_ways, audit_masses, label=" C-03")

    xs = [p[0] for group in (ways, bridges) for item in group for p in item["pts"]]
    zs = [p[1] for group in (ways, bridges) for item in group for p in item["pts"]]
    if masses:
        xs.extend(m["cx"] for m in masses)
        zs.extend(m["cz"] for m in masses)
    print(f"wrote {OUT}")
    print(f"ways {len(ways)} bridges {len(bridges)} waters {len(waters)} masses {len(masses)}")
    if xs:
        print(f"emitted x[{min(xs):.1f},{max(xs):.1f}] z[{min(zs):.1f},{max(zs):.1f}]")
    print(f"centraal {'yes' if CENTRAAL_WAY in source_masses else 'NO'}")
    clipped = sum(1 for m in masses if m.get("clip") == "clipped")
    print(f"masses clipped by corridor guard: {clipped}")
    print(f"skipped {len(skipped)}")
    for reason, oid, name in skipped:
        if reason.startswith("building") or reason.startswith("street-skip") or reason.startswith("street-square"):
            print(f"  skip {reason} {oid} {name}")
    for b in bridges:
        deck = WATER_Y + b["clear"] + DECK
        print(f"  bridge {b['name']}: clear {b['clear']:.2f} deck {deck:.2f} width {b['width']:.1f}")
    raise SystemExit(1 if bad else 0)


if __name__ == "__main__":
    main()