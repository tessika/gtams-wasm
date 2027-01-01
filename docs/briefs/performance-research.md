# A'DAM Vibecity — rendering performance research (perf/render-optimization branch)

Status: research phase. No engine code changed yet. Everything below is measured on the
profiling build (`tmp/prof`, build `f9b2e9384bcb`, `--profiling-funcs`, emsdk 4.0.10 in
podman, matching CI) and read directly from `src/gtams.cpp`.

## 1. Measured cost map (real traces)

Environment: headless Chromium 156, real GPU (AMD Strix Halo, RADV GFX1151, ANGLE→Vulkan),
1280×720, quality 2, desktop preset, vsync 60. Frame budget 16.7 ms; CPU used per frame
8–12 ms of it. All numbers: ms/frame totals from Chrome CPU profiles, 8–12 s windows.

| Subsystem | ms/frame (range over 10 windows) | Notes |
|---|---|---|
| **World::farBake → buildFar** | **4.2–4.4 (top item everywhere)** | far-LOD tile baking, still running 120 s after load |
| Game::draw total | 3.0–5.4 | the whole render submission |
| — Renderer::render | 1.5–3.4 | passes + state setup; worst at Vondelpark (wide views) |
| — Life::draw + drawPerson | 1.0–2.2 | crowds: full IK + CPU mesh per visible NPC per frame |
| — Renderer::see | 0.4–1.9 | statics cull + LOD bucket + run merge, per pass |
| — Renderer::hang + Veil::hides | 0.5–1.5 | veil rebuild + occlusion test per instance per pass |
| — GpuMesh::upload (dyn) | 0.24–0.66 | brew + glBufferData reallocation of the dynamic mesh |
| Game::advance | 1.0–1.7 | simulation (traffic, life step, physics) |
| World::stream | 0.2–1.0 | near-tile sweep (see §3.3) |
| World::prepare + buildNear | 1.0–1.4 | near-tile assembly (budgeted 4.5 ms, one tile min) |
| Traffic::think | 0.24–0.42 | |
| Front::paint (HUD) | 0.18 | fine |

Spikes (the actual stutter):
- Intro: 14 frames at 33 ms clustered at 22–24 s (title camera arrival → fresh tiles).
- Teleports: max frames 66–166 ms (blocking 55 m ring build = 9–12 tiles × 10–40 ms each).
- Far bake: budget checked only AFTER a whole tile; one far tile costs ~4–20 ms → the
  frame that contains it doubles. This repeats every frame for minutes (§2.1).

## 2. Where the energy goes — structure findings

### 2.1 The far bake is a full-map march (biggest single consumer)
- Map = 40 m tiles over x[-4720,320] z[-1760,2840] ≈ **14,500 tiles**. farZ = 6000 and the
  main pass draws statics with maxD = 1e9 → the whole map's far meshes are drawable from
  anywhere (the horizon-filling design), so "bake everything" is intentional.
- Boot bakes only the 440 m ring (`farBootN`); the rest marches through `farOrder`
  (spawn-distance order) at 3 ms/frame (`farBackground` from `tickFrame`), **budget checked
  only after each completed tile** (`farBake`, gtams.cpp:32503). A 10–20 ms tile doubles a
  frame; the march runs every frame the game isn't late, for minutes.
- Per far tile: fresh `Kit kit;` (gtams.cpp:32509) → ~70 kit passes (bbox early-outs) →
  `cook(mesh, 128)` → FarPage commit per 320 m block.
- Hot self-times under buildFar: gtamsWayWidthAt ~0.45, Kit::gtamsGreens ~0.5,
  gtamsStreetDress ~0.4, gtamsShops ~0.3, cook 0.3–0.5, MB::vert 0.3–0.6, stamp ~0.25.

### 2.2 cook() re-allocates everything per tile (near AND far path)
`cook()` (gtams.cpp:2227) per call: quantizes verts into fresh `o.v`, allocates `key` (nt),
`std::sort`s all triangles, copies the whole index buffer (`full`), then per LOD level
allocates `tag(m.v.size())`, cells, dedup (`firstOf`), and grows `o.i` by insert. For a
20k-tri tile that is several hundred KB of transient allocations per tile, per level.

### 2.3 World::stream sweeps all ~14.5k tiles every frame
`stream()` (gtams.cpp:32614) iterates every tile each call: two box-distance computations
each, plus a fresh `std::vector<Tile*> want` per call. Measured 0.2–1.0 ms/frame — nearly
pure overhead once the world is steady-state. Near-build budget (4.5 ms) is checked
*before* each tile, so **one 10–40 ms tile always lands whole in a frame** (comment says
this is deliberate: "the nearest tile is always built").

### 2.4 Instance pipeline re-does identical work up to 7× per frame
`sortInsts` stable_sorts all instances every frame; `pickInto` (main + 3 thin + mirror +
up to 3 shadow buckets) re-transposes every instance matrix (16 floats) and re-culls per
pass; `hang` re-rasterizes the veil from up to 400 wall tris every frame; `Veil::begin`
assigns ~62k floats; `lanternLights` scans all map-wide emitters (kind 5) each night frame.

### 2.5 Crowds are rebuilt on the CPU every frame
Every visible NPC: full IK solve (`personSkel`) + `drawPerson` mesh generation into the
dynamic mesh, LOD 0/1/2 exist. Measured 1.0–2.2 ms/frame in busy places. `brew`+`commit`
for the dynamic mesh then does a full `glBufferData` reallocation.

## 3. Optimization options (ranked; no code written yet)

### Tier 1 — allocation & scan reuse (pure perf, zero visual/behavioral change)

**A1. Reuse one Kit across far-bake tiles** (farBake, scenery, init's far loop).
`Kit kit;` is constructed per tile → mesh/sol/prop vectors grow from zero and free per
tile. Keep one static/pooled Kit, `clear()` (keeps capacity) between tiles.
Risk: very low (clear semantics identical). Expected: large cut in far-bake per-tile cost
(MB::vert/vert-push churn dominates the self-times).

**A2. Reuse cook()'s scratch buffers** (key, full, tag, cells, rep vectors + o.ch).
Same pattern as A1, benefits near tiles, far tiles and boot. Risk: low (pure scratch).

**A3. Cell-index or early-out for World::stream's per-frame sweep.**
Options: (a) skip the sweep when the player moved < 8 m and no tile state changed
(recompute lazily), (b) a 160 m cell grid over tiles for want-collection. Risk: low.
Expected: removes most of the 0.2–1.0 ms/frame steady-state cost.

### Tier 2 — far-bake scheduling (behavior-neutral, visible only as faster fill-in)

**B1. Bake order by distance to the player, block-granular.** Today: one fixed
spawn-distance cursor. Change: pick the nearest *unbaked 320 m block* to the player each
time; the visible skyline near the player fills first; total work identical; FarPage
locality preserved (commits stay per block). Standing still → the local ring finishes in
seconds and per-frame cost falls to ~0 until you move (vs minutes of march today).
Risk: low-medium (queue bookkeeping); behavior = fill-in order only.

**B2. Spike control for far tiles.** The "at least one tile always goes" rule means one
expensive tile doubles a frame. With A1+A2 most tiles should drop under ~5 ms; if the
worst tiles remain >8 ms, options: check budget before *starting* a tile and defer to the
next frame when the frame is already late (progress guarantee weakened only when frames
are persistently late, which is exactly when we shouldn't bake), or cap far-bake budget
adaptively. Risk: medium (needs the progress-vs-spike tradeoff decided with data).

**B3. Blocking-radius for teleports** — blockR=55 builds 9–12 tiles in one frame
(the 66–166 ms spikes we measured). Reducing the *blocking* radius to the tiles actually
underfoot (say 15–20 m) and letting the rest stream normally would cut arrival hitches.
⚠ This is a deliberate tuning decision by the maintainer (DEV.md §7.1 "only the ring
underfoot blocks") — needs the user's OK; not a pure optimization.

### Tier 3 — renderer per-frame costs (pure perf, needs careful visual-identity checks)

**C1. Hoist instance matrix transposes** out of pickInto: compute the InstV rows once per
frame into scratch, per pass only cull + copy. Risk: low. Expected: cut of pickInto cost
proportional to instance count (worst at wide park views).
**C2. sortInsts: stable_sort → sort** (instances of one mesh are interchangeable for
opaque depth-tested drawing; verify cutout/glass order-independence) or radix by mesh.
Risk: low-medium (needs the order argument proven + screenshot diff).
**C3. Skip veil rebuild when the camera hasn't moved/turned** (title, pause, menus;
also idle frames). Risk: very low. Expected: big win on title/pause battery + CPU.
**C4. Dynamic mesh upload: orphaning buffer instead of full glBufferData** per frame.
Risk: low.
**C5. lanternLights: pre-filter emitters per neighborhood** instead of the map-wide
kind-5 scan each night frame. Risk: low.
**C6. Crowds (biggest Game::draw item):** skeleton/cache for motionless NPCs (queue
standers, sellers), and/or lower update rate for far LOD 2 people (they still get a full
IK solve today). All must keep poses identical for moving NPCs. Risk: medium (visible
frame-ratio changes on far walkers) — needs screenshot A/B. Defer until Tier 1–2 land.

### Tier 4 — build/compile level (experiment, big potential, needs A/B gates)

**D1. WASM SIMD (-msimd128).** The build doesn't enable SIMD today; all modern browsers
support it. Could speed the math-heavy loops (cook quantize/sort, MB transforms, person
skinning). Risks: numeric drift in vectorized paths (visual), code-size; needs
query_audit + diff.sh + screenshot gates and profiling A/B. Single-line build change.
**D2. Binaryen/LLVM extra passes** (e.g. -O3 link-time): measure before adopting.
**D3. Threads for far bake: rejected for now** — GitHub Pages cannot send COOP/COEP
headers, so SharedArrayBuffer/pthreads are unavailable where the game ships.

### Tier 5 — measurement tooling (dev-only, tiny)

**E1. Extend the tile audit with far-bake stats** (tiles baked, ms total, cursor/total,
worst far tile) in the existing `__tileAudit` publish — proves A1/A2/B1 wins in one look.
**E2. Keep the container profiling rig** (tools/shots/prof-env: emsdk 4.0.10 + Chromium 156 +
RADV GPU) as the repeatable measurement setup for every A/B.

## 4. Verification plan (per repo rules)

1. Same-container builds for baseline and patched (`--profiling-funcs` only for measuring).
2. `tools/harness/run.sh` gates + `tools/harness/diff.sh main` (Nieuwmarkt must not change).
3. `tools/shots/shot.mjs` scenery sets at reference spots — byte-identical targets.
4. prof.mjs windows at fixed spots/seconds (the rig) — the acceptance numbers.
5. `window.__tileAudit` before/after for near-tile costs (with E1, far too).

## 5. Open measurements — RESULTS (all runs done)

- **Far-bake march duration (Nieuwmarkt, standing still):** farBake total 4.20 ms/frame at
  30 s, 3.72 at 120 s, **absent from the profile at 240 s and 360 s** → the march finishes
  between 2 and 4 minutes after load on this fast machine; CPU drops 10.6 → 7.5 ms/frame
  once it ends. Slower machines stretch this proportionally.
- **Night (hour 23) circles:** no meaningful change vs day (CPU 9.6–12.2); lanternLights
  never appears in the top-30 — the kind-5 emitter scan is not a problem in practice.
- **`__tileAudit` after teleports (near tiles):** assemble 5.5–5.7 ms/tile, cook 1.3–1.4,
  avgVerts ~17.6k, worst tile 12.2 ms — and **`base` pass = 4.7–4.9 ms of it on EVERY tile,
  at every spot including the Overtoom 1.8 km outside base bounds**; every C-unit pass
  costs 0.0–0.2 ms off its own ground (their bbox early-outs work).
- **WEBGL_multi_draw:** available (multi=true, instanced=false) in Chromium 156/ANGLE.
- Rain and phone-preset (gLite=2) profiles still open (rain can't be forced via existing
  dev probes; phone path uses the 420 m scenery ring instead of the far bake).

## 6. New finding from the audit: the base unit pays no bounds early-out

DEV.md §7.1's builder rule ("a unit kit keeps its bbox early-out so tiles outside the unit
pay nothing") is followed by every C-unit — but `Kit::gtamsNear`/`gtamsFar` (the BASE unit,
Nieuwmarkt) predate the rule and have none: `gtamsBaseline` (kit.inc:707) calls
`gtamsWays` (kit.inc:514, scans all 820 ways) and `gtamsMasses` (kit.inc:626, scans all
1485 masses with per-entry centroid/hits tests) for every tile in Amsterdam. Consequences:
- every NEAR tile outside the centre carries ~4.8 ms of dead Nieuwmarkt scanning
  (the 12.2 ms "worst tile" ≈ base 4.8 + own unit + cook);
- every FAR tile carries the same via `gtamsFar` → the ~4–20 ms far tiles whose
  march eats 3 ms/frame for 2–4 minutes after boot;
- caveat before bounding it: `gtamsNear`/`gtamsFar` also carry MAP-WIDE passes
  (gtamsShops, gtamsRetailFronts, gtamsHouseFronts, red windows, signal poles, street
  life/dressing) that must keep running everywhere — the audit's msBase lumps them
  together. First step: split the audit into baseline vs map-wide, then bound only the
  base-table scans. The C-unit pattern + query_audit/diff.sh/screenshot gates verify it.
