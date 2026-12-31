// ---- Torensluis over the Singel: the square on the widest old bridge of the city, with Multatuli (issue #11) ----
// The ground is plain quay (the water piece under it, OSM 213850244, is left out of C-11), so the quay walls and railings of
// the Singel close it off. Here: the arches in both faces, the benches and the bronze bust on its red granite block.
void gtamsMultatuli(vec2 at, vec2 look, bool fine) {
  MB m = mb();
  m.X = mAt({at.x, .03f, at.y}, atan2f(look.x, -look.y));  // local z looks at the street
  const float BH = 1.3f, S0 = 1.42f;                        // the block; the bust is drawn 1.9 high and scaled
  m.st = S(0x4c2624, M_PLAIN, .35f);
  m.bbox({-1.3f, 0, -.95f}, {1.3f, BH, .95f});
  decal(m, {-1.05f, .52f, .955f}, {2.1f, 0, 0}, {0, .46f, 0}, tMultatuli, .3f);
  if (fine) solid(SOL_BOX, {at.x, 0, at.y}, {1.3f, 0, .95f}, atan2f(look.x, -look.y), 0, BH, BH, SF_CONCRETE, true);
  const vec3 dark = rgb(0x3b3530), worn = rgb(0x5d5449), pit = rgb(0x211d1a);
  auto P = [&](float x, float y, float z) { return vec3{x * S0, BH + y * S0, z * S0}; };
  auto D = [&](float x, float y, float z) { return vec3{x * S0, y * S0, z * S0}; };
  auto R = [&](float x, float y, float z, float rx, float rz, vec3 c) { return Ring{P(x, y, z), D(rx, 0, 0), D(0, 0, rz), c, M_METAL, .5f}; };
  m.st = S(0x3b3530, M_METAL, .5f, 0, .5f);
  // the torso grows out of a rough foot, off centre, to the broad shoulders
  const Ring body[] = {R(.10f, 0, 0, .23f, .19f, dark),       R(.10f, .10f, .01f, .27f, .21f, worn),  R(.05f, .24f, 0, .31f, .22f, dark),
                       R(.02f, .45f, .01f, .35f, .24f, worn), R(0, .66f, .02f, .38f, .25f, dark),     R(0, .86f, .01f, .43f, .25f, worn),
                       R(0, 1.00f, 0, .47f, .24f, dark),      R(0, 1.10f, -.01f, .40f, .20f, dark),   R(0, 1.17f, -.01f, .20f, .15f, worn),
                       R(0, 1.24f, .01f, .125f, .13f, dark),  R(0, 1.33f, .02f, .12f, .13f, dark)};
  m.loft(body, 11, 12);
  for (float s : {-1.f, 1.f}) {  // the arms stop just under the shoulder
    m.st = S(0x3b3530, M_METAL, .5f, 0, .5f);
    m.cyl(P(s * .38f, 1.0f, 0), P(s * .60f, .82f, .01f), .16f * S0, .13f * S0, 9);
    m.ball(P(s * .43f, 1.01f, 0), D(.17f, .13f, .18f), 10, 6);
    m.st = S(0x5d5449, M_METAL, .45f, 0, .5f);  // lapels and the open coat, folds down to the waist
    m.cyl(P(s * .10f, 1.16f, .15f), P(s * .20f, .82f, .25f), .045f * S0, .075f * S0, 6);
    m.cyl(P(s * .20f, .82f, .25f), P(s * .15f + .03f, .30f, .20f), .07f * S0, .045f * S0, 6);
    m.cyl(P(s * .30f, .92f, .16f), P(s * .27f, .36f, .13f), .06f * S0, .05f * S0, 6);
    m.ball(P(s * .05f, 1.175f, .165f), D(.055f, .035f, .03f), 7, 4);  // bow tie
  }
  m.st = S(0x211d1a, M_METAL, .6f, 0, .4f);  // the waistcoat, in shadow
  for (int i = 0; i < 4; i++) m.ball(P(.01f + .01f * i, 1.02f - i * .16f, .235f), D(.022f, .022f, .02f), 6, 4);
  // the head: high forehead, deep eyes, long nose, heavy moustache, hair swept back over the ears
  m.st = S(0x4a4239, M_METAL, .45f, 0, .5f);
  const Ring head[] = {R(0, 1.30f, .07f, .07f, .09f, dark), R(0, 1.35f, .05f, .115f, .14f, worn), R(0, 1.43f, .04f, .135f, .155f, worn), R(0, 1.53f, .03f, .145f, .165f, worn),
                       R(0, 1.63f, .02f, .145f, .165f, worn), R(0, 1.71f, .00f, .115f, .14f, dark),  R(0, 1.76f, -.01f, .05f, .07f, dark)};
  m.loft(head, 7, 12);
  m.cyl(P(0, 1.56f, .185f), P(0, 1.455f, .235f), .020f * S0, .036f * S0, 6);
  m.ball(P(0, 1.36f, .165f), D(.05f, .035f, .03f), 7, 4);
  m.st = S(0x2c2622, M_METAL, .6f, 0, .4f);
  for (float s : {-1.f, 1.f}) {
    m.ball(P(s * .055f, 1.535f, .18f), D(.032f, .018f, .02f), 7, 4);
    m.cyl(P(s * .015f, 1.425f, .205f), P(s * .085f, 1.395f, .165f), .028f * S0, .018f * S0, 6);
    m.st = S(0x453d35, M_METAL, .5f, 0, .4f);  // the hair over the ears
    m.ball(P(s * .125f, 1.56f, -.05f), D(.055f, .13f, .10f), 9, 6);
    m.ball(P(s * .10f, 1.66f, -.04f), D(.07f, .08f, .12f), 9, 6);
    m.ball(P(s * .10f, 1.46f, -.08f), D(.06f, .08f, .07f), 8, 5);
    m.st = S(0x2c2622, M_METAL, .6f, 0, .4f);
  }
  m.st = S(0x3b3530, M_METAL, .6f, 0, .4f);
  for (float s : {-1.f, 1.f}) m.cyl(P(s * .02f, 1.575f, .195f), P(s * .095f, 1.57f, .165f), .018f * S0, .014f * S0, 6);
  m.ball(P(0, 1.66f, -.06f), D(.13f, .12f, .14f), 10, 6);
  m.ball(P(.02f, 1.74f, .03f), D(.10f, .045f, .10f), 9, 5);
}
void gtamsTorensluis(float x0, float x1, float z0, float z1, bool fine) {
  auto mine = [&](vec2 p) { return p.x >= x0 && p.x < x1 && p.y >= z0 && p.y < z1; };
  const vec2 at{-744.8f, -214.5f};
  if (mine(at)) gtamsMultatuli(at, norm(vec2{.12f, -1.f}), fine);
  // three round arches in each face, the keystone just under the coping
  static const vec2 face[2][2] = {{{-761.9f, -195.1f}, {-735.f, -183.2f}}, {{-739.6f, -231.3f}, {-724.5f, -219.1f}}};
  for (auto &f : face) {
    const vec2 mid = (f[0] + f[1]) * .5f;
    if (!mine(mid)) continue;
    float W;
    MB m = lmFront(f[0], f[1], at, .34f, W);
    for (int i = -1; i <= 1; i++) {
      const float cx = W * .5f + i * W * .29f, hw = W * .115f, y0 = WATER_Y - .3f, h = 2.05f;
      vec2 p[13];
      for (int k = 0; k <= 12; k++) p[k] = {cx + cosf(PI * k / 12) * hw, y0 + sinf(PI * k / 12) * h};
      m.st = S(0x0c1012, M_PLAIN, .9f);
      for (int k = 0; k < 12; k++) gfTri(m, {cx, y0}, p[k], p[k + 1], 0);
      m.st = S(0xb9ab93, M_STONE, .8f);
      for (int k = 0; k < 12; k++) {
        const float a = PI * k / 12, b = PI * (k + 1) / 12;
        gfBand(m, {cx + cosf(a) * (hw + .3f), y0 + sinf(a) * (h + .24f)}, {cx + cosf(b) * (hw + .3f), y0 + sinf(b) * (h + .24f)}, .28f, {cx, y0}, -.02f, .07f);
      }
    }
  }
  if (!fine) return;
  static const vec2 bench[] = {{-750.3f, -226.6f}, {-754.f, -221.5f}, {-758.3f, -216.f}};
  for (vec2 b : bench)
    if (mine(b) && !gtamsInsideMass(b.x, b.y) && !gtamsInWater(b.x, b.y)) prop(PR_BENCH, {b.x, .04f, b.y}, faceTo(norm(at - b)));
}
