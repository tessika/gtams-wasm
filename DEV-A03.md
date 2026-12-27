# A-03 Nieuwmarkt east façades

Parallel log for work unit A-03. One bouwblok. Shared `DEV.md` was not edited.

## Claim and first block

A-03 is the east frontage of the Nieuwmarkt toward Sint Antoniesbreestraat.

| Code | Id | Role |
| --- | --- | --- |
| YD40 | 03630012100639 | First block. Touches the square at about 0.15 m. Nieuwmarkt 1–21, Koningsstraat even side, Keizersstraat, Krom Boomssloot. |
| YD13 | 03630012100372 | East of YD12 / YD40, centroid about `(117.3, 15.8)`. Not started. |

YD40 centroid after bake: `(85.836, 55.319)`. Footprint AABB: `x[33.249, 136.298]`, `z[-2.178, 121.491]`. Current live `MAP_*` already contains this block.

## Sources

- Origin unchanged: Waag OSM centroid 52.37273788629033 N, 4.900350012096773 E.
- Bouwblok: `data/gtams/a03_bouwblok_YD40.json`
- OSM: `data/gtams/a03_osm.json`
- BAG pand: `data/gtams/a03_bag_pand.json`
- BAG verblijfsobject: `data/gtams/a03_bag_vbo.json`
- 3DBAG LoD2.2: `data/gtams/a03_3dbag.json` (27 of 28 panden)

BAG centroid inside YD40: 28 panden. 27 baked with LoD2.2. OSM building ways in the block: 28.

## Gap

`0363100012186096` Metrostation Nieuwmarkt, BAG 1980, OSM way 267104004, underground `location=underground`, `layer=-1`. 3DBAG item returns HTTP 404. No height or LoD2.2 surface exists, so no stand-in mesh was invented.

Pand `0363100012181805` has a BAG inner ring. It was not in the inside-centroid set used for this bake.

Pand `0363100012165620` has 2 LoD2.2 faces with inner rings; outer ring triangulated only. BAG footprint has 142 points.

## Buildings baked

27 BAG footprints, 3DBAG LoD2.2, collision triangles. Per-building winding: 0 inward walls, 0 downward roofs.

Notable addresses: Nieuwmarkt 1 (`0363100012182299`, peak 18.29 m), Nieuwmarkt 3–21, Koningsstraat 2–54, Keizersstraat, Krom Boomssloot 16–22.

Suspicious 3DBAG heights, followed as measured:

- Koningsstraat 10, pand `0363100012181819`, BAG year 1005, peak 9.05 m
- pand `0363100012181806`, peak 2.74 m, year 1983, no BAG address in the first printed labels
- Keizersstraat 29, pand `0363100012171309`, peak 5.92 m

## Shops

None of Jolly Joker, Rock-It, Tyson 2.0, Voyagers, or Het Gelderse sit on YD40.

## Files

- `DEV-A03.md`
- `tools/bake_gtams_a03.py`
- `data/gtams/a03_*`
- `src/gtams/a03_data.inc`
- `src/gtams/a03_kit.inc`

Hook: include `a03_data.inc` after `a02_data.inc`; include `a03_kit.inc` after `a02_kit.inc`; call `gtamsA03Near` / `gtamsA03Far` after the A-02 kit.

## Remaining defects

- Browser review on cache `v=23` after the hooked rebuild. From spawn, looking south-east across the square, YD40 reads as the baseline windowed row. Walking up to that row shows 3DBAG LoD2.2 pitched roofs sitting above the skeleton flat roofs. The unique mesh is drawing, and it overlaps the skeleton shells.
- Collision stops the player at the east-frontage walls. No stacked offset copies of the whole block were seen.
- The main session stripped `gtamsA03Near` / `gtamsA03Far` calls once. Those calls were restored with the A-02 hooks before the 15:55 rebuild.
- Baseline OSM masses still occupy the same footprints. Main session should skip YD40 centroids in the baseline baker.
- No windows or Dutch signs on the LoD2.2 mesh.
- Underground metro pand `0363100012186096` omitted because 3DBAG is missing.
- Live `MAP_*` already contains YD40. Original A-01 `MAP_X1=80` would clip the east wall at x ≈ 136. This unit did not edit `MAP_*`.
- A-03 stays in review, not done.
