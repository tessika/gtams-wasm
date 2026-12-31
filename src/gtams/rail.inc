// ---- The railway round Centraal: ballast, sleepers, rails, overhead line and standing trains (rail_data.inc) ----
// Drawn at street level like the platforms of the train shed. Where a street crosses, only the rails lie in the road.
static bool gtamsOnRail(float x, float z, float r) {  // for props: is this on a track?
  if (z > -500) return false;
  for (int t = 0; t < RAIL_TRACKS_N; t++) {
    const GtamsRailPt *p = RAIL_PTS + RAIL_TRACKS[t][0];
    for (int i = 0; i + 1 < RAIL_TRACKS[t][1]; i++) {
      float u = 0;
      if (fabsf(p[i].x - x) < 12 + r && fabsf(p[i].z - z) < 12 + r && gtamsSegDist(x, z, {p[i].x, p[i].z}, {p[i + 1].x, p[i + 1].z}, u) < r) return true;
    }
  }
  return false;
}
// One car, front along local +x, 2.9 m wide. kind 0: double-deck Intercity; 1: Sprinter. cab: which ends have one (1 front, 2 back).
void gtamsRailCar(vec2 a, vec2 b, int kind, int cab, bool fine, float lift = 0) {
  const vec2 d = a - b, c = (a + b) * .5f;
  const float L = len(d) * .5f, yaw = atan2f(d.y, d.x), H = kind ? 3.95f : 4.65f, W = 1.45f, y0 = 1.05f;
  static const Finish yellow = S(0xf0b010, M_PLAIN, .35f), blue = S(0x14306e, M_PLAIN, .35f), dark = S(0x1a1d20, M_PLAIN, .6f), glass = S(0x10151a, M_PLAIN, .08f);
  MB m = mb();
  m.X = mAt({c.x, .2f + lift, c.y}, yaw);
  const float f = cab & 1 ? L - 1.7f : L, r = cab & 2 ? -L + 1.7f : -L;
  m.st = yellow;
  m.bbox({r, y0, -W}, {f, H - .35f, W});
  m.st = kind ? S(0xe9ebee, M_PLAIN, .45f) : S(0x9aa0a6, M_PLAIN, .5f);
  m.bbox({r, H - .35f, -W + .18f}, {f, H, W - .18f});  // the roof
  m.st = dark;
  m.bbox({-L + .6f, .45f, -W + .2f}, {L - .6f, y0, W - .2f});
  for (float e : {1.f, -1.f}) {  // the ends: a raked nose with a cab window, or the gangway
    if (cab & (e > 0 ? 1 : 2)) {
      const float x0 = e * (L - 1.7f), x1 = e * L;
      auto q = [&](vec3 A, vec3 B, vec3 C, vec3 D) { e > 0 ? m.quad(A, B, C, D) : m.quad(D, C, B, A); };
      m.st = yellow;
      q({x1, y0, W - .2f}, {x1, y0, -W + .2f}, {x1, 2.35f, -W + .2f}, {x1, 2.35f, W - .2f});
      m.st = glass;
      q({x1, 2.35f, W - .2f}, {x1, 2.35f, -W + .2f}, {x0, H - .35f, -W + .1f}, {x0, H - .35f, W - .1f});
      m.st = blue;
      for (float s : {1.f, -1.f}) {
        const vec3 A{x0, y0, s * W}, B{x1, y0, s * (W - .2f)}, C{x1, 2.35f, s * (W - .2f)}, D{x0, H - .35f, s * W};
        if (s * e > 0) m.quad(A, B, C, D);
        else m.quad(D, C, B, A);
      }
      m.st = S(0xfff2c8, M_GLOW, .3f, .35f);
      for (float s : {-.85f, .85f}) m.box({x1 + e * .02f, 1.5f, s}, {.03f, .1f, .16f});
    } else {
      m.st = dark;
      m.bbox({e > 0 ? L : -L - .3f, y0 + .1f, -.6f}, {e > 0 ? L + .3f : -L, 3.1f, .6f});
    }
  }
  for (float s : {1.f, -1.f}) {
    const float z = s * (W + .012f), t = s * .012f;
    auto band = [&](float xa, float xb, float ya, float yb, const Finish &fi, float off = 0) {
      m.st = fi;
      m.bbox({xa, ya, std::min(z, z + t) + s * off}, {xb, yb, std::max(z, z + t) + s * off});
    };
    if (kind) {
      band(r, f, 1.95f, 2.95f, glass);
      band(r, f, y0, 1.35f, blue);
    } else {  // two rows of windows
      band(r + .5f, f - .5f, 1.35f, 2.05f, glass);
      band(r + .5f, f - .5f, 2.95f, 3.75f, glass);
      band(r, f, 2.2f, 2.8f, blue);
    }
    for (float x : {-L * .55f, L * .55f}) {
      band(x - .75f, x + .75f, y0 + .05f, 3.15f, blue, .012f);
      band(x - .55f, x - .06f, 1.9f, 2.9f, glass, .026f);
      band(x + .06f, x + .55f, 1.9f, 2.9f, glass, .026f);
    }
  }
  if (fine) {
    m.st = S(0x2c2a28, M_METAL, .6f, 0, .5f);
    for (float x : {-L + 3.f, -L + 5.4f, L - 5.4f, L - 3.f})
      for (float s : {-.72f, .72f}) m.cyl({x, .46f, s - .07f}, {x, .46f, s + .07f}, .44f, .44f, 12);
    solid(SOL_BOX, {c.x, 0, c.y}, {L, 0, W}, yaw, 0, H + lift, H + lift, SF_METAL, true);
  }
}
void gtamsRail(float x0, float x1, float z0, float z1, bool fine) {
  if (z0 > -500) return;
  auto mine = [&](vec2 p) { return p.x >= x0 && p.x < x1 && p.y >= z0 && p.y < z1; };
  MB bed = mb(), iron = mb(), wood = mb();
  bed.st = S(0x5b544c, M_ASPHALT, .95f);
  iron.st = S(0x8b8783, M_METAL, .35f, 0, .6f);
  wood.st = S(0x857f76, M_STONE, .9f);
  for (int t = 0; t < RAIL_TRACKS_N; t++) {
    const GtamsRailPt *p = RAIL_PTS + RAIL_TRACKS[t][0];
    const int n = RAIL_TRACKS[t][1];
    for (int i = 0; i + 1 < n; i++) {
      const vec2 a{p[i].x, p[i].z}, b{p[i + 1].x, p[i + 1].z}, d = b - a;
      const float L = len(d);
      if (L < .1f || !mine((a + b) * .5f)) continue;
      const vec2 u = d * (1.f / L), v{-u.y, u.x};
      const int k = p[i].k;
      const float y = k == 1 ? .085f : .21f;
      auto strip = [&](MB &m, float o, float hw, float yy) {
        const vec2 l = v * (o - hw), r = v * (o + hw);
        m.quad({a.x + r.x, yy, a.y + r.y}, {b.x + r.x, yy, b.y + r.y}, {b.x + l.x, yy, b.y + l.y}, {a.x + l.x, yy, a.y + l.y});
      };
      if (k == 0) strip(bed, 0, 1.75f, .10f + .002f * (t % 5));
      if (k == 2) {  // over water: a steel deck between two girders
        MB g = mb();
        g.st = S(0x3f4c4a, M_METAL, .6f, 0, .3f);
        g.X = mAt({(a.x + b.x) * .5f, 0, (a.y + b.y) * .5f}, atan2f(u.y, u.x));
        g.box({0, -.12f, 0}, {L * .5f, .2f, 1.8f});
        for (float s : {-1.75f, 1.75f}) g.box({0, .25f, s}, {L * .5f, .5f, .12f});
      }
      for (float s : {-.72f, .72f}) {
        strip(iron, s, .045f, y + .02f);
        if (fine && k == 0)
          for (float e : {-1.f, 1.f}) {
            const vec2 q = v * (s + e * .045f);
            const vec3 A{a.x + q.x, .1f, a.y + q.y}, B{b.x + q.x, .1f, b.y + q.y}, up{0, y - .08f, 0};
            if (e < 0) iron.quad(A, B, B + up, A + up);
            else iron.quad(B, A, A + up, B + up);
          }
      }
      if (fine && k == 0)
        for (float s = .45f; s < L; s += .9f) {
          const vec2 c = a + u * s, h = v * 1.25f, w = u * .13f;
          const float yy = .145f;
          wood.quad({c.x + h.x - w.x, yy, c.y + h.y - w.y}, {c.x + h.x + w.x, yy, c.y + h.y + w.y}, {c.x - h.x + w.x, yy, c.y - h.y + w.y}, {c.x - h.x - w.x, yy, c.y - h.y - w.y});
        }
      if (i % 5 == 2 && k == 0) {  // a mast beside every other track, its arm over the rails, the wire between them
        const vec2 q = (a + b) * .5f + v * 2.35f;
        if (!gtamsOnRail(q.x, q.y, 1.5f) && !gtamsInsideMass(q.x, q.y) && !gtamsInWater(q.x, q.y) && !gtamsOnTravel(q.x, q.y, .5f)) {
          MB g = mb();
          g.st = S(0x6f7a72, M_METAL, .55f, 0, .4f);
          g.cyl({q.x, 0, q.y}, {q.x, 7.4f, q.y}, .13f, .09f, 6);
          const vec2 e = (a + b) * .5f;
          g.cyl({q.x, 6.7f, q.y}, {e.x, 6.3f, e.y}, .04f, .04f, 5);
          g.cyl({q.x, 5.9f, q.y}, {e.x, 6.3f, e.y}, .03f, .03f, 5);
          if (fine) solid(SOL_BOX, {q.x, 0, q.y}, {.15f, 0, .15f}, 0, 0, 7.4f, 7.4f, SF_METAL, true);
        }
      }
      if (fine) {
        MB g = mb();
        g.st = S(0x2a2c2e, M_METAL, .5f, 0, .5f);
        g.cyl({a.x, 6.2f, a.y}, {b.x, 6.2f, b.y}, .014f, .014f, 3, false);
      }
    }
  }
  for (int i = 0; i < RAIL_CARS_N; i++) {
    const GtamsRailCar &c = RAIL_CARS[i];
    if (mine((c.a + c.b) * .5f)) gtamsRailCar(c.b, c.a, c.kind, (c.i == 3 ? 1 : 0) | (c.i == 0 ? 2 : 0), fine);
  }
}
