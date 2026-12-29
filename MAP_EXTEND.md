# MAP_EXTEND.md — extending the GTAms city

This document teaches an agent how we extend the Amsterdam map in this repo. Follow it exactly.
It covers the coordinate system, file naming, the bake → hook → build → test pipeline, the
parallel-work division of labour, and the acceptance criteria. `DEV.md` holds the live task
board, open defects, and locked decisions; `ASSETS.md` inventories the reusable NYC engine
pieces. Read both. When they disagree, `DEV.md` wins for status and decisions.

---

## 1. The one-paragraph version

Each contiguous city strip is a numbered work unit (`C-01` … `C-99`). A unit gets its own
Python baker (`tools/bake_gtams_cXX.py`) that reads a cached OSM extract from `data/gtams/`
and writes generated data (`src/gtams/cXX_data.inc`) plus, if it draws custom geometry, a kit
file (`src/gtams/cXX_kit.inc`). The parent session hooks the data into the engine (includes,
tile dispatch, query loops, road graph, chart, MAP_* bounds), rebuilds the WASM, bumps the
cache version, and reviews in the browser. Expansion agents bake; the parent hooks and tests.
A strip ships when its sealed-route audit reads 0 and its seams match the neighbouring strips.

---

## 2. Coordinate system (never change this)

- World units are metres. `x` = east, `z` = south, `y` = up.
- Origin is the **Waag** (Nieuwmarkt): lat `52.37273788629033`, lon `4.900350012096773`.
  Projection helpers live in `tools/bake_gtams_a01.py` — import them, do not reinvent them.
- Street ground is `y = 0`. Canal surface `WATER_Y = -2.2`, canal bed `-3.2`.
- Live map bounds live in `src/gtams.cpp` under `#if GTAMS` (currently
  `MAP_X0 = -560, MAP_X1 = 320, MAP_Z0 = -800, MAP_Z1 = 360`, `gtams.cpp` ~line 4924). A new
  strip that reaches past a bound must grow that bound — parent only, and it must be recorded in
  `DEV.md`.
- Spawn `{0, 0, 28}`, yaw `-π/2` (looking north at De Waag).
- Landmark anchors: Dam ≈ `(-529, -38)`, Dam Square way `94756489` ≈ `x[-655, -399], z[-123, 37]`,
  Centraal ≈ `(-5, -680)`. Full-footprint target is the Singelgracht ring; priority growth is
  west toward Plein '40-'45 (see DEV.md growth roadmap).

## 3. Naming conventions

| Thing | Convention | Example |
| --- | --- | --- |
| Work unit id | `A-0n` for landmark/unique-façade units, `C-0n` for street strips | `C-05` |
| Baker | `tools/bake_gtams_<unit lower>.py` | `tools/bake_gtams_c05.py` |
| Generated data | `src/gtams/<unit>_data.inc` (never hand-edited) | `src/gtams/c05_data.inc` |
| Generated draw code | `src/gtams/c<unit>_kit.inc` (never hand-edited) | `src/gtams/c05_kit.inc` |
| OSM cache | `data/gtams/<unit>_osm.json` | `data/gtams/c05_osm.json` |
| Provenance | `data/gtams/<unit>_sources.json` (per macro-block: OSM way ids, references used) | `data/gtams/c05_sources.json` |
| Bake log | `DEV-C<unit>.md` at repo root | `DEV-C05.md` |
| Data symbols | all upper snake with the unit tag | `C05_WAYS`, `C05_WAYS_N`, `C05_MASSES`, `C05_MASS_17`, `C05_MASS_17_TRI`, `C05_BRIDGES`, `C05_WATERS`, `C05_X0/X1/Z0/Z1` |
| Kit entry points | `gtamsC<unit>Ways/Waters/Bridges/Masses/Baseline/Near/Far` | `gtamsC05Near` |
| Unit bounds constant | `C<unit>_X0/X1/Z0/Z1` floats in the data file | `C05_X0 = -560.0f` |

Next free strip number: check `DEV.md`'s task board and the `c*_data.inc` files before picking.
**C-04 was claimed but never delivered** (the baking agent died on provider errors twice;
nothing was written). If you take Jordaan east, take the id `C-04`; otherwise start at `C-06`.
Never reuse an id that already has files or a board row.

## 4. What a strip contains

`cXX_data.inc` is a flat list of `static const` C arrays plus tables, in this exact shape
(copy `c05_data.inc` as the reference):

- Bounds floats `CXX_X0/X1/Z0/Z1` — the strip's rectangle, snapped so the edge coincides
  with the already-baked neighbour's edge (e.g. C-05's east edge `-380` is exactly C-03's west edge).
- Ways: `CXX_WAY_<i>[]` vertex arrays + `CXX_WAY_<i>_N`, and a `GtamsWay CXX_WAYS[]` table with
  `CXX_WAYS_N`. Way kinds: `0` quiet brick carriageway, `1` red bike path, `2` sidewalk/steeg,
  `3` asphalt distributor, `4` fietsroute shared carriageway. Sidewalk/bike ways carry `offset`.
- Waters: `CXX_WATER_<i>` rings + a `GtamsWater CXX_WATERS[]` table with `CXX_WATERS_N`.
  If the strip has no water, emit an empty table with `N = 0` — queries must tolerate `N = 0`
  and never dereference a null polygon pointer.
- Bridges: same pattern, `CXX_BRIDGES[]` / `CXX_BRIDGES_N`. Empty when the strip spans no canal.
- Masses (buildings): `CXX_MASS_<i>[]` footprint rings, `CXX_MASS_<i>_TRI[][3]` earclip
  triangulation, and a `GtamsMass CXX_MASSES[]` table
  (`{p, n, tri, tn, height, cx, cz, seed}`). Heights from OSM/3DBAG where published, else ~14 m.

`cXX_kit.inc` mirrors `c05_kit.inc` exactly: `gtamsCXXWays`, `gtamsCXXWaters`,
`gtamsCXXMasses` (brick palette `0x8d5b43` family; stone `0xb0a898`/`0x9a948a` for h ≥ 30 m or
institutional blocks; roof `0x3a3d44`; facade UVs run continuously along the wall; collision is
emitted only on the fine pass for masses the tile owns), then `gtamsCXXBaseline`, `gtamsCXXNear`,
`gtamsCXXFar` gated on the unit bounds. If your strip has bridges, copy the bridge mesh code
from `c03_kit.inc` — brick welfbruggen, open arch, dark green rail, deck meets the quay at both ends.

**Kit rule:** the tile containing a mass centroid draws that whole closed shell. Every tile may
emit its own ground slab. Never stack a second copy of the same building — the baker must skip
footprints already emitted by baseline or another unit (read their `_sources.json` id lists).

## 5. The baker contract

Every baker must:

1. Keep the Waag origin and the projection from `bake_gtams_a01.py`.
2. Read a cached Overpass extract from `data/gtams/<unit>_osm.json`. Fetch fresh OSM only when
   the extract is missing; record the bbox in the baker header. Delete a cache only when the
   source data itself must change.
3. Load the neighbouring units' `_sources.json` so it does not restack their footprints.
4. Run the **corridor guard** (`tools/gtams_corridor.py`): every public way — carriageway, bike
   path, sidewalk, footway, path, steps, named steeg — is a corridor (centreline buffered by
   half the ribbon width + 0.75 m clearance). A footprint overlapping a corridor is clipped;
   one losing >55% of its area is dropped whole. Never solve a seal by deleting the way.
5. Skip footprints that cover the square, the spawn, or landmarks baked elsewhere (unless the
   unit owns that landmark shell).
6. Emit real OSM street names into the way table so street plates and the chart stay accurate.
7. Print counts (ways / masses / waters / bridges), heights, and run the **sealed-route audit**:
   sample every emitted way centreline every ~1 m; no sample may fall inside any mass of any
   unit. The count must be **0** before the strip counts as delivered.
8. Write `data/gtams/<unit>_sources.json` recording per macro-block which OSM ways and visual
   references (street-level photos, Wikimedia, OSM) the massing came from. Base every block on
   the real street's look — Amsterdam blocks are specific: canal houses 3–6 m wide with
   capitals/scale roofs, stoops, deep narrow plots; this is not a Manhattan grid.
9. Write a short `DEV-C<unit>.md`: strip rectangle, counts, what was skipped and why, audit
   result, hook instructions for the parent.

Bakers may not edit `src/gtams.cpp`, hook anything, build WASM, or bump the cache. Those are
the parent's job.

## 6. Hooking a strip (parent session only)

A strip is not live until these hooks exist. `C-05` is the freshest worked example —
`grep -n C05 src/gtams.cpp src/gtams/*.inc` shows every site. In order:

1. **Include data** in `src/gtams.cpp` after the other `c*_data.inc` includes (~line 4969):
   `#include "gtams/cXX_data.inc"`.
2. **Grow `MAP_*`** if the strip reaches past the live bounds; note the change in DEV.md.
3. **Include kit** after `kit.inc` and the other `c*_kit.inc` includes (~line 30602).
4. **Tile dispatch**: add `k.gtamsCXXNear(...)` to the `TK_GTAMS` near case and
   `k.gtamsCXXFar(...)` to the far case. **The near case has TWO copies** — one inside the
   `#ifdef __EMSCRIPTEN__` audit block (which also needs a matching `gAudit.msCXX` accumulator
   and a field in `TileAudit`/`auditPublish`) and one in the `#else` branch. Add the call to
   both or the native build silently skips the strip.
5. **`src/gtams/query.inc` — box index FIRST.** Every hot query is guarded by a bounding-box
   index built once at boot by `gtamsBuildIndex()`. Its unit tables (`ms`, `mn`, `ws`, `wn`,
   `bs`, `bn`, the water selects) have one **slot** per unit, currently 10:
   `GTAMS, C01, C02, C03, C05, C06, C04, C08, C09, C10`. Adding a unit means: grow every table
   by one slot, append the unit at the **same slot in all of them**, and use that slot in every
   `scan(..., gi.wOff[slot])` / `gi.mOff[slot]` / `gi.brOff[slot]` call. Rules learnt the hard way
   (DEV.md "Box index — the invisible-objects defect"):
   - **Take each offset inside the loop that pushes that unit's boxes.** Hoisting
     `gi.xOff[u] = size()` into its own loop above the push loop left every offset at 0 for
     months, so every C-unit was box-tested against Nieuwmarkt's boxes. The symptom was buildings,
     shops and hotels silently missing or drawn inside blocks, with no crash.
   - A unit in the query loops but missing from the index (or at the wrong slot) is invisible or
     misqueried. Run `tools/harness/run.sh` after hooking; `query_audit` must print `0 differ`
     for every query.
   - **The way-box pad (`GTAMS_WAY_PAD`, 18 m past the kerb) is load-bearing.** Don't raise it,
     and don't add a query or gate that reaches farther expecting to see more ways. It can't,
     and changing the pad re-shapes storefronts city-wide, Nieuwmarkt included.
6. **`src/gtams/query.inc` query loops** — add the unit to every loop that walks unit arrays:
   waters (`gtamsInWater`), water gap edges, way width, aside push, street distance,
   `gtamsInsideMass`, street corridor, camera-open test, facade parking, street names, bridges
   scan. All of them are box-guarded now; the guard uses the same index offsets as step 5.
7. **`src/gtams/roads.inc`** — populate the road graph from `CXX_WAYS` (copy the previous
   unit's block; the narrow-corridor one-way logic lives there).
8. **`src/gtams/chart.inc`** — map masses (`massOf`), way ribbons (`drawWay`), waters,
   bridges, audit `scan(CXX_WAYS, CXX_WAYS_N)`, street-name labels.
9. **`src/gtams/kit.inc`** — street dressing loops that enumerate all units: fietsnietje rows,
   block shopfronts (`gtamsShops`), retail edges, quay parking (`parkQuay` per way), sidewalk
   ribbon passes.
10. **`src/gtams.cpp` misc** — sidewalk ribbon loop, facade bike rows, quay parking, and the
    title-flight way table (`grep -n "C05_WAYS" src/gtams.cpp` finds the concatenated way-index
    lookup in `Front::fly`).
11. **Retail + shops** follow automatically once masses exist (they snap to faces within
    ~34 m). Check the result instead of assuming it: `tools/harness/run.sh` lists every
    undrawn anchor, mirrored frame, board facing into a building and overlapping pair, and
    `anchor <id>` / `anchor --at x z` names the gate that rejects a front.
12. **Regression gate before the hook PR:** `tools/harness/diff.sh main` rebuilds `main` and
    your tree natively, diffs every query answer and replays the real per-tile storefront
    pass. It **fails on any change inside the pure-Nieuwmarkt zone** (the reference area the user
    calls perfect). A user-requested change there goes in the `ALLOW` table of
    `tools/harness/fronts_diff.py`, with a reason, in the same PR.

**Perf gates (v78 audit, DEV.md "Streaming performance audit"):** a healthy Amsterdam tile
assembles in under ~12 ms — measure with `window.__tileAudit` after hooking. Never call
`W.stream(..., true)` with a radius over 55 m; never add a full-table scan inside a per-tile or
per-candidate loop (that is the pattern that cost 25 ms/tile before the box index); new kits
keep their unit-bounds early-out at the top of `*Near`/`*Far`.

There is an old helper `tools/xtend_parent_loops.py` that duplicated `C01_*` loops into
`C02_*`/`C03_*`; it is stale (only knows those tags). It's easier and safer to grep the
previous unit's tag and mirror each hit by hand.

## 7. Build, cache, test (parent session only)

```sh
./build.sh wasm                 # em++ -> web/gtams.<hash>.js + web/gtams.<hash>.wasm + web/version.json
tools/harness/run.sh            # native gates: query_audit + retail_audit (must exit 0)
tools/harness/diff.sh main      # regression gate vs main (must exit 0)
```

WASM is the shipped build (GitHub Actions). The native harness only measures; it compiles the
engine's own `query.inc` and the storefront code extracted verbatim from `kit.inc`.

Cache busting is automatic: every build renames the artifacts to `gtams.<hash>.*` and
`version.json` points the loader at the pair, so no manual `?v=` or `sw.js` bump is needed.
Commit the rebuilt `web/` bundle as its own commit after each major source commit, then hand
the user a test checkpoint. The user tests every major change in the browser before the next one.

Test server: `http://moysas-mac-studio:8777/index.html` (never 127.0.0.1). It serves this
checkout's `web/`; confirm `curl http://moysas-mac-studio:8777/version.json` shows your build.

Review checklist in the browser:

- walk the seam streets between the new strip and its neighbour: no gaps, no overlapping
  walls, no double buildings, road ribbons meet
- walk one steeg the corridor guard was supposed to save
- drive the widest street in the strip; check parking rows and one-way signs (`Module._wasm_road_counts()`)
- open the map (M): the new streets appear, names correct, Amsterdam plan not Manhattan
- title camera finds a built street in the new strip
- no player can be sealed in; spawn and one fast-travel spot still work
- storefront lettering reads the right way round (mirrored boards = a left-handed frame)
- branded fronts appear on the street-facing wall, never on a party wall or a back alley

Console dev tools (no key bindings, never shown in game). Paste this helper first:

```js
const P = Module._malloc(64);
const F = (n) => Array.from(Module.HEAPF32.subarray(P >> 2, (P >> 2) + n));
pose  = () => { Module._wasm_dev_pose(P); const [x, z, y] = F(3); return `x=${x.toFixed(1)} z=${z.toFixed(1)} yaw=${y.toFixed(2)}`; };
scene = () => { Module._wasm_dev_scene(P); return F(10).map(v => v.toFixed(1)).join(' '); };
tp    = (x, z, y) => { Module._wasm_dev_tp(x, z, y); setTimeout(() => console.log(pose(), '|', scene()), 1500); };
```

- `tp(x, z, yaw)` / `Module._wasm_dev_tp(x, z, yaw)`: leaves the title, warps, and **snaps to the
  nearest carriageway or >= 3.2 m shopping street within 40 m**. A warp beside a wall can land
  on the alley behind it; pick the target with the harness `tp` logic (DEV.md).
  `yaw = atan2(dz, dx)` faces the direction (dx, dz).
- `pose()`: x, z, yaw. `scene()`: corridor, nearest mass, nearest way, anchors within 30 m,
  draw tally, way kind, raw vs box carriageway distance, index ready, way count.
- `Module._wasm_dev_hour(h)` freezes the clock (13 = daylight). `_wasm_teleport(spot)` takes a
  fast-travel spot index. Also `_wasm_road_counts()`, `_wasm_toggle_audit()`,
  `_wasm_fascia_probe(k)`.

Do not mark a strip done in DEV.md until this browser pass happened. Record what still looks
wrong in `DEV-C<unit>.md`.

## 8. Division of labour

- **Expansion agent**: pick one open strip from the DEV.md board, claim it (name on the board),
  fetch/cache OSM, write the baker, run it, audit to 0, write `_sources.json` and `DEV-C<unit>.md`
  with hook instructions. Deliver on a `city/cXX-...` branch as a bake PR (§9). Do NOT touch
  `src/gtams.cpp`, `kit.inc`, `query.inc`, `roads.inc`, `chart.inc`, `web/`, or the cache. Do NOT
  build WASM. Do NOT commit to `main`. Deliver in one block: one strip per delivery, never batch
  two strips.
- **Parent session**: review the bake, apply the hooks (§6), build, bump cache, browser-test,
  update DEV.md board and handover log, schedule the next contiguous strip.
- **Detailing pass** (separate, usually parent): storefront fronts, named fascias, gable
  dressing, planting, furniture, plaza life. Skeleton-plus-accurate-massing is all expansion
  owes. Dress a strip when the user prioritises it or the ring is covered.
- Recycling: prefer adapting existing builders from `ASSETS.md` over new geometry
  (pushcarts, sandwich boards, planters, `park()` for green space, church spires / water
  towers as small landmarks, `subway()` adapted to undergronde). Keep NYC originals intact
  behind `#if GTAMS`.

## 9. Git workflow: branches and PRs (mandatory)

The remote is GitHub (`tessika/gtams-wasm`), `gh` CLI is installed and authenticated. Every
city extension lands through a branch and a pull request — never commit strip work directly
to `main`.

### Branch naming

| Work | Branch | Example |
| --- | --- | --- |
| Strip bake (expansion agent) | `city/cXX-short-name` | `city/c06-jordaan-west` |
| Engine hook + build (parent) | `hook/cXX-short-name` | `hook/c06-jordaan-west` |
| Detailing pass | `dress/<area-or-topic>` | `dress/dam-square-facades` |

One branch per strip, two PRs per strip, in this order — data first, hook second:

1. **Bake PR (expansion agent).** Branch off `main`. The PR contains only new/own files:
   `tools/bake_gtams_cXX.py`, `src/gtams/cXX_data.inc`, `src/gtams/cXX_kit.inc`,
   `data/gtams/cXX_osm.json`, `data/gtams/cXX_sources.json`, `DEV-CXX.md`. **No edits to
   shared files** (`src/gtams.cpp`, `kit.inc`, `query.inc`, `roads.inc`, `chart.inc`, `web/`)
   — those belong to the hook PR, so bake PRs never conflict with each other. Commit message:
   `GTAms: C-XX <strip name> — <counts>, audit 0 sealed`. Open with
   `gh pr create --title "GTAms: C-XX <strip name>" --body ...` (body: counts, strip rect,
   audit result, hook instructions summary, link to `DEV-CXX.md`). Leave it for parent review.
2. **Hook PR (parent session).** After the bake PR merges, branch `hook/cXX-...` off `main`.
   It contains the §6 hook edits, the grown `MAP_*` bounds, the rebuilt `web/gtams.js` /
   `web/gtams.wasm`, and the lockstep cache bump (`sw.js` + every `?v=` in `index.html`).
   Commit message: `GTAms: hook C-XX — MAP_<axis>=<value>, v=<n>`. Only one hook PR is open
   at a time: hooks touch the same shared loops and would conflict, so serialize them.
3. Merge the hook PR only after the §7 browser pass. If the review finds strip defects, send
   them back as a fix commit on the **bake** branch and re-bake; do not patch generated data
   by hand.

Rules that keep history elegant:

- Never `git push origin main`. Never force-push a branch with an open PR.
- Generated `.inc` data and baked `web/gtams.js` / `web/gtams.wasm` are committed (the game
  ships as static files), but they are never hand-edited — regenerate or rebuild.
- Keep each PR scoped to one strip. Do not mix two strips, or a strip with unrelated cleanup,
  into one PR.
- Update the DEV.md task board row in the hook PR, not the bake PR (the board tracks delivery
  status, which lands with the hook).
- If a previous agent died mid-strip leaving uncommitted work (C-04 pattern), check
  `git status` and `git stash list` before starting; salvage what exists onto a new branch
  instead of re-baking blind.

## 10. Acceptance criteria (hard gates)

1. OSM accuracy: street positions, canal polylines, and bridge locations verified against OSM.
2. Sealed-route audit = 0 samples inside masses; steegs and sidewalks stay walkable.
3. Seams: strip edges snap to neighbours' coordinates exactly; no gaps, no overlaps.
4. No stacked duplicates of footprints owned by other units.
5. WASM builds clean (`em++` with no new warnings); `#define GTAMS 1` stays on.
5a. `tools/harness/run.sh` exits 0 (`0 differ` on every query; no missing must-draw anchor,
    0 mirrored frames, 0 boards facing into a building) and `tools/harness/diff.sh main` exits 0
    (no unexplained change in the pure-Nieuwmarkt zone).
6. Browser pass done; defects recorded honestly in `DEV-C<unit>.md` and DEV.md.
7. Provenance file exists; every macro-block traceable to OSM ids and a visual reference.
8. `window.__tileAudit` after the hook: tile assemble stays under ~12 ms average and no new
   long tasks (>100 ms) appear outside the loader (see DEV.md "Streaming performance audit").

## 11. Failure modes we have already paid for

- **Agents editing shared hooks blind** duplicated function bodies in `chart.inc` (C-03's first
  attempt) and left the tree uncompilable. Only the parent hooks, and only in the hook PR (§9).
- **Blind re-bakes after an agent died.** C-04 was claimed twice; both agents died on provider
  errors and left nothing. Before re-tasking a dead strip, check the branch list
  (`git branch -r | grep city/`) and `git status` — a half-finished branch may hold usable work.
- **Midpoint-only footprint rejection** sealed dozens of stegen and bike paths. That is what
  the corridor guard exists to prevent — never regress to the midpoint test.
- **Building a storefront frame from the edge tangent** mirrored boards. The v59 rule ("flip
  tangent and normal together") was only right for counter-clockwise footprints. About half the
  C-unit footprints are clockwise, and 69 boards came out mirrored. Always take the street
  normal (`-inward`) and get the right vector from `Kit::gtamsFrontRight(inward)`. The harness
  counts `mirrored frames`, which must be 0.
- **Box-index offsets hoisted out of the push loop** (all 0): every C-unit query used
  Nieuwmarkt's boxes. Most fronts outside Nieuwmarkt vanished or were drawn inside blocks, and
  later agents widened global gates to compensate. See §6 step 5.
- **Widening a global gate to fix one area** (`be16f8b`: shop reach 11 -> 24 m, corridor give-up
  14 -> 26 m) treated a symptom and risked every working street. Find the rejecting gate first
  (`anchor <id>`), fix the data when it's the data, and fix the engine only with proof.
- **Trusting `tools/gtams_place.py` as the engine.** It skips C06/C10, uses a 14 m give-up, has
  no box index and passes `keep: true` rows unchecked. "Placed" there doesn't mean drawn.
- **Anchors on party walls or short edges.** The engine takes the nearest edge that passes
  the corridor gate and only then requires 4.2 m of span, so an anchor beside a short or shared
  wall never draws (or draws inside the block). Place anchors in front of the real street
  facade; check with `anchor --at x z`.
- **Hand-editing generated `*_data.inc`.** Two bridge fixes (`48a8aca` Stationsplein, `ac90e8b`
  Sint Nicolaasbrug) were edits to `c03_data.inc`; the next re-bake (`910fe47`) silently undid
  both. Generated data is output: fix the baker, re-bake, and check that the re-bake of an
  unchanged baker reproduces the file byte for byte (`cmp`) before trusting it.
- **One crossing baked as parallel lane decks.** OSM draws a wide bridge as several `bridge=yes`
  ways (road, tram, service, footways). Baked separately they overlap with different arches:
  false floors, and rails and side walls through the middle. Bakers call
  `tools/gtams_bridges.merge_parallel_decks()`, which turns each group into one flat deck.
- **Treating a neighbour's fetched extract as its claim.** C03/C04/C05 skipped every id in
  `base_osm.json`, but base only emits buildings whose centroid lies in its box. Real buildings in
  between were drawn by nobody: two holes (~56 m and ~47 m) in the Damrak west facade, 93
  buildings and three street segments missing in all. Ownership is what a unit **emitted**:
  read `data/gtams/<unit>_sources.json` (`osm_way_ids`). Base writes `base_sources.json` now.
  Never infer ownership from another unit's OSM cache.
- **Dropping building passages but keeping the building.** `tunnel`/`covered=building_passage`
  ways are public routes under a building (Dirk van Hasseltssteeg, Beurspassage, a stretch of
  Nieuwendijk). Treated as "indoor", they became walls and dead ends. Bakers call
  `tools/gtams_passages.apply_building_passages(osm)` right after `fetch_osm()`: the passage is
  emitted as a street and the building is split along it (every piece kept). Centraal's own
  tunnels are left to the station work. Check with the harness dead-end and seal scans.
- **Mixing `&&` and `||`** in per-unit scan chains (`gtamsCamOpen`): "all clear" chains are
  all `&&`, "inside any" chains are all `||`.
- **Hotels as shop boards.** Hotels use the hotel entrance (`hotelDoor`, `inns()` from
  `GTAMS_INN0`) and own their frontage. Coffeeshops are story destinations: real brand, dark
  tinted windows, never dealt to a random wall.
- **Split cache bumps** (bumping `gtams.js` but not `gtams.wasm`'s `?v=`) produce a mixed pair
  that fails at load. Bump every reference together.
- **Skipping shops to avoid seals** was rejected by the user: keep the real connection, clip
  the footprint, and if the footprint is mostly corridor, drop it — but never delete the way.