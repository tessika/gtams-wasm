// Proposed A-02 road nodes for bouwblok YA58. Not included from roads.inc.
// Coordinates are GTAMS metres from OSM highway ways, origin at the Waag centroid.
// Main session should splice these into the live graph after MAP_* grows.
//
// Current A-01 nodes stay: nS {0,0,42}, nN {0,0,-42}, nW {-36,0,8}, nE {36,0,8}.
// YA58 sits west of nN. Suggested new nodes, OSM-measured:
//
//   nNmWest   {-12.648, 0, -28.933}  Nieuwmarkt / Monnikenstraat / Zeedijk corner
//   nZeedijkS { -6.246, 0, -31.159}  Zeedijk south end at Nieuwmarkt
//   nZeedijkM { -8.548, 0, -82.590}  Zeedijk / Molensteeg
//   nZeedijkN { -8.916, 0,-102.798}  Zeedijk north of YA58, needs MAP_Z0 grow
//   nMonnikW  {-94.845, 0, -62.583}  Monnikenstraat / Oudezijds Achterburgwal
//   nMonnikM  {-38.569, 0, -41.096}  Monnikenstraat / Monnikendwarsstraat
//   nOzaN     {-80.012, 0,-110.409}  Oudezijds Achterburgwal / Majoor Bosshardtbrug
//   nOzaM     {-64.334, 0,-103.577}  Oudezijds / Molensteeg / bridge
//   nOzaS     {-94.845, 0, -62.583}  same as nMonnikW
//
// Suggested roads:
//   NIEUWMARKT     nN -> nNmWest -> nZeedijkS
//   ZEEDIJK        nZeedijkS -> nZeedijkM -> nZeedijkN
//   MONNIKENSTRAAT nNmWest -> nMonnikM -> nMonnikW
//   MOLENSTEEG     nZeedijkM -> nOzaM
//   OUDEZIJDS ACHTERBURGWAL  nOzaN -> nOzaM -> nMonnikW
//
// Do not add these from this file until the main session owns the stitch.
