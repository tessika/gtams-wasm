#!/usr/bin/env bash
# Smoke test for a freshly built bundle: game-mode shots (vehicles, people, HUD drawn) on busy
# streets must not be black. Run after ./build.sh wasm and BEFORE committing/pushing the bundle.
# (2026-12-30: a new vehicle kind's NaN vertices blanked the live build; a scenery-only shot,
# which hides vehicles, had looked fine.) Exit 0 pass, 1 fail.
set -uo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; OUT="${TMPDIR:-/tmp}/gtams-smoke"; mkdir -p "$OUT"; rm -f "$OUT"/s_*.png
node "$ROOT/tools/shots/shot.mjs" stop >/dev/null 2>&1   # a fresh session: the build just changed
# lanes: every traffic lane of the whole map, counted by the game itself. One without a valid end throws every rider near it
# off his bike (Oudezijds Voorburgwal, 2026-12-31). GT_URL: another build than the one on 8777.
LANES='const a = Module._wasm_debug_dump(), h = new Uint8Array(Module.HEAPF32.buffer); let e = a; while (h[e]) e++; const m = /"lanes": (\d+), "badLanes": (\d+)/.exec(new TextDecoder().decode(h.slice(a, e))); return view ? null : m ? "lanes " + m[1] + " broken " + m[2] : "lanes unknown"'
said="$(node "$ROOT/tools/shots/shot.mjs" ${GT_URL:+--url "$GT_URL"} "$OUT/s" -185,-430,0 -300,-330,2.2 -450,-20,3.1416 --game --width 240 --eval "$LANES" 2>/dev/null)" || { echo "smoke: shot tool failed"; exit 1; }
lanes="$(grep -Eo 'lanes ([0-9]+ broken [0-9]+|unknown)' <<<"$said" | head -1)"; echo "smoke $lanes"
python3 - "$OUT" <<'PY'
import sys, struct, zlib, glob
def lum(p):
    d = open(p, 'rb').read(); i = 8; w = h = 0; idat = b''; ct = 2
    while i < len(d):
        l = struct.unpack('>I', d[i:i+4])[0]; t = d[i+4:i+8]; c = d[i+8:i+8+l]; i += 12 + l
        if t == b'IHDR': w, h, bd, ct = struct.unpack('>IIBB', c[:10])
        elif t == b'IDAT': idat += c
    raw = zlib.decompress(idat); bpp = 4 if ct == 6 else 3; st = w * bpp; prev = bytearray(st); o = 0; vals = []
    for y in range(h):
        f = raw[o]; o += 1; r = bytearray(raw[o:o+st]); o += st
        for x in range(st):
            a = r[x-bpp] if x >= bpp else 0; b = prev[x]; c = prev[x-bpp] if x >= bpp else 0
            if f == 1: r[x] = (r[x] + a) & 255
            elif f == 2: r[x] = (r[x] + b) & 255
            elif f == 3: r[x] = (r[x] + (a + b) // 2) & 255
            elif f == 4:
                pp = a + b - c; pa, pb, pc = abs(pp-a), abs(pp-b), abs(pp-c)
                r[x] = (r[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        if y < h * .55:  # the upper part: the first shot after a boot can carry a black band below
            vals += [(r[x] + r[x+1] + r[x+2]) / 3 for x in range(0, st, bpp * 4)]
        prev = r
    m = sum(vals) / len(vals); sd = (sum((v - m) ** 2 for v in vals) / len(vals)) ** .5
    return m, sd
bad = 0
files = sorted(glob.glob(sys.argv[1] + '/s_*.png'))
for p in files:
    m, sd = lum(p)
    ok = m > 25 and sd > 8
    bad += not ok
    print('smoke %-4s %s  mean %.0f  spread %.0f' % ('ok' if ok else 'FAIL', p.split('/')[-1], m, sd))
if len(files) < 3: print('smoke FAIL: missing shots'); bad += 1
print('smoke: PASS' if not bad else 'smoke: FAIL - do not push this bundle')
sys.exit(1 if bad else 0)
PY
rc=$?
[[ "$lanes" =~ ^lanes\ [1-9][0-9]*\ broken\ 0$ ]] || { echo "smoke: FAIL - broken traffic lanes, do not push this bundle"; rc=1; }
[ $rc = 0 ] && rm -rf "$OUT"  # the pictures stay only when something is wrong
exit $rc
