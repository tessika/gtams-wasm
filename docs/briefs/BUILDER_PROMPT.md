# Builder prompt template

For the maintainer. To schedule a builder, pick the next strip from `docs/briefs/ROUTE.md` and give the agent
exactly this, nothing else:

> You extend the map of GTAms, an Amsterdam city game, by ONE strip. Clone https://github.com/tessika/gtams-wasm
> (or use the clone you were given), `cd` into it, and run
> `python3 tools/new_strip.py start C16 --strip -1040 -880 -800 -400 --area "Brouwersgracht"`.
> It prints a workspace. Go there, open `docs/briefs/C-16.md` and do its steps in order. Work only in that
> workspace. Finish by opening ONE pull request. Never merge it.

`new_strip.py` fills everything below the marker into the strip's own brief. One builder, one strip, one
workspace, one PR. (Pull requests are for outside builders. The maintainers push to `main` directly.) The PR is judged by `.github/workflows/map-checks.yml`, then by a person.

<!-- TEMPLATE -->
# C-{NN}: {AREA}

You add one strip of real Amsterdam: x [{X0}, {X1}], z [{Z0}, {Z1}] (metres from the Waag, x east, z SOUTH). It joins
the built city along {SEAMS}.

- Workspace: `{WORKSPACE}`, branch `city/{unit}`. Never work in, or write to, any other directory.
- The scripts do the hard parts. When a script stops with an error, read the message and do what it says. Do not
  edit around it.

## The five rules

1. **Never touch what is built.** No change to any other `c??_data.inc`, `c??_kit.inc`, `c??_sources.json` or to
   Nieuwmarkt. You only ADD.
2. **Never hand-edit generated files** (`*_data.inc`, `retail.inc`, `*_sources.json`). Fix the input, run the tool again.
3. **Connections come first**: streets, paths and bridges must continue across every seam before you look at anything else.
4. **Real places only.** Every street, shop, hotel and coffeeshop comes from OpenStreetMap or a source you cite. If you
   cannot verify it, leave it out and say so.
5. **Pull request only.** Never push to `main`, never merge, never commit `web/`. No mention of AI in commits or the PR.

## Steps

Do them in order. After each one, compare with "Good" before going on.

### 1. Check where you are
```sh
pwd && git branch --show-current && git status --short
```
Good: `{WORKSPACE}`, `city/{unit}`, and only new files with `{unit}` or `C-{NN}` in the name.

### 2. Bake the strip
```sh
python3 tools/bake_gtams_{unit}.py 2>&1 | tail -20
```
Good: it ends with counts (ways, bridges, waters, masses) and an audit of `0`. It fetches OpenStreetMap once and keeps it in
`data/gtams/{unit}_osm.json`. If the fetch fails, wait a minute and repeat. Example of a good result (C-33): `ways 321
bridges 9 waters 6 masses 572`, audit 0.

### 3. Hook it into the engine
```sh
python3 tools/new_strip.py hook {UNIT}
```
Good: `hooked {UNIT} in slot N`. It makes every engine edit. Do not edit `gtams.cpp` or `query.inc` by hand.

### 4. Connections first
```sh
python3 tools/check_map_pr.py
```
Read every `FAIL connections`, `FAIL water` and `FAIL bridges` line and fix those before anything else.

| Line | Meaning | What to do |
| --- | --- | --- |
| `reaches the seam ... nothing continues on the new side` | a street of the built city stops at your edge | Look the street up in `data/gtams/{unit}_osm.json` by name. In the bake log see if it was skipped, and why. Usually its `highway` type is missing from `STREET_W` in your baker: add it, bake again. |
| `... nothing continues on the old side` | your street has no other half | The built side is not yours to change. List it in the PR under "Open". |
| `runs N m over open water` | a missing bridge, or water that is not there | Look at that spot on openstreetmap.org. A real bridge: check its `bridge` tag is accepted by the baker. |
| `OSM bridge ... has no deck` | the baker did not take a real bridge | Same as above. |
| `runs through a building` | a street under or through a house | Look it up: a passage (`tunnel=building_passage`) must stay open. Never delete the street. |
| `stands on ... of a built zone` | a building baked twice | Report it in the PR if the scripts did not avoid it. |

Good: `0 failures`. A FAIL you cannot fix in three tries: stop trying, keep the honest result, describe it in the PR.

Commit:
```sh
git add -A && git commit -m "C-{NN}: bake {AREA}: streets, bridges, water, buildings"
```

### 5. Real places
Add, for places inside your strip only (`MAP_EXTEND.md` §8 is the worked example for a shop, §8.1 for hotels):
- **Coffeeshops** need nothing: the table already covers the city. List the ones in your strip in the PR.
- **Major hotels and shops**: 3 to 10 rows at the end of `data/gtams/retail_placements.json` (copy an existing row; address and
  coordinates from OSM), then `python3 tools/gtams_place.py`.
- **Metro stations**: a row in the table in `src/gtams/metro_kit.inc` for each `railway=subway_entrance`.
- **Fast travel**: one row at the end of `GTAMS_TRAVEL` in `src/gtams/travel.inc` for your best known place.

Do not model landmarks. Name the ones worth modelling in the PR, with a photo link. Commit: `C-{NN}: real places in {AREA}`.

### 6. The full check
```sh
python3 tools/check_map_pr.py && tools/harness/run.sh   # about 4 minutes; needs clang on a Mac or em++ and node elsewhere
em++ -std=c++17 -fsyntax-only -Wno-deprecated-declarations src/gtams.cpp
```
Good: `0 failures`; `must-draw missing: 0; overlapping boards: 0; mirrored frames: 0; facing into a building: 0`; `routes ... failed 0`;
every query `0 differ`; `dead ends` not higher than in `MAP_EXTEND.md` §11.1.

### 7. Look at it
Only if you can build (`em++` and Chrome present); otherwise write "not looked at in the browser" in the PR.
```sh
WEB_OUT=$PWD/tmp/web ./build.sh wasm && (cd tmp/web && python3 -m http.server {PORT} &)
node tools/shots/shot.mjs /tmp/{unit} X,Z,0 X,Z,1.6 --width 320 --url http://127.0.0.1:{PORT}/index.html
```
Take one shot at each seam, one canal, one street. Look for: a street that ends in nothing, holes in the ground, a building across
a street, a floating or sunken bridge, railings across a road. Stop the server when done (`kill` the one you started, no other).

### 8. The pull request
```sh
git push -u origin city/{unit}
gh pr create --base main --title "C-{NN}: {AREA}" --body-file /tmp/{unit}-pr.md
```
The body, all sections, with real output pasted in:
```
## What changed        one strip, x [{X0}, {X1}] z [{Z0}, {Z1}]: N streets, N bridges, N buildings
## Checks              the last lines of check_map_pr.py and run.sh, pasted
## Real places         each hotel, shop, station: name, address, source
## Test spots          3 to 5 as x, z with what to look at (each seam, a canal, the main square)
## Open                every WARN explained; every FAIL left; streets the old side does not continue; landmarks worth modelling
```
Then wait for the "Map checks" on the PR (`gh pr checks --watch`). Red: fix it on the same branch and push again. Green: stop. A person
reviews and merges. Do not start another strip.

## If you are unsure
- Not sure a thing is real: leave it out, write it under Open.
- Not sure you may change a file: you may not.
- A script says "tell the maintainer": stop, write its message in the PR, open the PR as a draft (`--draft`).
- Never report a check as passed if you did not run it.
