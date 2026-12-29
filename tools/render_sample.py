#!/usr/bin/env python3
"""Render baked GTAMS geometry to PNG for visual approval of building efforts.

This is a validation aid: it reads the generated *_data.inc tables (masses, ways,
waters, bridges) and draws a top-down plan of a chosen region so a strip can be
eyeballed — street ribbons, canal ring, building footprints, seams — before (or
without) walking it in the engine. It does NOT replace the in-engine view; it is
the fast "show me what you built" sample the approval flow asks for.

Usage:
  python3 tools/render_sample.py --unit c04 --out tmp/c04_plan.png
  python3 tools/render_sample.py --region -560 -380 -800 -230 --out tmp/region.png
  python3 tools/render_sample.py --all-units --out tmp/all.png   # every unit overview

Units are matched against src/gtams/<unit>_data.inc. The parser is regex-based and
tolerant of the generated formatting; it only needs the vertex rings and the table
rows (name/width/offset/kind for ways; height for masses).
"""
from __future__ import annotations

import argparse
import glob
import math
import os
import re

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.collections import PolyCollection, LineCollection
from matplotlib.patches import Polygon as MplPolygon
from matplotlib.collections import PatchCollection

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
DATA = os.path.join(ROOT, "src", "gtams")
TMP = os.path.join(ROOT, "tmp")

# Way kinds -> (colour, linewidth scale). Mirrors the engine's ribbon classes.
KIND_COLOR = {
    0: ("#7a6a58", 1.0),  # quiet brick carriageway
    1: ("#b03a2e", 0.9),  # red bike path
    2: ("#9a948a", 0.7),  # sidewalk / steeg
    3: ("#4a4a52", 1.2),  # asphalt distributor
    4: ("#c0392b", 0.8),  # fietsroute shared
}
WATER_COLOR = "#3f6f8f"
MASS_COLOR = "#8d5b43"
MASS_TALL = "#6f6a62"
BRIDGE_COLOR = "#c8b89a"


def read_rings(src, prefix):
    """Return {ring_name: [(x,z),...]} for every `static const vec2 <prefix>_<i>[]`."""
    out = {}
    for m in re.finditer(r"static const vec2 " + prefix + r"_(\d+)\[\]\s*=\s*\{(.*?)\};", src, re.S):
        pts = [(float(a), float(b)) for a, b in re.findall(r"\{\s*(-?[\d.]+)f?\s*,\s*(-?[\d.]+)f?\s*\}", m.group(2))]
        if len(pts) >= 2:
            out[int(m.group(1))] = pts
    return out


def load_unit(unit):
    """Parse one <unit>_data.inc into ways/waters/bridges/masses lists."""
    path = os.path.join(DATA, unit + "_data.inc")
    if not os.path.exists(path):
        raise SystemExit(f"no data file for unit '{unit}': {path}")
    src = open(path, encoding="utf-8").read()
    U = unit.upper()

    way_rings = read_rings(src, U + "_WAY")
    water_rings = read_rings(src, U + "_WATER")
    bridge_rings = read_rings(src, U + "_BRIDGE")
    mass_rings = read_rings(src, U + "_MASS")

    # Bounds
    bounds = None
    mb = re.search(r"static const float " + U + r"_X0 = (-?[\d.]+)f, " + U + r"_X1 = (-?[\d.]+)f;\s*"
                   r"static const float " + U + r"_Z0 = (-?[\d.]+)f, " + U + r"_Z1 = (-?[\d.]+)f;", src)
    if mb:
        bounds = tuple(float(g) for g in mb.groups())

    ways = []
    for m in re.finditer(r"\{" + U + r"_WAY_(\d+),\s*" + U + r"_WAY_\d+_N,\s*([\d.]+)f,\s*([-\d.]+)f,\s*(\d+),\s*\"([^\"]*)\"\}", src):
        i, w, off, kind, name = int(m.group(1)), float(m.group(2)), float(m.group(3)), int(m.group(4)), m.group(5)
        if i in way_rings:
            ways.append((way_rings[i], w, off, kind, name))

    waters = [water_rings[i] for i in range(len(water_rings))] if water_rings else []
    # waters table references ring names; collect whichever rings exist
    waters = list(water_rings.values())

    bridges = []
    for m in re.finditer(r"\{" + U + r"_BRIDGE_(\d+),\s*" + U + r"_BRIDGE_\d+_N,\s*([\d.]+)f,\s*([\d.]+)f\s*\}", src):
        i, w, clear = int(m.group(1)), float(m.group(2)), float(m.group(3))
        if i in bridge_rings:
            bridges.append((bridge_rings[i], w, clear))

    masses = []
    for m in re.finditer(r"\{" + U + r"_MASS_(\d+),\s*" + U + r"_MASS_\d+_N,[^,]+,[^,]+,\s*([\d.]+)f,\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*(\d+)", src):
        i, h, cx, cz, seed = int(m.group(1)), float(m.group(2)), float(m.group(3)), float(m.group(4)), int(m.group(5))
        if i in mass_rings:
            masses.append((mass_rings[i], h, cx, cz, seed))

    return {"unit": unit, "bounds": bounds, "ways": ways, "waters": waters, "bridges": bridges, "masses": masses}


def draw(ax, data, region=None, title=None):
    x0, x1, z0, z1 = region if region else (data["bounds"] or (-600, 400, -900, 400))
    # waters first (under everything)
    for ring in data["waters"]:
        if len(ring) < 3:
            continue
        cx = sum(p[0] for p in ring) / len(ring)
        cz = sum(p[1] for p in ring) / len(ring)
        if not (x0 - 50 <= cx <= x1 + 50 and z0 - 50 <= cz <= z1 + 50):
            continue
        ax.add_patch(MplPolygon(ring, closed=True, facecolor=WATER_COLOR, edgecolor="none", alpha=0.9, zorder=1))
    # building masses, shaded by height
    for ring, h, cx, cz, seed in data["masses"]:
        if not (x0 - 20 <= cx <= x1 + 20 and z0 - 20 <= cz <= z1 + 20):
            continue
        col = MASS_TALL if h >= 30 else MASS_COLOR
        ax.add_patch(MplPolygon(ring, closed=True, facecolor=col, edgecolor="#5a3a2a", linewidth=0.3, alpha=0.95, zorder=3))
    # bridges
    for ring, w, clear in data["bridges"]:
        ax.plot([p[0] for p in ring], [p[1] for p in ring], color=BRIDGE_COLOR, linewidth=max(1.5, w * 0.5), zorder=4, solid_capstyle="round")
    # street ways on top
    for ring, w, off, kind, name in data["ways"]:
        col, lw = KIND_COLOR.get(kind, ("#888888", 0.8))
        ax.plot([p[0] for p in ring], [p[1] for p in ring], color=col, linewidth=max(0.6, lw * max(0.8, w * 0.35)), zorder=5, solid_capstyle="round")
    ax.set_xlim(x0, x1)
    ax.set_ylim(z1, z0)  # z grows south -> invert so north is up
    ax.set_aspect("equal")
    ax.set_facecolor("#1c1e22")
    ax.grid(True, color="#2c2f35", linewidth=0.4, alpha=0.6)
    ax.tick_params(colors="#8a8f98", labelsize=7)
    for s in ax.spines.values():
        s.set_color("#3a3d44")
    if title:
        ax.set_title(title, color="#e8e8e8", fontsize=11, pad=8)
    return ax


def draw3d(ax, data, az=38.0, elev=30.0, zoom=1.0, cx=None, cz=None, radius=None, title=None):
    """Street bird's-eye: extrude every mass to its OSM height and draw with a painter's
    algorithm (far faces first), flat-shaded by face normal. Street ribbons and water
    are drawn on the ground plane under the buildings. Pure matplotlib — no deps."""
    azr = math.radians(az)
    er = math.radians(elev)
    # camera basis: look direction d, right r, up u (world: x east, z south, y up)
    d = (math.cos(er) * math.sin(azr), -math.sin(er), math.cos(er) * math.cos(azr))  # from camera toward scene
    r = (math.cos(azr), 0.0, math.sin(azr))
    u = (-math.sin(er) * math.sin(azr), math.cos(er), -math.sin(er) * math.cos(azr))
    light = (math.sin(azr + 2.4) * .6, .75, math.cos(azr + 2.4) * .6)
    ln = math.sqrt(sum(c * c for c in light))
    light = tuple(c / ln for c in light)

    # view centre: explicit cx/cz, or region centre, or unit bounds centre
    if cx is None:
        b = data["bounds"] or (-600, 400, -900, 400)
        cx, cz = (b[0] + b[1]) / 2, (b[2] + b[3]) / 2
    if radius is None:
        b = data["bounds"] or (-600, 400, -900, 400)
        radius = max(b[1] - b[0], b[3] - b[2]) * .62

    def proj(x, y, z):
        px = (x - cx) * r[0] + (z - cz) * r[2]
        py = (x - cx) * u[0] + y * u[1] + (z - cz) * u[2]
        depth = (x - cx) * d[0] + (y - .0) * d[1] + (z - cz) * d[2]
        return px, py, depth

    # ground quad (water + street ribbons are drawn flat, then sorted with buildings by depth)
    polys, cols, zs = [], [], []

    def add_flat(ring, color, lift=0.02):
        pts = [proj(x, lift, z) for x, z in ring]
        polys.append([(p[0], p[1]) for p in pts])
        cols.append(color)
        zs.append(sum(p[2] for p in pts) / len(pts))

    for ring in data["waters"]:
        if len(ring) >= 3:
            add_flat(ring, WATER_COLOR, 0.0)
    for ring, w, off, kind, name in data["ways"]:
        col, lw = KIND_COLOR.get(kind, ("#888888", 1.0))
        # ribbon: thicken the centreline by width/2 along its normal, one quad per segment
        for i in range(len(ring) - 1):
            x0, z0 = ring[i]
            x1, z1 = ring[i + 1]
            dx, dz = x1 - x0, z1 - z0
            L = math.hypot(dx, dz)
            if L < 1e-6:
                continue
            nx, nz = -dz / L * (w * .5), dx / L * (w * .5)
            quad = [(x0 + nx, z0 + nz), (x1 + nx, z1 + nz), (x1 - nx, z1 - nz), (x0 - nx, z0 - nz)]
            add_flat(quad, col, 0.03)

    # buildings: extruded prisms, one entry per visible face
    def shade(base, nrm):
        b = int(base[1:3], 16) / 255, int(base[3:5], 16) / 255, int(base[5:7], 16) / 255
        k = .45 + .55 * max(0.0, nrm[0] * light[0] + nrm[1] * light[1] + nrm[2] * light[2])
        return tuple(min(1.0, c * k) for c in b)

    for ring, h, mcx, mcz, seed in data["masses"]:
        if not ring or len(ring) < 3:
            continue
        if math.hypot(mcx - cx, mcz - cz) > radius + 80:
            continue
        base = MASS_TALL if h >= 30 else MASS_COLOR
        # roof
        rp = [proj(x, h, z) for x, z in ring]
        polys.append([(p[0], p[1]) for p in rp])
        cols.append(shade(base, (0, 1, 0)))
        zs.append(sum(p[2] for p in rp) / len(rp) - .01)
        # walls
        n = len(ring)
        for i in range(n):
            ax0, az0 = ring[i]
            ax1, az1 = ring[(i + 1) % n]
            wx, wz = ax1 - ax0, az1 - az0
            wl = math.hypot(wx, wz)
            if wl < 1e-6:
                continue
            nrm = (wz / wl, 0.0, -wx / wl)  # outward-ish normal (ring winding varies; shading still reads)
            if nrm[0] * d[0] + nrm[2] * d[2] > 0:  # facing away from camera
                continue
            quad = [(ax0, 0, az0), (ax1, 0, az1), (ax1, h, az1), (ax0, h, az0)]
            pp = [proj(*q) for q in quad]
            polys.append([(p[0], p[1]) for p in pp])
            cols.append(shade(base, nrm))
            zs.append(sum(p[2] for p in pp) / len(pp))

    order = sorted(range(len(polys)), key=lambda i: -zs[i])
    pc = PolyCollection([polys[i] for i in order], facecolors=[cols[i] for i in order],
                        edgecolors="none", antialiaseds=True)
    ax.add_collection(pc)
    ax.set_aspect("equal")
    ax.axis("off")
    ax.set_facecolor("#14161a")
    # frame to the projected content
    xs = [p[0] for poly in polys for p in poly]
    ys = [p[1] for poly in polys for p in poly]
    if xs:
        mx, my = (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2
        w = (max(xs) - min(xs)) / zoom * 1.06
        hgt = (max(ys) - min(ys)) / zoom * 1.06
        ax.set_xlim(mx - w / 2, mx + w / 2)
        ax.set_ylim(my - hgt / 2, my + hgt / 2)
    if title:
        ax.set_title(title, color="#e8e8e8", fontsize=11, pad=6)
    return ax


def render_views(datas, out, views=("bird", "street"), title=None):
    """Render one figure with the requested views side by side. datas: list of unit dicts."""
    ncol = len(views)
    fig, axes = plt.subplots(1, ncol, figsize=(8.5 * ncol, 7.5), dpi=130,
                             subplot_kw={"projection": None} if ncol == 1 else None)
    if ncol == 1:
        axes = [axes]
    for ax, view in zip(axes, views):
        if view == "plan":
            b = datas[0]["bounds"] or (-600, 400, -900, 400)
            draw(ax, datas[0], region=(b[0], b[1], b[2], b[3]), title=(title or "") + " plan")
        elif view == "bird":
            draw3d(ax, datas[0], az=38, elev=32, title=(title or "") + " — bird's eye")
        elif view == "street":
            draw3d(ax, datas[0], az=38, elev=9, zoom=1.9, title=(title or "") + " — street level")
    fig.patch.set_facecolor("#14161a")
    fig.tight_layout()
    fig.savefig(out, facecolor=fig.get_facecolor(), bbox_inches="tight")
    plt.close(fig)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--unit", help="unit id, e.g. c04 (matches src/gtams/<unit>_data.inc)")
    ap.add_argument("--region", type=float, nargs=4, metavar=("X0", "X1", "Z0", "Z1"), help="override view region")
    ap.add_argument("--all-units", action="store_true", help="render every unit's own bounds in one figure")
    ap.add_argument("--views", default="bird,street", help="comma list of plan,bird,street (3D views)")
    ap.add_argument("--az", type=float, default=38.0, help="3D camera azimuth degrees (0 = looking north)")
    ap.add_argument("--elev", type=float, default=None, help="3D camera elevation degrees (bird uses 32, street uses 9)")
    ap.add_argument("--zoom", type=float, default=None, help="3D zoom multiplier (street default 1.9)")
    ap.add_argument("--centre", type=float, nargs=2, metavar=("X", "Z"), help="3D view centre override")
    ap.add_argument("--radius", type=float, help="3D view radius in metres (street close-up: ~120)")
    ap.add_argument("--out", required=True, help="output PNG path")
    args = ap.parse_args()

    os.makedirs(os.path.dirname(os.path.abspath(args.out)), exist_ok=True)

    if args.all_units:
        units = sorted(os.path.basename(p)[: -len("_data.inc")] for p in glob.glob(os.path.join(DATA, "*_data.inc")))
        fig, axes = plt.subplots(1, len(units), figsize=(4.2 * len(units), 5.2), dpi=130)
        if len(units) == 1:
            axes = [axes]
        for ax, u in zip(axes, units):
            try:
                data = load_unit(u)
            except SystemExit:
                ax.text(0.5, 0.5, u, ha="center", va="center", color="#888")
                continue
            draw(ax, data, title=u.upper())
        fig.suptitle("GTAMS baked city — all units (top-down plan)", color="#e8e8e8", fontsize=13)
        fig.patch.set_facecolor("#14161a")
        fig.tight_layout(rect=[0, 0, 1, 0.96])
        fig.savefig(args.out, facecolor=fig.get_facecolor(), bbox_inches="tight")
        print(f"wrote {args.out} ({len(units)} units: {', '.join(units)})")
        return

    if not args.unit:
        raise SystemExit("provide --unit <id> or --all-units")
    data = load_unit(args.unit)
    views = [v.strip() for v in args.views.split(",") if v.strip()]
    title = args.unit.upper()
    if len(views) == 1 and views[0] in ("bird", "street"):
        fig, ax = plt.subplots(figsize=(9.5, 7.5), dpi=140)
        draw3d(ax, data, az=args.az,
               elev=args.elev if args.elev is not None else (32 if views[0] == "bird" else 9),
               zoom=args.zoom or (1.0 if views[0] == "bird" else 1.9),
               cx=args.centre[0] if args.centre else None,
               cz=args.centre[1] if args.centre else None,
               radius=args.radius, title=title + (" — bird's eye" if views[0] == "bird" else " — street level"))
        fig.patch.set_facecolor("#14161a")
        fig.tight_layout()
        fig.savefig(args.out, facecolor=fig.get_facecolor(), bbox_inches="tight")
        plt.close(fig)
    else:
        # multi-view figure; per-view camera tweaks apply to all 3D panels
        fig, axes = plt.subplots(1, len(views), figsize=(8.5 * len(views), 7.5), dpi=130)
        if len(views) == 1:
            axes = [axes]
        for ax, view in zip(axes, views):
            if view == "plan":
                b = data["bounds"] or (-600, 400, -900, 400)
                draw(ax, data, region=tuple(args.region) if args.region else (b[0], b[1], b[2], b[3]), title=title + " plan")
            elif view in ("bird", "street"):
                draw3d(ax, data, az=args.az,
                       elev=args.elev if args.elev is not None else (32 if view == "bird" else 9),
                       zoom=args.zoom or (1.0 if view == "bird" else 1.9),
                       cx=args.centre[0] if args.centre else None,
                       cz=args.centre[1] if args.centre else None,
                       radius=args.radius, title=title + (" — bird's eye" if view == "bird" else " — street level"))
        fig.patch.set_facecolor("#14161a")
        fig.tight_layout()
        fig.savefig(args.out, facecolor=fig.get_facecolor(), bbox_inches="tight")
        plt.close(fig)
    n = data
    print(f"wrote {args.out}  unit={n['unit']} ways={len(n['ways'])} waters={len(n['waters'])} bridges={len(n['bridges'])} masses={len(n['masses'])} views={views}")


if __name__ == "__main__":
    main()
