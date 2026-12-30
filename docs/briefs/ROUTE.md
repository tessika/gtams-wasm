# The next strips, in order: West and Nieuw-West up to Station Sloterdijk

Take the FIRST row that is not built (`python3 tools/new_strip.py list`) and has no open PR (`gh pr list`). Each strip touches the ones before it,
so the order matters, and a strip can only start when the one it leans on is merged. Sizes, edges and contact were checked with
`new_strip.py`'s own rules; the places come from OpenStreetMap (2026-12-30). They are pointers: verify what you use.

| Unit | `--strip X0 X1 Z0 Z1` | `--area` | Real places inside | Main streets |
| --- | --- | --- | --- | --- |
| C-14 | -1040 -880 -400 180 | Raadhuisstraat and Huis Bartolotti | Huis Bartolotti | Raadhuisstraat |
| C-16 | -1040 -880 -800 -400 | Brouwersgracht and the canal ring north | Noorderkerk | - |
| C-17 | -1200 -1040 -400 180 | Westerkerk and the Anne Frank Huis | Amsterdam Tulip Museum, Flagship Amsterdam, Westertoren, Westerkerk, Anne Frank Huis | Westermarkt, Rozengracht, Nieuwe-Wercksbrug, Niek Engelschmanbrug |
| C-19 | -1200 -1040 -800 -400 | Prinsengracht north and the Noordermarkt | Pianola Museum, Amsterdam Cheese Museum, Egelantiersgracht | - |
| C-18 | -1520 -1040 180 720 | Nine Streets west and the Leidsegracht | Huis Marseille, Houseboat Museum, Felix Meritis, Grachtengordel | - |
| C-20 | -1520 -1200 -800 -400 | Jordaan north | Heilige Nikolaas van Myrakerk | Nassaukade |
| C-21 | -1520 -1200 -400 180 | Jordaan, Rozengracht | Theo Thijssen Museum, Fatih, Electric Ladyland, Jordaan, Best Bench in Town, Egelantiersgracht | Rozengracht |
| C-22 | -1520 -1040 -1280 -800 | Haarlemmerdijk west | - | Nassaukade, Tweede Nassaustraat |
| C-23 | -2320 -1520 -1280 -800 | Westerpark and Staatsliedenbuurt | Nassaukerk, Staatsliedenbuurt | Van Hallstraat, Van Limburg Stirumstraat, Staatsliedenbrug, Tweede Nassaustraat, Van Beuningenplein |
| C-24 | -2320 -1520 -800 -320 | Frederik Hendrikbuurt | Frederik Hendrikbuurt, Frederik Hendrikplantsoen | Frederik Hendrikplantsoen, Kostverlorenstraat, Nassaukade, Frederik Hendrikstraat, Van Hallstraat, Van Hallbrug |
| C-25 | -2320 -1520 -320 160 | Bilderdijkpark and Hugo de Grootplein | Tweede Marnixplantsoen, Bilderdijkpark, Egelantiersgracht | Tweede Hugo de Grootstraat, Rozengracht, Nassaukade, Hugo de Grootplein, Frederik Hendrikstraat, Bilderdijkstraat |
| C-26 | -2160 -1520 160 720 | Da Costabuurt and Kinkerstraat | Da Costabuurt | Kinkerstraat, De Clercqstraat, Nassaukade, Bilderdijkstraat |
| C-27 | -2120 -1320 720 1200 | Helmersbuurt and Overtoom east | Lovers canal Cruises, Canal Cruise, Helmersbuurt, Leidsebosje, Helmersplantsoen | Overtoom, Stadhouderskade, Nassaukade, Eerste Constantijn Huygensstraat, Pesthuysbrug |
| C-34 | -3120 -2320 -1280 -800 | Westerpark west and Bos en Lommerweg | - | Bos en Lommerweg, Admiraal De Ruijterweg, Willem de Zwijgerlaan |
| C-35 | -3120 -2320 -800 -320 | Admiraal de Ruijterweg | Bolwerk | Willem de Zwijgerlaan, Admiraal De Ruijterweg |
| C-36 | -3120 -2320 -320 160 | Geuzenbuurt and De Krommert | Westerwijk, Geuzenbuurt, De Krommert | Jan van Galenstraat, Willem de Zwijgerlaan, Jan Evertsenstraat, Admiraal De Ruijterweg |
| C-37 | -3920 -3120 -1280 -800 | Landlust and Bosleeuw | Bosleeuw, Landlust, Hertspieghelplantsoen, Boomkerk | Admiraal De Ruijterweg, Bos en Lommerweg |
| C-38 | -3920 -3120 -1760 -1280 | Sloterdijk village and Molenwerf | Sloterdijk, Petruskerk | Haarlemmerweg, Molenwerf, Admiraal De Ruijterweg, Sloterdijkerweg, Changiweg, Velserweg |
| C-39 | -4720 -3920 -2000 -1520 | Station Sloterdijk | Amsterdam Sloterdijk, Station Sloterdijk, Rhonepark | Radarweg, Kastrupstraat, Kingsfordweg, Barajasweg |

Copy a row into the command, for example the third one:
`python3 tools/new_strip.py start C17 --strip -1200 -1040 -400 180 --area "Westerkerk and the Anne Frank Huis"`

Not on this list (the maintainer will draw them): Oud-Zuid and De Pijp south of C-31, the Plantage east of C-13, and Geuzenveld, Slotermeer
and Osdorp beyond Sloterdijk.
