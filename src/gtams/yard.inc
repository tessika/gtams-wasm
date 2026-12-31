// ---- Food Center Amsterdam and the Centrale Markthal (Jan van Galenstraat) ----
// Centrale Markthal, N. Lansdorp 1934 (rijksmonument 526739): a free-standing block of 70 x 100 m in yellow brick. Four storeys under
// one broad saddle roof with rooflights right across it, a blind gable with a clock at each end; along the sides loading doors,
// over them the jutting floor of the cold stores, each door between two level windows, then two floors of ten-pane windows.
void lmMarkthal(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  const GtamsLmBox o = gtamsLmBoxOf(b);
  const bool along = o.hu >= o.hv;
  const vec2 u = along ? o.u : o.v, v = along ? o.v : o.u;
  const float hu = std::max(o.hu, o.hv) - 5.f, hv = std::min(o.hu, o.hv) - 3.f;  // the stairs and porches stand outside the block
  const float EAVE = 16.6f, TOP = 28.f, JUT = 1.3f;
  const Finish brick = S(0xc9a765, M_BRICK, .85f), dark = S(0xa98848, M_BRICK, .85f), stone = S(0xcfc8b8, M_STONE, .8f), glass = S(0x2b3a42, M_PLAIN, .12f), door = S(0x2f5a46, M_PLAIN, .6f),
               frame = S(0xe8e4d8, M_PLAIN, .6f);
  auto in = [&](vec2 p) { return lmIn(p, x0, x1, z0, z1); };
  auto pane = [&](MB &m, float cx, float y, float w, float h, float z, int bars) {
    m.st = frame;
    gfRect(m, cx - w * .5f - .07f, y - .07f, cx + w * .5f + .07f, y + h + .07f, z);
    m.st = glass;
    gfRect(m, cx - w * .5f, y, cx + w * .5f, y + h, z + .02f);
    if (!fine) return;
    m.st = frame;
    for (int i = 1; i < bars; i++) gfRect(m, cx - w * .5f, y + h * i / bars - .025f, cx + w * .5f, y + h * i / bars + .025f, z + .04f);
    gfRect(m, cx - .03f, y, cx + .03f, y + h, z + .045f);
  };
  // the long sides, bay by bay
  const int BAYS = 15;
  for (float s : {-1.f, 1.f}) {
    const vec2 A = o.c - u * hu + v * (s * hv), B = o.c + u * hu + v * (s * hv);
    float W;
    MB f = lmFront(A, B, o.c, 0, W);
    const float bw = W / BAYS;
    for (int i = 0; i < BAYS; i++) {
      const float a = i * bw, c = a + bw * .5f;
      if (!in(lmWorld(f, c))) continue;
      f.st = brick;
      f.quad({a, 0, 0}, {a + bw, 0, 0}, {a + bw, 4.7f, 0}, {a, 4.7f, 0});
      f.quad({a, 4.7f, JUT}, {a + bw, 4.7f, JUT}, {a + bw, 8.6f, JUT}, {a, 8.6f, JUT});
      f.quad({a, 8.6f, 0}, {a + bw, 8.6f, 0}, {a + bw, EAVE, 0}, {a, EAVE, 0});
      f.st = stone;
      f.quad({a, 4.7f, 0}, {a + bw, 4.7f, 0}, {a + bw, 4.7f, JUT}, {a, 4.7f, JUT});
      f.quad({a, 4.7f, JUT}, {a + bw, 4.7f, JUT}, {a + bw, 4.7f, 0}, {a, 4.7f, 0});
      f.bbox({a, 8.6f, 0}, {a + bw, 8.75f, JUT + .08f});
      f.bbox({a, EAVE - .3f, 0}, {a + bw, EAVE, .9f});  // the eaves
      for (float e : {a, a + bw - .01f})
        if ((e == a && !i) || (e != a && i == BAYS - 1)) f.bbox({e - .01f, 4.7f, 0}, {e + .02f, 8.6f, JUT});
      f.st = i == 4 || i == 10 ? S(0x15181a, M_PLAIN, .9f) : door;  // two gateways, the rest loading doors
      const float dw = i == 4 || i == 10 ? 2.5f : 1.45f;
      gfRect(f, c - dw, .02f, c + dw, i == 4 || i == 10 ? 4.3f : 3.5f, .04f);
      if (dw < 2) {
        f.st = frame;
        gfRect(f, c - .03f, .02f, c + .03f, 3.5f, .06f);
      }
      pane(f, a + .95f, 1.3f, 1.1f, 2.1f, .02f, 5);
      f.st = door;  // the cold store's door with its hoist beam
      gfRect(f, c - .75f, 5.f, c + .75f, 7.7f, JUT + .03f);
      f.st = stone;
      gfRect(f, a + .5f, 7.75f, a + bw - .5f, 8.05f, JUT + .04f);
      f.box({c, EAVE - .75f, .9f}, {.14f, .2f, .9f});
      for (float e : {-1.f, 1.f}) pane(f, c + e * 1.95f, 6.7f, 1.7f, .95f, JUT + .02f, 2);
      for (int fl = 0; fl < 2; fl++)
        for (int k = 0; k < 3; k++) pane(f, a + (k + .5f) * bw / 3, 9.6f + fl * 3.5f, 1.35f, 2.1f, .02f, 5);
    }
  }
  // the short sides: 21 windows a floor, the gable, the clock
  for (float s : {-1.f, 1.f}) {
    const vec2 A = o.c + u * (s * hu) - v * hv, B = o.c + u * (s * hu) + v * hv;
    float W;
    MB f = lmFront(A, B, o.c, 0, W);
    const float bw = W / 7;
    for (int i = 0; i < 7; i++) {
      const float a = i * bw, c = a + bw * .5f;
      if (!in(lmWorld(f, c))) continue;
      auto roof = [&](float x) { return EAVE + (TOP - EAVE) * (1 - fabsf(x - W * .5f) / (W * .5f)); };
      f.st = brick;
      f.quad({a, 0, 0}, {a + bw, 0, 0}, {a + bw, EAVE, 0}, {a, EAVE, 0});
      const float ra = roof(a), rb = roof(a + bw), rm = i == 3 ? TOP : (ra + rb) * .5f;
      f.quad({a, EAVE, 0}, {c, EAVE, 0}, {c, rm, 0}, {a, ra, 0});
      f.quad({c, EAVE, 0}, {a + bw, EAVE, 0}, {a + bw, rb, 0}, {c, rm, 0});
      f.st = dark;
      gfRect(f, a, 4.55f, a + bw, 4.8f, .03f);
      gfRect(f, a, EAVE - .1f, a + bw, EAVE + .2f, .03f);
      for (int k = 0; k < 3; k++) {
        const float x = a + (k + .5f) * bw / 3;
        for (int fl = 0; fl < 3; fl++) pane(f, x, 5.6f + fl * 3.7f, 1.5f, 2.2f, .02f, 5);
        pane(f, x, 1.1f, 2.2f, 2.3f, .02f, 4);  // the window band of the ground floor
      }
      if (i == 1 || i == 3 || i == 5) {  // three entrances
        f.st = dark;
        gfRect(f, c - 1.9f, 0, c + 1.9f, 4.4f, .06f);
        f.st = door;
        gfRect(f, c - 1.3f, .02f, c + 1.3f, 3.6f, .09f);
      }
      if (i == 3) {
        const float y = TOP - 4.4f;
        f.st = S(0x23282a, M_PLAIN, .4f);
        f.cyl({c, y, 0}, {c, y, .3f}, 1.75f, 1.75f, 24);
        f.st = S(0xf3f0e6, M_GLOW, .4f, .12f);
        f.cyl({c, y, .3f}, {c, y, .34f}, 1.55f, 1.55f, 24);
        f.st = S(0x23282a, M_PLAIN, .4f);
        for (int k = 0; k < 12; k++) {
          const float g = TAU * k / 12;
          f.box({c + cosf(g) * 1.32f, y + sinf(g) * 1.32f, .36f}, {.07f, .07f, .02f});
        }
        f.cyl({c, y, .38f}, {c + .55f, y + .5f, .38f}, .07f, .05f, 4);
        f.cyl({c, y, .38f}, {c - .2f, y + 1.15f, .38f}, .05f, .035f, 4);
      }
    }
    // at the front (the Jan van Galenstraat end): two stair blocks with corner glass, and the porch on brick columns
    if (s * u.y > 0)
      for (float e : {-1.f, 1.f}) {
        const float cx = W * .5f + e * (W * .5f - 3.4f);
        if (!in(lmWorld(f, cx, 2))) continue;
        f.st = brick;
        f.bbox({cx - 3.6f, 0, 0}, {cx + 3.6f, 13.2f, 4.6f});
        f.st = stone;
        f.bbox({cx - 3.75f, 13.2f, 0}, {cx + 3.75f, 13.5f, 4.75f});
        for (int fl = 0; fl < 3; fl++) pane(f, cx - e * 2.2f, 2.2f + fl * 3.8f, 1.9f, 2.6f, 4.62f, 6);
        f.st = stone;
        if (e > 0) {
          f.bbox({cx - 8.6f, 3.9f, 0}, {cx - 3.6f, 4.25f, 5.2f});
          f.st = dark;
          for (float q : {-8.1f, -4.3f}) f.bbox({cx + q - .3f, 0, 4.4f}, {cx + q + .3f, 3.9f, 5.f});
        }
      }
  }
  // the roof in slices, a rooflight across in every other one
  const int N = 14;
  for (int i = 0; i < N; i++)
    for (float s : {-1.f, 1.f}) {
      const float ua = -hu - .4f + (2 * hu + .8f) * i / N, ub = -hu - .4f + (2 * hu + .8f) * (i + 1) / N;
      for (int k = 0; k < 2; k++) {
        const float qa = k * .5f, qb = qa + .5f, HV = hv + .9f;
        auto P = [&](float a, float q, float up) {
          const vec2 w = o.c + u * a + v * (s * HV * (1 - q));
          return vec3{w.x, EAVE + (TOP - EAVE) * q + up, w.y};
        };
        const vec3 mid = P((ua + ub) * .5f, (qa + qb) * .5f, 0);
        if (!in({mid.x, mid.z})) continue;
        MB m = mb();
        auto up = [&](vec3 A, vec3 B, vec3 C, vec3 D) { cross(B - A, D - A).y > 0 ? m.quad(A, B, C, D) : m.quad(D, C, B, A); };
        m.st = S(0x5c6266, M_CORRUGATE, .7f);
        up(P(ua, qa, 0), P(ub, qa, 0), P(ub, qb, 0), P(ua, qb, 0));
        const float a = lerp(ua, ub, .28f), c = lerp(ua, ub, .72f);
        const float q0 = k ? qa : .06f, q1 = k ? .96f : qb;
        m.st = S(0x9db4ba, M_PLAIN, .12f);
        up(P(a, q0, .35f), P(c, q0, .35f), P(c, q1, .35f), P(a, q1, .35f));
        m.st = frame;
        for (float e : {a, c}) up(P(e - .12f, q0, .38f), P(e + .12f, q0, .38f), P(e + .12f, q1, .38f), P(e - .12f, q1, .38f));
      }
    }
  if (fine && in({b.cx, b.cz})) gtamsCollision(b.p, b.tri, b.tn, 0, EAVE);
}
// A box lorry backed up to a wall: o on the wall, n the way out.
void gtamsDockTruck(vec2 o, vec2 n, unsigned h, bool fine) {
  static const unsigned box_[] = {0xe9e7e0, 0xe9e7e0, 0x2f7a46, 0xc43a2a, 0x2a5a9a, 0xe0a42e};
  static const unsigned cab_[] = {0xe9e7e0, 0x2a5a9a, 0xa32a22, 0x30363a};
  const vec2 c = o + n * 5.2f;
  const float yaw = atan2f(n.y, n.x);
  MB m = mb();
  m.X = mAt({c.x, .03f, c.y}, yaw);
  m.st = S(box_[h % 6], M_PLAIN, .5f);
  m.bbox({-4.1f, 1.05f, -1.25f}, {1.9f, 3.6f, 1.25f});
  m.st = S(cab_[(h >> 4) & 3], M_PLAIN, .35f);
  m.bbox({2.15f, .55f, -1.15f}, {4.1f, 2.75f, 1.15f});
  m.st = S(0x12171b, M_PLAIN, .1f);
  m.bbox({4.1f, 1.65f, -1.f}, {4.13f, 2.5f, 1.f});
  for (float s : {-1.f, 1.f}) m.bbox({2.9f, 1.65f, s > 0 ? 1.15f : -1.17f}, {3.9f, 2.4f, s > 0 ? 1.17f : -1.15f});
  m.st = S(0x2a2c2e, M_PLAIN, .8f);
  m.bbox({-4.f, .6f, -.9f}, {2.2f, 1.05f, .9f});
  for (float x : {-2.9f, 3.1f})
    for (float s : {-1.f, 1.f}) m.cyl({x, .48f, s * .85f}, {x, .48f, s * 1.18f}, .48f, .48f, fine ? 12 : 6);
  // the dock: a dark roller door and its bumper, beside it pallets with crates
  m.st = S(0x3c4448, M_CORRUGATE, .7f);
  m.bbox({-5.16f, .9f, -1.5f}, {-5.08f, 3.9f, 1.5f});
  m.st = S(0xd8b020, M_PLAIN, .7f);
  for (float s : {-1.f, 1.f}) m.bbox({-5.16f, .3f, s * 1.65f - .1f}, {-4.9f, 3.9f, s * 1.65f + .1f});
  if (!fine) return;
  solid(SOL_BOX, {c.x, 0, c.y}, {4.1f, 0, 1.25f}, yaw, 0, 3.6f, 3.6f, SF_METAL, true);
  if ((h >> 7) & 1) {
    static const unsigned crate[] = {0x2f7a46, 0xc8742a, 0x2a5a9a, 0x7a5a3a};
    const float z = (h >> 8) & 1 ? 2.05f : -2.05f;  // (the bays are 4.4 m apart: this just fits between two lorries)
    for (int k = 0; k < 1 + (int)((h >> 9) % 3); k++) {
      m.st = S(0x9a7a50, M_WOOD, .9f);
      m.box({-3.9f + k * 1.35f, .1f, z}, {.55f, .08f, .4f});
      m.st = S(crate[(h >> (10 + k)) & 3], M_PLAIN, .8f);
      m.box({-3.9f + k * 1.35f, .18f + .3f * (1 + ((h >> (12 + k)) & 1)), z}, {.52f, .3f * (1 + ((h >> (12 + k)) & 1)), .38f});
    }
  }
}
// A block going up: concrete floors on columns, and the tower crane beside it.
void gtamsBuildFrame(vec2 c, float yaw, int k, bool fine) {
  MB m = mb();
  m.X = mAt({c.x, 0, c.y}, yaw);
  const int floors = 2 + (k * 2) % 5;
  m.st = S(0xa7a49c, M_PLAIN, .9f);
  for (int f = 0; f <= floors; f++) m.bbox({-15, f * 3.1f, -6.5f}, {15, f * 3.1f + .3f, 6.5f});
  for (int f = 0; f < floors; f++)
    for (float x = -14.4f; x <= 14.5f; x += 7.2f)
      for (float z : {-6.f, 0.f, 6.f}) m.bbox({x - .22f, f * 3.1f + .3f, z - .22f}, {x + .22f, f * 3.1f + 3.1f, z + .22f}, 4);
  m.bbox({-3, 0, -2.2f}, {3, floors * 3.1f + 3.4f, 2.2f});  // the stair core
  m.st = S(0x8a5a34, M_METAL, .8f, 0, .3f);
  if (fine)
    for (float x = -14; x <= 14; x += 2)
      for (float z : {-6.2f, 6.2f}) m.cyl({x, floors * 3.1f + .3f, z}, {x, floors * 3.1f + 1.5f, z}, .03f, .03f, 3, false);
  if (fine) solid(SOL_BOX, {c.x, 0, c.y}, {15, 0, 6.5f}, yaw, 0, floors * 3.1f + .3f, floors * 3.1f + .3f, SF_CONCRETE, true);
  if (k & 1) return;
  const float H = 38.f + k * 4;  // the crane
  const vec3 q{0, 0, 9.6f};
  m.st = S(0xe2b21e, M_METAL, .5f);
  for (float x : {-.8f, .8f})
    for (float z : {-.8f, .8f}) m.cyl(q + vec3{x, 0, z}, q + vec3{x, H, z}, .09f, .09f, 4, false);
  for (float y = 0; y < H - 2; y += 2.4f)
    for (float s : {-.8f, .8f}) {
      m.cyl(q + vec3{-.8f, y, s}, q + vec3{.8f, y + 2.4f, s}, .05f, .05f, 3, false);
      m.cyl(q + vec3{s, y, -.8f}, q + vec3{s, y + 2.4f, .8f}, .05f, .05f, 3, false);
    }
  m.box(q + vec3{0, H + .6f, 0}, {1.f, .7f, 1.f});
  for (float z : {-.6f, .6f}) m.cyl(q + vec3{-13, H + 1.5f, z}, q + vec3{34, H + 1.5f, z}, .09f, .09f, 4, false);
  m.cyl(q + vec3{-13, H + 2.8f, 0}, q + vec3{34, H + 2.6f, 0}, .09f, .09f, 4, false);
  for (float x = -13; x < 33; x += 2.6f)
    for (float z : {-.6f, .6f}) m.cyl(q + vec3{x, H + 1.5f, z}, q + vec3{x + 1.3f, H + 2.7f, 0}, .04f, .04f, 3, false);
  m.st = S(0x8d8a84, M_PLAIN, .9f);
  m.box(q + vec3{-11, H + .7f, 0}, {1.6f, 1.1f, .8f});
  m.bbox(q + vec3{-2.4f, 0, -2.4f}, q + vec3{2.4f, .6f, 2.4f});
  m.st = S(0x1f2224, M_METAL, .6f);
  m.cyl(q + vec3{21, H + 1.5f, 0}, q + vec3{21, H - 14, 0}, .03f, .03f, 3, false);
}
void gtamsYard(float x0, float x1, float z0, float z1, bool fine) {
  if (x1 < -2640 || x0 > -2180 || z1 < -1290 || z0 > -320) return;
  auto mine = [&](vec2 p) { return p.x >= x0 && p.x < x1 && p.y >= z0 && p.y < z1; };
  auto ground = [&](const vec2(*t)[3], int n, float y, Finish f) {
    MB m = mb();
    m.st = f;
    for (int i = 0; i < n; i++) {
      const vec2 *q = t[i];
      if (std::max({q[0].x, q[1].x, q[2].x}) < x0 || std::min({q[0].x, q[1].x, q[2].x}) > x1 || std::max({q[0].y, q[1].y, q[2].y}) < z0 || std::min({q[0].y, q[1].y, q[2].y}) > z1) continue;
      lmCap(m, q, 3, y, x0, x1, z0, z1);
    }
  };
  ground(YARD_ASPHALT, YARD_ASPHALT_N, .034f, S(0x4c4d4e, M_ASPHALT, .92f));
  ground(YARD_SAND, YARD_SAND_N, .034f, S(0x7d6d52, M_PLAIN, .98f));
  MB road = mb();
  road.st = S(0x2f3134, M_ASPHALT, .86f);
  for (int i = 0; i < YARD_WAYS_N; i++) {
    const GtamsWay &w = YARD_WAYS[i];
    if (!gtamsHitsTile(w.p, w.n, x0, x1, z0, z1)) continue;
    for (int k = 0; k + 1 < w.n; k++) {
      vec2 a = w.p[k], b = w.p[k + 1];
      if (gtamsClipSeg(a, b, x0 - 1.2f, x1 + 1.2f, z0 - 1.2f, z1 + 1.2f)) gtamsRibbonSeg(road, a, b, w.width, 0, .048f, 0);
    }
  }
  for (int i = 0; i < YARD_TRUCKS_N; i++) {
    const vec2 *t = YARD_TRUCKS[i];
    if (mine(t[0] + t[1] * 5.2f)) gtamsDockTruck(t[0], t[1], gfHash(i + 1u, 77u), fine);
  }
  for (int i = 0; i < YARD_FRAMES_N; i++)
    if (mine({YARD_FRAMES[i][0], YARD_FRAMES[i][1]})) gtamsBuildFrame({YARD_FRAMES[i][0], YARD_FRAMES[i][1]}, YARD_FRAMES[i][2], i, fine);
}

// Car parks: the asphalt and a white line on either side of each bay. The cars are the traffic system's (Traffic::park).
void gtamsLots(float x0, float x1, float z0, float z1, bool fine) {
  MB m = mb();
  m.st = S(0x55565a, M_ASPHALT, .92f);
  for (int i = 0; i < LOTS_GROUND_N; i++) {
    const vec2 *q = LOTS_GROUND[i];
    if (std::max({q[0].x, q[1].x, q[2].x}) < x0 || std::min({q[0].x, q[1].x, q[2].x}) > x1 || std::max({q[0].y, q[1].y, q[2].y}) < z0 || std::min({q[0].y, q[1].y, q[2].y}) > z1) continue;
    lmCap(m, q, 3, .041f, x0, x1, z0, z1);
  }
  if (!fine) return;
  for (int i = 0; i < LOTS_BAYS_N; i++) {
    const vec3 &b = LOTS_BAYS[i];
    if (b.x < x0 || b.x >= x1 || b.y < z0 || b.y >= z1) continue;
    MB l = mb();
    l.X = mAt({b.x, .047f, b.y}, b.z);
    l.st = S(0xe4e2dc, M_PLAIN, .7f);
    for (float s : {-1.28f, 1.28f}) l.quad({-2.4f, 0, s + .05f}, {2.4f, 0, s + .05f}, {2.4f, 0, s - .05f}, {-2.4f, 0, s - .05f});
  }
}

// The open ground between it all: gardens inside the blocks, ballast between the tracks, and trees, benches and racks on the little squares.
void gtamsPlazas(float x0, float x1, float z0, float z1, bool fine) {
  auto ground = [&](const vec2(*t)[3], int n, float y, Finish f) {
    MB m = mb();
    m.st = f;
    for (int i = 0; i < n; i++) {
      const vec2 *q = t[i];
      if (std::max({q[0].x, q[1].x, q[2].x}) < x0 || std::min({q[0].x, q[1].x, q[2].x}) > x1 || std::max({q[0].y, q[1].y, q[2].y}) < z0 || std::min({q[0].y, q[1].y, q[2].y}) > z1) continue;
      lmCap(m, q, 3, y, x0, x1, z0, z1);
    }
  };
  ground(PLAZA_GARDEN, PLAZA_GARDEN_N, .03f, S(0x50622f, M_GRASS, .95f));
  ground(PLAZA_BALLAST, PLAZA_BALLAST_N, .02f, S(0x5f5a52, M_PLAIN, .98f));
  if (!fine) return;
  const size_t before = props.size();  // whatever stands there already comes first
  MB m = mb();
  for (int i = 0; i < PLAZA_PROPS_N; i++) {
    const GtamsPlazaProp &q = PLAZA_PROPS[i];
    if (q.x < x0 || q.x >= x1 || q.z < z0 || q.z >= z1) continue;
    if (q.kind == 4) {
      static const unsigned LEAF[4] = {0x46592a, 0x55652c, 0x6b7a35, 0x7a6a30};
      const float r = .6f + (i & 7) * .07f;
      m.crown({q.x, r * .7f, q.z}, {r, r * .8f, r}, rgb(LEAF[(i >> 3) & 3]), q.yaw);
      continue;
    }
    bool free_ = true;
    for (size_t k = 0; k < before && free_; k++) free_ = fabsf(props[k].p.x - q.x) > 2.6f || fabsf(props[k].p.z - q.z) > 2.6f;
    if (!free_) continue;
    static const int KIND[4] = {PR_TREE_A, PR_BENCH, PR_BIKERACK, PR_PLANTER};
    prop(KIND[q.kind] + (q.kind ? 0 : i % 3), {q.x, 0, q.z}, q.yaw);
  }
}
