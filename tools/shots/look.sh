#!/usr/bin/env bash
# One picture of several views, and nothing left behind: look.sh OUT.jpg COLUMNS VIEW... (views as in shot.mjs, e.g.
# "cam:-972,3,1349,-1008,14,1392,13"). GT_URL picks the build, GT_WIDTH the width of each view.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; out="$1" cols="$2"; shift 2
dir="$(mktemp -d)"; trap 'rm -rf "$dir"' EXIT
node "$ROOT/tools/shots/shot.mjs" ${GT_URL:+--url "$GT_URL"} --width "${GT_WIDTH:-640}" --jpeg 78 --no-showcase "$dir/v" "$@" | tail -1
python3 - "$out" "$cols" "$dir" "$#" <<'PY'
import sys
from PIL import Image
out, cols, d, n = sys.argv[1], int(sys.argv[2]), sys.argv[3], int(sys.argv[4])
v = [Image.open(f'{d}/v_{i}.jpg') for i in range(n)]
w, h = v[0].size
s = Image.new('RGB', (w * cols, h * -(-n // cols)))
for i, p in enumerate(v): s.paste(p, (i % cols * w, i // cols * h))
s.save(out, quality=80)
PY
