#!/usr/bin/env bash
# Serves the profiling build (tmp/prof) and runs tools/shots/prof.mjs against it,
# all inside the gtams-prof container. Extra args pass through to prof.mjs.
set -euo pipefail
PORT="${PROF_PORT:-8799}"
cd /src/tmp/prof
python3 serve.py "$PORT" 127.0.0.1 &
SERVE_PID=$!
trap 'kill $SERVE_PID 2>/dev/null || true' EXIT
sleep 1
cd /src
exec node tools/shots/prof.mjs --url "http://127.0.0.1:${PORT}/index.html" "$@"
