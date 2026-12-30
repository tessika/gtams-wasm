// ---- Café Belgique, Gravenstraat 2 ----
// The café's own front (shopLite hands it over) and the painted wall beside it. Black timber under a red beam, dark warm
// windows, double doors, slatted cellar hatches, greenery, a hanging sign and the rainbow flag.
void gtamsBelgiqueFront(MB &m, float x0, float w) {
  const Finish black = S(0x17161a, M_WOOD, .55f), red = S(0xb3201c, M_PAINT, .5f), dark = S(0x0d0c0e, M_PLAIN, .8f);
  const float D = x0 + w * .40f, E = D + 1.25f, X1 = x0 + w;  // the doors stand between the two windows
  m.st = black;
  m.bbox({x0, 0, 0}, {X1, 3.75f, .10f}, 16 | 1 | 2 | 4);
  m.st = red;
  m.bbox({x0, 2.72f, .10f}, {X1, 2.98f, .34f});
  m.bbox({x0, 0, .10f}, {x0 + .24f, 2.75f, .24f});
  m.bbox({X1 - .62f, .1f, .10f}, {X1 - .06f, 2.72f, .16f});
  auto room = [&](float a, float b, float y0) {  // a window: the warm bar behind small panes
    m.st = S(0x2c170b, M_GLOW, .5f, .05f);
    gfRect(m, a, y0, b, 2.62f, .105f);
    if (!farView) {
      m.st = S(0x5a3014, M_WOOD, .6f, .04f);
      for (float y : {1.55f, 1.95f}) m.bbox({a + .08f, y, .10f}, {b - .08f, y + .03f, .125f});
      static const unsigned glass[] = {0xc98a2a, 0x3f7a3a, 0xe6ddc4, 0x8a2f1c, 0xd8b04a};
      int k = 0;
      for (float y : {1.58f, 1.98f})
        for (float x = a + .14f; x < b - .12f; x += .105f, k++) {
          m.st = S(glass[(k * 7 + k / 3) % 5], M_PLAIN, .3f, .05f);
          m.bbox({x, y, .11f}, {x + .05f, y + .17f + .05f * (k % 3), .125f}, 16 | 1 | 2 | 4);
        }
      m.st = S(0xffc46a, M_GLOW, .4f, .5f);
      for (float x = a + .3f; x < b; x += .55f) m.ball({x, 2.42f, .12f}, {.05f, .06f, .02f}, 8, 5);
    }
    m.st = black;
    const int n = std::max(2, (int)lroundf((b - a) / .6f));
    for (int i = 0; i <= n; i++) {
      const float x = lerp(a, b, (float)i / n);
      m.bbox({x - .03f, y0, .10f}, {x + .03f, 2.65f, .16f}, 16 | 1 | 2);
    }
    for (float y : {y0, 2.2f, 2.6f}) m.bbox({a - .03f, y, .10f}, {b + .03f, y + .06f, .16f}, 16 | 4 | 8);
  };
  room(x0 + .34f, D - .12f, .78f);
  room(E + .12f, X1 - .72f, .78f);
  room(D + .14f, E - .14f, 1.05f);
  m.st = S(0x101013, M_PAINT, .4f);  // the doors, with a brass bar on each
  for (float s : {0.f, 1.f}) m.bbox({lerp(D + .06f, (D + E) * .5f + .02f, s), .05f, .10f}, {lerp((D + E) * .5f - .02f, E - .06f, s), 1.05f, .15f});
  m.st = S(0xc9a24a, M_METAL, .3f, 0, .9f);
  for (float s : {-1.f, 1.f}) m.cyl({(D + E) * .5f + s * .10f, .85f, .21f}, {(D + E) * .5f + s * .10f, 1.35f, .21f}, .014f, .014f, 6);
  if (farView) return;
  for (vec2 v : {vec2{x0 + .36f, D - .16f}, vec2{E + .16f, X1 - .70f}}) {  // slatted hatches leaning on the wall under the windows
    for (int i = 0; i < 6; i++) {
      const float y = .06f + i * .115f, z = .46f - i * .055f;
      m.st = S(i & 1 ? 0x5a4630 : 0x6b5439, M_WOOD, .85f);
      m.bbox({v.x, y, z - .05f}, {v.y, y + .09f, z});
    }
    m.st = dark;
    m.bbox({v.x + .04f, 0, .10f}, {v.y - .04f, .6f, .16f});
  }
  // greenery: a tall shrub against the painted wall, a low one by the red post
  Rng r(21);
  for (vec3 q : {vec3{X1 - .25f, 2.5f, .42f}, vec3{x0 + .1f, 1.25f, .40f}}) {
    m.st = S(0x2a2a2d, M_STONE, .8f);
    m.bbox({q.x - .2f, 0, q.z - .2f}, {q.x + .2f, .42f, q.z + .2f});
    m.st = S(0x4a3a28, M_WOOD, .9f);
    m.cyl({q.x, .4f, q.z}, {q.x + .05f, q.y * .8f, q.z}, .025f, .015f, 5);
    for (int i = 0; i < (int)(q.y * 9); i++) {
      const float t = r.r(.25f, 1.f), rr = .10f + .08f * (1 - fabsf(t - .6f));
      m.st = S(i % 3 ? 0x4c7a2e : 0x6c9a3e, M_PLAIN, .95f);
      m.ball({q.x + r.r(-.24f, .24f), .35f + q.y * t * .92f, q.z + r.r(-.14f, .16f)}, {rr, rr * .7f, rr}, 5, 3);
    }
  }
  m.st = S(0xffdf9a, M_GLOW, .4f, .35f);  // a string of bulbs over the beam
  for (float x = x0 + .2f; x < X1; x += .42f) m.ball({x, 3.42f - .07f * fabsf(sinf(x * 3.7f)), .2f}, {.035f, .045f, .035f}, 6, 4);
  m.st = S(0x19191c, M_METAL, .5f);  // the hanging sign
  const float sx = x0 + w * .70f;
  m.bbox({sx - .02f, 3.88f, .05f}, {sx + .02f, 3.92f, 1.15f});
  m.st = S(0x9a1815, M_PAINT, .5f);
  m.bbox({sx - .03f, 3.18f, .22f}, {sx + .03f, 3.84f, 1.14f});
  decal(m, {sx + .035f, 3.18f, 1.14f}, {0, 0, -.92f}, {0, .66f, 0}, tBelgSign, .05f);
  decal(m, {sx - .035f, 3.18f, .22f}, {0, 0, .92f}, {0, .66f, 0}, tBelgSign, .05f);
  // the rainbow flag on its slanted pole
  const vec3 a{x0 + .5f, 3.5f, .1f}, e = a + vec3{0, .75f, 1.15f};
  m.st = S(0xd8d4ca, M_WOOD, .6f);
  m.cyl(a, e, .018f, .014f, 6);
  static const unsigned rb[] = {0xd8232a, 0xf08a1e, 0xf5d020, 0x2f9a48, 0x2456b0, 0x7a2f92};
  for (int i = 0; i < 6; i++) {
    const vec3 p = lerp(a, e, .38f + i * .1f), q = lerp(a, e, .48f + i * .1f);
    m.st = S(rb[i], M_CLOTH, .9f);
    const float s = .03f * sinf(i * 1.9f);
    m.quad(p + vec3{s, -.95f, 0}, q + vec3{-s, -.95f, 0}, q, p);
    m.quad(q + vec3{-s, -.95f, 0}, p + vec3{s, -.95f, 0}, p, q);
  }
}
// The wall right of the café (seen from the street), 7.1 m, painted black and covered from the pavement to the ledge.
void gtamsBelgiqueWall(float x0, float x1, float z0, float z1) {
  static const vec2 A{-491.601f, -172.601f}, B{-484.498f, -172.142f};
  const vec2 mid = (A + B) * .5f, t = norm(B - A);
  if (mid.x < x0 || mid.x >= x1 || mid.y < z0 || mid.y >= z1) return;
  const float L = len(B - A);
  MB m = facade({A.x, 0, A.y}, {t.x, 0, t.y}, {-t.y, 0, t.x});
  m.st = S(0x17171a, M_PAINT, .7f);
  m.bbox({.06f, 0, 0}, {L - .06f, 3.44f, .17f}, 16 | 1 | 2 | 4);
  decal(m, {.08f, .04f, .176f}, {L - .16f, 0, 0}, {0, 3.38f, 0}, tBelgArt);
  m.st = S(0x0e0e10, M_WOOD, .6f);  // the timber round the big paste-up stands out from the wall
  const float u = (L - .16f) / 1400;
  const float a = .08f + 624 * u, b = .08f + 1392 * u, h = .04f + 384 * 3.38f / 760;
  m.bbox({a, 0, .17f}, {a + .08f, h, .25f});
  m.bbox({b - .08f, 0, .17f}, {b, h, .25f});
  m.bbox({a, h - .02f, .17f}, {b, h + .07f, .28f});
}
