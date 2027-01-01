// ---- What stands and hangs in the larger streets ----
// Cafe terraces in front of the bars, cafes and restaurants, A-boards beside shops, the city's underground waste
// containers with a pile of bags somebody left next to them, and Amsterdam flags on cables across the shopping
// streets. Near tiles only. Everything stands on pavement or a square, clear of road, bike lane, water and of the line
// people walk (gtamsWalkClear). The Nieuwmarkt square keeps its own furniture. Included in Kit after red.inc.

// Farther than d from every walking line (the middle of each footway, where the crowd goes).
static bool gtamsWalkClear(float x, float z, float dist) {
  for (const GtamsUnit &u : GTAMS_UNITS)
    for (int i = 0; i < u.wayN; i++) {
      const GtamsWay &w = u.ways[i];
      if (w.kind != 2 || !gtamsBoxHit(gi.way[gi.wOff[u.slot] + i], x, z)) continue;
      for (int k = 0; k + 1 < w.n; k++) {
        const vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        const float L = len(d);
        float t = 0;
        if (L < 1e-3f) continue;
        const vec2 n{-d.y / L, d.x / L};
        if (gtamsSegDist(x, z, a + n * w.offset, b + n * w.offset, t) < dist) return false;
      }
    }
  return true;
}
// An underground container's street part: a steel column with a hatch, the lid's colour says what goes in.
void gtamsWasteColumn(vec2 p, float yaw, int kind) {
  static const unsigned lid[] = {0x3a3e42, 0x1f5fae, 0xe07a1c, 0x2f7a3a};  // rest, paper, plastic, glass
  static const Finish steel = S(0x6a7074, M_METAL, .5f, 0, .5f);
  MB m = mb();
  m.X = mAt({p.x, .04f, p.y}, yaw);
  m.st = S(0x8c9092, M_METAL, .6f, 0, .4f);
  m.bbox({-.85f, 0, -.85f}, {.85f, .02f, .85f}, 4);  // the platform that lifts out with it
  m.st = steel;
  m.bbox({-.34f, .02f, -.32f}, {.34f, 1.18f, .32f}, 4);
  m.st = S(lid[kind & 3], M_PAINT, .45f);
  m.bbox({-.36f, 1.18f, -.34f}, {.36f, 1.34f, .34f});
  m.bbox({-.26f, .78f, .32f}, {.26f, 1.1f, .37f}, 16);
  m.st = S(0x16181a, M_PLAIN, .6f);
  m.bbox({-.2f, .98f, .37f}, {.2f, 1.02f, .41f}, 16);
  m.st = S(0xe8e6e0, M_PLAIN, .6f);
  m.bbox({-.13f, .42f, .32f}, {.13f, .62f, .326f}, 16);
  solid(SOL_BOX, {p.x, 0, p.y}, {.36f, 0, .36f}, yaw, 0, 1.38f, 1.38f, SF_METAL, true);
}
// A vertical city flag hanging from (x, y): red, a black pale with three white crosses, red. r: along its width.
void gtamsCityFlag(MB &m, vec3 top, vec3 r, float w, float h) {
  const vec3 n = norm(cross(r, vec3{0, 1, 0}));
  for (float s : {1.f, -1.f}) {
    auto strip = [&](float a, float b, float y0, float y1, float off, unsigned c) {
      const vec3 o = top + n * (s * off), p = r * (s > 0 ? a : b), q = r * (s > 0 ? b : a);
      m.st = S(c, M_CLOTH, .85f);
      m.quad(o + p + vec3{0, y0, 0}, o + q + vec3{0, y0, 0}, o + q + vec3{0, y1, 0}, o + p + vec3{0, y1, 0});
    };
    strip(-w * .5f, -w * .17f, -h, 0, .01f, 0xc8202a);
    strip(-w * .17f, w * .17f, -h, 0, .01f, 0x161618);
    strip(w * .17f, w * .5f, -h, 0, .01f, 0xc8202a);
    m.st = S(0xf0eee8, M_CLOTH, .85f);
    for (int k = 0; k < 3; k++) {  // the crosses of Saint Andrew
      const vec3 c = top + n * (s * .02f) + vec3{0, -h * (.22f + .28f * k), 0};
      const float g = w * .13f, t = w * .035f;
      for (float d : {1.f, -1.f}) {
        const vec3 u = norm(r * d + vec3{0, 1, 0}) * g, v = cross(n * s, norm(u)) * t;
        m.quad(c - u - v, c + u - v, c + u + v, c - u + v);
      }
    }
  }
}
// At the door of a small Jordaan shop: a flag on a slanting pole, a bench against the wall, or a rack of cards and crates.
void gtamsJordaanDoor(vec2 mid, vec2 n, vec2 r, float w, unsigned h) {
  MB m = facade({mid.x, 0, mid.y}, {r.x, 0, r.y}, {n.x, 0, n.y});
  auto kerb = [&](float u, float d) { const vec2 p = mid + r * u + n * d; return !gtamsInCarriage(p.x, p.y, -.1f) && !gtamsInWater(p.x, p.y) && !gtamsInsideMass(p.x, p.y); };
  if (h % 5 < 2) {
    static const unsigned cloth[] = {0xe9e6dc, 0xb3202c, 0x2a3f66, 0xe0a42e};
    const float x = (h & 16 ? 1.f : -1.f) * (w * .5f - .25f);
    const vec3 a{x, 3.15f, .1f}, b{x, 4.25f, 1.15f};
    m.st = S(0xd8d2c4, M_WOOD, .6f);
    m.cyl(a, b, .018f, .014f, 5);
    m.st = S(cloth[(h >> 5) & 3], M_CLOTH, .85f);
    const vec3 p = lerp(a, b, .38f), lo{x, 2.75f, p.z + .06f}, hi{x + .06f, 3.05f, b.z - .1f};
    for (float s : {-.008f, .008f}) {
      const vec3 o{s, 0, 0};
      if (s > 0) m.quad(p + o, lo + o, hi + o, b + o);
      else m.quad(p + o, b + o, hi + o, lo + o);
    }
  }
  const float u = (h & 32 ? 1.f : -1.f) * (w * .5f - .95f);
  if ((h >> 7) % 3 == 0 && kerb(u - .7f, .5f) && kerb(u + .7f, .5f)) {
    m.st = S((h >> 9) & 1 ? 0xa3352a : 0x6a4a32, M_WOOD, .7f);
    m.bbox({u - .75f, .42f, .16f}, {u + .75f, .47f, .52f});
    for (float q : {-.6f, .6f}) m.bbox({u + q - .04f, .04f, .2f}, {u + q + .04f, .42f, .48f});
    const vec2 c = mid + r * u + n * .34f;
    solid(SOL_BOX, {c.x, 0, c.y}, {.75f, 0, .18f}, atan2f(r.y, r.x), 0, .47f, .47f, SF_WOOD, true);
  } else if ((h >> 7) % 3 == 1 && kerb(u, .5f)) {
    m.st = S(0x2a2c2e, M_METAL, .5f, 0, .5f);
    m.cyl({u, .04f, .4f}, {u, 1.6f, .4f}, .02f, .02f, 5);
    static const unsigned card[] = {0xd8a03a, 0x4f7fae, 0xc85a6a, 0xe8e2d2, 0x5a8a5a};
    for (int i = 0; i < 12; i++) {  // postcards on two sides
      m.st = S(card[gfHash(h, i + 1u) % 5], M_PLAIN, .7f);
      const float y = .55f + (i / 3) * .27f, x = u - .21f + (i % 3) * .15f;
      m.bbox({x, y, .33f}, {x + .12f, y + .2f, .47f});
    }
  }
}
// ---- Sint Antoniesbreestraat (issues #26 / #28, the reporters' photos): the street parks its bicycles in long
// rows along both footways, a planter or a bench now and then. Its footway ribbons are 2.1 m, too narrow for the
// generic rack pass (kit.inc gtamsBikeRacks wants 3.2 m), so the rows are walked by hand: a rack at the outer half
// of each ribbon every 6 m, clear of the line the crowd walks and of every crossing.
void gtamsSabFurniture(float x0, float x1, float z0, float z1) {
  auto ok = [&](float x, float z) { return !gtamsInsideMass(x, z) && !gtamsInWater(x, z) &&
                                          !gtamsInCarriage(x, z, -.7f) && gtamsWalkClear(x, z, .6f); };
  int n = 0;
  for (const GtamsUnit &u : GTAMS_UNITS)
    for (int i = 0; i < u.wayN && n < 60; i++) {
      const GtamsWay &w = u.ways[i];
      if (w.kind != 2 || !w.name || strcmp(w.name, "Sint Antoniesbreestraat")) continue;
      const float side = w.offset >= 0 ? 1.f : -1.f;  // the outer kerb, away from the road
      for (int k = 0; k + 1 < w.n && n < 60; k++) {
        const vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        const float L = len(d);
        if (L < 3.f) continue;
        const vec2 t = d * (1.f / L), nn{-t.y, t.x}, c0 = a + nn * (w.offset + side * .7f);
        const float yaw = atan2f(t.x, t.y);
        for (float s = 3.f; s < L; s += 6.f) {
          const vec2 c = c0 + t * s;
          if (c.x < x0 || c.x >= x1 || c.y < z0 || c.y >= z1) continue;
          if (!ok(c.x, c.y)) continue;
          const int m = (n + k) % 9;
          const int kind = m == 4 ? PR_PLANTER : m == 7 ? PR_BENCH : PR_BIKERACK;
          prop(kind, {c.x, 0, c.y}, kind == PR_BENCH ? yaw + PI * .5f : yaw);
          n++;
        }
      }
    }
}
// The two faces of the street, one function each so the baked walls and the infill blocks wear the same
// cloth: m is a facade frame built by the caller (origin at the wall face, x along it, y up), L its length,
// H the block height, accent 0 plain, 1 the coloured panel row, 2 the salmon brick.
static void gtamsSabWhiteFace(MB &m, float L, float H, int accent) {
  const Finish white = S(0xd9d6cd, M_PLAIN, .7f), glass = S(0x223139, M_WINDOW, .45f), rail = S(0x9aa0a4, M_METAL, .5f);
  const Finish panel[3] = {S(0x4a7d96, M_PLAIN, .6f), S(0x5f7d4a, M_PLAIN, .65f), S(0xb99a52, M_PLAIN, .6f)};
  const float fl[4] = {4.5f, 7.6f, 10.7f, 13.8f};
  m.st = accent ? panel[0] : white;  // the ground floor: piers under a fascia band, dark glass behind them
  for (float s = 0; s + 1.1f < L; s += 3.6f) m.bbox({s, 0, 0}, {s + 1.1f, 4.3f, .26f});
  m.st = glass;
  for (float s = 0; s + 1.1f < L; s += 3.6f) gfRect(m, s + 1.1f, .12f, s + 3.6f > L ? L : s + 3.6f, 3.9f, .05f);
  m.st = accent ? panel[1] : white;
  m.bbox({0, 3.9f, 0}, {L, 4.5f, .26f});
  int bi = 0;
  for (float s = 0; s < L; s += 3.2f, bi++) {  // the piers above
    m.st = accent ? panel[(bi + 1) % 3] : white;
    m.bbox({s, 4.5f, 0}, {s + .5f, H, .16f});
  }
  for (int f = 0; f < 4 && fl[f] + .5f < H; f++) {
    m.st = accent ? panel[(f + 2) % 3] : white;
    m.bbox({0, fl[f], 0}, {L, fl[f] + .5f, .14f});
    bi = 0;
    for (float s = 0; s < L; s += 3.2f, bi++) {  // a window and its juliet rail at every bay, all floors
      const float y0 = fl[f] + .5f;
      if (s + 2.6f > L) break;
      m.st = glass;
      gfRect(m, s + .7f, y0, s + 2.5f, y0 + 2.1f, .04f);
      m.st = rail;
      m.bbox({s + .7f, y0 + 1.f, .4f}, {s + 2.5f, y0 + 1.08f, .46f});
      for (float p = s + .8f; p + .06f < s + 2.5f; p += 1.6f) m.bbox({p, y0, .4f}, {p + .06f, y0 + 1.f, .46f});
    }
  }
  for (int f = 1; f < 3; f++) {  // the deeper balconies on the two middle floors, every third bay
    const float y = fl[f] + .5f;
    for (float s = 1.f; s + 3.2f < L; s += 9.6f) {
      const float xa = s, xb = s + 2.7f;
      m.st = white;
      m.bbox({xa, y - .14f, 0}, {xb, y, .95f});
      m.st = rail;
      m.bbox({xa, y + .95f, .8f}, {xb, y + 1.05f, .95f});
      m.bbox({xa, y + .5f, .8f}, {xb, y + .58f, .95f});
      for (float p = xa + .2f; p + .07f < xb; p += 1.5f) m.bbox({p, y, .8f}, {p + .07f, y + 1.f, .95f});
    }
  }
  m.st = white;
  m.bbox({0, H, 0}, {L, H + .85f, .16f});  // the parapet
}
static void gtamsSabBrickFace(MB &m, float L, float H, int accent) {
  const Finish white = S(0xd9d6cd, M_PLAIN, .7f), glass = S(0x223139, M_WINDOW, .45f), rail = S(0x9aa0a4, M_METAL, .5f);
  const Finish brick = S(0x8d5b43, M_BRICK, .9f), salmon = S(0xb98d80, M_PLAIN, .75f), leaf = S(0x40662c, M_GRASS, .85f);
  const float fl[4] = {4.5f, 7.6f, 10.7f, 13.8f};
  m.st = accent == 2 ? salmon : brick;  // the ground floor: brick piers, wide glass, a white fascia
  for (float s = 0; s + 1.f < L; s += 3.6f) m.bbox({s, 0, 0}, {s + 1.f, 4.2f, .26f});
  m.st = glass;
  for (float s = 0; s + 1.f < L; s += 3.6f) gfRect(m, s + 1.f, .12f, s + 3.6f > L ? L : s + 3.6f, 3.9f, .05f);
  m.st = white;
  m.bbox({0, 4.2f, 0}, {L, 4.8f, .26f});
  for (int f = 0; f < 4 && fl[f] + .5f < H; f++) {
    m.st = white;
    m.bbox({0, fl[f], 0}, {L, fl[f] + .45f, .18f});  // the white band between floors
    const float y0 = fl[f] + .45f;
    int bi = 0;
    for (float s = 0; s < L; s += 3.2f, bi++) {  // a window behind every bay
      if (s + 2.6f > L) break;
      m.st = glass;
      gfRect(m, s + .6f, y0 + .2f, s + 2.6f, y0 + 2.3f, .04f);
    }
    if (f >= 1 && f <= 3)  // the bow balcony with its plants, every other bay
      for (float s = 1.2f; s + 2.8f < L; s += 6.4f) {
        const float y = fl[f] + .5f;
        m.st = white;
        m.bbox({s, y - .14f, 0}, {s + .7f, y, .5f});
        m.bbox({s + .7f, y - .14f, 0}, {s + 2.1f, y, 1.f});
        m.bbox({s + 2.1f, y - .14f, 0}, {s + 2.8f, y, .5f});
        m.st = rail;
        m.bbox({s, y + .9f, .42f}, {s + .7f, y + .98f, .5f});
        m.bbox({s + .7f, y + .9f, .92f}, {s + 2.1f, y + .98f, 1.f});
        m.bbox({s + 2.1f, y + .9f, .42f}, {s + 2.8f, y + .98f, .5f});
        for (float p = s + .9f; p + .06f < s + 2.1f; p += 1.4f) m.bbox({p, y, .92f}, {p + .06f, y + .95f, 1.f});
        if ((bi % 5) < 3) {
          m.st = leaf;
          m.bbox({s + .9f, y, .72f}, {s + 1.9f, y + .55f, 1.f});
        }
      }
  }
  m.st = white;
  m.bbox({0, H - .7f, 0}, {L, H, .2f});
  m.bbox({0, H, 0}, {L, H + .3f, .18f});  // brick to the top, a white coping over it
}
// ---- Sint Antoniesbreestraat, its whole length (issues #26 / #28, second pass on the reporters' photos):
// the street wears two faces like its reference. The west side is the white painted blocks: white mullioned
// frames, a juliet rail at every opening, a glazed ground floor under a fascia band; the east side is brown
// brick with white floor bands, bow balconies with plants and the same glazed ground floor. Two stretches of
// the white side wear coloured panels (blue, green, yellow) like the photo's far row; one stretch of the
// brick side wears salmon. The baked masses keep their collision; this dresses only the wall faces that look
// onto the street, proud of them like every facade overlay. Nothing stands on the pavement: every slab is
// above head height, and no people are added here - the street stays as light on load as the reporter asked.
void gtamsSabFronts(float x0, float x1, float z0, float z1) {
  // The street's centreline, collected once (it is the same for every tile; this used to walk every
  // way of every unit per tile). Walls are dressed only between z 95 and 348, within 34 m of the
  // line: a tile outside that box pays nothing.
  struct SabLine {
    vec2 pts[512];
    int n = 0;
    float bx0 = 1e9f, bx1 = -1e9f, bz0 = 1e9f, bz1 = -1e9f;
  };
  static const SabLine sab = [] {
    SabLine s;
    for (const GtamsUnit &u : GTAMS_UNITS)
      for (int i = 0; i < u.wayN && s.n < 512; i++) {
        const GtamsWay &w = u.ways[i];
        if (w.kind != 4 || !w.name || strcmp(w.name, "Sint Antoniesbreestraat")) continue;
        for (int k = 0; k + 1 < w.n && s.n < 512; k++) {
          const vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
          const float len_ = len(d);
          if (len_ < 1.f) continue;
          for (float t = 0; t <= len_ && s.n < 512; t += 2.f) s.pts[s.n++] = a + d * (t / len_);
        }
      }
    for (int i = 0; i < s.n; i++) {
      s.bx0 = std::min(s.bx0, s.pts[i].x), s.bx1 = std::max(s.bx1, s.pts[i].x);
      s.bz0 = std::min(s.bz0, s.pts[i].y), s.bz1 = std::max(s.bz1, s.pts[i].y);
    }
    return s;
  }();
  if (!sab.n) return;
  if (x1 <= sab.bx0 - 34.f || x0 >= sab.bx1 + 34.f || z1 <= 95.f || z0 >= 348.f) return;
  const int cln = sab.n;
  auto atStreet = [&](vec2 p, float reach, vec2 &nd) {
    float best = 1e9f;
    nd = {};
    for (int i = 0; i < cln; i++) {
      const float d2 = len(sab.pts[i] - p);
      if (d2 < best) {
        best = d2;
        nd = sab.pts[i] - p;
      }
    }
    if (len(nd) > 1e-4f) nd = nd * (1.f / len(nd));
    return best < reach;
  };
  // Which side of the street: the carriageway runs north, so a wall west of the line is left of it.
  auto sideOf = [&](vec2 p) -> float {
    float best = 1e9f, sgn = 1.f;
    for (int i = 0; i + 1 < cln; i++) {
      const float d2 = len(sab.pts[i] - p);
      if (d2 < best) {
        best = d2;
        vec2 t = sab.pts[i + 1] - sab.pts[i];
        if (t.y < 0) t = t * -1.f;
        const float Lt = len(t);
        if (Lt > 1e-4f) sgn = (t.x * (p.y - sab.pts[i].y) - t.y * (p.x - sab.pts[i].x)) >= 0 ? 1.f : -1.f;
      }
    }
    return sgn;
  };
  int walls = 0;
  for (const GtamsUnit &u : GTAMS_UNITS)
    for (int mi = 0; mi < u.massN && walls < 64; mi++) {
      const GtamsMass &b = u.masses[mi];
      if (b.h < 6.f || b.h > 24.f) continue;  // street blocks run low slabs to a few tall points
      for (int i = 0; i < b.n && walls < 64; i++) {
        const vec2 a = b.p[i], c = b.p[(i + 1) % b.n], d = c - a;
        const float L = len(d);
        if (L < 10.f) continue;
        const vec2 mid = (a + c) * .5f;
        // One tile draws each face: the one whose half-open box holds the wall's midpoint. Without
        // this every tile in the city stacked a copy of the street's faces into its own mesh.
        if (mid.x < x0 || mid.x >= x1 || mid.y < z0 || mid.y >= z1) continue;
        if (mid.y < 95 || mid.y > 348) continue;  // cheap band before the scans below
        const bool west = sideOf(mid) > 0;  // the white side; the brick side answers it
        vec2 nd;
        // The west side's blocks stand back behind the paved gap, so its walls count from further out;
        // the east side wears its front at the kerb like every other street.
        if (!atStreet(mid, west ? 34.f : 16.f, nd)) continue;
        // Outward from the mass centroid, never by probing into the map: neighbours share wall lines here,
        // and a probe lands inside them as easily as outside. The facing gate below then refuses whatever
        // looks away from the street, so two masses on one plane still dress once, the one that faces out.
        vec2 n{-d.y / L, d.x / L};
        if (dot(n, mid - vec2{b.cx, b.cz}) < 0) n = n * -1.f;
        if (gtamsClubFront(mid, 4)) continue;
        if (dot(n, nd) < .25f) continue;  // a wall facing away from the street wears no front
        walls++;
        const vec2 t = d * (1.f / L);
        MB m = facade({a.x + n.x * GTAMS_FACADE_OUT, 0, a.y + n.y * GTAMS_FACADE_OUT}, {t.x, 0, t.y}, {n.x, 0, n.y});
        const float H = b.h;
        const int accent = west && mid.y > 250 && mid.y < 280 ? 1 : !west && mid.y > 240 && mid.y < 270 ? 2 : 0;
        if (west) gtamsSabWhiteFace(m, L, H, accent);
        else gtamsSabBrickFace(m, L, H, accent);
      }
    }
}
void gtamsStreetExtras(float x0, float x1, float z0, float z1) {
  gtamsSabFurniture(x0, x1, z0, z1);  // the bike rows of Sint Antoniesbreestraat
  gtamsSabFronts(x0, x1, z0, z1);     // the two faces of its whole length
  auto owned = [&](vec2 p) { return p.x >= x0 && p.x < x1 && p.y >= z0 && p.y < z1; };
  const vec2 mid{(x0 + x1) * .5f, (z0 + z1) * .5f};
  if (mid.x > -130 && mid.x < 110 && mid.y > -110 && mid.y < 150 && !gtamsRedLight(mid.x, mid.y)) return;
  auto open = [&](vec2 p, float walk) { return !gtamsClubFront(p, 4) && gtamsDressOpen(p.x, p.y) && !gtamsInCarriage(p.x, p.y, -.7f) && gtamsWalkClear(p.x, p.y, walk); };
  // terraces and A-boards, front by front
  int tables = 0, boards = 0;
  for (const GtamsShopAt &s : gtamsShopsAt) {
    if (s.fascia < 0 || s.fascia >= (int)fascias().size()) continue;
    const char tr = fascias()[s.fascia].trade;
    const vec2 r = gtamsFrontRight(s.inward), n = s.inward * -1.f;
    const unsigned h = gfHash((unsigned)(int)(s.mid.x * 8), (unsigned)(int)(s.mid.y * 8));
    if (gtamsJordaan(s.mid.x, s.mid.y)) gtamsJordaanDoor(s.mid, n, r, s.w, h);
    if (strchr("brcp", tr) && tables < 8 && gtamsStreetCorridor(s.mid.x + n.x * 2, s.mid.y + n.y * 2) >= 8.5f) {
      const int rows = gtamsStreetCorridor(s.mid.x + n.x * 2, s.mid.y + n.y * 2) >= 16.f ? 2 : 1;
      for (int row = 0; row < rows; row++)
        for (float u : {-2.4f, 0.f, 2.4f}) {
          if (tables >= 8 || (row == 0 && fabsf(u) < 1 && rows == 1 && s.w < 5)) continue;
          if (row == 0 && fabsf(u) < 1) continue;  // the way in stays open
          const vec2 p = s.mid + n * (1.75f + row * 2.5f) + r * u;
          if (!open(p, 1.5f) || !open(p + n * .9f, 1.f)) continue;
          wTable(p.x, p.y, .04f, (int)(h + row * 7 + (int)(u * 3)) & 0xffff, (h >> 3) & 1 || row);
          tables++;
        }
    } else if (h % 100 < 34 && boards < 4) {
      const vec2 p = s.mid + n * 1.35f + r * (s.w * .5f - .5f);
      if (!open(p, .85f)) continue;
      aFrame(p.x, p.y, atan2f(n.x, n.y) + ((h >> 8) & 1 ? .25f : -.2f), tPosters[(h >> 4) % 12]);
      boards++;
    }
  }
  // containers, bags and flags along the streets
  int waste = 0, flags = 0, bags = 0;
  for (const GtamsUnit &u : GTAMS_UNITS)
    for (int i = 0; i < u.wayN; i++) {
      const GtamsWay &w = u.ways[i];
      if (fabsf(w.offset) > .01f || !(gtamsCarriage(w.kind) || (w.kind == 2 && w.width >= 4.f)) || !gtamsHitsTile(w.p, w.n, x0 - 6, x1 + 6, z0 - 6, z1 + 6)) continue;
      float walked = (float)(i % 7) * 7.f;
      for (int k = 0; k + 1 < w.n; k++) {
        const vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        const float L = len(d);
        if (L < .5f) continue;
        const vec2 t = d * (1.f / L), n{-t.y, t.x};
        for (float s = 24.f - fmodf(walked, 24.f); s < L; s += 24.f) {
          const vec2 c = a + t * s;
          if (!lmIn(c, x0 - 12, x1 + 12, z0 - 12, z1 + 12)) continue;
          const unsigned h = gfHash((unsigned)(int)(c.x * 4), (unsigned)(int)(c.y * 4));
          const float cor = gtamsStreetCorridor(c.x, c.y);
          // Waste containers belong beside a street, never inside a plaza or a square (user,
          // 2026-12-31): a footway more than 14 m from any carriageway gets none.
          if (gtamsStreetDist(c.x, c.y) > 14.f) continue;
          if (h % 5 == 0 && flags < 2 && owned(c) && cor >= 6.5f && (gtamsCorridorDense(c.x, c.y) || w.kind != 0)) {
            // flags on a cable from front to front
            float hit[2] = {0, 0};
            for (int q = 0; q < 2; q++)
              for (float g = 2; g < 13; g += .25f)
                if (gtamsInsideMass(c.x + n.x * (q ? -g : g), c.y + n.y * (q ? -g : g))) {
                  hit[q] = g;
                  break;
                }
            if (hit[0] > 0 && hit[1] > 0) {
              const vec2 A = c + n * hit[0], B = c - n * hit[1];
              const float y = 6.6f, W = len(A - B);
              MB m = mb();
              m.st = S(0x2a2c2e, M_METAL, .5f, 0, .5f);
              m.cyl({A.x, y, A.y}, {B.x, y, B.y}, .018f, .018f, 4, false);
              const int cn = std::max(1, (int)(W / 3.4f));
              for (int q = 0; q < cn; q++) {
                const vec2 p = A + (B - A) * ((q + .5f) / cn);
                gtamsCityFlag(m, {p.x, y, p.y}, {n.x, 0, n.y}, .95f, 1.7f);
              }
              flags++;
              continue;
            }
          }
          if (cor < 9.f) continue;
          for (float side : {(h & 64) ? 1.f : -1.f, (h & 64) ? -1.f : 1.f}) {
            bool done = false;
            for (float g = .9f; g < 4.6f && !done; g += .6f) {
              const vec2 p = c + n * (side * (w.width * .5f + g)), p2 = p + t * 1.75f, p3 = p + t * 3.3f;
              const float yaw = atan2f(-n.x * side, -n.y * side);
              if (!owned(p)) continue;
              if (h % 5 < 3 && waste < 2) {
                if (!open(p, .95f) || !open(p2, .95f)) continue;
                gtamsWasteColumn(p, yaw, (h >> 9) & 1 ? 0 : 3);
                gtamsWasteColumn(p2, yaw, 1 + ((h >> 10) & 1));
                if ((h >> 11) % 3 && open(p3, .8f)) garbage(p3.x, p3.y, 4 + (h >> 13) % 4, (int)(h & 0xffff), .5f);
                waste++;
                done = true;
              } else if (h % 5 == 3 && bags < 2 && open(p, .8f)) {
                garbage(p.x, p.y, 3 + (h >> 13) % 5, (int)(h & 0xffff), .5f);
                bags++;
                done = true;
              }
            }
            if (done) break;
          }
        }
        walked += L;
      }
    }
}
