// ---- Coffeeshops at their real corner, with their own front and sign ----
// The general front (gtamsShops) puts a coffeeshop in the middle of the wall nearest to its address. The shops here stand
// exactly where they do in Amsterdam: one row per face in GTAMS_CORNERS (query.inc), drawn after street photographs
// (coffeeshopdirect.com, audiokushhq.com). To add one: its rows there, its drawer and its sign texture here. Members of Kit.
// Local x runs from the left end seen from the street, y up, z towards the street.

// Risky Business, Bos en Lommerweg 163: charcoal awning box, white script and an owl, four glass panels, a small sign round the corner.
void gtamsRiskyFront(MB &m, float w) {
  const Finish frame = S(0x20272c, M_PAINT, .45f), box = S(0x2a2f33, M_METAL, .5f), glass = S(0xffffff, M_SHOPWIN, .1f, 0, 1);
  m.st = frame;
  for (float x : {0.f, w - .2f}) m.bbox({x, 0, 0}, {x + .2f, 2.95f, .2f}, 16 | 1 | 2);
  m.bbox({.2f, 0, 0}, {w - .2f, .08f, .16f}, 16 | 8);
  const float W = (w - .4f) / 4;
  m.st = glass;
  m.quadUV({.2f, .08f, .07f}, {w - .2f, .08f, .07f}, {w - .2f, 2.6f, .07f}, {.2f, 2.6f, .07f}, {53.1f, .08f, 53.1f + w - .4f, 2.6f});
  m.st = frame;
  for (int i = 0; i <= 4; i++) m.bbox({.2f + W * i - .045f, .08f, .05f}, {.2f + W * i + .045f, 2.6f, .13f}, 16 | 1 | 2);
  m.st = S(0xb9ae92, M_METAL, .5f);  // the rolled-up shutter
  m.bbox({.15f, 2.58f, 0}, {w - .15f, 2.74f, .22f});
  m.st = box;
  m.bbox({-.1f, 2.74f, 0}, {w + .1f, 2.98f, .44f});
  m.bbox({-.14f, 2.98f, 0}, {w + .14f, 3.5f, .52f});
  m.st = S({.86f, .86f, .86f}, M_SIGN, .5f, .05f, 1);
  m.quadUV({-.14f, 2.98f, .526f}, {w + .14f, 2.98f, .526f}, {w + .14f, 3.5f, .526f}, {-.14f, 3.5f, .526f}, tRisky[0]);
  m.st = box;  // the sign that sticks out, readable along the street
  m.bbox({-.56f, 2.72f, 0}, {-.44f, 3.06f, 1.f});
  m.st = S({.86f, .86f, .86f}, M_SIGN, .5f, .05f, 1);
  m.quadUV({-.565f, 2.72f, .02f}, {-.565f, 2.72f, .98f}, {-.565f, 3.06f, .98f}, {-.565f, 3.06f, .02f}, tRisky[1]);
  m.quadUV({-.435f, 2.72f, .98f}, {-.435f, 2.72f, .02f}, {-.435f, 3.06f, .02f}, {-.435f, 3.06f, .98f}, tRisky[1]);
  if (farView) return;
  m.st = S(0xc8a24a, M_METAL, .3f, 0, .9f);
  m.ball({.2f + W * 3 - .12f, 1.12f, .15f}, {.04f, .04f, .04f}, 6, 4);
  m.st = S(0x2f3a38, M_METAL, .6f);  // the meter box and its pipe
  m.bbox({-.62f, 1.35f, 0}, {-.3f, 2.2f, .2f});
  m.cyl({-.46f, 0, .06f}, {-.46f, 1.35f, .06f}, .03f, .03f, 6);
  decal(m, {-.98f, 3.32f, .03f}, {.8f, 0, 0}, {0, .26f, 0}, tRisky[2]);
}
// Sensemillia, Gillis van Ledenberchstraat 135: a white corner with cornice, the green light box, the horse on the windows.
void gtamsSensePane(MB &m, float a, float b, bool horse) {
  m.st = S(0xffffff, M_SHOPWIN, .1f, 0, 1);
  m.quadUV({a, .72f, .13f}, {b, .72f, .13f}, {b, 2.72f, .13f}, {a, 2.72f, .13f}, {53.1f, .72f, 53.1f + b - a, 2.72f});
  m.st = S(0xefebe2, M_PAINT, .5f);
  for (float x : {a, b - .07f}) m.bbox({x, .72f, .1f}, {x + .07f, 2.72f, .2f}, 16 | 1 | 2);
  m.bbox({a - .05f, .64f, .1f}, {b + .05f, .72f, .24f});
  const float c = (a + b) * .5f;
  if (horse) decal(m, {c - .62f, .98f, .137f}, {1.24f, 0, 0}, {0, 1.24f, 0}, tSense[1]);
  if (farView) return;
  m.st = S(0xa8875a, M_WOOD, .7f);  // the shelf with plants behind the glass
  gfRect(m, a + .07f, .92f, b - .07f, .97f, .134f);
  for (float q : {-.8f, .8f}) {
    if (fabsf(q) > (b - a) * .5f - .2f) continue;
    m.st = S(0x4f8a3a, M_PLAIN, .9f);
    for (int i = 0; i < 7; i++) {
      const float t = (i - 3) * .3f;
      gfTri(m, {c + q - .03f, .98f}, {c + q + .03f, .98f}, {c + q + sinf(t) * .42f, .98f + cosf(t) * .42f}, .136f);
    }
  }
}
void gtamsSenseFront(MB &m, float w, bool corner) {
  const Finish white = S(0xe9e5da, M_PLAIN, .75f), roll = S(0xd9d5ca, M_METAL, .55f);
  m.st = white;
  m.bbox({0, 0, 0}, {w, 3.55f, .1f}, 16 | 1 | 2);
  m.bbox({-.02f, 3.55f, 0}, {w + .02f, 3.68f, .2f});
  m.bbox({-.04f, 3.68f, 0}, {w + .04f, 3.84f, .36f});
  m.st = S(0x35373a, M_STONE, .8f);
  gfRect(m, 0, 0, w, .32f, .108f);
  auto shutter = [&](float a, float b) {
    m.st = roll;
    m.bbox({a, 2.76f, .1f}, {b, 3.02f, .42f});
    m.st = S(0x55534e, M_METAL, .6f);
    m.bbox({a + .04f, 2.70f, .1f}, {b - .04f, 2.76f, .2f});
  };
  if (!corner) {
    m.st = S(0xffffff, M_WINDOW, .1f);
    gfRect(m, .2f, 1.f, 1.f, 2.05f, .135f);
    gfRect(m, .2f, 2.2f, 1.f, 2.66f, .135f);
    m.st = S(0xe4dcc2, M_PAINT, .5f);  // the door: panel below, glass above, a light over it
    m.bbox({.2f, .05f, .1f}, {1.f, 1.f, .15f});
    for (float x : {.12f, 1.f}) m.bbox({x, .05f, .1f}, {x + .09f, 2.72f, .22f}, 16 | 1 | 2);
    m.bbox({.2f, 2.05f, .1f}, {1.f, 2.2f, .18f});
    m.st = S(0xa8acae, M_METAL, .3f, 0, .8f);
    m.bbox({.92f, .95f, .15f}, {.96f, 1.2f, .2f});
    gtamsSensePane(m, 1.2f, w - .15f, true);
    shutter(.08f, w - .05f);
    m.st = S(0xb4b8ba, M_METAL, .35f, 0, .8f);  // the light box
    m.bbox({.42f, 3.1f, .1f}, {w + .02f, 3.62f, .56f});
    m.st = S({.9f, .9f, .9f}, M_SIGN, .5f, .05f, 1);
    m.quadUV({.45f, 3.12f, .566f}, {w - .01f, 3.12f, .566f}, {w - .01f, 3.6f, .566f}, {.45f, 3.6f, .566f}, tSense[0]);
    return;
  }
  m.st = white;  // the pillar on the corner, in blocks
  for (int i = 0; i < 5; i++) m.bbox({-.03f, .34f + i * .62f, .1f}, {.88f, .92f + i * .62f, .17f});
  m.st = S(0x1a1b1d, M_METAL, .6f);
  for (float x : {.12f, .56f}) m.bbox({x, 3.42f, .17f}, {x + .18f, 3.7f, .42f});
  gtamsSensePane(m, .98f, 3.6f, true);
  shutter(.94f, 3.66f);
  gtamsSensePane(m, 4.05f, w - .35f, false);
  shutter(4.f, w - .3f);
}
void gtamsCornerShops(float x0, float x1, float z0, float z1, bool fine) {
  for (const GtamsCorner &q : GTAMS_CORNERS) {
    if (!(q.a.x >= x0 && q.a.x < x1 && q.a.y >= z0 && q.a.y < z1)) continue;
    const vec2 r = (q.b - q.a) * (1.f / len(q.b - q.a)), n{-r.y, r.x}, o = q.a + r * q.s + n * q.out;
    MB m = facade({o.x, 0, o.y}, {r.x, 0, r.y}, {n.x, 0, n.y});
    if (q.h > 0) {  // a wall too short for the house fronts: the whole house, in the building's own brick
      GtamsFacadeStyle st;
      st.gable = GG_CORNICE, st.ground = q.kind == 3 ? GGR_STOOP : GGR_PLAIN, st.wall = q.brick, st.smallPanes = false;
      gtamsCanalHouse(m, q.w, q.h, st, 77u, fine);
    }
    if (q.kind == 0) gtamsRiskyFront(m, q.w);
    else if (q.kind < 3) gtamsSenseFront(m, q.w, q.kind == 2);
  }
}
