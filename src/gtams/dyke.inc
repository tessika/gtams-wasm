// ---- The ring railway and metro 50 on their dyke, west of the A10 (dyke_data.inc, tools/bake_gtams_dyke.py) ----
// Grass slopes, tracks on top, streets underneath on a deck, and stations De Vlugtlaan and Jan van Galenstraat up there between the metro tracks.
// The slabs are unit "DYKE" (claimed by LM_RING: no windows or shops); nobody gets up, a fence runs along the foot.
void gtamsMetroCar(vec2 a, vec2 b, int cab, bool fine, float lift) {  // an M5: white-grey, blue doors, black window band
  const vec2 d = a - b, c = (a + b) * .5f;
  const float L = len(d) * .5f, W = 1.45f, y0 = .95f, H = 3.65f, yaw = atan2f(d.y, d.x);
  MB m = mb();
  m.X = mAt({c.x, lift, c.y}, yaw);
  m.st = S(0xdfe2e4, M_PLAIN, .4f);
  m.bbox({-L, y0, -W}, {L, H - .2f, W});
  m.st = S(0x8d9499, M_PLAIN, .5f);
  m.bbox({-L, H - .2f, -W + .15f}, {L, H, W - .15f});
  m.st = S(0x1a1d20, M_PLAIN, .6f);
  m.bbox({-L + .5f, .4f, -W + .2f}, {L - .5f, y0, W - .2f});
  for (float s : {-1.f, 1.f}) {
    const float z = s * (W + .01f);
    auto band = [&](float xa, float xb, float ya, float yb, unsigned col, float rough, float off) {
      m.st = S(col, M_PLAIN, rough);
      m.bbox({xa, ya, std::min(z, z + s * off)}, {xb, yb, std::max(z, z + s * off)});
    };
    band(-L + .3f, L - .3f, 1.75f, 2.85f, 0x10151a, .08f, .01f);
    band(-L, L, y0, 1.12f, 0xd22a2a, .4f, .01f);
    for (float x : {-L * .66f, 0.f, L * .66f}) band(x - .7f, x + .7f, y0 + .05f, 3.1f, 0x1f5fa8, .4f, .025f);
  }
  for (float e : {1.f, -1.f}) {
    if (!(cab & (e > 0 ? 1 : 2))) continue;
    m.st = S(0x10151a, M_PLAIN, .08f);
    m.bbox({e > 0 ? L : -L - .03f, 1.7f, -W + .15f}, {e > 0 ? L + .03f : -L, 3.2f, W - .15f});
    m.st = S(0xfff2c8, M_GLOW, .3f, .35f);
    for (float s : {-1.f, 1.f}) m.box({e * (L + .02f), 1.35f, s}, {.03f, .09f, .14f});
  }
  (void)fine;
}
void gtamsDyke(float x0, float x1, float z0, float z1, bool fine) {
  if (x0 > -4000 || x1 < -4600) return;
  const float H = DYKE_H;
  auto in = [&](vec2 p) { return p.x >= x0 && p.x < x1 && p.y >= z0 && p.y < z1; };
  const Finish concrete = S(0xa9a79d, M_PLAIN, .9f), steel = S(0x6f7a72, M_METAL, .55f, 0, .4f), white = S(0xe9e9e4, M_PLAIN, .6f);
  MB bed = mb(), m = mb(), grass = mb(), iron = mb(), wood = mb();
  bed.st = S(0x6a6258, M_ASPHALT, .95f);
  grass.st = S(0x56733a, M_GRASS, .95f);
  iron.st = S(0x8b8783, M_METAL, .35f, 0, .6f);
  wood.st = S(0x857f76, M_STONE, .9f);
  auto cap = [&](MB &o, const GtamsMass &b, float y, bool up) {
    for (int t = 0; t < b.tn; t++) {
      vec2 q[3] = {b.p[b.tri[t][0]], b.p[b.tri[t][1]], b.p[b.tri[t][2]]};
      if (((q[1].x - q[0].x) * (q[2].y - q[0].y) - (q[1].y - q[0].y) * (q[2].x - q[0].x) > 0) == up) std::swap(q[1], q[2]);
      uint32_t k = 0;
      for (int j = 0; j < 3; j++) {
        const uint32_t v = o.vert({q[j].x, y, q[j].y}, {0, up ? 1.f : -1.f, 0}, q[j]);
        if (!j) k = v;
      }
      o.tri(k, k + 1, k + 2);
    }
  };
  for (int i = 0; i < DYKE_TOPS_N; i++)
    if (in({DYKE_TOPS[i].cx, DYKE_TOPS[i].cz})) cap(bed, DYKE_TOPS[i], H, true);
  m.st = concrete;
  for (int i = 0; i < DYKE_DECKS_N; i++)
    if (in({DYKE_DECKS[i].cx, DYKE_DECKS[i].cz})) cap(bed, DYKE_DECKS[i], H, true), cap(m, DYKE_DECKS[i], H - 1.1f, false);
  if (fine)
    for (int i = 0; i < DYKE_SOLIDS_N; i++)
      if (in({DYKE_SOLIDS[i].cx, DYKE_SOLIDS[i].cz})) gtamsCollision(DYKE_SOLIDS[i].p, DYKE_SOLIDS[i].tri, DYKE_SOLIDS[i].tn, 0, H);
  auto both = [&](MB &o, vec3 a, vec3 b, vec3 c, vec3 d) { o.quad(a, b, c, d), o.quad(d, c, b, a); };
  for (const GtamsDykeEdge &e : DYKE_EDGES) {
    const vec2 mid = (e.a + e.b) * .5f, foot = (e.fa + e.fb) * .5f;
    if (!in(mid)) continue;
    const float L = len(e.b - e.a), out = len(foot - mid);
    if (L < .05f) continue;
    if (e.deck) {  // the side beam, with a railing on it
      m.st = concrete;
      both(m, {e.a.x, H - 1.2f, e.a.y}, {e.b.x, H - 1.2f, e.b.y}, {e.b.x, H + .35f, e.b.y}, {e.a.x, H + .35f, e.a.y});
    } else {
      const vec3 A{e.a.x, H, e.a.y}, B{e.b.x, H, e.b.y}, C{e.fb.x, 0, e.fb.y}, D{e.fa.x, 0, e.fa.y};
      if (out < 1.4f) {  // no room for a slope: a retaining wall
        m.st = concrete;
        both(m, D, C, B, A);
      } else if (cross(B - A, C - A).y > 0)
        grass.quad(A, B, C, D);
      else
        grass.quad(D, C, B, A);
    }
    m.st = steel;  // a fence up here, or along the foot of the slope
    const bool top = e.deck || out < 1.4f;
    const vec2 p = top ? e.a : e.fa, q = top ? e.b : e.fb;
    const float y = top ? H + (e.deck ? .35f : 0) : 0, h = top ? 1.f : 1.15f;
    if (!fine) continue;
    for (float k : {.5f, 1.f}) m.cyl({p.x, y + h * k, p.y}, {q.x, y + h * k, q.y}, .025f, .025f, 4, false);
    const int n = std::max(1, (int)(len(q - p) / 2.4f));
    for (int i = 0; i < n; i++) {
      const vec2 s = p + (q - p) * ((float)i / n);
      m.cyl({s.x, y, s.y}, {s.x, y + h, s.y}, .035f, .035f, 5, false);
    }
    if (!top && out > 4.5f && ((int)fabsf(mid.x * 3 + mid.y * 7) & 3) == 0) {  // scrub on the slope
      MB b = mb();
      const vec2 c = mid + (foot - mid) * .55f;
      b.st = S(((int)fabsf(mid.y) & 1) ? 0x3f5a2c : 0x4c6a32, M_GRASS, .95f);
      b.X = mAt({c.x, H * .45f - .2f, c.y}, mid.y);
      b.ball({0, .5f, 0}, {1.3f, .95f, 1.1f}, 8, 5);
    }
  }
  for (const vec4 &e : DYKE_ENDS) {  // the abutments
    if (!in({(e.x + e.y) * .5f, e.z})) continue;
    m.st = concrete;
    both(m, {e.x, 0, e.z}, {e.y, 0, e.z}, {e.y, H - 1.1f, e.z}, {e.x, H - 1.1f, e.z});
  }
  for (const vec2 &p : DYKE_PIERS)
    if (in(p)) {
      m.st = concrete;
      m.cyl({p.x, 0, p.y}, {p.x, H - 1.1f, p.y}, .45f, .45f, 12, false);
      if (fine) solidPoly({{p.x - .4f, p.y - .4f}, {p.x + .4f, p.y - .4f}, {p.x + .4f, p.y + .4f}, {p.x - .4f, p.y + .4f}}, 0, H - 1.1f, SF_BRICK);
    }
  // the tracks
  const int n = (int)(sizeof DYKE_TRACKS / sizeof DYKE_TRACKS[0]);
  for (int i = 0; i + 1 < n; i++) {
    const vec3 &p = DYKE_TRACKS[i], &q = DYKE_TRACKS[i + 1];
    if (p.z < 0) continue;
    const vec2 a{p.x, p.y}, b{q.x, q.y}, d = b - a, mid = (a + b) * .5f;
    const float L = len(d);
    if (L < .1f || !in(mid)) continue;
    const vec2 u = d * (1.f / L), v{-u.y, u.x};
    auto strip = [&](MB &o, float at, float hw, float y) {
      const vec2 l = v * (at - hw), r = v * (at + hw);
      o.quad({a.x + r.x, y, a.y + r.y}, {b.x + r.x, y, b.y + r.y}, {b.x + l.x, y, b.y + l.y}, {a.x + l.x, y, a.y + l.y});
    };
    for (float s : {-.72f, .72f}) strip(iron, s, .05f, H + .2f);
    if (p.z > .5f) strip(iron, 1.25f, .06f, H + .28f);  // the metro's third rail
    if (fine)
      for (float s = .6f; s < L; s += 1.2f) {
        const vec2 c = a + u * s, h = v * 1.25f, w = u * .13f;
        const float y = H + .1f;
        wood.quad({c.x + h.x - w.x, y, c.y + h.y - w.y}, {c.x + h.x + w.x, y, c.y + h.y + w.y}, {c.x - h.x + w.x, y, c.y - h.y + w.y}, {c.x - h.x - w.x, y, c.y - h.y - w.y});
      }
    if (p.z > .5f) continue;
    m.st = S(0x2a2c2e, M_METAL, .5f, 0, .5f);
    if (fine) m.cyl({a.x, H + 6.2f, a.y}, {b.x, H + 6.2f, b.y}, .014f, .014f, 3, false);
    if (i % 5 == 2) {
      const vec2 g = mid + v * 2.2f;
      m.st = steel;
      m.cyl({g.x, H, g.y}, {g.x, H + 7.4f, g.y}, .13f, .09f, 6);
      m.cyl({g.x, H + 6.7f, g.y}, {mid.x, H + 6.3f, mid.y}, .04f, .04f, 5);
    }
  }
  for (const GtamsDykeCar &c : DYKE_CARS)
    if (in((c.a + c.b) * .5f)) {
      const int cab = (c.i == c.n - 1 ? 1 : 0) | (c.i == 0 ? 2 : 0);
      if (c.metro) gtamsMetroCar(c.b, c.a, cab, fine, H + .15f);
      else gtamsRailCar(c.b, c.a, 1, cab, fine, H);
    }
  // the stations: an island platform with a long canopy
  for (const GtamsDykePlatform &pl : DYKE_PLATFORMS) {
    const vec2 a = pl.a, d = pl.b - a;
    const float L = len(d), hw = std::min(pl.w * .5f, 4.4f);
    const vec2 u = d * (1.f / L);
    const int parts = (int)ceilf(L / 10.f);
    for (int i = 0; i < parts; i++) {
      const vec2 c = a + d * ((i + .5f) / parts);
      if (!in(c)) continue;
      const float hl = L / parts * .5f;
      MB o = mb();
      o.X = mAt({c.x, H, c.y}, atan2f(u.y, u.x));
      o.st = S(0xb9b7ae, M_PAVER, .9f);
      o.bbox({-hl, 0, -hw}, {hl, 1.05f, hw});
      o.st = white;
      for (float s : {-1.f, 1.f}) o.bbox({-hl, 1.05f, s * (hw - .5f) - .06f}, {hl, 1.07f, s * (hw - .5f) + .06f});
      if (i < 1 || i > parts - 2) continue;
      o.st = S(0x2f6f9f, M_METAL, .5f, 0, .4f);  // blue steel, a white roof
      o.cyl({0, 1.05f, 0}, {0, 4.3f, 0}, .16f, .16f, 8, false);
      o.bbox({-hl, 4.2f, -.12f}, {hl, 4.45f, .12f});
      o.st = white;
      o.bbox({-hl, 4.45f, -hw + .5f}, {hl, 4.62f, hw - .5f});
      if (!fine) continue;
      o.st = S(0xfff4d8, M_GLOW, .4f, .5f, .3f);
      for (float s : {-2.f, 2.f}) o.bbox({-1.2f, 4.38f, s - .07f}, {1.2f, 4.44f, s + .07f});
      o.st = steel;
      if (i & 1) o.bbox({2.f, 1.45f, -.25f}, {4.4f, 1.52f, .25f}), o.bbox({2.1f, 1.05f, -.05f}, {2.2f, 1.45f, .05f}), o.bbox({4.2f, 1.05f, -.05f}, {4.3f, 1.45f, .05f});
      else {
        decal(o, {-2.6f, 3.1f, .02f}, {2.6f, 0, 0}, {0, .53f, 0}, tMetroAt[4 + pl.board], .15f);
        decal(o, {0, 3.1f, -.02f}, {-2.6f, 0, 0}, {0, .53f, 0}, tMetroAt[4 + pl.board], .15f);
      }
    }
  }
}
