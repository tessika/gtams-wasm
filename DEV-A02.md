# A-02 Nieuwmarkt north façades

Parallel log for work unit A-02. `DEV.md` still describes the A-01 board text. Shared engine files were touched only for the smallest A-02 include/call hooks.

## Claim and first block

A-02 is the north / east frontage of the Nieuwmarkt on the Geldersekade / Koningsstraat side. One bouwblok:

| Code | Id | Role |
| --- | --- | --- |
| YD12 | 03630012100055 | First block. East bank of Geldersekade, Koningsstraat 1–7, Recht Boomssloot 2–14, Brandewijnsteeg. Touches the square at about 0.2 m. |
| YA57 | 03630012100784 | Next north block on Geldersekade, south edge against the square around z = -48.7. Not started. |
| YA58 | 03630012096393 | Nieuwmarkt / Zeedijk corner. Measured separately and preserved under A-04 files. Not this unit’s first block. |

YD12 centroid after bake: `(70.936, -22.737)`. AABB of BAG footprints: `x[51.317, 100.041]`, `z[-57.332, 6.100]`.

A later parallel bake wrote YA58 into the A-02 filenames. That block is the Zeedijk corner, not the Geldersekade / Koningsstraat claim. This bake restores YD12. The YA58 generated data remains in `src/gtams/a04_*` and `data/gtams/a04_*`.

## Sources

- Origin unchanged: Waag OSM centroid 52.37273788629033 N, 4.900350012096773 E. Projection and RD→WGS polynomial imported from `tools/bake_gtams_a01.py`.
- Bouwblok YD12 GeoJSON: `data/gtams/a02_bouwblok_YD12.json`
- OSM Overpass extract: `data/gtams/a02_osm_YD12.json`
- BAG pand WFS: `data/gtams/a02_bag_pand.json` (31 panden in the padded RD bbox, no holes)
- BAG verblijfsobject WFS: `data/gtams/a02_bag_vbo.json` (109)
- 3DBAG LoD2.2 per pand: `data/gtams/a02_3dbag_YD12.json` (20 items, each with its own CityJSON transform)

BAG footprints are the collision and identity source. 18 OSM building ways have a centroid inside YD12; Koningsstraat 1 (`0363100012571659`) and Koningsstraat 3 (`0363100012571660`) are present in BAG / 3DBAG and as OSM address nodes, but no OSM building way centroid fell inside the block for those two panden.

## Buildings baked

20 BAG footprints, 3DBAG LoD2.2 meshes, collision triangles. Per-building wall winding after `orient_tri`: 0 inward walls, 0 downward roofs.

| Pand | Addresses (BAG) | Year | Eave / nok / peak / envelope m |
| --- | --- | --- | --- |
| 0363100012182401 | Geldersekade 109 | 1751 | 16.17 / 16.40 / 16.40 / 18.04 |
| 0363100012182404 | Recht Boomssloot 2 | 1895 | 15.45 / 17.76 / 17.76 / 17.76 |
| 0363100012182403 | Geldersekade 111 | 1905 | 16.13 / 16.48 / 16.48 / 16.48 |
| 0363100012182405 | Recht Boomssloot 4 | 1749 | 13.41 / 17.46 / 17.16 / 17.86 |
| 0363100012182402 | Recht Boomssloot 6 | 1755 | 13.20 / 17.48 / 17.30 / 17.55 |
| 0363100012171486 | Recht Boomssloot 8 | 1730 | 13.12 / 17.29 / 17.03 / 17.72 |
| 0363100012171484 | Recht Boomssloot 10 | 1828 | 13.12 / 17.37 / 17.00 / 17.37 |
| 0363100012171485 | Geldersekade 113 / 115 | 1905 | 15.72 / 19.73 / 19.66 / 19.83 |
| 0363100012171478 | Recht Boomssloot 12 | 1905 | 13.51 / 17.50 / 17.46 / 17.57 |
| 0363100012181809 | Recht Boomssloot 14 | 1889 | 19.84 / 20.05 / 20.05 / 20.05 |
| 0363100012171479 | Geldersekade 117 Nam Kee | 1637 | 3.84 / 12.06 / 15.19 / 16.31 |
| 0363100012181810 | Brandewijnsteeg 2 | 1670 | 12.23 / 16.25 / 16.34 / 16.64 |
| 0363100012181811 | Geldersekade 121 | 1712 | 12.46 / 15.81 / 15.62 / 16.02 |
| 0363100012181812 | Geldersekade 119 / Brandewijnsteeg 6 | 1615 | 4.24 / 17.96 / 19.02 / 21.54 |
| 0363100012181807 | Geldersekade 123 / 125 / 127 Cafe Stevens | 1728 | 11.80 / 14.58 / 14.47 / 14.60 |
| 0363100012181816 | Brandewijnsteeg 4 | 1795 | 8.84 / 12.00 / 11.73 / 12.02 |
| 0363100012571659 | Koningsstraat 1 | 1728 | 9.21 / 12.74 / 12.34 / 12.76 |
| 0363100012571660 | Koningsstraat 3 | 1728 | 11.11 / 12.54 / 12.54 / 12.55 |
| 0363100012181815 | Koningsstraat 5 | 1733 | 12.04 / 13.97 / 13.83 / 14.17 |
| 0363100012181814 | Koningsstraat 7 | 1718 | 9.96 / 12.54 / 12.06 / 13.45 |

Collision height in `A02_BUILDINGS[].peak` is `max(b3_z_max - maaiveld, b3_h_nok, LoD2.2 mesh y)`.

## Shops on this block

None of the claimed coffeeshops sit on YD12, so no shop mesh was placed.

- Jolly Joker, Nieuwmarkt 4A / Zeedijk 138: YA58, preserved as A-04.
- Rock-It, Nieuwmarkt 12, and Nieuwmarkt 14: west frontage, not YD12.
- Voyagers, Geldersekade 2, and Het Gelderse, Geldersekade 54: further north on Geldersekade.

Named OSM nodes inside YD12, recorded only:

- Nam Kee, restaurant, Geldersekade 117, OSM node 251165503 at `(57.57, -28.17)`
- Cafe Stevens, pub, Geldersekade 123, OSM node 251165502 at `(52.68, -11.13)`
- Kapsones, hairdresser, OSM node 863252929 at `(58.84, -33.50)`
- 't Tuinfeest, restaurant, Geldersekade 109-H, OSM node 2725746511 at `(63.45, -51.21)`
- Los Pilones, restaurant, Geldersekade 111-H, OSM node 2725746634 at `(62.48, -45.20)`

Dutch names stay off the mesh until a later sign pass.

## Local AABB and MAP_*

```
block / footprints x [51.317, 100.041]
z [-57.332, 6.100]
mesh y [-0.000, 21.540]
centroid (70.936, -22.737)
```

The original A-01 bounds `MAP_X0=-80 MAP_X1=80 MAP_Z0=-100 MAP_Z1=110` clipped the east wall at x = 100.04. The live bounds are now:

```
MAP_X0 = -150, MAP_X1 = 190, MAP_Z0 = -180, MAP_Z1 = 220
```

YD12 sits inside those bounds. This session did not edit `MAP_*`. Tile size is now 40 m × 40 m. The YD12 centroid falls in tile x[50, 90) z[-60, -20).

## Files

- `DEV-A02.md`
- `tools/bake_gtams_a02.py`
- `data/gtams/a02_bouwblok_YD12.json`
- `data/gtams/a02_osm_YD12.json`
- `data/gtams/a02_bag_pand.json`
- `data/gtams/a02_bag_vbo.json`
- `data/gtams/a02_3dbag_YD12.json`
- `src/gtams/a02_data.inc`
- `src/gtams/a02_kit.inc`
- `src/gtams/a02_roads.inc`

Hook in `src/gridlock.cpp`: `a02_data.inc` was already included; `a02_kit.inc` was already included; `gtamsA02Near` / `gtamsA02Far` are called after `gtamsNear` / `gtamsFar` on `TK_GTAMS` tiles.

Rebuild:

```sh
python3 tools/bake_gtams_a02.py
```

## Proposed stitch

Keep include order:

1. `a01_data.inc`
2. `base_data.inc`
3. `a02_data.inc`
4. `query.inc`
5. inside `Kit`: `kit.inc` then `a02_kit.inc`

Collision: `gtamsCollision` on each BAG footprint triangle, y from 0 to the envelope height.

The baseline baker still emits 18 OSM masses whose centroids fall inside YD12. Those crude extrusions will overlap the LoD2.2 meshes until the main session skips YD12 footprints in `bake_gtams_base.py`.

## Proposed A-02 road nodes

Do not edit `roads.inc` from this unit. OSM-measured nodes, GTAMS metres:

- Geldersekade / Nieuwmarkt `{40.284, 0, -11.496}` way 318305860
- Geldersekade mid `{49.363, 0, -40.061}` way 7371416
- Geldersekade / Recht Boomssloot `{57.454, 0, -65.877}` way 7371416
- Koningsstraat / Brandewijnsteeg / Nieuwmarkt side `{50.064, 0, -7.301}` way 94768363
- Koningsstraat east `{71.082, 0, 11.193}` way 94768363
- Recht Boomssloot / Brandewijnsteeg `{104.603, 0, -25.740}` way 7370868
- Brandewijnsteeg west `{71.082, 0, 11.193}` way 7371589

Suggested roads: GELDERSEKADE, KONINGSSTRAAT, RECHT BOOMSSLOOT, BRANDEWIJNSTEEG.

## Remaining accuracy gaps

- Browser review on `http://127.0.0.1:8765/?nocache=23` after native + WASM rebuild. Loaded `gridlock.wasm?v=23` decoded 6116965 bytes. Spawn, northeast Koningsstraat / Geldersekade square frontage, and the Geldersekade east bank were walked. YD12 LoD2.2 gables are visible above the skeleton roofs on the north-east square. The skeleton windowed shells still cover the same footprints, so the unique mesh reads as a second roof and wall layer.
- The main session stripped `gtamsA02Near` / `gtamsA02Far` calls while leaving the includes. Those two calls were restored, then native and WASM were rebuilt. If the calls disappear again, YD12 will not draw.
- Baseline OSM masses still occupy the same 18 footprints, now with a brick shell plus 4 cm offset facade quads. Main session should skip YD12 centroids in the baseline baker.
- Collision stops the player at the combined shells. No doubled offset copies of the whole block were seen.
- No windows, gutters, or Dutch shop signs on the LoD2.2 mesh.
- Geldersekade 117 `b3_z_dak_min` eave 3.84 m is far below the 15.19 m peak. Bake follows 3DBAG.
- Geldersekade 119 / Brandewijnsteeg 6 eave 4.24 m, peak 19.02 m, LoD2.2 mesh reaches 21.54 m.
- Geldersekade 109 LoD2.2 mesh peak 18.04 m sits above `b3_z_max` 16.40 m. Collision uses the mesh envelope.
- OSM has 18 building ways in the block; BAG has 20 panden. Footprints follow BAG.
- YA57, the next Geldersekade north block on the square, is not baked.
- Ground, street names, and canal water for this side still come from A-01 / the baseline pass.
- Original A-01 `MAP_X1=80` would clip YD12 at x = 100.04. Live bounds `MAP_X0=-150 MAP_X1=190 MAP_Z0=-180 MAP_Z1=220` already contain the block. This unit did not edit `MAP_*`.

A-02 stays in review. It is not done.
