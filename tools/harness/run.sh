#!/usr/bin/env bash
# Native gates over the engine's own code, compiled and run in parallel (each is independent).
# Usage: tools/harness/run.sh [name...]   (default: all). Exit 1 when query_audit, retail_audit, nav
# or the fake-water audit fails; the scans print their numbers.
set -uo pipefail
H="$(cd "$(dirname "$0")" && pwd)"; ROOT="$(cd "$H/../.." && pwd)"; OUT="${TMPDIR:-/tmp}/gtams_harness"; mkdir -p "$OUT"
# Engine prelude: everything up to and including the landmark registry include (after query.inc), unmodified.
L=$(grep -n '#include "gtams/landmarks_registry.inc"' "$ROOT/src/gtams.cpp" | cut -d: -f1)
[ -n "$L" ] || L=$(grep -n '#include "gtams/query.inc"' "$ROOT/src/gtams.cpp" | cut -d: -f1)  # refs from before the landmark registry
{ head -n "$L" "$ROOT/src/gtams.cpp"; echo "#endif"; } > "$OUT/harness_prelude.inc"
# gtamsRetailFronts, verbatim from kit.inc (from its signature to the closing brace before gtamsStreetLife).
awk '/static vec2 gtamsFrontRight\(|void gtamsRetailFronts\(/{p=1} /void gtamsStreetLife\(/{p=0} p' "$ROOT/src/gtams/kit.inc" > "$OUT/retail_fronts.inc"
awk '/static int gtamsCoffeeShopAt\(/{p=1} /static bool gtamsRetailOwnsWall\(/{p=0} p' "$ROOT/src/gtams/kit.inc" > "$OUT/coffee.inc"
awk '/static bool gtamsRetailOwnsWall\(/{p=1} /static int gtamsRetailFascia\(/{p=0} p' "$ROOT/src/gtams/kit.inc" > "$OUT/shops.inc"
# GPS / career-stop navigation graph (nav.inc): this prelude runs to the traffic RoadMap global.
L=$(grep -n '^static RoadMap gMap;' "$ROOT/src/gtams.cpp" | cut -d: -f1); head -n "$L" "$ROOT/src/gtams.cpp" > "$OUT/nav_prelude.inc"
# On a Mac: clang and its frameworks. Anywhere else (or HARNESS_EM=1): Emscripten, run in Node, the same engine code.
EM=${HARNESS_EM:-}; [ "$(uname)" = Darwin ] || EM=1
build() {
  if [ -n "$EM" ]; then
    em++ -std=c++17 -O2 -w -I"$ROOT/src" -I"$OUT" "$H/$1.cpp" -o "$OUT/$1.js" -sUSE_WEBGL2=1 -sFULL_ES3=1 -sENVIRONMENT=node -sEXIT_RUNTIME=1 \
      -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=268435456 -sMAXIMUM_MEMORY=2147483648 -sSTACK_SIZE=8388608 || return 1
    printf '#!/bin/sh\nexec node "%s" "$@"\n' "$OUT/$1.js" > "$OUT/$1"; chmod +x "$OUT/$1"
  else
    clang++ -std=c++17 -O2 -w -I"$ROOT/src" -I"$OUT" "$H/$1.cpp" -o "$OUT/$1" $FW
  fi
}
FW="-framework Cocoa -framework OpenGL -framework AudioToolbox -framework CoreText -framework CoreGraphics -framework CoreFoundation"
# The exact-vs-indexed audit is brute force over the whole map: its grid is shared out over half the
# cores (niced), then the counts are added up.
shards() {
  local n=$(( $(sysctl -n hw.ncpu 2>/dev/null || nproc) / 2 )) i p=() rc=0; [ $n -lt 1 ] && n=1
  for ((i = 0; i < n; i++)); do nice -n 10 "$OUT/query_audit" $i $n > "$OUT/query_audit.$i" & p+=($!); done
  for i in "${p[@]}"; do wait $i || rc=1; done
  { grep -h " differs at " "$OUT"/query_audit.[0-9]* | head -20
    awk '/ samples /{n=$0; sub(/ +[0-9]+ samples.*/,"",n); s[n]+=$(NF-3); d[n]+=$(NF-1)} END{for(k in s) printf "%-26s %9d samples  %7d differ\n",k,s[k],d[k]}' "$OUT"/query_audit.[0-9]* | sort; } > "$OUT/query_audit.out"
  rm -f "$OUT"/query_audit.[0-9]*; return $rc
}
job() { build "$1" || return 9; [ "$2" = build ] && return 0; [ "$1" = query_audit ] && { shards; return; }; "$OUT/$1" > "$OUT/$1.out" 2>&1; }
ALL="query_audit retail_audit nav deadend seal ribbons paved_water edge anchor probe"; [ $# -gt 0 ] && ALL="$*"
for t in $ALL; do m=run; case $t in anchor|probe) m=build;; esac; ( job $t $m; echo $? > "$OUT/$t.rc" ) & done
python3 "$ROOT/tools/audit_fake_waters.py" > "$OUT/fake.out" 2>&1 &
wait
FAIL=0
for t in $ALL; do
  rc=$(cat "$OUT/$t.rc"); [ "$rc" = 9 ] && { echo "$t: does not compile"; FAIL=1; continue; }
  case $t in
    query_audit|retail_audit|nav|edge) cat "$OUT/$t.out"; [ "$rc" = 0 ] || { echo "$t: FAILED ($rc)"; FAIL=1; };;
    paved_water) cat "$OUT/$t.out";;
    anchor|probe) ;;
    *) tail -1 "$OUT/$t.out";;
  esac
done
tail -1 "$OUT/fake.out"
echo "tools: $OUT/anchor --at x z | $OUT/anchor <brand/id> | $OUT/probe x z"
exit $FAIL
