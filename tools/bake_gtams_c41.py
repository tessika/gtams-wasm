#!/usr/bin/env python3
"""Bake GTAMS work unit C-41: De Ruijterkade, the IJ and the Buiksloterweg.

x [-380, 320] z [-1280, -800], seams with C10, C41. Written by tools/new_strip.py from c41.
Output: src/gtams/c41_data.inc, data/gtams/c41_sources.json
"""
from __future__ import annotations

import json
import sys as _psys
_psys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from gtams_passages import apply_building_passages
from gtams_bridges import merge_parallel_decks, cover_water_crossings
from gtams_relations import relation_buildings_as_ways
import sys as _sys
_sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from gtams_frontage import wall_fronts_street
import math
import os
from importlib.machinery import SourceFileLoader

import gtams_corridor as corridor
from shapely.geometry import Polygon

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
import sys as _sys_w
_sys_w.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gtams_waters import is_area, owns_mass  # a waterway centre line is no canal
OUT = os.path.join(ROOT, "src", "gtams", "c41_data.inc")
CACHE = os.path.join(ROOT, "data", "gtams", "c41_osm.json")
SOURCES = os.path.join(ROOT, "data", "gtams", "c41_sources.json")
BASE_OSM = os.path.join(ROOT, "data", "gtams", "base_osm.json")
BASE_SOURCES = os.path.join(ROOT, "data", "gtams", "base_sources.json")
PRIOR_SOURCES = [p for p in sorted(__import__("glob").glob(os.path.join(ROOT, "data", "gtams", "c*_sources.json")))
                 if os.path.basename(p) != "c41_sources.json"]
A01 = SourceFileLoader("bake_gtams_a01", os.path.join(ROOT, "tools", "bake_gtams_a01.py")).load_module()

# East band: the hole between C-03 (west, x <= 60), the base (south, z >= -340) and the
# live north/east bounds. Ownership is half-open on the west and south seams (C-03 and
# the base claim those inclusively). North z = -800 and east x = 320 are the live bounds.
STRIP = (-380.0, 320.0, -1280.0, -800.0)
# Margin around the strip so ways crossing a seam are fetched whole and can be
# clipped exactly at the seam edge (~45 m of margin on every side).
OSM_BBOX = (52.37952, 4.89411, 52.38465, 4.90571)  # strip + 45 m

# Frontage rule: a building is baked only when its centroid is within this many
# metres of an outdoor street centreline. Beyond that it sits in a block interior
# the player cannot reach, and the map stays lighter without it.
FRONTAGE_M = 16.0

# Bound allowance: a building whose centroid sits up to this many metres outside a LIVE
# bound (north z = -800, east x = 320) but whose footprint still touches the map is baked
# whole (the tile grid clips rendering at the bound). Extending the bound later then
# completes the facade with no seam gap. Footprints fully outside are never claimed.
EDGE_ALLOW = 30.0

# Baseline map bounds: a way whose centroid falls here belongs to the Nieuwmarkt
# baseline, which emitted whole ways; this strip never restacks them.
BASE_X0, BASE_X1, BASE_Z0, BASE_Z1 = -320.0, 320.0, -340.0, 360.0

# Zuid canal bridges carry no published clearance in OSM; the engine default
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

# The Singel carries the distributor profile where it crosses this strip, so its seam
# halves match whatever the prior units gave it at z = -82 and x = -470.
DISTRIBUTOR = {"Prins Hendrikkade"}
FIETSROUTE: set[str] = set()

# The through roads here are `primary` and `busway`, partly on viaducts or in underpasses at the railway: in the game they lie at street
# level (level crossings), one carriageway for each direction of the De Ruijterkade.
FLAT = {606417385, 7376158, 7376154, 605729050, 7376166, 385736152, 38572023, 360266596, 38343340, 549577661, 360266595, 801981718,
        879822417, 526583461, 1014938179, 605729047, 1014938183, 738207528, 738357507, 67498387}
# The bus road runs under the station's north roof, inside its footprint: here along the quay in front of it, then on to the Oostertoegang.
LINKS = [("De Ruijterkade", [(-279, -991), (-343, -1066), (-365, -1090), (-378, -1104), (-387, -1114), (-394, -1119), (-409, -1126), (-425, -1130), (-439, -1131), (-470, -1132), (-474, -1123)]),
         ("De Ruijterkade", [(-474, -1123), (-457, -1122), (-427, -1123), (-412, -1120), (-396, -1113), (-384, -1103), (-361, -1075), (-352, -1065), (-328, -1039), (-316, -1020)]),
         ("De Ruijterkade", [(-202, -914), (-148, -890), (-112, -894), (-50, -855), (0, -825), (26, -808), (67, -783), (122, -751), (152, -733), (205, -706), (216, -694), (222, -668)]),
         ("De Ruijterkade", [(222, -668), (234, -654), (247, -647), (256, -642), (266, -638), (275, -633), (281, -631), (286, -629), (307, -612), (314, -609)]),
         ("Oostertoegang", [(284, -568), (292, -577), (300, -584), (307, -592), (311, -600), (314, -609)])]
LINK_DECK = ("De Ruijterkade", [(281, -633.5), (310, -609.6)], 10.4)

# Indoor passages and covered courts stay out of the street graph (sealed-route defect).
SKIP_STREET_NAMES = {"Beurspassage"}


def add_way(ways, pts, width, kind, offset=0.0, name=""):
    ways.append({"pts": pts, "width": width, "kind": kind, "offset": offset, "name": name})


def is_indoor_way(tags: dict) -> bool:
    """True for ways that are not outdoor public routes: indoor halls, covered
    passages, tunnels, elevated decks (layer != 0) and underground levels. Emitting
    them as street ribbons would bury pavement inside a solid mass (the sealed-route
    defect), so they stay out of the street graph, the corridor guard and the audit.

    A bridge=yes deck with layer=1 is NOT indoor: the layer simply says the deck rises
    over water (a raised canal bridge), which is exactly what a welfbrug does. Only a
    layer!=0 deck that is not tagged bridge=yes is an elevated walkway/ramp to skip."""
    if tags.get("_building_passage"):  # a public route under a building: outdoor (gtams_passages.py)
        return False
    if tags.get("bridge") in ("yes", "movable"):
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
  relation["building"]({south},{west},{north},{east});
  way["leisure"="park"]({south},{west},{north},{east});
  way["place"="square"]({south},{west},{north},{east});
  way["area:highway"]({south},{west},{north},{east});
  way["public_transport"="platform"]({south},{west},{north},{east});
  relation["natural"="water"]({south},{west},{north},{east});
  relation["water"]({south},{west},{north},{east});
  relation["waterway"="canal"]({south},{west},{north},{east});
  relation["place"="square"]({south},{west},{north},{east});
);
out geom;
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
    """True if an emitted street centreline runs through the mass.

    Only midpoints inside the strip count: a street whose segment sits beyond a live
    bound is never emitted or rendered there (the tile grid clips at the bound), so it
    cannot swallow anything the player sees. Boundary-straddler buildings (e.g. the
    DoubleTree at MAP_X1) keep their out-of-bound wings baked whole."""
    for line_pts in centres:
        for i in range(len(line_pts) - 1):
            mx = (line_pts[i][0] + line_pts[i + 1][0]) * 0.5
            mz = (line_pts[i][1] + line_pts[i + 1][1]) * 0.5
            if not in_box(mx, mz, STRIP):
                continue
            if A01.point_in((mx, mz), pts):
                return True
    return False


def seg_dist(px, pz, a, b) -> float:
    ax, az = a
    bx, bz = b
    dx, dz = bx - ax, bz - az
    L2 = dx * dx + dz * dz
    t = 0.0 if L2 < 1e-12 else max(0.0, min(1.0, ((px - ax) * dx + (pz - az) * dz) / L2))
    return math.hypot(px - (ax + t * dx), pz - (az + t * dz))


def frontage_ok(cx, cz, streets) -> bool:
    """True when the building centroid is within FRONTAGE_M of an outdoor street
    centreline. Block-interior footprints (courtyards, gardens, yards) fail this
    and stay out of the map, per the user's light-map rule."""
    r2 = FRONTAGE_M * FRONTAGE_M
    for pts in streets:
        for i in range(len(pts) - 1):
            ax, az = pts[i]
            bx, bz = pts[i + 1]
            dx, dz = bx - ax, bz - az
            L2 = dx * dx + dz * dz
            t = 0.0 if L2 < 1e-12 else max(0.0, min(1.0, ((cx - ax) * dx + (cz - az) * dz) / L2))
            px, pz = ax + t * dx, az + t * dz
            if (cx - px) * (cx - px) + (cz - pz) * (cz - pz) <= r2:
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


BASE_BOX = (-320.0, 320.0, -340.0, 360.0)  # the rectangle base bakes (GTAMS_BASE_*); its OSM extract is much larger


def load_base_ids() -> tuple[set[int], set[int]]:
    """Split base_osm.json into what base ACTUALLY emitted vs. merely fetched.

    base bakes only inside BASE_BOX, but its OSM extract spans far beyond that box
    (z -488..655). Buildings/streets north of z = -340 or east of x = 320 were therefore
    never drawn by base, yet an id-set of the whole extract would mark them claimed.
    Recompute the emitted set with base's own acceptance rules instead of trusting ids."""
    if not os.path.exists(BASE_OSM):
        return set(), set()
    data = json.load(open(BASE_OSM))
    emitted, claimed = set(), set()
    skip_water = {74083121, 74080814}  # base deferred these to A-01; treat as not emitted
    for el in data.get("elements", []):
        if el.get("type") != "way":
            continue
        tags = el.get("tags") or {}
        eid = el["id"]
        if tags.get("bridge") in ("yes", "movable"):
            # base handles bridge ways first, with the same 20 m overlap test
            pts = line(el)
            if len(pts) >= 2 and overlaps_box(pts, BASE_BOX, 20.0):
                emitted.add(eid)
            continue
        if tags.get("highway") in STREET_W and tags.get("area") != "yes":
            pts = line(el)
            if len(pts) < 2:
                continue
            claimed.add(eid)
            # base emitted a street iff its geometry lands within 20 m of base's box
            # (base uses overlaps_map -> in_map(pad=20)); mirror that exactly.
            if overlaps_box(pts, BASE_BOX, 20.0):
                emitted.add(eid)
        elif (tags.get("natural") == "water" or tags.get("water") or tags.get("waterway") == "canal") and is_area(el):
            if eid in skip_water:
                continue
            pts = ring(el)
            if len(pts) >= 3 and abs(A01.area(pts)) >= 8 and overlaps_box(pts, BASE_BOX, 20.0):
                emitted.add(eid)
        elif "building" in tags:
            pts = ring(el)
            if len(pts) < 3 or abs(A01.area(pts)) < 12:
                continue
            cx, cz = centroid(pts)
            claimed.add(eid)
            # base keeps a building iff its centroid is inside base's box (pad 0).
            if in_box(cx, cz, BASE_BOX):
                emitted.add(eid)
    return emitted, claimed


def main() -> None:
    osm = fetch_osm()
    for el in osm["elements"]:
        t = el.get("tags") or {}
        if el["id"] in FLAT:
            t["highway"] = "tertiary"
            for k in ("layer", "tunnel", "covered"): t.pop(k, None)
    osm["elements"] = [el for el in osm["elements"] if not ("building" in (el.get("tags") or {}) and str((el.get("tags") or {}).get("layer", "0")).startswith("-"))]  # the bicycle garage under the quay
    # Public routes under buildings: open them and split the buildings they cross (tools/gtams_passages.py).
    osm = relation_buildings_as_ways(osm)  # multipolygon landmarks (Koninklijk Paleis) as building outlines
    osm = apply_building_passages(osm)
    base_emitted, base_claimed = load_base_ids()
    # Base's own record of what it emitted beats this replica of its rules (base_sources.json).
    if os.path.exists(BASE_SOURCES):
        base_emitted = set()
        for group in (json.load(open(BASE_SOURCES)).get("osm_way_ids") or {}).values():
            base_emitted.update(group)
    prior_ids = load_emitted_ids(*PRIOR_SOURCES)

    ways = []
    centres = []
    outdoor_centres = []
    guard_ways = []
    bridges = []
    waters = []
    masses = []
    skipped = []
    seam_continuations = []
    source_ways = []
    source_bridges = []
    source_waters = []
    source_masses = []

    # Collect outdoor street centrelines: this strip's streets plus any base/prior
    # street that crosses into it (fetched whole with margin). These serve both the
    # swallow guard and the frontage rule.
    #
    # guard_ways additionally collects the base/prior streets that physically cross this
    # strip but that this unit does NOT emit (they belong to another unit's seam). Their
    # corridors must join the corridor guard so a building this unit bakes is clipped
    # around a through-steeg instead of being dropped whole by the swallow guard.
    for el in osm["elements"]:
        if el.get("type") != "way":
            continue
        tags = el.get("tags", {}) or {}
        if tags.get("highway") in STREET_W and tags.get("area") != "yes":
            if is_indoor_way(tags):
                continue
            pts = line(el)
            if len(pts) >= 2 and overlaps_box(pts, STRIP, 30.0):
                outdoor_centres.append(pts)
                if el["id"] in base_emitted or el["id"] in prior_ids:
                    guard_ways.append(
                        {"pts": pts, "width": STREET_W[tags["highway"]], "offset": 0.0, "kind": 2}
                    )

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
        if el["id"] in base_emitted:
            # The baseline emitted this way inside its own bake box; anything of it that
            # reaches this strip is already drawn. Restacking would double the ribbon.
            # (base_claimed but NOT base_emitted = fetched-only, outside base's box —
            # those fall through and get emitted here instead of being dropped.)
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

    for name, pts in LINKS:
        pts = [(float(x), float(z)) for x, z in pts]
        outdoor_centres.append(pts)
        ways.extend(profile(pts, {"highway": "tertiary", "name": name}))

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
        if el["id"] in base_emitted or el["id"] in prior_ids:
            skipped.append(("bridge-prior", el["id"], tags.get("name") or ""))
            continue
        name = tags.get("name") or ""
        if name in SKIP_STREET_NAMES or not tags.get("highway"):  # a railway bridge is no street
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

    # One wide crossing = one flat deck (tools/gtams_bridges.py).
    bridges = merge_parallel_decks(bridges)

    # ---- water ----
    from gtams_waters import box_waters
    waters = box_waters(osm, STRIP, "c41", A01.xz, A01.earclip)
    source_waters = [w["id"] for w in waters]

    # No street of this strip crosses open water without a deck (locks, quay crossings): tools/gtams_bridges.py.
    bridges = cover_water_crossings(ways, waters, bridges, osm=osm)
    bridges = merge_parallel_decks(bridges)
    # The De Ruijterkade runs over the station's passages on viaducts: at street level in the game, so no deck without water under it.
    from shapely.geometry import LineString as _L
    from shapely.ops import unary_union as _U
    _w = _U([Polygon(w["pts"]).buffer(0) for w in waters])
    bridges = [b for b in bridges if _L(b["pts"]).intersection(_w).length > 3]
    bridges.append({"id": 757674011, "name": LINK_DECK[0], "pts": [tuple(map(float, q)) for q in LINK_DECK[1]], "width": LINK_DECK[2], "clear": 1.86})
    waters = []  # the IJ and its basins are one piece in the unit HARB (bake_gtams_harbour.py), so no quay wall runs through it

    # ---- masses, with the frontage rule and the corridor guard ----
    # The guard sees this unit's emitted ways AND the base/prior ways that cross the strip
    # but belong to another unit's seam, so a building is clipped around a through-steeg
    # instead of being dropped whole.
    guard_corridors, _pieces = corridor.build_corridors(ways + guard_ways)
    guard = corridor.CorridorGuard(guard_corridors)

    n_frontage_skip = 0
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
        # Centroid ownership: the west seam (x = 60) belongs to C-03 (owns x <= 60
        # inclusively) and the south seam (z = -340) to the base (owns z >= -340
        # inclusively), so this strip claims STRIP[0] < cx <= STRIP[1] and
        # STRIP[2] <= cz < STRIP[3]. North (z = -800) and east (x = 320) are live
        # bounds: a building that straddles one is baked whole (the tile grid clips
        # rendering at the bound, so extending the bound later completes the facade with
        # no seam gap). EDGE_ALLOW caps how far outside a live bound a centroid may sit;
        # the inside-touch test below keeps fully-out-of-map footprints out of the data.
        xs = [p[0] for p in pts]
        zs = [p[1] for p in pts]
        # touches_map: footprint must reach into the strip across BOTH an x-seam and a
        # z-seam (west x=60 / south z=-340), so a building entirely beyond a live bound
        # is never claimed. The centroid window above already caps how far outside the
        # live east/north bounds a straddler may sit (EDGE_ALLOW).
        # C-41: north (z = 180) and east (x = -320) are seams (claims z >= 180, x < -320); west
        # (x = -880) and south (z = 720) are the live bounds, where a straddler is baked whole if
        # its centroid is within EDGE_ALLOW.
        # C-41: north (z = 1200) is the seam with C-30 (claims z >= 1200); west (x = -1640),
        # east (x = -760) and south (z = 1680) are live bounds, where a straddler is baked whole.
        # C-41: east (x = -1640) is the seam with C-31 (claims x < -1640); north, west and south
        # are live bounds: straddlers baked whole.
        if not owns_mass(cx, cz, xs, zs, STRIP, EDGE_ALLOW):  # gtams_waters.py: seams from every built strip
            continue
        if el["id"] in base_emitted or el["id"] in prior_ids:
            skipped.append(("building-prior", el["id"], tags.get("name") or ""))
            continue
        # Frontage rule (light map): skip footprints whose centroid sits in a block
        # interior the player cannot reach — courtyards, garden courts, back yards.
        # Frontage measured from the nearest wall, not the centroid (tools/gtams_frontage.py).
        if not wall_fronts_street(pts, outdoor_centres, FRONTAGE_M):
            skipped.append(("building-interior", el["id"], tags.get("name") or ""))
            n_frontage_skip += 1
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

    masses = [m for m in masses if math.dist((m["cx"], m["cz"]), (-70.7, -835.9)) > 4]  # a kiosk inside the station's north hall
    masses = [mass for mass in masses if not any(A01.point_in((mass["cx"], mass["cz"]), water["pts"]) for water in waters)]
    from gtams_waters import dry_masses, flat_masses
    masses = flat_masses(dry_masses(masses, osm, A01.xz))

    with open(OUT, "w") as f:
        f.write("// Generated by tools/bake_gtams_c10.py. Do not edit by hand.\n")
        f.write("// C-41: east band — Prins Hendrikkade / Oosterdok north of base, between C-03 and the live bounds. OSM skeleton, frontage rule, corridor guard.\n")
        f.write(f"static const float C41_X0 = {STRIP[0]:.1f}f, C41_X1 = {STRIP[1]:.1f}f;\n")
        f.write(f"static const float C41_Z0 = {STRIP[2]:.1f}f, C41_Z1 = {STRIP[3]:.1f}f;\n\n")

        for i, w in enumerate(ways):
            f.write(fmt_pts(f"C41_WAY_{i}", w["pts"]) + "\n")
        f.write("static const GtamsWay C41_WAYS[] = {\n")
        if ways:
            for i, w in enumerate(ways):
                f.write(
                    f"    {{C41_WAY_{i}, C41_WAY_{i}_N, {w['width']:.2f}f, {w.get('offset', 0):.2f}f, {w['kind']}, \"{w.get('name', '').replace(chr(34), '')}\"}},\n"
                )
        else:
            f.write("    {nullptr, 0, 0.f, 0.f, 0, \"\"},\n")
        f.write("};\n")
        f.write(f"static const int C41_WAYS_N = {len(ways)};\n\n")

        for i, b in enumerate(bridges):
            f.write(fmt_pts(f"C41_BRIDGE_{i}", b["pts"]) + "\n")
        f.write("static const GtamsBridge C41_BRIDGES[] = {\n")
        if bridges:
            for i, b in enumerate(bridges):
                f.write(f"    {{C41_BRIDGE_{i}, C41_BRIDGE_{i}_N, {b['width']:.2f}f, {b['clear']:.2f}f}},\n")
        else:
            f.write("    {nullptr, 0, 0.f, 0.f},\n")
        f.write("};\n")
        f.write(f"static const int C41_BRIDGES_N = {len(bridges)};\n\n")

        for i, w in enumerate(waters):
            f.write(fmt_pts(f"C41_WATER_{i}", w["pts"]) + "\n")
            f.write(fmt_tris(f"C41_WATER_{i}_TRI", w["tris"]) + "\n")
        f.write("static const GtamsWater C41_WATERS[] = {\n")
        if waters:
            for i, w in enumerate(waters):
                f.write(f"    {{C41_WATER_{i}, C41_WATER_{i}_N, C41_WATER_{i}_TRI, C41_WATER_{i}_TRI_N}},\n")
        else:
            f.write("    {nullptr, 0, nullptr, 0},\n")
        f.write("};\n")
        f.write(f"static const int C41_WATERS_N = {len(waters)};\n\n")

        for i, m in enumerate(masses):
            f.write(fmt_pts(f"C41_MASS_{i}", m["pts"]) + "\n")
            f.write(fmt_tris(f"C41_MASS_{i}_TRI", m["tris"]) + "\n")
        f.write("static const GtamsMass C41_MASSES[] = {\n")
        if masses:
            for i, m in enumerate(masses):
                f.write(
                    f"    {{C41_MASS_{i}, C41_MASS_{i}_N, C41_MASS_{i}_TRI, C41_MASS_{i}_TRI_N, "
                    f"{m['h']:.2f}f, {m['cx']:.3f}f, {m['cz']:.3f}f, {m['seed']}}},\n"
                )
        else:
            f.write("    {nullptr, 0, nullptr, 0, 0.f, 0.f, 0.f, 0},\n")
        f.write("};\n")
        f.write(f"static const int C41_MASSES_N = {len(masses)};\n")

    sources = {
        "unit": "C-41",
        "part": 8,
        "origin": {"lat": A01.LAT0, "lon": A01.LON0, "note": "De Waag OSM centroid, unchanged"},
        "osm_bbox_swne": list(OSM_BBOX),
        "strip": {"x0": STRIP[0], "x1": STRIP[1], "z0": STRIP[2], "z1": STRIP[3]},
        "seams": {
            "west": "x = 60 (C-03 east edge; C-03 owns x <= 60)",
            "south": "z = -340 (base north edge; base owns z >= -340)",
            "north": "z = -800 (live MAP_Z0)",
            "east": "x = 320 (live MAP_X1)",
        },
        "frontage_rule": {"frontage_m": FRONTAGE_M, "skipped_interior": n_frontage_skip},
        "seam_continuation_way_ids": sorted(set(seam_continuations)),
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
            "East band: the hole between C-03 (west), the base (south) and the live north/east bounds, inside the live map bounds.",
            "Frontage rule (user 2026-12-29): only street-fronting buildings are baked; block-interior footprints (courtyards, gardens, yards) are skipped so the map stays light. Count logged under frontage_rule.skipped_interior.",
            "Ways already emitted by base/c01..c06 are not restacked, except seam continuations: a prior way crossing into this strip is re-emitted clipped to this strip only, meeting the prior half exactly at the seam.",
            "Prins Hendrikkade keeps the distributor profile so both seam halves at x = 60 carry the same ribbon class.",
            "Indoor, covered, tunnel and elevated ways stay out of the street graph (sealed-route defect).",
            "Masses use the corridor guard: footprints are clipped away from public way corridors and dropped when mostly corridor.",
            "Swallow guard: no street centreline may sit inside a mass.",
            "Visual references: real Oosterdok geography — Prins Hendrikkade east of Centraal, Geldersekaade canal blocks, steeg network between blocks (OSM ways listed above).",
        ],
    }
    with open(SOURCES, "w") as f:
        json.dump(sources, f, indent=2)
        f.write("\n")

    # ---- re-audit baked output: no way centre may sit inside a mass ----
    audit_ways = [{"pts": w["pts"], "width": w["width"], "offset": w.get("offset", 0.0), "kind": w["kind"], "name": w.get("name")} for w in ways]
    audit_masses = [{"poly": Polygon(m["pts"]), "id": m["id"]} for m in masses]
    bad = corridor.audit(audit_ways, audit_masses, label=" C-41")

    xs = [p[0] for group in (ways, bridges) for item in group for p in item["pts"]]
    zs = [p[1] for group in (ways, bridges) for item in group for p in item["pts"]]
    if masses:
        xs.extend(m["cx"] for m in masses)
        zs.extend(m["cz"] for m in masses)
    print(f"wrote {OUT}")
    from gtams_heights import fix as fix_heights
    fix_heights(["c41"])
    print(f"ways {len(ways)} bridges {len(bridges)} waters {len(waters)} masses {len(masses)}")
    print(f"frontage rule skipped {n_frontage_skip} interior footprints")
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
