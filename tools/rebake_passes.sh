#!/usr/bin/env bash
# The map-wide passes in their order (MAP_EXTEND.md 3.0f). With units: bakes those strips first, the shared data out of the way.
#   tools/rebake_passes.sh            after a change to one of the passes
#   tools/rebake_passes.sh c42 c43    after (re-)baking these strips
set -euo pipefail
cd "$(dirname "$0")/.."; T=$(mktemp -d); K="$T/keep"; D=src/gtams; SHARED="ring fill harbour dyke"
restore() { [ -d "$K" ] && for f in "$K"/*.inc; do [ -e "$f" ] && mv "$f" $D/; done; return 0; }
trap 'restore; rm -rf "$T"' EXIT
say() { "$@" > "$T/log" 2>&1 || { cat "$T/log"; echo "FAILED: $*"; exit 1; }; tail -1 "$T/log" | cut -c1-230; }
if [ $# -gt 0 ]; then
  mkdir "$K"; for f in $SHARED; do mv $D/${f}_data.inc "$K"/; done
  for u in "$@"; do python3 tools/bake_gtams_$u.py > "$T/log" 2>&1 || { tail -5 "$T/log"; exit 1; }; echo "$u: $(grep '^ways' "$T/log")"; done
  restore
fi
say python3 tools/bake_gtams_harbour.py
say python3 tools/bake_gtams_ring.py
say python3 tools/bake_gtams_dyke.py
say python3 tools/find_missing_buildings.py --bake
say python3 tools/bake_gtams_boats.py
python3 tools/bake_gtams_houseboats.py > "$T/a" 2>&1 & a=$!; python3 tools/bake_gtams_greens.py > "$T/b" 2>&1 & b=$!
python3 tools/bake_gtams_rail.py > "$T/c" 2>&1 & c=$!; python3 tools/bake_gtams_boards.py > "$T/d" 2>&1 & d=$!
for j in $a $b $c $d; do wait $j || { cat "$T"/[abcd] | tail -20; exit 1; }; done; tail -qn1 "$T"/[abcd] | cut -c1-230
say python3 tools/gtams_place.py
say python3 tools/bake_gtams_lots.py
say python3 tools/bake_gtams_plazas.py
