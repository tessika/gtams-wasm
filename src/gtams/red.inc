// ---- The Red Light District (De Wallen): the windows ----
// Rows of tall narrow glass doors at street level along the Oudezijds Achterburgwal, round the Oude Kerk and in the
// lanes between: a white or black frame, red curtains, a red tube over each one that lights the pavement at night. By
// day the curtains are simply closed. Included in Kit after house_fronts.inc; the outline is gtamsRedLight (query side).

// One window door, width w at x, in facade frame m (z out of the wall). open: the curtain half drawn, the lit room behind.
void gtamsRedDoor(MB &m, float x, float w, bool open, bool white, bool fine) {
  const float h = 2.45f, z = .1f;
  const Finish frame = S(white ? 0xe8e2d6 : 0x1a1416, M_PAINT, .45f);
  m.st = frame;
  if (fine) {
    for (float q : {x, x + w - .09f}) m.bbox({q, 0, 0}, {q + .09f, h, z + .08f}, 16 | 4);
    m.bbox({x, h, 0}, {x + w, h + .12f, z + .1f}, 16);
    m.bbox({x, 0, 0}, {x + w, .32f, z + .04f}, 16 | 4 | 1 | 2);
    m.bbox({x + .09f, 1.0f, z}, {x + w - .09f, 1.05f, z + .05f}, 16 | 1 | 2);
  } else
    gfRect(m, x, 0, x + w, h + .12f, z - .02f);
  // the curtain in folds: alternate strips of two reds that glow from behind after dark
  const float a = x + .09f, b = x + w - .09f, c = open ? lerp(a, b, .42f) : b;
  const int n = fine ? std::max(2, (int)((c - a) / .11f)) : 1;
  for (int i = 0; i < n; i++) {
    m.st = S(i & 1 ? 0x6a0a16 : 0x9c1222, M_GLOW, .8f);
    gfRect(m, lerp(a, c, (float)i / n), .32f, lerp(a, c, (i + 1.f) / n), h, z);
  }
  if (open) {  // the room: a pink-lit back wall, a mirror and a high stool
    m.st = S(0xc22a4a, M_GLOW, .8f);
    gfRect(m, c, .32f, b, h, z);
    if (fine) {
      const float s = (c + b) * .5f;
      m.st = S(0xff8aa4, M_GLOW, .6f);
      gfRect(m, s - .14f, 1.35f, s + .14f, 2.05f, z + .006f);
      m.st = S(0x14060a, M_PLAIN, .8f);
      gfRect(m, s - .16f, .98f, s + .16f, 1.06f, z + .008f);
      for (float q : {-.13f, -.012f, .1f}) gfRect(m, s + q, .32f, s + q + .025f, .98f, z + .008f);
    }
  }
  m.st = S(0xff2438, M_GLOW, .4f, .25f);  // the tube
  if (fine)
    m.bbox({x + .06f, h + .16f, 0}, {x + w - .06f, h + .24f, z + .16f}, 16);
  else
    gfRect(m, x + .06f, h + .13f, x + w - .06f, h + .26f, z + .02f);
}
// The rows: along every street-level wall of the district that has no shop, club or coffeeshop on it.
void gtamsRedWindows(float x0, float x1, float z0, float z1, bool fine) {
  if (!gtamsRedLight((x0 + x1) * .5f, (z0 + z1) * .5f, 30.f)) return;
  int doors = 0, lamps = 0;
  std::vector<vec2> mine;
  for (const GtamsUnit &u : GTAMS_UNITS)
    for (int i = 0; i < u.massN && doors < 40; i++) {
      const GtamsMass &b = u.masses[i];
      if (!(b.cx >= x0 && b.cx < x1 && b.cz >= z0 && b.cz < z1) || b.h < 5.f || gtamsLandmarkOf(b) >= 0) continue;
      const bool ccw = gtamsArea(b.p, b.n) >= 0;
      for (int e = 0; e < b.n && doors < 40; e++) {
        const vec2 a = b.p[e], c = b.p[(e + 1) % b.n], d = c - a;
        const float w = len(d);
        if (w < 3.f) continue;
        vec2 t = d * (1.f / w), inward{-t.y, t.x};
        if (!ccw) inward = inward * -1.f;
        const vec2 mid = (a + c) * .5f, out = mid - inward * 1.4f, r = gtamsFrontRight(inward);
        const unsigned h = gfHash(b.seed, e * 77u + 5u);
        if (!gtamsRedLight(mid.x, mid.y) || h % 100 >= 85) continue;
        if (gtamsInsideMass(out.x, out.y) || gtamsInWater(out.x, out.y)) continue;
        if (!gtamsFacesStreet(mid, inward) && !gtamsWayWidthAt(out.x, out.y, 2)) continue;  // the lanes count here too
        bool shop = gtamsRetailOwnsWall(mid.x, mid.y) || gtamsHotelOwnsWall(b, mid, inward) || gtamsCoffeeFasciaAt(mid.x, mid.y) >= 0;
        for (const vec2 &q : gtamsShopMids) shop |= len(q - mid) < 3.5f;
        const float dw = 1.22f, gap = .34f;
        const int n = std::min(6, (int)((w - .8f) / (dw + gap)));
        const float W = n * (dw + gap) - gap;
        const vec2 o = mid - r * (W * .5f) - inward * .06f;
        if (shop || n < 1 || gtamsBrandSpanHits(o, r, inward, W)) continue;
        mine.push_back(mid);
        MB m = facade({o.x, 0, o.y}, {r.x, 0, r.y}, {-inward.x, 0, -inward.y});
        m.st = S(h & 256 ? 0x2a2224 : 0x5a2a24, M_BRICK, .9f, 0, .2f);  // the dark-painted plinth storey behind the row
        gfRect(m, -.3f, 0, W + .3f, 3.1f, .03f);
        for (int k = 0; k < n; k++, doors++) gtamsRedDoor(m, k * (dw + gap), dw, (h >> (k + 9)) & 1, (h & 512) != 0, fine);
        if (fine && lamps < 6) {
          lamps++;
          const vec2 l = mid - inward * 1.3f;
          lights.push_back({{l.x, 2.3f, l.y}, rgb(0xff1830) * 2.6f, 10.f});
        }
      }
    }
  gtamsShopMids.insert(gtamsShopMids.end(), mine.begin(), mine.end());
}
