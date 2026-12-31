// The Bloemenmarkt on the Singel (numbers 600-630): glasshouses on pontoons, gable next to gable, closed and white towards the
// water, open towards the street under striped awnings. In front: tulips in white paper, racks of bulb packets, tall branches in
// white bins, crates of bulbs, wooden tulips; dried flowers hang from the roof. After photographs (Wikimedia Commons, Category:
// Bloemenmarkt (Amsterdam)). The layout is gtamsBloomBays (query.inc); who sells and who looks: Life::survey. Members of Kit.
// Local x runs along the quay to the east, z from the water to the street, 0 on the edge of the quay.
void gtamsBloomShow(MB &m, const GtamsBloomBay &b, int what, Rng &r) {
  static const unsigned tulip[] = {0xf2c81e, 0xd8301f, 0xf2c81e, 0xe8622a, 0xd84a8a, 0xf0ece0, 0x7a2f8a, 0xe8902a};
  const float L = b.L, F = b.D;
  const Finish crate = S(0x8a6a42, M_WOOD, .85f), bin = S(0xe9e2d2, M_PLAIN, .6f), paper = S(0xf1eee6, M_PLAIN, .85f), steel = S(0x9aa0a4, M_METAL, .45f, 0, .6f);
  auto tag = [&](float x, float y, float z) {
    m.st = S(0xffffff, M_SIGN, .7f);
    m.quadUV({x - .19f, y, z}, {x + .19f, y, z}, {x + .19f, y + .27f, z - .03f}, {x - .19f, y + .27f, z - .03f}, tBloomTag[r.i(3)]);
    m.st = paper;
    m.bbox({x - .012f, y - .22f, z - .02f}, {x + .012f, y, z - .01f});
  };
  if (what == 0) {  // three steps of tulips, a colour to a stretch
    for (int j = 0; j < 3; j++) {
      const float y = .22f + .26f * j, z = F + .92f - .42f * j;
      m.st = crate;
      m.bbox({.35f, .03f, z - .2f}, {L - .35f, y, z + .2f});
      const int n = (int)((L - .8f) / .36f);
      for (int i = 0; i < n; i++) {
        const float x = .4f + (L - .8f) * (i + .5f) / n;
        m.st = paper;
        m.cyl({x, y, z}, {x, y + .26f, z}, .1f, .17f, 6, false);
        m.st = S(0x4f8a34, M_PLAIN, .9f);
        m.cyl({x, y + .24f, z}, {x, y + .33f, z}, .15f, .17f, 6, false);
        m.st = S(rgb(tulip[(i / 3 + j * 2 + b.shop * 3) & 7]) * r.r(.9f, 1.08f), M_PLAIN, .7f);
        m.cyl({x, y + .32f, z}, {x, y + .45f, z}, .185f, .1f, 6);
      }
      if (j) tag(L * (.25f + .28f * j), y + .62f, z);
    }
  } else if (what == 1) {  // racks of bulb packets
    const int n = (int)((L - .6f) / 1.05f);
    static const unsigned print[] = {0xd8301f, 0xf2c81e, 0xd84a8a, 0xe8622a, 0x3f7fc0, 0xf0ece0, 0x8a3a9a};
    for (int i = 0; i < n; i++) {
      const float x = .3f + (L - .6f) * (i + .5f) / n, z = F + .45f;
      m.st = steel;
      m.cyl({x, .03f, z}, {x, 1.95f, z}, .03f, .03f, 6);
      for (float q : {0.f, PI / 2}) m.box({x, .06f, z}, {q ? .04f : .34f, .02f, q ? .34f : .04f});
      for (int j = 0; j < 5; j++) {
        const float y = .32f + j * .33f;
        for (int k = 0; k < 8; k++) {
          const float a = k * TAU / 8 + j * .3f;
          const vec3 o{cosf(a), 0, sinf(a)}, s{-o.z, 0, o.x}, p = vec3{x, y, z} + o * .33f, u{0, .24f, 0};
          m.st = S(print[(k * 3 + j + i) % 7], M_PLAIN, .45f);
          m.quad(p + s * .1f, p - s * .1f, p - s * .1f + u - o * .05f, p + s * .1f + u - o * .05f);
          m.st = S(0xf4f2ea, M_PLAIN, .45f);  // the white head of the packet, with the name on it
          m.quad(p + s * .1f + u - o * .05f, p - s * .1f + u - o * .05f, p - s * .1f + u * 1.25f - o * .06f, p + s * .1f + u * 1.25f - o * .06f);
        }
      }
    }
    tag(L * .5f, 2.02f, F + .5f);
  } else if (what == 2) {  // branches and tall flowers in stacked white bins
    const int n = (int)((L - .6f) / .62f);
    static const unsigned tall[] = {0xc88aa8, 0xe8c02a, 0xf0e8e0, 0xb04a8a, 0xe07a3a, 0x9a78c0};
    for (int i = 0; i < n; i++)
      for (int j = 0; j < 2; j++) {
        const float x = .3f + (L - .6f) * (i + .5f) / n, z = F + .25f + .55f * j, y = j ? .03f : .5f;
        m.st = bin;
        m.bbox({x - .2f, .03f, z - .2f}, {x + .2f, y + .46f, z + .2f});
        const vec3 c = rgb(tall[(i / 2 + j * 3 + b.shop) % 6]);
        const float h = j ? .32f : .5f;
        m.st = S(0x4f7a38, M_PLAIN, .9f);
        m.cyl({x, y + .44f, z}, {x, y + .5f + h, z}, .1f, .2f, 6, false);
        m.st = S(c * r.r(.85f, 1.1f), M_PLAIN, .9f);
        for (int k = 0; k < 4; k++) m.ball({x + r.r(-.13f, .13f), y + .52f + h + r.r(-.12f, .14f), z + r.r(-.13f, .13f)}, {.12f, .13f, .12f}, 5, 3);
      }
    tag(L * .3f, .92f, F + 1.05f);
    tag(L * .72f, .92f, F + 1.05f);
  } else if (what == 3) {  // bulbs in sloping crates
    const int n = (int)((L - .6f) / .8f);
    static const unsigned bulb[] = {0xa8703a, 0x8a4a2a, 0xc89a58, 0x7a3a3a, 0xb88850};
    for (int i = 0; i < n; i++)
      for (int j = 0; j < 2; j++) {
        const float x = .3f + (L - .6f) * (i + .5f) / n, z = F + .8f - .55f * j, y = .5f + .3f * j;
        m.st = crate;
        m.bbox({x - .37f, .03f, z - .25f}, {x + .37f, y, z + .25f});
        for (float q : {-.37f, .35f}) m.bbox({x + q, y, z - .25f}, {x + q + .02f, y + .12f, z + .25f});
        m.st = S(bulb[(i + j * 2 + b.shop) % 5], M_PLAIN, .7f);
        for (int k = 0; k < 6; k++) m.ball({x - .23f + .23f * (k % 3), y + .05f, z - .1f + .2f * (k / 3)}, {.12f, .09f, .1f}, 5, 3);
        if ((i + j) & 1) tag(x, y + .4f, z - .16f);
      }
  } else {  // wooden tulips and clogs for the tourists
    m.st = crate;
    m.bbox({.35f, .03f, F + .05f}, {L - .35f, .72f, F + .75f});
    const int n = (int)((L - .8f) / .5f);
    for (int i = 0; i < n; i++) {
      const float x = .4f + (L - .8f) * (i + .5f) / n;
      if (i % 3 == 2) {  // a pair of clogs
        m.st = S(i & 1 ? 0xf0c020 : 0x2f6fb0, M_PAINT, .3f);
        for (float q : {-.09f, .09f}) {
          m.ball({x + q, .79f, F + .42f}, {.065f, .07f, .16f}, 6, 4);
          m.ball({x + q, .84f, F + .55f}, {.04f, .045f, .07f}, 5, 3);
        }
        continue;
      }
      m.st = S(i & 1 ? 0x2f6fb0 : 0xe9e2d2, M_PAINT, .4f);
      m.cyl({x, .72f, F + .4f}, {x, .98f, F + .4f}, .13f, .17f, 8, false);
      for (int k = 0; k < 7; k++) {
        const float a = k * TAU / 7, q = k ? .17f : 0;
        const vec3 e{x + cosf(a) * q, 1.36f + .05f * (k % 3), F + .4f + sinf(a) * q};
        m.st = S(0x3a7a34, M_PAINT, .5f);
        m.cyl({x + cosf(a) * .08f, .9f, F + .4f + sinf(a) * .08f}, e, .012f, .012f, 4, false);
        m.st = S(tulip[(k + i) & 7], M_PAINT, .35f);
        m.ball(e + vec3{0, .06f, 0}, {.05f, .08f, .05f}, 5, 4);
      }
    }
    tag(L * .5f, 1.72f, F + .2f);
  }
}
void gtamsBloomBayDraw(const GtamsBloomBay &b, bool fine) {
  Rng r(b.shop * 977 + b.k * 131 + 7);
  static const unsigned cloth[][2] = {{0x2f66b0, 0xf2efe6}, {0x23482f, 0x23482f}, {0xb8302a, 0xf2efe6}, {0x2a2c30, 0x2a2c30}, {0x3a8a4a, 0xf2efe6}, {0xe0a020, 0xf2efe6}};
  const unsigned *aw = cloth[b.shop % 6];
  const float L = b.L, F = b.D, B = -GTAMS_BLOOM_BACK, H = 2.75f, R = 4.15f, W = WATER_Y;
  const float yaw = atan2f(b.t.y, b.t.x);
  MB m = mb();
  m.X = mAt({b.a.x, 0, b.a.y}, yaw);
  const Finish white = S(0xe6e6e0, M_PLAIN, .5f), dark = S(0x2c3632, M_METAL, .5f), glass = S(0x84969c, M_PLAIN, .2f, 0, .2f), pane = S(0x5f7a84, M_PLAIN, .12f, 0, .3f);
  // pontoon
  m.st = S(0x3f4442, M_STONE, .85f);
  m.bbox({0, W - .7f, B - .15f}, {L, -.25f, -.06f});
  m.st = S(0x5a4a38, M_WOOD, .85f);
  m.bbox({0, -.25f, B - .2f}, {L, .06f, -.02f});
  // towards the water: white boards below, glass above, the gable
  m.st = white;
  m.bbox({0, .06f, B}, {L, 1.f, B + .08f});
  m.bbox({0, H - .1f, B - .02f}, {L, H + .06f, B + .08f});
  m.st = pane;
  m.quad({L, 1.f, B + .02f}, {0, 1.f, B + .02f}, {0, H, B + .02f}, {L, H, B + .02f});
  // roof, thick enough to be seen from below; gables of the same frosted glass
  const float e0 = B - .15f, e1 = F + .12f;
  for (float up : {.04f, 0.f}) {
    m.st = up ? glass : S(0xb8c0b8, M_PLAIN, .6f, .05f);
    const vec3 p{0, H + up, e1}, q{L * .5f, R + up, e1}, s{L * .5f, R + up, e0}, t{0, H + up, e0}, u{L, H + up, e1}, v{L, H + up, e0};
    if (up) m.quad(p, q, s, t), m.quad(q, u, v, s);
    else m.quad(t, s, q, p), m.quad(s, v, u, q);
  }
  for (float z : {B, F}) {
    m.st = glass;
    const uint32_t i = m.vert({0, H, z}, {0, 0, z > 0 ? 1.f : -1.f}, {0, 0});
    m.vert({L, H, z}, {0, 0, z > 0 ? 1.f : -1.f}, {L, 0});
    m.vert({L * .5f, R, z}, {0, 0, z > 0 ? 1.f : -1.f}, {L * .5f, 1});
    if (z > 0) m.tri(i, i + 1, i + 2);
    else m.tri(i, i + 2, i + 1);
  }
  m.st = dark;
  for (float x : {0.f, L}) {
    m.bbox({x - .05f, .03f, F - .05f}, {x + .05f, H + .05f, F + .05f});
    m.bbox({x - .06f, H, e0}, {x + .06f, H + .09f, e1});  // gutter
  }
  m.bbox({L * .5f - .05f, R + .02f, e0}, {L * .5f + .05f, R + .1f, e1});
  if (fine) {
    for (float z : {e0, e1})
      for (float s : {0.f, 1.f}) m.cyl({s * L, H + .04f, z}, {L * .5f, R + .05f, z}, .035f, .035f, 5, false);
    for (int i = 1; i < 5; i++)
      for (float s : {0.f, 1.f}) {
        const float z = lerp(e0, e1, i / 5.f);
        m.st = S(0x5c696c, M_PLAIN, .5f);
        m.cyl({s * L, H + .07f, z}, {L * .5f, R + .07f, z}, .04f, .04f, 4, false);
      }
    m.st = white;
    for (int i = 0; i <= 4; i++) m.bbox({L * i / 4 - .035f, 1.f, B - .03f}, {L * i / 4 + .035f, H, B + .05f});
    m.bbox({0, 1.85f, B - .02f}, {L, 1.91f, B + .04f});
    m.cyl({L * .5f, H, B - .01f}, {L * .5f, R, B - .01f}, .03f, .03f, 4, false);
    m.cyl({L * .5f, H, F + .01f}, {L * .5f, R, F + .01f}, .03f, .03f, 4, false);
  }
  // the ends of a shop
  for (int s = 0; s < 2; s++)
    if (s == b.k || !fine) {
      const float x = s ? L - .04f : 0;
      m.st = S(0xb4bbb6, M_PLAIN, .6f);
      m.bbox({x, .03f, B}, {x + .04f, H, F - .1f});
    }
  // inside: the back wall with its shelves, dried flowers under the roof
  m.st = S(0x35463a, M_WOOD, .85f);
  m.bbox({0, .03f, .42f}, {L, H, .5f});
  m.st = S(0x8a8478, M_STONE, .9f);
  m.quad({0, .06f, F}, {L, .06f, F}, {L, .06f, .5f}, {0, .06f, .5f});
  // potted plants on the shelves: a pot, the leaves, and most of them in flower
  static const unsigned bloom[] = {0xc84a3a, 0xe0b83a, 0xc86a92, 0xe6e0d0, 0xd07a40, 0x8a5a9a}, leaf[] = {0x3f6a34, 0x4f7f3a, 0x5d7a48, 0x6a8a4a}, pot[] = {0xa8603c, 0xd8d2c4, 0x7a4a34, 0x4a5a62};
  for (int j = 0; j < (fine ? 4 : 2); j++) {
    const float y = fine ? .45f + j * .55f : .6f + j * .95f;
    m.st = S(0x7a5c3c, M_WOOD, .8f);
    if (fine) m.bbox({.1f, y - .04f, .5f}, {L - .1f, y, .92f});
    const int n = fine ? 17 : 6;
    for (int i = 0; i < n; i++) {
      const float x = .2f + (L - .4f) * (i + .5f) / n, k = r.r(.85f, 1.15f), z = .72f;
      const int run = i / 3 + j * 2 + b.shop;  // a few of a kind together
      if (!fine) {
        m.st = S(rgb(run & 1 ? leaf[run & 3] : bloom[run % 6]) * .85f, M_PLAIN, .9f);
        m.bbox({x - .45f, y, .52f}, {x + .45f, y + .5f, .8f});
        continue;
      }
      m.st = S(pot[run & 3], M_PLAIN, .8f);
      m.cyl({x, y, z}, {x, y + .14f, z}, .075f, .1f, 6, false);
      m.st = S(rgb(leaf[(run + i) & 3]) * k, M_PLAIN, .95f);
      m.ball({x, y + .22f, z}, {.16f, .11f * k, .15f}, 6, 3);
      if (run % 4 == 3) {  // a tall green one
        m.cyl({x, y + .2f, z}, {x, y + .46f, z}, .13f, .02f, 6, false);
        continue;
      }
      m.st = S(rgb(bloom[run % 6]) * k, M_PLAIN, .85f);
      for (int q = 0; q < 3; q++) m.ball({x - .08f + .08f * q, y + .29f + .04f * (q & 1), z + .05f}, {.055f, .05f, .055f}, 5, 3);
    }
  }
  if (fine) {
    static const unsigned dry[] = {0xb08ab8, 0xd8a0a8, 0xd8b878, 0xa85a5a, 0x8a9a6a, 0xe8d8b8};
    for (int j = 0; j * .85f + 1.2f < F; j++)
      for (int i = 0; i < 9; i++) {
        const float x = L * (i + .5f) / 9, z = F - .35f - j * .85f, y = r.r(2.62f, 2.72f);
        m.st = S(rgb(dry[r.i(6)]) * r.r(.85f, 1.1f), M_PLAIN, .95f);
        m.cyl({x, y, z}, {x, y - .34f, z}, .03f, .15f, 5);
      }
    m.st = S(0xfff0cc, M_GLOW, .5f, .35f);
    m.bbox({.4f, H - .12f, F * .6f}, {L - .4f, H - .07f, F * .6f + .07f});
  }
  // awning and board
  const float a0 = F + .06f, a1 = F + 1.65f, y0 = H - .04f, y1 = 2.28f;
  const int n = aw[0] == aw[1] ? 1 : fine ? 20 : 8;
  for (int i = 0; i < n; i++) {
    const float p = L * i / n, q = L * (i + 1) / n;
    m.st = S(aw[i & 1], M_CLOTH, .9f);
    m.quad({p, y1, a1}, {q, y1, a1}, {q, y0, a0}, {p, y0, a0});
    m.quad({p, y0 - .02f, a0}, {q, y0 - .02f, a0}, {q, y1 - .02f, a1}, {p, y1 - .02f, a1});
    m.quad({p, y1 - .2f, a1}, {q, y1 - .2f, a1}, {q, y1, a1}, {p, y1, a1});
    m.quad({q, y1 - .2f, a1 - .01f}, {p, y1 - .2f, a1 - .01f}, {p, y1, a1 - .01f}, {q, y1, a1 - .01f});
  }
  m.st = S(0xffffff, M_SIGN, .6f, .06f);
  m.quadUV({L * .5f - 2.1f, H + .04f, F + .16f}, {L * .5f + 2.1f, H + .04f, F + .16f}, {L * .5f + 2.1f, H + .5f, F + .16f}, {L * .5f - 2.1f, H + .5f, F + .16f}, tBloomSign[(b.shop * 2 + b.k) % 6]);
  // what is for sale
  const int what = (b.shop * 2 + b.k * 3) % 5;
  if (!fine) {
    static const unsigned far_[] = {0xe0982a, 0xc86a5a, 0xc890a0, 0x9a6a3a, 0x8a7a8a};
    m.st = S(far_[what], M_PLAIN, .85f);
    m.bbox({.3f, .03f, F + .05f}, {L - .3f, .95f, F + 1.f});
    return;
  }
  gtamsBloomShow(m, b, what, r);
  if (b.k == 0) {  // a palm in a terracotta pot at the corner of the shop
    const vec3 p{.12f, .03f, F + .55f};
    m.st = S(0xb8582c, M_STONE, .8f);
    m.cyl(p, p + vec3{0, .5f, 0}, .2f, .28f, 10);
    m.st = S(0x6a5238, M_WOOD, .9f);
    m.cyl(p + vec3{0, .5f, 0}, p + vec3{0, 1.15f, 0}, .08f, .06f, 6, false);
    for (int i = 0; i < 11; i++) {
      const float a = i * 2.4f, up = .25f + .05f * (i % 5);
      const vec3 o{cosf(a), 0, sinf(a)}, s = vec3{-o.z, 0, o.x} * .05f, c = p + vec3{0, 1.15f, 0}, k = c + o * .32f + vec3{0, up, 0}, e = c + o * .62f + vec3{0, up - .22f, 0};
      m.st = S(i & 1 ? 0x3f7a34 : 0x558a3c, M_PLAIN, .8f);
      m.quad(c - s * .5f, c + s * .5f, k + s, k - s), m.quad(k - s, k + s, c + s * .5f, c - s * .5f);
      m.quad(k - s, k + s, e + s * .1f, e - s * .1f), m.quad(e - s * .1f, e + s * .1f, k + s, k - s);
    }
  }
  auto block = [&](float za, float zb, float lo, float hi) {
    const vec2 c = b.at(L * .5f, (za + zb) * .5f);
    solid(SOL_BOX, {c.x, 0, c.y}, {L * .5f, 0, (zb - za) * .5f}, yaw, lo, hi, hi, SF_WOOD, true);
  };
  block(B - .15f, .5f, W - 1, H + .5f);
  block(F - .05f, F + 1.f, 0, .95f);
}
void gtamsBloemenmarkt(float x0, float x1, float z0, float z1, bool fine) {
  if (x1 < -745 || x0 > -485 || z1 < 612 || z0 > 682) return;
  for (const GtamsBloomBay &b : gtamsBloomBays()) {
    const vec2 c = b.at(b.L * .5f, 0);
    if (c.x >= x0 && c.x < x1 && c.y >= z0 && c.y < z1) gtamsBloomBayDraw(b, fine);
  }
}
