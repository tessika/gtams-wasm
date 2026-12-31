// ---- Across the IJ: the A'DAM tower and EYE Filmmuseum (members of Kit; the plans are the OSM building parts) ----
// A quad facing `out`, whatever the order of its corners.
void ijFace(MB &m, vec3 A, vec3 B, vec3 C, vec3 D, vec3 out) {
  if (dot(cross(B - A, D - A), out) > 0) m.quad(A, B, C, D);
  else m.quad(D, C, B, A);
}
static vec2 ijMix(vec2 a, vec2 b, float t) { return a + (b - a) * t; }
// A'DAM Toren (A. Staal 1971, Shell's old tower; new fronts 2016): a white plinth, a shaft of 18 floors in a grid of concrete frames,
// a glass neck, and a white crown turned 45 degrees, with the lookout on top.
void lmAdam(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  const vec2 C{119.7f, -1236.7f};
  const Finish white = S(0xe9e8e4, M_PLAIN, .6f), glass = S(0x26343d, M_PLAIN, .1f), frame = S(0xd9d6cf, M_PLAIN, .7f), dark = S(0x33393d, M_PLAIN, .5f);
  auto in = [&](vec2 p) { return lmIn(p, x0, x1, z0, z1); };
  // the plinth: two floors round the foot, glass between white bands
  for (int e = 0; e < b.n; e++) {
    const vec2 A = b.p[e], B = b.p[(e + 1) % b.n];
    if (len(B - A) < .4f || !in((A + B) * .5f)) continue;
    float W;
    const vec2 t = norm(B - A), n{t.y, -t.x}, mid = (A + B) * .5f;
    const bool left = gtamsPointIn(mid.x + n.x * .3f, mid.y + n.y * .3f, b.p, b.n);
    MB f = lmFront(A, B, mid + n * (left ? 1.f : -1.f), 0, W);
    f.st = white;
    gfRect(f, 0, 0, W, 7.f, 0);
    f.st = glass;
    gfRect(f, .25f, .5f, W - .25f, 3.1f, .02f);
    gfRect(f, .25f, 4.1f, W - .25f, 6.2f, .02f);
    f.st = white;
    if (fine)
      for (float x = 2.4f; x < W - .5f; x += 2.4f) gfRect(f, x - .06f, .5f, x + .06f, 6.2f, .04f);
  }
  MB cap = mb();
  cap.st = S(0x8f918f, M_ROOF, .9f);
  lmFootCap(cap, b, 7.f, x0, x1, z0, z1);
  if (!in(C)) return;
  const vec2 q[4] = {{104.8f, -1225.4f}, {130.8f, -1221.7f}, {134.4f, -1247.6f}, {107.9f, -1251.4f}};
  MB m = mb();
  m.st = white;
  for (int e = 0; e < 4; e++)  // the legs between plinth and shaft
    for (int k = 0; k < 4; k++) {
      const vec2 p = ijMix(q[e], q[(e + 1) % 4], (k + .5f) / 4), i = p + norm(C - p) * 1.6f;
      m.cyl({i.x, 7, i.y}, {i.x, 10, i.y}, .55f, .55f, 8, false);
    }
  auto flat = [&](const vec2 *p, int n, float y, bool up) {
    for (int k = 1; k + 1 < n; k++) {
      const vec3 A{p[0].x, y, p[0].y}, B{p[k].x, y, p[k].y}, D{p[k + 1].x, y, p[k + 1].y};
      const vec3 g = cross(B - A, D - A);
      if ((g.y > 0) == up) m.quad(A, B, D, D);
      else m.quad(A, D, B, B);
    }
  };
  flat(q, 4, 10.f, false);
  flat(q, 4, 64.f, true);
  for (int e = 0; e < 4; e++) {
    float W;
    MB f = lmFront(q[e], q[(e + 1) % 4], C, 0, W);
    f.st = glass;
    gfRect(f, 0, 10, W, 64, 0);
    const int NB = 6;
    f.st = frame;
    for (int fl = 0; fl <= 18; fl++) f.bbox({0, 10 + fl * 3.f - .32f, -.1f}, {W, 10 + fl * 3.f + .32f, .35f}, fine ? 0 : 8);
    for (int k = 0; k <= NB; k++) {
      const float x = W * k / NB;
      f.bbox({std::max(0.f, x - .42f), 9.7f, -.1f}, {std::min(W, x + .42f), 64.3f, .42f});
    }
    if (fine) {
      f.st = dark;
      for (int k = 0; k < NB; k++) gfRect(f, W * (k + .62f) / NB - .05f, 10, W * (k + .62f) / NB + .05f, 64, .06f);
    }
  }
  m.st = S(0x3a4c56, M_PLAIN, .1f);  // the neck: the revolving restaurant's round of glass
  m.cyl({C.x, 64, C.y}, {C.x, 70, C.y}, 9.6f, 9.6f, fine ? 28 : 14);
  const vec2 r[4] = {{123.f, -1260.f}, {142.f, -1233.f}, {116.f, -1214.f}, {97.f, -1240.f}};  // the crown
  m.st = white;
  flat(r, 4, 70.f, false);
  flat(r, 4, 75.2f, true);
  for (int e = 0; e < 4; e++) {
    float W;
    MB f = lmFront(r[e], r[(e + 1) % 4], C, 0, W);
    f.st = white;
    gfRect(f, 0, 70, W, 75.2f, 0);
    f.st = glass;
    gfRect(f, 1.2f, 71.3f, W - 1.2f, 73.9f, .03f);
    f.st = white;
    for (int k = 1; k < 9; k++) gfRect(f, W * k / 9 - .12f, 71.3f, W * k / 9 + .12f, 73.9f, .06f);
    if (fine) {
      f.st = S(0xb9c4c8, M_METAL, .4f);
      f.bbox({.3f, 76.3f, -.4f}, {W - .3f, 76.36f, -.34f});
      for (float x = .3f; x < W; x += 2.2f) f.bbox({x - .03f, 75.2f, -.4f}, {x + .03f, 76.3f, -.34f});
    }
  }
  const vec2 t[4] = {{126, -1242}, {124, -1231}, {113, -1232}, {115, -1243}};
  m.st = S(0xdcdad4, M_PLAIN, .6f);
  for (int e = 0; e < 4; e++) {
    const vec2 A = t[e], B = t[(e + 1) % 4], o = (A + B) * .5f - C;
    ijFace(m, {A.x, 75.2f, A.y}, {B.x, 75.2f, B.y}, {B.x, 83, B.y}, {A.x, 83, A.y}, {o.x, 0, o.y});
  }
  flat(t, 4, 83.f, true);
  m.st = S(0xd8dadb, M_METAL, .4f);
  m.cyl({C.x, 83, C.y}, {C.x, 100, C.y}, .35f, .08f, 8, false);
  // the swings over the edge: two red frames
  m.st = S(0xc62a22, M_METAL, .5f);
  for (float s : {-1.f, 1.f}) {
    const vec2 e = ijMix(r[1], r[2], .5f + s * .09f), n = norm(e - C);
    m.cyl({e.x - n.x * 2, 75.2f, e.y - n.y * 2}, {e.x + n.x * 1.6f, 79.6f, e.y + n.y * 1.6f}, .11f, .11f, 6);
  }
  if (fine) gtamsCollision(b.p, b.tri, b.tn, 0, 75.f);
}
// EYE Filmmuseum (Delugan Meissl 2012): one white folded body, low in the east and thrown up and out to the west, over a band of glass
// that looks across the IJ, on a sloping white foot with the terrace. Whole in one tile: half of it lies past the edge of the map.
void lmEye(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  if (!lmIn({50.f, -1275.f}, x0, x1, z0, z1)) return;
  struct V { float x, z, lo, hi, ix, iz; };  // the brim's plan, its underside and top; the glass line behind it
  static const V v[] = {{-16, -1262, 14, 25, 4, -1277},   {30, -1262, 11, 21, 30, -1271}, {66, -1259, 8, 16, 62, -1268}, {97, -1262, 5, 9.5f, 88, -1268},
                        {97, -1280, 5, 9.5f, 90, -1279},  {70, -1296, 6, 13, 68, -1291},  {38, -1312, 8, 17, 37, -1306}, {17, -1341, 11, 22, 15, -1335},
                        {-18, -1339, 12, 24, -11, -1332}, {-22, -1300, 13, 25, -7, -1300}};
  const int N = sizeof v / sizeof v[0];
  const vec2 c{36, -1290};
  MB m = mb();
  const Finish white = S(0xf1f1ee, M_PLAIN, .45f), shade = S(0xdfe0de, M_PLAIN, .5f), glass = S(0x2c3d47, M_PLAIN, .08f), warm = S(0x6e5a3c, M_GLOW, .3f, .12f);
  const vec3 ridge{18, 27.5f, -1290}, east{66, 17.5f, -1279};  // the fold along the top
  for (int i = 0; i < N; i++) {
    const V &a = v[i], &d = v[(i + 1) % N];
    const vec2 mid{(a.x + d.x) * .5f, (a.z + d.z) * .5f}, o = mid - c;
    const vec3 out{o.x, 0, o.y}, up{0, 1, 0};
    m.st = i & 1 ? white : shade;
    ijFace(m, {a.x, a.lo, a.z}, {d.x, d.lo, d.z}, {d.x, d.hi, d.z}, {a.x, a.hi, a.z}, out);  // the brim
    m.st = shade;
    ijFace(m, {a.x, a.lo, a.z}, {d.x, d.lo, d.z}, {d.ix, d.lo + .3f, d.iz}, {a.ix, a.lo + .3f, a.iz}, up * -1.f);  // its underside
    m.st = white;  // the roof, up to the fold
    const vec3 ra = a.x > 52 ? east : ridge, rd = d.x > 52 ? east : ridge;
    ijFace(m, {a.x, a.hi, a.z}, {d.x, d.hi, d.z}, rd, ra, up);
    const bool south = i <= 3;
    const float foot = south ? 4.f : 0;
    m.st = south ? glass : white;  // glass to the water, closed to the north
    ijFace(m, {a.ix, foot, a.iz}, {d.ix, foot, d.iz}, {d.ix, d.lo + .3f, d.iz}, {a.ix, a.lo + .3f, a.iz}, out);
    if (!south) continue;
    if (fine) {  // the arena behind the glass, and its bars
      const vec2 A{a.ix, a.iz}, B{d.ix, d.iz};
      const float L = len(B - A);
      for (float t = 1.5f; t < L; t += 3.f) {
        const vec2 p = ijMix(A, B, t / L);
        m.st = white;
        m.cyl({p.x, foot, p.y + .1f}, {p.x + .5f, lerp(a.lo, d.lo, t / L) + .3f, p.y + .1f}, .07f, .07f, 4, false);
      }
      m.st = warm;
      ijFace(m, {a.ix, foot + .2f, a.iz + .05f}, {d.ix, foot + .2f, d.iz + .05f}, {d.ix, foot + 1.1f, d.iz + .05f}, {a.ix, foot + 1.1f, a.iz + .05f}, out);
    }
    // the foot: a terrace at 4 m and the broad steps down to the promenade
    const vec2 ta{a.ix, a.iz + 6.f}, td{d.ix, d.iz + 6.f};
    m.st = S(0xcfccc4, M_PAVER, .8f);
    ijFace(m, {a.ix, 4, a.iz}, {d.ix, 4, d.iz}, {td.x, 4, td.y}, {ta.x, 4, ta.y}, up);
    m.st = white;
    const int K = fine ? 8 : 1;
    for (int k = 0; k < K; k++) {
      const float y1 = 4 - 4.f * k / K, y0 = 4 - 4.f * (k + 1) / K, w0 = 3.2f * k / K, w1 = 3.2f * (k + 1) / K;
      ijFace(m, {ta.x, y0, ta.y + w0}, {td.x, y0, td.y + w0}, {td.x, y1, td.y + w0}, {ta.x, y1, ta.y + w0}, {0, 0, 1});
      ijFace(m, {ta.x, y0, ta.y + w0}, {td.x, y0, td.y + w0}, {td.x, y0, td.y + w1}, {ta.x, y0, ta.y + w1}, up);
    }
  }
  if (fine) gtamsCollision(b.p, b.tri, b.tn, 0, 22.f);
}
