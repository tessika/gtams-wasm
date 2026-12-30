#!/usr/bin/env python3
"""Bake strips again, in the order given, then check them side by side.

    python3 tools/rebake.py C14 C17 C19 ...        (--check: only check)

The units still to come count as not baked (GTAMS_FRESH), so their old water leaves no hole."""
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
units = [u.lower().replace("-", "") for u in sys.argv[1:] if not u.startswith("--")]
if "--check" not in sys.argv:
    for i, u in enumerate(units):
        r = subprocess.run([sys.executable, f"tools/bake_gtams_{u}.py"], cwd=ROOT, capture_output=True, text=True, env={**os.environ, "GTAMS_FRESH": " ".join(units[i:])})
        print(u, *[l.strip() for l in r.stdout.splitlines() if re.match(r"ways|audit|  water:", l)], r.stderr.strip().splitlines()[-1:] or "", sep=" | ")
with ThreadPoolExecutor(6) as ex:
    for out in ex.map(lambda u: subprocess.run([sys.executable, "tools/check_map_pr.py", "--unit", u.upper()], cwd=ROOT, capture_output=True, text=True).stdout, units):
        print("\n".join(l[:200] for l in out.splitlines() if l.strip()))
