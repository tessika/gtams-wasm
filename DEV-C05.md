# C-05 Nieuwendijk corridor / Dam noordoost

Baked inline by the main session after the bake subagent died twice on provider errors
(`We're having trouble finding the resource you requested`). Overpass data had already
landed at `data/gtams/c05_osm.json` (1.2 MB, 1571 elements) before the crash, so the
bake itself ran locally via `tools/bake_gtams_c05.py`.

## Strip

`x [-560, -380]`, `z [-230, -82]`. Fills the empty pocket northeast of Dam Square:
Nieuwendijk, Gravenstraat, Eggertstraat, Mozes en Aäronstraat, 't Hol, Valkensteeg,
Blaeustraat, Blaeu Erf, Beurspassage, and the flanking block interiors between the
C-02 seam (west `x=-470`, north `z=-230`) and C-03 (west `x=-380`).

`MAP_X0` grew from `-470` to `-560` in `src/gtams.cpp` to carry the new west edge.

## Output

`src/gtams/c05_data.inc` (regenerate with `python3 tools/bake_gtams_c05.py`):

- **13 way ribbons** — Nieuwendijk's shopping frontage plus the steeg and alley network
- **0 bridges, 0 waters** — nothing new over or beside water in this pocket
- **42 masses**, skeleton shells; heights from OSM where published, default 14 m

Skipped: only buildings already emitted by baseline / C-01 / C-02 / C-03 (no restacking).
Per the user directive ("we should NOT skip anything"), the baker carries no
`SKIP_STREET_NAMES`, no `INDOOR_STREET_NAMES`, and no indoor/covered check — covered
passages and the Nieuwendijk footway connector (way `266639445`) all ship. Streets are
never clipped away from Dam Square either; the earlier agent-invented "do not fill Dam
Square" rule is dead (see DEV.md correction, 2026-12-28).

## Corridor guard

Every public way is buffered by half-width + 0.75 m clearance. Masses overlapping a
corridor are clipped; masses losing >55% of area are dropped as slivers. Audit on the
baked strip: **0 sealed street samples**.

Provenance: `data/gtams/c05_sources.json`.

## Engine hook

- `src/gtams/c05_kit.inc` — `gtamsC05Ways/Waters/Masses/Baseline/Near/Far`, mirrors
  `c03_kit.inc`; no bridge/water mesh (none exist in the strip)
- `src/gtams.cpp` — include pair, `MAP_X0 = -560`, tile near/far dispatch, sidewalk
  ribbon loop, facade bike rows, quay parking, title-flight way table
- `src/gtams/query.inc` — waters, water gap, way width, aside, street distance, inside
  mass, street corridor, camera open, facade park, street name
- `src/gtams/roads.inc` — road graph population for `C05_WAYS`
- `src/gtams/chart.inc` — map masses, way ribbons, audit scan, street name labels
- `src/gtams/kit.inc` — fietsnietjes rows, block shopfronts, OSM retail edges, street
  life (trees/planters/benches), cycle-path detection, crowd heading toward street

Build: `./build.sh wasm` clean (3 pre-existing warnings, 0 errors).
Cache bumped `v=69` -> `v=70` in `web/index.html` and `web/sw.js`.

## Next after this

- Unit C-06: Dam Square plaza life — crowds, bikes, hot dog vendors, market clutter,
  with the Royal Palace and Nieuwe Kerk shells standing on the plaza edges
- Growth west toward Plein '40-'45 (`x ≈ -5354`) needs `SYS-06` dynamic loading past
  roughly `x ≈ -1500`; recorded in DEV.md
