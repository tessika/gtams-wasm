# GTAms Amsterdam asset inventory

Playable slice: Binnenstad + Nieuwmarkt / Lastage. English UI, story, and HUD. Dutch only on in-world plates, fascia, and vehicle lettering.

HUD fonts bake ASCII 32–126 only (`Hud::bake`, `src/gtams.cpp` ~73490). The euro sign cannot appear on the in-game HUD. In-game money uses `GTAMS_CUR` = `"EUR "`. The web shell already shows `€`.

Status values: **replace now** (done in this pass), **later**, **needs a decision**.

## Clarification questions

1. Taxi body: keep the current cream `0xe8e4dc`, or switch to a photographed Amsterdam fleet (black Mercedes, dark-blue TCA, or another operator)? SYS-01 says do not invent a fleet before photo reference.
2. Police roof lights: keep the current red + blue US light bar, or switch to Dutch blue-only?
3. Should slice 1 place hydrant plates, PostNL boxes, parking machines, and RVV C1/C2/C3 signs now, or only restyle unused meshes and paints?
4. Named coffeeshop fascias on OSM buildings: paint real names now on recycled windows, or wait for the facade pass (DEV SYS-05)?
5. Real trademarks already on fascia (HEMA, Albert Heijn, Jumbo, FEBO) plus this pass’s PostNL / GVB / KPN / Politie: keep real names, or switch to fictional Dutch names?
6. Brandweer and ambulance: there is no fire or ambulance vehicle kind. Add a later fleet from photo reference, or leave emergency services as police only?
7. Bus body: keep the current white city-bus mesh with GVB blinds, or restyle to GVB grey/blue when SYS-01 lands?
8. Nieuwmarkt restaurant canopy (`src/gtams/kit.inc` ~147): the sign is a blank white board. Which real restaurant name, if any, should go there?

## Inventory

| asset | where it is drawn | current look | Amsterdam replacement | status |
| --- | --- | --- | --- | --- |
| HUD cash prefix | `src/gtams.cpp` `GTAMS_CUR` L40; `Hud` cash ~74657; `money()` ~66459 | `EUR ` under GTAMS (not `$`) | Keep `EUR `. HUD cannot draw `€`. | replace now |
| HUD cash icon | `Hud` `IC_CASH` ~73698 | Letter `E` under GTAMS | Keep `E` (ASCII HUD). | replace now |
| Web jackpot / contracts | `web/index.html` | Already `€` | Unchanged. Cache `v=` not touched. | replace now |
| Speedo units | `Hud::dial` metric flag ~74804; label ~74859 | Was MPH in Amsterdam | Always metric; HUD reads KM/H | replace now |
| Dash cluster | `CarSigns` dials ~6350 | MPH / F | KM/H / C | replace now |
| Stats top speed | pause stats ~77933 | km/h under GTAMS | Already metric | replace now |
| Clock | HUD clock ~74640 | 24h under GTAMS | Keep 24h | replace now |
| Title / subtitle | `Hud::logo` ~77766; title subtitle ~77858 | GTAms + XXX + AMSTERDAM LIFESTYLE SIM | Already Amsterdam | replace now |
| Player shirt | `tXxx` ~7554; hero print ~32314 | Vertical red Amsterdam XXX | Already Amsterdam | replace now |
| Shop fascia | `fascias()` GTAMS branch ~11565; `gtamsShops` / `shopLite` in `kit.inc` ~562 | Dutch / chain names: BRUIN CAFE, HEMA, AH, Jumbo, FEBO | Already Amsterdam. No New York fascia text. | replace now |
| Street-name plates | `tGtamsPlate` ~11754; `gtamsStreetPlate` `kit.inc` ~726 | Dark blue `0x1a2744`, white caps | Already Amsterdam municipal style | replace now |
| Car licence plates | `CarSigns::plate` ~6245 | Yellow NL, blue NL band, `XX-000-X` / taxi `00-XXX-0` | Already Dutch | replace now |
| Taxi door lettering | `CarSigns::cabDoor` ~6380; parked `tCabDoor` ~7688 | AMSTERDAM TAXI, EUR fares | Keep. Medal now `1482` | replace now |
| Taxi body | `paintFor` ~37931 | Cream `0xe8e4dc`, not yellow | Keep cream until fleet photo refs | needs a decision |
| Taxi roof | `cabRoof` ~6402; `tTaxi` ~7732 | Was TLC number + OFF DUTY | TAXI / VRIJ (and BEZET on roof[1]) | replace now |
| Taxi ads | `cabAd` ~6417 | CLUB VELOUR 27TH; THE UNDERSTUDY | Rembrandtplein / Carré | replace now |
| Police door | `copDoor` ~6442 | Was large POLICE + NYPD blue subtitle | Large POLITIE, POLITIE AMSTERDAM, EENHEID CENTRUM 112, XXX shield | replace now |
| Police stripe | `CarBuild::police` ~35980 | Was NYPD blue band `0x173a8a` | Orange `0xf05a1a` + blue `0x12306e` bands | replace now |
| Police rear | `copRear` ~6465 | POLICE 0418 | POLITIE 0418 | replace now |
| Police heli / van | `LawSigns::paint` ~6523; heli talk ~63392 | POLICE / AIR 4 | POLITIE / LUCHT 1 | replace now |
| Police lights | `police()` light bar ~36022; `extras` ~37238 | Red + blue | Dutch blue-only vs keep | needs a decision |
| Parked police door paint | `tPoliceDoor` ~7734 | POLICE / DIAL 911 | POLITIE / BEL 112 | replace now |
| Police tape | `tPolice` ~7749 | POLICE LINE DO NOT CROSS | POLITIE NIET BETREDEN | replace now |
| Bus blinds | `busDest` / `busNum` ~6473 | GVB / Amsterdam dests | Already GVB. Dest `FIJNHALS` looks like a typo vs Flevopark | later |
| Bus body | `paintFor` white bus | White city bus | GVB grey/blue after SYS-01 photos | needs a decision |
| Bus ads | `busAd` ~6150 | ZIP COLA wake up New York; W 45 ST | GVB night line, wakker Amsterdam, KPN, Carré | replace now |
| Van liveries | `CarSigns::van` ~6194; `livery` | BIG APPLE, Hester St. Flowers, KOWALSKI NYC, Metro Dispatch | Sleuteldienst, Bloemenmarkt, Loodgieter Jansen, PostNL orange | replace now |
| Truck liveries | `CarSigns::truck` ~6075; `tTruck` ~7655 | Caruso / Hunts Point, Empire State, Keeping New York Cool, Arthur Avenue, DeLuca Brooklyn | Markt van Dam, Verhuizingen De Gracht, Polar Amsterdam, Bakkerij Vos, Groente van Dam | replace now |
| Truck rear | `truckRear` ~6505 | HOW'S MY DRIVING? | BEZORGING 0800-0200 | replace now |
| Vehicle names on HUD | `vehName` ~33851 | Yellow Cab, Police Interceptor, City Bus, Workhorse | Amsterdam Taxi, Politie, GVB Bus, Bestelbus | replace now |
| Remaining vehicle names | `VEH[]` ~33783 | Senator, Pico, Vesper, Bandit, Tamarack, Regent, Workhorse, Hauler | Fictional / European enough; SYS-01 fleet later | later |
| Bike / scooter plates | `BikeKit::tPlate` ~39510; `plate()` on sport / chopper / scooter | NEW YORK 47MC02 | Yellow NL moped plate `M-123-AB` | replace now |
| Dutch city bikes | `dutchBike` | No plate | Correct: omafiets has no US-style plate | replace now |
| Novelty plate | `Kit::tPlate` ~7775 | Was GTAms / AMSTERDAM novelty | Dutch yellow XX-000-X with NL band | replace now |
| Race plate | `BikeKit::tRace` ~39530 | 47 HELL'S KITCHEN | 47 NIEUWMARKT | replace now |
| Mailbox paint | `tMail` ~7675; `mailbox()` ~7836 | USPS blue, U.S. MAIL | PostNL orange | replace now |
| Mailbox placement | Manhattan `put(PR_MAILBOX…)`; not in `kit.inc` slice 1 | Not placed in slice 1 | Place PostNL boxes after furniture pass | later |
| Hydrant mesh | `hydrant()` ~7790 | US pillar hydrant | Amsterdam plate / short standpipe from street-look.md | later |
| Hydrant placement | Not in GTAMS dress | Absent in slice 1 | Place after decision 3 | needs a decision |
| Parking meter paint | `tMeter` ~7775; `tRates` ~11934; `tPark` ~11912 | EXPIRED 25c; $ parking; yellow PARK | P / BETAALD / euro rates / blue P | replace now |
| Parking meter mesh | `meter()` | US coin meter | Dutch betaald-parkeren machine | later |
| Meter placement | Not in GTAMS dress | Absent in slice 1 | Place after decision 3 | needs a decision |
| One-way sign | `tOneWay` ~7724 | US black ONE WAY | Blue RVV C3-style arrow, no English | replace now |
| Metro entrance | `tMetro` ~7671 | 47 Street, 2/5/9 | Nieuwmarkt 51/53/54 | replace now |
| Road signs on streets | GTAMS dress | No RVV signs placed | Place C1/C2/C3 from street-look.md | later |
| Billboard ads | `tAds` ~7405; `tBoards` ~11988 | NINTH AVE, WAKE UP NEW YORK, GOTHAM, $ lotto | Kalverstraat, Koningsdag, Wakker Amsterdam, AT5, Staatsloterij EUR | replace now |
| Billboard placement | Manhattan `billboard()`; not in slice 1 dress | Unplaced in GTAMS tiles | Place later if wanted | later |
| Newsboxes | `tNews` ~7578 | THE DAILY BLOCK, BOROUGH NEWS | Het Parool, AT5, Metro, Volkskrant | replace now |
| News ticker / screens | `words()` ~4713 | Subway $1.50, Hudson Bridge, Midtown Live | GVB, Nieuwmarkt markt, AT5, AEX names | replace now |
| Horizon sky | cubemap shader ~1484 | Midtown tower band | Low gable / canal-house band | replace now |
| Graffiti tags | `tTags` ~7521 | SK8 NYC | SK8 AMS | replace now |
| Graffiti mural | `tGraf` ~7243 | ORCHARD / NYC | NIEUWMR / AMS | replace now |
| Chalk | `tChalk` ~7495 | i <3 orchard st | i <3 nieuwmarkt | replace now |
| Shop window prices | `paintWindows` ~9699–10002 | HEROS $4.50, $1.50 A SLICE, etc. | EUR broodje / pizza / kapper prices. GTAMS shops use `M_SHOPWIN`, so these paints are boot-only unless a window path uses them | replace now |
| Dollar shop fascias | Manhattan `fascias()` `#else` | CHECKS CASHED, NYC gifts | Unused in GTAMS (`#if GTAMS` Dutch table) | later |
| Hot-dog cart | `tHot` ~7688; `tMenu` ~7595 | HOT DOGS PRETZELS, KNISH | KROKET FRITES, euro snack prices. Carts not placed in slice 1 | replace now |
| Food hint | pickup hint ~69983 | E: hot dog, $3 | E: kroket, EUR 3 | replace now |
| Spray-shop hint | ~69818 | $150 | `EUR 150` | replace now |
| Sandbox cash banners | `Sandbox::collectCrate` / near miss / drift / Saher ~78402 | +$250, +$40, +$ CASH | `+EUR ` via `GTAMS_CUR` | replace now |
| Replay damage tag | ~66889 | Checked `tag[0]=='$'` | Checks `EUR ` prefix | replace now |
| Crowd NYC barks | `SAY(L_*)` ~52783 | 911, New York, Midtown, MetroCard, Hudson, Page Six | 112, Amsterdam, metro, OV-chipkaart, canal, Telegraaf | replace now |
| Remaining crowd English | same tables | NYC swagger / bucks / bagel / eight million | Full rewrite of generic NYC voice | later |
| Radio talk | `chatter()` ~45150 | bagel, hydrants, steam, hot dog man | stroopwafel, IJtunnel, kroket, canal | replace now |
| Radio station names | `ST_NAME` ~44142 | CRATE 93.7, MIRRORBALL, GUTTER RADIO | Generic fictional dials, not NYC city names | later |
| News / radio HUD dispatch | police dispatch English | English | English HUD is allowed | later |
| Coffeeshop fascias | `shops.inc` map table; SYS-05 | Recycled shop windows, generic Dutch fascia, no coffeeshop names on buildings | Named fronts after facade pass | needs a decision |
| Coffeeshop named “New York” | `data/gtams/shops/new-york.json` | Real Amsterdam shop name | Not an NYC leftover | later |
| Restaurant canopy sign | `kit.inc` ~147 | Blank white board on Nieuwmarkt | Real name after decision 8 | needs a decision |
| Brandweer / ambulance | no vehicle kind | Absent | Later fleet | needs a decision |
| Trams / boats | locked slice rule | Not playable | Wait | later |
| US flag | `tFlag` ~7510 | Stars and stripes | Unplaced in slice 1 | later |
| Ghost signs / mural 2002 | `tGhost`, `tMural`, `tBanner` | HOROWITZ, BLOCK PARTY '02 | Unplaced in slice 1 | later |
| US parking / avenue blades | `paintCity` avenue names, BROADWAY | Manhattan blades | Unplaced in GTAMS tiles | later |
| Saher cameras | sandbox traps | Saudi leftover, not NYC | Not this pass | later |
| README | `README.md` | GRIDLOCK '02 New York | GTAms Amsterdam Lifestyle Sim | replace now |
| DEV notes | `DEV.md` process log | Partial Amsterdam notes | Asset pass + inventory path | replace now |
| Header comment | `src/gtams.cpp` L1 | Midtown Manhattan 2002 | Nieuwmarkt / politie / roadie jobs | replace now |
| File header Midtown comments | many Manhattan comments | Comments only | Not player-visible | later |
| Locked systems | bikes, driving, parking loops, canal/quay/ladders, controls, `web/sw.js`, cache `v=` | Recently changed | Do not edit | later |

## This pass

Restyles stay in procedural paint, liveries, HUD strings, and leftover NYC copy. No new meshes, textures, or asset files. WASM was not compiled here.
