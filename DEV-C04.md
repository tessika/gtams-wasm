# DEV-C04 — Jordaan east: the Singel canal ring west of C-03

Bake log for work unit **C-04**. Generated files: `src/gtams/c04_data.inc`,
`src/gtams/c04_kit.inc`. Baker: `tools/bake_gtams_c04.py`. Provenance:
`data/gtams/c04_sources.json`. OSM cache: `data/gtams/c04_osm.json`.

## Strip rectangle (snaps to every neighbour)

| Edge | Value | Neighbour |
| --- | --- | --- |
| east | `x = -380` | C-03 west edge (z −780..−230) |
| south | `z = -230` | C-05 / C-02 / C-01 north edge |
| west | `x = -560` | live `MAP_X0` (no bounds growth needed) |
| north | `z = -800` | live `MAP_Z0` |

Mass ownership is half-open `[x0, x1) × [z0, z1)` on the east/south seams so no
footprint is claimed by two units; streets clip exactly at the seam edges and the
prior unit's complementary half meets them there.

## Counts

- **172 ways** (carriageway, red bike path, sidewalk/steeg ribbons; offsets baked in)
- **4 bridges** — Haarlemmersluis (cycleway, 3.6 m), Singel crossing (8.0 m),
  Corsgenbrug (8.0 m), one unnamed footway (3.4 m). All `bridge=yes`; their
  `layer=1` is the deck rising over water and is kept (the baker only skips
  layer≠0 decks that are *not* tagged as bridges).
- **6 waters** — the Singel and Brouwersgracht rings plus the Westerdok corner:
  ids 74080121, 74080160, 74081609, 74082168, 74083510, 1308400524.
- **400 masses**, 240 clipped by the corridor guard. Heights from OSM
  `height`/`building:levels`, default 14.9 m — Jordaan canal houses 3–6 m wide,
  deep narrow plots, exactly as OSM maps them.

## Guards

- **Corridor guard** (`tools/gtams_corridor.py`, CLEARANCE 0.75 m, DROP_FRACTION 0.55):
  every public way — carriageway, bike path, sidewalk, footway, steeg, steps — is a
  corridor. Footprints overlapping one are clipped; footprints losing >55% are dropped.
  Steegs and sidewalk ribbons stay open (no midpoint test anywhere).
- **Swallow guard**: no emitted way centreline sample may sit inside a mass.
- **Sealed-route audit: 0 centre samples inside a mass** (re-run after every bake).
- Indoor / covered / tunnel / elevated-not-bridge ways stay out of the street graph
  (Beurspassage and friends skipped, logged in the sources file).
- Prior-unit restack protection: base ids from `base_osm.json`, emitted ids from the
  c01/c02/c03/c05/c06 sources files. **Seam continuations**: 17 prior ways that
  cross into this strip (Prins Hendrikkade, Nieuwezijds Voorburgwal, Nieuwezijds
  Kolk, Droogbak, Nieuwe Westerdokstraat, Spuistraat…) are re-emitted clipped to
  this strip only — the prior unit owns the complementary half. Prins Hendrikkade
  keeps the C-03 distributor profile so both seam halves carry the same ribbon class.

## Skips (39, all logged with reason + OSM id in `c04_sources.json`)

street-indoor 12, street-strip 13 (grazing fragments < 1.2 m), street-skip 3
(Beurspassage et al.), building-corridor-dropped 4, building-corridor-thin 3,
street-base 2, bridge-construction 1 (Melkmeisjesbrug), water-prior 1 (74082254, C-03 owns).

## Hook instructions (parent session)

1. `src/gtams.cpp`: `#include "gtams/c04_data.inc"` after `c05_data.inc` (~line 4975);
   `#include "gtams/c04_kit.inc"` after `c05_kit.inc` (~line 30656). No `MAP_*` change.
2. Tile dispatch: `k.gtamsC04Near(...)` in the `TK_GTAMS` near case — **both** copies
   (the `__EMSCRIPTEN__` audit block needs `gAudit.msC04` + a `TileAudit` field too) —
   and `k.gtamsC04Far(...)` in the far case.
3. `src/gtams/query.inc`: grow the box-index unit arrays `[6]`→`[7]` (ms/mn/ws/wn/bs/bn),
   add `C04_*` to `gtamsBuildIndex`, extend the water ternaries (`u == 4 ? C04_WATERS : …`)
   and every `scan(C05_*, …)` site with its `C04_*` twin. C-04 has bridges, so add
   `scan(C04_BRIDGES, C04_BRIDGES_N, gi.brOff[5])` to `gtamsOnBridge` (index slot: the
   bridge array order is base, c01, c02, c03, c05(empty), c04 — keep offsets consistent).
4. `src/gtams/roads.inc`: copy the `C03_WAYS` block for `C04_WAYS` (one-way narrow-corridor
   logic included).
5. `src/gtams/chart.inc`: `massOf`, `drawWay`, `scan(C04_WAYS, …)`, `nameWay` loops.
6. `src/gtams/kit.inc`: fietsnietje rows, `gtamsShops` block-front loop, retail edge
   loop, sidewalk ribbon pass, quay parking (`parkQuay(C04_WAYS[i])`), aside scans.
7. `src/gtams.cpp` misc: sidewalk ribbon WalkNet loop (the `C03_WAYS` kind-2 block ~line
   53752), facade bike rows (~line 68037), `parkQuay` (~line 68140), title-flight way
   table (`Front::fly`, ~line 78283 — add `C04_WAYS_N` to `wayN` and the index lookup).
8. Build (`./build.sh wasm`), no cache bump needed beyond the usual lockstep, browser
   pass: walk the seams (x = −380 meets C-03, z = −230 meets C-05/C-02), cross one
   Jordaan bridge, check the map shows the Singel ring and steeg names.

## Review notes

- Skeleton-plus-accurate-massing only, per the division of labour: canal-house dressing
  (stoops, green doors, gables, named fascias) is a later pass.
- The strip is inside the live bounds, so no SYS-06 pressure from this unit yet.