#!/usr/bin/env bash
# Replay a player's debug dump (the * key in game: gtams-debug-<build>-<time>.json) in the headless
# session: the walker goes exactly where the dump says (wasm_dev_place, no street snap) at its hour,
# and a game-mode shot is taken from the dump's own camera. Extra args go to shot.mjs, e.g. an
# --eval that then presses F to try the bike the report is about.
#   tools/shots/dump_place.sh ~/Downloads/gtams-debug-....json [--eval "..."]
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; F="$1"; shift
read -r X Y Z YAW H EX EY EZ TX TY TZ < <(python3 -c "
import json,sys; d=json.load(open(sys.argv[1])); h=d['hero']; c=d['camera']; w=d['world']
print(h['x'],h['y'],h['z'],h['yaw'],w['hour'],c['ex'],c['ey'],c['ez'],c['tx'],c['ty'],c['tz'])" "$F")
python3 -c "
import json,sys; d=json.load(open(sys.argv[1])); print('build', d.get('build'), 'at', d['hero']['street'], d['hero']['x'], d['hero']['z'], 'veh near:', len(d['vehicles']))" "$F"
mkdir -p "$ROOT/tmp/screenshots"
node "$ROOT/tools/shots/shot.mjs" "$ROOT/tmp/screenshots/dump" "$X,$Z,$YAW,$H" --game --width 320 \
  --eval "Module._wasm_dev_place($X,$Y,$Z,$YAW,$H); await new Promise(r => setTimeout(r, 1500)); Module._wasm_dev_cam($EX,$EY,$EZ,$TX,$TY,$TZ,1.0)" "$@"
