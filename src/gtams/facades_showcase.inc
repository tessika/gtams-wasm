// ---- GTAMS facade library: dev-only showcase ----
// Two facing rows of house fronts on the open ground west of Centraal (between the Stationsplein
// carriageway and the station shell; `probe` reads inside 0 water 0 for the whole box, no street
// within 40 m so a warp lands on the spot). Off by default: while off it returns at once and the city
// is unchanged. Toggle from the browser console with Module._wasm_dev_facade_showcase(1) and look:
//   tp(-157, -755, -1.571)   // facing north: row A, the seven gable types
//   tp(-157, -755,  1.571)   // facing south: row B, the generic variants and district picks
// Row A (wall at z = -767, facing south), west to east: spout (warehouse), step (stoop), neck (stoop),
// bell (shop), raised cornice (stoop), cornice (shop), plain (stoop).
// Row B (wall at z = -743, facing north), east to west: 19th-century stucco block, early-20th-century
// brick block, narrow corner house, then one wall split by gtamsFacadePlots with a district pick per
// plot (grachten, wallen, jordaan, begijnhof, nieuwmarkt, shopping street).
// Each front stands on a plain 6 m deep block so its gable reads against a roof. No collision.
inline static bool gtamsFacadeShowcaseOn = false;
static constexpr float GF_SHOW_X0 = -182, GF_SHOW_X1 = -130, GF_SHOW_Z0 = -776, GF_SHOW_Z1 = -734;
void gtamsFacadeShowcase(float x0, float x1, float z0, float z1, bool fine) {
  if (!gtamsFacadeShowcaseOn) return;
  if (x1 < GF_SHOW_X0 || x0 > GF_SHOW_X1 || z1 < GF_SHOW_Z0 || z0 > GF_SHOW_Z1) return;
  const bool farWas = farView;
  farView = !fine;  // shopLite reads it
  auto house = [&](vec3 o, vec3 r, vec3 n, float w, float wallH, const GtamsFacadeStyle &st, unsigned seed) {
    vec3 c = o + r * (w * .5f);
    if (!(c.x >= x0 && c.x < x1 && c.z >= z0 && c.z < z1)) return;  // the tile holding the front's middle draws it
    MB m = facade(o, r, n);
    // the block behind: side walls, back and roof
    m.st = S(rgb(st.wall) * .9f, st.wallMat, .9f, 0, .5f);
    m.bbox({0, 0, -6}, {w, wallH, -.02f}, 32 | 8 | 4);
    m.st = S(0x3a3d44, M_ROOF, .72f);
    m.quad({0, wallH, -.02f}, {w, wallH, -.02f}, {w, wallH, -6}, {0, wallH, -6});
    gtamsCanalHouse(m, w, wallH, st, seed, fine);
    if (st.ground == GGR_PLAIN) {
      const float G = std::min(st.groundH, std::max(2.8f, wallH * .55f));
      int fascia = (int)(seed % (unsigned)std::min((int)fascias().size(), GTAMS_GENERIC_FASCIA));
      shopLite(m, 0, w, G, fascia, st.stone, (int)(seed & 0xffff));
    }
  };
  // row A: the seven gable types
  static const uint8_t gA[GG_N] = {GG_SPOUT, GG_STEP, GG_NECK, GG_BELL, GG_RAISED, GG_CORNICE, GG_PLAIN};
  static const uint8_t grA[GG_N] = {GGR_WAREHOUSE, GGR_STOOP, GGR_STOOP, GGR_PLAIN, GGR_STOOP, GGR_PLAIN, GGR_STOOP};
  static const unsigned wallA[GG_N] = {0x5a3528, 0x8a3f2c, 0x26262a, 0x93503a, 0x5d6a5c, 0xe3dccb, 0x7c3a2a};
  for (int i = 0; i < GG_N; i++) {
    GtamsFacadeStyle st = gtamsCanalStyle(1000u + i, GFD_GRACHTEN);
    st.kind = GFK_CANAL;
    st.gable = gA[i];
    st.ground = grA[i];
    st.wall = wallA[i];
    st.wallMat = wallA[i] == 0xe3dccb ? M_PLAIN : M_BRICK;
    st.stone = i == 2 || i == 4 ? 0xefebe2 : 0xe2dccd;
    st.shutter = grA[i] == GGR_WAREHOUSE ? 0x8a1f1a : 0;
    st.bays = 3;
    house({-178.f + i * 6.4f, 0, -767}, {1, 0, 0}, {0, 0, 1}, 6.2f, 12.f + (i % 3) * 1.3f, st, 1000u + i);
  }
  // row B: generic variants, then a district wall through the plot splitter
  {
    GtamsFacadeStyle s19 = gtamsCanalStyle(2001, GFD_DAMRAK);
    s19.kind = GFK_STUCCO19, s19.wall = 0xe3dccb, s19.wallMat = M_PLAIN, s19.stone = 0xf0ece2, s19.gable = GG_RAISED;
    s19.ground = GGR_PLAIN, s19.floorH = 3.5f, s19.smallPanes = false, s19.shutter = 0;
    house({-134, 0, -743}, {-1, 0, 0}, {0, 0, -1}, 9.f, 15.f, s19, 2001);
    GtamsFacadeStyle s20 = gtamsCanalStyle(2002, GFD_DAMRAK);
    s20.kind = GFK_BRICK20, s20.wall = 0x6e3428, s20.wallMat = M_BRICK, s20.stone = 0xcfc6b2, s20.frame = 0x2d4436;
    s20.ground = GGR_PLAIN, s20.floorH = 3.25f, s20.shutter = 0;
    house({-143.2f, 0, -743}, {-1, 0, 0}, {0, 0, -1}, 9.f, 14.5f, s20, 2002);
    GtamsFacadeStyle sc = gtamsCornerStyle(2003, GFD_WALLEN, false);
    house({-152.4f, 0, -743}, {-1, 0, 0}, {0, 0, -1}, 4.6f, 13.f, sc, 2003);
    static const uint8_t dB[] = {GFD_GRACHTEN, GFD_WALLEN, GFD_JORDAAN, GFD_BEGIJNHOF, GFD_NIEUWMARKT, GFD_SHOPSTREET};
    GtamsFacadePlot pl[8];
    // the wall (-157.2 .. -180) seen from the street to its north: inward points south (+z)
    const int n = gtamsFacadePlots({-180.f, -743.f}, {-157.2f, -743.f}, {0, 1}, 77, pl, 8);
    for (int i = 0; i < n; i++) {
      pl[i].o.z = -743;  // the showcase block has no mass wall to stand in front of
      GtamsFacadeStyle st = gtamsCanalStyle(pl[i].seed, dB[i % 6]);
      house(pl[i].o, pl[i].r, pl[i].n, pl[i].w, 11.5f + (pl[i].seed % 4) * .9f, st, pl[i].seed);
    }
  }
  farView = farWas;
}
