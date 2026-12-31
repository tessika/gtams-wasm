// The houseboats (woonboten): the real ones that fit in our canals (houseboats_data.inc, tools/bake_gtams_houseboats.py).
// Two kinds: the ark, a flat-roofed house on a concrete tub, and the old barge with its wheelhouse. Members of Kit.
void gtamsHouseboat(const GtamsHouseboat &h, int id, bool fine) {
  Rng r(id * 7919 + 13);
  static const unsigned wallC[] = {0x3f5a4a, 0xe8e2d2, 0x2f3f52, 0x7a3a2c, 0x9a7a50, 0x5a6a72, 0xc8b48a, 0x2a2c30, 0x6f8a94, 0x8a5a3a},
                        hullC[] = {0x17191c, 0x1d2a3a, 0x24382c, 0x4a1c18, 0x202224};
  const bool barge = h.L > 15 && h.B < 5.6f && r.chance(.45f);
  const vec3 c{h.x, 0, h.z}, f = yawDir(h.yaw), rt{-f.z, 0, f.x};
  MB m = mb();
  m.X = mAt(c - f * (h.L * .5f), h.yaw);
  const float L = h.L, B = h.B, W = WATER_Y;
  const Finish wall = S(wallC[r.i(10)], r.chance(.6f) ? M_WOOD : M_PAINT, .7f), white = S(0xeeebe2, M_PAINT, .5f);
  const float deck = W + (barge ? 1.05f : .55f), top = deck + (barge ? 1.15f : 2.45f), a = barge ? L * .26f : .9f, b = barge ? L * .80f : L - 1.1f,
              w = B * .5f - (barge ? .75f : .45f);
  if (barge) {
    hull(m, L, B, deck, .9f, S(hullC[r.i(5)], M_PAINT, .5f), 0x5a1e18, fine ? 10 : 5, .80f, .35f, .85f);
    m.st = S(0x6a6e6c, M_PAINT, .7f);
    deckTop(m, L, B, deck - .06f, .80f, .85f, .35f, fine ? 8 : 4);
  } else {
    m.st = S(0x3c3e40, M_STONE, .8f);
    m.bbox({0, W - .9f, -B * .5f}, {L, deck, B * .5f}, 16 | 8 | 1 | 2);
    m.st = S(0x8a7456, M_WOOD, .8f);
    m.quad({0, deck, B * .5f}, {L, deck, B * .5f}, {L, deck, -B * .5f}, {0, deck, -B * .5f});
  }
  m.st = wall;
  m.bbox({a, deck - .1f, -w}, {b, top, w}, 16 | 8 | 1 | 2);
  m.st = S(barge ? 0x4a4e50 : 0x55585a, M_ROOF, .8f);
  m.bbox({a - .15f, top, -w - .15f}, {b + .15f, top + .12f, w + .15f});
  const float x1 = barge ? L * .23f : 0, x0 = barge ? L * .07f : 0;
  if (barge) {  // the wheelhouse aft
    m.st = white;
    m.bbox({x0, deck - .1f, -w * .8f}, {x1, deck + 1.0f, w * .8f}, 16 | 8 | 1 | 2);
    m.st = S(0xffffff, M_WINDOW, .1f);
    for (float q : {-1.f, 1.f}) {
      const vec3 p{q > 0 ? x0 : x1, deck + 1.0f, q * w * .8f}, s{q > 0 ? x1 : x0, deck + 1.0f, q * w * .8f}, u{0, .75f, 0};
      m.quadUV(p, s, s + u, p + u, {0, 1, x1 - x0, 1.75f});
    }
    m.quadUV({x1, deck + 1.0f, w * .8f}, {x1, deck + 1.0f, -w * .8f}, {x1, deck + 1.75f, -w * .8f}, {x1, deck + 1.75f, w * .8f}, {0, 1, w * 1.6f, 1.75f});
    m.quadUV({x0, deck + 1.0f, -w * .8f}, {x0, deck + 1.0f, w * .8f}, {x0, deck + 1.75f, w * .8f}, {x0, deck + 1.75f, -w * .8f}, {0, 1, w * 1.6f, 1.75f});
    m.st = S(0x6a4428, M_WOOD, .6f);
    m.bbox({x0 - .2f, deck + 1.75f, -w * .8f - .2f}, {x1 + .2f, deck + 1.87f, w * .8f + .2f});
  }
  // the windows along both sides, white frames round them
  const float wy = deck + (barge ? .45f : .85f), wh = barge ? .5f : 1.1f, ww = barge ? .9f : 1.5f, step = barge ? 2.f : 2.7f;
  const int n = std::max(1, (int)((b - a - .6f) / step)), door = barge ? -1 : r.i(n);
  const float door1 = r.chance(.5f) ? 1.f : -1.f;
  for (float q : {-1.f, 1.f})
    for (int i = 0; i < n; i++) {
      const float x = a + (b - a) * (i + .5f) / n, z = q * w;
      const bool dr = i == door && q == door1;
      if (fine || dr) {
        m.st = dr ? S(0x7a2a20, M_PAINT, .5f) : white;
        const float y0 = dr ? deck : wy - .08f, y1 = dr ? deck + 2.05f : wy + wh + .08f, hw = dr ? .48f : ww * .5f + .08f;
        m.bbox({x - hw, y0, q > 0 ? z : z - .05f}, {x + hw, y1, q > 0 ? z + .05f : z}, 0x1f ^ (q > 0 ? 32 : 0));
      }
      if (dr) continue;
      m.st = S(0xffffff, M_WINDOW, .1f);
      const vec3 p{x - q * ww * .5f, wy, z + q * .062f}, s{x + q * ww * .5f, wy, z + q * .062f}, u{0, wh, 0};
      m.quadUV(p, s, s + u, p + u, {x + id * 3, 1, x + id * 3 + ww, 1 + wh});
    }
  if (!fine) return;
  solid(SOL_BOX, c, {L * .5f, 0, B * .5f}, h.yaw, W - 1, deck, deck, SF_WOOD);
  solid(SOL_BOX, c + f * ((a + b - L) * .5f), {(b - a) * .5f, 0, w}, h.yaw, deck, top + .12f, top + .12f, SF_WOOD);
  if (barge) solid(SOL_BOX, c + f * ((x0 + x1 - L) * .5f), {(x1 - x0) * .5f, 0, w * .8f}, h.yaw, deck, deck + 1.87f, deck + 1.87f, SF_WOOD);
  auto plant = [&](float x, float z, float y) {
    m.st = S(r.chance(.5f) ? 0xa85a38 : 0x3a4a6a, M_STONE, .8f);
    m.cyl({x, y, z}, {x, y + .32f, z}, .15f, .2f, 7, true);
    static const unsigned leaf[] = {0x4c7a2e, 0x3a6a34, 0xc0406a, 0xe0a830, 0x7a9a48};
    m.st = S(leaf[r.i(5)], M_PLAIN, .95f);
    m.ball({x, y + .5f, z}, {.27f, .26f, .27f}, 6, 4);
  };
  const float ry = top + .12f;
  for (int i = 0; i < 4; i++) plant(r.r(a + .4f, b - .4f), (i & 1 ? 1 : -1) * (w - .3f), ry);
  if (r.chance(.4f)) {  // solar panels
    m.st = S(0x1a2440, M_METAL, .2f, 0, .6f);
    for (int i = 0; i < 3; i++) {
      const float x = lerp(a, b, .35f) + i * 1.2f;
      if (x + 1.1f < b) m.quad({x, ry + .08f, .8f}, {x + 1.1f, ry + .08f, .8f}, {x + 1.1f, ry + .45f, -.6f}, {x, ry + .45f, -.6f});
    }
  }
  m.st = S(0x6a6e70, M_METAL, .5f, 0, .7f);  // the stove pipe
  const float px = lerp(a, b, .82f);
  m.cyl({px, ry, w * .3f}, {px, ry + .8f, w * .3f}, .08f, .08f, 7, true);
  m.cyl({px, ry + .85f, w * .3f}, {px, ry + 1.f, w * .3f}, .16f, .03f, 7, true);
  // the gangplank to the quay, on the side where there is one
  for (float q : {1.f, -1.f}) {
    const float x = barge ? L * .245f : .5f;
    const vec3 e = c + f * (x - L * .5f) + rt * (q * (B * .5f + 1.5f));
    if (gtamsInWaterPoly(e.x, e.z) || gtamsInsideMass(e.x, e.z)) continue;
    const float z0 = q * (B * .5f - .5f), z1 = q * (B * .5f + 1.5f);
    m.st = S(0x9a8462, M_WOOD, .8f);
    const vec3 p{x - .38f, deck + .06f, z0}, s{x + .38f, deck + .06f, z0}, t{x + .38f, .1f, z1}, u{x - .38f, .1f, z1};
    if (q > 0) m.quad(u, t, s, p), m.quad(p - vec3{0, .06f, 0}, s - vec3{0, .06f, 0}, t - vec3{0, .06f, 0}, u - vec3{0, .06f, 0});
    else m.quad(p, s, t, u), m.quad(u - vec3{0, .06f, 0}, t - vec3{0, .06f, 0}, s - vec3{0, .06f, 0}, p - vec3{0, .06f, 0});
    m.st = S(0xb8bcc0, M_METAL, .4f, 0, .8f);
    m.cyl({x + .4f, deck + .95f, z0}, {x + .4f, 1.f, z1}, .02f, .02f, 5);
    for (float k : {0.f, 1.f}) m.cyl({x + .4f, lerp(deck, .05f, k), lerp(z0, z1, k)}, {x + .4f, lerp(deck + .95f, 1.f, k), lerp(z0, z1, k)}, .02f, .02f, 5);
    break;
  }
}
void gtamsHouseboats(float x0, float x1, float z0, float z1, bool fine) {
  const GtamsHouseboat *e = GTAMS_HOUSEBOATS + GTAMS_HOUSEBOATS_N;
  for (auto *q = std::lower_bound(GTAMS_HOUSEBOATS, e, x0, [](const GtamsHouseboat &h, float x) { return h.x < x; }); q < e && q->x < x1; q++)
    if (q->z >= z0 && q->z < z1) gtamsHouseboat(*q, (int)(q - GTAMS_HOUSEBOATS), fine);
}
