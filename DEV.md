# GTAms development

Handover for the next agent. Read this file before editing. GTAms is the working title of the Amsterdam fork of Gridlock. The subtitle is Amsterdam Lifestyle Sim. The engine still lives mainly in `src/gtams.cpp`. The world is no longer Manhattan. The current pass is a playable city-feeling skeleton: closed exterior walls, streets, bike paths, canals, and raised bridges. Unique super-detail waits until that baseline can be walked and driven.

Other agents can take an open task from the board and build a different area in parallel, as long as they use the same methodology, the same coordinate origin, and the same quality bar.

## Hard rules for every agent (read before touching the map)

1. Nieuwmarkt and its canals are the reference area and must not change unless the user asks.
   `tools/harness/diff.sh main` enforces this; it must exit 0.
2. Find the root cause before changing anything. Never widen a global gate (reach, corridor,
   pad) to make one area work. Prove which gate rejects a thing (`anchor`, `probe`) and fix the
   data when the data is wrong.
3. Hooking a unit: follow MAP_EXTEND.md §6 to the letter, especially the box-index slot rules
   (step 5). `tools/harness/run.sh` must show `0 differ` for every query.
4. Storefront and hotel frames come from the street normal via `Kit::gtamsFrontRight`. The
   harness's `mirrored frames` must be 0.
5. Hotels use the hotel entrance and own their frontage. Coffeeshops are story destinations:
   real brand look, dark tinted windows.
6. Separate commits per action. Rebuild WASM after each major commit and let the user test.
7. Reuse the NYC engine assets where they fit (ASSETS.md, plus unlisted ones in `gtams.cpp`)
   before building new ones.

## What the next agent should do first

The city is playable enough to review, and several gameplay defects are still open. Do these in order unless the user redirects:

1. **Keep real routes open.** Many stegen, sidewalks, and some bike paths are covered by building masses. The map and the direction line still send the player there, and the player gets stuck. See **Open defect: sealed routes**.
2. **Finish the canal-street and furniture review** on the current WASM build `v=44`. Parking and furniture clearance are in source and in that build. The browser pass did not yet walk and drive Geldersekade, Kloveniersburgwal, and a red bike path end to end.
3. **Verify death during a roadie run.** A wipe must respawn near the fall and keep the map marker and directions. The wide-water poison path did not kill during the last test.
4. **Hook C-02 only after review of the baked files.** `src/gtams/c02_data.inc` and `src/gtams/c02_kit.inc` exist and are not included. Do not expand `MAP_*` until C-02 queries, roads, chart, walk net, shops, traffic, title camera, and furniture walks also see `C02_*`.
5. Keep growing the city one contiguous part at a time. Next growth after C-02 is reviewed: west of `x = -470` along the Dam east wall, then the north column toward Centraal, still short of Centraal until that part is baked. Dam Square gets filled with life (people, bikes, stands) in its plaza pass — see the landmark correction above.
6. **Current user focus (2026-12-27): central station, Dam Square, Damrak, and keep extending the city.** A C-03 agent is hooked into the loop: it hooks C-02, bakes the Damrak north strip up to Centraal (station, Open Havenfront, stationsplein), adds flagship landmarks and shops, rebuilds WASM, and bumps cache. On each completion the next contiguous strip is scheduled automatically toward the full Singelgracht ring (Jordaan west, canal belt south, Museum Quarter, De Pijp, Oost, Nieuw-West).

Do not stop for a status recap. Stop only when the user must answer a question or a browser test needs them.

## Locked decisions

- Working title: **GTAms**. Subtitle: **Amsterdam Lifestyle Sim**. Do not put GRIDLOCK back on the player-facing title, boot screen, or PWA.
- Logo: the Amsterdam XXX, three vertical red saltires, appears wherever the game shows a mark — title, boot screen, shirt, and app icons.
- File and path names stay simple lowercase `gtams`. The engine source is `src/gtams.cpp`. The browser bundle is `web/gtams.js` and `web/gtams.wasm`.
- City: Amsterdam. English UI, story, and HUD. Dutch only on in-world assets such as street plates and shop signs.
- Period: modern.
- Looks and styling are the main investment. The starter pass needs the city feeling, not a 1:1 replica. Later chosen landmarks get measured super-detail. Recreate Amsterdam to a plausible degree: real street names, real connections, real shop locations.
- Exterior walls and façades come first. Most buildings are solid shells with no interior. Only later special buildings get an inside.
- The city must stay playable. Do not extrude a footprint that fills a square, seals a street, seals a steeg, or creates a space the player cannot reach.
- Real connections stay. If Amsterdam has a walkable steeg, hof, or passage between buildings, keep that route open. Do not replace a real through-route with a dead end. Do not invent a courtyard as a required route.
- Start in the Oud Centrum, including the Nieuwmarkt. Grow by real Amsterdam splits: canal belt, Jordaan, Oud-West, Museum Quarter, De Pijp, then Oost and Nieuw-West if the core holds.
- **Full footprint target (decided 2026-12-27):** the complete Amsterdam ring inside the Singelgracht / Sinselgracht bounds, all districts within it. Grow it one contiguous strip at a time, one subagent at a time, each strip reviewed before the next. This is a standing task: re-task a subagent to extend the city until the whole ring is baked and hooked.
- Slice 1 is Binnenstad plus Nieuwmarkt / Lastage.
- Story starts as a roadie hired to pick up refill packs and deliver them to coffeeshops without getting caught. Later chapters extend that run across the city. Story data stays in `src/gtams/story_data.inc` and `src/gtams/story.inc`.
- Cars and bikes should match real Amsterdam. Tram rides and boats wait until the core systems work.
- Music stays procedural until the streamed-radio path is built. Later, stations will play files fetched from a GitHub-hosted radio repository. Do not add local music asset folders to this game repo for that.
- Compile target for development: the browser WASM build only. A native macOS binary is built only when a GitHub release is published. The WASM build is what goes to GitHub Pages.
- The browser build must stay light. City data that grows with the map should load on demand, and the radar and city map must draw the Amsterdam skeleton rather than the old Manhattan plan. Dynamic city-data loading is not built yet.
- The title flight looks at a random built street each load, so the city can be reviewed while work continues. The camera path stays on the carriageway and keeps clear of building walls and De Waag.
- Streets stay lively with the original props: lamps, trees, planters, benches, bins, and the recycled shop windows on street-facing ground floors.
- Canal bridges are brick welfbruggen: an open arch over the water, published clearance at the crown, stone coping, and dark green iron railings. The deck meets the quay at both ends. Street ribbons follow the deck. Trees, lamps, and signals stay off the span.
- Street furniture follows the Amsterdam look. Underground container columns use the municipal register, with grey, yellow, blue, and green bands for rest, glass, paper, and organic waste. Lamps, signals, baskets, and racks use OpenStreetMap positions. Quays get Amsterdammertjes. Bike racks are dark fietsnietjes. Trees and furniture stay off bridge decks.
- Parked bicycles are real rideable vehicles. They stand at racks, or side-on against a façade, clear of doorways. Do not pack every metre of pavement. About one in five is locked; a second try breaks the lock. Most bikes should be omafiets, herenfiets, or city bikes. Fatbikes are a visible minority. BMX bikes stay rare.
- Canal walls are brick with a stone coping and a dark green rail, visible from the street and from the water. The street edge follows the canal polygon. The rail stops a walk from dropping in; a jump can still enter the water. Ladders sit in the water against the quay so a swimmer can climb out. People walk only on dry pavement and never on the canal.
- Quiet quay and side streets share one brick carriageway, with klinker sidewalks and bikes against the façades. The Nieuwmarkt fietsroute (Geldersekade, Sint Antoniesbreestraat, Nieuwmarkt) keeps that shared carriageway and adds a contraflow red lane. Jodenbreestraat, Prins Hendrikkade, Valkenburgerstraat, and Mr. Visserplein keep asphalt and a red cycle lane on both sides, with no kerb parking.
- Quiet canal streets park cars parallel on the quay side only, tight to that kerb, and leave the building side as a clear driving and walking lane. Narrow quays take compact cars and scooters. Traffic on those streets uses the open lane. See `src/gtams/query.inc` (`gtamsCanalSide`, `gtamsKerbPark`, `gtamsOpenLane`) and the parked-car loop in `src/gtams.cpp`.
- Roads and bike paths stay free of fixed objects: lamps, trees, bins, racks, signals, plates, and bollards stand on the side. Loose clutter such as garbage bags may sit about. `gtamsAside` in `src/gtams/query.inc` pushes a fixed object off a carriageway or bike path. Parked cars stay on the quay kerb; they are not furniture.
- People walk the sidewalk ribbons, and traffic uses the same lane logic as the original city, with street ends snapped onto shared junctions.
- Canals must be swimmable. Small canals, local span up to 38 m and quay rise under 3 m, are always climbable: jump against the wall to haul out, and ladders stay on those banks. Wide or tall water that cannot be climbed poisons the swimmer and respawns them on dry pavement near the fall. Houseboats wait until the larger canals.
- A wipe during a roadie run does not clear the map or the directions. The player stands up near where they fell, and the current drop stays marked. Getting caught still ends the run.
- While driving a bike, motorcycle, or car, Space is the brake. Hop, wall ride, motorcycle slide, and car handbrake sit on Alt, beside the spacebar. Space stays jump, ollie, and climb out when the player is not driving.
- While any vehicle is reversing, left and right swap so the tail follows the key. Forward steering stays as it is.
- Mouse look is hold-to-look: hold the right mouse button. The cursor stays free, and the top bar stays visible and clickable. Left click does not capture the mouse.
- The title camera path stays on the carriageway and clear of building walls.
- Coffeeshops are key on the map, in shop detail, and in the story. Named coffeeshop fascias are not painted yet.

## Current live map

Waag origin, unchanged:

- latitude `52.37273788629033`
- longitude `4.900350012096773`

```
MAP_X0 = -470, MAP_X1 = 320, MAP_Z0 = -800, MAP_Z1 = 360
```

These bounds are in `src/gtams.cpp` (extended for C-02 west and C-03 north; the C-03 strip
occupies `x [-380, 60]`, `z [-780, -230]`). Spawn is `{0, 0, 28}`, yaw `-π/2`, looking north
at the Waag. Engine yaw `0` faces east (`+x`); north is `-z`. Canal bed is `-3.2`. Water
surface is `WATER_Y = -2.2`. Street ground is `y = 0`.

What is actually drawn and queried today:

| Piece | File | State |
| --- | --- | --- |
| A-01 Waag, square, two canals | `src/gtams/a01_data.inc` | Live |
| Nieuwmarkt baseline | `src/gtams/base_data.inc` | Live. Bounds `-320..320`, `-340..360`. 820 ways, 63 waters, 41 bridges, 1485 masses |
| C-01 west strip | `src/gtams/c01_data.inc`, `src/gtams/c01_kit.inc` | Live. `MAP_X0` is `-400`. 24 ways, 54 masses, 0 new waters, 0 new bridges |
| C-02 Damrak / Damstraat mouth | `src/gtams/c02_data.inc`, `src/gtams/c02_kit.inc` | Baked, **not included**. 35 ways, 57 masses. Bounds `x -470..-380`, `z -230..180`. Log: `DEV-C02.md` |
| C-03 Damrak north / Centraal | `src/gtams/c03_data.inc`, `src/gtams/c03_kit.inc` | Baked and hooked. 312 ways, 262 masses, 10 waters, 27 bridges. Bounds `x -380..60`, `z -780..-230`. Centraal shell at 40 m. Audit clean. Log: `DEV-C03.md` |
| Street furniture tables | `src/gtams/street_data.inc` | Live. OSM lamps, signals, racks, baskets, plates, and municipal bins |
| Coffeeshops | `src/gtams/shops.inc`, `data/gtams/coffeeshops.json` | Live map labels. Named fascias not painted |
| Retail fronts | `src/gtams/retail.inc`, `data/gtams/retail.json` | Live paint when a mass is within 18 m |
| A-02 / A-03 unique façades | `src/gtams/a02_*`, `src/gtams/a03_*` | Data is included. Unique meshes stay off while the skeleton owns the walls |
| A-04 YA58 | `src/gtams/a04_*` | Files exist. Not included |

Current playable URL after the last rebuild: `http://127.0.0.1:8765/index.html?v=47`. Port 8080 is Open WebUI. Serve with `python3 web/serve.py 8765`. The service worker is cache-first. After every WASM rebuild, bump `v=` in `web/index.html` and `CACHE_NAME` plus the asset list in `web/sw.js`, then unregister the worker or hard-reload.

`wasm_teleport` spots:

| Spot | Place | Point |
| --- | --- | --- |
| 0 | NIEUWMARKT | spawn |
| 1 | DE WAAG | `{0, 0, 18}` |
| 2 | GELDERSEKADE | `{18, 0, -42}` |
| 3 | KLOVENIERSBURGWAL | `{-25, 0, 70}` |
| 4 | PRINS HENDRIKKADE | `{215, 0, -288}` |
| 5 | WARMOESSTRAAT | `{-168, 0, -269}` |
| 6 | DAMSTRAAT | `{-368, 0, 64}` |
| 7 | BEURSPLEIN | `{-370, 0, -150}` |
| 8 | WIDE WATER | `{282, WATER_Y, -54}` — temporary death-test spot. Remove it after the poison test. |

Landmarks for later growth, same origin: Dam ≈ `x=-529`, `z=-38`. Centraal ≈ `x=-5`, `z=-680`. Damrak mid ≈ `x=-330`, `z=-316`. Dam Square OSM way `94756489` occupies about `x[-655.5, -398.9]`, `z[-123.1, 37.5]`. **Correction (user, 2026-12-28):** the earlier "do not fill Dam Square" note was agent-written, never a user decision. The square must be **filled with life** — people, bikes, hotdog stands, market clutter — per the user. Landmark shells (Royal Palace, Nieuwe Kerk) may stand on its edges; no random building blocks on the plaza floor.

Secret dev shortcut — **go to pin**: open the map (M), drop a pin (click / ENTER), then press **T**. The player warps to the pin (`fastTravelTo`, shared with `wasm_teleport`) and the map closes immediately, dropping into the street however the map was opened. Because a dropped pin can land inside a building mass or a canal, `fastTravelTo` first snaps the point to the nearest dry pavement with `Player::dryNear` (spirals outward up to ~28 m, skipping masses and water) before streaming the world. `T` is otherwise only bound during play (slow-mo) and cutscenes, so the map screen is free. Not advertised on the map's key strip.

## Open defect: sealed routes

The user reported unexpected dead ends. Real Amsterdam has tiny walk-only connections between buildings. The game currently seals many of those, and the map plus the direction line still point the player into them.

Cause already measured on the live `GTAMS_*` plus `C01_*` data:

- The bakers skip a footprint only when a highway centreline **segment midpoint** falls inside it. `tools/bake_gtams_base.py`, `bake_gtams_c01.py`, and `bake_gtams_c02.py` all use that midpoint test.
- That test misses a mass that covers most of a steeg, a sidewalk, or a bike path while leaving the midpoint free.
- Sidewalks are generated at a fixed offset from the road. Many of those ribbons run through façades.
- `WalkNet::build` follows sidewalk ribbons (`kind == 2`) and drops any segment whose ends or midpoint fail `gtamsWalkDry`. `gtamsWalkDry` returns false inside a mass. A sidewalk buried in a building therefore disappears from the walk net and can leave a dead end.
- The HUD route uses `gMap.route`, which follows carriageways only. It does not prove that a steeg or sidewalk is walkable. The marker can still point at a shop whose approach is sealed.
- Player collision radius is about `0.34 m`. A real steeg needs a clear walk of at least that, and preferably about `0.7 m` each side of the centreline.

Audit counts on the live map, sampling way centres about every metre:

- 67 sidewalk ribbons have centre samples inside a mass
- 3 bike ribbons have centre samples inside a mass. Geldersekade’s red lane is the worst: one ribbon had 133 of 257 samples inside masses
- 7 steeg / footway ribbons have centre samples inside a mass
- 36 masses cover at least one road, bike, or steeg centre sample
- 2 carriageways have a corridor sample inside a mass

Named sidewalks with samples inside masses include Oudezijds Achterburgwal, Warmoesstraat, Krom Boomssloot, Recht Boomssloot, Geldersekade, Oudeschans, Bloedstraat, and Monnikenstraat. Footways include Servetsteeg, Kamelengang, and unnamed `2.3 m` / `3.4 m` ribbons.

Required fix, in this order:

1. Add a guard that treats every public way as a corridor, not a midpoint: carriageway, bike path, sidewalk, footway, path, steps, pedestrian way, and named steeg. A mass may not cover that corridor. Prefer clipping or insetting the footprint. Drop the whole mass only when the footprint is mostly the street or the alley. Dropping a large block leaves a gap in the street wall, which the user has already rejected.
2. Keep the real OSM connection. If the steeg exists in the extract, emit it and keep it walkable. Do not delete the way to hide the overlap.
3. After the bake, re-audit. A way centre must stay outside every mass, with clearance for the player. Sidewalk ribbons must sit in the gap between road and façade. If the gap is narrower than the default sidewalk, shrink or shift the ribbon instead of burying it in the wall.
4. Rebuild WASM and walk the sealed names above, plus Pijlsteeg, Sint Pieterspoortsteeg, and one hof. Confirm the player can enter and leave, and that the direction line does not point through a wall.
5. Apply the same guard to C-02 before hooking it. `DEV-C01.md` already records that Krasnapolsky / Damstraat block `266940974` was omitted so Pijlsteeg stays open, and that wall is still gappy. Close that wall without sealing the steeg.

Do not solve this by turning collision off inside buildings. The player must see the open alley, not walk through a brick wall.

## Other open defects

These are coded or partly reviewed. None of them is closed until a browser pass says so.

| Defect | State | What remains |
| --- | --- | --- |
| Canal streets blocked by parked cars | **Fixed in source `v=46`.** `parkQuay` now measures the real corridor (`gtamsCorridor`, edge to edge, façades and canal walls in) and only lays a kerb row when `gtamsKerbRowFits` leaves a car-width lane (≥ 2.7 m) beside it. Narrow ways under a 4.35 m corridor take no parked cars at all, so no quay becomes a parking lot with no entry. Traffic uses the open lane via `gtamsOpenLane`, which falls back to a shared two-way lane when no row fits | Walk and drive Geldersekade and Kloveniersburgwal. Confirm one parking row where the corridor is wide, a clear lane, and no parked cars in the narrow steeg-likes. Not yet driven in a real browser this pass |
| Bike racks inside small alleys | **Fixed in source `v=46`, refined `v=47`.** `gtamsBikeRacks` and the OSM `GTAMS_RACK` dress pass skip any kind-2 way narrower than 3.2 m. The rack gate in `populate` now tests the width of the way being walked rather than the nearest kind-2 way, so a wide quay keeps its bikes-against-the-façade instead of losing them to a narrow steeg sampled elsewhere | Walk a steeg and confirm no fietsnietje or parked bike blocks the walk. Not yet verified in a real browser this pass |
| Canal quay edge and boundaries | **Fixed in source `v=47`.** Amsterdammertjes now run the full quay edge every 2.4 m instead of only short corner runs, and the tree line follows the edge every 14 m. Together with the brick wall, coping, and dark green rail this gives the quay edge the hard boundary the reference photo shows | Walk a quay. Confirm the bollard line reads as an edge, trees stand between the parked row and the water, and the player still cannot stroll into the canal |
| Fixed objects on roads and bike paths | `gtamsAside` pushes lamps, bins, racks, signals, plates, bollards, trees, benches, and planters off travel ways | Walk a carriageway and a red bike path. Confirm poles and trees stand on the side. Loose bags may stay |
| Death during a mission | GTAMS death respawns at `dryNear(fallP)` and does not call mission `fail`. Busted still fails the run | Actually die on the roadie run. Confirm the marker and `Pick up the refill packs` stay. Then remove teleport spot 8 |
| Wide-canal poison | `canalPoison` damages only when `gtamsCanalClimbable` is false | Last teleport to spot 8 left health full and never showed poison. Diagnose before trusting the death path |
| Small-canal climb | Climb and ladders are coded | Jump into a small canal and climb out. Not verified this pass |
| Canal borders | Brick wall, coping, dark green rail | Confirm the player cannot stroll into the water, and that nobody walks the canal |
| Bridges | Brick welfbrug rewrite is in source | Visual review still pending: visible deck, arch, railings, no trees on the span |
| Bike variety and parking | Styles and steal rules are coded | Close-up review still incomplete |
| Shop fronts | Five parent-ready fronts are coded | Close-up review of AH Nieuwmarkt 18, Amazing Oriental Nieuwmarkt 27, Geldmaat Nieuwmarkt 20, SPAR Warmoesstraat 98H, FEBO Oudezijds Voorburgwal is incomplete. FEBO 33 vs 35 is still open |
| C-01 street wall | Hooked and briefly reviewed at Damstraat and Beursplein | Pijlsteeg / Krasnapolsky gap remains |
| Death HUD | Banner reads `BACK ON YOUR FEET` | Unverified by a completed death |

## Questions waiting on the user

Do not invent answers. Ask when the next pass needs them. Full asset notes: `data/gtams/amsterdam-assets.md`. Full shop notes: `data/gtams/retail.md`.

1. Taxi body: keep cream, or switch to a photographed Amsterdam fleet?
2. Police lights: keep red and blue, or Dutch blue only?
3. Place hydrants, PostNL boxes, parking machines, and RVV signs now, or later?
4. Paint named coffeeshop fascias now, or wait?
5. Keep real trademarks, or switch to fictional Dutch names?
6. Brandweer and ambulance later, or police only for now?
7. Bus: keep the white mesh with GVB blinds, or restyle to GVB colours?
8. Which restaurant name, if any, belongs on the blank Nieuwmarkt canopy?
9. Shop details still open in `data/gtams/retail.md`: FEBO 33 vs 35, Etos / Gall fascia, Rituals Dam vs Kalverstraat, McDonald's fascia notes, station interiors, and holding Nieuwendijk until that skeleton exists. Kruidvat Nieuwendijk 160 is inside the live MAP but about 51 m from any baked mass, so the 18 m snap skips it. Primark Damrak 77 must not snap onto Beurs van Berlage. Jodenbreestraat Jumbo, Kruidvat, Etos, and Gall sit just south of `MAP_Z1`.

## Coordinate system

World units are metres.

| Axis | Direction |
| --- | --- |
| `x` | east |
| `z` | south |
| `y` | up |

WGS84 is projected with the same local metres-per-degree used in `tools/bake_gtams_a01.py`. 3DBAG vertices arrive in RD New and are converted with the Kadaster polynomial in that baker, then projected to the same origin.

When a new unit extends past the live bounds, update `MAP_*` in `src/gtams.cpp` and record the new bounds here. Collision hash origin is still the Manhattan constant `(x + 2060) / 8`, `(z + 1480) / 8`. Check it before expanding far from the origin. WalkNet uses `CELL = 40`, `CX = 140`, `CZ = 66`. Road bins use `BIN = 48`. Recheck those limits when the map grows.

## Runtime layout

`#define GTAMS 1` at the top of `src/gtams.cpp` selects the Amsterdam path.

Include order that must stay true:

```
src/gtams.cpp ~4852
  a01_data.inc
  base_data.inc
  c01_data.inc
  street_data.inc
  shops.inc
  retail.inc
  a02_data.inc
  a03_data.inc
  query.inc          // after every data file the queries walk

~6047  roads.inc     // after query.inc
~30370 kit.inc
       c01_kit.inc   // after kit.inc, uses kit helpers
       a02_kit.inc
       a03_kit.inc
~30732 gtamsNear / gtamsC01Near
~30761 gtamsFar / gtamsC01Far
story_data.inc and story.inc
chart.inc
```

| File | Role |
| --- | --- |
| `src/gtams/a01_data.inc` | Waag, square, Geldersekade and Kloveniersburgwal water |
| `src/gtams/base_data.inc` | Nieuwmarkt baseline ways, waters, bridges, masses |
| `src/gtams/c01_data.inc` | West strip. Empty water and bridge arrays are null and must not be read when `N = 0` |
| `src/gtams/c02_data.inc` | Next west part. Not hooked |
| `src/gtams/query.inc` | Water, square, masses, walk dry, canal climb, quay parking side, furniture nudge |
| `src/gtams/roads.inc` | Road graph from carriageways. Narrow quays use the open lane |
| `src/gtams/kit.inc` | Ground, canals, masses, shops, furniture, bikes |
| `src/gtams/c01_kit.inc` | C-01 draw |
| `src/gtams/c02_kit.inc` | C-02 draw. Not hooked |
| `src/gtams/c03_kit.inc` | C-03 draw. Hooked: Damrak north, Centraal |
| `src/gtams/chart.inc` | Amsterdam city map |
| `src/gtams/street_data.inc` | Lamps, bins, signals, racks, baskets, plates |
| `src/gtams/shops.inc` | Coffeeshop table |
| `src/gtams/retail.inc` | 57 retail rows |
| `src/gtams/story_data.inc` | Roadie jobs |
| `src/gtams/story.inc` | Roadie script |
| `src/wasm_compat.h` | Emscripten / WebGL2 |

Way kinds: `0` quiet brick carriageway, `1` red bike path, `2` sidewalk or steeg, `3` asphalt distributor, `4` fietsroute shared carriageway. Sidewalk and bike ways store a centreline plus `offset`. `gtamsCarriage` is true for kinds `0`, `3`, and `4`.

Engine hooks already in place: `inRiver`, `terrainY`, `waterY`, `gtamsBuildRoads`, street names, WalkNet on sidewalks and the square, GTAMS tiles, `gtamsNear` / `gtamsFar`, story, skate respawn, title camera, `wasm_teleport`, city map.

When hooking a new part, every loop that walks `GTAMS_*` or `C01_*` must also walk the new arrays: queries, water, masses, roads, chart, WalkNet, shops, bikes, parked cars, furniture clearance, title camera, and street names. `c02_kit.inc` must be included after `kit.inc`. Empty water or bridge arrays with `N = 0` stay unread.

Kit rule: the tile that contains a mass centroid draws that whole closed shell. Every GTAMS tile may emit its own ground slab. Do not stack a second copy of the same building.

## Bake pipeline

Generated `.inc` files are not edited by hand. Rebuild from the baker.

```sh
python3 tools/bake_gtams_a01.py
python3 tools/bake_gtams_base.py
python3 tools/bake_gtams_c01.py
python3 tools/bake_gtams_c02.py
python3 tools/bake_gtams_street.py
python3 tools/bake_gtams_shops.py
```

Bakers use the cached files in `data/gtams/` when they exist. Delete a cache only when the source itself must be refreshed.

A-01 sources:

- OSM way `57857390` — De Waag footprint
- OSM way `123643479` — Nieuwmarkt square
- OSM way `74083121` — Geldersekade water
- OSM way `74080814` — Kloveniersburgwal water
- 3DBAG `NL.IMBAG.Pand.0363100012171850` — Waag heights and roof peak
- Amsterdam bouwblok `YA75`, id `03630012100435`

A new baker must:

- keep the same origin until this file says otherwise
- write `src/gtams/<unit>_data.inc` and, if it draws, `<unit>_kit.inc`
- cache sources under `data/gtams/`
- skip footprints that cover the square, the spawn, or a public way corridor
- keep real stegen and other walkable connections
- print point counts, heights, and a landmark check
- write a short `DEV-<unit>.md`

Do not hook the new data until the parent session has reviewed the bake and confirmed the origin and bounds.

Street look reference: `data/gtams/street-look.md`. Asset inventory: `data/gtams/amsterdam-assets.md`.

## Build and review

This fork is reviewed only in the browser. The WASM build is what ships (GitHub Actions).

```sh
./build.sh wasm              # writes web/gtams.<hash>.{js,wasm} + web/version.json (cache-busting is automatic)
tools/harness/run.sh         # native gates: query_audit + retail_audit, must exit 0
tools/harness/diff.sh main   # regression gate vs main: no unexplained change in the pure-Nieuwmarkt zone
```

Do not run `./build.sh macos` during development. After every major source commit, rebuild,
commit the `web/` bundle on its own, and give the user a test checkpoint at
`http://moysas-mac-studio:8777/index.html` (never 127.0.0.1). Check `/version.json` there shows
your build. Hand the user `tp(x, z, yaw)` lines (helper in MAP_EXTEND.md §7) for each spot to look at.

Review checklist:

- title camera on a built street, not inside a wall
- spawn on the square, looking at the Waag
- continue a roadie run and confirm the marker and directions
- walk and drive one canal street with parked cars
- walk one red bike path and confirm it is clear of poles and trees
- walk one steeg that the last audit marked blocked
- city map shows Amsterdam streets, not Manhattan
- no stacked copies of the same building
- storefront lettering reads the right way round; branded fronts on the street facade
- Dutch names only where they would exist in the world

Do not mark a unit `done` until that browser pass has happened. Record what still looks wrong in this file.

## Parallel contribution rules

Agents may work at the same time on different units. They may not silently share a file.

**How to extend the city — branches, PRs, bake/hook pipeline, naming, acceptance gates:
see `MAP_EXTEND.md`. Read it before claiming a strip.**

1. Read this file and the task board first. Take one open unit.
2. Add your name or session id to the owner column before writing code.
3. Prefer new files: a new baker, a new `*_data.inc`, and a new kit function named for the unit. Touch `src/gtams.cpp` only for the smallest hook, and say so on the board.
4. Do not edit another unit’s generated data or kit function.
5. Do not move the origin, retile the map, or change `MAP_*` without updating this file and leaving a note on every in-progress unit.
6. Keep `#define GTAMS 1`. Do not restore the Manhattan spawn while GTAMS is the active target.
7. If you need a shared helper, extend `tools/` or `src/gtams/query.inc` in a backward-compatible way and document the change here.
8. When you finish a compile, record whether WASM succeeded. When you finish a browser review, record what still looks wrong.
9. Leave the next agent a playable tree: generated data present, GTAMS still enabled, serve path still valid.
10. Update this handover before you stop, including unfinished defects.

## Task board

Status values: `open`, `in progress`, `review`, `done`, `blocked`.

### Gap audit (2026-12-28, `tools/gtams_gap_audit.py` + `gtams_spawn_report.py`)

Authoritative emptiness check: every real OSM building/green inside the live MAP bounds
matched against baked mass centroids. The raster empty-region audit
(`gtams_empty_audit.py`) over-reports — empty cells thread between buildings and it
flagged the 37%-built Lastage as one big hole. Trust the gap audit, not the raster.

Findings:
- **684 real OSM buildings inside the live map have no baked mass** (14 m match radius).
  Clusters: northwest band x[-630,210] z[-810,-150] (~511, Jordaan/west canal belt,
  partly past `MAP_X0`), southwest band x[-630,-270] z[-90,390] (~141), plus scattered
  interior seams. Nearest to spawn: a row along z≈-340…-368 (Prins Hendrikkade north
  side, x -85…93) and Pentagon/Waterlooplein south edge.
- **36 OSM green polygons (parks, gardens, playgrounds, pitches) exist but none are in
  the game.** Notable near spawn: Speeltuin De Waag (1580 m², x≈276 z≈60), park+pitch
  at x≈53 z≈80 (Westerdok), playground x≈153 z≈-52, garden x≈-208 z≈216, playground
  x≈265 z≈251. These are the "parks and green areas" the user wants filled — use the
  `park()` / `M_GRASS` / `PR_TREE_*` toolkit from ASSETS.md.
- C-03/C-05 overlap zone (x<-380, z<-230) holds ~382 of the missing — much of the west
  strip is still skeleton. This feeds the westward push below.

Tools: `tools/gtams_gap_audit.py` (zones), `tools/gtams_fill_zones.py` (clusters),
`tools/gtams_spawn_report.py` (sorted by distance from spawn). OSM cache:
`data/gtams/live_map_osm.json` (full live-map bounds, buildings + greens + ways).
Street-view references: `tools/amsterdam_street_view.py --x <x> --z <z> --name <n>`.

### Growth roadmap (user, 2026-12-28)

Once the current sets land (C-04 Jordaan, C-05 Nieuwendijk/Dam noordoost, then the Dam
Square plaza pass), keep expanding **west**:

- **West / max extent:** reach **Plein '40-'45**, the main square and shopping hub of
  Nieuw-West on the Slotermeer / Geuzenveld border. Measured anchors (Waag origin):
  Plein '40-'45 ways `33847161` / `365881302` at `x≈-5354, z≈-800`, shopping centre
  `274691599` at `x≈-5258, z≈-834`; quarter nodes: Slotermeer `x≈-5328, z≈-582`,
  Geuzenveld `x≈-6709, z≈-630`. That is ~4.9 km west of the live `MAP_X0 = -470` — the
  western push will take many strips (Jordaan, Oud-West, then the Nieuw-West districts).
- **Lower / south boundary:** **Osdorp** (quarter node `x≈-6877, z≈+1794`). Do not grow
  past it to the south-west.
- **Everywhere else:** stay inside the Amsterdam ring (Singelgracht bounds). The locked
  full-footprint target still holds; this roadmap only sets the west/south-west priority and
  the hard outer limits.
- **Priority: green areas and parks.** Many parks, plantsoenen, and grovestrktes are still
  missing from the map. Favour park / recreation polygons (`leisure=park`, `leisure=garden`,
  `leisure=nature_reserve`, village squares, planting strips) in the westward strips. The
  `park()` technique in ASSETS.md is the tool for these. OSM sample already visible west of
  the live map: Legmeerplein (`x≈-3316, z≈2195`), Adama van Scheltemaplein
  (`x≈-1782, z≈2630`), Balboaplein (`x≈-3042, z≈440`), Bellamyplein (`x≈-2221, z≈527`),
  J.W. Kluitplein (`x≈-2229, z≈-1260`), Speelplaats Teylerplein (`x≈-4837, z≈867`).
- At ~5 km of westward growth, SYS-06 (dynamic city-data load) becomes mandatory before the
  map gets much larger — the browser bundle must stay light. Flag it to the user when the
  strips pass `x≈-1500`.
- The user offered to provide info and suggestions for specific areas when needed — ask
  rather than invent park shapes or boundaries.

Record each western strip on the task board as it is claimed. Parks that are baked but not yet
dressed stay skeleton (green slab + tree line) until the detailing pass.

### Division of labour (decided 2026-12-28)

- **Expansion subagents** bake one contiguous strip at a time: real street geometry, real
  names, real connections, sealed-route audit at 0. They must base every macro-block on
  visual references of the real street (OSM, Wikimedia, street-level photos) and record
  provenance per block in `data/gtams/c04_sources.json`-style files. They do NOT build WASM,
  bump cache, or edit `src/gtams.cpp` hooks — they leave hook instructions in `DEV-C*.md`.
- **Session main (parent)** hooks each baked strip, rebuilds, bumps cache, reviews in the
  browser, and schedules the next strip.
- **Second-pass detailing** (storefront fronts, furniture, gable dressing, planting, named
  fascias) is a separate pass owned by session main or a dedicated shops/dressing agent —
  the expansion agents deliver skeleton-plus-accurate-massing only. Dressed strips wait
  until the ring is covered or the user prioritises dressing an area.
- The pipeline continues strip by strip until the full planned ring is covered: after C-04
  (Jordaan east) expect Jordaan west, Oud-West, then Museum Quarter, De Pijp, Oost,
  Nieuw-West per the locked growth order.
- **Map accuracy + connections are acceptance criteria, not nice-to-haves** (user
  2026-12-28): every strip must extend the map to match the real Amsterdam geography
  (street positions, canal polylines, bridge locations verified against OSM), and every
  connection to already-baked strips must be correct — snapped seams, no gaps, no overlaps,
  no sealed routes. The audit count must read 0 before a strip counts as delivered.
- **Deliver in blocks**: each strip lands as its own reviewable unit (bake -> hook ->
  build -> browser test) so progress is visible and testable as the city grows. Never
  batch multiple strips into one delivery.
- **Recycle from ASSETS.md** wherever it fits the scene (user 2026-12-28): see the
  standing guidance below and `ASSETS.md` for the inventory. Strong fits so far:
  pushcarts / hotdog carts / sandwich boards / planters / news stand for market streets
  (Albert Heijn crates, flower stalls, cheese-cart adaptations), `park()` technique for
  Vondelpark / Oosterpark / Plantage, church spires and water towers as small-landmark
  filler, `subway()` entrances adapted for Dutch train stations undergronde, and NJ
  industrial kit shapes for the DOKHaven / Java-eiland docklands later.


| Id | Unit | Scope | Owner | Status | Notes |
| --- | --- | --- | --- | --- | --- |
| A-01 | YA75 De Waag | Nieuwmarkt 4, square, Geldersekade, Kloveniersburgwal | session main | review | Landmark shell stays. Ordinary neighbours come from the baseline masses. |
| BASE | Nieuwmarkt skeleton | Closed masses, streets, bike paths, canals, raised bridges | session main | in progress | Playable, but sealed stegen, sidewalks, and bike paths are still open. See sealed routes. |
| PATH | Open real connections | Keep stegen and sidewalks walkable; do not leave fake dead ends | — | open | First task for the next agent. Audit counts are in this file. |
| A-02 | Nieuwmarkt north façades | Blocks facing the square on the Geldersekade / Koningsstraat side | session parallel | blocked | Unique mesh is not drawn while the skeleton owns the walls. Log: `DEV-A02.md`. |
| A-03 | Nieuwmarkt east façades | Blocks on the square toward Sint Antoniesbreestraat | — | open | After the skeleton review, detail only chosen façades. Log: `DEV-A03.md`. |
| A-04 | Nieuwmarkt south / west façades | Remaining square frontage, including Kloveniersburgwal side | — | open | YA58 data exists in `a04_*` and is not included. Log: `DEV-A04.md`. |
| A-05 | Lastage / Nieuwmarkt approaches | Streets that feed the square inside slice 1 | — | open | Extend the same skeleton baker. |
| C-01 | West strip part 1 | Damstraat, Beursplein, Damrak mid, west to `x = -400` | session main | review | Hooked. Pijlsteeg wall still gappy. Log: `DEV-C01.md`. |
| C-02 | Damrak / Damstraat mouth | West of `-400` to the Dam east buildings, including De Bijenkorf shell | expand agent | review | Hooked (data, kit, near/far, query/roads/chart loops all live; table entry was stale). Log: `DEV-C02.md`. |
| C-03 | Next west or north part | After C-02 is hooked: Dam east wall, then north toward Centraal, short of Centraal | expansion agent | review | Baked and kit-drawn: Damrak north, Stationsplein, Prins Hendrikkade, Open Havenfront, Centraal shell. Audit clean (0 sealed samples). WASM not built here. Log: `DEV-C03.md`. In the v64 bundle. |
| C-04 | Jordaan east | Contiguous strip west of `x = -470`: Jordaan canal streets, steegs, real block references | expansion agent | in progress | Bakes `c04_*` only; parent hooks and builds. Per-macro-block visual-reference provenance required. Log will be `DEV-C04.md`. Note: this session holds uncommitted `src/gtams.cpp` edits for C-04 hooks. |
| C-05 | Nieuwendijk / Dam noordoost | Fill the hole around Dam Square's north-east: the Nieuwendijk corridor from the Dam corner (`x≈-494, z≈-140`) north to the C-03 seam, flanking blocks, real steegs. Stitch seams: C-02 west `x=-470` and north `z=-230`; C-03 west `x=-380`. Needs `MAP_X0` growth (~`-560`, coordinate with C-04) | session main (bake agent failed twice on provider errors) | review | Done inline: 13 ways, 42 masses, audit 0 sealed, no skips per user. `c05_data.inc` + `c05_kit.inc` written, hooked in cpp/query/roads/chart/kit, `MAP_X0=-560`, WASM built, cache `v=70`. User testing. Log: `DEV-C05.md`. |
| D-01 | Classic shop fronts | Real chains at approximate addresses | shops agent | in progress | Table is in `retail.inc`. Five fronts are parent-ready. Close-up review still needed. |
| PLAY-01 | Canal parking and clear ways | Quay parking lane; poles and trees off roads and bike paths | session main | review | In `v=44`. Browser drive/walk not finished. |
| PLAY-02 | Death keeps the run | Respawn near the fall; map and directions stay | session main | review | Coded. Actual death not verified. Poison at spot 8 did not fire. |
| B-01 | Canal belt, first block | First official bouwblok west of the Binnenstad | — | blocked | Wait until the core routes are walkable. |
| SYS-01 | Amsterdam vehicles | Cars and bikes that match the city | — | in progress | Bikes and quay parking are in. Fleet colour questions are still open. |
| SYS-02 | Story rewrite | Roadie refill runs to coffeeshops | session main | in progress | Jobs live in `story_data.inc` and `story.inc`. Add a chapter there. |
| SYS-05 | Coffeeshop map | Cannabis shops and later sign descriptors | session shops | done | 401 shops in `data/gtams/coffeeshops.json` and `shops.inc`. Named fascias wait. |
| SYS-03 | Trams and boats | Later traversal | — | blocked | After core movement, collision, and streets work. Houseboats wait for large canals. |
| SYS-04 | Streamed radios | GitHub-hosted station folders, descriptors, and audio files | — | blocked | Keep the procedural stations until this lands. |
| SYS-06 | Dynamic city load | Load grown city data on demand | — | open | Required before the map gets much larger. Browser build must stay light. |

## Music and radio

There are no music files in this repository. Every song is synthesised in `src/gtams.cpp` at start-up, then mixed into the same 44.1 kHz stereo stream as the street.

Three music paths exist today:

1. **Title theme.** On the title screen, `Ears` sets `Scene.theme = 1`. The mixer plays the skate tape as non-spatial music. That tape is `Tape::build()`: a 48-bar boom-bap loop at 90 BPM, rendered once into `Audio::song`.
2. **Boombox / skate tape.** On foot or on the board, **B** (or the shell Radio button) toggles `Audio::music`. When music is on, the mixer plays `Audio::song` from the nearest boombox, with pan and a duller filter as you walk away. GTAMS currently zeros `Scene.boom` on the Nieuwmarkt, so this path is silent on the square.
3. **Car radio.** In a car or motorcycle, **B** cycles stations. The HUD shows the station name and style. `Radio` / `Band` generate each station live, one bar ahead, on the radio clock. Stations keep playing whether or not anyone is tuned in.

Current procedural stations:

| Id | Dial | Style |
| --- | --- | --- |
| `ST_OFF` | RADIO OFF | silence |
| `ST_CRATE` | CRATE 93.7 | old-school hip-hop |
| `ST_MIRROR` | MIRRORBALL 99.1 | funk and disco house |
| `ST_GUTTER` | GUTTER RADIO 101 | punk and ska |
| `ST_CANDELA` | LA CANDELA 97.3 | salsa and reggaeton |
| `ST_BLUE` | BLUE HOUR 88.5 | late-night jazz |
| `ST_CHATTER` | CHATTER 770 AM | talk, including synthesised announcers |
| `ST_TAPE` | SKATE TAPE | the same boom-bap tape |

In the browser, `web/index.html` pulls that mix through `wasm_audio_pull` into a Web Audio `ScriptProcessor`. Mute is a shell flag; it does not change the synthesis.

Later streamed radios should replace the station source, not the mixer:

- Keep `wireless()`, station cycling, HUD names, pan, distance, and the in-car dull filter.
- Fetch a station catalogue from a GitHub repository we control: folders per station, a descriptor, and audio files.
- Decode in the browser and feed PCM into the existing radio read path, the same way `Radio::read` fills the mixer today.
- Keep the procedural band as fallback if a fetch fails.
- Do not put those audio files in this game repository.

Suggested remote layout, not built yet:

```
radios/
  index.json
  nieuwmarkt/
    station.json
    001.ogg
    002.ogg
  wallen/
    station.json
    ...
```

## Handover log

- Fork accepted: keep the procedural engine, replace Manhattan with measured Amsterdam geometry.
- Slice 1 grew from A-01 to the Nieuwmarkt baseline, then C-01 to `MAP_X0 = -400`.
- WASM is the only development build. Current bundle is cache `v=50`, served on port 8765.
- Canal streets previously parked cars on the traffic lane and sometimes on both kerbs. `v=44` parks parallel on the canal side and puts both traffic directions on the open lane. Not yet driven in the browser.
- `v=46` fixes two reported bugs. Canal streets were too narrow for any car because the kerb row was laid from the baked ribbon width, not the real corridor, so narrow quays filled wall to wall. `parkQuay` now measures the corridor edge to edge (`gtamsCorridor`) and only parks a row when `gtamsKerbRowFits` leaves a car-width lane beside it; narrow ways take no parked cars. Bike racks and parked bikes no longer stand inside small alleys: kind-2 ways under 3.2 m wide are skipped. Static audit `tools/audit_quay_width.py` confirms the blocked quays now take no row. Not yet driven in a real browser; the headless review browser cannot init WebGL2.
- `v=47` rebuilds the quay edge to match the user's reference photo (`assets/image-e1750188-afbe-45a2-8be3-8e8f8ff263e4.png`). Amsterdammertjes ran only on short corner segments, so the long quay edges had no visible boundary; they now run every 2.4 m along the whole edge. The tree line went from one tree per water polygon segment to one every 14 m. The alley gate added in `v=46` also regressed façade-parked bikes on wide quays, because it tested the *nearest* kind-2 way instead of the way being walked; it now uses that way's own width. Not yet walked in a real browser.
- About half the OSM lamps sat on a carriageway or bike path. `v=44` pushes fixed furniture to the side. Not yet walked in the browser.
- Death during a roadie run was clearing the map and directions. Source now respawns near the fall and keeps the run. Not verified by an actual death.
- Latest user defect, not yet fixed: sealed stegen and other real connections, with the map still directing the player into them.
- C-02 is baked and waiting for parent review and hook.
- Asset and shop questions above are still unanswered.
- `v=48` made narrow streets one-way. The corridor guard added earlier put **both** traffic lanes at offset 0 when the corridor was under 4.4 m wide, so two vehicles drove face to face down the same centreline and neither could pass: that is the head-on holdup the user reported. A corridor under 4.4 m now emits only the forward lane, leaving `back` empty, which the engine already reads as one-way and signs with the one-way decal. Applied to all four way tables (base, C-01, C-02, C-03).
- `v=49` removed the New York references from the loading screen. `PAINTING MANHATTAN` is gone; the boot labels are now Dutch (`BROODJES EN KOFFIE`, `LICHTEN OP DE BRUG`, `PAINTING DE ZUID AS`, `ZETTEN DE AMSTERDAMMERTJES`, `STROOIKAK EN STEEN`, `STALLING DE FIETSEN`, `DE GRACHTEN WORDT WANNEK WIJS`). The `Manhattan lattice` mentions left in `src/gtams/roads.inc` are source comments only. `Empire` (Nieuwendijk) and `The Bronx` (Ter Haarstraat) in `shops.inc` are real Amsterdam venues and stay. The native macOS save path and `Gridlock '02` plist strings are untouched: changing them would orphan existing saves.
- **Correction (v64+): the game is English everywhere.** The Dutch boot labels above were reverted to English (`MIXING PAINT`, `MIXING LIGHT`, `PAINTING THE CITY`, `BUILDING PROPS`, `POURING ASPHALT`, `WAXING CARS`, `WAKING EVERYBODY UP`). Dutch stays only in in-world assets (street plates, shop fascia, addresses) unless the user says otherwise.
- `v=50` added the developer street-audit layer and fixed a latent cache bug. The audit paints magenta over a two-way carriageway whose real corridor cannot pass two vehicles, and cyan over a carriageway too tight for a kerb row. **It is developer tooling only**: there is no key binding, no HUD text and no sound, because the user reserved it for finding errors rather than for play. Flip it with `Module._wasm_toggle_audit()` from the console. The latent bug: `locateFile` in `web/index.html` was still pinning `gtams.wasm` to `?v=48` while `gtams.js` had been bumped, so a cache bump produced a mixed JS/WASM pair and `ASM_CONSTS[code] is not a function`. Both references now move together.
- C-03 was never emitted. The expansion agent added `#include "gtams/c03_data.inc"` and `c03_kit.inc` and wired `C03_WAYS`, `C03_MASSES`, `C03_WATERS` and `C03_BRIDGES` through `gtams.cpp`, `kit.inc` and `chart.inc`, then died on a provider error before writing either file, so the tree could not compile. `src/gtams/c03_data.inc` and `src/gtams/c03_kit.inc` are now empty stubs with the right symbols so the build links; `tools/bake_gtams_c03.py` still has to produce the real Damrak-north skeleton. Its blind text insertion also duplicated the bodies of `water`, `gtamsChartMarks` and `gtamsChartNames` in `chart.inc`; those are repaired and C-02/C-03 now draw as single loops.
- `v=51` added the retail pipeline: `tools/gtams_place.py` (mirrors the 6.2 m corridor gate, the 18 m mass snap and the live MAP bounds, and enforces per-street chain limits) regenerates `src/gtams/retail.inc` from `data/gtams/retail_placements.json`. 70 real Amsterdam businesses placed and drawing (65 operating, 0 failed, 2 ambiguous Rituals stay deferred at status 2): 57 research-verified seed rows preserved verbatim, plus 't Loosje and Café Fonteyn on Nieuwmarkt; Café Internationaal, Kesting Goodies, Café Hill Street Blues, Dirty Dick's and Caffè Italia on Warmoesstraat; Café Emmelot and De Regent on De Wallen; Bistro Berlage on Beursplein; Café Keffer on Beursstraat; Café de Engelbewaarder on Kloveniersburgwal; Star Souvenirs on Damstraat. Added Primark and Smullers fascias (their seed rows had no fascia and drew nothing) and mapped the named brown cafés onto the BRUIN CAFE / EETCAFE trade boards. `tools/gtams_candidates.py` lists valid spots per street. Stage tracker in `DEV-RETAIL.md`. Not yet walked in a real browser.
- `v=53` reworked the one-way test, which was too weak to fix the reported holdups. Two changes in `src/gtams/roads.inc`, applied to all four way tables: (1) the corridor is now measured **along the whole way** (five samples per segment) and the narrowest reading decides, instead of a single sample at the segment midpoint — a quay pinched at one end used to be signed two-way because its middle was wide; (2) the threshold is no longer the raw width but whether traffic can get past the parked row, `corW - parked < 6.5f` where `parked` is 2.2 m when `gtamsKerbRowFits` says a kerb row goes down. Engine ground truth via the new `wasm_road_counts()` export: **45 one-way, 82 two-way** roads. Not yet driven: the deadlock itself is unconfirmed in gameplay.
- Added `wasm_road_counts()` (developer only, no key, no HUD): returns `oneWay * 1000 + twoWay` so the road graph can be checked from the console without guessing. Python mirrors in `tools/` disagreed with the engine on corridor width, so trust this export over them.
- C-03 (expansion agent): the stub data and kit were replaced with the real bake. `tools/bake_gtams_c03.py` now skips indoor / covered / tunnel / elevated ways (`is_indoor_way`), exempts the Centraal shell from corridor clipping and the swallow guard, and clips street pieces against the station footprint. Bake: 312 ways, 262 masses, 10 waters, 27 bridges, audit 0 sealed samples, Centraal way 57856845 emitted as a 40 m shell. `src/gtams/c03_kit.inc` draws ways, waters, bridges and masses like c01/c02. Engine hooks for `C03_*` were already wired by the previous pass; no new `src/gtams.cpp` edit was needed. `em++ -fsyntax-only` passes. WASM build and browser review are the parent's next step. Log: `DEV-C03.md`.

## Retail visibility audit — why no Dutch shops are visible (v=55)

Diagnosed with a developer-only counter (`Module._wasm_retail_counts()`, packed
`drawn | eligible<<8 | noEdge<<16 | noFascia`), because the data looked right but the city looked bare.

**Not the cause** — brand mapping. `noFascia` is **0**. Every brand resolves to a fascia texture:
`Albert Heijn`, `Jumbo`, `FEBO`, `McDonald's`, `HEMA`, `Etos`, `Kruidvat`, `SPAR city`, `Primark`,
and the historic cafés all alias onto `BRUIN CAFE` / `BRUINE KROEG` / `EETCAFE` / `SOUVENIRS`.
The data also has correct coordinates — 20 of the 20 current-slice shops sit 0.1–13 m from a real
carriageway in the baked graph.

**The cause is coverage, not rendering.** Of 70 placements, **43 (61%) sit in blocks that are not
built yet** (slice 2 = "next west/north", slice 3 = "later south"). Only 27 are in built ground.
The fronts are being drawn where they exist; there is simply no street there to hang them on.
`noEdge` (no building face within reach) is the dominant rejection, and it will fall away as the
city is extended.

Two real renderer defects found and fixed along the way, both of which were silently discarding
valid fronts:
1. The building search compared the **block centre** to the shop with a flat 28 m budget, so a shop
   on the far side of a large block never found its own wall. Now it compares against the block's
   half-extent, and the edge reach went 18 m → 34 m.
2. The corridor gate was probed at a point **2.1 m inside the façade**, which measures the street as
   narrower than it is and rejected fronts on otherwise fine streets. It now takes the minimum of the
   wall line and the kerb-side point.
Also lowered the minimum wall segment for a front from 4.2 m to 3.0 m — a shop front fits a short wall.

Effect on the counters: `drawn` 31 → 33, `noEdge` 69 → 57. Real but modest, which confirms the
coverage story: the renderer was never the main gate.

**To actually see the shops:** extend the built blocks that already have placements (Jodenbreestraat,
Oosterdokskade, Waterlooplein, Nieuwe Uilenburgerstraat hold 39 of the deferred rows), rather than
researching more brands.

## Weather (v=57) — Dutch rain system now actually runs

`Env` had `rain`/`wet`/`fog` fields that everything downstream already read (rain particles,
puddle rings, wet-road gloss, audio bed, NPC umbrellas at `rain > .3f`, joggers excluded) but
**nothing ever set them** — only the debug toggles did. Added a front state machine to `Env`
(`enum Wx { CLEAR, BUILD, SHOWER, STORM, LULL }`, `weather(dt)`): a front builds cloud and wind,
drops a shower that starts hard and tapers, then a lull while the pavement dries. ~1 in 7 fronts
turns into a storm (rain .68–.94, wind to 16 m/s, gusts). Rain eases toward its target instead of
snapping; wetness soaks in and dries slowly so streets keep glistening. Driven from the world
tick (`gEnv.weather(DT)` next to the clock advance). Developer read-out:
`Module._wasm_weather()` packs rain/cloud/wind/state into one int. Not bound to a key.

Umbrellas, shelter-seeking and the bike-doesn't-care behaviour were already coded against
`gEnv.rain`, so they now fire on their own. Bikers (`VK_BMX`) are traffic agents and ignore it,
as requested.

## Storefront signs blank — the joinery was built inside-out (v=59)

Symptom: every shop showed an empty coloured frame, never the sign. The atlas was never the
problem — `wasm_fascia_probe(k)` re-bakes each fascia offscreen and counts ink pixels; all 40
boards came back with real lettering (name band 1800–4095 px), and truck decals on the same atlas
rendered fine. The defect was orientation. `shopLite` builds the joinery facing local +z (sign at
z=+0.156 on the street side, windows recessed at negative z), and the house contract for
`facade(o, r, n)` is that **n points toward the street** — see `building()` in the NYC code. But
`kit.inc` computed `inward` (which by its own test `out = mid - inward*2.2` points *into* the
block) and passed it as the normal. So local +z pointed into the wall: the textured sign sat 15 cm
inside the building, backface-culled, while the plain pilasters and backing box stuck out onto the
pavement — the "empty coloured frame". This also explains the earlier bug where fronts came off
the building and cars drove through window recesses.

Fix: at all five placement sites in `src/gtams/kit.inc` (`gtamsShops` x4, `gtamsRetailFronts` x1)
flip the tangent *and* the normal together and take the far end of the span as the origin, keeping
the frame right-handed (`r x up = n` still faces the street) so lettering is not mirrored:

```cpp
vec2 o = mid + t * (shopW * .5f);
MB m = facade({o.x, 0, o.y}, {-t.x, 0, -t.y}, {-inward.x, 0, -inward.y});
```

Flipping only the normal would have mirrored the fascia text, hence the paired flip. Keep this in
mind for any new storefront placement: the joinery always faces local +z, so the normal given to
`facade()` must be the street-ward one, and the basis must stay right-handed.

**Correction (2026-12-29):** the paired flip is only right-handed on counter-clockwise footprints.
On clockwise ones (half the C-units) it mirrored the board. Use `Kit::gtamsFrontRight(inward)`;
see "Mirrored storefronts" below.

Developer probe added: `Module._wasm_fascia_probe(k)` packs whole-tile ink | name-band ink<<12 |
(index+1)<<24. A healthy board reads in the thousands in the band; a blank board reads near 0.
Paint now goes through one shared `Kit::paintFasciaTile()` so probe and game cannot drift. Not
bound to a key, never shown in game.

## Retail visibility (v=55) — see the retail audit section above

Root cause of "no Dutch shops visible" is **coverage**, not rendering: 43 of 70 placements sit in
blocks not built yet. Two renderer defects fixed (block-centre reach, corridor probe point). The
way to see shops is to build the blocks that already hold placements (Jodenbreestraat,
Oosterdokskade, Waterlooplein), not to research more brands.

## ASSETS.md

New top-level inventory of every NYC/Gridlock element still in the engine (vehicles, props,
landmarks, weapons, sound, speech, music, missions) plus where the music comes from. It is all
generated in `src/gtams.cpp` at start-up — there are no asset files. The music is seven live
radio stations + a skate tape, synthesised by worker threads (`struct Band : Studio`,
`struct Tape`), no samples anywhere.

## Dutch Politie patch + NYC leftovers cleanup (v=61)

Police: the patrol car now wears the Dutch scheme — white body, police-blue bands
(`0x12306e` / `0x1d4ed8`) instead of the American orange, and the door decal carries the
three diagonal stripes of the Politie livery instead of a NYPD shield. Officers get the
peaked service cap (`hatT 6`) and police-blue jacket at both look sites (`crewLook`,
`driverLook`). Dev probe `Module._wasm_spawn_cop()` drops a parked wagon ahead for livery
checks; not bound to a key.

NYC leftovers at the city edge: `Harbor::draw()` (bridge tower beacons, cable necklace,
toll lights, ferries, buoys — all at z=-760 / x<-470, outside the map) and `Kit::westLive()`
(ticker-tape bands, Empire State glow at 718,1027) ran every frame regardless of GTAMS.
Both now early-return under `#if GTAMS`. The "New York bridge lights" the player saw were
these off-map emitters, not streamed geometry.

## Dutch Politie car polish + storefront awnings (v=62)

**REVERTED 2026-12-28 (v64):** the Dutch police car look was rejected in play ("its terrible")
and reverted to the original scheme. All the livery code (oog stripe texture, copWord rear-door
decal, blue-only lightbar, band skip) is still in `src/gtams.cpp` behind `#if 0` guards with
"Dutch politie livery reverted 2026-12-28" comments — do not delete, and do not re-enable until
the user asks. The awning reduction and the `wasm_spawn_cop` export from this round stay.
Original notes below are kept for the eventual retry.

Police car follow-up to v61:
- **Oog livery on the whole flank.** The diagonal blue/red Politie stripes now sweep across
  the front AND rear doors — `decal(...)` on `VP_DOOR_FL/FR` and `VP_DOOR_RL/RR` uses the
  same `CarSigns::copDoor` atlas so one continuous stripe field runs wing to wing.
- **Blue-only lightbar.** The physical lightbar lenses (`m.st` and `l.st`, near LOD, plus the
  far-LOD `extras` bar) are police-blue `0x1838b0` / glow `0x2850ff` on both sides instead of
  American red+blue, under `#if GTAMS`. The siren flash itself was left as the original
  alternating red/blue per user decision (2026-12-28) — do not change it.

Storefront realism:
- **Awnings minimised.** Amsterdam shops rarely carry a front tent; only small fruit shops
  do. In `shopLite` the awning chance dropped from `.62f` to `.08f` under `#if GTAMS` (user
  directive: keep tents to a minimum, only small fruit shops).

Build: `wasm_spawn_cop` added to `EXPORTED_FUNCTIONS` in `build.sh` so the dev probe is
callable. Cache bumped v61 -> v62 (`web/sw.js`, `web/index.html`).

## DEV NOTE — recycle the unused districts (standing guidance)

The fork still contains three fully built districts we are not using: New Jersey,
Al-Tahlia, and the Manhattan core. They are a techniques library, not dead weight.
When building Amsterdam blocks, study how they solve a problem and recycle or adapt:

- **Props**: newsstand, fruit/veg stalls, pushcarts, sandwich boards, planters, benches,
  market stalls — adapt shapes and colours to Dutch equivalents (Albert Heijn crates,
  brown café terrace, flower stalls). See ASSETS.md §2.
- **Techniques**: the Central Park `park()` builder (fields, mall, fountain) is the model
  for Amsterdam green space (Vondelpark, Oosterpark, Plantage). The NJ industrial kit and
  Tahlia grid show massing tricks for dense blocks. Fire escapes, water towers and shop
  modules from Manhattan teach facade variety — adapt, don't import literally.
- **Vehicles/signs**: any NYC spec or sign decal can be recoloured; the fascia atlas and
  `M_SIGN` pipeline are shared.

Rule: prefer adapting an existing builder over writing new geometry; keep `#if GTAMS`
guards so the originals stay intact for reference.

## Streaming performance audit — the wasteful pattern, and the rules (v=78, 2026-12-28)

The WASM build stuttered on scene changes, CONTINUE, and the title panorama while NYC never did.
Frame tracing plus a tile-build audit (`window.__tileAudit`, published once a second from
`World::prepare`) pinned it down. Findings, in order of cost:

1. **Query scans were the hidden tax, not the geometry.** Every scattering loop asked
   `gtamsInsideMass` / `gtamsWaterGap` / `gtamsOnBridge` / `gtamsTowardStreet` / `gtamsStreetDist`
   per candidate point, and each of those walked the ENTIRE baked tables — ~1,900 building
   polygons, ~1,200 way segments, every water and bridge edge. NYC had no such tables (pure grid
   arithmetic), so it never paid this. Fixed with a one-time bounding-box index (`GtamsBoxIndex`
   in `src/gtams/query.inc`, built by `gtamsBuildIndex()` at boot): a query skips any entry whose
   box cannot hold an answer. Tile assemble dropped 25.2 ms -> ~9 ms, p99 frame 61 ms -> ~30 ms.
   Results are identical — the boxes only ever skip what provably cannot matter.
   **Correction (2026-12-29):** that claim was false for every unit but the base until the
   offset fix in the section below; see "Box index — the invisible-objects defect".
2. **Blocking streams must stay underfoot-only.** Every teleport / resume / boot stream passes
   `blockR = 55` so only the ring under the player blocks; the rest arrives through the budgeted
   streamer (4.5 ms/frame, nearest first). Never call `W.stream(..., true)` with the default
   150 m radius again — that was the original 700–1700 ms freeze.
3. **Boot far-bake is time-sliced.** `initFarBatch` used to bake 40 tiles per loader step
   (~500 ms frozen chunk); it now stops on an 8 ms budget instead of a tile count.
4. **The title flyover streams normally.** Disabling near-tile streaming on TITLE looked better
   for a moment but left visible glitches (user, v=75 round); the real fix was making tiles cheap
   (points 1–3), not skipping them.

**Builder rules — do not abuse these patterns:**

- Do not add a new full-table scan inside a per-tile or per-candidate loop. If a placement query
  needs "nearby" data, go through the box index or a tile-local table, never a raw sweep of
  `GTAMS_*` / `C0*_*`. One un-boxed scan per candidate is what made a tile cost 25 ms.
- Do not call any `W.stream(..., true)` blocking stream with a radius over 55 m.
- Furniture density is already at its limit: bike racks cap at 16 per tile, street life at a few
  trees/benches/pots, quay bollards at one per 2.4 m. Do not raise these caps or add new
  per-metre scatter passes without measuring `__tileAudit` first — each new scattering pass multiplies
  the query cost by the number of candidates it proposes.
- New unit kits (C-06 and beyond) must keep their bbox early-out (`if (x1 < C06_X0 || ...) return;`)
  at the top of `*Near` and `*Far`, exactly like c01/c02/c03/c05 do, so tiles outside the unit pay
  nothing.
- Measure before and after with `window.__tileAudit` (assemble ms per tile, worst tile, avg verts).
  A healthy Amsterdam tile assembles in under ~12 ms; if a new pass pushes it past that, split the
  pass or thin the density instead of shipping it.

## Box index — the invisible-objects defect (2026-12-29, branch `fix/station-front-invisible-fronts`)

**Symptom.** Hotel Victoria, art'otel and dozens of other branded and generic shopfronts were
missing near Centraal, on Damrak, Nieuwendijk, Kalverstraat and Dam, while Nieuwmarkt looked
perfect. Others were drawn but *invisible*: their board sat on a party wall inside a block.

**Root cause (engine).** `gtamsBuildIndex()` set the per-unit offsets `gi.mOff/wOff/brOff[u]`
in a loop *before* any box was pushed, so all ten were 0. Every query on C01..C10 therefore
box-tested entry *i* of that unit against the box of **base** entry *i* — an unrelated
Nieuwmarkt building or street. Ways, buildings and bridges were skipped or kept at random
outside the base unit. Base offsets were 0 by right, which is why Nieuwmarkt was the one area
that always worked. The bug dates from the index's introduction (`9248f79`) and every unit
hook after it copied the pattern. Later "fixes" that widened gates (`be16f8b`: shop street
reach 11 -> 24 m, corridor give-up 14 -> 26 m) were working around it. A second slip in the same
file: `gtamsCamOpen` mixed `&&` and `||`, so a clear C08..C10 scan overrode a wall elsewhere.

**Fix.** Offsets are now taken inside the unit loop (`src/gtams/query.inc`). Measured with the
native harness against `main`:

- every box-indexed query in `query.inc` gives the same answer indexed and unindexed at all
  454,338 points of a 1.5 m grid over the map (inside the way-box reach, see below);
- **pure-Nieuwmarkt zone (no non-base data within 30 m, 208,302 points): 0 changed answers,
  storefronts 1414 -> 1414.** The canals and the original slice are untouched;
- branded fronts drawn 34 -> 85 of 120 live anchors; Victoria and art'otel now face Prins
  Hendrikkade (verified they do not depend on Hasselaerssteeg: with that alley disqualified
  the same walls win via the PHK roadway). Barbizon and The Exchange were already drawn;
- the 155 generic fronts `main` drew that are now gone **all** faced into a neighbouring
  building (hidden inside the block). Nothing visible was lost; 582 visible ones were added.

Data, adapted to the engine (not the other way round): Dragon City, La Stego, Damstraat
Rentabike and Nelson Schoenen were nudged 2.5–4 m onto a facade on their own street that is
long enough for the joinery (`note` field in `retail_placements.json`). The Mexican was left
where it was: its only free qualifying wall is on the wrong (odd) side of Damstraat.

**Rules for builders (do not repeat this):**

1. **A new unit goes into every index array at the same slot**, in `gtamsBuildIndex` (`ms`,
   `mn`, `ws`, `wn`, `bs`, `bn`, waters) *and* in every `scan(..., gi.xOff[slot])` call. Never
   hoist an offset assignment out of the loop that pushes the boxes.
2. **The way-box pad (`GTAMS_WAY_PAD = 18 m` past the ribbon edge) is load-bearing.** A
   "nearest way" question asked farther than that only sees ways whose box covers the point,
   and the whole city's storefronts are tuned to exactly that. Raising a gate past it (a 24 m
   street reach, a 26 m corridor give-up) does nothing beyond the box; raising the pad
   re-shapes block fronts everywhere, Nieuwmarkt included (measured: +3 back-wall shops there).
   Do not change it without running `tools/harness/diff.sh` and getting the user's OK.
3. **Do not widen a global gate to fix one area.** If a front is missing, find out *which*
   gate rejects it first (`anchor <id>` / `anchor --at x z`, below). Fix the data when the
   data is wrong; fix the engine only with proof that the engine is wrong.
4. **`tools/gtams_place.py` is not the engine.** It skips C06/C10, uses a 14 m give-up, has no
   box index and passes `keep: true` rows through unchecked. Use it to write `retail.inc`,
   never as proof that a front draws. The native harness compiles the engine's own code.
5. **An anchor must sit in front of a street-facing wall**, not on a party wall between two
   masses, and its winning edge must be >= 4.2 m. The engine takes the *nearest* edge that
   passes the corridor gate and only then checks the span, so a short edge closer to the
   anchor kills the whole front.
6. **Watch `&&`/`||` chains** over per-unit scans: "all clear" is `&&`, "inside any" is `||`.

**Tools (`tools/harness/`, native clang on macOS; WASM stays the ship build):**

- `run.sh` — gates: `retail_audit` (lists undrawn status-0 anchors and overlapping boards; fails
  if a must-draw anchor is missing) and `query_audit` (indexed == exact over the whole map).
  Also builds `anchor` and `probe` into `$TMPDIR/gtams_harness/`.
- `diff.sh [ref]` — rebuilds `ref` (default `main`) and the working tree, diffs every query
  answer and replays the real per-tile storefront pass; **fails on any change inside the
  pure-Nieuwmarkt zone**. Run it before every PR that touches `query.inc`, `kit.inc` or data.
- `anchor <brand|id>` lists every candidate wall and the gate that rejects it;
  `anchor --at x z` shows which wall a hypothetical anchor would win and what street it faces.
- `probe x z` prints nearest street, corridor, inside/water at a point.

**Still open (not this defect):**

- Centraal Stationsplein shops (Burger King, AH to go x4, HEMA, Etos x2, Smullers x2, Bruna,
  Rituals) never draw: `gtamsRetailFronts` does not scan `C06_MASSES` (the station). Whether
  station shops should wear boards on the station facade is a user decision.
- The Mexican, H&M Dam 4, P&C Dam 20, McDonald's Nieuwendijk 212, The Boots Nieuwendijk 172: no
  qualifying >= 4.2 m facade on their own street within 6 m in the baked geometry.
- Four overlapping branded pairs (two boards on one wall), all pre-existing: AH/Geldmaat
  Nieuwmarkt, Bijenkorf/Bruna Dam 1, ICI Paris/KIKO, Eye Wish/KPN.
- 34 of 85 drawn anchors are emitted by two tiles (both pass the +-12 m window); identical geometry,
  pre-existing.


## Mirrored storefronts (2026-12-29)

**Symptom.** After the box-index fix, many newly visible shopfronts read backwards
("JAAKOLFEORP" for PROEFLOKAAL), joinery included.

**Root cause.** All storefront sites built the frame from the *edge direction*:
`facade(o, -t, -inward)`, with `inward` flipped when the footprint is clockwise
(`gtamsArea < 0`) but `t` not. On a clockwise footprint the frame came out left-handed, so the
board mirrored. The v=59 fix ("joinery built inside-out") was checked on base-unit footprints, and
those are almost all counter-clockwise (5 of 1485). About half the C-unit footprints are clockwise
(C03 89/262, C04 243/400, C05 30/42, C08 29/57, C09 28/34, C10 18/29), and most of those walls
were hidden by the box-index bug until now. Measured on `main`: 69 of 1803 drawn fronts mirrored.

**Fix.** `Kit::gtamsFrontRight(inward)` derives the right vector from the street normal,
`r = (-inward.y, inward.x)`, which is right-handed for any winding (`r x up == -inward`). It's used
at every storefront site. Occupancy checks (`spotTaken`, `gtamsRetailOwnsWall`) keep their old
key (`mid + t * w/2`), so every accept/reject decision is unchanged and only the drawn frame moves.
Measured: 0 mirrored frames in 2299 fronts; pure-Nieuwmarkt zone 1414 -> 1414.

**Rule.** Never build a `facade()` frame from an edge tangent. Take the street normal and call
`gtamsFrontRight`. `tools/harness` stubs `facade()` and counts any frame where `r x up != n`
(`mirrored frames` in `retail_audit` / `diff.sh`). It must stay 0.

## Hotels are buildings, not shopfronts (2026-12-29)

**User report.** Hotel Victoria showed up as a shop-style board, with a generic shop next to it on
the same building ("the full building is the hotel").

**Change.**
- The four station-front hotels (Victoria, Barbizon Palace, art'otel, The Exchange) now build the
  engine's dedicated hotel entrance, `Kit::hotelDoor`. That's the NYC asset: a canopy with the
  hotel's name, gold rails, two flagpoles, a red carpet and a vertical HOTEL blade sign, up to 9.5 m
  wide. They're registered in `inns()` after the six NYC inns, starting at `GTAMS_INN0 = 6` (NYC
  picks inns with a fixed `% 6`, so appending never re-deals them).
- A hotel owns its frontage (`gtamsHotelOwnsWall`). Random block fronts stay off every wall of the
  hotel's mass within 30 m of the entrance, and off walls of other masses that continue the facade
  (facing the same way, within 3 m of its line). OSM splits the Barbizon into a row of houses.
  Walls round the corner on a side street keep their shops.
- Coffeeshop name override no longer applies to hotel anchors.
- Measured: Victoria and art'otel have no generic fronts within 30 m. Pure-Nieuwmarkt zone is
  unchanged except The Exchange (base mass GTAMS#10 on Damrak), whose board became the entrance
  and whose neighbouring generic front was removed. That's allow-listed with reasons in
  `tools/harness/fronts_diff.py`.

**Rule.** A new hotel anchor gets an `inns()` entry in the same order as `HOTEL_NAMES` in
`fascias()`. Check it with `retail_audit` (`hotel entrances` count).

## Roadmap from the user (2026-12-29), in order, separate branch and commits per item

1. **Stationsplein bridge (done 2026-12-29, C03 baker merge).** C10 still has 10 candidate lane
   groups (`merge_parallel_decks` dry run), including 72–77 m merges to review against photos
   before enabling it in `bake_gtams_c10.py`. Base has 2 candidates that are deliberately
   untouched (Nieuwmarkt reference area). Original request: replace the fake, uncrossable deck west of Centraal with the real
   flat bridge: OSM way 38572026 (`name=Stationsplein`, `bridge=yes`, centroid (-184.6, -664.3)),
   plus the unnamed sibling decks 313316013, 1069648859, 1087004424, 1102692700, all in
   x[-196,-168] z[-676,-648]. It carries Stationsplein over the water towards Damrak and the city.
2. **More bikes**: more bike traffic and more parked bikes.
3. **Lively tourist areas**: crowds, stalls, restaurants and terraces. Reuse the NYC assets that
   fit (see ASSETS.md; there are more unlisted ones in `gtams.cpp`, e.g. `hotelDoor`, `lobby`,
   `bladeSign`, `flagpole`, canopies, docks).
4. **Weather**: changes more often, rains more often.
5. **More real Amsterdam shop variety** on the streets.
6. **Main hotels across the centre** at their real addresses, especially around Dam Square (use
   the hotel entrance above).
7. **Classic Dutch canal-house fronts** in the centre (gables, cornices, hoist beams). The outer
   areas can stay modern. This probably needs new procedural assets.
8. **Flagship buildings** (optional): Centraal, Dam Square / Royal Palace, Damrak / Rokin, Red
   Light District, Bloemenmarkt.
9. **Coffeeshops** are focal story destinations: reflect each real shop's name, brand and style,
   with dark tinted windows. Improve their look when touching fronts.
10. **Bike paths, roads, sidewalks are confused** (user screenshot, 2026-12-29): pedestrians walk
   in the red bike lane while the grey sidewalk beside it is empty, and bikes and walkers jam.
   Root-cause first: check whether the walk net / pedestrian lanes are generated on kind-1
   (cycle) ribbons, or whether sidewalk ribbons and cycle ribbons overlap in the bake. Then make
   bikes and pedestrians avoid obstacles locally (steer left/right around a blocker instead of
   stopping) so they never jam. Bikes and bike paths are crucial in Amsterdam: give them priority.
11. **No trees in thin alleys or small pathways** (seen between Rokin and Nieuwmarkt). Street
   life must use the way's own width, not the nearest way's (the v47 lesson), and skip stegen.
12. **Style pass for the main areas**: look up real reference photos and move colours and
   materials towards them (brick tones, paving, street furniture), keeping it realistic. Aim
   for recognisable, not 1:1 and not generic.
13. Follow-ups from the box-index work: station shops (C06), the five anchors with no qualifying
   facade, three overlapping branded pairs.

## Overlapping storefronts (flicker) — layout pass (2026-12-29)

**Symptom.** Shopfronts overlapped and flickered (z-fighting), e.g. a McDonald's board on top of
its neighbours.

**Measured cause** (`tools/harness` collision detector: two boards on the same wall plane, facing
the same way, overlapping spans). `main` had 72 collisions: 63 generic-on-branded, 9
branded-on-branded, 0 generic-on-generic. Generic fronts only avoided a 4 m circle around a
branded *anchor*, not the branded board's actual span, and branded boards never checked each
other.

**Fix** (`src/gtams/kit.inc`):
- `gtamsBrandLayout()`: one deterministic, map-wide layout of branded boards, computed once. A
  board keeps its exact place when that spot is free. If it would overlap an earlier board on the
  same wall plane, it slides along its own wall to the nearest free stretch (0.2 m gap, 0.15 m
  from corners), then narrows down to 4 m, else it's skipped. Every tile draws from this layout.
- `gtamsBrandSpanHits()`: a generic front that would overlap a branded board's span is refused.
  The branded board counts as that wall's front (slot and tile budget), so nothing else in the
  tile changes.
- Result: 72 -> 0 collisions; all 85 branded fronts still draw. In the pure-Nieuwmarkt zone the
  only changes are the 15 fronts that were colliding on `main`. `fronts_diff.py` allows
  collision fixes by rule and fails on any remaining board collision.

