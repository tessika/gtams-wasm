#!/usr/bin/env bash
# Diff engine query answers + retail draws between a git ref (default main) and the working tree.
set -euo pipefail
H="$(cd "$(dirname "$0")" && pwd)"; ROOT="$(cd "$H/../.." && pwd)"; REF="${1:-main}"; OUT="${TMPDIR:-/tmp}/gtams_diff"
rm -rf "$OUT"; mkdir -p "$OUT/ref/src" "$OUT/cur"
git -C "$ROOT" archive "$REF" src | tar -x -C "$OUT/ref"
build() {  # $1 src root, $2 out dir
  L=$(grep -n '#include "gtams/landmarks_registry.inc"' "$1/gtams.cpp" | cut -d: -f1 || true)
  [ -n "$L" ] || L=$(grep -n '#include "gtams/query.inc"' "$1/gtams.cpp" | cut -d: -f1)  # refs from before the landmark registry
  { head -n "$L" "$1/gtams.cpp"; echo "#endif"; } > "$2/harness_prelude.inc"
  awk '/static vec2 gtamsFrontRight\(|void gtamsRetailFronts\(/{p=1} /void gtamsStreetLife\(/{p=0} p' "$1/gtams/kit.inc" > "$2/retail_fronts.inc"
  awk '/static int gtamsCoffeeShopAt\(/{p=1} /static bool gtamsRetailOwnsWall\(/{p=0} p' "$1/gtams/kit.inc" > "$2/coffee.inc"
  awk '/static bool gtamsRetailOwnsWall\(/{p=1} /static int gtamsRetailFascia\(/{p=0} p' "$1/gtams/kit.inc" > "$2/shops.inc"
  clang++ -std=c++17 -O2 -w -I"$1" -I"$2" "$H/dump.cpp" -o "$2/dump" \
    -framework Cocoa -framework OpenGL -framework AudioToolbox -framework CoreText -framework CoreGraphics -framework CoreFoundation
  clang++ -std=c++17 -O2 -w -I"$1" -I"$2" "$H/fronts.cpp" -o "$2/fronts" \
    -framework Cocoa -framework OpenGL -framework AudioToolbox -framework CoreText -framework CoreGraphics -framework CoreFoundation
  "$2/fronts" 2> "$2/frames.txt" | sort > "$2/fronts.txt"
  "$2/dump" "$2/grid.bin" > "$2/retail.txt"
}
build "$OUT/ref/src" "$OUT/ref" & build "$ROOT/src" "$OUT/cur" & wait
python3 "$H/diff.py" "$OUT/ref" "$OUT/cur" "$ROOT"
python3 "$H/fronts_diff.py" "$OUT/ref" "$OUT/cur"
echo "main frames:   $(cat "$OUT/ref/frames.txt")"
echo "branch frames: $(cat "$OUT/cur/frames.txt")"
