"""Building relations (multipolygons) for the strip bakers.

Big landmarks are often mapped in OSM not as a building way but as a `type=multipolygon`
relation with `building=*` (outer ring(s) plus inner courtyards). The bakers only ever fetched
and read building WAYS, so these were silently missing: the Koninklijk Paleis on Dam
(relation 3580875) never existed in the game.

relation_buildings_as_ways(osm) turns every building relation in an Overpass `out geom` result
into ordinary building way elements, one per outer ring (member ways joined end to end), with
the relation's tags. Inner rings (courtyards) are filled: they are not public space. The element
id is the NEGATED relation id, so it can never collide with a way id in sources files.

Bakers: add `relation["building"](bbox);` to the Overpass query (with `out geom`) and call this
right after fetch_osm(), before apply_building_passages().
"""
from __future__ import annotations

import math


def _key(p):
    return (round(p["lat"], 7), round(p["lon"], 7))


def _join(segments):
    """Join member way geometries (lists of {lat, lon}) into closed rings."""
    segs = [list(s) for s in segments if len(s) >= 2]
    rings = []
    while segs:
        ring = segs.pop(0)
        changed = True
        while _key(ring[0]) != _key(ring[-1]) and changed:
            changed = False
            for i, s in enumerate(segs):
                if _key(s[0]) == _key(ring[-1]):
                    ring += s[1:]
                elif _key(s[-1]) == _key(ring[-1]):
                    ring += list(reversed(s))[1:]
                elif _key(s[-1]) == _key(ring[0]):
                    ring = s[:-1] + ring
                elif _key(s[0]) == _key(ring[0]):
                    ring = list(reversed(s))[:-1] + ring
                else:
                    continue
                segs.pop(i)
                changed = True
                break
        if len(ring) >= 4 and _key(ring[0]) == _key(ring[-1]):
            rings.append(ring)
    return rings


def relation_buildings_as_ways(osm: dict, log=print) -> dict:
    out = []
    n_rel = n_rings = 0
    for e in osm.get("elements", []):
        t = e.get("tags") or {}
        if e.get("type") == "relation" and "building" in t and t.get("type") == "multipolygon":
            outers = [m.get("geometry") or [] for m in e.get("members", []) if m.get("type") == "way" and m.get("role", "outer") in ("outer", "")]
            rings = _join(outers)
            if rings:
                n_rel += 1
            for k, ring in enumerate(rings):
                n_rings += 1
                out.append({"type": "way", "id": -int(e["id"]) * 10 - k if len(rings) > 1 else -int(e["id"]),
                            "tags": {kk: v for kk, v in t.items() if kk != "type"}, "geometry": ring, "_relation": e["id"]})
    if not out:
        return osm
    osm = dict(osm)
    osm["elements"] = list(osm.get("elements", [])) + out
    log(f"  building relations: {n_rel} turned into {n_rings} building outlines")
    return osm


def add_building_relations(osm: dict, cache_path: str, bbox, log=print) -> dict:
    """For bakers whose cached extract predates relation support: fetch ONLY the building
    relations of the same bbox into their own cache file (so the original extract, and every
    building way in it, stays byte-identical), then add them as building outlines.
    bbox = (south, west, north, east), the baker's OSM_BBOX."""
    import json, os, urllib.parse, urllib.request
    south, west, north, east = bbox
    stamp = f"{south:.4f},{west:.4f},{north:.4f},{east:.4f}"
    data = None
    if os.path.exists(cache_path):
        data = json.load(open(cache_path))
        if data.get("gtams_bbox") != stamp:
            data = None
    if data is None:
        q = f'[out:json][timeout:120];relation["building"]({south},{west},{north},{east});out geom;'
        req = urllib.request.Request("https://overpass-api.de/api/interpreter", data=urllib.parse.urlencode({"data": q}).encode(),
                                     headers={"User-Agent": "gtams-map-tool"})
        data = json.load(urllib.request.urlopen(req, timeout=180))
        data["gtams_bbox"] = stamp
        with open(cache_path, "w") as f:
            json.dump(data, f)
    # A relation already in the extract counts only if it carries member geometry: extracts fetched
    # with `out geom tags` hold building relations as bare tags, which is why they never baked.
    def _geo(e):
        return any(m.get("geometry") for m in e.get("members", []))
    have = {e["id"] for e in osm.get("elements", []) if e.get("type") == "relation" and _geo(e)}
    extra = [e for e in data.get("elements", []) if e.get("type") == "relation" and e["id"] not in have]
    drop = {e["id"] for e in extra}
    osm = dict(osm)
    osm["elements"] = [e for e in osm.get("elements", []) if not (e.get("type") == "relation" and e["id"] in drop)] + extra
    return relation_buildings_as_ways(osm, log=log)

