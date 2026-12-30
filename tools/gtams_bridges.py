"""Shared bridge post-processing for the GTAms strip bakers.

OSM draws one wide road bridge as several parallel `bridge=yes` ways: the carriageway, the tram
track, a service lane and a footway on each side. Baked one by one, each becomes its own arched
deck: the arches overlap, their crowns disagree, the ground query snaps between them (false
floors, falls into the canal) and every deck draws side walls and rails through the middle of
the crossing. The Stationsplein bridge west of Centraal and the Sint Nicolaasbrug in front of it
were both like that. Hand-editing the generated data fixed them once, then the next re-bake
silently put them back.

merge_parallel_decks() runs in the baker, so the fix is part of every bake. Decks that run the
same way (within ANGLE_DEG), touch or overlap side by side (gap <= GAP_M) and share most of their
length (>= OVERLAP_FRAC of the shorter) are replaced by ONE flat deck covering their union. Outer
rails stay; nothing runs through the middle.
"""
from __future__ import annotations

import math

from shapely.geometry import LineString, Polygon

ANGLE_DEG = 12.0      # parallel enough to be lanes of one crossing
GAP_M = 3.0           # side-by-side decks closer than this are one structure (Sint Nicolaasbrug: 2.78 m slots)
OVERLAP_FRAC = 0.5    # share at least half the shorter deck's length
STRAIGHT_M = 1.5      # only near-straight decks merge (bent tram lanes deviate 1.1 m over 33 m)
ABSORB_FRAC = 0.6
OVERLAP_MERGED = 0.3  # merged decks sharing more than this of the smaller one's area are one structure     # a deck this much inside a merged crossing (e.g. a sideways connector) is part of it

# A flat deck: the engine's arch is end + (crown - end) * sin(u * pi) with
# crown = WATER_Y + clear + GTAMS_BRIDGE_DECK and end = 0.08 (src/gtams/query.inc).
# WATER_Y = -2.2, GTAMS_BRIDGE_DECK = 0.42, so clear = 1.86 puts the crown at the ends: flat.
FLAT_CLEAR = 0.08 + 2.2 - 0.42


def _chord(pts):
    (ax, az), (bx, bz) = pts[0], pts[-1]
    L = math.hypot(bx - ax, bz - az)
    return (ax, az), ((bx - ax) / L, (bz - az) / L) if L > 1e-6 else (1.0, 0.0), L


def _straight(pts) -> bool:
    a, d, L = _chord(pts)
    if L < 1e-6:
        return False
    for x, z in pts[1:-1]:
        if abs((x - a[0]) * -d[1] + (z - a[1]) * d[0]) > STRAIGHT_M:
            return False
    return True


def _frame(b, axis_o, axis_d):
    """Deck b in the (t along, s across) frame of an axis: t-interval and s-interval."""
    n = (-axis_d[1], axis_d[0])
    ts = [(x - axis_o[0]) * axis_d[0] + (z - axis_o[1]) * axis_d[1] for x, z in b["pts"]]
    mx = sum(p[0] for p in b["pts"]) / len(b["pts"])
    mz = sum(p[1] for p in b["pts"]) / len(b["pts"])
    s = (mx - axis_o[0]) * n[0] + (mz - axis_o[1]) * n[1]
    hw = b["width"] * 0.5
    return (min(ts), max(ts)), (s - hw, s + hw)


def _related(a, b) -> bool:
    oa, da, La = _chord(a["pts"])
    ob, db, Lb = _chord(b["pts"])
    if La < 2.0 or Lb < 2.0:
        return False
    cosang = abs(da[0] * db[0] + da[1] * db[1])
    if cosang < math.cos(math.radians(ANGLE_DEG)):
        return False
    (ta, sa) = _frame(a, oa, da)
    (tb, sb) = _frame(b, oa, da)
    gap = max(sa[0], sb[0]) - min(sa[1], sb[1])  # > 0: lateral gap; < 0: overlap
    if gap > GAP_M:
        return False
    along = min(ta[1], tb[1]) - max(ta[0], tb[0])
    return along >= OVERLAP_FRAC * min(ta[1] - ta[0], tb[1] - tb[0])


def _area_to_deck(b: dict) -> dict:
    """A closed bridge ring (OSM `area=yes` footprint) is the deck outline, not a lane. Baked as a
    line it became a ring-shaped ribbon with rails all round, cutting across the walking surface.
    Turn it into one straight deck: the long axis of its rotated bounding rectangle."""
    rect = Polygon(b["pts"]).minimum_rotated_rectangle
    c = list(rect.exterior.coords)[:4]
    e1, e2 = math.dist(c[0], c[1]), math.dist(c[1], c[2])
    if e1 >= e2:
        a, bb, w = ((c[1][0] + c[2][0]) / 2, (c[1][1] + c[2][1]) / 2), ((c[0][0] + c[3][0]) / 2, (c[0][1] + c[3][1]) / 2), e2
    else:
        a, bb, w = ((c[0][0] + c[1][0]) / 2, (c[0][1] + c[1][1]) / 2), ((c[2][0] + c[3][0]) / 2, (c[2][1] + c[3][1]) / 2), e1
    return {**b, "pts": [a, bb], "width": round(w, 2), "area": True}


def _closed(pts) -> bool:
    return len(pts) > 3 and math.dist(pts[0], pts[-1]) < 0.1


def merge_parallel_decks(bridges: list[dict], log=print) -> list[dict]:
    """Return bridges with each crossing's pieces replaced by one flat deck.

    Each bridge is a dict with "pts" (list of (x, z)), "width", "clear", "id", "name".
    Closed rings (OSM bridge areas) become straight footprint decks first. Parallel pieces that
    touch or sit within GAP_M side by side merge into one flat deck over their union; any other
    deck lying mostly inside a merged crossing (a sideways connector) is absorbed into it.
    Order is kept: a merged deck takes the slot of its first member. Others are untouched.
    """
    bridges = [_area_to_deck(b) if _closed(b["pts"]) else b for b in bridges]
    n = len(bridges)
    parent = list(range(n))

    def find(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i

    straight = [_straight(b["pts"]) for b in bridges]
    for i in range(n):
        for j in range(i + 1, n):
            if straight[i] and straight[j] and _related(bridges[i], bridges[j]):
                parent[find(i)] = find(j)

    groups: dict[int, list[int]] = {}
    for i in range(n):
        groups.setdefault(find(i), []).append(i)

    out, done = [], set()
    for i in range(n):
        g = groups[find(i)]
        if len(g) == 1:
            out.append(bridges[i])
            continue
        if i in done:
            continue
        done.update(g)
        members = [bridges[k] for k in g]
        # Axis: length-weighted mean direction, signs aligned to the longest member.
        ref = max(members, key=lambda b: _chord(b["pts"])[2])
        _, rd, _ = _chord(ref["pts"])
        sx = sz = 0.0
        for b in members:
            _, d, L = _chord(b["pts"])
            if d[0] * rd[0] + d[1] * rd[1] < 0:
                d = (-d[0], -d[1])
            sx += d[0] * L
            sz += d[1] * L
        k = math.hypot(sx, sz)
        ad = (sx / k, sz / k)
        ao = (sum(p[0] for b in members for p in b["pts"]) / sum(len(b["pts"]) for b in members),
              sum(p[1] for b in members for p in b["pts"]) / sum(len(b["pts"]) for b in members))
        t0 = s0 = math.inf
        t1 = s1 = -math.inf
        for b in members:
            (ta, sa) = _frame(b, ao, ad)
            t0, t1 = min(t0, ta[0]), max(t1, ta[1])
            s0, s1 = min(s0, sa[0]), max(s1, sa[1])
        nrm = (-ad[1], ad[0])
        sm = (s0 + s1) * 0.5
        a = (ao[0] + ad[0] * t0 + nrm[0] * sm, ao[1] + ad[1] * t0 + nrm[1] * sm)
        b = (ao[0] + ad[0] * t1 + nrm[0] * sm, ao[1] + ad[1] * t1 + nrm[1] * sm)
        names = sorted({m["name"] for m in members if m.get("name") and m["name"] != "BRIDGE"})
        merged = {
            "id": members[0]["id"],
            "ids": [m["id"] for m in members],
            "name": names[0] if names else "BRIDGE",
            "pts": [a, b],
            "width": round(s1 - s0, 2),
            "clear": FLAT_CLEAR,
            "merged": len(members),
        }
        log(f"  bridge merge: {len(members)} parallel decks {sorted(set(merged['ids']), key=str)} -> one flat deck "
            f"'{merged['name']}' {t1 - t0:.1f} m x {s1 - s0:.1f} m at ({(a[0] + b[0]) / 2:.1f},{(a[1] + b[1]) / 2:.1f})")
        out.append(merged)
    # Overlapping crossings: two merged decks that share > OVERLAP_MERGED of the smaller one's area
    # are one structure whose lane groups meet at an angle (Muntplein, a bridge square). Combine
    # them along the larger deck's axis; repeat until stable.
    changed = True
    while changed:
        changed = False
        merged_ix = [i for i, m in enumerate(out) if m.get("merged")]
        for ia in range(len(merged_ix)):
            for ib in range(ia + 1, len(merged_ix)):
                A, B = out[merged_ix[ia]], out[merged_ix[ib]]
                pa, pb = Polygon(_rect(A)), Polygon(_rect(B))
                inter = pa.intersection(pb).area
                if inter <= OVERLAP_MERGED * min(pa.area, pb.area):
                    continue
                big, small = (A, B) if pa.area >= pb.area else (B, A)
                (ax, az), (bx, bz) = big["pts"][0], big["pts"][-1]
                L = math.hypot(bx - ax, bz - az)
                d = ((bx - ax) / L, (bz - az) / L)
                nrm = (-d[1], d[0])
                o = ((ax + bx) / 2, (az + bz) / 2)
                corners = _rect(A) + _rect(B)
                ts = [(x - o[0]) * d[0] + (z - o[1]) * d[1] for x, z in corners]
                ss = [(x - o[0]) * nrm[0] + (z - o[1]) * nrm[1] for x, z in corners]
                t0, t1, s0, s1 = min(ts), max(ts), min(ss), max(ss)
                sm = (s0 + s1) / 2
                big = dict(big)
                big["pts"] = [(o[0] + d[0] * t0 + nrm[0] * sm, o[1] + d[1] * t0 + nrm[1] * sm),
                              (o[0] + d[0] * t1 + nrm[0] * sm, o[1] + d[1] * t1 + nrm[1] * sm)]
                big["width"] = round(s1 - s0, 2)
                big["ids"] = sorted(set(A.get("ids", [A["id"]])) | set(B.get("ids", [B["id"]])))
                big["merged"] = A["merged"] + B["merged"]
                log(f"  bridge merge: overlapping crossings '{A['name']}' + '{B['name']}' -> one deck {t1 - t0:.1f} m x {s1 - s0:.1f} m")
                keep_at = min(merged_ix[ia], merged_ix[ib])
                drop_at = max(merged_ix[ia], merged_ix[ib])
                out[keep_at] = big
                out.pop(drop_at)
                changed = True
                break
            if changed:
                break
    # Sideways connectors: a deck mostly inside a merged crossing's footprint belongs to it. Left
    # in, it is its own arch with rails across the merged deck (the "barricades").
    shells = [Polygon(_rect(m)).buffer(1.0) for m in out if m.get("merged")]
    kept = []
    for b in out:
        if not b.get("merged") and shells:
            line = LineString(b["pts"])
            if line.length > 0 and any(line.intersection(sh).length >= ABSORB_FRAC * line.length for sh in shells):
                log(f"  bridge absorb: deck {b.get('id')} ({line.length:.1f} m) lies inside a merged crossing")
                continue
        kept.append(b)
    return kept


def _rect(b):
    (ax, az), (bx, bz) = b["pts"][0], b["pts"][-1]
    L = math.hypot(bx - ax, bz - az)
    nx, nz = -(bz - az) / L * b["width"] * .5, (bx - ax) / L * b["width"] * .5
    return [(ax + nx, az + nz), (bx + nx, bz + nz), (bx - nx, bz - nz), (ax - nx, az - nz)]


def cover_water_crossings(ways, waters, bridges, log=print, min_len=0.02, land=1.5, osm=None):  # any wet stretch: a 0.38 m sliver of lock chamber still dropped a wheel to the canal bed
    """No street of this strip may cross open water without a deck.

    OSM maps locks (Heiligewegssluis, Sint Antoniesluis...) and some quay crossings as lock /
    structure ways, not bridge=yes, so no deck was baked and vehicles fell to the canal bed. For
    every stretch of this strip's way centrelines that lies inside a water polygon and outside
    every existing deck, add a flat deck along it (extended `land` m onto each quay), wide enough
    for the way. Run merge_parallel_decks() afterwards to unify neighbours.
    ways: dicts with pts/width/offset; waters: dicts with pts; bridges: the deck dicts (pts, width).
    Returns the new deck list (existing decks first, unchanged)."""
    from shapely.geometry import LineString, Polygon
    from shapely.ops import unary_union
    wat = [Polygon(w["pts"]).buffer(0) for w in waters if w.get("pts") and len(w["pts"]) >= 3]
    # A street can cross water another strip owns (the Singel at Heiligewegssluis): read every water
    # ring in the baker's extract too, not only the waters this strip emitted.
    if osm is not None:
        from importlib.machinery import SourceFileLoader
        import os
        a01 = SourceFileLoader("bake_gtams_a01", os.path.join(os.path.dirname(os.path.abspath(__file__)), "bake_gtams_a01.py")).load_module()
        for e in osm.get("elements", []):
            t = e.get("tags") or {}
            if e.get("type") == "way" and e.get("geometry") and (t.get("natural") == "water" or t.get("water") or t.get("waterway") in ("canal", "river", "riverbank")):
                ring = [a01.xz(p["lat"], p["lon"]) for p in e["geometry"]]
                if len(ring) >= 4 and abs(ring[0][0] - ring[-1][0]) < .1 and abs(ring[0][1] - ring[-1][1]) < .1:
                    wat.append(Polygon(ring).buffer(0))
    if not wat:
        return bridges
    water = unary_union(wat)
    decks = unary_union([LineString(b["pts"]).buffer(b["width"] * 0.5 + 0.3, cap_style="flat") for b in bridges if len(b["pts"]) >= 2]) if bridges else None
    out, added = list(bridges), 0
    for w in ways:
        if abs(w.get("offset", 0.0)) > 0.01 or len(w["pts"]) < 2:
            continue  # centrelines only; the sidewalk ribbons ride on the same deck
        line = LineString(w["pts"])
        wet = line.intersection(water)
        if decks is not None:
            wet = wet.difference(decks)
        for g in getattr(wet, "geoms", [wet]):
            if g.is_empty or g.geom_type != "LineString" or g.length < min_len:
                continue
            (ax, az), (bx, bz) = g.coords[0], g.coords[-1]
            L = math.hypot(bx - ax, bz - az)
            if L < 1e-3:
                continue
            ux, uz = (bx - ax) / L, (bz - az) / L
            pts = [(ax - ux * land, az - uz * land), (bx + ux * land, bz + uz * land)]
            out.append({"id": f"cover:{w.get('name') or 'way'}", "name": w.get("name") or "BRIDGE", "pts": pts,
                        "width": max(w["width"] + 1.0, 3.0), "clear": FLAT_CLEAR, "cover": True})
            added += 1
    if added:
        log(f"  water crossings: {added} uncovered stretches got a flat deck")
    return out
