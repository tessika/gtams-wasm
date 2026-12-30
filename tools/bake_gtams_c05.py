#!/usr/bin/env python3
"""Bake GTAMS work unit C-05: Nieuwendijk corridor and Dam noordoost.

This pass fills the critical empty pocket northeast of Dam Square: the Nieuwendijk
shopping corridor from the Dam corner north to the C-03 seam, plus flanking blocks
and the real steegs that make the area walkable.

Corridor guard: every public way is treated as a corridor, not a midpoint. A footprint
that overlaps a corridor is clipped away from it (tools/gtams_corridor.py); a footprint
that is mostly corridor is dropped whole.

Sources:
  - Same Waag origin and projection as tools/bake_gtams_a01.py
  - OSM Overpass extract cached at data/gtams/c05_osm.json
  - Baseline ids in data/gtams/base_osm.json, C-01/C-02/C-03 ids in their sources
    so this unit does not restack what they emit
  - Dam Square OSM way 94756489: skeleton bake only; the plaza gets filled with life
    (people, bikes, stands) in the dedicated plaza pass, not left empty

Output: src/gtams/c05_data.inc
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
from shapely.geometry import Polygon

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
import sys as _sys_w
_sys_w.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gtams_waters import is_area  # a waterway centre line is no canal
OUT = os.path.join(ROOT, "src", "gtams", "c05_data.inc")
CACHE = os.path.join(ROOT, "data", "gtams", "c05_osm.json")
SOURCES = os.path.join(ROOT, "data", "gtams", "c05_sources.json")
BASE_OSM = os.path.join(ROOT, "data", "gtams", "base_osm.json")
BASE_SOURCES = os.path.join(ROOT, "data", "gtams", "base_sources.json")
C01_SOURCES = os.path.join(ROOT, "data", "gtams", "c01_sources.json")
C02_SOURCES = os.path.join(ROOT, "data", "gtams", "c02_sources.json")
C03_SOURCES = os.path.join(ROOT, "data", "gtams", "c03_sources.json")
A01 = SourceFileLoader("bake_gtams_a01", os.path.join(ROOT, "tools", "bake_gtams_a01.py")).load_module()

# Nieuwendijk corridor from Dam corner north to C-03 seam.
# West edge x = -560 (expanding MAP_X0 from -470).
# East edge x = -380 (C-03 west seam).
# South edge z = -82 (Dam corner, Nieuwendijk south end).
# North edge z = -230 (C-02/C-03 seam).
STRIP = (-560.0, -380.0, -230.0, -82.0)
OSM_BBOX = (52.3729, 4.8906, 52.3793, 4.8977)  # south, west, north, east
OLD_NORTH_EDGE = -230.0
DAM_SQUARE_WAY = 94756489

# No canal bridges on this stretch.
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

# Nieuwendijk is the main shopping street, treat as distributor.
DISTRIBUTOR = {"Nieuwendijk", "Nieuwe Nieuwstraat"}
FIETSROUTE = set()

# No skips: emit everything in the strip. Dam Square itself is outside the strip.
SKIP_STREET_NAMES = set()
INDOOR_STREET_NAMES = set()


def add_way(ways, pts, width, kind, offset=0.0, name=""):
    ways.append({"pts": pts, "width": width, "kind": kind, "offset": offset, "name": name})


def is_indoor_way(tags: dict) -> bool:
    """True for ways that are not outdoor public routes."""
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
    # Base owns only what it emitted (base_sources.json), not its whole fetched extract.
    base_ids = load_id_set(BASE_SOURCES, "sources") if os.path.exists(BASE_SOURCES) else load_id_set(BASE_OSM)
    prior_ids = load_id_set(C01_SOURCES, "sources") | load_id_set(C02_SOURCES, "sources") | load_id_set(C03_SOURCES, "sources")
    c01_streets = set()
    c01_masses = set()
    c02_masses = set()
    c03_masses = set()
    if os.path.exists(C01_SOURCES):
        c01 = json.load(open(C01_SOURCES))
        c01_streets = set(c01.get("osm_way_ids", {}).get("streets_emitted", []))
        c01_masses = set(c01.get("osm_way_ids", {}).get("masses_emitted", []))
    if os.path.exists(C02_SOURCES):
        c02 = json.load(open(C02_SOURCES))
        c02_masses = set(c02.get("osm_way_ids", {}).get("masses_emitted", []))
    if os.path.exists(C03_SOURCES):
        c03 = json.load(open(C03_SOURCES))
        c03_masses = set(c03.get("osm_way_ids", {}).get("masses_emitted", []))

    ways = []
    centres = []
    outdoor_centres = []
    waters = []
    masses = []
    skipped = []
    source_ways = []
    source_waters = []
    source_masses = []

    # Dam Square ring. User decision (2026-12-28): the square gets FILLED WITH LIFE —
    # people, bikes, hotdog stands, market clutter — not left empty, and the earlier
    # "do not fill" note was agent-written, never a user rule. This baker emits only the
    # skeleton; the plaza dressing (stands, crowds, the Royal Palace / Nieuwe Kerk shells)
    # is the dedicated plaza pass. Centroid check below keeps building blocks off the
    # plaza floor until that pass decides what stands there.
    dam_square = None
    for el in osm["elements"]:
        if el.get("type") == "way" and el["id"] == DAM_SQUARE_WAY:
            pts = ring(el)
            if len(pts) >= 3:
                dam_square = pts
            break
    if dam_square is None:
        raise SystemExit("Dam Square OSM way 94756489 missing from c05_osm.json")

    # Collect outdoor street centrelines for swallow guard.
    for el in osm["elements"]:
        if el.get("type") != "way":
            continue
        tags = el.get("tags") or {}
        if tags.get("highway") in STREET_W and tags.get("area") != "yes":
            # No indoor filtering: every way in the strip is emitted, covered passages included.
            pts = line(el)
            if len(pts) >= 2:
                outdoor_centres.append(pts)

    # ---- streets and bike / foot ways ----
    for el in osm["elements"]:
        if el.get("type") != "way":
            continue
        tags = el.get("tags") or {}

        if tags.get("highway") in STREET_W:
            if tags.get("area") == "yes":
                continue
            name = tags.get("name") or ""
            # No indoor filtering and no name-based skips: emit every way that overlaps the strip.
            pts = line(el)
            if len(pts) < 2 or not overlaps_box(pts, STRIP, 4.0):
                continue
            if el["id"] in base_ids:
                skipped.append(("street-base", el["id"], name))
                continue
            if el["id"] in prior_ids:
                skipped.append(("street-prior", el["id"], name))
                continue
            clipped = clip_line(pts, STRIP)
            # User directive: do not skip anything. Every street that overlaps the strip is
            # emitted, including pavement across the Dam Square area — the square gets
            # filled with life, and its pavement is part of that.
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
            tris = A01.earclip(pts)
            if len(tris) < 1:
                continue
            waters.append({"id": el["id"], "pts": pts, "tris": tris})
            source_waters.append(el["id"])
            continue

    # ---- masses, with the corridor guard ----
    guard_corridors, _pieces = corridor.build_corridors(ways)
    guard = corridor.CorridorGuard(guard_corridors)

    for el in osm["elements"]:
        if el.get("type") != "way":
            continue
        tags = el.get("tags") or {}
        if "building" not in tags:
            continue
        if tags.get("building") in ("transportation", "roof"):
            skipped.append(("building-kind", el["id"], tags.get("building")))
            continue
        pts = ring(el)
        if len(pts) < 3 or abs(A01.area(pts)) < 12:
            continue
        cx, cz = centroid(pts)
        # Only masses inside the strip.
        if not (STRIP[0] <= cx <= STRIP[1] and STRIP[2] <= cz <= STRIP[3]):
            continue
        # Placeholder guard: keep building blocks off the plaza floor. The square itself
        # is not empty — it gets filled with life (people, bikes, stands) in the plaza
        # pass — but random block masses are not what dresses it.
        if A01.point_in((cx, cz), dam_square):
            skipped.append(("building-square", el["id"], tags.get("name") or ""))
            continue
        if el["id"] in c01_masses or el["id"] in c02_masses or el["id"] in c03_masses or el["id"] in base_ids:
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
        h = height_of(tags)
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

    with open(OUT, "w") as f:
        f.write("// Generated by tools/bake_gtams_c05.py. Do not edit by hand.\n")
        f.write("// C-05: Nieuwendijk corridor and Dam noordoost. OSM skeleton with corridor guard.\n")
        f.write(f"static const float C05_X0 = {STRIP[0]:.1f}f, C05_X1 = {STRIP[1]:.1f}f;\n")
        f.write(f"static const float C05_Z0 = {STRIP[2]:.1f}f, C05_Z1 = {STRIP[3]:.1f}f;\n")
        f.write(f"static const float C05_OLD_NORTH = {OLD_NORTH_EDGE:.1f}f;\n\n")

        for i, w in enumerate(ways):
            f.write(fmt_pts(f"C05_WAY_{i}", w["pts"]) + "\n")
        f.write("static const GtamsWay C05_WAYS[] = {\n")
        if ways:
            for i, w in enumerate(ways):
                f.write(
                    f"    {{C05_WAY_{i}, C05_WAY_{i}_N, {w['width']:.2f}f, {w.get('offset', 0):.2f}f, {w['kind']}, \"{w.get('name', '').replace(chr(34), '')}\"}},\n"
                )
        else:
            f.write("    {nullptr, 0, 0.f, 0.f, 0, \"\"},\n")
        f.write("};\n")
        f.write(f"static const int C05_WAYS_N = {len(ways)};\n\n")

        for i, w in enumerate(waters):
            f.write(fmt_pts(f"C05_WATER_{i}", w["pts"]) + "\n")
            f.write(fmt_tris(f"C05_WATER_{i}_TRI", w["tris"]) + "\n")
        f.write("static const GtamsWater C05_WATERS[] = {\n")
        if waters:
            for i, w in enumerate(waters):
                f.write(f"    {{C05_WATER_{i}, C05_WATER_{i}_N, C05_WATER_{i}_TRI, C05_WATER_{i}_TRI_N}},\n")
        else:
            f.write("    {nullptr, 0, nullptr, 0},\n")
        f.write("};\n")
        f.write(f"static const int C05_WATERS_N = {len(waters)};\n\n")

        for i, m in enumerate(masses):
            f.write(fmt_pts(f"C05_MASS_{i}", m["pts"]) + "\n")
            f.write(fmt_tris(f"C05_MASS_{i}_TRI", m["tris"]) + "\n")
        f.write("static const GtamsMass C05_MASSES[] = {\n")
        if masses:
            for i, m in enumerate(masses):
                f.write(
                    f"    {{C05_MASS_{i}, C05_MASS_{i}_N, C05_MASS_{i}_TRI, C05_MASS_{i}_TRI_N, "
                    f"{m['h']:.2f}f, {m['cx']:.3f}f, {m['cz']:.3f}f, {m['seed']}}},\n"
                )
        else:
            f.write("    {nullptr, 0, nullptr, 0, 0.f, 0.f, 0.f, 0},\n")
        f.write("};\n")
        f.write(f"static const int C05_MASSES_N = {len(masses)};\n")

    sources = {
        "unit": "C-05",
        "part": 5,
        "origin": {"lat": A01.LAT0, "lon": A01.LON0, "note": "De Waag OSM centroid, unchanged"},
        "osm_bbox_swne": list(OSM_BBOX),
        "strip": {"x0": STRIP[0], "x1": STRIP[1], "z0": STRIP[2], "z1": STRIP[3]},
        "squares": {"dam": DAM_SQUARE_WAY},
        "osm_way_ids": {
            "streets_emitted": sorted(set(source_ways)),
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
            "Ways already present in base/c01/c02/c03 extracts are not re-emitted.",
            "Dam Square OSM way 94756489 is recorded and left unbuilt. The plaza pass is C-06.",
            "Nieuwendijk is the main shopping street and treated as a distributor.",
            "Masses use the corridor guard: footprints are clipped away from public way corridors and dropped when mostly corridor.",
            "Swallow guard: no street centreline may sit inside a mass.",
        ],
    }
    with open(SOURCES, "w") as f:
        json.dump(sources, f, indent=2)
        f.write("\n")

    # ---- re-audit baked output: no way centre may sit inside a mass ----
    audit_ways = [{"pts": w["pts"], "width": w["width"], "offset": w.get("offset", 0.0), "kind": w["kind"], "name": w.get("name")} for w in ways]
    audit_masses = [{"poly": Polygon(m["pts"]), "id": m["id"]} for m in masses]
    bad = corridor.audit(audit_ways, audit_masses, label=" C-05")

    xs = [p[0] for group in (ways,) for item in group for p in item["pts"]]
    zs = [p[1] for group in (ways,) for item in group for p in item["pts"]]
    if masses:
        xs.extend(m["cx"] for m in masses)
        zs.extend(m["cz"] for m in masses)
    print(f"wrote {OUT}")
    print(f"ways {len(ways)} waters {len(waters)} masses {len(masses)}")
    if xs:
        print(f"emitted x[{min(xs):.1f},{max(xs):.1f}] z[{min(zs):.1f},{max(zs):.1f}]")
    clipped = sum(1 for m in masses if m.get("clip") == "clipped")
    print(f"masses clipped by corridor guard: {clipped}")
    print(f"skipped {len(skipped)}")
    for reason, oid, name in skipped:
        if reason.startswith("building") or reason.startswith("street-skip") or reason.startswith("street-strip"):
            print(f"  skip {reason} {oid} {name}")
    raise SystemExit(1 if bad else 0)


if __name__ == "__main__":
    main()
