#!/usr/bin/env bash
set -euo pipefail

TARGET="${1:-wasm}"
ROOT="$(cd "$(dirname "$0")" && pwd)"

build_wasm() {
  local EMXX="${EMXX:-em++}"
  # Another bundle beside the shipped one, e.g. for profiling with function names:
  #   WEB_OUT=tmp/prof EMXX_EXTRA=--profiling-funcs ./build.sh wasm
  local WEB="${WEB_OUT:-$ROOT/web}"; mkdir -p "$WEB"; [ "$WEB" = "$ROOT/web" ] || cp "$ROOT"/web/{index.html,radio.js,loadbg.png,manifest.json,sw.js,icon-192.png,icon-512.png} "$WEB/"
  echo "Building WebAssembly bundle -> web/gtams.js + web/gtams.wasm ..."
  # The extra pass option keeps functions apart that are called from one place. Without it the whole game loop becomes a
  # single function of half a megabyte, and Safari on a phone may close the page while it compiles that.
  "$EMXX" -std=c++17 -O2 ${EMXX_EXTRA:-} "$ROOT/src/gtams.cpp" \
    -o "$WEB/gtams.js" \
    -sUSE_WEBGL2=1 \
    -sFULL_ES3=1 \
    -sALLOW_MEMORY_GROWTH=1 \
    -sINITIAL_MEMORY=134217728 \
    -sMAXIMUM_MEMORY=1073741824 \
    -sSTACK_SIZE=8388608 \
    -sEXPORTED_FUNCTIONS="['_main','_malloc','_free','_wasm_key','_wasm_stick','_wasm_look','_wasm_pointer','_wasm_wheel','_wasm_resize','_wasm_state','_wasm_audio_pull','_wasm_set_quality','_wasm_toggle_mute','_wasm_world_radio','_wasm_radio_level','_wasm_set_mobile','_wasm_set_touch_ui','_wasm_set_cover','_wasm_save','_wasm_release_all','_wasm_sleep','_wasm_select_weapon','_wasm_teleport','_wasm_travel_name','_wasm_char_open','_wasm_char_schema','_wasm_char_get','_wasm_char_set','_wasm_char_default','_wasm_char_edited','_wasm_char_wheel','_wasm_char_random','_wasm_char_view','_wasm_tools_menu','_wasm_dev_tp','_wasm_dev_wetbikes','_wasm_dev_bails','_wasm_dev_bail_why','_wasm_dev_hero_at','_wasm_dev_veh_info','_wasm_dev_enter_why','_wasm_dev_spots','_wasm_debug_dump','_wasm_debug_shot','_wasm_dev_place','_wasm_dev_ride','_wasm_dev_hour','_wasm_dev_pose','_wasm_dev_scene','_wasm_dev_facade_showcase','_wasm_dev_shot','_wasm_dev_cam','_wasm_dev_settle','_wasm_dev_mem','_wasm_spawn_ride','_wasm_spawn_cop','_wasm_set_vibe','_wasm_toggle_slowmo','_wasm_award_cash','_wasm_refill_ammo','_wasm_get_stat','_wasm_weather','_wasm_dev_perf','_wasm_dev_ghost','_wasm_dev_framelog','_wasm_dev_framecount']" \
    -sEXPORTED_RUNTIME_METHODS="['HEAPF32','HEAPU32']" \
    -sENVIRONMENT=web \
    -sBINARYEN_EXTRA_PASSES=--one-caller-inline-max-function-size=400 \
    -Wno-deprecated-declarations
  # Stamp a build id so index.html can cache-bust gtams.js and gtams.wasm with ?v=<id>. Every
  # rebuild produces a new id, so the browser/CDN/service-worker see brand-new URLs and can never
  # hand a player a stale bundle — no hard reload required. Hash both artifacts; the wasm is the
  # big one but the loader glue changes too.
  local HASH
  HASH=$(cat "$WEB/gtams.js" "$WEB/gtams.wasm" "$WEB/index.html" "$WEB/radio.js" | shasum -a 256 | cut -c1-12)
  local COMMIT
  COMMIT=$(git -C "$ROOT" rev-parse --short HEAD 2>/dev/null || echo "unknown")
  # Rename the artifacts with the build hash as suffix: every build lives at its own unique URL,
  # so no cache slot (browser, CDN, service worker, proxy) can ever serve an old bundle under a
  # current name. version.json points the loader at the current pair.
  rm -f "$WEB"/gtams.*.js "$WEB"/gtams.*.wasm
  mv "$WEB/gtams.js" "$WEB/gtams.$HASH.js"
  mv "$WEB/gtams.wasm" "$WEB/gtams.$HASH.wasm"
  # Build time (UTC, ISO 8601) so the loading ticket can show when this bundle was made.
  local BUILT
  BUILT=$(date -u +%Y-%m-%dT%H:%M:%SZ)
  printf '{"build":"%s","commit":"%s","built":"%s","js":"gtams.%s.js","wasm":"gtams.%s.wasm"}\n' "$HASH" "$COMMIT" "$BUILT" "$HASH" "$HASH" > "$WEB/version.json"
  echo "Build id: $HASH -> web/gtams.$HASH.{js,wasm} + web/version.json"
  ls -lh "$WEB/gtams.$HASH.js" "$WEB/gtams.$HASH.wasm" "$WEB/version.json"
}

build_macos() {
  echo "Building native macOS binary -> ./gtams ..."
  clang++ -std=c++17 -O2 -Wno-deprecated-declarations "$ROOT/src/gtams.cpp" \
    -o "$ROOT/gtams" \
    -framework Cocoa \
    -framework OpenGL \
    -framework AudioToolbox \
    -framework CoreText \
    -framework CoreGraphics \
    -framework CoreFoundation
  ls -lh "$ROOT/gtams"
}

case "$TARGET" in
  wasm)  build_wasm ;;
  macos) build_macos ;;
  all)   build_wasm && build_macos ;;
  *)
    echo "Usage: $0 [wasm|macos|all]" >&2
    exit 1
    ;;
esac
