"""Compare two dump.cpp outputs. Reports, per query, how many grid points changed, and how many of
those fall inside the base (Nieuwmarkt, GTAMS_*) footprint box, plus every retail draw change."""
import re, struct, sys, os
ref, cur, root = sys.argv[1:4]
names = ["corridor", "streetDist", "insideMass", "water/bridge", "onTravel", "wayWidth(kind2)"]
src = open(os.path.join(root, "src/gtams/base_data.inc")).read()
pts = [(float(a), float(b)) for a, b in re.findall(r"\{([-\d.]+)f, ([-\d.]+)f\}", src.split("GTAMS_MASSES[]")[0])]
xs = [p[0] for p in pts if abs(p[0]) < 2000]; zs = [p[1] for p in pts if abs(p[1]) < 2000]
bx0, bx1, bz0, bz1 = min(xs), max(xs), min(zs), max(zs)
a = open(os.path.join(ref, "grid.bin"), "rb").read(); b = open(os.path.join(cur, "grid.bin"), "rb").read()
ALLOW_BOXES = [
    # Prinsenhofssteeg is a building passage (tunnel=building_passage) from the base area into
    # C01/C02; opening it (tools/gtams_passages.py) removes the wall the corridor used to stop at.
    (-321.0, -307.0, 144.0, 153.5, "Prinsenhofssteeg passage opened"),
]
rec = struct.Struct("9f"); n = len(a) // rec.size
chg = [0] * 6; chgBase = [0] * 6; ex = [[] for _ in range(6)]
for i in range(n):
    va = rec.unpack_from(a, i * rec.size); vb = rec.unpack_from(b, i * rec.size)
    inBase = vb[8] > .5
    # Intended changes at the zone's edge, each with its reason. Anything else still fails.
    if any(x0 <= va[0] <= x1 and z0 <= va[1] <= z1 for x0, x1, z0, z1, _ in ALLOW_BOXES):
        inBase = False
    for q in range(6):
        if abs(va[2 + q] - vb[2 + q]) > 1e-4:
            chg[q] += 1; chgBase[q] += inBase
            if inBase and len(ex[q]) < 3: ex[q].append((va[0], va[1], va[2 + q], vb[2 + q]))
print(f"pure-Nieuwmarkt zone: {sum(rec.unpack_from(b, i*rec.size)[8] > .5 for i in range(n))} of {n} grid points")
for q in range(6):
    print(f"{names[q]:16s} changed at {chg[q]:7d}/{n} points, {chgBase[q]:6d} in pure-Nieuwmarkt zone {ex[q]}")
ra = [l.split("|") for l in open(os.path.join(ref, "retail.txt"))]; rb = [l.split("|") for l in open(os.path.join(cur, "retail.txt"))]
lost = gained = moved = 0
for x, y in zip(ra, rb):
    if x[4] != y[4] or (x[4] != "0" and (abs(float(x[5]) - float(y[5])) > .05 or abs(float(x[6]) - float(y[6])) > .05)):
        tag = "GAINED" if x[4] == "0" else "LOST" if y[4] == "0" else "MOVED"
        lost += tag == "LOST"; gained += tag == "GAINED"; moved += tag == "MOVED"
        print(f"  retail {tag:6s} {x[1]:30s} ({x[2]},{x[3]})  front {x[5]},{x[6]} -> {y[5]},{y[6]}".replace("\n",""))
print(f"retail: {sum(r[4]!='0' for r in ra)} -> {sum(r[4]!='0' for r in rb)} drawn; gained {gained}, lost {lost}, moved {moved}")
bad = sum(chgBase)
if bad: print(f"FAIL: {bad} query answers changed inside the pure-Nieuwmarkt zone")
sys.exit(1 if bad else 0)

