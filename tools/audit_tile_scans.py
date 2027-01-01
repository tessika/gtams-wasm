#!/usr/bin/env python3
"""Static scan for the tile-cost regressions of DEV.md §7.1a (no profiler needed).

Checks, in kit/tile-pass files:
  [HIGH]   per-tile loops over GTAMS_UNITS x ways/masses/bridges/waters that do polygon
           or segment tests without a cheap per-entry pre-test (box index / centroid / bbox).
           The lamp infill and park scatter had this shape; every tile in the city paid it.
  [HIGH]   per-point query functions that scan every way/mass of every unit with no box
           index at all (gtamsNarrowNear/gtamsWayWidthAt before gcWay2).
  [HIGH]   a C-unit kit's Near/Far without the unit-bounds early-out at the top.
  [HIGH]   a loop over a big map-wide reference table (GREENS_N) with a polygon/tile test
           and no precomputed bounding box (341 greens were polygon-tested by every tile).
  [REVIEW] box-indexed per-point unit scans (legal, DEV.md §7.1) that could use a cell
           grid (GtamsCells / gcWay2) if they show up in a profile.
  [REVIEW] loops that delegate to helper lambdas (manual look; the helper may reject cheaply).

Boot-time list builders (static lambdas `= [] { ... }()`) and the map outline walker are skipped.
Exit 0 when no [HIGH]; exit 1 otherwise (review items never fail the scan).
Usage: python3 tools/audit_tile_scans.py [--all]   (--all also prints OK sites)
"""
import glob, re, sys

ROOT = __file__.rsplit('/tools/', 1)[0]
def rd(p): return open(f"{ROOT}/{p}").read().split('\n')

KIT_FILES = ['src/gtams/kit.inc', 'src/gtams/yard.inc', 'src/gtams/house_fronts.inc', 'src/gtams/red.inc',
             'src/gtams/street_extras.inc', 'src/gtams/bosplein.inc'] + sorted(glob.glob(f"{ROOT}/src/gtams/*_kit.inc"))
KIT_FILES = [p.replace(ROOT + '/', '') for p in KIT_FILES]
QUERY_FILES = ['src/gtams/query.inc', 'src/gtams/kit.inc', 'src/gtams/street_extras.inc']
BOOT_FNS = {'gtamsBuildIndex', 'gtamsCityLines'}  # boot/map-time walkers over the whole map
# Per-point scans that cannot take a box pre-test without changing answers (reach exceeds the box
# pad), and run only at boot / on a warp or map click. Reviewed and accepted.
POINT_ALLOW = {
    'gtamsSnapToStreet': "reach up to 1e9 m exceeds the way-box pad; boot, fast-travel and dev-warp calls only",
}

SIG = re.compile(r'^\s{0,2}(?:static\s+|inline\s+|constexpr\s+|template\s*<[^>]*>\s*)*'
                 r'(?:const\s+)?[\w:<>]+(?:\s*[*&])?\s+(\w+)\s*\([^;]*$')
CTRL = ('if', 'for', 'while', 'switch', 'return', 'else', 'do')

def enclosing_fn(lines, i):
    for k in range(i, max(-1, i - 500), -1):
        l = lines[k]
        if l.lstrip().startswith('//'): continue
        m = SIG.match(l)
        if m and m.group(1) not in CTRL and not l.lstrip().startswith(CTRL):
            return m.group(1), k
        if re.match(r'^\s*struct \w+', l) or re.match(r'^}', l): return None, k
    return None, 0

def _stmt_end(rest, j):
    """Index of the last char of the statement starting at (or after whitespace) j."""
    while j < len(rest) and rest[j].isspace(): j += 1
    if j >= len(rest): return len(rest) - 1
    if rest[j] == '{':
        depth, k = 0, j
        while k < len(rest):
            if rest[k] == '{': depth += 1
            elif rest[k] == '}':
                depth -= 1
                if depth == 0: return k
            k += 1
        return len(rest) - 1
    m = re.match(r'(for|if|while|switch)\b', rest[j:])
    if m:  # a control statement: find the end of its (...) header, then its body statement
        p0 = rest.find('(', j)
        if p0 < 0: return len(rest) - 1
        depth, k = 0, p0
        while k < len(rest):
            if rest[k] == '(': depth += 1
            elif rest[k] == ')':
                depth -= 1
                if depth == 0: break
            k += 1
        return _stmt_end(rest, k + 1)
    depth, k = j, 0
    while k < len(rest):
        c = rest[k]
        if c in '{([': depth += 1
        elif c in '})]':
            if depth > 0: depth -= 1
        elif c == ';' and depth == 0: return k
        k += 1
    return len(rest) - 1

def statement_span(lines, start):
    """Span [a, b, body] of the statement starting at line `start`; handles braces, nested
    for(...)/if(...) bodies, and a single `;`-terminated statement."""
    s = start
    while s < len(lines) and 'for (const GtamsUnit' not in lines[s]: s += 1
    if s >= len(lines): return None
    rest = '\n'.join(lines[s:])
    off = rest.find(')', rest.find('(')) + 1
    end = _stmt_end(rest, off)
    body = rest[off:end + 1]
    return s, s + body.count('\n'), body

GEOM = re.compile(r'\.(ways|masses|bridges|waters)\b|\.(wayN|massN|bridgeN|waterN)\b')
CHEAP = re.compile(r'gi\.(way|massIn|water|bridge)\s*\[|gi\.(wOff|mOff|brOff|waOff)\s*\[|gtamsBoxHit\s*\(|'
                   r'gGreenBox|\bcx\s*>=?\s*x0|\.cx\s*<\s*x1|gb\.x1\s*<|owned\s*\(|q\.x\s*<\s*x0|q\.x\s*>=\s*x1|'
                   r'\.x\s*<\s*x0|\.x\s*>=\s*x1|\.y\s*<\s*z0|\.y\s*>=\s*z1')
EXPENSIVE = re.compile(r'gtamsHitsTile\s*\(|gtamsSegDist\s*\(|gtamsArea\s*\(|gtamsCap\s*\(|lmCap\s*\(|facade\s*\(')

high, review, ok = [], [], []

def is_static_builder(lines, fstart, loop):
    return any(re.search(r'=\s*\[\]|\[]\s*\(', l) for l in lines[fstart:loop])

def tile_pass(sig):
    return 'x0' in sig and 'x1' in sig

def check_unit_loops():
    for f in KIT_FILES:
        lines = rd(f)
        for i, l in enumerate(lines):
            if 'for (const GtamsUnit' not in l: continue
            span = statement_span(lines, i)
            if not span: continue
            a, b, body = span
            if not GEOM.search(body): continue
            fn, fstart = enclosing_fn(lines, i)
            if not fn or fn in BOOT_FNS or is_static_builder(lines, fstart, i): continue
            sig = ' '.join(lines[fstart:fstart + 3])
            if not tile_pass(sig): continue           # per-point functions: check_per_point_scans
            cheap, expensive = bool(CHEAP.search(body)), bool(EXPENSIVE.search(body))
            where = f"{f}:{a + 1} ({fn})"
            if expensive and not cheap:
                high.append((where, "per-tile unit scan does polygon/segment tests with no box/centroid pre-test"))
            elif not cheap and not expensive:
                review.append((where, "per-tile unit loop delegates to helpers; check the helper rejects per entry cheaply"))
            else:
                ok.append(where)

def check_per_point_scans():
    for f in QUERY_FILES:
        lines = rd(f)
        for i, l in enumerate(lines):
            if 'for (const GtamsUnit' not in l: continue
            span = statement_span(lines, i)
            if not span: continue
            a, b, body = span
            if not re.search(r'\.(ways|masses|bridges|waters)\b|\.(wayN|massN|bridgeN|waterN)\b', body): continue
            fn, fstart = enclosing_fn(lines, i)
            if not fn or fn in BOOT_FNS or is_static_builder(lines, fstart, i): continue
            sig = ' '.join(lines[fstart:fstart + 3])
            if tile_pass(sig): continue               # tile pass: check_unit_loops
            ctx = '\n'.join(lines[fstart:i])
            boxed = bool(re.search(r'gi\.\w+\s*\[|gtamsBoxHit\s*\(', body)) or bool(re.search(r'gi\.(wOff|mOff|brOff|waOff)\s*\[', body))
            celled = bool(re.search(r"gc\w+\.at\s*\(|gtamsTravelCell\s*\(|gcWay2|gcStreet", ctx))
            where = f"{f}:{a + 1} ({fn})"
            if fn in POINT_ALLOW:
                ok.append(f"{where} [accepted: {POINT_ALLOW[fn]}]")
            elif not boxed and not celled:
                direct = bool(re.search(r'gtamsSegDist\s*\(|gtamsHitsTile\s*\(|gtamsArea\s*\(|\.p\[k', body))
                helper_cheap = bool(re.search(r'fabsf\([bm]\.cx\s*-|\.cx\s*-\s*\w', ctx))
                if not direct and helper_cheap:
                    review.append((where, "delegates to a helper that rejects on centre distance first (verify)"))
                else:
                    high.append((where, "per-point query scans every unit's ways/masses with no box index or cell grid"))
            elif boxed and not celled:
                review.append((where, "box-indexed per-point unit scan; use a cell grid if it shows in a profile"))
            else:
                ok.append(where)

def check_kit_early_out():
    for f in sorted(glob.glob(f"{ROOT}/src/gtams/c*_kit.inc")):
        rel = f.replace(ROOT + '/', '')
        lines = rd(rel)
        for i, l in enumerate(lines):
            m = re.search(r'void\s+(gtamsC(\d+)(?:Near|Far))\s*\(', l)
            if not m: continue
            head = ' '.join(lines[i:i + 6])
            if re.search(rf'C{m.group(2)}_(X0|X1|Z0|Z1)', head): ok.append(f"{rel}:{i + 1} ({m.group(1)})")
            else: high.append((f"{rel}:{i + 1} ({m.group(1)})", "unit kit has no bounds early-out (x1 < Cxx_X0 ...) at the top"))

def check_big_tables():
    for f in KIT_FILES:
        lines = rd(f)
        for i, l in enumerate(lines):
            m = re.search(r'for \(int \w+ = 0; \w+ < (GREENS_N|GTAMS_MASSES_N|GTAMS_WAYS_N|GTAMS_WATERS_N|GTAMS_BRIDGES_N)', l)
            if not m: continue
            body = '\n'.join(lines[i:i + 30])
            if not re.search(r'gtamsHitsTile\s*\(|gtamsCap\s*\(|gtamsArea\s*\(', body): continue
            fn, fstart = enclosing_fn(lines, i)
            if not fn or fn in BOOT_FNS or is_static_builder(lines, fstart, i): continue
            if m.group(1) == 'GREENS_N':
                if not re.search(r'gGreenBox|gtamsBoxHit', body):
                    high.append((f"{f}:{i + 1} ({fn})", "GREENS_N loop with polygon/tile test and no gGreenBox pre-test"))
                else: ok.append(f"{f}:{i + 1} ({fn})")
            elif fn in ('gtamsBaseline', 'gtamsWays', 'gtamsMasses', 'gtamsWaters', 'gtamsBridges'):
                if not re.search(r'gtamsBoxHit|gtamsHitsTile', body):
                    high.append((f"{f}:{i + 1} ({fn})", "base-table loop with no per-entry tile/box test"))
                else: ok.append(f"{f}:{i + 1} ({fn})")
            else:
                review.append((f"{f}:{i + 1} ({fn})", f"map-wide {m.group(1)} loop in a kit file; confirm it is not per-tile"))

check_unit_loops(); check_per_point_scans(); check_kit_early_out(); check_big_tables()

if '--all' in sys.argv:
    for where in ok: print(f"[OK]     {where}")
for tag, items in (('[HIGH]  ', high), ('[REVIEW]', review)):
    for where, why in items: print(f"{tag} {where}: {why}")
print(f"\ntile-scan audit: {len(high)} high, {len(review)} to review, {len(ok)} ok")
sys.exit(1 if high else 0)
