// ---- GTAMS C-07a: Dam Square plaza life ----
// Style notes (Wikimedia Commons "Dam Square" / "Royal Palace Amsterdam" categories, terrace and
// Bloemenmarkt write-ups) — proportions and colours only, the game is stylised low-poly:
// the Dam is a wide open stone-paved square, emptier in the middle than at its edges; the white
// National Monument column stands mid-square; café terraces ('t Nieuwe Kafé, Majestic) are round
// metal tables with cream/green/red parasols in rows along the south and east rim; event flower
// stands are low wooden counters under red/green/blue canopies with crate blooms. The floating
// Bloemenmarkt boats sit on the Singel west of the playable edge, so only their shore cousins fit.
// Ring hand-authored from OSM way 94756489 clipped at MAP_X0; GTAMS_SQUARE is Nieuwmarkt, and
// C-01..C-05 deliberately left this polygon unbuilt (DEV-C02.md), so this pass dresses the ground.
static bool gtamsDamOwned(vec2 p, float x0, float x1, float z0, float z1) {
  return p.x >= x0 && p.x < x1 && p.y >= z0 && p.y < z1 && gtamsPointIn(p.x, p.y, DAM_SQUARE, DAM_SQUARE_N);
}
// One flower stand: wooden counter, two posts, coloured cloth canopy, three crates of blooms.
// Built here like gtamsNietjes rather than added to the PROPS enum: the square holds a handful,
// only this pass wants them, and nothing else in the game needs the mesh.
void gtamsFlowerStall(vec2 c, float yaw, int canopy, bool solidOn) {
  static const unsigned cloth[4] = {0xae1c28, 0x2f6a4a, 0x1d5fbf, 0xd8a03a};
  static const unsigned bloom[3][3] = {{0xd8301f, 0xf2c21a, 0xc85a9a}, {0xe8e2d2, 0xd8301f, 0xf2c21a}, {0xc85a9a, 0xe8e2d2, 0x9a2fbf}};
  MB m = mb();
  m.X = mAt({c.x, .03f, c.y}, yaw);
  m.st = S(0x8a6242, M_WOOD, .85f);
  m.box({0, .45f, 0}, {1.1f, .42f, .55f});
  m.st = S(0x6a4a32, M_WOOD, .85f);
  for (float q : {-1.0f, 1.0f}) m.box({q, 1.3f, 0}, {.04f, .45f, .04f});
  m.st = S(cloth[canopy & 3], M_CLOTH, .9f);
  m.box({0, 1.82f, 0}, {1.3f, .05f, .8f});
  for (int i = 0; i < 3; i++) {  // blooms read as colour blocks from the street, which is the point
    m.st = S(bloom[canopy % 3][i], M_PLAIN, .8f);
    m.box({-.68f + i * .68f, .98f, 0}, {.26f, .12f, .38f});
  }
  if (solidOn) solidBox({c.x - 1.35f, 0, c.y - .85f}, {c.x + 1.35f, 1.9f, c.y + .85f}, SF_WOOD, true);
}
// One flag pole: tapered metal pole, finial, tricolour hanging down the top, as at the palace.
void gtamsFlagPole(vec2 c, int variant, bool solidOn) {
  static const unsigned band[3][3] = {{0xae1c28, 0xf4f4f0, 0x21468b}, {0x21468b, 0xf4f4f0, 0xae1c28}, {0xf4f4f0, 0xae1c28, 0x21468b}};
  MB m = mb();
  m.X = mAt({c.x, 0, c.y});
  m.st = S(0x8b8f94, M_METAL, .4f);
  m.cyl({0, 0, 0}, {0, 9.f, 0}, .08f, .05f, 8);
  m.ball({0, 9.1f, 0}, {.09f, .09f, .09f}, 8, 5);
  for (int i = 0; i < 3; i++) {
    m.st = S(band[variant % 3][i], M_CLOTH, .9f);
    m.box({.35f, 8.3f - i * .32f, 0}, {.32f, .15f, .02f});
  }
  if (solidOn) solid(SOL_CYL, {c.x, 0, c.y}, {.1f, 0, .1f}, 0, 0, 9.f, 9.f, SF_METAL, true);
}
// The Nationaal Monument, Oud's 22 m travertine column on its stepped platform, mid-square.
// Position and platform radius from OSM way 168680619 (ring centroid -453.5, -9.0, r ~ 18.5);
// the real column wears a torch basket and bronze groups around the base, kept here to the
// column, a wreath and two stone benches — stylised low-poly, proportions and colours only.
// The mesh is drawn on every tile it straddles, the metro pavilion's convention; collision emits
// once, on the tile that owns the anchor point, like the C-02 mass rule.
void gtamsMonument(float x0, float x1, float z0, float z1, bool fine) {
  const vec2 c{-453.5f, -9.f};
  if (x1 <= c.x - 11.f || x0 >= c.x + 11.f || z1 <= c.y - 11.f || z0 >= c.y + 11.f) return;
  MB m = mb();
  m.X = mAt({c.x, 0, c.y});
  m.st = S(0xcabba2, M_STONE, .6f);
  m.cyl({0, 0, 0}, {0, .3f, 0}, 9.5f, 9.5f, 28);   // lowest step, flush with the paving
  m.cyl({0, .3f, 0}, {0, .62f, 0}, 8.8f, 8.8f, 28);  // upper step
  m.cyl({0, .62f, 0}, {0, 1.9f, 0}, 3.6f, 3.1f, 20);  // pedestal drum under the column
  m.st = S(0xd2c4ab, M_STONE, .55f);
  m.cyl({0, 1.9f, 0}, {0, 21.4f, 0}, 1.05f, .55f, 16);  // the tapered column itself
  m.st = S(0xb3a48c, M_STONE, .5f);
  m.cyl({0, 21.4f, 0}, {0, 22.1f, 0}, .62f, .3f, 12);   // capital collar
  m.st = S(0x6a5a3a, M_METAL, .45f);
  m.ball({0, 22.45f, 0}, {.34f, .3f, .34f}, 10, 6);  // the wreath at the top
  const bool own = c.x >= x0 && c.x < x1 && c.y >= z0 && c.y < z1;
  if (fine && own) {
    solid(SOL_CYL, {c.x, 0, c.y}, {9.5f, 0, 9.5f}, 0, 0, .62f, .62f, SF_BRICK);
    solid(SOL_CYL, {c.x, 0, c.y}, {3.3f, 0, 3.3f}, 0, .62f, 22.1f, 1.0f, SF_BRICK);
  }
  if (!fine || !own) return;
  // Two stone benches on the platform's south shoulder, facing the square like the real ones.
  for (float s : {-1.f, 1.f}) {
    vec2 b{c.x + 1.5f + s * 3.0f, c.y + 8.2f};
    float yaw = atan2f(c.y - b.y, c.x - b.x) + PI * .5f;
    MB bm = mb();
    bm.X = mAt({b.x, 0.f, b.y}, yaw);
    bm.st = S(0xbdb098, M_STONE, .65f);
    bm.box({0, .46f, 0}, {1.1f, .1f, .28f});
    bm.box({-.85f, .23f, 0}, {.12f, .23f, .24f});
    bm.box({.85f, .23f, 0}, {.12f, .23f, .24f});
    solidBox({b.x - 1.1f, 0, b.y - .5f}, {b.x + 1.1f, .56f, b.y + .5f}, SF_BRICK);
  }
}
// The whole C-07a dressing pass, gated to the Dam Square bounds like every other kit pass;
// tiles that miss the square return immediately, so no other district pays for it.
// fine = false is the far view: the monument silhouette, lamps and poles — what reads at distance.
void gtamsDamLife(float x0, float x1, float z0, float z1, bool fine) {
  if (x1 <= -556.f || x0 >= -398.9f || z1 <= -112.f || z0 >= 37.5f) return;
  // The plaza's own paving cap, like the Nieuwmarkt's: the square reads as one paved surface
  // instead of street ribbon patches. Drawn on every tile that touches the ring.
  if (gtamsHitsTile(DAM_SQUARE, DAM_SQUARE_N, x0, x1, z0, z1))
    gtamsCap(DAM_SQUARE, DAM_SQUARE_TRI, DAM_SQUARE_TRI_N, .028f, S(0x6a5346, M_PAVER, .84f));
  auto stand = [&](vec2 &c, float margin) {
    return gtamsDamOwned(c, x0, x1, z0, z1) && gtamsAside(&c.x, &c.y, margin) && gtamsDressOpen(c.x, c.y);
  };
  // The monument is the square's own: it gets its own tile window so the column always rises,
  // whatever tile edge cuts through the platform.
  gtamsMonument(x0, x1, z0, z1, fine);
  const vec2 mid{-502.7f, -45.5f};  // ring centroid: terraces and stands angle toward it, the way they face the square
  // Rim lamps from the pre-proven table, each turned to face the square centre.
  for (int i = 0; i < DAM_LAMPS_N; i++) {
    vec2 c = DAM_LAMPS[i];
    if (!stand(c, .45f)) continue;
    gtamsLampPost(c, atan2f(mid.y - c.y, mid.x - c.x), true);
  }
  // Flag poles east of the National Monument, in an arc facing the square, as in ceremony
  // photos. Pushed clear of the monument platform (9.5 m steps around -453.5, -9).
  static const vec2 poles[3] = {{-468.f, -3.f}, {-440.5f, -13.5f}, {-442.5f, -2.5f}};
  for (int i = 0; i < 3; i++) {
    vec2 c = poles[i];
    if (!stand(c, .6f)) continue;
    gtamsFlagPole(c, i, fine);
  }
  if (!fine) return;
  // Amsterdammertjes stud the rim every ~9 m, the way they stud every quay in the city:
  // the square's soft kerb, keeping wheels out of the crowd.
  int studs = 0;
  for (int i = 0; i < DAM_SQUARE_N && studs < 44; i++) {
    vec2 a = DAM_SQUARE[i], b = DAM_SQUARE[(i + 1) % DAM_SQUARE_N], d = b - a;
    float L = len(d);
    if (L < 4.f) continue;
    vec2 t = d * (1.f / L), nrm{-t.y, t.x};
    for (float s = 4.5f; s < L - 2.f && studs < 44; s += 9.f) {
      vec2 c = a + t * s + nrm * 1.7f;
      if (!gtamsPointIn(c.x, c.y, DAM_SQUARE, DAM_SQUARE_N)) c = a + t * s - nrm * 1.7f;
      bool nearLamp = false;
      for (int q = 0; q < DAM_LAMPS_N; q++)
        if (len(c - DAM_LAMPS[q]) < 3.5f) nearLamp = true;
      if (nearLamp || !stand(c, .35f)) continue;
      gtamsBollard(c, true);
      studs++;
    }
  }
  // Litter bins spaced along the rim: a square this busy needs them or the stones suffer.
  static const vec2 bins[6] = {{-545.5f, -96.f}, {-505.f, -64.f}, {-462.f, -57.f}, {-430.f, -27.f}, {-455.f, 24.f}, {-525.f, 6.f}};
  for (int i = 0; i < 6; i++) {
    vec2 c = bins[i];
    if (!stand(c, .55f)) continue;
    gtamsBinColumn(c, i % 4, 0, true);
  }
  // Bike racks along the east rim, the Damrak side: the busiest arrival edge of the square.
  static const vec2 racks[4] = {{-413.5f, -8.f}, {-419.f, 3.f}, {-426.f, 14.f}, {-433.f, 25.f}};
  for (int i = 0; i < 4; i++) {
    vec2 c = racks[i];
    if (!stand(c, .7f)) continue;
    gtamsNietjes(c, i * .5f, true);
  }
  // Café terraces on the south and east rim facing the square, the 't Nieuwe Kafé side and the
  // Bijenkorf side. wTable gives round metal tables, bistro chairs and parasols, no new meshes.
  static const vec2 terrA[3] = {{-450.5f, 21.6f}, {-443.9f, 23.9f}, {-437.3f, 26.2f}};
  static const vec2 terrB[3] = {{-440.f, -45.f}, {-446.f, -41.f}, {-452.f, -37.f}};
  int seed = 41;
  for (int row = 0; row < 2; row++)
    for (int i = 0; i < 3; i++) {
      vec2 c = row ? terrB[i] : terrA[i];
      if (!stand(c, 1.1f)) continue;
      wTable(c.x, c.y, .03f, seed++, true);
    }
  // Event flower stands in a row along the southwest rim — the square's own flower market,
  // shore cousin of the Bloemenmarkt boats that float west of the playable map edge.
  static const vec2 stalls[4] = {{-484.4f, 10.f}, {-477.8f, 12.3f}, {-471.2f, 14.6f}, {-464.6f, 16.9f}};
  for (int i = 0; i < 4; i++) {
    vec2 c = stalls[i];
    if (!stand(c, .95f)) continue;
    gtamsFlowerStall(c, atan2f(mid.y - c.y, mid.x - c.x), i, true);
  }
  // Two kiosks, reused props: the square's permanent fixtures beside the terraces.
  static const vec2 kiosks[2] = {{-437.5f, 28.5f}, {-452.f, -30.f}};
  for (int i = 0; i < 2; i++) {
    vec2 c = kiosks[i];
    if (!stand(c, .95f)) continue;
    prop(PR_NEWSSTAND, {c.x, .04f, c.y}, i ? 2.2f : .7f);
  }
}