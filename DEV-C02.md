# C-02 Damrak / Damstraat mouth

Parallel log for work unit C-02. This run delivered **one** contiguous playable part west of C-01 and then stopped. Shared engine files listed on the C-02 claim were not edited here.

## What this part covers

Grow the C-01 west strip from the live edge `MAP_X0 = -400` along Damrak and the Damstraat mouth to the Dam Square east buildings.

Walkable OSM streets added or completed in this strip:

- Damstraat mouth, OSM way `323333427`, clipped at the Dam Square lip
- Damrak tertiary, sidewalks, and red cycleway south of the C-01 clip, stopped at the square lip
- Pijlsteeg west continuation, clipped at the square lip
- Nes from the Damstraat mouth south to the strip edge, clipped off the square
- Pieter Jacobszstraat, Pieter Jacobszdwarsstraat, Sint Pieterspoortsteeg, Sint Pietershalsteeg, Nieuwe Sint Pieterspoort
- Nadorststeeg, Hermietenstraat, Zoutsteeg, Damraksteeg, and the east Beurspoortje stub that stays off the square

Closed exterior masses: 57 OSM buildings whose centroids sit west of `-400` and inside the strip. Skeleton shells only. No interiors. No shop fronts.

Landmarks reached:

- De Bijenkorf, OSM way `23582490`, Dam 1, closed retail shell, 6 OSM levels
- Damstraat mouth onto the square east lip
- Damrak south frontage, including the 1893 Damrak block `266639557`
- Instantia and the other Dam Square east / south-east wall buildings whose centroids sit outside the square

Skipped on purpose:

- Dam Square OSM way `94756489` and every way named `Dam`
- Nieuwendijk (`7371381`, `266639445`, `266639446`), so this part does not run that shopping street through the square
- Rokin ways in the Overpass extract; Rokin-plein stays a later south part
- Beurspassage (`457309599`, `457309601`, `457309602`), a covered indoor passage
- Damrak tertiary `7371657` and plaza footways whose whole centreline sits inside Dam Square
- Buildings `940729263` and `1320477257`, whose centroids sit inside Dam Square
- Ways already baked by the Nieuwmarkt baseline or by C-01, except C-01 streets that continue west of the stitch line `x = -396`

Canals and bridges: none new. Damrak here is the filled former harbour street. Oudezijds Voorburgwal at this latitude is already in the baseline, and Lommertbrug sits south of `z = 180`.

This bake therefore emits `C02_WATERS_N = 0` and `C02_BRIDGES_N = 0`.

## Local bounds

Waag origin unchanged: `52.37273788629033 N`, `4.900350012096773 E`. `x` east, `z` south.

```
C02_X0 = -470, C02_X1 = -380
C02_Z0 = -230, C02_Z1 = 180
C02_OLD_WEST = -400
```

The east overlap `x[-400, -380]` stitches to the live map. C-01 streets are continued only west of `x = -396`. Masses are only those C-01 skipped (`cx < -400`).

The west edge covers De Bijenkorf (`x` footprint to `-459.2`) and the Damstraat mouth. Nieuwendijk starts near `x = -457` and is skipped by name. The Royal Palace and Nieuwe Kerk stay west of this strip.

North and south match C-01 so the west column stays contiguous. North still stops at Damrak mid. South still stops before Lommertbrug / Grimburgwal.

Dam Square OSM way `94756489` occupies about `x[-655.5, -398.9]`, `z[-123.1, 37.5]`. User landmark Dam ≈ `x=-529`, `z=-38` sits inside that square. No baked C-02 **street** vertex lies inside that square. Six east-wall masses share a few OSM lip vertices with the square ring; their centroids stay outside, and the square interior stays unfilled.

Emitted geometry after bake: 35 street ribbons, 57 masses, 0 new waters, 0 new bridges. Ribbon sample `x[-470.0, -396.0]`, `z[-171.6, 180.0]`. Some footprints extend a few metres past the strip AABB; centroids stay inside. De Bijenkorf footprint still reaches `x = -357.8`, east into the C-01 strip, because the whole closed shell is owned by the centroid tile.

## Sources

- Projection: `tools/bake_gtams_a01.py` (`LAT0` / `LON0`, local metres)
- OSM Overpass extract: `data/gtams/c02_osm.json`, bbox south/west/north/east `52.37070, 4.89270, 52.37500, 4.89640`
- Baseline id set: `data/gtams/base_osm.json`, used only to avoid restacking
- C-01 id set: `data/gtams/c01_sources.json`
- Recorded ids and skip reasons: `data/gtams/c02_sources.json`
- Dam Square way `94756489`; De Bijenkorf way `23582490`; Damstraat mouth way `323333427`
- Wikipedia Dam Square / Damrak: Damrak is the filled former Amstel mouth; Nieuwendijk runs west of Damrak toward the square
- OSM Damstraat mouth: [way 323333427](https://www.openstreetmap.org/way/323333427)

Rebuild:

```sh
python3 tools/bake_gtams_c02.py
```

The baker uses the cache when `gtams_bbox` matches. Do not edit `src/gtams/c02_data.inc` by hand. Do not edit `src/gtams/base_data.inc` or `src/gtams/c01_data.inc`.

## Files written

- `tools/bake_gtams_c02.py`
- `data/gtams/c02_osm.json`
- `data/gtams/c02_sources.json`
- `src/gtams/c02_data.inc`
- `src/gtams/c02_kit.inc`
- `DEV-C02.md`

Not touched: `src/gtams.cpp`, `src/gtams/query.inc`, `src/gtams/kit.inc`, `src/gtams/roads.inc`, `src/gtams/chart.inc`, `src/gtams/base_data.inc`, `src/gtams/c01_data.inc`, `src/gtams/c01_kit.inc`, `web/`, `DEV.md`. No WASM or native compile in this run.

## Parent hook

`c02_data.inc` uses the `GtamsWay` / `GtamsBridge` / `GtamsWater` / `GtamsMass` structs already defined in `base_data.inc`.

Include order:

1. `src/gtams/base_data.inc`
2. `src/gtams/c01_data.inc`
3. `src/gtams/c02_data.inc`
4. `src/gtams/query.inc` (after parent extends queries; see below)
5. inside `Kit`: `kit.inc`, then `c01_kit.inc`, then `c02_kit.inc`

Call sites, after `gtamsNear` / `gtamsFar` and `gtamsC01Near` / `gtamsC01Far`:

```
gtamsC02Near(t.x0, t.x1, t.z0, t.z1);
gtamsC02Far(t.x0, t.x1, t.z0, t.z1);
```

`gtamsC02Near` emits collision for owner tiles. `c02_kit.inc` reuses `gtamsHitsTile`, `gtamsRibbonSeg`, `gtamsWaterMesh`, `gtamsCollision`, and the baseline bridge helpers.

Current parent tree, for the hook that still has to land:

- data include is after `c01_data.inc` and before `query.inc`
- kit include is after `c01_kit.inc`
- near/far calls sit beside `gtamsC01Near` / `gtamsC01Far`

### MAP_* must grow

Yes. Live bounds `MAP_X0 = -400` clamp the player at the current west edge. This strip is west of that clamp.

Proposed:

```
MAP_X0 = -470, MAP_X1 = 320, MAP_Z0 = -340, MAP_Z1 = 360
```

`MAP_Z*` can stay. Tile size is still 40 m, so `listTiles` becomes 20 × 18 if the parent keeps 40 m tiles over `x[-470, 320]`. Collision hash `(x + 2060) / 8`, `(z + 1480) / 8` still holds at `x = -470`.

Until `MAP_X0` grows, the new masses and clipped west ribbons sit outside the playable clamp.

### Query, roads, chart

Parent-owned files currently iterate `GTAMS_*` and `C01_*`. After include, extend them so this strip is real:

- `query.inc`: `gtamsInsideMass`, `gtamsCamOpen`, `gtamsStreetDist`, `gtamsStreetName`, facade park, cycle test — also walk `C02_MASSES` / `C02_WAYS`
- `roads.inc`: add `C02_WAYS` carriageways (`kind` 0, 3, 4) to `gtamsBuildRoads`
- `chart.inc`: draw `C02_MASSES`, `C02_WAYS`, and any later C-02 waters/bridges
- `kit.inc` walk/water helpers that only scan `GTAMS_*` / `C01_*` will miss C-02 until those loops grow

This part adds no new canal polygon, so existing `GTAMS_WATERS` still cover Voorburgwal east of the strip.

## Remaining gaps toward Dam and Centraal

Toward Dam:

- Dam Square is still unbuilt. Square way `94756489` stays unfilled. The east mouth is walkable up to the lip; the plaza itself is a later open-square pass
- Nieuwendijk is still unbuilt, including the stretch that meets the north-west corner of Dam Square
- Royal Palace, Nieuwe Kerk, and the west Dam frontage stay west of `x = -470`
- Rokin and Rokin-plein stay south of this mouth
- Krasnapolsky / Damstraat block `266940974` is still omitted so Pijlsteeg stays open
- Named `Dam` carriageways across the square stay skipped

Toward Centraal:

- Amsterdam Centraal is about `x=-5`, `z=-680`. This strip still stops at `z=-230`
- Damrak north of `z=-230` toward Prins Hendrikkade has no C-02 masses yet
- Open Havenfront and the station square are untouched

South of this strip, Nes continues past `z = 180` toward Grimburgwal. That is a later south-west part, not Dam Square fill and not Centraal.

## Next contiguous part

Stay on the west / north-west face. Do not jump to Centraal. Do not fill Dam Square in the street bake.

Recommended next part: grow the west column north from `z=-230` toward Damrak / Prins Hendrikkade, still short of Centraal. After that, a later west part can take Nieuwendijk as its own street, still without running it through Dam Square, and Dam Square itself can become an open plaza.

This run stopped after C-02.
