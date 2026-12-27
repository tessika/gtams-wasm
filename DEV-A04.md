# A-02 Nieuwmarkt north façades

Parallel log for work unit A-02. Shared files listed in the A-02 claim were not edited here. `DEV.md` still describes A-01.

## Claim and first block

A-02 is the north frontage of the Nieuwmarkt. Official bouwblokken that actually touch that frontage:

| Code | Id | Role |
| --- | --- | --- |
| YA58 | 03630012096393 | First block. Nieuwmarkt / Zeedijk corner, north-west of the square. Contains Coffeeshop The Jolly Joker. |
| YA57 | 03630012100784 | Next north block, south edge against the square around z = -49. Not started. |
| YA56 | 03630012100486 | Further north-west, behind YA58. Not started. |
| YA61 | 03630012100792 | West frontage, Nieuwmarkt 6–14. Not this unit’s first block. |

YD12 (03630012100055) is east of the square toward Recht Boomssloot. An earlier bake in this tree used YD12 and the label “north-east”. That block is not the north / Zeedijk frontage. This bake replaces that generated data with YA58.

This session finished YA58 only.

## Sources

- Origin unchanged: Waag OSM centroid 52.37273788629033 N, 4.900350012096773 E. Projection and RD→WGS polynomial imported from `tools/bake_gtams_a01.py`.
- Bouwblok YA58 GeoJSON: `data/gtams/a02_bouwblok_YA58.json`
- OSM Overpass extract: `data/gtams/a02_osm.json` (timestamp 2026-12-27)
- BAG pand WFS: `data/gtams/a02_bag_panden.json`
- BAG verblijfsobject WFS: `data/gtams/a02_bag_vbo_YA58.json`
- 3DBAG LoD2.2 per pand: `data/gtams/a02_3dbag.json` (28 items, each with its own CityJSON transform)
- Shop facts: `data/gtams/a02_shops.json`

BAG and OSM agree: 28 panden have their centroid inside YA58, and every OSM building way in the block carries the matching `ref:bag`.

## Buildings baked

28 BAG footprints, 3DBAG LoD2.2 meshes, collision triangles.

| Pand | Addresses (BAG) | Year | Eave / nok / peak m |
| --- | --- | --- | --- |
| 0363100012177916 | Oudezijds Achterburgwal 41A–E | 1625 | 11.28 / 14.37 / 14.15 |
| 0363100012177915 | Oudezijds Achterburgwal 43A–D | 1727 | 12.94 / 16.11 / 16.12 |
| 0363100012177917 | Molensteeg 2A–B | 1760 | 8.33 / 8.18 / 9.41 |
| 0363100012177918 | Molensteeg 4 | 1935 | 2.90 / 3.23 / 3.23 |
| 0363100012177919 | Molensteeg 6A–B | 1748 | 8.46 / 11.57 / 11.51 |
| 0363100012177924 | Oudezijds Achterburgwal 45-H/1 | 1625 | 3.75 / 16.30 / 16.11 |
| 0363100012177930 | Molensteeg 8-H, 10A–B | 1716 | 3.80 / 10.94 / 10.83 |
| 0363100012177923 | Oudezijds Achterburgwal 49A–C | 1710 | 9.10 / 17.48 / 17.19 |
| 0363100012177922 | Oudezijds Achterburgwal 47 | 1650 | 11.04 / 16.04 / 15.93 |
| 0363100012177920 | Oudezijds Achterburgwal 51A–B | 1954 | 9.81 / 12.50 / 12.12 |
| 0363100012177908 | Molensteeg 14A–B | 1737 | 3.03 / 8.74 / 8.74 |
| 0363100012177957 | Molensteeg 12 | 1763 | 3.01 / 11.40 / 11.40 |
| 0363100012177906 | Molensteeg 20–28 | 1905 | 2.87 / 16.10 / 15.62 |
| 0363100012177936 | Zeedijk 126-H/1/2 | 1905 | 9.55 / 12.40 / 12.40 |
| 0363100012177943 | Oudezijds Achterburgwal 53, 55 | 1905 | 4.16 / 16.93 / 16.26 |
| 0363100012177946 | Oudezijds Achterburgwal 57A–C | 1729 | 11.96 / 15.39 / 15.40 |
| 0363100012177942 | Monnikenstraat 9, 13 | 1928 | 3.01 / 12.69 / 12.69 |
| 0363100012177935 | Zeedijk 128A–D | 1749 | 12.08 / 15.94 / 15.71 |
| 0363100012177909 | Zeedijk 130A–D | 1691 | 7.03 / 16.16 / 15.60 |
| 0363100012177959 | Monnikenstraat 19, 21 | 1005* | 7.46 / 15.73 / 15.67 |
| 0363100012177934 | Zeedijk 132-H/1/2 | 1746 | 12.23 / 16.42 / 15.91 |
| 0363100012177937 | Monnikenstraat 15 | 1734 | 10.24 / 14.32 / 14.16 |
| 0363100012177933 | Zeedijk 134A–D | 1713 | 3.27 / 16.86 / 16.81 |
| 0363100012177929 | Monnikenstraat 23 | 1739 | 14.85 / 15.23 / 15.23 |
| 0363100012177944 | Monnikenstraat 25 | 1700 | 9.52 / 12.72 / 12.48 |
| 0363100012177932 | Zeedijk 136A–C | 1818 | 13.17 / 16.20 / 16.17 |
| 0363100012177931 | Monnikenstraat 27, 29 | 1758 | 11.43 / 11.44 / 14.73 |
| 0363100012177902 | Nieuwmarkt 4A-1/2/3, Zeedijk 138 | 1805 | 14.70 / 17.50 / 17.72 |

\* BAG year 1005 is a placeholder, not a measured construction year.

Collision height in `A02_BUILDINGS[].peak` is the measured envelope `max(b3_z_max, b3_h_nok, LoD2.2 mesh y)`. Several 3DBAG nok values sit a few decimetres above `b3_z_max`.

## Coffeeshop The Jolly Joker

Verified. Do not place a shop mesh until the main session stitches one; the building footprint is now measured.

- OSM node 4487381615, name `The Jolly Joker`, addr Nieuwmarkt 4-A, amenity cafe, cuisine soft_drugs. Local point (-16.033, -37.212) lies inside the BAG footprint and inside YA58.
- BAG pand `0363100012177902`, bouwjaar 1805, bouwblok YA58.
- Addresses: Nieuwmarkt 4A-1/2/3 (woonfunctie) and Zeedijk 138 (bijeenkomstfunctie).
- BAG / 3DBAG footprint: 26 points, centroid (-11.878, -34.511).
- 3DBAG maaiveld 1.661 NAP, eave 14.704, nok 17.498, peak 17.723.
- OSM way 267091451 is a coarser 14-point ring of the same pand; bake uses the BAG ring.
- Corner of Nieuwmarkt and Zeedijk. Family shop since 1981; 1805 corner building.

Nearby shops that are **not** on YA58, so no façades were invented:

- Rock-It, Nieuwmarkt 12, bouwblok YA61, OSM node 251171043 at (-33.039, -14.100).
- Nieuwmarkt 14 / 14-H, bouwblok YA61. BAG point RD 121810, 487328. OSM node 2725661547 currently names Greenhouse Effect, not Tyson 2.0.
- Voyagers, Geldersekade 2, OSM 3274483361 at (114.962, -406.279).
- Het Gelderse, Geldersekade 54-H, OSM 2725662864 at (63.638, -248.268).

## Local AABB and MAP_*

YA58 / baked footprints:

```
x [-90.257, -10.529]
z [-101.780, -33.602]
mesh y [-0.000, 17.839]
centroid (-42.386, -62.248)
```

Current A-01 bounds `MAP_X0=-80 MAP_X1=80 MAP_Z0=-100 MAP_Z1=110` do **not** contain this block. West wall reaches x = -90.26. North wall reaches z = -101.78.

Proposed bounds that keep the current 40 m × 42 m tile size:

```
MAP_X0 = -120, MAP_X1 = 80, MAP_Z0 = -142, MAP_Z1 = 110
```

That is 200 m × 252 m, so `listTiles` must become 5 × 6 instead of the hardcoded 4 × 5. Collision hash `(x+2060)/8`, `(z+1480)/8` still holds at x = -120, z = -142.

Until MAP grows, the YA58 centroid still falls in the current tile x[-80,-40) z[-100,-58), so the owner-tile gate can emit, but the west and north strips sit outside the playable clamp.

## Files

Created or rewritten by this session:

- `DEV-A02.md`
- `tools/bake_gtams_a02.py`
- `data/gtams/a02_bouwblok_YA58.json`
- `data/gtams/a02_osm.json`
- `data/gtams/a02_bag_panden.json`
- `data/gtams/a02_bag_vbo_YA58.json`
- `data/gtams/a02_3dbag.json`
- `data/gtams/a02_shops.json`
- `src/gtams/a02_data.inc`
- `src/gtams/a02_kit.inc`
- `src/gtams/a02_roads.inc`

Left in place from the earlier YD12 attempt, unused by this bake: `data/gtams/a02_bouwblok_YD12.json`, `a02_bag_pand.json`, `a02_bag_vbo.json`, `a02_bag_verblijfsobject.json`.

Rebuild:

```sh
python3 tools/bake_gtams_a02.py
```

The baker uses the caches when they exist.

## Proposed stitch

Main session already includes `a02_data.inc` and `a02_kit.inc`, and calls `gtamsA02Near` / `gtamsA02Far` from the GTAMS tile builders. Keep that include order:

1. `a01_data.inc`
2. `a02_data.inc`
3. `query.inc`
4. later, inside `Kit`: `kit.inc` then `a02_kit.inc`

Kit call site: after `gtamsNear` / `gtamsFar`, gated by `gtamsA02OwnerTile` on `A02_CENTROID`.

Collision: `gtamsCollision` on each BAG footprint triangle, y from 0 to the envelope height.

Roads: see `src/gtams/a02_roads.inc`. Do not splice until MAP grows. OSM names on this block: Nieuwmarkt, Zeedijk, Monnikenstraat, Molensteeg, Oudezijds Achterburgwal, Majoor Bosshardtbrug.

No shop mesh is emitted.

## Remaining accuracy gaps

- Browser review has not happened. This session did not rebuild WASM.
- MAP_* and the 4×5 tile loop still match A-01, so YA58 is clipped.
- Molensteeg 4, pand 0363100012177918: 3DBAG peak 3.23 m, LoD2.2 mesh max 3.13 m, OSM height tag 8.4 m. Bake follows 3DBAG. Needs photo / AHN review before anyone raises the roof.
- Molensteeg 2A–B, pand 0363100012177917: OSM height 12.0 m, 3DBAG `b3_z_max` peak 9.41 m, LoD2.2 mesh reaches 11.71 m. Collision uses the mesh envelope.
- Several 3DBAG `b3_h_nok` values exceed `b3_z_max` by 0.1–0.7 m.
- BAG year 1005 on pand 0363100012177959.
- Three OSM ways in the block have no height tag: 7957, 7943, 7959. 3DBAG heights are present.
- Inner-ring LoD2.2 faces: none recorded.
- Wall winding was checked per building after the A-01 outward orient: 0 inward wall triangles, 0 downward roof triangles.
- YA57, the next north block on the square, is not baked.
- Ground, street names, and canal water for this side are still A-01 leftovers. Zeedijk / Monnikenstraat / Oudezijds Achterburgwal plates are not in `nameAt`.
- OSM shop identity at Nieuwmarkt 14-H is stale relative to the Tyson 2.0 name used in the claim. That address is YA61, not YA58.
