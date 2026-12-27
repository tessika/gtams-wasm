# GTAMS coffeeshop data

This folder holds later-use sign descriptors. The canonical location table is
`data/gtams/coffeeshops.json`. The generated C++ table is `src/gtams/shops.inc`.

Do not include `shops.inc` from `src/gridlock.cpp` until a dedicated shops pass
is ready. Other agents are still working on the engine, kit, story, and map
bounds.

## Rebuild

```
python3 tools/bake_gtams_shops.py
```

The baker reads `data/gtams/coffeeshops_src.json` when present, fetches OSM and
the municipal horeca extract when those keys are missing, reads the Amsterdam
Coffeeshop Directory type icons and history chart, geocodes leftover addresses
with PDOK, then rewrites the JSON table, `shops.inc`, and the per-shop
descriptors.

Sources used for the table:

- OpenStreetMap Overpass (`shop=cannabis`, plus cafe nodes only when tags
  clearly identify a coffeeshop)
- Gemeente Amsterdam horeca exploitatievergunning, `zaakSpecificatie=coffeeshop`
- Gemeente Amsterdam gedooglijst 2026
- coffeeshopdirect.com Amsterdam type list and shop-history chart
- PDOK Locatieserver for leftover addresses

`coffeeshops.json` also has an `unplaced` array for directory shops whose
address could not be geocoded confidently. Those rows stay out of `shops.inc`
so they are not drawn at the Waag origin.

## Include later

```cpp
#include "gtams/shops.inc"
```

`GtamsShop` fields:

- `id` — stable slug
- `name` — display / sign name
- `address` — street address
- `district` — honest neighbourhood label
- `x`, `z` — metres from the Waag origin; x east, z south
- `status` — `0` open, `1` closed, `2` unknown

Closed shops stay in the table so older maps and later districts can still
place a historical front. Filter on `status` at runtime if a pass wants only
open shops. Predecessor names at a door that is still open are listed in
`former_names` on the current shop rather than as a second front at the same
coordinates.

Current baseline map bounds are about `x -150..190`, `z -180..220`. Shops
outside those bounds are recorded for later districts.

## Descriptors

Each `data/gtams/shops/<id>.json` file is data only: display name, short sign
line, entrance street, facade note, and public reference URLs. Front colours
are filled only when a source supports them; otherwise they stay `unknown`.
Do not download copyrighted photos into the repo.

`index.json` lists every descriptor file.
