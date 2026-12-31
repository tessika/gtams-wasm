// ---- Coffeeshop Siberië, Brouwersgracht 11 (issue #19) ----
// Its own front (shopLite hands it over): cream timber, the name in big silver letters under COFFEESHOP, a string of
// lights, the dark green doors standing open on the warm room, plants, a lantern and the red and black flag.
void gtamsSiberieFront(MB &m, float x0, float w) {
  const Finish cream = S(0xe9e3d3, M_PAINT, .55f), green = S(0x16302c, M_PAINT, .45f);
  const float X1 = x0 + w, A = x0 + w * .34f, B = A + std::min(1.9f, w * .34f);  // the open doorway
  const mat4 at = m.X;
  m.X = at * mTrans({0, 0, .12f});  // proud of the house wall
  m.st = cream;
  m.bbox({x0, 2.72f, 0}, {X1, 4.05f, .16f});
  m.bbox({x0 - .05f, 4.05f, 0}, {X1 + .05f, 4.2f, .32f});
  for (float x : {x0, A - .45f, B + .02f + (X1 - B) * .82f}) m.bbox({x, 0, 0}, {std::min(x + .42f, X1), 2.75f, .18f}, 16 | 1 | 2);
  decal(m, {x0 + w * .21f, 2.80f, .165f}, {w * .58f, 0, 0}, {0, w * .58f * .27f, 0}, tSibSign, .02f);
  // the side door left, dark green boards with a window over it
  m.st = green;
  m.bbox({x0 + .42f, 0, 0}, {A - .45f, 2.05f, .08f}, 16 | 1 | 2);
  m.st = S(0xffffff, M_WINDOW, .1f);
  gfRect(m, x0 + .5f, 2.12f, A - .53f, 2.65f, .06f);
  // the room behind the doors: warm, tables, lamps
  m.st = S(0x54331a, M_GLOW, .5f, .10f);
  gfRect(m, A, .05f, B, 2.7f, .03f);
  const float C = B + (X1 - B) * .82f;  // the window beside it
  gfRect(m, B, .75f, C, 2.7f, .03f);
  m.st = S(0x2a170c, M_WOOD, .6f);
  for (float x = A + .25f; x < C - .3f; x += .62f) {
    m.bbox({x, .72f, .03f}, {x + .4f, .78f, .06f});
    m.bbox({x + .17f, .1f, .03f}, {x + .22f, .72f, .05f});
  }
  m.st = S(0xffc870, M_GLOW, .4f, .6f);
  for (float x = A + .3f; x < C; x += .6f) m.ball({x, 2.3f, .06f}, {.07f, .06f, .03f}, 7, 4);
  m.st = green;
  m.bbox({B, 0, 0}, {C, .75f, .1f}, 16 | 1 | 2 | 4);
  for (float x : {A - .03f, B - .05f, B + (C - B) * .5f, C - .05f}) m.bbox({x, 0, .02f}, {x + .08f, 2.72f, .12f}, 16 | 1 | 2);
  for (float y : {1.4f, 2.1f}) m.bbox({B, y, .02f}, {C, y + .05f, .1f});
  if (farView) {
    m.X = at;
    return;
  }
  static const unsigned note[] = {0xc83a30, 0xf4f0e6, 0x3a8a5a, 0xf0ead8};
  for (int i = 0; i < 4; i++) {
    m.st = S(note[i], M_PLAIN, .7f);
    gfRect(m, B + .12f + (i & 1) * .36f, .85f + (i / 2) * .62f, B + .38f + (i & 1) * .36f, 1.25f + (i / 2) * .62f, .11f);
  }
  m.st = S(0xffe2a0, M_GLOW, .4f, .5f);  // the string of lights
  for (float x = x0 + .15f; x < X1; x += .24f) m.ball({x, 3.95f - .22f * fabsf(sinf(x * 1.9f)), .2f}, {.028f, .035f, .028f}, 5, 3);
  m.st = S(0x17181a, M_METAL, .5f);  // the lantern
  const float lx = X1 - .3f;
  m.bbox({lx - .02f, 2.95f, .1f}, {lx + .02f, 3.f, .6f});
  m.bbox({lx - .13f, 2.95f, .47f}, {lx + .13f, 3.02f, .73f});
  m.st = S(0xffdf9a, M_GLOW, .4f, .5f);
  m.bbox({lx - .1f, 2.6f, .5f}, {lx + .1f, 2.95f, .7f});
  m.st = S(0x5a3a24, M_STONE, .8f);  // the bay tree
  m.cyl({C + .1f, 0, .42f}, {C + .1f, .42f, .42f}, .2f, .27f, 9, true);
  m.st = S(0x4a3420, M_WOOD, .9f);
  m.cyl({C + .1f, .4f, .42f}, {C + .1f, 1.2f, .42f}, .035f, .03f, 5);
  m.st = S(0x3f6a34, M_PLAIN, .95f);
  m.ball({C + .1f, 1.55f, .42f}, {.46f, .44f, .42f}, 9, 6);
  const vec3 a{X1 - .75f, 3.6f, .1f}, e = a + vec3{0, 1.25f, 1.0f};  // the flag, red over black
  m.st = S(0xd8d4ca, M_WOOD, .6f);
  m.cyl(a, e, .02f, .015f, 6);
  for (int i = 0; i < 4; i++) {
    const vec3 p = lerp(a, e, .35f + i * .15f), q = lerp(a, e, .5f + i * .15f);
    m.st = S(i < 2 ? 0x1a1a1c : 0xc8201e, M_CLOTH, .9f);
    const float s = .04f * sinf(i * 1.9f);
    m.quad(p + vec3{s, -1.1f, 0}, q + vec3{-s, -1.1f, 0}, q, p);
    m.quad(q + vec3{-s, -1.1f, 0}, p + vec3{s, -1.1f, 0}, p, q);
  }
  m.X = at;
}
