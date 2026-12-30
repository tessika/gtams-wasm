# The next strips, in order

Take the first row that is not built (`python3 tools/new_strip.py list`) and has no open PR (`gh pr list`). The strips must keep touching
the built city, so do them in this order. Strips larger than 800 x 480 m are split by `new_strip.py`'s limit: do the half nearest the city
first. Contents are pointers, not facts: verify them in OpenStreetMap.

| Unit | Strip x × z | Contents |
| --- | --- | --- |
| C-14 | [-1040, -880] × [-400, 180] | Herengracht and Keizersgracht at Raadhuisstraat (brief: `docs/briefs/C-14.md`) |
| C-16 | [-1040, -880] × [-800, -400] | the canal ring north to the Brouwersgracht |
| C-17 | [-1200, -1040] × [-400, 180] | Prinsengracht: Westerkerk, Westermarkt, Anne Frank Huis, Homomonument |
| C-19 | [-1200, -1040] × [-800, -400] | Prinsengracht north, the Jordaan edge, Noorderkerk, Noordermarkt |
| C-20 | [-1520, -1200] × [-800, -400] | Jordaan north: Westerstraat, Lindengracht, Brouwersgracht west (strip 320 m wide) |
| C-21 | [-1520, -1200] × [-400, 180] | Jordaan: Rozengracht, Bloemgracht, Egelantiersgracht |

After these, in the maintainer's order (they need their own rectangles first, each at most 800 x 480 m and touching what is built):
Haarlemmerplein and Westerpark east, Westerpark and the Staatsliedenbuurt, the Haarlemmerweg, Station Sloterdijk; Oud-West between C-21 and
C-33; De Pijp and Oud-Zuid south of C-31; the Plantage east of C-13.
