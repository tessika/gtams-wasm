"""Building passages (tunnel/covered = building_passage) for the strip bakers.

Amsterdam is full of public routes that run UNDER a building: Dirk van Hasseltssteeg,
Beurspassage, a stretch of Nieuwendijk, Hasselaerssteeg... The bakers used to drop every such
way as "indoor" but keep the building on top, so each passage became a solid wall and both
streets dead-ended (the player got stuck between Nieuwendijk and Damrak).

apply_building_passages() runs on the cached OSM before a baker's loops:
  * every walkable building_passage way gets tags["_building_passage"] = "yes"; the bakers'
    is_indoor_way() returns False for it, so it is emitted and joins the street graph;
  * every building it crosses is split along the passage corridor into its remaining pieces;
    each piece becomes its own element (same id and tags), so the baker keeps ALL of them. The
    corridor guard alone would keep only the largest piece and leave a hole.
Passages inside the Centraal station shell (its pedestrian tunnels) are left alone for the
station redesign.
"""
from __future__ import annotations

import copy
import math
import os
from importlib.machinery import SourceFileLoader

from shapely.geometry import LineString, Polygon
from shapely.ops import unary_union

_A01 = SourceFileLoader("bake_gtams_a01", os.path.join(os.path.dirname(os.path.abspath(__file__)), "bake_gtams_a01.py")).load_module()
DEFAULT_WIDTH = 3.0  # passage width when OSM gives none
MIN_PIECE = 6.0      # m2: smaller leftovers of a cut building are dropped
STATION_KINDS = ("train_station", "transportation")


def _scales():
    lat0 = math.radians(_A01.LAT0)
    mlat = 111132.92 - 559.82 * math.cos(2 * lat0)
    mlon = 111412.84 * math.cos(lat0) - 93.5 * math.cos(3 * lat0)
    return mlat, mlon


def _to_latlon(x: float, z: float) -> dict:
    mlat, mlon = _scales()
    return {"lat": _A01.LAT0 - z / mlat, "lon": _A01.LON0 + x / mlon}


def is_passage(tags: dict) -> bool:
    return bool(tags.get("highway")) and "building_passage" in (tags.get("tunnel"), tags.get("covered"))


def _width(tags: dict) -> float:
    try:
        return max(2.0, float(str(tags.get("width", "")).split()[0]))
    except (ValueError, IndexError):
        return DEFAULT_WIDTH


def apply_building_passages(osm: dict, log=print) -> dict:
    els = osm.get("elements", [])
    stations = []
    for e in els:
        t = e.get("tags") or {}
        if e.get("type") == "way" and t.get("building") in STATION_KINDS and e.get("geometry"):
            ring = _A01.ring_from_way(e)
            if len(ring) >= 3:
                stations.append(Polygon(ring).buffer(0))
    station = unary_union(stations) if stations else None
    corridors = []
    for e in els:
        t = e.get("tags") or {}
        if e.get("type") != "way" or not e.get("geometry") or not is_passage(t):
            continue
        pts = [_A01.xz(p["lat"], p["lon"]) for p in e["geometry"]]
        if len(pts) < 2:
            continue
        line = LineString(pts)
        if station is not None and line.intersection(station).length > 0.5 * line.length:
            continue  # a station tunnel: left for the Centraal redesign
        e["tags"] = dict(t, _building_passage="yes")  # bakers' is_indoor_way() lets these through
        corridors.append(line.buffer(_width(t) * 0.5, cap_style="flat"))
    if not corridors:
        return osm
    cut = unary_union(corridors)
    out, n_split = [], 0
    for e in els:
        t = e.get("tags") or {}
        if e.get("type") != "way" or "building" not in t or t.get("building") in STATION_KINDS or not e.get("geometry"):
            out.append(e)
            continue
        ring = _A01.ring_from_way(e)
        if len(ring) < 3:
            out.append(e)
            continue
        poly = Polygon(ring).buffer(0)
        if poly.is_empty or not poly.intersects(cut) or poly.intersection(cut).area < 0.5:
            out.append(e)
            continue
        rest = poly.difference(cut)
        pieces = [g for g in getattr(rest, "geoms", [rest]) if g.geom_type == "Polygon" and g.area >= MIN_PIECE]
        n_split += 1
        for k, g in enumerate(pieces):
            ne = copy.deepcopy(e)
            coords = list(g.exterior.coords)
            ne["geometry"] = [_to_latlon(x, z) for x, z in coords]
            ne["_passage_piece"] = k
            out.append(ne)
    osm = dict(osm)
    osm["elements"] = out
    log(f"  building passages: {len(corridors)} opened, {n_split} buildings split along them")
    return osm
