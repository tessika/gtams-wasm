# DEV-RETAIL — retail placement stage tracker

One row per street block. Stage: 0 = skeleton shell, 1 = street-dressed,
2 = shops/fronts added, 3 = landmark/custom detail.

**State at interrupt: build GREEN, cache `gtams-v51` (`web/sw.js` + `web/index.html`
both bumped, `DEV.md` logged), `src/gtams/retail.inc` = 70 rows, 65 operating
(status 0), 2 ambiguous (status 2), 0 deferred-failed. HOLD — do not resume
without the parent thread's go-ahead.**

## Data pipeline (do not hand-edit `src/gtams/retail.inc`)
- `data/gtams/retail_placements.json` — the proposal list. `"keep": true` rows are
  research-verified and pass through verbatim (they keep original status/coverage);
  everything else is gated by `tools/gtams_place.py`: corridor >= 6.2 m, baked
  mass snap <= 18 m, live MAP bounds (`MAP_X0 -470 / X1 320 / Z0 -800 / Z1 360`),
  per-street chain limits (`PER_STREET_LIMIT`). Failed rows stay in the table at
  `status 2` (deferred, never drawn, never on the minimap) so research is not lost.
- `python3 tools/gtams_place.py` regenerates `src/gtams/retail.inc` and prints
  every placement/deferral with its reason.
- `python3 tools/gtams_candidates.py "<street>"` lists valid placement spots along
  a baked carriageway: metre-along-street, x/z, corridor width, mass distance.
- Brand → fascia mapping lives in `gtamsRetailFascia` (`src/gtams/kit.inc`,
  ~line 649) and the fascia table in `src/gtams.cpp` (`fascias()`, ~line 11566).
  **A brand with no fascia entry renders NOTHING.** New named venues must be
  aliased to a generic trade fascia there (pattern already in place for the
  brown cafés → BRUIN CAFE, lunchrooms → EETCAFE, souvenirs → SOUVENIRS).
- Build + cache loop: `./build.sh wasm`, then bump `CACHE_NAME` in `web/sw.js`
  and the two `?v=` strings in `web/index.html`. Current: **v51**.

## Blocks completed

| Street | Metre range | Stage | What was placed (real addresses) | Still missing / next |
|---|---|---|---|---|
| Nieuwmarkt (east + south rows) | 0–90 | 2 | Albert Heijn (Nieuwmarkt 18), Amazing Oriental (27), Geldmaat (20), 't Loosje brown café (32), Café Fonteyn (13–15) | none critical; west row deferred below |
| Nieuwmarkt (west row) | 90–135 | 1 | nothing new — most points fail the 18 m mass snap (open square geometry) | needs C-03 bake or manual mass tweak; deprioritise |
| Warmoesstraat SE end (Zeedijk corner) | 0–90 | 2 | SPAR city (98H), Café Internationaal (Warmoesstraat 1, snapped to x=-91.3, z=-357.4 — the baked way ends ~10 m before the real corner), Kesting Goodies (55A), Café Hill Street Blues (52A) | mid-street cafés The Tribe (79), Caffè Italia (93) below |
| Warmoesstraat NW end | 90–225 | 2 | Dirty Dick's (86), Caffè Italia (93) | Dirck III at 157 is permanently closed in reality — do NOT re-add; check OSM for its successor tenant |
| Damrak (mid) | 0–200 | 2 | Jumbo City (28–30), Primark (77), KFC (87), AH to go (89), McDonald's seed row (Damrak 8) — all pre-existing seed rows now rendering because the corridor is wide | a FEBO on Damrak proper, a bookshop (Bruna is inside Bijenkorf, already placed) |
| Damstraat | 0–120 | 2 | Star Souvenirs (Damstraat 6) | bank/ATM, coffeeshop, sandwich shop; street is only ~134 m baked |
| Beursplein | 0–100 | 2 | Bistro Berlage (Beursplein 1, Beurs van Berlage grand café) | lunchroom on the west edge (mass snaps are poor mid-square) |
| Beursstraat | 0–115 | 2 | Café Keffer (Beursstraat 1) | 1–2 more food & drink; coffeeshops belong to shops.inc, not retail |
| Oudezijds Voorburgwal N (De Wallen) | 0–120 | 2 | FEBO (33), Café Emmelot (52), De Regent (2A) | Stroopwafel originals / proeflokaal further south — see next |
| Kloveniersburgwal | 90–110 | 2 | Café de Engelbewaarder (59-H) | more waterside venues along 110–160 where corridor is 40–63 m |

## Deferred / do-not-touch list
- `rituals-dam-1`, `rituals-kalverstraat-73` — status 2 (ambiguous) from the seed
  table. Leave as-is unless new evidence.
- Zeedijk (In 't Aepjen, Zeedijk 1): **Zeedijk is not baked as a named way** in
  any of base/C-01/C-02/C-03 data, so the entry cannot be placed. Owned by the
  C-03 bake pass. The `hema-centraal-ruijterkade-42a` and Smullers stationsplein
  rows are outside live bounds and correctly deferred by MAP checks.
- All Nieuwendijk / Kalverstraat / Rokin / Spui seed rows: those streets are NOT
  baked yet (checked: names absent from all four way tables). They stay in the
  table with `coverage 2/3` and will light up when the west strips bake.

## Exact next step for the resuming agent
1. **Oudezijds Voorburgwal south run, metres 120–240** (from x≈-104, z≈-340
   toward the Amstel): scan with `tools/gtams_candidates.py "Oudezijds Voorburgwal"`,
   then research real venues for that stretch (proeflokaal, stroopwafel shop,
   pancake house, brown café) and add proposals with `keep: false`. The north
   run is done; this is the largest remaining food-and-drink gap in the detailed
   core.
2. After each block: `python3 tools/gtams_place.py` → `./build.sh wasm` → bump
   cache v51→v52 (sw.js + both index.html strings) → log in `DEV.md` → update
   this table → verify with the audit overlay (`Module._wasm_toggle_audit()`
   from the console — the M-key binding does NOT exist; DEV.md v50 entry says
   it is console-only by design).
3. Hard rules: never weaken the 6.2 m corridor gate; alleys stay plain brick;
   never two of the same chain on one street (`PER_STREET_LIMIT`); new brand
   names need a fascia entry or alias first or they render nothing.