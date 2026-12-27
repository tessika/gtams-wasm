# GTAms classic chain fronts — live MAP west to Damstraat / Damrak mid

Research for D-01. English notes. Dutch brand names stay Dutch. This file does not place meshes. The parent integrates.

Origin: De Waag `52.37273788629033 N, 4.900350012096773 E`. Projection matches `tools/bake_gtams_a01.py`. `x` east, `z` south.

Current map bounds: `MAP -400..320 / -340..360`.

Parent paint rule: operating rows whose coordinates sit inside live MAP and within 18 m of a baked building mass. Fascia names available include Albert Heijn, Jumbo, Etos, Kruidvat, Gall & Gall, Amazing Oriental, SPAR city, HEMA, RITUALS, FEBO, Geldmaat, McDonald's, KFC, AH to go, Jumbo City, Burger King, Holland & Barrett, Bruna, Primera, de Bijenkorf, C&A.

## Counts

- Recorded operating or ambiguous fronts: **57**
- Inside current bounds: **7**
- Around the current slice, just outside MAP: **7**
- Next west/north growth toward Damrak, Dam and Centraal: **39**
- Later south on Kalverstraat / Spui: **4**
- Former or unverified, not paint targets: **5**

Inside the live MAP the square still has Albert Heijn Nieuwmarkt 18 and Amazing Oriental Nieuwmarkt 27. SPAR city Warmoesstraat 98H and FEBO Oudezijds Voorburgwal stay inside. The west grow to `MAP_X0=-400` also brings Kruidvat Nieuwendijk 160 and Primark Damrak 77 inside the coordinate box. Those two still wait for Nieuwendijk / west-Damrak mass. Jumbo, Kruidvat, Etos and Gall & Gall on Jodenbreestraat sit just south of `MAP_Z1`. No McDonald's sits inside the live MAP.

Parent-ready fronts, meaning operating, inside MAP, named fascia, and a baked mass within 18 m: Albert Heijn Nieuwmarkt 18, Amazing Oriental Nieuwmarkt 27, Geldmaat Nieuwmarkt 20, SPAR city Warmoesstraat 98H, FEBO Oudezijds Voorburgwal. Geldmaat is an ATM lobby. FEBO still has the 33 / 35 numbering question.

## Nearest to Nieuwmarkt

Straight-line distance from De Waag / Nieuwmarkt origin. Rechecked 27 December 2026 against official pages, OSM and PDOK.

| Brand | Nearest front | Local x,z | Distance | Inside current MAP |
| --- | --- | --- | --- | --- |
| Albert Heijn | Nieuwmarkt 18, 1012 CR Amsterdam | -42.2, 5.5 | 42.6 m | yes |
| Kruidvat | Jodenbreestraat 96B, 1011 NS Amsterdam | 149.7, 435.3 | 460.3 m | no |
| Jumbo | Jodenbreestraat 11, 1011 NG Amsterdam | 162.1, 394.7 | 426.7 m | no |
| McDonald's | Damrak 92, 1012 LP Amsterdam | -454.1, -118.7 | 469.4 m | no |

Kruidvat Nieuwendijk 160 is closer in the west grow than a Dam front, but still farther from De Waag than Jodenbreestraat 96B. Jumbo City Damrak 28-30 is the nearest Jumbo on Damrak, still north of `MAP_Z0`. McDonald's Damrak 92 remains the nearest McDonald's and still sits about 54 m west of `MAP_X0=-400`.

## Fascia

Copy fascia colours and sign text from `data/gtams/street-look.md` where that file names the brand. Brands missing from that table are marked in the JSON `fascia_source` field.

Current look defaults:

- Albert Heijn: blue and white; `Albert Heijn` or `AH`
- Jumbo / Jumbo City: yellow on black / yellow
- Etos: mixed generations; current mark is script `Etos` on a dark rounded square
- Kruidvat: red oval wordmark, yellow flashes
- Gall & Gall: orange and grey unless a newer dark shopfront is chosen
- SPAR city: green SPAR mark
- HEMA: red rectangle, white `HEMA`
- Rituals: black / off-white / brass; sign `RITUALS`
- FEBO: white with a red edge since 2015
- Amazing Oriental: red/gold or dark, Latin and Chinese
- Geldmaat: yellow/blue cash lobby
- Primark: not in street-look.md and not in the current parent fascia list

## Current slice

These coordinates sit inside live MAP `-400..320 / -340..360`.

| Brand | Address | x | z | In MAP | Coverage | Sign | Clarification |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Albert Heijn | Nieuwmarkt 18, 1012 CR Amsterdam | -42.2 | 5.5 | yes | current_slice | Albert Heijn or AH | Official ah.nl page still operating 27 Dec 2026. Mass within 18 m. |
| Amazing Oriental | Nieuwmarkt 27, 1011 JS Amsterdam | -8.7 | 81.3 | yes | current_slice | Amazing Oriental | Mass within 18 m. |
| Geldmaat | Nieuwmarkt 20, 1012 CR Amsterdam | -45.2 | 10.5 | yes | current_slice | Geldmaat | Cash-machine lobby, not a walk-in shop. OSM maps several ATM nodes on the same front. |
| SPAR city | Warmoesstraat 98H, 1012 JH Amsterdam | -243.5 | -193.8 | yes | current_slice | SPAR city | Official SPAR page still operating. Mass within 18 m. |
| FEBO | Oudezijds Voorburgwal 33, 1012 EJ Amsterdam | -48.7 | -209.5 | yes | current_slice | FEBO | FEBO’s own site uses Oudezijds Voorburgwal 33, open since 1987. OSM and PDOK place the front at number 35. Same short stretch; do not paint two FEBO walls. |
| Kruidvat | Nieuwendijk 160, 1012 MS Amsterdam | -387.3 | -296.2 | yes | current_slice | Kruidvat | Coordinates now inside MAP. Nearest baked mass is about 51 m away. Nieuwendijk is not in the street skeleton. Do not paint until that street and mass grow. Official Kruidvat newsroom: moved here 13 December 2026. |
| Primark | Damrak 77, 1012 LM Amsterdam | -388.0 | -203.9 | yes | current_slice | Primark | Coordinates now inside MAP. Official Primark page still operating. Nearest baked mass is Beurs van Berlage across Damrak, about 16.7 m. Do not snap Primark onto Berlage. Parent fascia list has no Primark board. Wait for the west Damrak / Nieuwendijk wall. |

## Around the current slice

These fronts sit just outside the current MAP, mostly on Jodenbreestraat. `MAP_Z1` stayed 360, so the south cluster did not enter the live MAP.

| Brand | Address | x | z | In MAP | Coverage | Sign | Clarification |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Jumbo | Jodenbreestraat 11, 1011 NG Amsterdam | 162.1 | 394.7 | no | around_slice | Jumbo | Official jumbo.com page still operating. Closest Jumbo to Nieuwmarkt. |
| Etos | Jodenbreestraat 13, 1011 NG Amsterdam | 169.1 | 399.3 | no | around_slice | Etos | Official etos.nl page still operating. |
| Albert Heijn | Jodenbreestraat 21, 1011 NH Amsterdam | 225.6 | 433.1 | no | around_slice | Albert Heijn or AH | Official ah.nl page still operating. Next to Gall & Gall 23. |
| Gall & Gall | Jodenbreestraat 23, 1011 NH Amsterdam | 235.6 | 438.2 | no | around_slice | Gall & Gall | Official gall.nl page still operating. |
| Kruidvat | Jodenbreestraat 96B, 1011 NS Amsterdam | 149.7 | 435.3 | no | around_slice | Kruidvat | BAG/PDOK returns Jodenbreestraat 96, not 96B. Use the OSM shop node for the front. Closest Kruidvat to Nieuwmarkt. |
| Albert Heijn | Oosterdokskade 65, 1011 DL Amsterdam | 436.2 | -372.8 | no | around_slice | Albert Heijn or AH | East and slightly north of current MAP. |
| Primera | Waterlooplein 169, 1011 PG Amsterdam | 142.0 | 477.3 | no | around_slice | Primera | Official primera.nl list still names Waterlooplein. No Primera sits on Damstraat, Beursplein or Damrak. |

## Next west/north growth toward Damrak and Dam

Dam is about `x=-487, z=-40`. Damrak runs north from Dam toward Centraal. C-01 baked Damstraat, Beursplein and Damrak mid inside the new west strip. Dam Square, the Damstraat mouth, Nieuwendijk, and Damrak south of about `z=-65` stay out. Nieuwendijk is still not in the baked street skeleton.

Damstraat itself carries no classic chain from the fascia list. OSM and directory checks on 27 December 2026 found souvenirs, snacks, cheese, bakery, bike rental and Dam Apotheek. Do not invent an Albert Heijn, Kruidvat, Jumbo or McDonald's on Damstraat.

| Brand | Address | x | z | In MAP | Coverage | Sign | Clarification |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Jumbo City | Damrak 28-30, 1012 LJ Amsterdam | -243.4 | -384.9 | no | next_west_north | Jumbo City | Official jumbo.com page still operating. About 45 m north of MAP_Z0=-340. |
| McDonald's | Damrak 8, 1012 LG Amsterdam | -182.4 | -462.6 | no | next_west_north | McDonald's | North Damrak toward Centraal. |
| McDonald's | Nieuwendijk 70, 1012 MP Amsterdam | -265.8 | -503.3 | no | next_west_north | McDonald's | Nieuwendijk, not yet in the street skeleton. |
| McDonald's | Damrak 92, 1012 LP Amsterdam | -454.1 | -118.7 | no | next_west_north | McDonald's | Closest McDonald's to Nieuwmarkt. Official page still operating. About 54 m west of MAP_X0. |
| McDonald's | Nieuwendijk 212, 1012 MX Amsterdam | -511.7 | -127.4 | no | next_west_north | McDonald's | Near the Dam end of Nieuwendijk. |
| AH to go | Damrak 89, 1012 LP Amsterdam | -444.7 | -129.9 | no | next_west_north | AH to go | Official ah.nl page still operating. Next to McDonald's Damrak 92. |
| KFC | Damrak 87, 1012 LP Amsterdam | -432.3 | -142.9 | no | next_west_north | KFC | KFC order page still lists Damrak 87-88. |
| FEBO | Nieuwendijk 50, 1012 MN Amsterdam | -310.1 | -569.7 | no | next_west_north | FEBO | Toward Centraal on Nieuwendijk. |
| FEBO | Nieuwendijk 220, 1012 MX Amsterdam | -522.1 | -110.3 | no | next_west_north | FEBO | Official febo.nl page still operating. |
| Etos | Nieuwendijk 67-71, 1012 MB Amsterdam | -242.2 | -496.3 | no | next_west_north | Etos | Official Etos address is 67-71. PDOK has Nieuwendijk 71; number 67 is missing as a separate BAG point. |
| HEMA | Nieuwendijk 174-176, 1012 MT Amsterdam | -413.5 | -259.8 | no | next_west_north | HEMA | Official HEMA page still operating. About 14 m west of MAP_X0. Nearest baked mass about 33 m. |
| AH to go | Nieuwendijk 182, 1012 MV Amsterdam | -435.1 | -236.8 | no | next_west_north | AH to go | Official ah.nl page still operating. Next to Etos 182-184. |
| Etos | Nieuwendijk 182-184, 1012 MV Amsterdam | -440.7 | -229.3 | no | next_west_north | Etos | Official etos.nl page still operating. |
| Burger King | Nieuwendijk 218, 1012 MX Amsterdam | -519.1 | -116.3 | no | next_west_north | Burger King | Beside FEBO 220 and McDonald's 212. |
| Holland & Barrett | Nieuwendijk 106-H, 1012 MR Amsterdam | -284.1 | -422.9 | no | next_west_north | Holland & Barrett | North of MAP_Z0. |
| Albert Heijn | Prins Hendrikkade 20, 1012 TL Amsterdam | -304.0 | -638.7 | no | next_west_north | Albert Heijn or AH | OSM shop node and PDOK address point differ by about 20 m. Use the OSM front unless a facade pass snaps to BAG. |
| Albert Heijn | Nieuwezijds Voorburgwal 226, 1012 RR Amsterdam | -688.2 | -11.5 | no | next_west_north | Albert Heijn or AH | West of Dam. Same block as Etos and Gall & Gall 226A. |
| Etos | Nieuwezijds Voorburgwal 226A, 1012 RR Amsterdam | -687.5 | 0.6 | no | next_west_north | Etos | Official address is 226A. PDOK returns Nieuwezijds Voorburgwal 226. Use the OSM shop node. |
| Gall & Gall | Nieuwezijds Voorburgwal 226A, 1012 RR Amsterdam | -687.2 | 4.9 | no | next_west_north | Gall & Gall | Gall & Gall and Etos both use 226A. Neighbouring fronts, not one shop. |
| De Bijenkorf | Dam 1, 1012 JS Amsterdam | -436.4 | -68.0 | no | next_west_north | de Bijenkorf | Official site still lists Dam 1. About 36 m west of MAP_X0. Dam Square is unbuilt. |
| Bruna | Dam 1 (in de Bijenkorf), 1012 JS Amsterdam | -433.1 | -60.0 | no | next_west_north | Bruna | Inside De Bijenkorf, not a separate street fascia. Official bruna.nl still listed hours on 27 Dec 2026. |
| Rituals | Dam 1, 1012 JS Amsterdam | -451.7 | -61.7 | no | next_west_north | RITUALS | Third-party hours still list Dam 1. Official rituals.com finder on 27 Dec 2026 listed House of Rituals Spui 10, Stationsplein 39C and Utrechtsestraat 84, not Dam 1. Confirm before painting. |
| McDonald's | Kalverstraat 45-47, 1012 NZ Amsterdam | -568.1 | 174.1 | no | next_west_north | McDonald's | First Kalverstraat stretch south of Dam. |
| Holland & Barrett | Kalverstraat 10, 1012 PC Amsterdam | -574.0 | 48.1 | no | next_west_north | Holland & Barrett | Dam end of Kalverstraat. |
| C&A | Kalverstraat 114-118, 1012 PK Amsterdam | -620.3 | 313.8 | no | next_west_north | C&A | C&A left Damrak for Kalverstraat around 2022. |
| SPAR city | Rokin 113, 1012 KP Amsterdam | -516.9 | 356.8 | no | next_west_north | SPAR city | West of current MAP, almost on MAP_Z1. |
| HEMA | De Ruijterkade 42A, 1012 AA Amsterdam | 84.4 | -755.7 | no | next_west_north | HEMA | Station shop. OSM node and PDOK 42A differ by about 30 m. |
| Rituals | Stationsplein 39C, 1012 AB Amsterdam | -46.3 | -689.8 | no | next_west_north | RITUALS | Official address Stationsplein 39C. OSM still uses 41B-C. Station interior. |
| Etos | Stationsplein 35L, 1012 AB Amsterdam | 47.4 | -719.7 | no | next_west_north | Etos | Station Etos. |
| Etos | Stationsplein 45L, 1012 AB Amsterdam | -38.4 | -773.2 | no | next_west_north | Etos | West-tunnel station Etos. |
| Burger King | Stationsplein 5, 1012 AB Amsterdam | -36.2 | -664.5 | no | next_west_north | Burger King | PDOK Stationsplein 5 did not match the OSM shop node. Use OSM until a station survey. |
| Smullers | Stationsplein 45E, 1012 AB Amsterdam | -56.1 | -737.0 | no | next_west_north | Smullers | Station interior. |
| Smullers | Stationsplein 35D, 1012 AB Amsterdam | 16.9 | -674.6 | no | next_west_north | Smullers | Station interior. |
| Bruna | De Ruijterkade 42B, 1012 AA Amsterdam | 106.4 | -742.8 | no | next_west_north | Bruna | Station shop. |
| AH to go | Stationsplein 7, 1012 AB Amsterdam | 70.0 | -593.3 | no | next_west_north | AH to go | Added this pass. Official ah.nl page operating. OSM and PDOK Stationsplein 7 differ by about 50 m. Use OSM until a station survey. |
| AH to go | Stationsplein 13A, 1012 AB Amsterdam | -16.3 | -558.5 | no | next_west_north | AH to go | Added this pass. Official ah.nl page operating. Station BAG points are messy; use OSM. |
| AH to go | Stationsplein 37L, 1012 AB Amsterdam | 27.8 | -731.1 | no | next_west_north | AH to go | Added this pass. Official ah.nl address is Stationsplein 37 ML. OSM uses 37L. |
| AH to go | Stationsplein 45F, 1012 AB Amsterdam | -53.4 | -741.1 | no | next_west_north | AH to go | Added this pass. Official ah.nl page operating. OSM and PDOK agree within about 11 m. |
| Rituals | Kalverstraat 73, 1012 NZ Amsterdam | -588.6 | 249.2 | no | next_west_north | RITUALS | Third-party directories still list Kalverstraat 73. Official rituals.com finder on 27 Dec 2026 did not. Confirm before painting. |

## Later south: Kalverstraat and Spui

street-look.md names HEMA, Rituals and Kruidvat on Kalverstraat. Those fronts sit south of `MAP_Z1` and wait for a later south growth.

| Brand | Address | x | z | In MAP | Coverage | Sign | Clarification |
| --- | --- | --- | --- | --- | --- | --- | --- |
| HEMA | Kalverstraat 212, 1012 XH Amsterdam | -568.1 | 598.2 | no | later_south | HEMA | HEMA Kalverpassage. BAG/PDOK did not return number 212. Front may sit in the Kalverpassage, not as a plain street fascia. |
| Kruidvat | Kalverstraat 226, 1012 XJ Amsterdam | -528.2 | 600.9 | no | later_south | Kruidvat | Official Kruidvat store page still operating. |
| Rituals | Spui 10, 1012 WZ Amsterdam | -660.5 | 417.7 | no | later_south | RITUALS | Official House of Rituals. |
| Holland & Barrett | Kalverstraat 143-145, 1012 XB Amsterdam | -624.3 | 436.5 | no | later_south | Holland & Barrett | Added this pass. Official site uses Kalverstraat 143-145. OSM node and PDOK 145 agree. |

## Street details for Damstraat, Beursplein, and Damrak mid

Looks over 1:1 replica. These notes belong on those streets once they are playable. The parent paints fronts; this file only records the look.

### Damstraat

Damstraat is a narrow Zone A shopping street from the Nieuwmarkt side toward Dam. Typical frontage is souvenir windows, snack counters, cheese shops, a bakery, bike rental, and Dam Apotheek at the Dam mouth. No Albert Heijn, Kruidvat, Jumbo, McDonald's, Etos, HEMA, Rituals, FEBO or SPAR city sits on Damstraat itself.

Bins: live municipal inventory lists one active Puccini 200lm bin on Damstraat, near number 29, about `x=-313, z=73`. Use anthracite Puccini 200 L bins with the XXX mark. White municipal bags belong on shopping-street collection morning, not as the permanent bin.

Lamps: inner-city classic masts on the sidewalk strip. Damstraat is not a canal quay and not the Rode Loper.

The Damstraat mouth, about `x=-434`, is still west of `MAP_X0=-400`. The Krasnapolsky / Damstraat block was omitted so Pijlsteeg stays open, so that wall is still gappy.

### Beursplein

Beursplein is an open square in front of Beurs van Berlage. Typical frontage is the Beurs itself and the square edge. No supermarket or drugstore fascia sits on Beursplein. Q-Park Beursplein 15 is a garage entrance. Beurspassage is an indoor passage and was skipped in the C-01 bake.

Bins: live inventory tags Beursplein bins under nearby Damrak addresses. One active Puccini 200lm sits at Damrak / hoek Beursplein, about `x=-392, z=-149`. Keep bins off the open square floor.

Lamps: Beursplein is a Puccini bijzondere plek. Copy the Berlage cast-iron lanterns on granite socles, not ordinary Kroon masts. Two stand on the Beurs bordes; others sit along the Damrak and opposite long sides.

Keep the square open. Do not fill Beursplein with shop walls.

### Damrak mid

Damrak mid is the tourist boulevard beside Beursplein, about `x=-378, z=-196` in this strip. Typical frontage is souvenirs, cheese shops, Primark Damrak 77, snack counters, and later McDonald's / KFC / AH to go toward Dam. TK Maxx Damrak 79 sits just west of `MAP_X0`. HEMA, Kruidvat and Etos sit on parallel Nieuwendijk, not on Damrak itself.

Bins: Puccini 200lm bins along Damrak. Use 200 L on this busy foot route. White municipal bags on collection morning.

Lamps: Damrak is a Rode Loper bijzondere plek. Lights hang from catenary / span wires with the Rode Loper armature, not Kroon or Ritter masts. Long natural-stone benches belong on the wide pavement. A red cycleway runs with the boulevard.

West Damrak frontage and Damrak south of about `z=-65` still wait. Primark sits on that west wall.

## Moved, former, or unverified

- **Kruidvat** — Nieuwendijk 131-141, 1012 MD Amsterdam: Closed at this front on 13 December 2026. OSM still carries the old node. Do not paint.
- **Etos** — Kalverstraat 31-33, 1012 NX Amsterdam: Older directories still list this Etos. It is absent from the official etos.nl Amsterdam store list fetched on 27 Dec 2026, and OSM had no node. Do not paint unless a live front is confirmed.
- **C&A** — Damrak, historic Amsterdam flagship: C&A left Damrak for Kalverstraat around 2022. Do not paint C&A on Damrak.
- **Kruidvat** — Kalverstraat 185B, 1012 XC Amsterdam: Third-party directories still list this front. Official Kruidvat lists for Amsterdam Centrum name Kalverstraat 226, Nieuwendijk 160 and Jodenbreestraat 96B, not 185B. PDOK did not return 185B. Do not paint unless a live front is confirmed.
- **Rituals** — Kalverstraat 71, 1012 NZ Amsterdam: Third-party directories list 71 beside 73. Official rituals.com finder on 27 Dec 2026 did not. Do not paint unless confirmed.

## Ambiguous fronts

- **Geldmaat**, Nieuwmarkt 20, 1012 CR Amsterdam: Cash-machine lobby, not a walk-in shop.
- **FEBO**, Oudezijds Voorburgwal 33, 1012 EJ Amsterdam: Official address 33; OSM/PDOK front 35.
- **Kruidvat**, Jodenbreestraat 96B, 1011 NS Amsterdam: PDOK returns 96, not 96B. Use the OSM shop node.
- **Kruidvat**, Nieuwendijk 160, 1012 MS Amsterdam: Paint 160, not former 131-141. Inside MAP coordinates; mass still missing.
- **Primark**, Damrak 77, 1012 LM Amsterdam: OSM and PDOK differ by about 17 m. Nearest mass is Berlage across the street.
- **Etos**, Nieuwendijk 67-71, 1012 MB Amsterdam: PDOK has 71, not 67.
- **Albert Heijn**, Prins Hendrikkade 20, 1012 TL Amsterdam: OSM and PDOK differ by about 20 m.
- **Etos** and **Gall & Gall**, Nieuwezijds Voorburgwal 226A: neighbouring fronts, same BAG number.
- **Bruna**, Dam 1: inside De Bijenkorf.
- **Rituals**, Dam 1 and Kalverstraat 73: official finder did not list them on 27 Dec 2026.
- **HEMA**, De Ruijterkade 42A: station shop; OSM and PDOK differ by about 30 m.
- **Rituals**, Stationsplein 39C: OSM still uses 41B-C.
- **Burger King**, Stationsplein 5: PDOK did not match OSM.
- **AH to go**, Stationsplein 7 and 13A: station BAG points disagree with OSM shop nodes.
- **HEMA**, Kalverstraat 212: Kalverpassage; PDOK has no 212.

## What still waits

Dam / Damrak mouth:

- Dam Square and Damstraat mouth west of `x=-400`
- De Bijenkorf, Bruna Dam 1, Rituals Dam 1
- McDonald's Damrak 92, AH to go Damrak 89, KFC Damrak 87
- Nieuwendijk west wall: HEMA 174-176, AH to go 182, Etos 182-184, Kruidvat 160 mass
- Primark west Damrak wall, even though the OSM point is inside MAP

Centraal:

- Damrak north of `MAP_Z0=-340`, including Jumbo City Damrak 28-30 and McDonald's Damrak 8
- Station interiors: HEMA, Etos, Rituals, Smullers, Bruna, Burger King, four AH to go shops

South fringe:

- Jodenbreestraat Jumbo / Etos / AH / Gall & Gall / Kruidvat, still south of `MAP_Z1=360`

## Questions before fronts are painted

1. Keep real trademarks on fascia, or switch to fictional Dutch names? This is already open in data/gtams/amsterdam-assets.md.
2. Paint the Jodenbreestraat chain cluster now, even though Jumbo 11, Etos 13, AH 21, Gall & Gall 23 and Kruidvat 96B sit 35–80 m south of MAP_Z1=360?
3. FEBO Oudezijds Voorburgwal: official address 33, OSM/PDOK front 35. Which number goes on the fascia?
4. Etos fascia generation: mint, black/white, or 2024 pink/green script?
5. Gall & Gall fascia: keep orange/grey, or model the 2025 signing update?
6. AH to go: same blue/white as Albert Heijn, with sign text AH to go?
7. Primark Damrak 77 is now inside live MAP coordinates. Add a Primark fascia, or keep Damrak mid as souvenir / cheese / snack fronts until the west wall is baked?
8. Rituals Dam 1 and Kalverstraat 73: third-party lists still show them; the official store finder listed Spui 10 and Stationsplein 39C. Paint Dam/Kalverstraat Rituals or wait?
9. Station interiors at Centraal: include HEMA, Etos, Rituals, Smullers, Bruna and the four AH to go shops as next north growth, or only street-facing fronts?
10. HEMA Kalverstraat 212 is a Kalverpassage shop, and PDOK has no 212 address. Treat it as a street fascia or an indoor passage?
11. Geldmaat Nieuwmarkt 20 is an ATM lobby, not a shop window. Place it in this retail pass or later street furniture?
12. Bruna Dam 1 sits inside De Bijenkorf. Official bruna.nl still listed hours on 27 Dec 2026. Paint Bruna at all?
13. Nieuwendijk is not in the current street skeleton. Hold Nieuwendijk fronts, including Kruidvat 160 now inside MAP coordinates, until that street and its masses grow?
14. Kruidvat Nieuwendijk moved to 160 on 13 December 2026. Confirm the painted front is 160, not OSM 131-141.
15. Damstraat itself has no classic chain from the fascia list. Keep souvenir, snack and Dam Apotheek fronts, or leave Damstraat as generic shopLite until a later pass?

## Sources

- `data/gtams/street-look.md` fascia table
- Official store pages fetched 27 December 2026: ah.nl, jumbo.com, etos.nl, kruidvat.nl newsroom and filiaallijst, gall.nl, spar.nl, hema.nl, febo.nl, mcdonaldsrestaurant.nl, rituals.com store finder, debijenkorf.nl, bruna.nl, primark.com, hollandandbarrett.nl, kfc.nl order page, primera.nl
- OpenStreetMap Overpass, 27 December 2026 extract
- PDOK Locatieserver BAG addresses
- Amsterdam Datapunt afvalbakken inventory, Damstraat / Damrak / Dam
- Puccinimethode bijzondere plekken: Dam, Beursplein, Rode Loper
- Wikipedia: Lantaarns en fonteinen aan het Beursplein
- Kruidvat Nieuwendijk move: Kruidvat newsroom, 14 December 2026

Placement points are approximate shop fronts, good enough for a first fascia pass. They are not surveyed door centres.
