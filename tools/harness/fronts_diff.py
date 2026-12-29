"""Diff two fronts.txt replays; tag each change by whether it lies in the pure-Nieuwmarkt zone
(grid flag from dump.cpp: no non-base mass/way/water/bridge within 30 m)."""
import struct, sys, os
ref, cur = sys.argv[1:3]
X0, X1, Z0, Z1 = -560.0, 320.0, -800.0, 360.0
g = open(os.path.join(cur, "grid.bin"), "rb").read(); rec = struct.Struct("9f")
nxg = int((X1 - X0) / 1.5) + 1
def pure(x, z):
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
for name, ks in (("removed", lost), ("added", gain)):
    pz = [k for k in ks if pure(k[2], k[3])]
    print(f"{name:8s} {len(ks):5d} fronts ({sum(k[0]=='S' for k in ks)} block, {sum(k[0]=='R' for k in ks)} branded); in pure-Nieuwmarkt zone: {len(pz)}")
    for k in pz[:20]: print("   ", k)
print(f"pure-Nieuwmarkt fronts: main {sum(pure(k[2],k[3]) for k in a)}  branch {sum(pure(k[2],k[3]) for k in b)}")
bad = sum(pure(k[2], k[3]) for k in lost + gain)
if bad: print(f"FAIL: {bad} storefronts changed inside the pure-Nieuwmarkt zone")
sys.exit(1 if bad else 0)

