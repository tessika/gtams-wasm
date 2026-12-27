// Proposed A-02 road nodes for bouwblok YD12. Not included from roads.inc.
// Coordinates are GTAMS metres from OSM highway ways, origin at the Waag centroid.
// Main session should splice these into the live graph. roads.inc was not edited.
//
// Current A-01 nodes stay: nS {0,0,42}, nN {0,0,-42}, nW {-36,0,8}, nE {36,0,8}.
// YD12 sits east of Geldersekade. Suggested new nodes, OSM-measured:
//
//   nGelNw    {40.284, 0, -11.496}  Geldersekade / Nieuwmarkt / Koningsstraat
//   nGelMid   {49.363, 0, -40.061}  Geldersekade along YD12 west quay
//   nGelBoom  {57.454, 0, -65.877}  Geldersekade / Recht Boomssloot
//   nKonW     {50.064, 0,  -7.301}  Koningsstraat west toward Nieuwmarkt
//   nKonE     {71.082, 0,  11.193}  Koningsstraat / Brandewijnsteeg
//   nBoomE    {104.603, 0, -25.740} Recht Boomssloot / Brandewijnsteeg / Auke Bijlsmabrug
//
// Suggested roads:
//   GELDERSEKADE       nGelNw -> nGelMid -> nGelBoom
//   KONINGSSTRAAT      nGelNw -> nKonW -> nKonE
//   RECHT BOOMSSLOOT   nGelBoom -> nBoomE
//   BRANDEWIJNSTEEG    nKonE -> nBoomE
//
// Do not add these from this file until the main session owns the stitch.
