# Performance brief — rendering stutter, findings and proposed work

**For:** the development team — to read, verify and consider. Nothing below is implemented;
all of it sits on the `perf/render-optimization` branch. Full measurement log and raw
numbers: `docs/briefs/performance-research.md`.

**How this was measured** (so anyone can reproduce and verify):
profiling build (`--profiling-funcs`, emsdk 4.0.10 in a podman container, same toolchain as
CI) served locally and driven by headless Chromium 156 with a real GPU (AMD Strix Halo,
RADV, ANGLE→Vulkan), traced via `tools/shots/prof.mjs` (windows at fixed seconds and spots)
plus a circle-walk stress script (teleport → walk in circles so every direction streams
fresh tiles) and `window.__tileAudit`. Rig + scripts: `tools/shots/prof-env/` (Dockerfile,
`run_prof.sh`, `circles.mjs`); they need nothing installed on the host.

---

## The short version

The game is vsync-locked at 60 fps on the reference machine with 8–12 ms of CPU per frame;
the stutter we sometimes feel is **not the steady state** — it is burst work. Three
measured causes, in order of cost:

1. **The far-LOD bake marches through the whole map for 2–4 minutes after every load**
   (`World::farBake`, ~4.3 ms/frame average, one 10–20 ms far tile landing whole in a
   frame each time the budget check comes too late). It finished between 2 and 4 minutes
   after load on our fast machine; players on slower machines pay proportionally longer,
   with bigger spikes.
2. **The BASE unit (Nieuwmarkt) pays no tile-bounds early-out** — every tile built anywhere
   in Amsterdam also scans the 820 base ways and 1485 base masses (~4.8 ms of dead work
   per tile; measured by the kit audit at spots as far as the Overtoom). Every C-unit pays
   0.0–0.2 ms off its own ground — the base predates the §7.1 builder rule and never got
   the guard. This multiplies both near-tile builds (worst tile 12.2 ms) and every far
   tile.
3. **Per-tile and per-frame allocation churn**: a fresh `Kit` per far tile, `cook()`
   re-allocating and re-sorting all its scratch per tile, `World::stream` sweeping all
   ~14.5k tiles every frame, the instance pipeline re-transposing the same matrices up to
   7× per frame, the veil re-rasterizing every frame even on a still camera, the dynamic
   mesh fully re-allocated per frame.

Teleports hitch 66–166 ms by design (the blocking 55 m ring builds 9–12 tiles in one
frame, 10–40 ms each — `blockR = 55` is a deliberate tuning decision, see "needs a
decision" below).

## What we propose (ranked; none implemented)

| # | Change | Mechanism | Expected effect | Risk |
|---|---|---|---|---|
| 1 | **Split the kit audit's `base` figure** into base-table passes vs the map-wide passes (shops, retail, house fronts) it currently lumps together | tiny audit change, gives the real number before touching kit code | measurement only | none |
| 2 | **Bounds early-out for the BASE unit** (`gtamsBaseline`'s ways/waters/bridges/masses), same pattern every C-unit already has — map-wide passes stay unbounded | one guard at the top of the base-table passes | near tiles outside the centre drop from ~12 ms worst to ~2–4 ms; every far tile shrinks the same way; the far march shortens proportionally | low — the C-unit pattern is proven; `query_audit`, `diff.sh`, retail audit and screenshot sets must stay identical |
| 3 | **Reuse allocations in the tile paths**: one pooled `Kit` across far-bake tiles (`farBake` news a fresh one per tile today), `cook()` scratch buffers kept across calls | capacity retention instead of grow-from-zero + free per tile | large cut in per-tile cost, less allocator pressure (far march + near stream both) | low |
| 4 | **Player-local far-bake order** (nearest un-baked 320 m block to the player, FarPage block commits unchanged) instead of the fixed spawn-distance cursor | queueing change only; total work identical | the skyline around the player fills first; standing still, the churn ends in seconds instead of minutes | low-medium |
| 5 | **Skip `World::stream`'s 14.5k-tile sweep** when the player hasn't moved meaningfully and no tile state changed | cache the last sweep | removes most of a 0.2–1.0 ms/frame fixed cost | low |
| 6 | **Renderer fixed costs**: hoist the per-instance matrix transposes out of `pickInto` (computed identically up to 7×/frame); skip the veil rebuild when the camera hasn't moved (title/pause); orphaning buffer for the dynamic mesh instead of full `glBufferData` | local changes in `Renderer` | shaves the biggest `Game::draw` items (see→1.9, hides→1.0, upload→0.7 ms/frame at wide views) | low-medium; needs screenshot A/B |
| 7 | **`-msimd128` build experiment** (SIMD is off today; every modern browser supports it) | one build flag; autovectorizes the math-heavy loops (cook quantize/sort, mesh building, skinning) | unknown until A/B'd — potentially large on cook/skinning | medium — numeric drift possible; must pass the full gate set + profiling A/B before adopting |
| — | Threads for the far bake | considered and rejected: GitHub Pages cannot send the COOP/COEP headers `SharedArrayBuffer` needs | — | — |

**Needs a decision from the maintainer** (behavior, not pure perf): the teleport hitch is
`blockR = 55` building the full underfoot ring in one frame. Blocking only the tiles the
player actually stands on (say ≤ 20 m) and streaming the rest would cut the 66–166 ms
arrival spikes, but that constant was tuned deliberately (§7.1) and risks a moment of
unbuilt ground under the player. We recommend leaving it until 2–3 land and the remaining
hitch is re-measured.

## Order of work and proof obligations

Each step lands separately, measured before and after with the same rig: same-container
builds, `tools/harness/run.sh` + `tools/harness/diff.sh main` green, `tools/shots/shot.mjs`
scenery sets byte-identical at reference spots, `__tileAudit` and the prof windows as the
acceptance numbers. Steps 1–3 are pure performance with zero intended behavioral or
visual change and are the recommended first batch; 4–6 next; 7 last and only with full
gates.

## Addendum (2027-01-01 evening): the high-speed "gulp" — found and fixed on this branch

After rebasing onto main (14 new commits), high-speed riding (nitro sportbike) showed brief
"gulps": 33 ms double-frames while streaming tiles. Profiling named the cause — **main's own
`de8ef34` (Sint Antoniesbreestraat second pass)**, not the perf patches:

- `gtamsSabFronts` recollected the street's 512-point centreline from every way of every unit
  **per tile**, ran a 512-point `sideOf()` loop **before** its cheap z-band test, and never
  tested the tile: **every tile in the city stacked up to 64 copies of the street's faces into
  its own mesh**. Near tiles: 5.8 → **20.3 ms**, 18k → **41k verts**; a streamed tile became a
  33 ms frame at speed.
- Fixed in `src/gtams/street_extras.inc`: centreline cached once, tile early-out, each face
  drawn only by the tile holding its midpoint, cheap band before the scans. Result: near
  assemble **2.8–3.1 ms/tile**, worst tile **13.4 ms**, **0 frames over 20 ms** in the
  high-speed repro, SAB screenshots pixel-identical. `tools/audit_tile_scans.py` now flags this
  shape statically (it catches the pre-fix function, passes the fixed tree).
- The same pass added box pre-tests to four more per-tile loops the new scanner pointed at
  (`gtamsStreetLife`, `gtamsQuayTrees`, `gtamsOnCycle`, `gtamsStreetName`).

## Verified non-problems (so nobody re-chases them)

- Night (hour 23): no meaningful extra cost; the lantern emitter scan never shows up.
- HUD (`Front::paint` 0.18 ms), traffic sim (`Traffic::think` ≤ 0.42 ms), game logic
  (`Game::advance` ≤ 1.7 ms) — all fine at current scale.
- `WEBGL_multi_draw` is available and used where it matters (non-instanced variant).
- GPU is not the bottleneck on the reference machine (vsync-locked; CPU 8–12 ms/frame);
  the wins above are all CPU-side, which is what weaker machines starve on.
