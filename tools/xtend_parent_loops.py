#!/usr/bin/env python3
"""Duplicate every parent-owned `for (int i = 0; i < C01_*_N; ...)` loop into
C02_* and C03_* copies, and extend single-line scan() calls. One-shot helper."""
import re, sys

FOR_RE = re.compile(r'^(\s*)for \(int i = 0; i < C01_(\w+)_N; i\+\+\)(.*)$')
SCAN_RE = re.compile(r'^(\s*)scan\(C01_(\w+), C01_(\w+)_N\);\s*$')

def block_extent(lines, i):
    """Return (start, end_inclusive, is_for_block). Handles single-statement and braced bodies."""
    m = FOR_RE.match(lines[i])
    if not m:
        return None
    same = m.group(3).strip()
    if same.startswith('{'):
        depth = same.count('{') - same.count('}')
        j = i
        while depth > 0:
            j += 1
            depth += lines[j].count('{') - lines[j].count('}')
        return (i, j)
    if same.endswith(';'):  # single-statement body on its own line(s), no braces
        j = i + 1
        while j < len(lines) and not lines[j].rstrip().endswith(';'):
            j += 1
        # statement could contain braces (rare) - stop at first line ending with ';'
        return (i, j)
    # body starts on next line
    j = i + 1
    if '{' in lines[j]:
        depth = lines[j].count('{') - lines[j].count('}')
        while depth > 0:
            j += 1
            depth += lines[j].count('{') - lines[j].count('}')
        return (i, j)
    while j < len(lines) and not lines[j].rstrip().endswith(';'):
        j += 1
    return (i, j)

def process(path):
    lines = open(path).read().split('\n')
    out = []
    i = 0
    n_add = 0
    while i < len(lines):
        ext = block_extent(lines, i)
        sm = SCAN_RE.match(lines[i])
        if ext and not sm:
            s, e = ext
            body = lines[s:e + 1]
            out.extend(body)
            for tag in ('C02', 'C03'):
                out.extend(l.replace('C01_', tag + '_') for l in body)
            n_add += len(body) * 2
            i = e + 1
            continue
        if sm:
            out.append(lines[i])
            indent, arr1, arr2 = sm.group(1), sm.group(2), sm.group(3)
            for tag in ('C02', 'C03'):
                out.append(f'{indent}scan({tag}_{arr1}, {tag}_{arr2}_N);')
            n_add += 2
            i += 1
            continue
        out.append(lines[i])
        i += 1
    open(path, 'w').write('\n'.join(out))
    print(f'{path}: added {n_add} lines')

for p in sys.argv[1:]:
    process(p)