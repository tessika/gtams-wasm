"""Shared frontage test for the strip bakers (the user's light-map rule).

A building belongs in the map when it fronts an outdoor street: its nearest WALL lies within
FRONTAGE_M of a street centreline. The first version measured from the building's centroid,
which threw away every large, deep building whose facade is on the street but whose centre is
30-40 m back (Rokin's east side lost three). Courtyard and yard buildings, whose nearest wall is
behind the front row, still fail this test and stay out.
"""
from __future__ import annotations

import math


def _seg_d2(px, pz, ax, az, bx, bz) -> float:
    dx, dz = bx - ax, bz - az
    L2 = dx * dx + dz * dz
    t = 0.0 if L2 < 1e-12 else max(0.0, min(1.0, ((px - ax) * dx + (pz - az) * dz) / L2))
    qx, qz = ax + t * dx, az + t * dz
    return (px - qx) ** 2 + (pz - qz) ** 2


def wall_fronts_street(poly, streets, frontage_m: float) -> bool:
    """True when any wall of poly (its vertices and edge samples) is within frontage_m of a
    street centreline in streets (list of point lists)."""
    r2 = frontage_m * frontage_m
    samples = []
    n = len(poly)
    for i in range(n):
        (ax, az), (bx, bz) = poly[i], poly[(i + 1) % n]
        L = math.hypot(bx - ax, bz - az)
        k = max(1, int(L / 2.0))
        for j in range(k):
            samples.append((ax + (bx - ax) * j / k, az + (bz - az) * j / k))
    for pts in streets:
        for i in range(len(pts) - 1):
            (ax, az), (bx, bz) = pts[i], pts[i + 1]
            for px, pz in samples:
                if _seg_d2(px, pz, ax, az, bx, bz) <= r2:
                    return True
    return False
