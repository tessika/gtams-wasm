#!/usr/bin/env bash
# Build and run the native retail audit against the current source tree.
# Exit 0 only if the box-indexed engine draws exactly what the exact (unindexed) engine draws.
set -euo pipefail
H="$(cd "$(dirname "$0")" && pwd)"; ROOT="$(cd "$H/../.." && pwd)"; OUT="${TMPDIR:-/tmp}/gtams_harness"
mkdir -p "$OUT"
# Engine prelude: everything up to and including the landmark registry include (after query.inc), unmodified.
L=$(grep -n '#include "gtams/landmarks_registry.inc"' "$ROOT/src/gtams.cpp" | cut -d: -f1)
[ -n "$L" ] || L=$(grep -n '#include "gtams/query.inc"' "$ROOT/src/gtams.cpp" | cut -d: -f1)  # refs from before the landmark registry
{ head -n "$L" "$ROOT/src/gtams.cpp"; echo "#endif"; } > "$OUT/harness_prelude.inc"
# gtamsRetailFronts, verbatim from kit.inc (from its signature to the closing brace before gtamsStreetLife).
awk '/static vec2 gtamsFrontRight\(|void gtamsRetailFronts\(/{p=1} /void gtamsStreetLife\(/{p=0} p' "$ROOT/src/gtams/kit.inc" > "$OUT/retail_fronts.inc"
awk '/static bool gtamsRetailOwnsWall\(/{p=1} /static int gtamsRetailFascia\(/{p=0} p' "$ROOT/src/gtams/kit.inc" > "$OUT/shops.inc"
clang++ -std=c++17 -O2 -w -I"$ROOT/src" -I"$OUT" "$H/retail_audit.cpp" -o "$OUT/retail_audit" \
  -framework Cocoa -framework OpenGL -framework AudioToolbox -framework CoreText -framework CoreGraphics -framework CoreFoundation
"$OUT/retail_audit"
for t in anchor probe; do
  clang++ -std=c++17 -O2 -w -I"$ROOT/src" -I"$OUT" "$H/$t.cpp" -o "$OUT/$t" \
    -framework Cocoa -framework OpenGL -framework AudioToolbox -framework CoreText -framework CoreGraphics -framework CoreFoundation
done
echo "tools: $OUT/anchor --at x z | $OUT/anchor <brand/id> | $OUT/probe x z"
for t in deadend seal; do clang++ -std=c++17 -O2 -w -I"$ROOT/src" -I"$OUT" "$H/$t.cpp" -o "$OUT/$t" -framework Cocoa -framework OpenGL -framework AudioToolbox -framework CoreText -framework CoreGraphics -framework CoreFoundation; done
echo "dead-end scan: $("$OUT/deadend" | tail -1)   seal scan: $("$OUT/seal" | tail -1)"
clang++ -std=c++17 -O2 -w -I"$ROOT/src" -I"$OUT" "$H/query_audit.cpp" -o "$OUT/query_audit" \
  -framework Cocoa -framework OpenGL -framework AudioToolbox -framework CoreText -framework CoreGraphics -framework CoreFoundation
"$OUT/query_audit"
# GPS / career-stop navigation graph (nav.inc): the prelude runs to the traffic RoadMap global.
L=$(grep -n '^static RoadMap gMap;' "$ROOT/src/gtams.cpp" | cut -d: -f1)
head -n "$L" "$ROOT/src/gtams.cpp" > "$OUT/nav_prelude.inc"
clang++ -std=c++17 -O2 -w -I"$ROOT/src" -I"$OUT" "$H/nav.cpp" -o "$OUT/nav" \
  -framework Cocoa -framework OpenGL -framework AudioToolbox -framework CoreText -framework CoreGraphics -framework CoreFoundation
"$OUT/nav"
clang++ -std=c++17 -O2 -w -I"$ROOT/src" -I"$OUT" "$H/ribbons.cpp" -o "$OUT/ribbons" \
  -framework Cocoa -framework OpenGL -framework AudioToolbox -framework CoreText -framework CoreGraphics -framework CoreFoundation
"$OUT/ribbons" | tail -1
