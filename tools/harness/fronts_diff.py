"""Diff two fronts.txt replays; tag each change by whether it lies in the pure-Nieuwmarkt zone
(grid flag from dump.cpp: no non-base mass/way/water/bridge within 30 m)."""
import struct, sys, os
ref, cur = sys.argv[1:3]
X0, X1, Z0, Z1 = -880.0, 320.0, -800.0, 720.0  # dump.cpp's fixed grid
g = open(os.path.join(cur, "grid.bin"), "rb").read(); rec = struct.Struct("9f")
nxg = int((X1 - X0) / 1.5) + 1
def pure(x, z):
    if not (X0 <= x <= X1 and Z0 <= z <= Z1):
        return False  # outside dump.cpp's grid: a negative index would wrap to the end of the table
    ix = min(max(int(round((x - X0) / 1.5)), 0), nxg - 1); iz = int(round((z - Z0) / 1.5))
    o = (iz * nxg + ix) * rec.size
    return o + rec.size <= len(g) and rec.unpack_from(g, o)[8] > .5
def load(d):
    s = {}
    for l in open(os.path.join(d, "fronts.txt")):
        k, seed, x, z = l.split()[:4]; s[(k, int(seed), round(float(x), 1), round(float(z), 1))] = (float(x), float(z))
    return s
a, b = load(ref), load(cur)
lost = [k for k in a if k not in b]; gain = [k for k in b if k not in a]
# a branded front is its row number in retail.inc, and rows move when places are added: the same spot is the same front
_la, _gb = {k[2:] for k in lost if k[0] == "R"}, {k[2:] for k in gain if k[0] == "R"}
lost = [k for k in lost if k[0] != "R" or k[2:] not in _gb]; gain = [k for k in gain if k[0] != "R" or k[2:] not in _la]
for name, ks in (("removed", lost), ("added", gain)):
    pz = [k for k in ks if pure(k[2], k[3])]
    print(f"{name:8s} {len(ks):5d} fronts ({sum(k[0]=='S' for k in ks)} block, {sum(k[0]=='R' for k in ks)} branded); in pure-Nieuwmarkt zone: {len(pz)}")
    for k in pz[:20]: print("   ", k)
mir = [l.split() for l in open(os.path.join(ref, "fronts.txt")) if len(l.split()) > 6 and l.split()[6] == "1"]
mz = [m for m in mir if pure(float(m[2]), float(m[3]))]
print(f"mirrored on {os.path.basename(ref)}: {len(mir)}, in pure-Nieuwmarkt zone: {len(mz)} {[(m[0], m[1], m[2], m[3]) for m in mz]}")
print(f"pure-Nieuwmarkt fronts: main {sum(pure(k[2],k[3]) for k in a)}  branch {sum(pure(k[2],k[3]) for k in b)}")
# Intended, user-requested changes inside the zone (each line says why). Anything else fails.
ALLOW = {
    ("R", 9224): "Hotel The Exchange (Damrak 50, base mass GTAMS#10): shop board replaced by the hotel entrance",
    ("H", 9224): "Hotel The Exchange: dedicated hotel entrance (hotelDoor)",
    ("S", 1244): "generic shop on The Exchange's building: a hotel owns its frontage",
    ("R", 9248): "Manneken Pis, Damrak 41: user-approved exception (2026-12-29)",
    ("R", 9249): "Maoz, Damrak 40: user-approved exception (2026-12-29)",
    ("R", 9250): "Henri Willig, Warmoesstraat 56: user-approved exception (2026-12-29)",
    ("S", 1260): "generic front on Henri Willig's wall (Warmoesstraat 56): the approved board replaces it",
}
# Collision fixes are allowed by rule: a front that z-fought another board on the reference
# (fronts.cpp "collision" lines) may be removed or moved. Every other change in the zone fails.
import re as _re
_coll = open(os.path.join(ref, "frames.txt")).read() if os.path.exists(os.path.join(ref, "frames.txt")) else ""
COLLIDING = {(k, int(n)) for a, b, c, d in _re.findall(r"collision (\w)(\d+) / (\w)(\d+)", _coll) for k, n in ((a, b), (c, d))}
fixed = [k for k in lost + gain if pure(k[2], k[3]) and (k[0], k[1]) in COLLIDING]
if fixed: print(f"collision fixes in the pure-Nieuwmarkt zone (allowed): {len(fixed)}")
# User-requested (2026-12-30): the Red Light District (red windows instead of generic shops; the shape of
# gtamsRedLight in query.inc) and shops along the pedestrian shopping streets. The square itself, 110 m
# round (0, 20), stays strict.
def _seg(x, z, a, b):
    dx, dz = b[0] - a[0], b[1] - a[1]
    t = min(1, max(0, ((x - a[0]) * dx + (z - a[1]) * dz) / (dx * dx + dz * dz)))
    return ((x - a[0] - dx * t) ** 2 + (z - a[1] - dz * t) ** 2) ** .5
_RL = [(-12, -176), (-46, -122), (-84, -74), (-118, -30), (-152, 24), (-196, 62)]
def wallen(x, z, g=14):
    return (min(_seg(x, z, _RL[i], _RL[i + 1]) for i in range(5)) < 34 + g or _seg(x, z, (-146, -185), (-219, -133)) < 42 + g
            or _seg(x, z, (-146, -185), (-84, -74)) < 26 + g)
def asked(k):
    return k[0] == "S" and (wallen(k[2], k[3]) and k[2] ** 2 + (k[3] - 20) ** 2 > 70 ** 2 or k[2] ** 2 + (k[3] - 20) ** 2 > 110 ** 2)
req = [k for k in lost + gain if pure(k[2], k[3]) and asked(k)]
if req: print(f"requested changes in the zone (De Wallen, pedestrian shopping streets): {len(req)}")
left = [k for k in lost + gain if pure(k[2], k[3]) and not asked(k) and (k[0], k[1]) not in ALLOW and (k[0], k[1]) not in COLLIDING]
for k in left: print("  strict zone:", k, "removed" if k in lost else "added")
bad = sum(not asked(k) and pure(k[2], k[3]) and (k[0], k[1]) not in ALLOW and (k[0], k[1]) not in COLLIDING for k in lost + gain)
if bad: print(f"FAIL: {bad} storefronts changed inside the pure-Nieuwmarkt zone")
_cf = os.path.join(cur, "frames.txt")
_m = _re.search(r"board collisions (\d+)", open(_cf).read()) if os.path.exists(_cf) else None
if _m and int(_m.group(1)):
    print(f"FAIL: {_m.group(1)} overlapping storefront boards on the branch (z-fighting); must be 0")
    bad += 1
sys.exit(1 if bad else 0)
