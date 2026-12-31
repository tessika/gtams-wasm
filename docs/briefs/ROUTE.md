# The next strips, in order: West and Nieuw-West up to Station Sloterdijk

Take the FIRST row that is not built (`python3 tools/new_strip.py list`) and has no open PR (`gh pr list`). Each strip touches the ones before it,
so the order matters, and a strip can only start when the one it leans on is merged. Sizes, edges and contact were checked with
`new_strip.py`'s own rules; the places come from OpenStreetMap (2026-12-30). They are pointers: verify what you use.

| Unit | `--strip X0 X1 Z0 Z1` | `--area` | Real places inside | Main streets |
| --- | --- | --- | --- | --- |
| C-29 | -2320 -1520 -1760 -1280 | Westerpark and the Westergas | Westergas, Ketelhuis, Fabrique des Lumieres | Haarlemmerweg |
| C-34 (built) | -3120 -2320 -1280 -800 | Westerpark west and Bos en Lommerweg | - | Bos en Lommerweg, Admiraal De Ruijterweg, Willem de Zwijgerlaan |
| C-35 (built) | -3120 -2320 -800 -320 | Admiraal de Ruijterweg | Bolwerk | Willem de Zwijgerlaan, Admiraal De Ruijterweg |
| C-36 (built) | -3120 -2320 -320 160 | Geuzenbuurt and De Krommert | Westerwijk, Geuzenbuurt, De Krommert | Jan van Galenstraat, Willem de Zwijgerlaan, Jan Evertsenstraat, Admiraal De Ruijterweg |
| C-40 (built) | -3920 -3120 -800 -320 | Bos en Lommerplein | Bos en Lommerplein | Bos en Lommerweg, Hoofdweg |
| C-42 (built) | -4720 -3920 -960 -480 | Kolenkitbuurt | De Kolenkit, De Vlugtlaan, Gerbrandypark | Bos en Lommerweg, Burgemeester de Vlugtlaan |
| C-43 (built) | -5520 -4720 -960 -480 | Slotermeer | Plein '40-'45 | Burgemeester de Vlugtlaan, Slotermeerlaan |
| C-44 (built) | -4720 -3920 -480 0 | Overtoomse Veld north | ring railway | Jan van Galenstraat |
| C-45 (built) | -3920 -3120 -320 160 | Erasmuspark | Erasmuspark, Jeruzalemkerk, Sint-Josephkerk | Jan van Galenstraat, Hoofdweg |
| C-46 (built) | -3120 -2160 160 720 | De Baarsjes | Westermoskee | Witte de Withstraat, Baarsjesweg |
| C-47 (built) | -3120 -2120 720 1200 | Postjesbuurt | Het Sieraad | Postjesweg, Admiralengracht |
| C-48 (built) | -3920 -3120 160 720 | Mercatorplein | Berlage's towers | Hoofdweg, Jan Evertsenstraat |
| C-49 (built) | -3920 -3120 720 1200 | Hoofdweg south | Rembrandtpark edge | Hoofdweg, Postjesweg |
| C-50 (built) | -4720 -3920 0 480 | Overtoomse Veld | metro station Jan van Galenstraat, Starhouse, Railhouse | Jan van Galenstraat |
| C-51 (built) | -3120 -2440 1200 1680 | Surinameplein side | Vondelpark west end | Overtoom, Amstelveenseweg |
| C-37 (built) | -3920 -3120 -1280 -800 | Landlust and Bosleeuw | Bosleeuw, Landlust, Hertspieghelplantsoen, Boomkerk | Admiraal De Ruijterweg, Bos en Lommerweg |
| C-38 | -3920 -3120 -1760 -1280 | Sloterdijk village and Molenwerf | Sloterdijk, Petruskerk | Haarlemmerweg, Molenwerf, Admiraal De Ruijterweg, Sloterdijkerweg, Changiweg, Velserweg |
| C-39 | -4720 -3920 -2000 -1520 | Station Sloterdijk | Amsterdam Sloterdijk, Station Sloterdijk, Rhonepark | Radarweg, Kastrupstraat, Kingsfordweg, Barajasweg |

Copy a row into the command, for example the first one:
`python3 tools/new_strip.py start C29 --strip -2320 -1520 -1760 -1280 --area "Westerpark and the Westergas"`

Not on this list (the maintainer will draw them): Oud-Zuid and De Pijp south of C-31, the Plantage east of C-13, and Geuzenveld, Slotermeer
and Osdorp beyond Sloterdijk.
