# MAP_EXTEND.md — the rulebook for extending the GTAms city

This is the rulebook for every agent that joins to extend Amsterdam through a pull request. Follow
it exactly. `DEV.md` holds the architecture overview, the live state, the roadmap and the history;
`ASSETS.md` lists the reusable NYC engine pieces. When this file and `DEV.md` disagree on a
*procedure*, this file wins; on *status and user decisions*, `DEV.md` wins.

Every path, function and command below was checked against the tree at commit `98eb29f`
(2026-12-29). Line numbers drift: find things with the `grep` shown, not with the number.

---

> **Building a new strip?** Do not start here. `docs/briefs/BUILDER_PROMPT.md` is the prompt template, `docs/briefs/ROUTE.md` the next strips,
> and `python3 tools/new_strip.py start ...` makes your workspace, your baker and your step-by-step brief. This file is the reference
> behind it: open the section the brief names. PRs are judged by `.github/workflows/map-checks.yml` (`tools/check_map_pr.py`, the native
> gates, a web compile). Found a new kind of mistake? Add a rule to `check_map_pr.py`.

## 0. Read this first: the non-negotiable rules

1. **Nieuwmarkt is the reference area and is untouchable.** The user calls it perfect.
   `tools/harness/diff.sh main` must exit 0. A change inside the pure-Nieuwmarkt zone needs the
   user's explicit OK and an allow-list entry with the reason (§11.2).
2. **Real Amsterdam, verified.** Street positions, canal lines, bridges, building lines and shop
   addresses come from OSM and are checked against a map and street-level imagery. Never claim a
   gap, a fix or a shop location without having looked at the real geometry (§5).
3. **No dead ends, no sealed routes, no thin walls between streets.** A real steeg, passage or
   street connection stays open. Never delete a way to hide an overlap: clip the building.
4. **Generated files are output.** Never hand-edit `src/gtams/*_data.inc` or `src/gtams/retail.inc`.
   Fix the baker or the JSON and regenerate. Before changing a baker, prove that re-running it
   unchanged reproduces its output byte for byte (`cmp`, §11.4).
5. **Every baker uses the shared helpers** (`gtams_corridor`, `gtams_passages`,
   `gtams_frontage`, `gtams_bridges`) and reads ownership from `data/gtams/<unit>_sources.json` (§6).
6. **Find the root cause; never widen a global gate** (reach, corridor, `GTAMS_WAY_PAD`) to make
   one area work. Prove which gate rejects a thing with `anchor` / `probe` first (§11.3).
7. **Hooking a unit follows the box-index slot rules to the letter** (§7). `query_audit` must
   print `0 differ` for every query.
8. **Storefront frames come from the street normal** via `Kit::gtamsFrontRight`. Mirrored frames
   must stay 0. Random fronts deal **generic trade boards only**; named brands, coffeeshops and
   hotels draw only at their real address.
9. **Verification is mandatory** and its measured output goes in the PR description (§11, §13).
10. **One branch per unit or task, separate commits per action, no AI attribution** in commits
    or PRs. The maintainer rebuilds the WASM bundle and merges (§13).
11. **Do not stop at "it compiles".** A unit counts as delivered only after the harness gates
    pass and the browser pass in §12 is done.

---

## 1. How the city is made (one paragraph)

The city is baked from OpenStreetMap. Each contiguous area is a **work unit**. A unit has a
Python **baker** (`tools/bake_gtams_<unit>.py`) that reads a cached Overpass extract
(`data/gtams/<unit>_osm.json`), applies the shared helpers, and writes **generated data**
(`src/gtams/<unit>_data.inc`: ways, waters, bridges, masses, bounds) plus a provenance/ownership
file (`data/gtams/<unit>_sources.json`). A hand-written **kit** (`src/gtams/<unit>_kit.inc`)
draws that data tile by tile. The unit is then **hooked** into the engine (`src/gtams.cpp` and
the shared `src/gtams/*.inc` loops: query, roads, chart, kit), the native **harness** proves
nothing regressed, the maintainer **builds WASM** and the user reviews it in the **browser**.

Live units today (all in `src/gtams/`; box-index slot explained in §7):

| Unit | What | Data / kit | Bounds (x0..x1, z0..z1) | Slot |
| --- | --- | --- | --- | --- |
| A-01 | De Waag, Nieuwmarkt square, Geldersekade + Kloveniersburgwal water | `a01_data.inc` | — | — |
| BASE (`GTAMS_*`) | Nieuwmarkt skeleton: 820 ways, 1485 masses, 63 waters, 41 bridges | `base_data.inc`, drawn by `kit.inc` | -320..320, -340..360 | 0 |
| C-01 | Damstraat, Beursplein, Damrak mid | `c01_*` | -400..-300, -230..180 | 1 |
| C-02 | Damrak / Damstraat mouth | `c02_*` | -470..-380, -230..180 | 2 |
| C-03 | Damrak north, Stationsplein, Centraal | `c03_*` | -380..60, -780..-230 | 3 |
| C-05 | Nieuwendijk / Dam north-east | `c05_*` | -560..-380, -230..-82 | 4 |
| C-06 | Centraal station shell (masses only) | `c06_*` | -180..210, -895..-495 | 5 |
| C-04 | Jordaan east / west canal belt north | `c04_*` | -560..-380, -800..-230 | 6 |
| C-08 | Rokin / south canal ring | `c08_*` | -560..-320, 180..360 | 7 |
| C-09 | Dam west edge / Kalverstraat head | `c09_*` | -560..-470, -82..180 | 8 |
| C-10 | Prins Hendrikkade / Oosterdok east band | `c10_*` | 60..320, -800..-340 | 9 |
| C-07a | Dam Square plaza (hand-authored ring + rim lamps) | `dam_data.inc`, `dam_kit.inc` (`gtamsDamLife`) | — | — |
| Beursplein | Square + OSM furniture + Charging Bull | `beurs_data.inc`, `gtamsBeurspleinLife` in `dam_kit.inc` | — | — |
| G-01 | Parks and greens | `greens_*` | — | — |
| M-01 | Metro pavilions, bus/tram stops | `metro_*` | — | — |

Live map bounds: `grep -n "static constexpr float MAP_X0" src/gtams.cpp`, the `#if GTAMS` branch (also in §3.0b).

**Next free unit id: `python3 tools/new_strip.py list`.** C-07 is taken by the Dam plaza (C-07a). Never reuse an id that
already has files, a branch (`git branch -a | grep -i c11`) or a board row in `DEV.md` §6.

---

## 2. Coordinate system (never change it)

- World units are metres. `x` = east, `z` = **south**, `y` = up. North is `-z`.
- Origin is the **Waag** OSM centroid (way 57857390): `LAT0 = 52.37273788629033`,
  `LON0 = 4.900350012096773` (`tools/bake_gtams_a01.py`).
- Street ground `y = 0`; canal surface `WATER_Y = -2.2`; canal bed `-3.2`.
- Engine yaw `0` faces east (`+x`); yaw `-π/2` faces north. `yaw = atan2(dz, dx)` faces the
  direction `(dx, dz)`.
- Spawn `{0, 0, 28}`, yaw `-π/2` (looking north at the Waag).
- Landmarks: Dam ≈ `(-529, -38)`; Dam Square way 94756489 ≈ `x[-655, -399] z[-123, 37]`;
  Centraal ≈ `(-5, -680)`; Damrak mid ≈ `(-330, -316)`; Café Belgique (Gravenstraat 2,
  OSM node 1886938068) ≈ `(-494.5, -175.4)`.

### 2.1 lat/lon → x, z

Import the projection; never re-derive it:

```python
from importlib.machinery import SourceFileLoader
A01 = SourceFileLoader("bake_gtams_a01", "tools/bake_gtams_a01.py").load_module()
x, z = A01.xz(lat, lon)          # e.g. A01.xz(52.3743146, 4.8930894) -> (-494.49, -175.45)
```

`xz()` is a local equirectangular projection:
`mlat = 111132.92 - 559.82·cos(2·LAT0)` (≈ 111275.41 m/deg),
`mlon = 111412.84·cos(LAT0) - 93.5·cos(3·LAT0)` (≈ 68106.14 m/deg),
`x = (lon - LON0)·mlon`, `z = -(lat - LAT0)·mlat`.

### 2.2 x, z → lat/lon (inverse)

`lat = LAT0 - z / mlat`, `lon = LON0 + x / mlon`. Two existing implementations:
`tools/gtams_passages.py::_to_latlon(x, z)` (returns `{"lat", "lon"}`) and
`tools/amsterdam_street_view.py::game_to_wgs(x, z)` (returns `(lon, lat)`, note the order).

```sh
python3 -c "import sys; sys.path.insert(0,'tools'); import gtams_passages as g; print(g._to_latlon(-494.5, -175.4))"
```

3DBAG vertices arrive in RD New (EPSG:28992); `A01.rd_to_wgs(x, y)` converts them before `xz()`.

---

## 3. Work units, naming and file layout

| Thing | Convention | Example |
| --- | --- | --- |
| Unit id | `C-nn` street strips, `A-nn` landmark/unique facades; plazas and dressing passes get a descriptive name | `C-11`, `C-07a`, Beursplein |
| Baker | `tools/bake_gtams_<unit>.py` | `tools/bake_gtams_c10.py` |
| OSM cache | `data/gtams/<unit>_osm.json` (stamped with `gtams_bbox`) | `data/gtams/c10_osm.json` |
| Ownership + provenance | `data/gtams/<unit>_sources.json` (`osm_way_ids`: `streets_emitted`, `bridges_emitted`, `waters_emitted`, `masses_emitted`; plus strip, seams, skipped, notes) | `data/gtams/c08_sources.json` |
| Generated data | `src/gtams/<unit>_data.inc` — **generated, never hand-edited** | `src/gtams/c10_data.inc` |
| Kit (draw code) | `src/gtams/<unit>_kit.inc` — **hand-written**, copied from the previous unit's kit | `src/gtams/c10_kit.inc` |
| Unit log | `DEV-<UNIT>.md` at repo root (rect, counts, skips, audit, hook notes, what still looks wrong) | `DEV-C05.md` |
| Data symbols | `C11_WAYS`/`_N`, `C11_MASSES`/`_N`, `C11_MASS_17`, `C11_MASS_17_TRI`, `C11_WATERS`, `C11_BRIDGES`, `C11_X0/X1/Z0/Z1` | `C10_WAYS_N` |
| Kit entry points | `gtamsC11Ways/Waters/Bridges/Masses`, `gtamsC11Near`, `gtamsC11Far` | `gtamsC10Near` |

Data shape (copy `c10_data.inc` or `c08_data.inc`):

- Ways (`GtamsWay {p, n, width, kind, offset, name}`). Kinds: `0` quiet brick carriageway,
  `1` red bike path, `2` sidewalk / steeg / pedestrian street, `3` asphalt distributor,
  `4` fietsroute shared carriageway. `gtamsCarriage(kind)` is true for 0, 3, 4. A kind-2 way
  with `width >= 3.2` counts as a "shopping street" for storefronts and dev warps.
  Sidewalk and bike ribbons store the road centreline plus `offset`.
- Ribbons (`gtamsRibbonSeg`, last argument = way kind): cycle paths lie on top (`GTAMS_CYCLE_Y`) and run on through crossings,
  with round ends at every vertex; their white edge (kind -1) stops inside any other cycle path or road. New kits must pass `w.kind`.
- Every touristic square, park or sight gets food stands: rows in `gtamsStandList` (dam_kit.inc), reusing the existing kinds. OSM's little
  building of a real stand is retired in `landmarks_registry.inc` and the row marked `box`.
- A bridge with no water within 2.5 m of its deck is laid flat as street (`gtamsBridgeDry`). Bake its water and it arches again.
- Waters, bridges: tables with `_N`. A unit with none emits an empty table with `N = 0`;
  queries must never dereference a null polygon.
- Masses (`GtamsMass {p, n, tri, tn, height, cx, cz, seed}`): footprint ring + earclip
  triangulation. Heights from OSM / 3DBAG, else the baker default.
- Way kind 5 = topmost road surface (.078, dark asphalt): draws OVER the cycle (.071) and pavement (.068) ribbons so a road
  crossing them reads contiguous with the walk passing beneath. Only where a road must top a park walk or bikelane
  (Vondelbrug, issue #30). If used in another unit, mirror the material/y ternary in that unit's kit and keep kind 5 in
  `gtamsCarriage` + both travel filters (query.inc); it stays out of quay parking (kinds 0/4).
- `bridge=viaduct` over land (a road deck OSM raises over a park or a path, no water under it): NOT a bridge-table entry —
  the engine's bridge renderer is a brick arch keyed to water level and on land it mounds what passes under. Bake the
  centrelines as ground-level street ribbons and let the intersection machinery cross them (Vondelbrug, issue #30, user
  decision 2027-01-01). The strip bakers' street loop exempts `bridge=viaduct` from the indoor skip for exactly this.
- Retired footprints (footprints deliberately not baked) are id skips in `tools/bake_gtams_base.py`
  with a dated comment, next to `skip_water`. Example: 267091501, the footprint that capped the
  Huidenvettersloot footway in a dead end (issue #33, retired 2027-01-01 so the alley opens east
  through to Nieuwmarkt street). `base_data.inc` is not a pure re-bake of the current cache, so such
  a cut goes into the baker AND into the baked row (registry line + `GTAMS_MASSES_N`), never only one.
- Bounds floats, snapped so each edge coincides with the neighbour's edge (seams are half-open:
  the existing neighbour owns its edge inclusively).

### 3.0b Units built so far and their registry slots (keep in step)

| Slot | Unit | Strip x × z | Area |
| --- | --- | --- | --- |
| 0 | GTAMS (base) | Nieuwmarkt | the reference area: never change without the user's OK |
| 1–11 | C01–C12 | the centrum | see each `DEV-C<nn>.md` / baker docstring |
| 12 | free | - | was reserved for C-14; `new_strip.py hook` gives the next slot after the last |
| 13 | C-30 | [-1320, -760] × [720, 1200] | Leidsestraat, Leidseplein, Leidsegracht, Max Euweplein |
| 14 | C-15 | [-1040, -880] × [180, 720] | Herengracht/Keizersgracht south, Nine Streets, Koningsplein |
| 15 | C-31 | [-1640, -760] × [1200, 1680] | Rijksmuseum, Museumplein north, Vondelpark gate |
| 16 | C-13 | [-320, 320] × [360, 720] | Rembrandtplein north, Amstel west bank, Munt east |
| 17 | C-32 | [-760, 320] × [720, 1200] | Rembrandtplein, Reguliersgracht, the Amstel, Magere Brug |
| 18 | C-33 | [-2440, -1640] × [1200, 1680] | Vondelpark (pond, paths, playgrounds), Overtoom, Vondelstraat, Helmersstraten |
| 19 | C-16 | [-1040, -880] × [-800, -400] | Brouwersgracht, canal ring north, Noorderkerk |
| 20 | C-14 | [-1040, -880] × [-400, 180] | Raadhuisstraat, Huis Bartolotti |
| 21 | C-17 | [-1200, -1040] × [-400, 180] | Westerkerk, Anne Frank Huis, Prinsengracht |
| 22 | C-19 | [-1200, -1040] × [-800, -400] | Noordermarkt, Prinsengracht north |
| 23 | C-18 | [-1520, -1040] × [180, 720] | Nine Streets west, Leidsegracht |
| 24 | C-21 | [-1520, -1200] × [-400, 180] | Jordaan, Rozengracht |
| 25 | C-20 | [-1520, -1200] × [-800, -400] | Jordaan north |
| 26 | C-22 | [-1520, -1040] × [-1280, -800] | Haarlemmerdijk |
| 27 | C-28 | [-1040, -380] × [-1280, -800] | Haarlemmerstraat, Westelijke Eilanden |
| 28 | C-23 | [-2320, -1520] × [-1280, -800] | Staatsliedenbuurt |
| 29 | C-24 | [-2320, -1520] × [-800, -320] | Frederik Hendrikbuurt |
| 30 | C-25 | [-2320, -1520] × [-320, 160] | Bilderdijkpark, Hugo de Grootplein |
| 31 | C-26 | [-2160, -1520] × [160, 720] | Da Costabuurt, Kinkerstraat |
| 32 | C-27 | [-2120, -1320] × [720, 1200] | Helmersbuurt, Overtoom |
| 33 | HAND | single buildings | placed by hand in `hand_data.inc` (Dirk, Tweede Hugo de Grootstraat); see DEV.md §7.2d |
| 34 | C-35 | [-3120, -2320] × [-800, -320] | Admiraal de Ruijterweg, Willem de Zwijgerlaan |
| 35 | C-34 | [-3120, -2320] × [-1280, -800] | Bos en Lommerweg east, Westerpark west |
| 36 | C-36 | [-3120, -2320] × [-320, 160] | Jan van Galenstraat, Geuzenbuurt, De Krommert |
| 37 | C-40 | [-3920, -3120] × [-800, -320] | Bos en Lommerplein, over the A10 |
| 38 | RING | the A10 between the strips | the motorway in its cutting: `ring_data.inc`, `ring.inc` |
| 39 | FILL | everywhere | buildings that fell between two strips: `tools/find_missing_buildings.py --bake` |
| 40 | HARB | round Centraal | the IJ, Open Havenfront, Oosterdok as ONE water: `tools/bake_gtams_harbour.py` (`--list`: missing water, whole map) |
| 41 | YARD | Food Center | service roads, docks, building site: `tools/bake_gtams_yard.py`, `yard.inc` |
| 42 | C-41 | [-380, 320] × [-1280, -800] | De Ruijterkade, the IJ, Buiksloterweg, A'DAM tower, EYE (`ij.inc`) |
| 43 | C-42 | [-4720, -3920] × [-960, -480] | Kolenkitbuurt, Burgemeester de Vlugtlaan, Gerbrandypark; De Kolenkit (`west.inc`, its mass is C-40's) |
| 44 | DYKE | x -4550 to -4100 | ring railway and metro 50 on their dyke, stations De Vlugtlaan and Jan van Galenstraat: `tools/bake_gtams_dyke.py`, `dyke.inc` |
| 45 | C-43 | [-5520, -4720] × [-960, -480] | Slotermeer, Plein '40-'45 with market and Vrijheidscarillon (`west.inc`) |
| 46 | C-37 | [-3920, -3120] × [-1280, -800] | Landlust, Bosleeuw; De Boomkerk (`west_landmarks.inc`) |
| 47 | C-44 | [-4720, -3920] × [-480, 0] | between the ring railway and the A10, south of De Vlugtlaan |
| 48 | C-45 | [-3920, -3120] × [-320, 160] | Erasmuspark, Jan van Galenstraat; Jeruzalemkerk (its mass is FILL's), Sint-Josephkerk (`west_landmarks.inc`) |
| 49 | C-46 | [-3120, -2160] × [160, 720] | De Baarsjes; Westermoskee (`west_landmarks.inc`) |
| 50 | C-47 | [-3120, -2120] × [720, 1200] | Postjesbuurt, Admiralengracht; Het Sieraad (`west_landmarks.inc`) |
| 51 | C-48 | [-3920, -3120] × [160, 720] | Mercatorplein with Berlage's two towers and gates (`west_landmarks.inc`) |
| 52 | C-49 | [-3920, -3120] × [720, 1200] | Hoofdweg south, Postjesweg, edge of the Rembrandtpark |
| 53 | C-50 | [-4720, -3920] × [0, 480] | Overtoomse Veld; metro station Jan van Galenstraat on the dyke (`dyke.inc`) |
| 54 | C-51 | [-3120, -2440] × [1200, 1680] | Overtoom west, west end of the Vondelpark |
| 55 | C-54 | [-4720, -3920] × [-1400, -960] | Slotermeer north-east: Harry Koningsbergerstraat, Haarlemmerweg (postcode 1063) |
| 56 | C-55 | [-5520, -4720] × [-1400, -960] | Slotermeer north: Burgemeester Eliasstraat, Sint-Catharinakerk / Mor Sharbil, Westereindflat |
| 57 | C-56 | [-6080, -5520] × [-1400, -640] | Slotermeer west: mill De 1200 Roe, Burgemeester van Leeuwenlaan |
| 58 | C-57 | [-760, 320] × [1200, 1680] | South-east ring: Weteringschans and its planted runs, Frederiksplein, the Amstel with the Amstel Hotel on the straddler rule, Stadhouderskade, the Heineken brewery, Rijksacademie |
| 59 | C-58 | [-3120, -2440] × [1680, 2280] | Vondelpark west, Amstelveenseweg, Koninginneweg |
| 60 | C-59 | [-2440, -1640] × [1680, 2280] | Vondelpark south, Willemsparkweg, De Lairessestraat |
| 61 | C-60 | [-1640, -760] × [1680, 2280] | Museumplein south, Concertgebouw (still a plain mass), Van Baerlestraat, Roelof Hartplein |
| 62 | C-61 | [-760, 0] × [1680, 2280] | De Pijp: Albert Cuyp market (`gtamsCuypStalls`, query.inc), Sarphatipark, metro De Pijp |
| 63 | C-62 | [0, 760] × [1680, 2280] | De Pijp east, Van Woustraat, the Amstel, Weesperzijde |
| 64 | C-63 | [-3120, -2440] × [2280, 2840] | Hoofddorpplein side, Zeilstraat, Haarlemmermeerstation, Sint-Agneskerk (plain mass) |
| 65 | C-64 | [-2440, -1640] × [2280, 2840] | Apollolaan west with the Hilton, Cornelis Krusemanstraat, Valeriusplein |
| 66 | C-65 | [-1640, -760] × [2280, 2840] | Beethovenstraat, Apollolaan, Noorder Amstelkanaal |
| 67 | C-66 | [-760, 0] × [2280, 2840] | De Pijp south, Hotel Okura (plain mass), Amstelkanaal |
| 68 | C-67 | [0, 760] × [2280, 2840] | Rivierenbuurt north, Van Woustraat south, Amsteldijk, Weesperzijde |

Postcode 1063 is complete; the Haarlemmerweg is its northern edge. The south-east gap (the grey block east of the
Grachtengordel in the user's map screenshot) is C-57; what remains unbuilt south-east of it is outside the live bounds.

C-16..C-25 are reserved for the westward route (`tmp/agent-prompt-west-sloterdijk.md`); the
south-west series continues at C-34+. The next free slot is 69; the box index holds 128.
Live bounds (2026-12-31): `MAP_X0 = -6080, MAP_X1 = 760, MAP_Z0 = -1400, MAP_Z1 = 2840`. The greens baker keeps a green
wholly west of -1640 only where it reaches a built strip (`*_sources.json`), so no lawn lies on empty land. Grids over the map (traffic lanes, walkers, collision cells, the soft wall) take their size from
`MAP_*`: never write a cell count by hand. Three of them had been outgrown, which left streets east of the Waag without traffic.

### 3.0d Rules every strip follows since 2026-12-31

- **Red is for cycle paths only.** Pavements use `GTAMS_PAVEMENT` (grey slabs), brick streets `GTAMS_KLINKER` (brown), both in
  `query.inc`. People walk on the pavement ribbons; where a cycle path lies over one they stop and go on behind it (`WalkNet::build`).
- **The garden city has shops only where a real business stands** within 16 m (`gtamsTradeNear`): the Harry Koningsbergerstraat has none.
- **Unmeasured buildings** under 70 m² are sheds or garages and get 3.0 m, never the usual 14.9 m.
- **Coffeeshops at their exact spot:** `GTAMS_CORNERS` (query.inc) gives the wall, the start and width of the front; the drawer and
  the sign after a street photograph are in `coffee_corners.inc`. Done: Risky Business, Sensemillia. Take the corner from the
  footprint, the side from the photo and the number from the address register.
- **Traffic lights:** `tools/bake_gtams_signals.py --fetch` after the map grows (OSM signals, groups of four or more). The lanes that
  stop, the phases and the poles follow by themselves (`gtamsSignals`, roads.inc); small streets get none.

### 3.0c Fast travel and the soft wall (`src/gtams/travel.inc`)

- Every new strip adds its main place to `GTAMS_TRAVEL` (one row). The TOOLS menu builds its list from it.
- The soft wall ("COMING SOON!") round the built city needs nothing: it follows the streets, buildings and
  canals in `GTAMS_UNITS`. Gate: `tools/harness/run.sh edge` (never passable, never throws a rider, every
  destination well inside).

**The maps need nothing either.** The big map, its default zoom, the radar and the wall read one outline (`gtamsCityLines`, query.inc) over
`GTAMS_UNITS` and the greens. Never type a size, a zoom or a bound for a strip: `new_strip.py hook` sets `MAP_*`, `check_map_pr.py`
fails when they are not exactly the span of the strips or when a strip PR touches a core map file, and `run.sh edge` fails when a unit
does not fit the opening view or holds a broken or far-off point.

### 3.0d What a finished strip contains, and how to prove it

1. Real content: coffeeshops, hotels, major shops, attractions with their set pieces, **metro stations at
   their real spots**, one `GTAMS_TRAVEL` row, and a bus line if a main street runs through it (a
   `GtamsBusLine` that shares no street with another line).
2. Water and bridges: `audit_fake_waters.py` reports nothing new; `paved_water` shows no new "middle"
   metres; every OSM bridge (`yes` and `movable`) has a deck and its piece of street.
3. Landmark roofs follow the footprint (`lmInsetCap`, `lmOnWall`), never its bounding box: Centraal
   fills 63% of its box, so a box roof hung over the square with gables floating beside it.
4. Parked cars and two-wheelers, the soft wall, the big map and the radar, and the GPS graph come by themselves from
   `GTAMS_UNITS`: check them, do not place them by hand.
5. `tools/harness/run.sh` passes, smoke passes, and a few small shots of the key places look like the photos.

6. **Neighbours first**: a strip can be cut off by a canal or a closed site although it touches the city (C-35 alone hung on one street
   corner). `check_map_pr.py` prints how much of its roads hangs together with the city: below 60%, bake its neighbours with it.
7. **House style follows the age of the quarter** (`gtamsHouseDistrict`): canal gables stop at the Kostverlorenvaart; west of x = -2325 the
   1910-1940 belt (`GFD_BELT20`) has brick blocks, flat tops, one brick for some 90 m. West of x = -3942 the post-war
   garden city (`gtamsGardenCity`, `west.inc`): flats with balconies on every side, tiled roofs on the low rows, lawns between them.
8. Shops: `fetch_retail_osm.py "S,W,N,E"` adds a box (all of Nieuw-West up to 4.805 is in), the passes do the rest. Lawns, woods
   and car parks: add the new box to `greens_more_osm.json` (in up to 4.806).

### 3.0f The ground between the strips' streets and houses (map-wide passes, re-run them after EVERY new strip)

No strip draws what is neither street, building nor canal. These passes do, over the whole built map; the order matters:

**`tools/rebake_passes.sh`** runs them all in order (two minutes); `tools/rebake_passes.sh c44` bakes strip C-44 first with the shared data out of
the way. New strip: `new_strip.py start`, `rebake_passes.sh cNN`, `new_strip.py hook`, `rebake_passes.sh`.

| Tool | What it adds | Drawn by |
| --- | --- | --- |
| `find_missing_buildings.py --bake` | houses two strips left to each other | the FILL unit |
| `bake_gtams_harbour.py` | harbour water, and the IJ past the map's edge (`HARB_FAR`, `horizon`) | `gtamsHandMasses` |
| `bake_gtams_dyke.py` | the ring railway west of the A10; streets of the strips get a deck over them by themselves | `dyke.inc` |
| `bake_gtams_rail.py` | tracks, overhead line, trains | `rail.inc` |
| `bake_gtams_greens.py` | parks, grass, pitches; kind 5 woodland, kind 6 cemetery (`greens_more_osm.json`) | `greens_kit.inc` |
| `bake_gtams_lots.py` | car parks: asphalt, bays, and a parking space of the traffic system in each | `gtamsLots` |
| `bake_gtams_plazas.py` (last) | whatever is still bare: squares get trees, benches, racks; closed courtyards are gardens; ballast between tracks | `gtamsPlazas` |

A square furnished by hand goes into `HAND` in the last tool, or it gets trees between its own set pieces. `ring_data.inc`, `fill_data.inc`
and `harbour_data.inc` must be out of `src/gtams` while a strip baker runs (they would count as neighbours), then put back and re-baked.
`primary` and `busway` roads, tunnels and viaducts are skipped by the strip template: where they are the only through road, list them
in `FLAT` and draw hand-made pieces with `LINKS` (see `bake_gtams_c41.py`).

### 3.0e Street life that comes by itself

Do not place these by hand: Dutch fronts on walls facing a street or a pedestrian way 3.2 m or wider, anonymous shops (their
trade follows the nearest real business), terraces, containers, bags and flags. Real shops still need their retail row. Waste containers, bags and flags go beside a street only: a footway more than 14 m from any carriageway (a plaza walk, a square) gets none (user, 2026-12-31).
The automatic rack pass (`gtamsBikeRacks`, kit.inc) wants a footway 3.2 m or wider; narrower ribbons get nothing on their own.
A street whose photos show rows of bicycles gets a hand-walked pass instead — `gtamsSabFurniture` (street_extras.inc) for
Sint Antoniesbreestraat, 2027-01-01: a hoop at the outer half of each ribbon every 6 m, planters and benches between them,
guarded like every dressing pass (never in a mass, in water or on the carriageway, clear of the walking line).
Phones draw only the coarser levels of detail (`slim()`), so parts under 6 cm may merge there; check nothing depends on them.

### 3.1 The future map: zones and who builds what (2026-12-30)

The game will grow from the centrum to greater Amsterdam: Jordaan and the Grachtengordel, Westerpark,
Bos en Lommer, Oud-West, Geuzenveld/Slotermeer, Slotervaart/Sloterplas, Osdorp/De Aker,
Oud-Zuid/De Pijp and the Olympisch Stadion. **The game area is the outline `limit` in `zones.json` (user, 2026-12-31)**: no Schiphol, Badhoevedorp,
Sloten, Zuidas, Oost or Zeeburg for now; `new_strip.py start` refuses a strip with less than 40% inside it.

- **`data/gtams/zones.json` is the zoning plan** and the only place zones are defined: one entry
  per district with `id`, `name`, a box (`"box": [lat_s, lat_n, lon_w, lon_e]` or
  `"local": [x0, z0, x1, z1]` in metres), `status` and `builder`. Bake it with
  `python3 tools/bake_gtams_zones.py` → `src/gtams/zones_data.inc` and `limit.inc` (generated; never hand-edit). The outline is not in a `*_data.inc`
  on purpose: the passes read every such file, and once took it for one building over the whole city.
- **Status:** `0` planned, `1` skeleton (streets and water only), `2` building, `3` live.
  The big map names every zone that is not live on dark open land; whatever is built shows, in any zone.
- **Claiming a zone:** before you start, set `builder` (your unit or agent name) and
  `status: 2` in your branch, and cut your work into `C-nn` strips inside the zone (§3 table).
  Strips are still 40 m-tile aligned and snapped to their neighbours' edges (§7). When a strip is
  merged and plays well, the zone can move to `3`; until the whole zone is done it stays `2`.
- **Zone boxes are rough** (district boxes, not outlines). Refine a zone's box into its real
  outline when you take it on, and never let two zones you touch overlap after your change.
- The map's playable bounds (`MAP_X0/X1/Z0/Z1`) grow with the built strips, not with the zones.

---

## 4. The pipeline at a glance

```
research (OSM + map + street view, §5)
  -> bake  (tools/bake_gtams_<unit>.py -> <unit>_data.inc + <unit>_sources.json, §6)
  -> kit   (src/gtams/<unit>_kit.inc, copied from the previous unit)
  -> hook  (gtams.cpp + query/roads/chart/kit loops, box-index slot, §7)
  -> verify (em++ -fsyntax-only, harness run.sh, diff.sh main, cmp, §11)
  -> PR    (measured results + tp test spots, §13)
  -> maintainer: ./build.sh wasm, commits the bundle, user tests in the browser (§12), merge
```

Detail passes (branded shops, hotels, plazas) skip the bake/hook steps they don't need; their
worked examples are §8–§10.

---

## 5. How to look things up (mandatory before you claim anything)

**Rule: confirm geometry against a map before claiming a gap, a missing building or a fix.**
The bug report "there is a gap in the Damrak facade" was real; the fix came from comparing OSM
footprints with what each unit *emitted*. Equally, a "gap" can be a real street or passage that
must stay open. Look first, then change.

### 5.1 OSM via the Overpass API

Endpoint: `https://overpass-api.de/api/interpreter` (POST, `data=<query>`). Send a generic
`User-Agent` such as `GTAMS-dev/0.1`; never put personal details in requests. Bakers fetch through
`A01.fetch(url, dest, query.encode())`.

bbox order in Overpass is **south, west, north, east**. Get it from game coordinates with §2.2.

Strip extract (the query every C-unit baker uses; from `fetch_osm()` in `tools/bake_gtams_c10.py`):

```
[out:json][timeout:120];
(
  way["highway"](S,W,N,E);
  way["waterway"](S,W,N,E);
  way["natural"="water"](S,W,N,E);
  way["water"](S,W,N,E);
  way["bridge"](S,W,N,E);
  way["building"](S,W,N,E);
  way["leisure"="park"](S,W,N,E);
  way["place"="square"](S,W,N,E);
  way["area:highway"](S,W,N,E);
  way["public_transport"="platform"](S,W,N,E);
  relation["natural"="water"](S,W,N,E);
  relation["water"](S,W,N,E);
  relation["waterway"="canal"](S,W,N,E);
  relation["place"="square"](S,W,N,E);
);
out geom tags;
```

A square and everything OSM maps inside it (the Beursplein query, verbatim from the header of
`src/gtams/beurs_data.inc`):

```
way(10503781);map_to_area->.a;(node(area.a)["natural"="tree"];node(area.a)["amenity"~"bench|fountain|waste_basket|bicycle_parking|drinking_water"];node(area.a)["highway"="street_lamp"];node(area.a)["tourism"="artwork"];);out body;way(10503781);out geom;
```

A shop or venue by name or brand in a bbox (both checked live on 2026-12-29):

```sh
curl -s -A "GTAMS-dev/0.1" --data-urlencode \
  'data=[out:json][timeout:30];nwr["name"~"Belgique",i](52.3700,4.8900,52.3780,4.8990);out center tags;' \
  https://overpass-api.de/api/interpreter
# -> node 1886938068 "Café Belgique" amenity=pub, addr:street=Gravenstraat addr:housenumber=2

curl -s -A "GTAMS-dev/0.1" --data-urlencode \
  'data=[out:json][timeout:30];nwr["brand"="Albert Heijn"](52.3700,4.8900,52.3780,4.8990);out center tags;' \
  https://overpass-api.de/api/interpreter
# -> node 4453950325 Albert Heijn, Nieuwezijds Voorburgwal 226
```

Other real queries in the repo to copy from: coffeeshops (`OVERPASS_QUERY` in
`tools/bake_gtams_shops.py`), street furniture (`tools/bake_gtams_street.py`), bus/tram stops
(`tools/bake_gtams_metro.py`), buildings in a bbox (`osm_buildings()` in
`tools/gtams_fill_worklist.py`).

Useful OSM tags: `building`, `building:levels`, `height`, `highway` (note `busway` at
Centraal: the C03 baker had to learn it), `tunnel=building_passage` / `covered=yes` (passages,
§6.3), `bridge=yes` + `layer`, `area:highway`, `place=square`, `shop`, `amenity`, `brand`,
`addr:street`, `addr:housenumber`.

### 5.2 Cached extracts — use them first

`data/gtams/*_osm.json` hold the extracts each baker used (`c01`…`c10`, `base`, `a01`…`a04`,
`beursplein`, `greens`, `stops`, `street`), plus `live_map_osm.json` (buildings, greens and ways
over the whole live map, used by `tools/gtams_gap_audit.py`). A baker re-fetches only when its
cache is missing or the `gtams_bbox` stamp differs. Delete a cache only when the source data itself
must change, and say so in the PR (a changed cache changes the bake).

**A neighbour's cache is not its claim.** Units fetch generous margins. What a unit owns is what
it *emitted*: `osm_way_ids` in its `_sources.json` (base writes `base_sources.json`).

### 5.3 Maps and street-level imagery

- **Map check:** open the area on openstreetmap.org (or any web map) and compare the facade line,
  street connections and passages with the in-game city map (M) and with `probe` (§11.3). The OSM
  "Query features" tool gives the way id under the cursor.
- **Street level:** `tools/amsterdam_street_view.py` uses the free Amsterdam Panorama API and the
  PDOK geocoder (no keys):
  ```sh
  python3 tools/amsterdam_street_view.py "Damrak 1, Amsterdam"
  python3 tools/amsterdam_street_view.py --x -494.5 --z -175.4 --name gravenstraat -o /tmp/ref.jpg
  python3 tools/amsterdam_street_view.py "Dam 1, Amsterdam" --full      # 360° panorama
  ```
  Committed references live in `data/gtams/street/` and `data/gtams/refs/`; the street look
  guide is `data/gtams/street-look.md`. Google Maps / Street View are fine for a visual check, but
  record what you looked at (address, direction) in `_sources.json` notes or the PR, and do not
  copy their imagery into the repo.
- **Heights / footprints:** 3DBAG and the BAG (see `tools/bake_gtams_a02.py` for the API use).

### 5.4 Verifying a shop's address

1. Find the node: Overpass by `name` / `brand` in a bbox (above).
2. Check `addr:street` + `addr:housenumber` against the address you are placing, and look at it
   on street level (the shop is on that facade, not round the corner).
3. Convert with `A01.xz()`; the node is usually *inside* the building. The anchor must sit in
   front of the **street-facing** wall: check with `anchor --at x z` (§11.3) and nudge onto the
   facade if needed, recording the node id and the nudge in the row's `note`.

---

## 6. Writing a strip baker (worked example: `bake_gtams_c08.py` / `c10.py`)

Start by copying the newest strip baker (`tools/bake_gtams_c10.py`, or `c08.py` for a canal
strip). Both are ~750 lines with the same skeleton.

### 6.1 Header and constants

- Docstring: unit, strip rectangle with **every seam named** (e.g. "east x = -320 (base west
  edge; base owns x >= -320)"), frontage rule, corridor guard, seam-street rule, sources, output.
- `STRIP = (x0, x1, z0, z1)` and `OSM_BBOX = (south, west, north, east)` with ~45 m margin so
  ways crossing a seam are fetched whole.
- `CACHE`, `SOURCES`, `BASE_SOURCES`, `PRIOR_SOURCES` (every existing `c*_sources.json`).
- `A01 = SourceFileLoader("bake_gtams_a01", ...).load_module()` for `xz`, `clean`, `area`,
  `earclip`, `fetch`, `ring_from_way`.
- `STREET_W` (highway → width), `DISTRIBUTOR` / `FIETSROUTE` name sets (must match what
  neighbouring units gave the same street so seam halves match), `FRONTAGE_M`, `EDGE_ALLOW`.

### 6.2 `main()` in order (c08 section comments)

```python
osm = fetch_osm()                                  # cached Overpass extract
osm = apply_building_passages(osm)                 # 1. passages open, buildings split (§6.3)
base_emitted = ids from base_sources.json          # 2. ownership = what units EMITTED
prior_ids = load_emitted_ids(*PRIOR_SOURCES)
# collect outdoor street centrelines (this strip + base/prior streets crossing in)
# ---- streets, bike and foot ways ----            # 3. profile() -> carriageway + sidewalks + bike
#      seam streets: a way a prior unit emitted is re-emitted clipped to THIS strip only
# ---- canal bridges ----                          # 4. bridges = merge_parallel_decks(bridges)
# ---- water ----
# ---- masses, with the frontage rule and the corridor guard ----
guard, _ = corridor.build_corridors(ways)          # 5. clip footprints off every public way
#      skip ids already emitted by base/prior units
#      wall_fronts_street(pts, outdoor_centres, FRONTAGE_M)   # 6. light-map frontage rule
# ---- re-audit baked output ----
corridor.audit(audit_ways, audit_masses, label=" C-11")      # 7. must print 0
# write src/gtams/c11_data.inc and data/gtams/c11_sources.json, print counts
```

### 6.3 The shared helpers — every new baker must use all of them

| Helper | Call | Why it exists |
| --- | --- | --- |
| `tools/gtams_corridor.py` | `corridor.build_corridors(ways)` then clip each footprint; `corridor.audit(ways, masses, label)` | Every public way (carriageway, bike, sidewalk, footway, path, steps, steeg) is a corridor = centreline buffered by half the ribbon width + 0.75 m clearance. Overlapping footprints are clipped; one losing > 55 % (`DROP_FRACTION`) is dropped. The old midpoint test sealed dozens of stegen. |
| `tools/gtams_passages.py` | `osm = apply_building_passages(osm)` right after `fetch_osm()` | `tunnel`/`covered=building_passage` ways are public routes under a building (Dirk van Hasseltssteeg, Beurspassage, part of Nieuwendijk, Prinsenhofssteeg). The passage becomes a street and the building is split along it, every piece kept. Treated as "indoor", they became walls and dead ends. Centraal's own tunnels are left for the station work. |
| `tools/gtams_frontage.py` | `wall_fronts_street(poly, streets, FRONTAGE_M)` | Light-map rule: bake a building only when its **nearest wall** is within `FRONTAGE_M` of an outdoor street. Measuring from the centroid dropped deep buildings whose facade is on the street (three on Rokin's east side). |
| `tools/gtams_bridges.py` | `bridges = merge_parallel_decks(bridges)` before writing | OSM draws one wide crossing as several parallel `bridge=yes` ways. Baked separately they overlap with different arches: false floors, rails and side walls through the middle (Stationsplein, Sint Nicolaasbrug). |
| `tools/gtams_bridges.py` | `bridges = cover_water_crossings(ways, waters, bridges, osm=osm)` before the merge | No street or path crosses open water without a deck (locks, thin quay slivers): a flat deck is laid wherever a centreline crosses any OSM water ring. Vehicles fell through at Heiligewegssluis. |
| `gtams_waters.is_area(el)` + `tools/audit_fake_waters.py` | in every water test of the baker: `... and is_area(el)` | OSM maps a canal both as an area and as an **open centre line** (`waterway=canal`). A line closed into a ring is a false canal: 49 of them covered streets (Herengracht, Groenburgwal, Singelgracht), got quay walls and railings, blocked houses and made `cover_water_crossings` lay fake decks (one 184 m long). The audit must report no new ones (4 known in C-10: its real harbour water is still missing). |
| `bridge` tags | `tags.get("bridge") in ("yes", "movable")` | Drawbridges are `movable`; with `yes` only, 8 bridges and their street pieces were missing (Amstel, Staalstraat, Aluminiumbrug, Weesperstraat...). |
| `tools/gtams_waters.py` | after the strip's water loop: `for w in strip_waters(osm, STRIP, owned, A01.xz, A01.earclip, centroid): waters.append(w); source_waters.append(w["id"])` | The centroid rule misses water mapped as a multipolygon **relation** (the Amstel, relation 8730108) and big water ways centred in no built strip. Relations are polygonised from their member lines (outers minus inners) and every strip they cross clips its own slice; plain ways are taken only when no built strip (from `*_sources.json`) owns their centroid. The Amstel was missing from C-13/C-32 without it. Check with a quay test (water beside the canal-named quay streets, ~90%). |
| `data/gtams/<unit>_sources.json` | read every prior unit's `osm_way_ids`; read `base_sources.json` for base | Ownership is what a unit **emitted**. Inferring it from `base_osm.json` left two holes (~56 m and ~47 m) in the Damrak west facade and 93 buildings undrawn. |

Current adoption (be aware when you touch an old baker): `c03` uses all of corridor, passages
and bridge merge; `c04`, `c05` use corridor + passages; `c08`, `c09`, `c10` use corridor +
passages + frontage; `c01`, `c02` use passages only; `base` uses none of them (it is the
untouchable reference). Only `c03` calls `merge_parallel_decks`; C10 has 10 candidate lane groups
still to review against photos before enabling it there (see `DEV.md` §1.7, roadmap item 1). A new
baker uses all of them (`c13`, `c15`, `c30`, `c31`, `c32` are the current template).

### 6.3b What the newest bakers do for you (template: `bake_gtams_c28.py`, copied by `new_strip.py`)

- **Water** `gtams_waters.box_waters`: every OSM water area cut to the strip's box, minus the water already baked. No holes
  and no doubles in any order. Older bakers still use the centroid rule: do not bake them again without checking their water.
- **Buildings** `dry_masses` (houseboats out), `flat_masses` (a building inside one as tall is dropped, a tower stays),
  `gtams_heights.fix` (no height in OSM: sheds, toilets, kiosks and park pavilions get 3 to 5 m, not a canal house).
- **Quays** come by themselves: walls, railings and elms (`gtamsQuayTrees`) follow every water ring, also where it runs past the strip's box
  (`gtamsCnnWaters`; do not gate it on the box).
- **Houseboats** are never buildings. The real ones come from OSM (`building=houseboat`): after baking a strip with canals run
  `tools/bake_gtams_boats.py`, then `tools/bake_gtams_houseboats.py` (it keeps clear of bridges and boat routes); `houseboats.inc` draws them.
- **Coffeeshops** wear their name on one house only, the nearest street wall to the address (`gtamsCoffeeWall`); the Nieuwmarkt is excepted.
- **Buildings between two strips**: a strip leaves out a house none of its *own* streets passes, and its neighbour does the same at the seam.
  After every strip run `tools/find_missing_buildings.py` (list) and with `--bake` (fills unit `FILL`, `fill_data.inc`): 620 houses were
  missing this way, one whole block of the Prinsengracht among them.
- **Bridges**: only `highway` ways become decks. Railway viaducts are not modelled.
- **Bake again**: `python3 tools/rebake.py C14 C17 ...` bakes in that order and checks them side by side.
- **Parks** `bake_gtams_greens.py` (after every strip): ponds are cut out of the lawn; a park named in `FENCED` gets its iron fence, open at
  every street and path, with stone piers at the carriage gates. Big parks mix full-grown trees (`gtamsBigTree`) with the small ones.

### 6.4 Baker contract (checklist)

1. Same origin and projection (`A01.xz`). Never move the origin.
2. Cached extract in `data/gtams/<unit>_osm.json`, bbox recorded in the header and in
   `_sources.json` (`osm_bbox_swne`).
3. Seams snap to the neighbours' edges exactly. Seam streets are re-emitted clipped to this strip
   so the two halves meet with no gap and no double ribbon.
4. Never restack a footprint another unit emitted; never skip one nobody emitted.
5. Real OSM street names in the way table (street plates, chart and `probe` read them).
6. Keep every real connection. Never solve a seal by deleting the way.
7. Print counts (ways / masses / waters / bridges), skipped footprints with reasons, bridge
   clearances, and the corridor audit line `audit C-11: 0 centre samples inside a mass`.
8. Write `_sources.json`: strip, seams, `osm_way_ids` groups, skipped, notes, and the visual
   references per macro-block (street view addresses, photos).
9. Deterministic output: running the baker twice gives identical files (sort by id, fixed
   float formatting). `cmp` proves it (§11.4).
10. Write `DEV-<UNIT>.md`.

---

## 7. Hooking a unit into the engine

Since `69e1698` / `c06ff4e` every per-area loop in the engine (queries, box index, storefronts,
retail snap, street life, racks, road graph, chart, walk network, parking, title flight, dev
probes) and in the harness iterates one table: **`GTAMS_UNITS[]` in `src/gtams/query.inc`**.
Hooking a unit is therefore a handful of edits, not sixty. Do NOT write a new per-area list
anywhere: that pattern is how areas were silently left out for months (no walkers, no parked
cars on Rokin) and how the box-index offsets broke.

### 7.1 Add the registry row (`src/gtams/query.inc`, `GTAMS_UNITS[]`)

Append one row in slot order (the next free slot; C-11 is slot **10**):

```cpp
    {"C11", 10, C11_MASSES, C11_MASSES_N, C11_WAYS, C11_WAYS_N, C11_BRIDGES, C11_BRIDGES_N,
     C11_WATERS, C11_WATERS_N, true, 24.f, 1 << 30},
```

Fields: tag, slot, masses, ways, bridges, waters (`nullptr, 0` for a table the unit lacks),
`fronts` (storefront and retail passes run on its masses; false only for special shells like
C06), `shopStreetReach` (24 m default; how close a front's kerb point must be to a carriageway)
and `shopCap` (`1 << 30` = the tile default). The box index (`gtamsBuildIndex`) takes every offset
inside its push loop from this table, so there is nothing else to do there. The offset arrays
hold 16 slots; grow `GtamsBoxIndex`'s `[16]` if you ever pass that. Don't touch `GTAMS_WAY_PAD`.

### 7.2 The remaining hook edits

1. **Data include** in `src/gtams.cpp`, with the other `c*_data.inc` and before
   `#include "gtams/query.inc"` (`grep -n '#include "gtams/' src/gtams.cpp`).
2. **`MAP_*` bounds**, if the unit reaches past them. Keep them on the 40 m tile grid
   (`MAP_X0` moves in multiples of 40 so no existing tile shifts). Keep the copies in
   `tools/gtams_place.py` and the `X0..Z1` in `tools/harness/fronts_diff.py` in sync, and record
   the change in `DEV.md`.
3. **Kit include** after `kit.inc` with the other `c*_kit.inc` (the unit's own renderer:
   `gtamsC11Near/Far`, with its unit-bounds early-out at the top of **both** — the pattern every
   C-unit has and the base lacked until 2027-01-01, DEV.md §7.1a). The early-out must stay a
   plain bounds line, and a unit kit must never carry map-wide passes: the base
   `gtamsNear`/`gtamsFar` carry the city-wide shop/retail/house-front/street-life/dressing
   passes, so only its `gtamsBaseline` tables are bounds-guarded, never those calls.
4. **Tile dispatch** (`grep -n "gtamsC10Near\|gtamsC10Far" src/gtams.cpp`): the `TK_GTAMS` near
   case exists **twice** (inside `#ifdef __EMSCRIPTEN__` with a timing slot: grow `ts[]`, add
   `msC11` to `struct TileAudit`, its accumulation and the `kitMsPerGtamsTile` JSON; and in the
   `#else` branch), plus once in the far case. Add the call to all three.
5. Nothing else: queries, storefronts, roads, chart, walkers, parking, title flight and every
   harness tool pick the unit up from the registry. Run `tools/harness/run.sh` and check that the
   unit appears in the scans.

### 7.3 Things the registry does not cover

- `tools/gtams_place.py` (the Python placement mirror) parses only base, C01–C05, C08 and C09.
  It is not the engine (see §15); placement is verified with the harness.
- The base area's own renderers (`gtamsWays`, `gtamsMasses` in `kit.inc`) and each unit's kit
  draw only their own unit, by design.
- `tools/harness/diff.sh <ref>` compiles the current harness against `<ref>`, so `<ref>` must
  contain the registry (any commit from `69e1698` on).

### 7.4 Perf gates

A healthy tile assembles in under ~12 ms (`JSON.parse(window.__tileAudit)` in the browser console:
`msAssemble`, `kitMsPerGtamsTile`, `worstMs`). Never add
a full-table scan inside a per-tile or per-candidate loop (go through the box index). Never call
`W.stream(..., true)` with a radius over 55 m. Keep the unit-bounds early-out at the top of
`gtamsC11Near` / `gtamsC11Far`. Don't raise furniture caps without measuring.

---

## 8. Worked example: placing a branded shop

1. **Research** (§5.4). Example row (real, in the file):
   ```json
   {"id": "damrak-maoz-40", "brand": "Maoz", "address": "Damrak 40, 1012 LK Amsterdam",
    "sign": "Maoz", "x": -279.8, "z": -338.3, "inside": 1, "coverage": "current_slice",
    "status": 0, "street": "Damrak", "keep": true,
    "note": "OSM node 3290909258 at (-285.2,-341.0) snapped to the Oudebrugsteeg side wall; anchor moved 5.6 m to the Damrak facade (C03#208 e1)."}
   ```
   `status`: 0 operating, 1 moved/former, 2 ambiguous/deferred. `coverage`: `current_slice`,
   `around_slice`, `next_west_north`, `later_south`. `keep: true` passes the row through verbatim.
2. **Check the wall** with `anchor --at x z` (§11.3): it must print `DRAWN` and name the street
   you expect. `REJECTED span<4.2` or `NO WALL` means move the anchor onto a longer street wall.
3. **Add the row** to `data/gtams/retail_placements.json`, then regenerate:
   `python3 tools/gtams_place.py` → rewrites `src/gtams/retail.inc` and
   `data/gtams/retail_placed.json`, printing every `DEFER` with its reason.
   `python3 tools/gtams_candidates.py "<street>"` lists valid spots along a street.
4. **Give it a board.** `gtamsRetailFascia(brand)` in `src/gtams/kit.inc` looks the brand up by
   exact name in `fascias()` (`src/gtams.cpp`, `grep -n "static const std::vector<Fascia> &fascias"`).
   **A brand with no board draws nothing.** Either append a `Fascia`
   `{trade, "NAME", "SUB LINE", bg, fg, trim, font, look}` **after the last named entry** (never
   insert: indices must keep their meaning; `look` 0 framed, 1 raised letters on dark, 2 split
   colour, 3 stripes, 4 roundel, 5 plain with a rule), or add an alias line in
   `gtamsRetailFascia` (e.g. a brown café → `named("BRUIN CAFE")`, an accented name → its ASCII
   board). The first `GTAMS_GENERIC_FASCIA = 16` boards are the generic trades that random fronts
   deal; everything after is drawn only at an address.
5. **Verify**: `tools/harness/run.sh` → the id must not be listed as `undrawn`, with
   `overlapping boards: 0`, `mirrored frames: 0`, `facing into a building: 0`; then
   `tools/harness/diff.sh main` must exit 0 (a row inside the Nieuwmarkt zone needs the user's OK
   and an `ALLOW` entry, like Manneken Pis / Maoz / Henri Willig).
6. **Never trust `gtams_place.py` as proof it draws** — it has no box index, a 14 m give-up,
   skips C06/C10 and passes `keep: true` rows unchecked. The harness compiles the engine's code.

Coffeeshops are not retail rows: they come from `data/gtams/coffeeshops.json` →
`tools/bake_gtams_shops.py` → `src/gtams/shops.inc`, and a front near a real coffeeshop wears its
own name (`gtamsCoffeeFasciaAt`). They are story destinations: real name and brand look, dark
tinted windows (target look; not built yet), never dealt at random.

### 8.1 Hotels

Hotels are buildings, not boards. A hotel anchor uses `Kit::hotelDoor` (canopy, name, flagpoles,
carpet, HOTEL blade sign) and owns its frontage (`gtamsHotelOwnsWall`: no generic fronts on its
mass or the continuing facade within `GTAMS_HOTEL_FRONTAGE = 30` m).

**Every area you build gets its real major hotels** (user rule, 2026-12-30): query OSM for
`tourism=hotel` in your strip (§5.1), take every 4- and 5-star and the well-known names, and add
them. 22 hotels are in as of 2026-12-30 (the station-front four plus Krasnapolsky, de l'Europe,
The Grand, W, Swissotel, ...). To add one: append its name
and address line to `HOTEL_NAMES` / `HOTEL_SUBS` in `fascias()`, append an
`inns()` entry **in the same order** after the existing ones (`GTAMS_INN0 = 6`: NYC deals the
first six with `% 6`), add the retail row to `data/gtams/retail_placements.json` with `brand` = the board name (e.g.
`"HOTEL VICTORIA"`), `"keep": true` and the OSM position, rebake with `python3 tools/gtams_place.py`
(diff `retail.inc`: only your rows may change),
and check `retail_audit`'s `hotel entrances` count. Consider adding it to `MUST` in
`tools/harness/retail_audit.cpp`.

---

## 9. Worked example: a plaza from OSM (Beursplein)

The Beursplein pass (commit `162f7ce`) is the template for any square or small public space:

1. **Fetch** with the area query in §5.1 into `data/gtams/beursplein_osm.json`.
2. **Bake** with a small dedicated baker, `tools/bake_gtams_beursplein.py` (83 lines): outline
   from way 10503781 via `A01.xz`, cleaned, forced counter-clockwise (`A01.area(ring) < 0` →
   reverse, like `DAM_SQUARE` / `GTAMS_SQUARE`), `A01.earclip` triangulation, centroid, and one
   `vec2` table per furniture kind (`TREES`, `BENCHES`, `LAMPS`, `FOUNTAINS`, `BINS`, `BULL`).
   It writes the Overpass query into the output header so anyone can re-fetch.
3. **Output** `src/gtams/beurs_data.inc`, included in `src/gtams.cpp` before `query.inc`.
4. **Draw** in a kit function, `gtamsBeurspleinLife(x0, x1, z0, z1, fine)` in
   `src/gtams/dam_kit.inc`: early-out on the square's bbox; paving cap with `gtamsCap`; each item
   drawn only by the tile that owns it (`gtamsBeursOwned`: half-open `[x0, x1)`); items pushed off
   travel lanes with `gtamsAside`; reused engine pieces (`gtamsLampPost`, `prop(PR_TREE_*)`,
   `bench(...)`, `gtamsBinColumn`) plus small new meshes (`gtamsPleinFountain`,
   `gtamsChargingBull`, `gtamsTreeGrate`); small/solid detail only when `fine`.
5. **Hook** the call in all three dispatch sites (two near copies with `true`, far with `false`).
6. **Verify**: re-run the baker and `cmp` (§11.4), harness gates, browser check via
   `Module._wasm_teleport(7)` (`BEURSPLEIN`). A `tp()` into the middle of the square snaps to the
   Beursplein street edge (§12), which is fine for a look.

Dam Square (`dam_data.inc`, C-07a) is the hand-authored counterpart: the comment in that file
says how its ring was derived. Prefer the Beursplein route (baked, re-fetchable) for new squares.

---

## 10. Reusing assets

Prefer adapting an existing builder over new geometry. `ASSETS.md` inventories the NYC set
(vehicles, `PROPS[]`, landmarks, `park()`, people, sound). Useful pieces not listed there:
`Kit::hotelDoor`, `lobby`, `bladeSign`, `flagpole`, `fountainAt`, `bench`, `wTable` (terrace
table + chairs), the shop joinery `shopLite` / `facade()`, and in `src/gtams/kit.inc` / `dam_kit.inc`:
`gtamsLampPost`, `gtamsBollard`, `gtamsBinColumn`, `gtamsBasket`, `gtamsStreetPlate`,
`gtamsDutchSignal`, `gtamsNietjes`, `gtamsFlowerStall`, `gtamsFlagPole`, `gtamsMonument`; `gtamsBloomShow`
(bloemenmarkt.inc) for a table of flowers, bulbs or souvenirs. Places where people stop and look: `ST_BROWSE` in `Life::survey`.
Find each with `grep -n "void <name>(" src/gtams.cpp src/gtams/*.inc`. Keep NYC originals
intact behind `#if GTAMS`.

**Canal-house fronts (approved 2026-12-30).** `src/gtams/facades.inc` (API: `ASSETS.md` §10) is
the house-front library; `src/gtams/house_fronts.inc` puts it on every street- and canal-facing
wall of every unit's masses automatically, styled by district (quay, Damrak/Rokin corridor, shop
street, Jordaan, narrow streets). A new unit gets fronts for free once its registry row exists.
It skips walls with a shopfront, branded front, coffeeshop or hotel, landmarks, masses under 7 m
or over 26 m, the Nieuwmarkt base and C06. Don't draw your own house fronts on top.

**Landmarks.** A building everyone knows gets its own model instead of the generic prism: add a
row to `src/gtams/landmarks_registry.inc` (name, unit tag, a point inside the footprint, minimum
area, style) and a builder in `src/gtams/landmarks.inc` or `landmarks2.inc` (which has `lmFront`, `lmArch`, `lmGable` and `lmHip` to build with) (Royal Palace, Centraal and its sheds are
the worked examples). The claimed mass keeps its collision; the generic walls, overlay, random
shopfronts and house fronts skip it. Retire a superseded or duplicate mass with `LM_RETIRED`.

**Streets must connect.** The GPS and the career stops use the navigation graph in
`src/gtams/nav.inc`, built from every unit's way centrelines and split wherever ways cross or
meet. Your carriageways must meet the neighbours' at the seams (shared end points or within
5 m of their side), or your streets form an island the GPS cannot route into: check with
`tools/harness/nav.cpp` (part of `run.sh`, below).

---

## 11. Verification (mandatory, exact commands)

Run everything from the repo root. Paste the measured lines into the PR (§13).

### 11.1 `tools/harness/run.sh` — the native gates (~3 min)

Compiles the engine's own `query.inc` prelude and the storefront code extracted verbatim from
`kit.inc` with native clang (macOS frameworks), then runs:

- `retail_audit`: lists `undrawn` anchors and `MISSING` must-draw anchors (the four station-front
  hotels), `overlap` pairs and `INWARD` boards. Summary line, baseline at `98eb29f`:
  `retail: 120 of 147 status-0 anchors drawn (4 hotel entrances); must-draw missing: 0; overlapping boards: 0; mirrored frames: 0; facing into a building: 0`
  (baseline 2026-12-30), plus `boards past a building corner: 0` (must stay 0).
  **Exits 1** on a missing must-draw, a mirrored frame or a board facing into a building.
- `paved_water`: paving over open water (cut at the quay when drawn, `Kit::gtamsPave`) and streets whose
  middle crosses open water, i.e. a missing bridge or false water. Baseline 100 m, all lock and jetty paths
  in the base; a new strip must add none. Bridge railings: `gtamsBridgeRail` (never across another deck).
- all gates run in parallel: `tools/harness/run.sh` ~3 min, without `query_audit` under a minute
  (`run.sh retail_audit nav deadend seal ribbons paved_water`).
- dead-end and seal scans (they print, they do **not** fail the script):
  baseline `dead ends into a wall: 37`, `blocking (way, mass) pairs: 9, of which across units: 1`.
  **Your PR must not add any in its area**, and should remove the ones it touches.
- `query_audit`: 15 queries × 454,338 grid samples, indexed vs exact. **Every line must read
  `0 differ`**, else exit 1.
- builds `anchor`, `probe`, `deadend`, `seal` into `$TMPDIR/gtams_harness/`.
- `nav`: the GPS / career-stop graph. Baseline `nav car: 1939 of 2259 nodes reachable; routes ok
  237, failed 0`, `nav foot: 4217 of 4445 ...`; **routes failed must stay 0**, and a new unit
  should raise the reachable counts (its streets join the network), not add an island.
- `ribbons`: pavement and bike ribbons over another street's road (`gtamsRibbonSeg` leaves those
  runs out at draw time, and joins every bend). Baseline 2026-12-30: `3840 m ... (of 63646 m)`.
  A new unit's pavements should not raise it much; look at its top spots if it does.
- `tools/harness/holes.cpp` (build like the others): street centrelines over water with no deck.
  A new unit must add none.

### 11.2 `tools/harness/diff.sh main` — the regression gate

Extracts `main`'s `src/` with `git archive`, builds `dump` + `fronts` for `main` and your tree,
then:

- `diff.py`: per query, how many grid points changed, and how many inside the
  **pure-Nieuwmarkt zone** (grid points with no non-base mass/way/water/bridge within 30 m). Any
  change there fails, except boxes in `ALLOW_BOXES` (currently the Prinsenhofssteeg passage). Also
  lists every retail `GAINED` / `LOST` / `MOVED`.
- `fronts_diff.py`: replays the real per-tile storefront pass; fails on any front added/removed in
  the pure zone unless it is in `ALLOW` (`(kind, seed): "reason"`) or a fixed collision, and fails
  on any `board collisions` on your branch.
- prints `main frames:` / `branch frames:` (fronts, mirrored, facing-into-a-building, collisions).

A user-approved change in the zone goes into `ALLOW` / `ALLOW_BOXES` **in the same PR**, with the
reason and the date of the approval. Never add an entry without the user's OK.

### 11.3 Point tools (after `run.sh`; `H=$TMPDIR/gtams_harness`)

```sh
$H/anchor --at -279.8 -338.3     # which wall an anchor here would win and the street its kerb point faces:
                                 #   (-279.8,-338.3) -> C03#209 e1 mid(-281.0,-339.2) kerb(-279.3,-337.9)
                                 #   faces 'Oudebrugsteeg' 5.3m dist 1.5 span 4.9 DRAWN
                                 #   (else "REJECTED span<4.2" or "NO WALL")
$H/anchor maoz                   # every candidate wall for matching retail ids/brands and the
                                 #   first gate that rejects each (edge<3m, out inside a mass,
                                 #   out in water, corridor<6.2, OK-but-span<4.2, OK)
$H/probe -494.5 -175.4 -480 -160 # nearest street name/kind/width/dist, streetDist, corridor,
                                 #   inside a mass, in water — several points per call
$H/deadend -560 -380 -230 -82    # dead-end scan limited to a bbox x0 x1 z0 z1
$H/seal                          # every (way, mass) pair where a way centreline is inside a mass
```

Read the `faces` name critically: it is the nearest qualifying way to the kerb point. Maoz above
is a corner shop (Damrak 40 at the Oudebrugsteeg corner), so the steeg wins; for a mid-block
address the name must be the address's street, or the anchor is on the wrong wall.

Use `probe` to prove a "gap" or a "wall across a street" before and after your change, e.g.
`$H/probe -494.5 -170` → `street 'Gravenstraat' kind 2 width 3.4 dist 0.3 ... inside 0 water 0`.

### 11.3b Visual self-check: `tools/shots/shot.mjs` (do this for everything you build)

Look at your work before you open the PR, and paste one or two shots into it. The tool keeps the
game booted in a headless Chrome and saves scenery-only shots (no HUD, people or traffic) in
about a second each:

```sh
./build.sh wasm                                   # your tree's bundle into web/
python3 -m http.server 8790 -d web &              # serve it (the maintainer's 8777 serves main)
node tools/shots/shot.mjs --url http://127.0.0.1:8790/index.html /tmp/me -700,-100,0 --width 320
node tools/shots/shot.mjs /tmp/wall cam:-372,3,64,-369,7,58 --width 240   # eye x,y,z -> target x,y,z
node tools/shots/shot.mjs stop                    # always stop it (and your http.server) when done
```

- Views are `x,z,yaw[,hour]` (yaw: 0 east, 1.5708 south, 3.1416 west, -1.5708 north) or
  `cam:ex,ey,ez,tx,ty,tz[,hour[,fov]]`. For a facade, stand ~7 m out from the wall middle.
- Keep them small (`--width 200`–`320`). `--showcase` shows the facade library rows.
- Check: no holes or slices, fronts on the right side of the wall, signs readable, nothing in the
  middle of a street, your strip's edges meet the neighbours'.

### 11.4 `cmp` — prove the baker reproduces before you change it

```sh
mkdir -p /tmp/before && cp src/gtams/c10_data.inc data/gtams/c10_sources.json /tmp/before/
python3 tools/bake_gtams_c10.py
cmp /tmp/before/c10_data.inc src/gtams/c10_data.inc && cmp /tmp/before/c10_sources.json data/gtams/c10_sources.json && echo REPRODUCES
```

If an unchanged baker does not reproduce its committed output, **stop**: someone hand-edited the
data or the cache changed. Find out which before changing anything (`git log -p` on the file).
Checked on 2026-12-29: `bake_gtams_c10.py`, `bake_gtams_beursplein.py` and `gtams_place.py`
reproduce byte for byte. After your change, the diff of the generated file must be exactly what
you intended (`git diff --stat`, then read it).

### 11.5 Compile checks

```sh
em++ -std=c++17 -fsyntax-only src/gtams.cpp     # fast; must add no new errors or warnings
./build.sh wasm                                 # full bundle; maintainer's job, see §13
```

`./build.sh wasm` writes `web/gtams.<hash>.js` + `web/gtams.<hash>.wasm` and `web/version.json`
(`{"build", "commit", "built", "js", "wasm"}`). Cache busting is automatic: no `?v=` edits, no
`sw.js` bump. Never run `./build.sh macos` during development.

---

## 12. Browser test protocol

- Test server: **`http://moysas-mac-studio:8777/index.html`** — never `127.0.0.1` in anything you
  hand to the user. It serves the maintainer's checkout `web/`. Check what it serves first:
  `curl -s http://moysas-mac-studio:8777/version.json` → `build` hash, `commit`, `built` (UTC).
  The loading ticket also shows the build time.
- To test your own branch on this machine, build in your worktree and serve it on another port:
  `python3 web/serve.py 8778` (binds every interface, prints the `moysas-mac-studio` URL). Do not
  commit the bundle you built (§13).
- Console helper (paste first; developer-only, no key bindings, never shown in game):

```js
const P = Module._malloc(64);
const F = (n) => Array.from(Module.HEAPF32.subarray(P >> 2, (P >> 2) + n));
pose  = () => { Module._wasm_dev_pose(P); const [x, z, y] = F(3); return `x=${x.toFixed(1)} z=${z.toFixed(1)} yaw=${y.toFixed(2)}`; };
scene = () => { Module._wasm_dev_scene(P); return F(10).map(v => v.toFixed(1)).join(' '); };
tp    = (x, z, y) => { Module._wasm_dev_tp(x, z, y); setTimeout(() => console.log(pose(), '|', scene()), 1500); };
```

- `tp(x, z, yaw)` leaves the title screen and warps. The target is **snapped to the nearest
  carriageway or ≥ 3.2 m pedestrian street within 40 m** (`gtamsSnapToStreet`), then to dry
  pavement. A warp beside a wall can land on the street behind it: pick a point on the street in
  front of what you want to see (`probe` shows the street at that point) and face it with
  `yaw = atan2(targetZ - z, targetX - x)`.
- `pose()` → x, z, yaw. `scene()` → `[0]` corridor width, `[1]` distance to nearest mass,
  `[2]` distance to nearest way, `[3]` retail anchors within 30 m, `[4]` drawn fronts tally,
  `[5]` nearest way kind, `[6]` raw vs `[7]` box-indexed carriageway distance (must agree),
  `[8]` index ready, `[9]` way box count.
- Other dev exports: `Module._wasm_dev_hour(13)` (freeze daylight), `Module._wasm_teleport(i)`
  (0 Nieuwmarkt, 1 De Waag, 2 Geldersekade, 3 Kloveniersburgwal, 4 Prins Hendrikkade,
  5 Warmoesstraat, 6 Damstraat, 7 Beursplein, 8 Stromarkt, 9 Wide water),
  `_wasm_road_counts()` (`oneWay*1000 + twoWay`), `_wasm_toggle_audit()` (magenta/cyan street
  overlay), `_wasm_fascia_probe(k)`, `_wasm_retail_counts()`, `_wasm_weather()`,
  `JSON.parse(window.__tileAudit)` (tile assemble ms per unit, worst tile).
- Hidden shortcut: map (M) → drop a pin → **T** warps there.

Checklist for every PR touching the map:

- walk the seam streets: no gaps, no overlapping walls, no double buildings, ribbons meet;
- walk the stegen and passages in your area end to end; no dead end, no thin wall between two
  streets, the direction line never points through a wall;
- drive the main street: parking rows, one-way signs, traffic not jammed;
- open the map (M): new streets present with correct names, Amsterdam plan;
- storefronts read the right way round, sit on the street facade, never on a party wall or a back
  alley, no flicker (overlap);
- compare against your reference photos: facade line continuous where the real one is,
  open where the real street is.

---

## 13. Git and PR workflow

Remote: GitHub `tessika/gtams-wasm`; `gh` is installed. Never commit to `main`, never
`git push origin main`, never force-push a branch with an open PR. Before starting, check
`git status`, `git branch -a` and the board in `DEV.md`: a half-finished branch may already exist.

### 13.1 Branches

| Work | Branch | Contents |
| --- | --- | --- |
| New strip bake | `city/<unit>-<name>` (e.g. `city/c11-jordaan-west`) | only the unit's own new files: baker, `_osm.json`, `_sources.json`, `_data.inc`, `_kit.inc`, `DEV-<UNIT>.md` |
| Hooking a unit | `hook/<unit>-<name>` | §7 edits to shared files; **one hook PR open at a time** (they touch the same loops) |
| Detail pass | `dress/<area-or-topic>` (e.g. `dress/dam-square-facades`) | retail rows, fascias, plazas, kits |
| Defect fix | `fix/<topic>` | one defect, root cause in the PR |

A small unit may combine bake + hook in one `city/` PR if no other hook PR is open; say so.

### 13.2 Commits

- One commit per action, with a message that says what changed and why
  (e.g. `C-11: bake Jordaan west strip — 212 ways, 340 masses, audit 0`,
  `C-11: box-index slot 10 and query loops`, `Café Belgique: retail row and fascia alias`).
- **No AI/Claude attribution**: no `Co-Authored-By` trailer, no "Generated with" line, in commits
  or PR bodies.
- **Do not commit the WASM bundle** (`web/gtams.*.js`, `web/gtams.*.wasm`, `web/version.json`).
  The maintainer rebuilds after merging and commits the bundle as its own commit
  (`Rebuilt WASM bundle: <what>`), then hands the user a test checkpoint.
- Generated `.inc` / `.json` outputs **are** committed, regenerated by the tool, never hand-edited.

### 13.3 PR description (required sections)

```
## What changed
<area, unit, files; what the player will see>

## Sources
<OSM way/node ids, Overpass query or cache, street-view addresses / photos used>

## Harness (measured on this branch)
run.sh:     retail: ... ; dead ends into a wall: N (was M) ; seal pairs: N (was M) ; query_audit all 0 differ
diff.sh main: <pure-Nieuwmarkt lines, retail gained/lost/moved, frames line> -> exit 0
cmp:        <baker> reproduces before change: yes
em++ -fsyntax-only: clean

## Test spots
tp(-494.5, -170.0, -1.57)   // Gravenstraat, looking at Café Belgique (Gravenstraat 2)
...

## Not done / open
<what still looks wrong, what you could not verify, questions for the user>
```

The maintainer reviews, rebuilds, gets the user's browser OK and merges. Defects found in review
come back as fix commits on the same branch (re-bake; never patch generated data).

---

## 14. Acceptance criteria (hard gates for a PR)

1. Geometry verified against OSM **and** a map / street view; sources recorded.
2. `corridor.audit` prints 0 for a new bake; `run.sh` shows no new dead ends or seal pairs in
   the area.
3. Seams snap exactly; no gaps, overlaps or stacked duplicates; ownership from `_sources.json`.
4. `tools/harness/run.sh` exits 0: every query `0 differ`; must-draw missing 0; mirrored 0;
   facing into a building 0; overlapping boards 0.
5. `tools/harness/diff.sh main` exits 0; any pure-Nieuwmarkt change is user-approved and
   allow-listed with a reason.
6. `cmp` reproduction shown for every baker changed.
7. `em++ -std=c++17 -fsyntax-only src/gtams.cpp` clean; `#define GTAMS 1` stays on.
8. Tile assemble stays under ~12 ms (`window.__tileAudit`) — maintainer measures after build.
9. Browser pass (§12) done by the user on the maintainer's build; open defects recorded in the PR
   and `DEV-<UNIT>.md` / `DEV.md`.

---

## 15. Do / Don't

- **Don't write a hand-enumerated per-area list** (`scan(C01_...); scan(C02_...); ...`). Loop over
  `GTAMS_UNITS`. Hand lists silently stopped growing: C08–C10 had no walkers or parked cars, C10
  was missing from the cycle-path check and ran its street life twice.

### Do

- **Do** look at the real place (OSM, map, street view) before claiming a gap or a fix — the
  "gap" may be a real street that must stay open, or a building nobody emitted.
- **Do** use `corridor`, `passages`, `frontage` and `merge_parallel_decks` in every baker — each
  one fixes a defect we shipped.
- **Do** read ownership from `<unit>_sources.json` (`osm_way_ids`) — what a unit emitted is its
  claim, nothing else.
- **Do** keep real connections: clip the footprint, drop it only when it is mostly corridor —
  the user rejected "skip shops to avoid seals" and rejects dead ends.
- **Do** `cmp` an unchanged re-bake before editing a baker — it proves the committed data still
  comes from the baker.
- **Do** find the rejecting gate with `anchor` / `probe` before touching engine code — the fix
  is usually in the data.
- **Do** build storefront frames with `Kit::gtamsFrontRight(inward)` — it is right-handed for
  any footprint winding.
- **Do** put anchors in front of the real street facade, on a wall ≥ 4.2 m — the engine takes
  the nearest edge that passes the corridor gate and only then checks span.
- **Do** append fascias and inns at the end — indices (coffee base, hotel base, `% 6` inns) must
  keep their meaning.
- **Do** keep every unit kit's bounds early-out at the top of `Near` and `Far` (DEV.md §7.1a);
  the base's `gtamsBaseline` has one now, the map-wide passes it carries must stay unbounded.
- **Do** route a per-point query through a cell grid (`gcMass`, `gcWater`, `gcBridge`, `gcStreet`,
  `gcWay2`, `gtamsTravelCell`) or the box index — never a scan of `GTAMS_UNITS` per point.
  Prove it equal (indexed vs exact) before sharing: `query_audit`, or a targeted probe over
  furniture candidates and way-jittered points.
- **Do** put an O(1) box pre-test first in every per-tile loop over baked tables — the entry's
  `gi.way[gi.wOff[slot]+i]` box for ways, a precomputed box per entry for big reference tables
  (`gGreenBox` for greens) — before any polygon-vs-tile or segment test. Every table entry is
  paid by every near tile and by all ~20,500 far tiles.
- **Do** measure a new tile pass with `window.__tileAudit`: near `baseTab`/`baseCity` split and
  `far{...}` per tile. Healthy after the 2027-01-01 pass: near assemble ~5.3–6 ms (worst ~12),
  far `msAvg` ~1.7–2.1 ms/tile, march ~20.5k tiles over a few minutes.
- **Do** reuse tile-build buffers (`Kit::clear()` keeps capacity across far tiles; `cook()`
  scratch is `thread_local`) instead of building fresh vectors per tile.
- **Do** keep commits separate per action and paste measured harness output in the PR.

### Don't

- **Don't hoist box-index offsets out of the push loop** — every offset stayed 0 and all units
  were tested against Nieuwmarkt's boxes; fronts vanished silently.
- **Don't widen a global gate** (reach, corridor give-up, `GTAMS_WAY_PAD`) to fix one area — it
  treats a symptom and re-shapes every street, Nieuwmarkt included (`be16f8b`). Scope the
  exception instead: an area predicate checked per wall (`gtamsFacesPlein4045` for the Plein '40-'45
  ring, 2027-01-02), so the rest of the map keeps its gates exactly as they were.
- **Don't trust `tools/gtams_place.py` as the engine** — it skips C06/C10, has a 14 m give-up,
  no box index, and passes `keep: true` rows unchecked; "placed" is not "drawn".
- **Don't anchor on a party wall or a short edge** — the front never draws, or draws inside the
  block.
- **Don't mix `&&` and `||`** in per-unit scan chains (`gtamsCamOpen`) — a clear scan in one
  unit overrode a wall in another.
- **Don't draw hotels as shop boards** — a hotel is the whole building: `hotelDoor`, `inns()`
  from `GTAMS_INN0`, and it owns its frontage.
- **Don't build a `facade()` frame from an edge tangent** — on clockwise footprints (about half
  the C-units) it mirrors the board; 69 boards came out backwards.
- **Don't write world-space landmark geometry through a `facade()` mesh** — `MB::vert` transforms
  every input by the mesh frame, so map-coord primitives (`lmRoof`, caps fed map coords, ridge
  spires) written through a facade frame get transformed twice and land somewhere else entirely:
  the Concertgebouw hall roof did exactly that onto Damrak (the 2027-01-02 P1 floating sheet).
  World metres belong to an identity `mb()`; only facade-local coords (`gfRect`/`gfBand` inside a
  facade) belong to the facade mesh.
- **Don't hand-edit generated `*_data.inc` or `retail.inc`** — the next re-bake silently undoes
  it (`48a8aca`, `ac90e8b` undone by `910fe47`).
- **Don't bake one crossing as parallel lane decks** — overlapping arches make false floors and
  rails through the middle of the bridge.
- **Don't infer ownership from another unit's OSM cache** — extracts are larger than what a unit
  emits; that left two holes in the Damrak facade and 93 buildings undrawn.
- **Don't measure frontage from the centroid** — deep buildings with a street facade get dropped
  (Rokin east side).
- **Don't drop building passages as "indoor"** — the building on top becomes a wall and both
  streets dead-end.
- **Don't let boards overlap** — two boards on one wall plane z-fight (flicker); the layout pass
  and `fronts_diff.py` enforce 0 collisions.
- **Don't let random fronts deal named brands** — random fronts use the first
  `GTAMS_GENERIC_FASCIA` generic trades only; brands, coffeeshops and hotels draw only at their
  address.
- **Don't touch the Nieuwmarkt reference zone without the user's OK** — the user calls it
  perfect; `diff.sh` fails on any change there.
- **Don't deal coffeeshops at random or give them a generic look** — they are story
  destinations: real name and brand look, dark tinted windows.
- **Don't delete a way, or turn collision off, to fix a seal** — the player must see and walk
  the real open alley.
- **Don't add full-table scans in per-tile/per-candidate loops, or blocking streams over 55 m**
  — that is what cost 25 ms/tile and 700–1700 ms freezes.
- **Don't loop `GTAMS_UNITS` × ways/masses without a per-entry box pre-test** in a per-tile
  pass — the lamp infill and park scatter did `gtamsHitsTile` over every way of every unit per
  tile (fixed 2027-01-01). Same for polygon-vs-tile tests over a big reference table with no
  precomputed bbox (341 greens were tested per tile). `tools/audit_tile_scans.py` flags both.
- **Don't build a feature into a tile mesh without testing the tile first** (owner box or
  midpoint in `[x0,x1)×[z0,z1)`) — a pass with no tile test draws the same faces into every
  tile in the city (`gtamsSabFronts` stacked 64 faces per tile, +23k verts, 20 ms a tile, and
  the "gulp" on fast rides). Cheap rejects (band, bbox) come before any scan (`sideOf`,
  `atStreet`). `tools/audit_tile_scans.py` catches this shape too.
- **Don't scan every unit's ways per point in a query function** — `gtamsWayWidthAt` /
  `gtamsNarrowNear` did and were the hottest function in the profile until `gcWay2`.
- **Don't add a new way kind or queried table without extending the cell grids** — `gcWay2` is
  kind 2 only; a new kind scanned per point falls back to the full unit scan.
- **Don't put a map-wide pass inside the base bounds early-out** (or inside a C-unit kit) —
  the base `gtamsNear`/`gtamsFar` carry the city-wide storefront and street passes; only
  `gtamsBaseline` (ways/waters/bridges/masses) is bounded.
- **Don't run the whole-map `query_audit` unbounded on the dev box** — it is multi-hour at the
  grown map; `QA_STEP=16` with a `timeout`, a targeted probe, or let CI run it on the PR.
- **Don't commit the WASM bundle, bump `?v=`, or edit `sw.js` for caching** — `build.sh` names
  artifacts by hash and the maintainer rebuilds.
- **Don't edit another unit's generated data or kit, or move the origin** — units would no
  longer meet at their seams.
- **Don't re-task a dead strip blind** — check `git branch -a` and `git status` first (C-04 was
  lost twice to provider errors).
- **Don't put AI attribution in commits or PRs.**

---

## 16. Open questions and known inconsistencies (2026-12-29)

- C-10's own corridor audit prints `audit C-10: 1 centre samples inside a mass` (not 0). Logged,
  not yet investigated.
- `src/gtams.cpp` sidewalk/bike/quay-parking/title-flight loops miss some units (§7.3).
- Water box index: the ternary chain maps slot 5 (C06, no water) to C10's waters, so C10 water is
  tested twice. Harmless; fix when the chain is next edited. Also, null water polygons are skipped
  when pushing boxes but indexed by position when querying; it only stays aligned while null
  entries are trailing or absent.
- The `tp` target finder used during the Damrak work (`tp.cpp`) and several other probes
  (`line`, `xsec`, `edges`, ...) live only in `$TMPDIR/gtams_harness/`; they are not in
  `tools/harness/`. Ask the maintainer before relying on them.
- `build.sh`'s comment still says the loader cache-busts with `?v=<id>`; the loader does append
  `?v=` itself from `version.json`, so no manual step is involved.
- Coffeeshop "dark tinted windows" is the required look but not implemented as a distinct front
  yet (roadmap item 9).
