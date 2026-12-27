# C-01 west strip, part 1

Parallel log for work unit C-01. This run delivered **one** contiguous playable strip and then stopped. Shared engine files listed on the C-01 claim were not edited here.

## What this part covers

Grow the Nieuwmarkt street skeleton west from the live built edge `MAP_X0 = -320` toward Damstraat and Damrak mid.

Walkable OSM streets added or completed in this strip:

- Damstraat itself is already in `base_data.inc` (way `7371241` / `38314622`) and stays there
- Pijlsteeg west continuation, including the building-passage stretch that OSM still treats as the alley
- Steenhouwerssteeg, Pieter Jacobszstraat, Pieter Jacobszdwarsstraat
- Sint Pieterspoortsteeg and Sint Pietershalsteeg, clipped at the west strip edge
- Beursplein carriageway and sidewalks; Beursplein square stays open
- Damrak tertiary, sidewalks, and red cycleway on the Damrak-mid stretch that sits in this strip

Closed exterior masses: 54 OSM buildings whose centroids sit west of `-320` and inside the strip. Skeleton shells only. No interiors. No shop fronts.

Skipped on purpose:

- OSM building `266940974` (about 8000 m² at Damstraat / Pijlsteeg). Its footprint swallows Pijlsteeg, so extruding it would seal the alley
- Dam Square OSM way `94756489` and every way named `Dam`
- Beurspassage (`457309599`, `457309601`, `457309602`), a covered indoor passage
- Ways already baked by the Nieuwmarkt baseline, so ribbons are not stacked twice

Canals and bridges in this strip were already emitted by the baseline because those OSM ways overlapped the live map:

- Oudezijds Voorburgwal water polygons, including `74079717` and `455496957`
- Varkenssluis, OSM way `38314621`, brug 204
- Sint-Jansbrug, OSM way `38314619`, brug 205

This bake therefore emits `C01_WATERS_N = 0` and `C01_BRIDGES_N = 0`. Clearances used for the record, not re-emitted:

| Bridge | OSM | Doorvaarthoogte | Width |
| --- | --- | --- | --- |
| Varkenssluis | 38314621 | 2.06 m (Wikipedia OZ Voorburgwal brug 204) | 5.18 m |
| Sint-Jansbrug | 38314619 | 2.68 m (Water&Wind / GrachtAlert brug 205) | 15.99 m |

## Local bounds

Waag origin unchanged: `52.37273788629033 N`, `4.900350012096773 E`. `x` east, `z` south.

```
C01_X0 = -400, C01_X1 = -300
C01_Z0 = -230, C01_Z1 = 180
C01_OLD_WEST = -320
```

The west edge sits on the Dam Square east lip. OSM square way `94756489` reaches `x ≈ -398.9`. No baked C-01 vertex lies inside that square.

The east overlap `x[-320, -300]` stitches to the live map. Masses are only those the baseline skipped (`cx < -320`).

North edge keeps Damrak mid (`x ≈ -378`, `z ≈ -196`) and Beursplein. South edge stops before Nes / Grimburgwal / Lommertbrug.

Emitted geometry after bake: 24 street ribbons, 54 masses, 0 new waters, 0 new bridges. Ribbon and mass sample `x[-400.0, -320.6]`, `z[-221.3, 179.2]`. Some footprints extend a few metres past the strip AABB; centroids stay inside.

## Sources

- Projection: `tools/bake_gtams_a01.py` (`LAT0` / `LON0`, local metres)
- OSM Overpass extract: `data/gtams/c01_osm.json`, bbox south/west/north/east `52.37070, 4.89340, 52.37500, 4.89640`
- Baseline id set: `data/gtams/base_osm.json`, used only to avoid restacking
- Recorded ids and skip reasons: `data/gtams/c01_sources.json`
- Dam Square way `94756489`; Beursplein square way `10503781`
- Damrak tertiary continuation `1314806595`; Damrak cycleway `7371390`
- Bridge tables: [Oudezijds Voorburgwal](https://nl.wikipedia.org/wiki/Oudezijds_Voorburgwal), Water&Wind Varkenssluis / Sint-Jansbrug

Rebuild:

```sh
python3 tools/bake_gtams_c01.py
```

The baker uses the cache when `gtams_bbox` matches. Do not edit `src/gtams/c01_data.inc` by hand. Do not edit `src/gtams/base_data.inc`.

## Files written

- `tools/bake_gtams_c01.py`
- `data/gtams/c01_osm.json`
- `data/gtams/c01_sources.json`
- `src/gtams/c01_data.inc`
- `src/gtams/c01_kit.inc`
- `DEV-C01.md`

Not touched: `src/gtams.cpp`, `src/gtams/query.inc`, `src/gtams/kit.inc`, `src/gtams/base_data.inc`, `web/`, controls, canals gameplay, bike parking, cache versions. No WASM or native compile in this run.

## Parent hook

`c01_data.inc` uses the `GtamsWay` / `GtamsBridge` / `GtamsWater` / `GtamsMass` structs already defined in `base_data.inc`.

Include order:

1. `src/gtams/base_data.inc`
2. `src/gtams/c01_data.inc`
3. `src/gtams/query.inc` (after parent extends queries; see below)
4. inside `Kit`: `kit.inc`, then `c01_kit.inc`

Call sites, after `gtamsNear` / `gtamsFar`:

```
gtamsC01Near(t.x0, t.x1, t.z0, t.z1);
gtamsC01Far(t.x0, t.x1, t.z0, t.z1);
```

`gtamsC01Near` emits collision for owner tiles. `c01_kit.inc` reuses `gtamsHitsTile`, `gtamsRibbonSeg`, `gtamsWaterMesh`, `gtamsCollision`, and the baseline bridge helpers.

### MAP_* must grow

Yes. Live bounds `MAP_X0 = -320` clamp the player at the current west edge. This strip is west of that clamp.

Proposed:

```
MAP_X0 = -400, MAP_X1 = 320, MAP_Z0 = -340, MAP_Z1 = 360
```

`MAP_Z*` can stay. Tile size is still 40 m, so `listTiles` becomes 18 × 18 instead of 16 × 18. Collision hash `(x + 2060) / 8`, `(z + 1480) / 8` still holds at `x = -400`.

Until `MAP_X0` grows, the new masses and clipped west ribbons sit outside the playable clamp.

### Query, roads, chart

Parent-owned files still iterate only `GTAMS_*`. After include, extend them so this strip is real:

- `query.inc`: `gtamsInsideMass`, `gtamsCamOpen`, `gtamsStreetDist`, `gtamsStreetName`, facade park, cycle test — also walk `C01_MASSES` / `C01_WAYS`
- `roads.inc`: add `C01_WAYS` carriageways (`kind` 0, 3, 4) to `gtamsBuildRoads`
- `chart.inc`: draw `C01_MASSES`, `C01_WAYS`, and any later C-01 waters/bridges
- `kit.inc` walk/water helpers that only scan `GTAMS_WAYS` / `GTAMS_MASSES` will miss C-01 until those loops grow

This part adds no new canal polygon, so existing `GTAMS_WATERS` still cover Voorburgwal in the strip. New tiles still need the water query once the map grows.

## Remaining gaps toward Dam and Centraal

Toward Dam:

- Dam Square is unbuilt. Square way `94756489` occupies about `x[-655.5, -398.9]`, `z[-123.1, 37.5]`. User landmark Dam ≈ `x=-529`, `z=-38` sits inside that square
- Damstraat OSM continues west of this strip on way `323333427` to about `x=-434.5`, which is the Dam mouth
- De Bijenkorf way `23582490` has centroid `x=-416.4`, west of this strip, but the footprint reaches `x=-357.8`. The Damrak east wall is therefore incomplete until the next west part
- Nieuwendijk, Nes, Rokin-plein, and Damrak south of `z ≈ -65` stay out
- Krasnapolsky / Damstraat block `266940974` is omitted so Pijlsteeg stays open. The street wall there is still gappy until a later split of that footprint

Toward Centraal:

- Amsterdam Centraal is about `x=-5`, `z=-680`. This strip stops at `z=-230`
- Damrak north of `z=-230` toward Centraal is still only the baseline ribbons that already crossed the live map; west of `x=-320` that north Damrak frontage has no C-01 masses yet
- Open Havenfront and the station square are untouched

South of this strip, Oudezijds Voorburgwal continues past Lommertbrug (`z ≈ 220`) toward Grimburgwal. That is a later south-west part, not Dam and not Centraal.

## Next contiguous part

Stay on the west face. Do not jump to Centraal.

Recommended next C-01 part: continue west from `x=-400` along Damrak / Damstraat mouth to the Dam Square east buildings, including De Bijenkorf as a closed shell, still without filling Dam Square or running Nieuwendijk through the square. After that mouth is walkable, grow the west column north from `z=-230` toward Damrak / Prins Hendrikkade, still short of Centraal.

This run stopped after part 1.
