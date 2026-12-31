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
// The Bloemenmarkt (Singel 610-616, between Muntplein and Koningsplein): a continuous row of flower
// stalls on the Singel's water edge, facing the walkway along it. The C-12 Singel walkway (kind 2,
// the market strip) is walked in 3.2 m steps; at each step the water edge within 10 m sets where
// the stall stands, on the quay at the waterline, counter towards the walkers.
void gtamsBloemenmarkt(float x0, float x1, float z0, float z1, bool fine) {
  if (x1 < -745 || x0 > -470 || z1 < 595 || z0 > 700) return;
  int canopy = 0;
  for (const GtamsUnit &u : GTAMS_UNITS)
    for (int i = 0; i < u.wayN; i++) {
      const GtamsWay &w = u.ways[i];
      if (w.kind != 2 || fabsf(w.offset) > .01f || !w.name || strcmp(w.name, "Singel")) continue;
      float walked = 1.6f;
      for (int k = 0; k + 1 < w.n; k++) {
        const vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        const float L = len(d);
        if (L < .3f) continue;
        const vec2 t = d * (1.f / L), n{-t.y, t.x};
        for (float s0 = walked; s0 < L; s0 += 3.2f) {
          const vec2 c = a + t * s0;
          walked = s0 + 3.2f - L;
          if (c.x < -740 || c.x > -480 || c.y < 600 || c.y > 690) continue;
          for (int side = -1; side <= 1; side += 2) {
            float edge = -1;
            for (float r = 1.f; r <= 10.f; r += .5f)
              if (gtamsInWaterPoly(c.x + n.x * side * r, c.y + n.y * side * r)) {
                edge = r;
                break;
              }
            if (edge < 2.4f) continue;  // no water on this side, or too close to stand a stall
            const vec2 at = c + n * (side * (edge - .95f));
            if (at.x < x0 || at.x >= x1 || at.y < z0 || at.y >= z1) break;
            if (gtamsOnBridge(at.x, at.y) || gtamsInsideMass(at.x, at.y)) break;
            gtamsFlowerStall(at, atan2f(c.y - at.y, c.x - at.x), canopy++, fine);
            break;
          }
        }
        walked = std::max(0.f, walked);
      }
    }
}
// Hotdog stands on the way from Centraal to the Damrak: two on the station square, one by the bridge.
void gtamsStationLife(float x0, float x1, float z0, float z1, bool fine) {
  if (!fine) return;
  static const float at[][3] = {{-20, -599, -.96f}, {-62, -600, 2.2f}, {-104, -520, .6f}};
  for (auto &a : at) {
    float x = a[0], z = a[1];
    if (x < x0 || x >= x1 || z < z0 || z >= z1 || !gtamsAside(&x, &z, 1.3f)) continue;
    prop(PR_HOTDOG, {x, .04f, z}, a[2]);
    float bx = x + 2.4f, bz = z + 1.6f;
    if (gtamsAside(&bx, &bz, .5f)) prop(PR_TRASH, {bx, .04f, bz}, 0);
  }
}
// ---- Food stands: one table for the whole city ----
// The herring stand: slatted wooden front, white posts and roof, a counter with trays, a blue awning at one end and flags on the
// roof. Local +x runs along it, the counter is on -z (as foodCart). One mesh for every copy (PR_HARING): vendors, customers in
// line and the snack for the player come with the prop (Life::survey, staff).
void gtamsHaringStand() {
  MB m = mb();
  const float L = 2.1f, D = .95f;
  m.st = S(0x9a5a34, M_WOOD, .8f);
  m.bbox({-L, .12f, -D}, {L, 1.0f, -D + .08f});
  for (float x : {-L, L - .08f}) m.bbox({x, .12f, -D + .08f}, {x + .08f, 1.0f, D});
  m.st = S(0x7a4426, M_WOOD, .85f);
  for (int i = 0; i < 15; i++) m.bbox({-L + .06f + i * .29f, .14f, -D - .015f}, {-L + .09f + i * .29f, .98f, -D});
  m.st = S(0xf2f1ec, M_PLAIN, .5f);
  m.bbox({-L, .12f, D - .06f}, {L, 2.36f, D});  // the back wall
  for (float x : {-L, -.04f, L - .08f}) m.bbox({x, 1.0f, -D}, {x + .08f, 2.36f, -D + .08f});
  m.bbox({-L - .3f, 2.36f, -D - .55f}, {L + .3f, 2.52f, D + .1f});  // roof
  m.bbox({-L - .1f, 2.52f, -D - .3f}, {L + .1f, 2.60f, D});
  m.st = S(0xb8bcc0, M_METAL, .3f, 0, .8f);
  m.bbox({-L - .04f, 1.0f, -D - .28f}, {L + .04f, 1.05f, -D + .45f});  // counter
  static const unsigned tray[4] = {0xc9d2d8, 0xd9927a, 0xf0ece0, 0x7a9a4a};  // herring, salmon, onions, pickles
  for (int i = 0; i < 6; i++) {
    m.st = S(tray[i & 3], M_PLAIN, .45f);
    m.bbox({-1.8f + i * .62f, 1.05f, -.72f}, {-1.32f + i * .62f, 1.12f, -.52f});
  }
  m.st = S(0x2a5fae, M_CLOTH, .9f);  // awning at the end
  m.quad({L + .3f, 2.42f, -D - .3f}, {L + .3f, 2.42f, D}, {L + 1.3f, 2.02f, D}, {L + 1.3f, 2.02f, -D - .3f});
  m.quad({L + 1.3f, 2.02f, -D - .3f}, {L + 1.3f, 2.02f, D}, {L + .3f, 2.42f, D}, {L + .3f, 2.42f, -D - .3f});
  for (float x : {-1.7f, 1.7f}) {  // flags
    m.st = S(0xd8d8d8, M_METAL, .4f);
    m.cyl({x, 2.6f, -D}, {x, 3.45f, -D}, .015f, .015f, 6);
    static const unsigned f[3] = {0x1e4aa0, 0xf4f4f4, 0xae1c28};
    for (int i = 0; i < 3; i++) {
      m.st = S(f[i], M_CLOTH, .9f);
      m.bbox({x + .015f, 3.1f + i * .1f, -D - .006f}, {x + .5f, 3.2f + i * .1f, -D + .006f});
    }
  }
  m.st = S(0x9a5a34, M_WOOD, .8f);  // the back: boarded below, the name of the trade above
  m.bbox({-L, .12f, D}, {L, 1.0f, D + .03f});
  sign({-1.9f, 1.4f, D + .01f}, {3.8f, 0, 0}, {0, .6f, 0}, tHaring);
  sign({1.6f, .38f, -D - .02f}, {-3.2f, 0, 0}, {0, .5f, 0}, tHaring);
  sign({L + .29f, 2.38f, -D - .556f}, {-2 * L - .58f, 0, 0}, {0, .13f, 0}, tHaring);
  solid(SOL_BOX, {0, 0, 0}, {L, 0, D}, 0, 0, 2.6f, 2.6f, SF_WOOD, true);
}
// Where they stand: near x, z; kind; name: a board of its own on the roof (tStand), -1 none; look: the way the counter looks,
// {0, 0} the most open side. Real stands from OSM first, then the squares. Parks place theirs along the paths (greens_kit.inc).
struct GtamsStand {
  float x, z;
  int kind, name;
  vec2 look;
  bool box;  // it takes the place of a little building of the map: exactly here, looking this way or the opposite one
};
static const std::vector<GtamsStand> &gtamsStandList() {
  static const GtamsStand T[] = {
      {-416.2f, -703.9f, PR_HARING, 0, {.69f, -.72f}, true},  // Stubbe, Haarlemmersluis (issue 17)
      {-1120.f, -162.2f, PR_HARING, 1, {.05f, 1.f}, true},    // Westermarkt
      {-741.9f, 606.4f, PR_HARING, 2, {0, 0}},      // Koningsplein
      {-674.4f, 5.9f, PR_HARING, 3, {.98f, .19f}, true},      // behind the palace
      {-651.5f, 432.4f, PR_HARING, 4, {.37f, .93f}, true},    // Spui
      {-440, -60, PR_HOTDOG, -1, {0, 0}},           // Dam
      {-535, -75, PR_HARING, -1, {0, 0}},
      {-1178, 968, PR_HOTDOG, -1, {0, 0}},          // Leidseplein
      {-1200, 1595, PR_HARING, -1, {0, 0}},         // Museumplein
      {-1255, 1610, PR_HOTDOG, -1, {0, 0}},
      {-1225, 1635, PR_CART, -1, {0, 0}},
      {-225, 745, PR_HOTDOG, -1, {0, 0}},           // Rembrandtplein
      {-500, 640, PR_CART, -1, {0, 0}},             // Muntplein
      {62, 478, PR_HARING, -1, {0, 0}},             // Waterlooplein
      {-1090, -185, PR_CART, -1, {0, 0}},           // by the Westerkerk
      {-75, -640, PR_HARING, -1, {0, 0}},           // Stationsplein
      {-1165, 1500, PR_CART, -1, {0, 0}},           // Paulus Potterstraat
      {-5343, -757, PR_HARING, -1, {0, 0}},         // Plein '40-'45
      {-5375, -752, PR_HOTDOG, -1, {0, 0}},
  };
  static std::vector<GtamsStand> out;
  static bool done = false;
  if (done) return out;
  done = true;
  for (GtamsStand s : T) {  // the nearest place with room for it and for the people in front
    const float hx = s.kind == PR_HARING ? 2.3f : 1.3f, hz = s.kind == PR_HARING ? 1.f : .7f, front = s.kind == PR_HARING ? 4.6f : 2.2f;
    auto bad = [&](vec2 p) {
      return gtamsInsideMass(p.x, p.y) || gtamsInWater(p.x, p.y) || gtamsOnBridge(p.x, p.y) || gtamsInCarriage(p.x, p.y, -.4f) || gtamsInCyclePath(p.x, p.y, -.2f);
    };
    bool found = false;
    if (s.box) {
      auto open = [&](vec2 d) {
        float o = 2.4f;
        while (o < 14 && !bad(vec2{s.x, s.z} + d * o)) o += .5f;
        return o;
      };
      if (open(s.look * -1.f) > open(s.look)) s.look = s.look * -1.f;
      out.push_back(s);
      continue;
    }
    for (float R = 0; R <= 26 && !found; R += 1.5f)
      for (int a = 0, n = R > 0 ? (int)(R * 4) : 1; a < n && !found; a++) {
        const vec2 c{s.x + cosf(a * TAU / n) * R, s.z + sinf(a * TAU / n) * R};
        if (bad(c)) continue;
        float best = 0;
        vec2 dir{0, 0};
        for (int q = 0; q < 12; q++) {
          const vec2 d{cosf(q * TAU / 12), sinf(q * TAU / 12)}, t{-d.y, d.x};
          if (len(s.look) > 0 && dot(d, s.look) < .85f) continue;
          float open = 0;
          for (float o = -hz; o <= front + 6; o += .7f) {
            bool ok = true;
            for (float u : {-1.f, 0.f, 1.f}) ok = ok && !bad(c + d * o + t * (u * (o < 1.6f ? hx : .5f)));
            if (!ok) break;
            open = o;
          }
          if (open > front - .5f && open > best) best = open, dir = d;
        }
        if (best > 0) s.x = c.x, s.z = c.y, s.look = dir, found = true;
      }
    if (found) out.push_back(s);
  }
  return out;
}
static float gtamsStandYaw(int kind, vec2 look) { return kind == PR_HOTDOG ? atan2f(-look.x, look.y) : atan2f(look.x, -look.y); }  // its counter to look
void gtamsStands(float x0, float x1, float z0, float z1, bool fine) {
  if (!fine) return;
  for (const GtamsStand &s : gtamsStandList()) {
    if (s.x < x0 || s.x >= x1 || s.z < z0 || s.z >= z1) continue;
    const float yaw = gtamsStandYaw(s.kind, s.look);
    prop(s.kind, {s.x, .04f, s.z}, yaw);
    if (s.name >= 0) {  // both ways: along the counter's side and the back
      const mat4 X = mAt({s.x, .04f, s.z}, yaw);
      MB m = mb();
      m.X = X;
      m.st = S(0xf4f2ea, M_PLAIN, .6f);
      m.bbox({-1.5f, 2.6f, -.79f}, {1.5f, 3.1f, -.75f});
      sign(xform(X, {1.5f, 2.6f, -.80f}), xdir(X, {-3.f, 0, 0}), {0, .5f, 0}, tStand[s.name]);
      sign(xform(X, {-1.5f, 2.6f, -.74f}), xdir(X, {3.f, 0, 0}), {0, .5f, 0}, tStand[s.name]);
    }
  }
}
// Leidseplein (C-30): the café terraces along the fronts round the square. Tables stand on open
// paving (off every carriageway, bike lane and tram track) within ~6 m of a building wall, where
// the cafés put them, on a 3.5 m grid over the square; at most 18.
void gtamsLeidsepleinLife(float x0, float x1, float z0, float z1, bool fine) {
  const float X0 = -1320, X1 = -1153, Z0 = 899, Z1 = 1058;
  if (x1 < X0 || x0 > X1 || z1 < Z0 || z0 > Z1) return;
  int n = 0, seed = 77;
  for (float x = X0 + 2; x < X1 && n < 18; x += 3.5f)
    for (float z = Z0 + 2; z < Z1 && n < 18; z += 3.5f) {
      if (x < x0 || x >= x1 || z < z0 || z >= z1) continue;
      if (gtamsInsideMass(x, z) || gtamsInWater(x, z) || gtamsOnBridge(x, z) || gtamsOnTravel(x, z, 1.4f) || gtamsInCarriage(x, z, -1.5f)) continue;
      if (gtamsStreetCorridor(x, z) < 12.f) continue;  // a street, not the square
      bool wall = false;
      for (int d = 0; d < 8 && !wall; d++) {
        const float a = d * TAU / 8;
        wall = gtamsInsideMass(x + cosf(a) * 6.f, z + sinf(a) * 6.f);
      }
      if (!wall) continue;
      wTable(x, z, .03f, seed++, fine);
      n++;
    }
}
// The Waterlooplein market (C-13): rows of canopied stalls on the square west of the Stopera,
// every 3.2 m along a row and 6 m between rows, only on open plaza paving (off roads and the
// tram), within 38 m of the market's middle; at most 40.
void gtamsWaterloopleinMarket(float x0, float x1, float z0, float z1, bool fine) {
  const vec2 mid{112.f, 528.f};
  const float R = 38.f;
  if (x1 < mid.x - R || x0 > mid.x + R || z1 < mid.y - R || z0 > mid.y + R) return;
  int n = 0, canopy = 3;
  for (float z = mid.y - R; z < mid.y + R && n < 40; z += 6.f)
    for (float x = mid.x - R; x < mid.x + R && n < 40; x += 3.2f) {
      if (x < x0 || x >= x1 || z < z0 || z >= z1 || len(vec2{x, z} - mid) > R) continue;
      if (gtamsInsideMass(x, z) || gtamsInWater(x, z) || gtamsOnBridge(x, z) || gtamsOnTravel(x, z, 1.6f) || gtamsInCarriage(x, z, -1.5f)) continue;
      if (gtamsStreetCorridor(x, z) < 14.f) continue;
      gtamsFlowerStall({x, z}, 0, canopy++, fine);
      n++;
    }
}
// The Magere Brug over the Amstel (C-32): the white timber double drawbridge. Its silhouette is two
// portals either side of the lifting span with the long balance beams along both sides at their
// tops, diagonal braces, a white railing, and the bulbs along the beams that light it at night.
// Drawn on the deck from C32's bridge (Kerkstraat to Nieuwe Kerkstraat).
void gtamsMagereBrug(float x0, float x1, float z0, float z1, bool fine) {
  const vec2 A{97.9f, 1030.7f}, B{132.1f, 1020.4f}, mid = (A + B) * .5f;
  if (!(mid.x >= x0 && mid.x < x1 && mid.y >= z0 && mid.y < z1)) return;  // one tile draws it
  const vec2 t = norm(B - A), n{-t.y, t.x};
  float dy = 1.2f;
  gtamsOnBridge(mid.x, mid.y, &dy);  // the deck height at the middle
  MB m = mb();
  const unsigned white = 0xf2efe6;
  auto P = [&](float along, float side, float y) { const vec2 q = mid + t * along + n * side; return vec3{q.x, dy + y, q.y}; };
  m.st = S(white, M_PAINT, .55f);
  const float hw = 2.4f, top = 6.8f;
  for (float along : {-6.f, 6.f})
    for (float side : {-hw, hw}) m.box(P(along, side, top * .5f), {.32f, top * .5f, .32f});  // the portal posts, square timber
  for (float along : {-6.f, 6.f}) m.cyl(P(along, -hw - .3f, top - .4f), P(along, hw + .3f, top - .4f), .3f, .3f, 6, true);  // their cross beams
  for (float side : {-hw, hw}) {
    m.cyl(P(-11.f, side, top - 1.4f), P(11.f, side, top - 1.4f), .32f, .32f, 6, true);  // a balance beam along each side
    for (float along : {-6.f, 6.f}) {
      const float o = along > 0 ? 1.f : -1.f;
      m.cyl(P(along, side, 1.f), P(along - o * 3.f, side, top - 1.4f), .16f, .16f, 5, false);  // braces
      m.cyl(P(along + o * 4.5f, side, top - 1.4f), P(along + o * 4.5f, side, .5f), .03f, .03f, 4, false);  // the chains to the leaf
    }
    m.cyl(P(-16.f, side, 1.05f), P(16.f, side, 1.05f), .05f, .05f, 5, false);  // railing
    if (fine)
      for (float x = -16.f; x <= 16.f; x += 1.6f) m.cyl(P(x, side, 0), P(x, side, 1.05f), .03f, .03f, 4, false);
  }
  if (fine) {  // the bulbs that outline it after dark
    m.st = S(0xffe8b0, M_GLOW, .3f, .9f);
    for (float side : {-hw, hw})
      for (float x = -11.f; x <= 11.f; x += 1.1f) m.box(P(x, side, top - 1.15f), {.06f, .06f, .06f});
    for (float along : {-6.f, 6.f})
      for (float y = .8f; y < top; y += 1.f)
        for (float side : {-hw, hw}) m.box(P(along, side * 1.08f, y), {.05f, .05f, .05f});
  }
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
}// ---- Beursplein: the square between Damrak and the Beurs van Berlage ----
// Outline and every furniture position come from OSM (tools/bake_gtams_beursplein.py ->
// beurs_data.inc): 13 trees in grates, 4 benches, 9 lamps, 2 stone fountains, a bin and Arturo
// Di Modica's bronze "Aanvallende stier" (Charging Bull, 2012). Brick herringbone paving, as in
// street-level photos of the square.
static bool gtamsBeursOwned(vec2 p, float x0, float x1, float z0, float z1) {
  return p.x >= x0 && p.x < x1 && p.y >= z0 && p.y < z1;
}
// A small round stone fountain: low basin, water, a stepped stone column with a bowl on top.
void gtamsPleinFountain(vec2 c, bool solidOn) {
  MB m = mb();
  const vec3 o{c.x, .03f, c.y};
  m.st = S(0xb8ae9c, M_STONE, .75f, 0, 1);
  lathe(m, o, {0, 1, 0}, {{1.75f, 0}, {1.75f, .42f}, {1.82f, .46f}, {1.55f, .46f}, {1.55f, .12f}}, 28);
  m.st = S(0x3a7a8a, M_WATER, .06f);
  m.cyl(o, o + vec3{0, .34f, 0}, 1.55f, 1.55f, 28);
  m.st = S(0xa89e8c, M_STONE, .7f, 0, 1);
  lathe(m, o, {0, 1, 0}, {{.42f, 0}, {.42f, .3f}, {.3f, .38f}, {.24f, 1.25f}, {.62f, 1.38f}, {.62f, 1.48f}, {.08f, 1.5f}}, 18);
  if (solidOn) solid(SOL_CYL, {c.x, 0, c.y}, {1.8f, 0, 1.8f}, 0, 0, .46f, .46f, SF_BRICK);
}
// The Charging Bull, low-poly bronze on a low stone plinth: head down, horns forward. yaw: the way it charges.
void gtamsChargingBull(vec2 c, float yaw, bool solidOn) {
  MB m = mb();
  m.X = mAt({c.x, 0, c.y}, yaw);  // local +x is the direction of the charge
  m.st = S(0x9a9488, M_STONE, .7f);
  m.box({0, .12f, 0}, {1.9f, .12f, .85f});
  m.st = S(0x6a4a2a, M_METAL, .35f, 0, .85f);  // bronze
  m.ball({-.15f, 1.05f, 0}, {1.25f, .55f, .52f}, 14, 8);  // barrel of the body
  m.ball({.55f, 1.2f, 0}, {.6f, .62f, .55f}, 12, 8);      // shoulder hump, the charge's weight forward
  m.ball({1.25f, .82f, 0}, {.42f, .32f, .3f}, 10, 6);     // lowered head
  m.ball({1.58f, .68f, 0}, {.18f, .16f, .2f}, 8, 5);      // muzzle
  for (float s : {-1.f, 1.f}) {                          // horns sweep out and forward
    m.cyl({1.25f, .98f, s * .2f}, {1.45f, 1.12f, s * .55f}, .07f, .05f, 6);
    m.cyl({1.45f, 1.12f, s * .55f}, {1.75f, 1.18f, s * .5f}, .05f, .015f, 6);
  }
  // Legs: front pair braced forward, hind pair pushing back.
  m.cyl({.75f, .95f, .25f}, {1.05f, .24f, .28f}, .13f, .09f, 8);
  m.cyl({.75f, .95f, -.25f}, {.95f, .24f, -.3f}, .13f, .09f, 8);
  m.cyl({-.95f, .9f, .25f}, {-1.4f, .24f, .32f}, .14f, .09f, 8);
  m.cyl({-.95f, .9f, -.25f}, {-1.25f, .24f, -.3f}, .14f, .09f, 8);
  m.cyl({-1.35f, 1.25f, 0}, {-1.75f, 1.55f, 0}, .06f, .03f, 6);  // tail whipping up
  if (solidOn) {
    const vec3 f = yawDir(yaw), s{-f.z, 0, f.x};
    const vec3 a = vec3{c.x, 0, c.y} - f * 1.9f - s * .85f, b = vec3{c.x, 0, c.y} + f * 1.9f + s * .85f;
    solidBox({fminf(a.x, b.x), 0, fminf(a.z, b.z)}, {fmaxf(a.x, b.x), 1.6f, fmaxf(a.z, b.z)}, SF_METAL);
  }
}
// Square cast-iron tree grate, flush with the paving, around a trunk.
void gtamsTreeGrate(vec2 c) {
  MB m = mb();
  m.X = mAt({c.x, .03f, c.y});
  m.st = S(0x2a2c2e, M_METAL, .55f);
  for (float s : {-1.f, 1.f}) {
    m.box({s * .82f, .015f, 0}, {.08f, .015f, .9f});
    m.box({0, .015f, s * .82f}, {.9f, .015f, .08f});
  }
  m.st = S(0x3a2e24, M_PLAIN, .95f);  // soil
  m.box({0, .008f, 0}, {.74f, .008f, .74f});
}
void gtamsBeurspleinLife(float x0, float x1, float z0, float z1, bool fine) {
  if (x1 <= -393.f || x0 >= -302.f || z1 <= -215.f || z0 >= -123.f) return;
  if (gtamsHitsTile(BEURSPLEIN, BEURSPLEIN_N, x0, x1, z0, z1))
    gtamsCap(BEURSPLEIN, BEURSPLEIN_TRI, BEURSPLEIN_TRI_N, .03f, S(0x7d6655, M_PAVER, .86f));
  // OSM positions, nudged only if they sit on a travel lane (the square's edge street): a few
  // lamps and a tree stand ~2.5 m off the Beursplein carriageway centreline.
  auto clear = [](vec2 &c, float margin) { return gtamsAside(&c.x, &c.y, margin); };
  for (int i = 0; i < BEURSPLEIN_LAMPS_N; i++) {
    vec2 c = BEURSPLEIN_LAMPS[i];
    if (!gtamsBeursOwned(c, x0, x1, z0, z1) || !clear(c, .45f)) continue;
    gtamsLampPost(c, atan2f(BEURSPLEIN_MID.y - c.y, BEURSPLEIN_MID.x - c.x), true);
  }
  for (int i = 0; i < BEURSPLEIN_TREES_N; i++) {
    vec2 c = BEURSPLEIN_TREES[i];
    if (!gtamsBeursOwned(c, x0, x1, z0, z1) || !clear(c, .9f)) continue;
    prop(PR_TREE_A + i % 3, {c.x, .04f, c.y}, i * 1.3f);
    if (fine) gtamsTreeGrate(c);
  }
  for (int i = 0; i < BEURSPLEIN_FOUNTAINS_N; i++) {
    vec2 c = BEURSPLEIN_FOUNTAINS[i];
    if (gtamsBeursOwned(c, x0, x1, z0, z1)) gtamsPleinFountain(c, fine);
  }
  for (int i = 0; i < BEURSPLEIN_BULL_N; i++) {
    vec2 c = BEURSPLEIN_BULL[i];
    // It charges across the square toward Damrak, away from the Beurs.
    if (gtamsBeursOwned(c, x0, x1, z0, z1)) gtamsChargingBull(c, atan2f(BEURSPLEIN_MID.y - c.y, BEURSPLEIN_MID.x - c.x), fine);
  }
  if (!fine) return;
  for (int i = 0; i < BEURSPLEIN_BENCHES_N; i++) {
    vec2 c = BEURSPLEIN_BENCHES[i];
    if (!gtamsBeursOwned(c, x0, x1, z0, z1)) continue;
    // Each bench faces the nearest fountain; the seat faces local -z, so yaw = atan2(fx, -fz).
    vec2 f = BEURSPLEIN_MID;
    float bd = 1e9f;
    for (int k = 0; k < BEURSPLEIN_FOUNTAINS_N; k++)
      if (len(BEURSPLEIN_FOUNTAINS[k] - c) < bd) {
        bd = len(BEURSPLEIN_FOUNTAINS[k] - c);
        f = BEURSPLEIN_FOUNTAINS[k];
      }
    vec2 d = norm(f - c);
    bench(c.x, c.y, atan2f(d.x, -d.y), "Beursplein Bench");
  }
  for (int i = 0; i < BEURSPLEIN_BINS_N; i++) {
    vec2 c = BEURSPLEIN_BINS[i];
    if (gtamsBeursOwned(c, x0, x1, z0, z1)) gtamsBinColumn(c, i % 4, 0, true);
  }
}
// ---- Gravenstraat: street art around Café Belgique ----
// The steeg behind the Nieuwe Kerk is plastered with stickers, tags and paste-ups, the big
// painted wall is belgique.inc (street-level photos). Reuses the NYC atlas art: tTags,
// tPosters (sticker / paste-up clusters at hand height) and tGraf (one crew piece). Walls are
// the ones that line Gravenstraat (C05_WAYS[3]) within this window; branded boards are skipped.
void gtamsGravenstraatArt(float x0, float x1, float z0, float z1) {
  static const float WX0 = -530.f, WX1 = -474.f, WZ0 = -192.f, WZ1 = -150.f;
  if (x1 <= WX0 || x0 >= WX1 || z1 <= WZ0 || z0 >= WZ1) return;
  const GtamsWay &street = C05_WAYS[3];
  auto streetD = [&](vec2 p) {
    float best = 1e9f;
    for (int k = 0; k + 1 < street.n; k++) {
      float t;
      best = fminf(best, gtamsSegDist(p.x, p.y, street.p[k], street.p[k + 1], t));
    }
    return best;
  };
  for (const GtamsUnit &u : GTAMS_UNITS) {
    if (!u.fronts) continue;
    for (int i = 0; i < u.massN; i++) {
      const GtamsMass &b = u.masses[i];
      if (!(b.cx >= x0 && b.cx < x1 && b.cz >= z0 && b.cz < z1)) continue;  // owner tile draws it
      if (b.cx < WX0 || b.cx > WX1 || b.cz < WZ0 - 20 || b.cz > WZ1 + 20) continue;
      for (int e = 0; e < b.n; e++) {
        vec2 a = b.p[e], c = b.p[(e + 1) % b.n], d = c - a;
        float w = len(d);
        if (w < 2.5f) continue;
        vec2 t = d * (1.f / w), inward{-t.y, t.x};
        if (gtamsArea(b.p, b.n) < 0) inward = inward * -1.f;
        vec2 mid = (a + c) * .5f, kerb = mid - inward * 1.2f;
        if (kerb.x < WX0 || kerb.x > WX1 || streetD(kerb) > 3.f) continue;  // faces Gravenstraat
        if (gtamsInsideMass(kerb.x, kerb.y)) continue;
        vec2 r = gtamsFrontRight(inward), o = mid - r * (w * .5f);
        if (gtamsBrandSpanHits(o, r, inward, w)) continue;  // a branded board owns this wall
        if (len(mid - vec2{-488.05f, -172.37f}) < .5f) continue;  // the painted wall beside the café (belgique.inc)
        MB m = facade({o.x, 0, o.y}, {r.x, 0, r.y}, {-inward.x, 0, -inward.y});
        Rng rng(b.seed * 31 + e * 7 + 5);
        // Sticker and paste-up clusters, a few per metre of wall, at hand height.
        const int n = std::min(14, (int)(w * 1.6f));
        for (int k = 0; k < n; k++) {
          float sw = rng.r(.16f, .42f), sh = sw * rng.r(.9f, 1.4f);
          float x = rng.r(.15f, fmaxf(.2f, w - sw - .15f)), y = rng.r(.7f, 2.4f);
          vec4 uv = rng.chance(.5f) ? tTags[rng.i(8)] : tPosters[rng.i(12)];
          decal(m, {x, y, .15f + k * .0015f}, {sw, 0, 0}, {0, sh, 0}, uv);
        }
      }
    }
  }
}
