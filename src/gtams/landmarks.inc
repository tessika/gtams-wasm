// ---- Landmarks: buildings that must look like themselves ----
//
// A generic baked mass is a prism with a procedural window overlay. That is right for the canal
// houses and wrong for the handful of buildings everyone knows. A landmark CLAIMS the baked mass
// whose footprint contains its point (and is at least minArea), and draws its own model on that
// footprint instead; the generic draw, its window overlay and the random shopfronts skip it.
// Collision stays the footprint prism, so nothing about walking or driving changes.
//
// Adding one: a GTAMS_LANDMARKS row (name, a point inside the footprint, minimum area, style) and
// a builder below. Duplicated footprints (the station is baked in both C03 and C06) are claimed
// by every copy; only the first in registry order draws.
//
// Every piece is emitted by the 40 m tile that holds its centre (a wall bay, a roof slice, a
// tower), so a 340 m station streams and culls like everything else.
//
// References: Wikimedia Commons "Royal Palace of Amsterdam" (Van Campen, 1648-65: Bentheimer
// sandstone, rusticated base with seven small arches, two orders of pilasters each over a tall
// window and a small mezzanine window, pediments front and back, octagonal cupola with the cog
// weathervane) and "Amsterdam Centraal" (Cuypers, 1889: dark red brick, sandstone bands, two
// towers with the gilded clock and the wind dial, stepped central gable, slate roofs, the arched
// iron and glass train sheds behind).

// The registry and the claim lookup live in landmarks_registry.inc (global scope, so the
// harness sees the same claims). Below: the builders, members of Kit.

// ---- shared pieces ----
bool lmIn(vec2 p, float x0, float x1, float z0, float z1) const { return p.x >= x0 && p.x < x1 && p.y >= z0 && p.y < z1; }
// A convex polygon clipped to the tile, as an upward-facing cap at height y.
void lmCap(MB &m, const vec2 *src, int n, float y, float x0, float x1, float z0, float z1) {
  vec2 poly[16];
  int pn = std::min(n, 16);
  for (int i = 0; i < pn; i++) poly[i] = src[i];
  auto cut = [&](int axis, float edge, bool keepGreater) {
    vec2 out[16];
    int on = 0;
    for (int i = 0; i < pn; i++) {
      vec2 p = poly[i], q = poly[(i + 1) % pn];
      float pv = axis ? p.y : p.x, qv = axis ? q.y : q.x;
      bool pin = keepGreater ? pv >= edge : pv <= edge, qin = keepGreater ? qv >= edge : qv <= edge;
      if (pin && on < 16) out[on++] = p;
      if (pin != qin && on < 16) out[on++] = p + (q - p) * ((edge - pv) / (qv - pv));
    }
    pn = on;
    for (int i = 0; i < pn; i++) poly[i] = out[i];
  };
  cut(0, x0, true), cut(0, x1, false), cut(1, z0, true), cut(1, z1, false);
  for (int i = 1; i + 1 < pn; i++) {
    vec2 a = poly[0], b = poly[i], c = poly[i + 1];
    if ((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0) std::swap(b, c);  // face up (x east, z south)
    uint32_t k = m.vert({a.x, y, a.y}, {0, 1, 0}, a);
    m.vert({b.x, y, b.y}, {0, 1, 0}, b);
    m.vert({c.x, y, c.y}, {0, 1, 0}, c);
    m.tri(k, k + 1, k + 2);
  }
}
// The flat roof over the whole footprint at y (under the sloped skirts, so no gap shows).
void lmFootCap(MB &m, const GtamsMass &b, float y, float x0, float x1, float z0, float z1) {
  for (int t = 0; t < b.tn; t++) {
    vec2 tri[3] = {b.p[b.tri[t][0]], b.p[b.tri[t][1]], b.p[b.tri[t][2]]};
    lmCap(m, tri, 3, y, x0, x1, z0, z1);
  }
}
// The box's rectangle inset by du along u and dv along v, as a cap at y.
void lmBoxCap(MB &m, const GtamsLmBox &o, float du, float dv, float y, float x0, float x1, float z0, float z1) {
  const float a = std::max(.5f, o.hu - du), c = std::max(.5f, o.hv - dv);
  vec2 r[4] = {o.c - o.u * a - o.v * c, o.c + o.u * a - o.v * c, o.c + o.u * a + o.v * c, o.c - o.u * a + o.v * c};
  lmCap(m, r, 4, y, x0, x1, z0, z1);
}
// A landmark's roof: it rises from the eaves (H) with the distance to the nearest wall, up to HT at D, and
// is flat from there. So it follows any footprint, with its own hips and valleys, and never leaves it.
// (Slabs leaned in from every wall shot past each other on the Nieuwe Kerk's 169 corners, and a cap over
// the bounding box hung out over the square at Centraal.) lmFootCap closes the last metre at the eaves.
void lmRoof(MB &m, const GtamsMass &b, const GtamsLmBox &o, float H, float HT, float D, float x0, float x1, float z0, float z1, bool fine) {
  const float st = fine ? 2.f : 4.f;
  const int nu = (int)ceilf(o.hu * 2 / st), nv = (int)ceilf(o.hv * 2 / st);
  auto at = [&](int i, int j) { return o.c + o.u * (-o.hu + i * st) + o.v * (-o.hv + j * st); };
  std::vector<float> y((nu + 1) * (nv + 1), -1.f);  // -1 not looked at, -2 outside
  auto rise = [&](int i, int j) {
    float &r = y[j * (nu + 1) + i];
    if (r != -1.f) return r;
    const vec2 q = at(i, j);
    if (!gtamsPointIn(q.x, q.y, b.p, b.n)) return r = -2.f;
    float d = D;
    for (int e = 0; e < b.n; e++) {
      float t = 0;
      d = std::min(d, gtamsSegDist(q.x, q.y, b.p[e], b.p[(e + 1) % b.n], t));
    }
    return r = H + .05f + (HT - H) * d / D;
  };
  for (int j = 0; j < nv; j++)
    for (int i = 0; i < nu; i++) {
      const vec2 c = (at(i, j) + at(i + 1, j + 1)) * .5f;
      if (!lmIn(c, x0, x1, z0, z1)) continue;  // each cell belongs to the tile its middle is in
      const float a = rise(i, j), e = rise(i + 1, j), f = rise(i + 1, j + 1), g = rise(i, j + 1);
      if (a < 0 || e < 0 || f < 0 || g < 0) continue;
      const vec2 A = at(i, j), E = at(i + 1, j), F = at(i + 1, j + 1), G = at(i, j + 1);
      const vec3 p0{A.x, a, A.y}, p1{E.x, e, E.y}, p2{F.x, f, F.y}, p3{G.x, g, G.y};
      if (cross(p1 - p0, p2 - p0).y > 0)
        m.quad(p0, p1, p2, p3);
      else
        m.quad(p0, p3, p2, p1);
    }
}
// The box pulled in so that its front side stands on the real wall at `at` (looked for up to 22 m back),
// for a gable or a tower that has to stand on the building. False where there is no wall behind it.
bool lmOnWall(const GtamsMass &b, GtamsLmBox &o, int side, float at, float halfW) {
  const vec2 n = o.v * (float)side;
  for (float back = .5f; back < 22; back += .5f) {
    bool in = true;
    for (float w : {-halfW * .8f, 0.f, halfW * .8f}) {
      const vec2 q = o.c + n * (o.hv - back) + o.u * (at + w);
      in &= gtamsPointIn(q.x, q.y, b.p, b.n);
    }
    if (!in) continue;
    o.c = o.c - n * (back * .5f), o.hv -= back * .5f;
    return true;
  }
  return false;
}
// A frame on the box's side facing `side` (+1 / -1 along v), centred on it: x along the wall
// (right-handed seen from outside), y up, z out. `at` slides it along u.
MB lmSideFrame(const GtamsLmBox &o, int side, float at, float halfW, vec2 *centreOut = nullptr) {
  vec2 nrm = o.v * (float)side, c = o.c + nrm * o.hv + o.u * at;
  vec2 r = gtamsFrontRight(nrm * -1.f);
  if (centreOut) *centreOut = c;
  vec2 org = c - r * halfW;
  return facade({org.x, 0, org.y}, {r.x, 0, r.y}, {nrm.x, 0, nrm.y});
}
// Walks the footprint edges in bays of about bayW, calling bay(frame, x0, x1, L, edgeNormal) for
// each bay whose middle is in this tile. The frame is the edge's: x along it, y up, z outward.
template <class F>
void lmBays(const GtamsMass &b, float bayW, float x0, float x1, float z0, float z1, F &&bay) {
  for (int e = 0; e < b.n; e++) {
    vec2 a = b.p[e], c = b.p[(e + 1) % b.n], d = c - a;
    const float L = len(d);
    if (L < .3f) continue;
    vec2 t = d * (1.f / L), nrm{t.y, -t.x};
    vec2 mid = (a + c) * .5f;
    if (gtamsPointIn(mid.x + nrm.x * .3f, mid.y + nrm.y * .3f, b.p, b.n)) nrm = nrm * -1.f;  // outward
    vec2 r = gtamsFrontRight(nrm * -1.f);
    vec2 org = dot(r, t) > 0 ? a : c;
    MB m = facade({org.x, 0, org.y}, {r.x, 0, r.y}, {nrm.x, 0, nrm.y});
    const int nb = std::max(1, (int)lroundf(L / bayW));
    const float bw = L / nb;
    for (int k = 0; k < nb; k++) {
      vec2 at = org + r * (bw * (k + .5f));
      if (!lmIn(at, x0, x1, z0, z1)) continue;
      bay(m, bw * k, bw * (k + 1), L, nrm, k, nb);
    }
  }
}
// A square pyramid in frame m: base centre c, half width h, apex height top.
void lmPyramid(MB &m, vec3 c, float h, float top) {
  vec3 p[4] = {{c.x - h, c.y, c.z + h}, {c.x + h, c.y, c.z + h}, {c.x + h, c.y, c.z - h}, {c.x - h, c.y, c.z - h}};
  vec3 apex{c.x, top, c.z};
  for (int i = 0; i < 4; i++) {
    vec3 a = p[i], b = p[(i + 1) % 4];
    vec3 n = norm(cross(b - a, apex - a));
    uint32_t k = m.vert(a, n, {0, 0});
    m.vert(b, n, {1, 0});
    m.vert(apex, n, {.5f, 1});
    m.tri(k, k + 1, k + 2);
  }
}
// The sloped skirt of a roof above one bay: from the eave (y0, at the wall) up to (y1, d inward).
void lmSkirt(MB &m, float xa, float xb, float y0, float y1, float d) { m.quad({xa, y0, 0}, {xb, y0, 0}, {xb, y1, -d}, {xa, y1, -d}); }

// ---- Paleis op de Dam ----
void lmPalace(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  const GtamsLmBox o = gtamsLmBoxOf(b);
  const float H = 27.f, HT = 29.6f, D = 4.5f;  // eaves, top of the low lead roof, how far in the roof rises: from the Dam it hides behind the cornice
  GtamsFacadeStyle st;
  st.kind = GFK_CANAL;
  st.wallMat = M_STONE;
  st.wall = 0xb6a07c;   // weathered Bentheimer sandstone
  st.stone = 0xc9b58f;  // the dressing a shade lighter
  st.frame = 0xe9e4d6;
  st.smallPanes = true;
  const unsigned lead = 0x7b8287;  // weathered lead, light grey (it read as a black slab)
  lmBays(b, 3.55f, x0, x1, z0, z1, [&](MB &m, float xa, float xb, float L, vec2 nrm, int k, int nb) {
    const float w = xb - xa, cx = (xa + xb) * .5f;
    const bool front = fabsf(dot(nrm, o.v)) > .8f && L > 20;  // the Dam front and the back
    m.st = S(st.wall, M_STONE, .92f, 0, .35f);
    m.quad({xa, 0, 0}, {xb, 0, 0}, {xb, H, 0}, {xa, H, 0});
    // rusticated base: horizontal joints
    if (fine) {
      m.st = S(0x6d5f49, M_STONE, .95f);
      for (float y = .55f; y < 5.8f; y += .58f) gfRect(m, xa, y, xb, y + .06f, .012f);
    }
    // ground floor: the seven small arches in the middle of the front, small windows elsewhere
    const bool arch = front && abs(k - nb / 2) <= 3;
    if (arch && w > 2.2f) {
      m.st = S(0x17140f, M_PLAIN, .9f);
      gfRect(m, cx - .95f, 0, cx + .95f, 3.4f, .015f);
      vec2 fan[9];
      for (int i = 0; i <= 8; i++) fan[i] = {cx + cosf(PI * i / 8) * .95f, 3.4f + sinf(PI * i / 8) * .95f};
      for (int i = 0; i < 8; i++) gfTri(m, {cx, 3.4f}, fan[i], fan[i + 1], .015f);
      if (fine) {
        m.st = S(st.stone, M_STONE, .85f);
        for (int i = 0; i < 8; i++) gfBand(m, fan[i], fan[i + 1], .32f, {cx, 3.4f}, 0, .05f);
      }
    } else if (w > 1.6f)
      gfWindow(m, cx - .6f, 1.9f, 1.2f, 2.0f, st, fine, k, b.seed + 7);
    // string course over the base
    m.st = S(st.stone, M_STONE, .8f, 0, .3f);
    m.bbox({xa, 5.8f, 0}, {xb, 6.35f, .32f}, 1 | 2 | 16);
    // two orders, each a tall window and a small mezzanine window over it
    if (w > 1.9f)
      for (float y : {7.3f, 16.7f}) {
        gfWindow(m, cx - .78f, y, 1.56f, 3.35f, st, fine, k, b.seed + (unsigned)y);
        gfWindow(m, cx - .62f, y + 4.85f, 1.24f, 1.45f, st, fine, k, b.seed + 31 + (unsigned)y);
      }
    // the band between the orders
    m.st = S(st.stone, M_STONE, .8f, 0, .3f);
    m.bbox({xa, 15.25f, 0}, {xb, 15.85f, .26f}, 1 | 2 | 16);
    // pilasters at the bay's left edge (and the right edge of the last bay)
    if (fine)
      for (float px : {xa, k == nb - 1 ? xb : -1.f}) {
        if (px < 0) continue;
        const float l = std::max(0.f, px - .3f), r = std::min(L, px + .3f);
        m.st = S(st.stone, M_STONE, .85f, 0, .3f);
        m.bbox({l, 6.35f, 0}, {r, 15.25f, .22f}, 16 | 4);
        m.bbox({l, 15.85f, 0}, {r, 24.9f, .22f}, 16 | 4);
        m.bbox({l - .12f, 14.75f, 0}, {r + .12f, 15.25f, .32f}, 16);  // capitals
        m.bbox({l - .12f, 24.4f, 0}, {r + .12f, 24.9f, .32f}, 16);
      }
    // entablature and the main cornice
    gfCornice(m, xa, xb, H, .95f, st, fine, fine);
    // the lead roof rising from the cornice
    m.st = S(lead, M_ROOF, .55f, 0, .2f);  // the long walls only: skirts on the short jogs stuck out as dark wedges
  });
  // flat roof under the skirts, the lead top, and the pediments and cupola on the centre
  {
    MB m = mb();
    m.st = S(lead, M_ROOF, .6f);
    lmFootCap(m, b, H, x0, x1, z0, z1);
    lmRoof(m, b, o, H, HT, D, x0, x1, z0, z1, fine);
  }
  for (int side : {-1, 1}) {
    vec2 c;
    MB m = lmSideFrame(o, side, 0, 13.f, &c);
    if (!lmIn(c, x0, x1, z0, z1)) continue;
    // pediment: a stone triangle over the central bays with its sculpted tympanum a shade darker
    vec2 tri[3] = {{0, H}, {26, H}, {13, H + 6.6f}};
    m.st = S(st.stone, M_STONE, .85f, 0, .3f);
    gfSlab(m, tri, 3, -.9f);
    gfEdge(m, tri[0], tri[2], {13, H + 2}, -.9f, 0);
    gfEdge(m, tri[2], tri[1], {13, H + 2}, -.9f, 0);
    if (fine) {
      vec2 in[3] = {{1.6f, H + .5f}, {24.4f, H + .5f}, {13, H + 5.6f}};
      m.st = S(0x9d8a68, M_STONE, .9f, 0, .5f);
      gfFan(m, in, 3, .04f);
      m.st = S(st.stone, M_STONE, .8f);
      for (int i = 0; i < 3; i++) gfBand(m, in[i], in[(i + 1) % 3], .25f, {13, H + 2}, .04f, .16f);
    }
  }
  if (lmIn(o.c, x0, x1, z0, z1)) {
    MB m = mb();
    const vec3 c{o.c.x, HT, o.c.y};
    // the octagonal drum with its arched openings, the lead dome, the lantern and the cog ship
    m.st = S(0xd8cdb4, M_STONE, .8f, 0, .3f);
    m.cyl(c, c + vec3{0, 7.2f, 0}, 5.4f, 5.2f, 8, false);
    if (fine) {
      m.st = S(0x1d1a16, M_PLAIN, .9f);
      for (int i = 0; i < 8; i++) {
        float a = (i + .5f) * PI / 4;
        vec3 n{cosf(a), 0, sinf(a)};
        vec3 p = c + n * 5.35f + vec3{0, 2.2f, 0}, t{-n.z, 0, n.x};
        m.quad(p - t * .9f, p + t * .9f, p + t * .9f + vec3{0, 3.4f, 0}, p - t * .9f + vec3{0, 3.4f, 0});
      }
    }
    m.st = S(st.stone, M_STONE, .8f);
    m.cyl(c + vec3{0, 7.2f, 0}, c + vec3{0, 7.8f, 0}, 5.9f, 5.9f, 8, true);
    m.st = S(0x4e555b, M_ROOF, .45f, 0, .3f);
    m.ball(c + vec3{0, 7.8f, 0}, {5.3f, 4.6f, 5.3f}, 8, 5);
    m.st = S(0xd8cdb4, M_STONE, .8f);
    m.cyl(c + vec3{0, 11.8f, 0}, c + vec3{0, 14.6f, 0}, 1.5f, 1.4f, 8, true);
    m.st = S(0x4e555b, M_ROOF, .45f);
    m.ball(c + vec3{0, 14.6f, 0}, {1.6f, 1.5f, 1.6f}, 8, 4);
    m.st = S(0xd6a93c, M_METAL, .3f, 0, .9f);  // gilded
    m.cyl(c + vec3{0, 15.8f, 0}, c + vec3{0, 19.4f, 0}, .09f, .05f, 6, false);
    m.ball(c + vec3{0, 17.0f, 0}, {.35f, .35f, .35f}, 6, 4);
    vec3 f{o.v.x, 0, o.v.y};
    const vec3 fa{fabsf(f.x), 0, fabsf(f.z)};
    m.box(c + vec3{0, 19.6f, 0}, vec3{.25f, .32f, .25f} + fa * .7f);  // the cog's hull, broadside to the Dam
    m.box(c + vec3{0, 20.5f, 0}, vec3{.05f, .7f, .05f} + fa * .45f);  // its sail
  }
  if (fine && lmIn({b.cx, b.cz}, x0, x1, z0, z1)) gtamsCollision(b.p, b.tri, b.tn, 0, H);
}

// ---- Amsterdam Centraal ----
void lmCentraal(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  const GtamsLmBox o = gtamsLmBoxOf(b);
  const float H = 17.f, HT = 27.f, D = 10.f;
  GtamsFacadeStyle st;
  st.kind = GFK_CANAL;
  st.wallMat = M_BRICK;
  st.wall = 0x8a3a2c;   // Cuypers' dark red brick
  st.stone = 0xd9cba8;  // sandstone bands and dressings
  st.frame = 0xe6dcc6;
  st.smallPanes = false;
  const unsigned slate = 0x3e434b;
  const int front = dot(o.v, vec2{0, 1}) > 0 ? 1 : -1;  // the city side faces south (+z)
  lmBays(b, 4.2f, x0, x1, z0, z1, [&](MB &m, float xa, float xb, float L, vec2 nrm, int k, int nb) {
    const float w = xb - xa, cx = (xa + xb) * .5f;
    m.st = S(st.wall, M_BRICK, .9f, 0, .2f);
    m.quad({xa, 0, 0}, {xb, 0, 0}, {xb, H, 0}, {xa, H, 0});
    m.st = S(st.stone, M_STONE, .85f, 0, .3f);
    m.bbox({xa, 0, 0}, {xb, 1.1f, .18f}, 1 | 2 | 16 | 4);  // plinth
    if (w > 2.6f) {
      // ground floor: tall round-arched windows with stone arches
      const float aw = 1.05f, ay = 4.6f;
      gfWindow(m, cx - aw, 1.5f, aw * 2, ay - 1.5f, st, fine, k, b.seed + 3, false, false);
      m.st = S(0xffffff, M_WINDOW, .1f);
      vec2 fan[9];
      for (int i = 0; i <= 8; i++) fan[i] = {cx + cosf(PI * i / 8) * aw, ay + sinf(PI * i / 8) * aw};
      for (int i = 0; i < 8; i++) gfTri(m, {cx, ay}, fan[i], fan[i + 1], .02f);
      if (fine) {
        m.st = S(st.stone, M_STONE, .85f);
        for (int i = 0; i < 8; i++) gfBand(m, fan[i], fan[i + 1], .3f, {cx, ay}, 0, .06f);
      }
      gfWindow(m, cx - .8f, 7.3f, 1.6f, 2.9f, st, fine, k, b.seed + 11);
      gfWindow(m, cx - .7f, 12.4f, 1.4f, 2.4f, st, fine, k, b.seed + 19);
    }
    // sandstone bands at the floor lines, and a stone cornice
    m.st = S(st.stone, M_STONE, .85f, 0, .3f);
    m.bbox({xa, 6.3f, 0}, {xb, 6.8f, .14f}, 1 | 2 | 16);
    m.bbox({xa, 11.6f, 0}, {xb, 11.9f, .1f}, 1 | 2 | 16);
    if (fine) m.bbox({xa, 9.2f, 0}, {xb, 9.35f, .05f}, 1 | 2 | 16);  // a thin band through the windows
    gfCornice(m, xa, xb, H, .6f, st, fine);
    // the steep slate roof, with a dormer every other bay along the long sides
    m.st = S(slate, M_ROOF, .6f, 0, .25f);
    if (fine && L > 30 && (k & 1) && w > 2.6f) {
      const float t = 3.4f / D;  // a third of the way up the slope
      const float yb = H + (HT - H) * t, zb = -D * t;
      m.st = S(st.wall, M_BRICK, .9f);
      m.bbox({cx - .9f, yb - .6f, zb - 1.6f}, {cx + .9f, yb + 1.9f, zb + .2f}, 16 | 4);
      gfWindow(m, cx - .5f, yb, 1.0f, 1.4f, st, fine, k, b.seed + 23);
      m.st = S(slate, M_ROOF, .6f);
      gfSlab(m, std::array<vec2, 3>{vec2{cx - 1.05f, yb + 1.9f}, vec2{cx + 1.05f, yb + 1.9f}, vec2{cx, yb + 3.0f}}.data(), 3, -1.6f);
    }
  });
  {
    MB m = mb();
    m.st = S(slate, M_ROOF, .6f);
    lmFootCap(m, b, H, x0, x1, z0, z1);
    lmRoof(m, b, o, H, HT, D, x0, x1, z0, z1, fine);
  }
  // A gable over the front: stepped, brick with stone copings, one big arched window in it.
  auto gable = [&](float at, float halfW, float rise, bool clock) {
    vec2 c;
    GtamsLmBox w = o;
    // toward the middle until there is a wall to stand on: the wings are shorter than the box
    for (int tries = 0; !lmOnWall(b, w, front, at, halfW); at *= .95f)
      if (++tries > 12) return;
    MB m = lmSideFrame(w, front, at, halfW, &c);
    if (!lmIn(c, x0, x1, z0, z1)) return;
    const float W = halfW * 2, steps = 4;
    m.st = S(st.wall, M_BRICK, .9f, 0, .2f);
    for (int s = 0; s < steps; s++) {
      const float inset = W * .5f * s / steps, y0 = H + rise * s / steps, y1 = H + rise * (s + 1) / steps;
      m.bbox({inset, y0, -.9f}, {W - inset, y1, 0}, 4);
      m.st = S(st.stone, M_STONE, .85f);
      m.bbox({inset - .15f, y1 - .25f, -1.f}, {W - inset + .15f, y1, .12f}, 4);
      m.st = S(st.wall, M_BRICK, .9f, 0, .2f);
    }
    const float aw = halfW * .3f, ay = H + rise * .35f;
    m.st = S(0xffffff, M_WINDOW, .1f);
    gfRect(m, halfW - aw, H + .8f, halfW + aw, ay, .02f);
    vec2 fan[9];
    for (int i = 0; i <= 8; i++) fan[i] = {halfW + cosf(PI * i / 8) * aw, ay + sinf(PI * i / 8) * aw};
    for (int i = 0; i < 8; i++) gfTri(m, {halfW, ay}, fan[i], fan[i + 1], .02f);
    if (fine) {
      m.st = S(st.stone, M_STONE, .85f);
      for (int i = 0; i < 8; i++) gfBand(m, fan[i], fan[i + 1], .35f, {halfW, ay}, 0, .08f);
    }
    if (clock) {  // the central gable carries a gilded dial too, as the real one carries the arms of the city
      m.st = S(0xd6a93c, M_METAL, .3f, 0, .9f);
      m.cyl({halfW, H + rise * .78f, 0}, {halfW, H + rise * .78f, .14f}, .9f, .9f, 16, true);
    }
  };
  gable(0, 11.f, 12.f, true);
  gable(-o.hu + 16.f, 8.f, 8.f, false);
  gable(o.hu - 16.f, 8.f, 8.f, false);
  // The main entrance under the central gable: a sandstone portal with three lit arched doors, a steel and
  // glass canopy and the station's name. It cannot be entered; it says "station" from across the square.
  {
    vec2 c;
    const float hw = 10.5f, F = .7f;  // F: how far the portal stands out
    MB m = lmSideFrame(o, front, 0, hw, &c);
    if (lmIn(c, x0, x1, z0, z1)) {
      m.st = S(st.stone, M_STONE, .8f, 0, .3f);
      m.bbox({0, 0, -4.f}, {hw * 2, 6.6f, F}, 4);
      m.bbox({-.3f, 6.6f, -4.f}, {hw * 2 + .3f, 7.f, F + .3f}, 4);
      for (int i = -1; i <= 1; i++) {
        const float cx = hw + i * 6.4f, aw = 2.3f, ay = 3.1f, z = F + .02f;
        vec2 fan[13];
        for (int k = 0; k <= 12; k++) fan[k] = {cx + cosf(PI * k / 12) * aw, ay + sinf(PI * k / 12) * aw};
        m.st = S(0x8a3a2c, M_BRICK, .85f);  // brick reveal round the opening
        for (int k = 0; k < 12; k++) gfBand(m, fan[k], fan[k + 1], .38f, {cx, ay}, F, F + .1f);
        m.st = S(0xffe2a8, M_GLOW, .5f, 0, .34f);  // the lit hall behind the glass
        m.quad({cx - aw, 0, z}, {cx + aw, 0, z}, {cx + aw, ay, z}, {cx - aw, ay, z});
        for (int k = 0; k < 12; k++) gfTri(m, {cx, ay}, fan[k], fan[k + 1], z);
        m.st = S(0x1f3a2e, M_PAINT, .4f);  // green door frames
        for (float x : {-aw, -aw * .5f, 0.f, aw * .5f, aw}) m.bbox({cx + x - .07f, 0, F}, {cx + x + .07f, ay + (fabsf(x) < aw ? sqrtf(aw * aw - x * x) : 0.f), F + .1f}, 4);
        for (float y : {.12f, 2.45f, ay}) m.bbox({cx - aw, y - .07f, F}, {cx + aw, y + .07f, F + .1f}, 4);
      }
      m.st = S(0x2a2f34, M_METAL, .35f, 0, .8f);  // the canopy
      m.bbox({.6f, 5.55f, F}, {hw * 2 - .6f, 5.75f, F + 3.6f});
      for (float x : {1.f, hw * 2 / 3, hw * 4 / 3, hw * 2 - 1.f}) m.cyl({x, 0, F + 3.3f}, {x, 5.55f, F + 3.3f}, .09f, .09f, 8);
      m.st = S(0x14305c, M_PAINT, .4f);
      m.bbox({hw - 6.2f, 7.2f, -.2f}, {hw + 6.2f, 8.9f, F + .1f});
      if (gtamsFasciaStation >= 0 && gtamsFasciaStation < (int)tFascia.size()) {
        decal(m, {hw - 6.f, 7.3f, F + .13f}, {12.f, 0, 0}, {0, 1.5f, 0}, tFascia[gtamsFasciaStation], .25f);
      }
    }
  }
  // The two towers either side of the centre: the west one with the clock, the east one with the wind dial.
  for (int t = -1; t <= 1; t += 2) {
    const float hw = 5.f, at = t * 17.f;
    vec2 c;
    MB m = lmSideFrame(o, front, at, hw, &c);
    vec2 inw = o.v * (float)-front;
    vec2 mid = c + inw * (hw + .5f);
    if (!lmIn(mid, x0, x1, z0, z1)) continue;
    const float zc = -(hw + .5f), top = 34.f;
    m.st = S(st.wall, M_BRICK, .9f, 0, .2f);
    m.bbox({0, 0, zc - hw}, {2 * hw, top, zc + hw}, 4);
    m.st = S(st.stone, M_STONE, .85f, 0, .3f);
    for (float y : {6.3f, 11.6f, 17.f, 24.f})
      m.bbox({-.15f, y, zc - hw - .15f}, {2 * hw + .15f, y + .45f, zc + hw + .15f}, 4);
    m.bbox({-.35f, top - .6f, zc - hw - .35f}, {2 * hw + .35f, top + .3f, zc + hw + .35f});  // the gallery
    if (fine)
      for (float y : {19.f, 26.5f}) gfWindow(m, hw - .55f, y, 1.1f, 3.2f, st, fine, t + 2, b.seed + 41 + (unsigned)y);
    // the dial on the city face: gold rim, pale face, dark hands (the east tower's reads the wind)
    const vec3 dc{hw, 29.6f, .02f};
    m.st = S(0xd6a93c, M_METAL, .3f, 0, .9f);
    m.cyl(dc, dc + vec3{0, 0, .12f}, 1.75f, 1.75f, 20, true);
    m.st = S(t < 0 ? 0x1c2a4a : 0x203a2c, M_PAINT, .5f);
    m.cyl(dc + vec3{0, 0, .12f}, dc + vec3{0, 0, .16f}, 1.5f, 1.5f, 20, true);
    m.st = S(0xd6a93c, M_METAL, .3f, 0, .9f);
    m.bbox(dc + vec3{-.05f, -.1f, .16f}, dc + vec3{.05f, 1.2f, .2f});
    m.bbox(dc + vec3{-.08f, -.06f, .16f}, dc + vec3{.85f, .06f, .2f});
    // the spire: a slate pyramid, a lantern, a pointed cap and a gilded finial
    m.st = S(slate, M_ROOF, .55f, 0, .25f);
    lmPyramid(m, {hw, top + .3f, zc}, hw + .2f, top + 6.5f);
    m.st = S(0xd6a93c, M_METAL, .3f, 0, .9f);
    m.bbox({hw - .8f, top + 5.f, zc - .8f}, {hw + .8f, top + 7.2f, zc + .8f});
    m.st = S(slate, M_ROOF, .55f);
    lmPyramid(m, {hw, top + 7.2f, zc}, 1.f, top + 10.5f);
    m.st = S(0xd6a93c, M_METAL, .3f, 0, .9f);
    m.cyl({hw, top + 10.5f, zc}, {hw, top + 12.8f, zc}, .08f, .04f, 6, false);
  }
  if (fine && lmIn({b.cx, b.cz}, x0, x1, z0, z1)) gtamsCollision(b.p, b.tri, b.tn, 0, H);
}

// ---- the train sheds behind Centraal: two iron and glass barrel vaults over the platforms ----
void lmShed(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  const GtamsLmBox o = gtamsLmBoxOf(b);
  const float spring = 9.f, rise = 15.f, slice = 8.f;
  const int seg = fine ? 14 : 7;
  const int nSlice = std::max(1, (int)(o.hu * 2 / slice));
  // The platforms under it: a concrete floor and the rails along it.
  {
    MB m = mb();
    m.st = S(0x8d8a84, M_PAVER, .9f);
    lmFootCap(m, b, .9f, x0, x1, z0, z1);
  }
  for (int vault = 0; vault < 2; vault++) {
    const float vc = (vault ? .5f : -.5f) * o.hv, half = o.hv * .5f;  // each vault spans half the depth
    for (int s = 0; s < nSlice; s++) {
      const float ua = -o.hu + s * (o.hu * 2 / nSlice), ub = ua + o.hu * 2 / nSlice;
      vec2 mid = o.c + o.u * ((ua + ub) * .5f) + o.v * vc;
      if (!lmIn(mid, x0, x1, z0, z1)) continue;
      MB m = mb();
      auto P = [&](float u, float a) {  // a 0..1 across the vault
        const float ang = PI * a;
        const float v = vc - cosf(ang) * half, y = spring + sinf(ang) * rise;
        vec2 q = o.c + o.u * u + o.v * v;
        return vec3{q.x, y, q.y};
      };
      for (int i = 0; i < seg; i++) {
        const float a0 = (float)i / seg, a1 = (float)(i + 1) / seg;
        // glazing in the middle, metal sheet near the springing, seen from outside and under
        const bool glass = a0 > .18f && a1 < .82f;
        m.st = glass ? S(0x9fb4bf, M_PANE, .15f) : S(0x5d636b, M_CORRUGATE, .5f);
        vec3 p0 = P(ua, a0), p1 = P(ub, a0), p2 = P(ub, a1), p3 = P(ua, a1);
        m.quad(p0, p3, p2, p1);
        m.quad(p0, p1, p2, p3);
      }
      // the iron rib at the start of the slice and the columns under its feet
      if (fine) {
        std::vector<vec3> rib;
        for (int i = 0; i <= seg; i++) rib.push_back(P(ua, (float)i / seg) + vec3{0, .25f, 0});
        m.st = S(0x4a5058, M_METAL, .45f);
        m.tube(rib, .22f, 6);
        for (float a : {0.f, 1.f}) {
          vec3 f = P(ua, a);
          m.cyl({f.x, .9f, f.z}, {f.x, spring, f.z}, .32f, .28f, 8, false);
        }
        // four tracks per vault, in their beds between the platforms
        for (float tv : {-.66f, -.24f, .24f, .66f}) {
          auto lay = [&](float v0, float v1, float y) {
            const vec2 a0 = o.c + o.u * ua + o.v * v0, b0 = o.c + o.u * ub + o.v * v0, a1 = o.c + o.u * ua + o.v * v1, b1 = o.c + o.u * ub + o.v * v1;
            const vec3 A{a0.x, y, a0.y}, B{b0.x, y, b0.y}, C{b1.x, y, b1.y}, D{a1.x, y, a1.y};
            if (cross(B - A, D - A).y > 0) m.quad(A, B, C, D);
            else m.quad(A, D, C, B);
          };
          const float v = vc + half * tv;
          m.st = S(0x4a4640, M_ASPHALT, .95f);
          lay(v - 1.7f, v + 1.7f, .915f);
          m.st = S(0xe6e2d8, M_PLAIN, .7f);  // the white line along each platform
          for (float e : {-2.3f, 2.3f}) lay(v + e - .07f, v + e + .07f, .915f);
          m.st = S(0x8b8783, M_METAL, .35f, 0, .6f);
          for (float g : {-.72f, .72f}) lay(v + g - .045f, v + g + .045f, .96f);
        }
      }
    }
  }
  // AMSTERDAM in red glass on the roof over the bus station, to be read from the IJ
  {
    static const char *const glyph[] = {"010101111101101", "101111111101101", "111100111001111", "111010010010010", "111100110100111", "110101110101101", "110101101101110"};  // A M S T E R D, 3 x 5
    static const int text[] = {0, 1, 2, 3, 4, 5, 6, 0, 1};
    const float s = o.u.x > 0 ? -1.f : 1.f, sv = o.v.y > 0 ? -1.f : 1.f, cell = 4.1f, vc = sv * o.hv * .5f, half = o.hv * .5f;
    auto R = [&](float t, float q) {  // t metres along the word, q 0..1 up the slope facing the water
      const float g = PI * lerp(.13f, .40f, q), v = vc + sv * cosf(g) * (half + .3f);
      const vec2 w = o.c + o.u * (s * t) + o.v * v;
      return vec3{w.x, spring + sinf(g) * (rise + .3f), w.y};
    };
    MB m = mb();
    m.st = S(0xc01418, M_GLOW, .3f, .22f);
    for (int c = 0; c < 9; c++)
      for (int k = 0; k < 15; k++) {
        if (glyph[text[c]][k] != '1') continue;
        const float t0 = (c - 4.5f) * cell * 4 + (k % 3) * cell + cell * .5f, t1 = t0 + cell;
        const float q1 = 1 - (k / 3) / 5.f, q0 = q1 - .2f;
        const vec3 A = R(t0, q0), B = R(t1, q0), C = R(t1, q1), D = R(t0, q1);
        if (!lmIn({(A.x + C.x) * .5f, (A.z + C.z) * .5f}, x0, x1, z0, z1)) continue;
        if (cross(B - A, D - A).y > 0) m.quad(A, B, C, D);
        else m.quad(A, D, C, B);
      }
  }
  // trains at the platforms: two Intercitys and a Sprinter
  static const float train[][4] = {{0, -.24f, -52, 0}, {1, .24f, 18, 0}, {1, -.66f, -88, 1}};  // vault, place across it, front along it, kind
  for (auto &t : train)
    for (int i = 0; i < 4; i++) {
      const float ua = t[2] + 26.4f * i, v = (t[0] > 0 ? .5f : -.5f) * o.hv + o.hv * .5f * t[1];
      if (fabsf(ua) > o.hu || fabsf(ua + 26.4f) > o.hu) continue;
      const vec2 A = o.c + o.u * ua + o.v * v, B = A + o.u * 25.7f;
      if (lmIn((A + B) * .5f, x0, x1, z0, z1)) gtamsRailCar(B, A, (int)t[3], (i == 3 ? 1 : 0) | (i == 0 ? 2 : 0), fine, .76f);
    }
  if (fine && lmIn({b.cx, b.cz}, x0, x1, z0, z1)) gtamsCollision(b.p, b.tri, b.tn, 0, spring + rise);
}

// ---- a Gothic church (Nieuwe Kerk): brick with stone dressings, buttresses between tall pointed
// windows, a steep slate roof and a slender turret on the ridge (the real one never got its tower) ----
void lmChurch(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  const GtamsLmBox o = gtamsLmBoxOf(b);
  const float H = 17.f, D = std::min(o.hv * .85f, 14.f), HT = H + D * 1.15f;  // a steep roof, nearly to a ridge
  const unsigned brick = 0x8f5038, stone = 0xcfc1a0, slate = 0x454a52;
  GtamsFacadeStyle st;
  st.wallMat = M_BRICK;
  st.wall = brick;
  st.stone = stone;
  st.frame = 0x3a3a3c;
  st.smallPanes = true;
  lmBays(b, 5.2f, x0, x1, z0, z1, [&](MB &m, float xa, float xb, float L, vec2 nrm, int k, int nb) {
    const float w = xb - xa, cx = (xa + xb) * .5f;
    m.st = S(brick, M_BRICK, .9f, 0, .2f);
    m.quad({xa, 0, 0}, {xb, 0, 0}, {xb, H, 0}, {xa, H, 0});
    m.st = S(stone, M_STONE, .85f, 0, .3f);
    m.bbox({xa, 0, 0}, {xb, .9f, .2f}, 1 | 2 | 16 | 4);  // plinth
    if (w > 3.f) {
      // a tall lancet window: glass, a pointed head, a stone frame
      const float ww = std::min(2.4f, w * .45f), y0 = 3.f, y1 = 12.5f;
      m.st = S(0xffffff, M_WINDOW, .1f);
      gfRect(m, cx - ww * .5f, y0, cx + ww * .5f, y1, .02f);
      gfTri(m, {cx - ww * .5f, y1}, {cx + ww * .5f, y1}, {cx, y1 + ww * .9f}, .02f);
      if (fine) {
        m.st = S(stone, M_STONE, .85f);
        gfRect(m, cx - .05f, y0, cx + .05f, y1, .04f);  // mullion
        for (float y = y0 + 2.4f; y < y1; y += 2.4f) gfRect(m, cx - ww * .5f, y, cx + ww * .5f, y + .08f, .04f);
      }
    }
    // a stepped buttress at the bay's left edge
    if (fine || (k & 1)) {
      m.st = S(brick, M_BRICK, .9f, 0, .2f);
      m.bbox({xa - .45f, 0, 0}, {xa + .45f, H - 3.f, 1.1f}, 16);
      m.st = S(stone, M_STONE, .85f);
      m.bbox({xa - .5f, H - 3.f, 0}, {xa + .5f, H - 2.6f, 1.2f}, 16);
    }
    m.st = S(stone, M_STONE, .85f);
    m.bbox({xa, H - .5f, 0}, {xb, H, .3f}, 1 | 2 | 16);  // eaves band
    m.st = S(slate, M_ROOF, .6f, 0, .25f);
  });
  {
    MB m = mb();
    m.st = S(slate, M_ROOF, .6f);
    lmFootCap(m, b, H, x0, x1, z0, z1);
    lmRoof(m, b, o, H, HT, D, x0, x1, z0, z1, fine);
  }
  if (lmIn(o.c, x0, x1, z0, z1)) {  // the ridge turret
    MB m = mb();
    const vec3 c{o.c.x, HT, o.c.y};
    m.st = S(0x2f5a4a, M_ROOF, .5f, 0, .3f);  // green copper
    m.cyl(c, c + vec3{0, 4.f, 0}, 1.3f, 1.2f, 8, true);
    m.cyl(c + vec3{0, 4.f, 0}, c + vec3{0, 11.f, 0}, 1.3f, .05f, 8, false);
    m.st = S(0xd6a93c, M_METAL, .3f, 0, .9f);
    m.cyl(c + vec3{0, 11.f, 0}, c + vec3{0, 12.5f, 0}, .06f, .03f, 6, false);
  }
  if (fine && lmIn({b.cx, b.cz}, x0, x1, z0, z1)) gtamsCollision(b.p, b.tri, b.tn, 0, H);
}

// ---- a brick-and-sandstone civic block (Stadsschouwburg, American Hotel) ----
// Bays of tall windows between sandstone bands, a cornice and a slate roof. `face` is the point
// the main front looks at: walls turned towards it get a ground-floor arcade of big arches
// (the Stadsschouwburg's loggia onto Leidseplein). `turret`: a domed corner tower on the corner
// nearest `face` (the American Hotel's Art Nouveau corner).
void lmCivic(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine, unsigned brick, unsigned stone, float H, vec2 face,
             bool arcade, bool turret, bool store = false) {
  const GtamsLmBox o = gtamsLmBoxOf(b);
  const float HT = H + 5.f, D = 6.f;
  const unsigned slate = 0x40454d;
  GtamsFacadeStyle st;
  const Mat wallM = (brick >> 16) > 0xb0 ? M_STONE : M_BRICK;  // a pale wall is sandstone
  st.wallMat = wallM;
  st.wall = brick;
  st.stone = stone;
  st.frame = 0xe9e2d0;
  st.smallPanes = false;
  lmBays(b, 4.f, x0, x1, z0, z1, [&](MB &m, float xa, float xb, float L, vec2 nrm, int k, int nb) {
    const float w = xb - xa, cx = (xa + xb) * .5f;
    vec2 mid{0, 0};  // the bay's world middle, from the frame
    {
      const vec3 q = xform(m.X, {cx, 0, 0});
      mid = {q.x, q.z};
    }
    const bool front = arcade && L > 10 && dot(nrm, norm(face - mid)) > .6f;
    m.st = S(brick, wallM, .9f, 0, .2f);
    m.quad({xa, 0, 0}, {xb, 0, 0}, {xb, H, 0}, {xa, H, 0});
    m.st = S(stone, M_STONE, .85f, 0, .3f);
    m.bbox({xa, 0, 0}, {xb, 1.f, .16f}, 1 | 2 | 16 | 4);
    if (w > 2.6f) {
      if (front) {  // the arcade: a deep dark arch through the ground floor
        const float aw = std::min(1.5f, w * .38f), ay = 4.6f;
        m.st = S(0x16130f, M_PLAIN, .9f);
        gfRect(m, cx - aw, 0, cx + aw, ay, .02f);
        vec2 fan[9];
        for (int i = 0; i <= 8; i++) fan[i] = {cx + cosf(PI * i / 8) * aw, ay + sinf(PI * i / 8) * aw};
        for (int i = 0; i < 8; i++) gfTri(m, {cx, ay}, fan[i], fan[i + 1], .02f);
        m.st = S(stone, M_STONE, .85f);
        for (int i = 0; i < 8; i++) gfBand(m, fan[i], fan[i + 1], .35f, {cx, ay}, 0, .08f);
      } else if (store) {  // a department store: a tall display window in every bay, a dark awning rail over it
        m.st = S(0xffffff, M_SHOPWIN, .1f);
        m.quadUV({cx - 1.45f, .7f, .03f}, {cx + 1.45f, .7f, .03f}, {cx + 1.45f, 4.6f, .03f}, {cx - 1.45f, 4.6f, .03f}, {k * 3.f, 0, k * 3.f + 2.9f, 3.9f});
        m.st = S(0x2a2420, M_METAL, .5f, 0, .5f);
        for (float x : {-1.5f, 1.42f}) m.bbox({cx + x, .7f, 0}, {cx + x + .08f, 4.7f, .1f}, 16 | 1 | 2);
        m.bbox({cx - 1.5f, 4.6f, 0}, {cx + 1.5f, 4.85f, .3f}, 16 | 4 | 8 | 1 | 2);
      } else
        gfWindow(m, cx - .8f, 1.6f, 1.6f, 2.6f, st, fine, k, b.seed + 3);
      for (float y = 7.2f; y + 2.6f < H - 1.2f; y += 4.2f) gfWindow(m, cx - .75f, y, 1.5f, 2.8f, st, fine, k, b.seed + (unsigned)y);
    }
    m.st = S(stone, M_STONE, .85f, 0, .3f);
    for (float y = 6.2f; y < H - 1.f; y += 4.2f) m.bbox({xa, y, 0}, {xb, y + .35f, .12f}, 1 | 2 | 16);
    gfCornice(m, xa, xb, H, .7f, st, fine, fine);
    m.st = S(slate, M_ROOF, .6f, 0, .25f);
  });
  {
    MB m = mb();
    m.st = S(slate, M_ROOF, .6f);
    lmFootCap(m, b, H, x0, x1, z0, z1);
    lmRoof(m, b, o, H, HT, D, x0, x1, z0, z1, fine);
  }
  if (turret) {  // the corner of the footprint nearest `face`, a round tower with a dome
    vec2 cc = b.p[0];
    for (int k = 1; k < b.n; k++)
      if (len(b.p[k] - face) < len(cc - face)) cc = b.p[k];
    const vec2 in = norm(o.c - cc) * 3.2f, c2 = cc + in;
    if (lmIn(c2, x0, x1, z0, z1)) {
      MB m = mb();
      const vec3 c{c2.x, 0, c2.y};
      m.st = S(brick, M_BRICK, .9f, 0, .2f);
      m.cyl(c, c + vec3{0, H + 3.f, 0}, 3.4f, 3.4f, 16, false);
      m.st = S(stone, M_STONE, .85f);
      for (float y : {6.2f, 10.4f, H})
        m.cyl(c + vec3{0, y, 0}, c + vec3{0, y + .4f, 0}, 3.55f, 3.55f, 16, true);
      m.st = S(0x3f6b5a, M_ROOF, .45f, 0, .3f);  // green copper
      m.ball(c + vec3{0, H + 3.f, 0}, {3.5f, 4.2f, 3.5f}, 12, 6);
      m.st = S(0xd6a93c, M_METAL, .3f, 0, .9f);
      m.cyl(c + vec3{0, H + 7.f, 0}, c + vec3{0, H + 9.f, 0}, .08f, .04f, 6, false);
    }
  }
  if (fine && lmIn({b.cx, b.cz}, x0, x1, z0, z1)) gtamsCollision(b.p, b.tri, b.tn, 0, H);
}

// ---- Beurs van Berlage ----
// The exchange on the Damrak (H.P. Berlage, 1903): long red-brick halls with sandstone corner blocks and small groups
// of narrow windows, stepped parapets, the square clock tower on the Damrak corner of the Beursplein front with its
// open belfry arches, five round arches at the entrance under a sandstone relief and one big gridded window, and the
// lower tower with a red pyramid roof at the other corner.
void lmBeurs(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  const GtamsLmBox o = gtamsLmBoxOf(b);
  const unsigned brick = 0x96452f, stone = 0xd8c7a2, slate = 0x4a4e55, tile = 0x9c4a34;
  const float H = 16.f, HT = 23.f, D = 11.f;
  GtamsFacadeStyle st;
  st.wallMat = M_BRICK;
  st.wall = brick;
  st.stone = stone;
  st.frame = 0x3c4a3a;  // dark green iron frames
  st.smallPanes = true;
  const Finish wallF = S(brick, M_BRICK, .9f, 0, .2f), stoneF = S(stone, M_STONE, .85f, 0, .3f);
  // a round-arched opening: the dark or lit hole, its brick-and-stone arch and the sandstone imposts
  auto arch = [&](MB &m, float cx, float y, float aw, float ay, float z, const Finish &in, float ring) {
    const int N = fine ? 12 : 8;
    std::vector<vec2> fan(N + 1);
    for (int i = 0; i <= N; i++) fan[i] = {cx + cosf(PI * i / N) * aw, ay + sinf(PI * i / N) * aw};
    m.st = in;
    gfRect(m, cx - aw, y, cx + aw, ay, z);
    for (int i = 0; i < N; i++) gfTri(m, {cx, ay}, fan[i], fan[i + 1], z);
    m.st = stoneF;
    if (fine)
      for (int i = 0; i < N; i++) gfBand(m, {cx + cosf(PI * i / N) * (aw + ring), ay + sinf(PI * i / N) * (aw + ring)},
                                         {cx + cosf(PI * (i + 1) / N) * (aw + ring), ay + sinf(PI * (i + 1) / N) * (aw + ring)}, ring, {cx, ay}, z - .02f, z + .12f);
    for (float s : {-1.f, 1.f}) m.bbox({cx + s * (aw + ring * .5f) - ring * .6f, ay - .5f, z - .02f}, {cx + s * (aw + ring * .5f) + ring * .6f, ay, z + .16f}, 16);
  };
  const Finish dark = S(0x15120f, M_PLAIN, .9f), lit = S(0xffe0a6, M_GLOW, .5f, 0, .3f);
  const vec2 SW{-341.9f, -211.3f}, SE{-313.f, -189.f};  // the ends of the Beursplein front: Damrak corner, Beursstraat corner
  const float W = len(SE - SW);
  const vec2 r = (SE - SW) * (1.f / W), out{-r.y, r.x};

  lmBays(b, 4.2f, x0, x1, z0, z1, [&](MB &m, float xa, float xb, float L, vec2 nrm, int k, int) {
    const float w = xb - xa, cx = (xa + xb) * .5f;
    m.st = wallF;
    m.quad({xa, 0, 0}, {xb, 0, 0}, {xb, H, 0}, {xa, H, 0});
    m.st = stoneF;
    m.bbox({xa, 0, 0}, {xb, .9f, .14f}, 1 | 2 | 16 | 4);
    m.bbox({xa, H - .35f, 0}, {xb, H, .16f}, 1 | 2 | 16 | 4);
    if (dot(nrm, out) > .95f && L > 10.f && xform(m.X, {cx, 0, 0}).x < -312.f) return;  // the Beursplein front has its own composition
    if (w < 2.2f) return;
    // ground floor: a low segmental window pair; first floor: three narrow lights; top: a pair under the parapet
    for (float s : {-.95f, .95f}) gfWindow(m, cx + s - .6f, 1.7f, 1.2f, 2.3f, st, fine, k, b.seed + 3);
    for (float s : {-1.1f, 0.f, 1.1f}) gfWindow(m, cx + s - .38f, 6.3f, .76f, 3.4f, st, fine, k, b.seed + 7);
    for (float s : {-.7f, .7f}) gfWindow(m, cx + s - .35f, 11.8f, .7f, 1.7f, st, fine, k, b.seed + 11);
    m.st = stoneF;
    m.bbox({xa, 5.2f, 0}, {xb, 5.45f, .08f}, 1 | 2 | 16);
    if (fine)
      for (float y : {5.45f, 9.9f, 13.7f}) m.bbox({xa + .05f, y, 0}, {xa + .5f, y + .5f, .07f}, 1 | 2 | 16);  // corner blocks
    if (L > 6.f && k == 0) {  // a stepped parapet over every section between the piers
      const float c = L * .5f, h = std::min(L * .3f, 2.4f);
      m.st = wallF;
      m.bbox({c - h - .8f, H, -.6f}, {c + h + .8f, H + 1.1f, 0}, 4);
      m.bbox({c - h * .55f, H + 1.1f, -.6f}, {c + h * .55f, H + 2.2f, 0}, 4);
      m.st = stoneF;
      m.bbox({c - h - .9f, H + 1.1f, -.7f}, {c + h + .9f, H + 1.3f, .1f});
      m.bbox({c - h * .55f - .1f, H + 2.2f, -.7f}, {c + h * .55f + .1f, H + 2.4f, .1f});
    }
  });
  {
    MB m = mb();
    m.st = S(slate, M_ROOF, .6f);
    lmFootCap(m, b, H, x0, x1, z0, z1);
    lmRoof(m, b, o, H, HT, D, x0, x1, z0, z1, fine);
  }
  if (fine && lmIn({b.cx, b.cz}, x0, x1, z0, z1)) gtamsCollision(b.p, b.tri, b.tn, 0, H);
  if (!lmIn((SW + SE) * .5f, x0, x1, z0, z1)) return;
  // ---- the Beursplein front ---- x from the Damrak corner, z out of the wall
  MB m = facade({SW.x, 0, SW.y}, {r.x, 0, r.y}, {out.x, 0, out.y});
  const float T = 8.6f;  // the clock tower's side
  {                      // the clock tower
    const float top = 38.f, z1t = .5f, z0t = z1t - T;
    m.st = wallF;
    m.bbox({-.5f, 0, z0t}, {T - .5f, top, z1t}, 4);
    m.st = stoneF;
    m.bbox({-.6f, 0, z0t - .1f}, {T - .4f, 1.1f, z1t + .1f}, 4);
    m.bbox({-.65f, 21.f, z0t - .15f}, {T - .35f, 21.35f, z1t + .15f});
    m.bbox({-.75f, top - .3f, z0t - .25f}, {T - .25f, top + .25f, z1t + .25f});
    for (float x : {-.6f, T - 1.5f})  // sandstone corner blocks up the edges, and the crown's corner piers
      for (float z : {z0t - .1f, z1t - 1.f}) {
        for (float y = 5.f; y < top - 2 && fine; y += 4.6f) m.bbox({x, y, z}, {x + 1.1f, y + .7f, z + 1.1f}, 4 | 8);
        m.bbox({x, top + .25f, z}, {x + 1.1f, top + 1.7f, z + 1.1f}, 4);
      }
    m.st = S(tile, M_ROOF, .7f);
    lmPyramid(m, {T * .5f - .5f, top + .25f, z1t - T * .5f}, T * .5f - .7f, top + 3.4f);
    // its four faces, each in its own frame: slit windows, the dial, the belfry arches above it
    const vec2 c2 = SW + r * (T * .5f - .5f) + out * (z1t - T * .5f);
    for (int f = 0; f < 4; f++) {
      const vec2 n = f == 0 ? out : f == 1 ? r : f == 2 ? out * -1.f : r * -1.f, rr = gtamsFrontRight(n * -1.f);
      const vec2 q = c2 + n * (T * .5f) - rr * (T * .5f);
      MB t = facade({q.x, 0, q.y}, {rr.x, 0, rr.y}, {n.x, 0, n.y});
      const float c = T * .5f;
      if (f == 0 || f == 3) {
        for (float y : {3.f, 8.5f, 13.5f}) gfWindow(t, c - .35f, y, .7f, 2.4f, st, fine, f, b.seed + (unsigned)y);
      } else
        gfWindow(t, c - .35f, 18.f, .7f, 2.2f, st, fine, f, b.seed + 5);
      arch(t, c, 28.6f, 1.55f, 33.6f, .03f, dark, .4f);  // the belfry
      t.st = wallF;
      t.bbox({c - .16f, 28.6f, 0}, {c + .16f, 35.f, .1f}, 16 | 4);
      t.st = stoneF;
      t.bbox({c - 2.1f, 28.2f, 0}, {c + 2.1f, 28.6f, .25f}, 16);
      const vec3 dc{c, 25.f, .02f};  // the dial: gold rim, blue ring, red heart, gold hands
      t.st = S(0xd6a93c, M_METAL, .3f, 0, .9f);
      t.cyl(dc, dc + vec3{0, 0, .1f}, 2.05f, 2.05f, 24, true);
      t.st = S(0x1f3f86, M_PAINT, .5f);
      t.cyl(dc + vec3{0, 0, .1f}, dc + vec3{0, 0, .14f}, 1.88f, 1.88f, 24, true);
      t.st = S(0xb0342a, M_PAINT, .5f);
      t.cyl(dc + vec3{0, 0, .14f}, dc + vec3{0, 0, .17f}, 1.05f, 1.05f, 20, true);
      t.st = S(0xe6c050, M_METAL, .3f, 0, .9f);
      if (fine)
        for (int h = 0; h < 12; h++) {
          const vec3 p = dc + vec3{cosf(TAU * h / 12) * 1.48f, sinf(TAU * h / 12) * 1.48f, .14f};
          t.bbox(p - vec3{.09f, .16f, 0}, p + vec3{.09f, .16f, .04f}, 16);
        }
      t.bbox(dc + vec3{-.06f, -.2f, .17f}, dc + vec3{.06f, 1.55f, .21f}, 16);
      t.bbox(dc + vec3{-.2f, -.07f, .17f}, dc + vec3{1.05f, .07f, .21f}, 16);
    }
  }
  // the middle: a taller stepped gable wall over the entrance
  const float a = T + .4f, z = W - 7.2f, c = (a + z) * .5f, G = H + 4.f;
  m.st = wallF;
  m.bbox({a, 0, -1.2f}, {z, G, .35f}, 4);
  m.bbox({c - 5.f, G, -1.2f}, {c + 5.f, G + 1.6f, .35f}, 4);
  m.bbox({c - 2.6f, G + 1.6f, -1.2f}, {c + 2.6f, G + 3.f, .35f}, 4);
  m.st = stoneF;
  m.bbox({a - .1f, G, -1.3f}, {c - 5.f, G + .25f, .5f});
  m.bbox({c + 5.f, G, -1.3f}, {z + .1f, G + .25f, .5f});
  m.bbox({c - 5.1f, G + 1.6f, -1.3f}, {c - 2.6f, G + 1.85f, .5f});
  m.bbox({c + 2.6f, G + 1.6f, -1.3f}, {c + 5.1f, G + 1.85f, .5f});
  m.bbox({c - 2.7f, G + 3.f, -1.3f}, {c + 2.7f, G + 3.3f, .5f});
  for (float x : {a, z - .8f})
    for (float y = 5.2f; y < G - 1 && fine; y += 4.4f) m.bbox({x, y, .3f}, {x + .8f, y + .7f, .45f}, 16 | 1 | 2);
  for (int i = -2; i <= 2; i++) {  // the entrance arcade: the middle three lit
    const float cx = c + i * 3.8f;
    arch(m, cx, 0, 1.35f, 3.3f, .37f, i > -2 && i < 2 ? lit : dark, .38f);
    if (i > -2 && i < 2) {  // doors
      m.st = S(0x2f3f31, M_PAINT, .45f);
      for (float s : {-1.3f, -.04f, 1.22f}) m.bbox({cx + s, 0, .37f}, {cx + s + .08f, 3.3f, .45f}, 16 | 1 | 2);
      for (float y : {.0f, 2.4f, 3.22f}) m.bbox({cx - 1.3f, y, .37f}, {cx + 1.3f, y + .1f, .45f}, 16 | 4);
    }
  }
  m.st = stoneF;  // the relief frieze
  m.bbox({c - 7.f, 5.5f, .3f}, {c + 7.f, 7.5f, .5f}, 16 | 4 | 8);
  if (fine) {
    m.st = S(0xbfae8a, M_STONE, .9f);
    for (int i = 0; i < 18; i++) {  // figures in low relief, standing and leaning
      const float x = c - 6.6f + i * .76f, h = 1.25f + .3f * ((i * 7) % 3) * .5f, l = ((i * 5) % 3 - 1) * .12f;
      m.bbox({x + l, 5.6f, .5f}, {x + l + .34f, 5.6f + h * .78f, .6f}, 16 | 1 | 2 | 4);
      m.bbox({x + l + .07f, 5.6f + h * .8f, .5f}, {x + l + .27f, 5.6f + h, .6f}, 16 | 1 | 2 | 4);
    }
  }
  // the great window: a grid of iron lights
  m.st = S(0xffffff, M_WINDOW, .1f);
  m.quadUV({c - 4.6f, 8.6f, .38f}, {c + 4.6f, 8.6f, .38f}, {c + 4.6f, 15.8f, .38f}, {c - 4.6f, 15.8f, .38f}, {400.f, .9f, 409.2f, 2.7f});
  m.st = stoneF;
  m.bbox({c - 5.f, 8.2f, .35f}, {c + 5.f, 8.6f, .55f}, 16 | 4);
  m.bbox({c - 5.f, 15.8f, .35f}, {c + 5.f, 16.3f, .55f}, 16 | 4 | 8);
  for (int i = 0; i <= 6; i++) {
    const float x = c - 4.6f + i * 9.2f / 6, h = i % 2 ? .07f : .16f;
    m.st = i % 2 ? S(st.frame, M_PAINT, .5f) : stoneF;
    m.bbox({x - h, 8.6f, .38f}, {x + h, 15.8f, .48f}, 16 | 1 | 2);
  }
  m.st = S(st.frame, M_PAINT, .5f);
  for (int i = 1; i < 5; i++) m.bbox({c - 4.6f, 8.6f + i * 1.44f - .05f, .38f}, {c + 4.6f, 8.6f + i * 1.44f + .05f, .45f}, 16 | 4);
  for (float x : {a + 1.4f, z - 2.2f})
    for (float y : {9.f, 13.f}) gfWindow(m, x, y, .8f, 2.4f, st, fine, 3, b.seed + (unsigned)y);
  {  // the lower tower at the Beursstraat corner
    const float t0 = W - 7.f, top = 22.f;
    m.st = wallF;
    m.bbox({t0, 0, -7.f}, {W + .3f, top, .5f}, 4);
    m.st = stoneF;
    m.bbox({t0 - .1f, 0, -7.1f}, {W + .4f, 1.1f, .6f}, 4);
    m.bbox({t0 - .2f, top - .25f, -7.2f}, {W + .5f, top + .2f, .7f});
    m.st = S(tile, M_ROOF, .7f);
    lmPyramid(m, {t0 + 3.65f, top + .2f, -3.25f}, 3.9f, top + 6.f);
    MB t = facade({SW.x + r.x * t0 + out.x * .5f, 0, SW.y + r.y * t0 + out.y * .5f}, {r.x, 0, r.y}, {out.x, 0, out.y});
    arch(t, 3.65f, 1.2f, 1.2f, 3.2f, .03f, dark, .35f);
    for (float y : {7.f, 11.5f})
      for (float s : {-1.2f, 0.f, 1.2f}) gfWindow(t, 3.65f + s - .4f, y, .8f, 2.7f, st, fine, 5, b.seed + (unsigned)y);
    for (float s : {-1.5f, 0.f, 1.5f}) arch(t, 3.65f + s, 16.8f, .5f, 19.f, .03f, dark, .2f);
  }
}

// ---- Hirsch building (Leidseplein 25) ----
// The former Hirsch & Cie department store (1912) with the Apple Store: pale sandstone, round-arched shop windows under a
// balustrade, three floors of windows with iron balconies between tall pilasters, a heavy cornice, and the round corner on
// the square. The store has the corner entrance and the windows next to it on both streets, each a lit room behind glass.
void lmAppleLogo(MB &m, float cx, float cy, float s, float z) {
  const int N = 40;
  vec2 p[N];
  for (int i = 0; i < N; i++) {
    const float a = TAU * i / N, dx = cosf(a), dy = sinf(a);
    float r = .5f + .03f * fabsf(dx) - .09f * expf(-16.f * (a - PI * .5f) * (a - PI * .5f)) - .05f * expf(-25.f * (a - PI * 1.5f) * (a - PI * 1.5f));
    const float bx = .66f, by = .1f, br = .25f, t = bx * dx + by * dy, d2 = bx * bx + by * by - t * t;  // the bite
    if (t > 0 && d2 < br * br) r = std::min(r, t - sqrtf(br * br - d2));
    p[i] = {cx + dx * r * s, cy + dy * r * s};
  }
  for (int i = 0; i < N; i++) gfTri(m, {cx, cy}, p[i], p[(i + 1) % N], z);
  const vec2 a{cx, cy + .5f * s}, b{cx + .2f * s, cy + .76f * s};
  gfTri(m, a, {cx + .17f * s, cy + .54f * s}, b, z);
  gfTri(m, a, b, {cx + .02f * s, cy + .67f * s}, z);
}
void lmHirsch(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  const unsigned stone = 0xc6b99f, pale = 0xd6cab2, iron = 0x26282a;
  const float H = 19.8f, G = 6.4f;  // the cornice, the top of the shop floor
  const vec2 corner{-1212.4f, 1013.85f};
  GtamsFacadeStyle st;
  st.wallMat = M_STONE;
  st.wall = stone;
  st.stone = pale;
  st.frame = 0xe8e4da;
  st.smallPanes = false;
  const Finish wallF = S(stone, M_STONE, .9f, 0, .2f), stoneF = S(pale, M_STONE, .85f, 0, .3f), ironF = S(iron, M_METAL, .5f);
  // The shop-floor wall from xa to xb with an arched opening: 0 a shop window, 1 an Apple window, 2 the Apple entrance.
  auto shop = [&](MB &m, float xa, float xb, float aw, float ay, int kind, int k) {
    const int N = fine ? 12 : 6;
    const float cx = (xa + xb) * .5f, top = ay + aw;
    std::vector<vec2> arc(N + 1);
    for (int i = 0; i <= N; i++) arc[i] = {cx + cosf(PI * i / N) * aw, ay + sinf(PI * i / N) * aw};
    m.st = wallF;
    gfRect(m, xa, 0, cx - aw, G, 0);
    gfRect(m, cx + aw, 0, xb, G, 0);
    for (int i = 0; i < N; i++) {
      gfTri(m, arc[i], arc[i + 1], {arc[i].x, G}, 0);
      gfTri(m, arc[i + 1], {arc[i + 1].x, G}, {arc[i].x, G}, 0);
    }
    if (fine) {
      m.st = stoneF;
      for (int i = 0; i < N; i++) gfBand(m, arc[i], arc[i + 1], .16f, {cx, ay}, -.5f, .08f);
      for (float s : {-1.f, 1.f}) m.bbox({cx + s * (aw - .08f) - .08f, 0, -.5f}, {cx + s * (aw - .08f) + .08f, ay, .08f});
      m.bbox({cx - .22f, top - .1f, 0}, {cx + .22f, top + .5f, .2f}, 16);  // keystone
    }
    if (!kind) {
      m.st = S(0xffffff, M_SHOPWIN, .1f);
      m.quadUV({cx - aw, .5f, -.3f}, {cx + aw, .5f, -.3f}, {cx + aw, ay, -.3f}, {cx - aw, ay, -.3f}, {k * 4.f, 0, k * 4.f + aw * 2, 3.9f});
      m.st = S(0x2a2f33, M_PLAIN, .25f);
      for (int i = 0; i < N; i++) gfTri(m, {cx, ay}, arc[i], arc[i + 1], -.3f);
      m.st = wallF;
      m.bbox({cx - aw, 0, -.4f}, {cx + aw, .5f, 0}, 16 | 4);
    } else if (!fine) {
      m.st = S(0xc9c6bd, M_GLOW, .6f, .06f);
      gfRect(m, cx - aw, 0, cx + aw, ay, -.3f);
      for (int i = 0; i < N; i++) gfTri(m, {cx, ay}, arc[i], arc[i + 1], -.3f);
    } else {  // the store: a white room with light lines, oak tables and trees
      const float B = kind == 2 ? -6.f : -4.f, X0 = cx - aw - .3f, X1 = cx + aw + .3f;
      m.st = S(0xa9a69e, M_PLAIN, .85f, .02f);
      m.bbox({X0, 0, B - .1f}, {X1, top + .2f, B});
      m.bbox({X0 - .1f, 0, B}, {X0, top + .2f, -.05f});
      m.bbox({X1, 0, B}, {X1 + .1f, top + .2f, -.05f});
      m.bbox({X0, top + .1f, B}, {X1, top + .2f, -.05f});
      m.st = S(0x9a958b, M_STONE, .6f, .02f);
      m.bbox({X0, 0, B}, {X1, .05f, 0});
      m.st = S(0xffffff, M_GLOW, .4f, .25f);
      for (float z = B + .7f; z < -.6f; z += 1.2f) m.bbox({X0 + .2f, top - .02f, z}, {X1 - .2f, top + .06f, z + .14f});
      static const unsigned pic[] = {0x2f6fd0, 0xe07a34, 0x7a4fc0, 0x2f9a78};
      m.st = S(pic[k & 3], M_GLOW, .5f, .03f);  // the picture wall
      gfRect(m, cx - aw * .62f, 1.5f, cx + aw * .62f, 3.3f, B + .03f);
      for (float z = -1.7f; z > B + .8f; z -= 2.2f) {
        const float tw = aw * .62f, tx = kind == 2 && z > -2.f ? 99.f : cx;  // clear floor inside the doors
        if (tx > 98.f) continue;
        m.st = S(0xb98a55, M_WOOD, .5f, .05f);
        m.bbox({tx - tw, .82f, z - .4f}, {tx + tw, .92f, z + .4f});
        for (float s : {-1.f, 1.f}) m.bbox({tx + s * (tw - .12f) - .06f, .05f, z - .32f}, {tx + s * (tw - .12f) + .06f, .82f, z + .32f});
        for (int i = 0; i < 5; i++) {
          const float x = tx - tw + .25f + i * (tw * 2 - .5f) / 4;
          m.st = S(i & 1 ? 0x17181a : 0xc9ccd0, M_METAL, .3f);
          m.bbox({x - .13f, .92f, z - .1f}, {x + .13f, i & 1 ? .95f : 1.12f, z - .07f});
        }
      }
      if (kind == 1 && (k & 1)) {  // a tree in a round planter
        const vec3 q{cx + aw * .7f, 0, -1.f};
        m.st = S(0xe4e1da, M_STONE, .7f);
        m.cyl(q, q + vec3{0, .5f, 0}, .34f, .34f, 12, true);
        m.st = S(0x5c4630, M_WOOD, .9f);
        m.cyl(q, q + vec3{0, 2.3f, 0}, .05f, .04f, 6, false);
        m.st = S(0x4f8a3c, M_PLAIN, .9f, .04f);
        m.ball(q + vec3{0, 2.7f, 0}, {.62f, .75f, .62f}, 8, 6);
      }
      m.st = S(0x3a342e, M_METAL, .45f);  // slim bronze frames
      for (float s : {-1.f, 1.f}) m.bbox({cx + s * aw * .5f - .03f, 0, -.42f}, {cx + s * aw * .5f + .03f, ay + aw * .84f, -.36f});
      m.bbox({cx - aw, kind == 2 ? 2.75f : ay, -.42f}, {cx + aw, (kind == 2 ? 2.75f : ay) + .07f, -.36f});
      if (kind == 2) {  // the glass doors, standing open
        for (float s : {-1.f, 1.f}) {
          const float x = cx + s * aw * .5f;
          m.bbox({x - .03f, .05f, -1.5f}, {x + .03f, .12f, -.4f});
          m.bbox({x - .03f, 2.6f, -1.5f}, {x + .03f, 2.67f, -.4f});
          m.bbox({x - .03f, .05f, -1.5f}, {x + .03f, 2.67f, -1.44f});
        }
      }
      m.st = S(0xffffff, M_GLOW, .3f, .12f);
      lmAppleLogo(m, cx, kind == 2 ? ay + .75f : 2.9f, kind == 2 ? 1.25f : .7f, -.33f);
    }
  };
  // The three upper floors of one bay: n windows side by side, iron balconies on every floor.
  auto floors = [&](MB &m, float cx, float ww, int n, int k) {
    for (int f = 0; f < 3; f++) {
      const float y = 7.7f + f * 3.95f, wh = f == 2 ? 2.4f : 2.8f, hw = n * ww * .5f + (n - 1) * .12f;
      for (int i = 0; i < n; i++) gfWindow(m, cx - hw + i * (ww + .24f), y, ww, wh, st, fine, k + i, b.seed + f * 7);
      m.st = ironF;
      m.bbox({cx - hw - .25f, y - .12f, 0}, {cx + hw + .25f, y - .04f, .5f});
      m.bbox({cx - hw - .25f, y + .82f, .44f}, {cx + hw + .25f, y + .88f, .5f});
      if (fine)
        for (float x = cx - hw - .22f; x < cx + hw + .25f; x += .2f) m.bbox({x - .012f, y - .04f, .46f}, {x + .012f, y + .82f, .485f}, 16 | 1 | 2);
    }
  };
  auto bands = [&](MB &m, float xa, float xb) {  // the balustrade over the shops, the cornice, the parapet
    m.st = stoneF;
    m.bbox({xa, G - .1f, 0}, {xb, G + .3f, .55f}, 16 | 1 | 2 | 4 | 8);
    m.bbox({xa, G + .95f, .35f}, {xb, G + 1.1f, .55f});
    if (fine)
      for (float x = xa + .15f; x < xb; x += .32f) m.bbox({x - .06f, G + .3f, .39f}, {x + .06f, G + .95f, .51f}, 16 | 1 | 2 | 32);
    gfCornice(m, xa, xb, H, .95f, st, fine, fine);
    m.st = wallF;
    m.bbox({xa, H, -.5f}, {xb, H + 1.5f, 0});
    m.st = stoneF;
    m.bbox({xa, H + 1.5f, -.6f}, {xb, H + 1.7f, .1f});
  };
  int seq = 0;
  lmBays(b, 9.f, x0, x1, z0, z1, [&](MB &m, float xa, float xb, float, vec2 nrm, int k, int) {
    const float w = xb - xa, cx = (xa + xb) * .5f;
    const vec3 q = xform(m.X, {cx, 0, 0});
    const vec2 d = vec2{q.x, q.z} - corner;
    if (fabsf(d.x) < 3.1f && d.y < 3.f) return;  // the corner bay stands in front of these
    const bool front = nrm.y < -.4f;             // the two street sides
    seq = (int)(fabsf(d.x) / 5.f);
    m.st = wallF;
    if (front && w > 3.6f) {
      gfRect(m, xa, G, xb, H, 0);
      shop(m, xa, xb, std::min(1.75f, w * .42f), 3.5f, len(d) < 32.f ? 1 : 0, seq);
    } else
      gfRect(m, xa, 0, xb, H, 0);
    if (w > 3.6f) floors(m, cx, 1.1f, 2, seq + k);
    else if (w > 1.f && front) {  // a pilaster with its base and capital
      m.st = stoneF;
      m.bbox({cx - w * .32f, G + 1.1f, 0}, {cx + w * .32f, H - 1.3f, .16f}, 16 | 1 | 2);
      m.bbox({cx - w * .42f, H - 1.3f, 0}, {cx + w * .42f, H - .7f, .3f}, 16 | 1 | 2 | 8);
      m.bbox({xa, 0, 0}, {xb, .9f, .1f}, 16 | 1 | 2 | 4);
    }
    bands(m, xa, xb);
  });
  {
    MB m = mb();
    m.st = S(0x55595c, M_ROOF, .7f);
    lmFootCap(m, b, H + .2f, x0, x1, z0, z1);
  }
  if (fine && lmIn({b.cx, b.cz}, x0, x1, z0, z1)) gtamsCollision(b.p, b.tri, b.tn, 0, H);
  if (!lmIn(corner + vec2{0, 1}, x0, x1, z0, z1)) return;
  // ---- the corner on the square ----
  const vec2 r = gtamsFrontRight({0, 1});
  const float W = 6.8f;
  const vec2 o = corner - r * (W * .5f);
  MB m = facade({o.x, 0, o.y}, {r.x, 0, r.y}, {0, 0, -1});
  shop(m, 0, W, 2.35f, 3.3f, 2, 0);
  m.st = wallF;
  gfRect(m, 0, G, W, H, 0);
  for (float x : {0.f, W - .1f}) m.bbox({x, 0, -1.4f}, {x + .1f, H + 1.5f, 0});
  for (float s : {0.f, 1.f}) {  // the round of the corner either side of the bay (its footprint edges are too short for lmBays)
    const float a = s ? W : -.8f, c2 = s ? W + .8f : -1.7f;
    m.bbox({a, 0, -3.f}, {a + .8f, H + 1.5f, -.75f});
    m.bbox({c2, 0, -3.5f}, {c2 + .9f, H + 1.5f, -1.3f});
  }
  floors(m, W * .5f, 1.15f, 3, 40);
  bands(m, -.1f, W + .1f);
  m.st = stoneF;
  for (float x : {.1f, W - .9f}) {
    m.bbox({x, G + 1.1f, 0}, {x + .8f, H - 1.3f, .2f}, 16 | 1 | 2);
    m.bbox({x - .08f, H - 1.3f, 0}, {x + .88f, H - .7f, .34f}, 16 | 1 | 2 | 8);
  }
  // the round attic with its low dome
  const vec3 c{corner.x, H, corner.y + 4.6f};
  m = mb();
  m.st = wallF;
  m.cyl(c, c + vec3{0, 4.f, 0}, 4.f, 4.f, 24, true);
  m.st = stoneF;
  m.cyl(c + vec3{0, 3.6f, 0}, c + vec3{0, 4.1f, 0}, 4.35f, 4.35f, 24, true);
  m.st = S(0x5d6a66, M_ROOF, .5f, 0, .25f);
  m.ball(c + vec3{0, 4.1f, 0}, {3.8f, 1.7f, 3.8f}, 16, 6);
}

// ---- Concertgebouw (Museumplein 9) ----
// A.L. van Gendt's concert hall (1883-86): red brick striped with natural stone, a wide temple front on Museumplein.
// The front: two corner pavilions under steep mansards with iron cresting, a central six-column portico standing on
// an arched loggia wall; its entablature carries the name, above it a big pediment and on its ridge the golden lyre.
// The hall itself stands behind the front block with its round end (the curved back); along Museumplein a glass wing.
// Heights and metres after Wikimedia Commons photographs of the front; the OSM footprint is the one claimed.
void lmConcertgebouw(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  const unsigned BRICK = 0x7d4a3c, BRED = 0x8f5642, STONE = 0xc9c2b2, SLATE = 0x47505a;
  const float HC = 15.6f, HP = 18.5f, H2 = 21.3f, H3 = 23.9f, HPED = 23.5f;  // eaves, entablature top, mansards, pavilions, pediment apex
  const Finish wall = S(BRICK, M_BRICK, .9f), red = S(BRED, M_BRICK, .85f), stone = S(STONE, M_STONE, .8f),
               slate = S(SLATE, M_ROOF, .55f), white = S(0xe8e2d4, M_STONE, .7f),
               glass = S(0x2a343c, M_PLAIN, .15f), gold = S(0xd8a83c, M_METAL, .35f, .12f), iron = S(0x2a2c2e, M_METAL, .5f);
  // the front: A at the south end of the Museumplein front, B north of it (seen from the square), outward to the east
  const vec2 A{-1430.0f, 1793.8f}, B{-1409.2f, 1842.3f};
  const float W = len(B - A);
  const vec2 t = (B - A) * (1.f / W), out{t.y, -t.x};
  auto at = [&](float s, float d) { return A + t * s + out * d; };
  MB m = facade({A.x, 0, A.y}, {t.x, 0, t.y}, {out.x, 0, out.y});
  const float PC = (18.0f + 35.2f) * .5f, PW = 35.2f - 18.0f;  // the portico: centre, width
  auto level = [&](float a, float e) {  // one flat wall face from x=a to e: plinth, string courses, stone stripes
    m.st = wall;
    gfRect(m, a, 0, e, HC, 0);
    m.st = stone;
    for (float y : {0.f, 4.6f, 8.9f, 13.2f}) gfRect(m, a, y, e, y + (y ? .28f : .9f), .1f);
    if (!fine) return;
    m.st = stone;  // the band of stone the photos show under each floor's windows
    for (float y : {4.9f, 9.2f, 13.5f}) gfRect(m, a + .4f, y, e - .4f, y + .22f, .09f);
  };
  auto window = [&](float x, float w, float y0, float y1) {  // a tall window: glass, its stone frame and sill, mullions
    m.st = glass;
    gfRect(m, x - w * .5f, y0, x + w * .5f, y1, .04f);
    m.st = stone;
    gfRect(m, x - w * .5f - .3f, y0 - .45f, x + w * .5f + .3f, y0, .14f);
    gfRect(m, x - w * .5f - .26f, y0, x - w * .5f + .02f, y1 + .26f, .1f), gfRect(m, x + w * .5f - .02f, y0, x + w * .5f + .26f, y1 + .26f, .1f);
    gfRect(m, x - w * .5f - .34f, y1, x + w * .5f + .34f, y1 + .3f, .16f);
    if (!fine) return;
    m.st = S(0x14161a, M_PLAIN, .5f);  // the mullions and the transom
    gfRect(m, x - .05f, y0, x + .05f, y1, .07f);
    gfRect(m, x - w * .5f, y1 - (y1 - y0) * .33f, x + w * .5f, y1 - (y1 - y0) * .33f + .07f, .07f);
  };
  // ---- the front block: wall at z=0, everything on it stands proud (x along the front, z out to the square)
  level(0, W);
  for (float e : {0.f, W}) {  // pavilions: stone quoins on the ends
    m.st = stone;
    for (float y : {1.2f, 5.5f, 9.8f, 14.1f}) gfRect(m, e - .5f, y, e + .5f, y + 1.4f, .16f);
  }
  // windows: the pavilions one by one; along the Museumplein front between them, bays of windows
  auto bay = [&](float a, float e) {  // two storeys of windows: the tall ones over the short
    const float n = std::max(1.f, floorf((e - a) / 5.6f)), w = (e - a) / n;
    for (int i = 0; i < n; i++) {
      const float x = a + w * (i + .5f), ww = std::min(2.3f, w - 1.9f);
      window(x, ww, 5.9f, 8.3f);
      window(x, ww, 10.4f, 13.9f);
    }
  };
  bay(8.0f, 18.0f);
  bay(35.2f, 45.0f);
  bay(45.0f, W);
  // ---- the portico: six columns on a plinth, its own wall behind them at z=4.0
  m.st = stone;
  gfRect(m, PC - PW * .5f - .6f, 0, PC + PW * .5f + .6f, 1.0f, 4.3f);  // its stylobate, standing proud
  m.st = wall;
  gfRect(m, PC - PW * .5f + .8f, 1.0f, PC + PW * .5f - .8f, 10.3f, 4.0f);
  for (float dx : {-7.4f, -3.7f, 0.f, 3.7f, 7.4f}) window(PC + dx, 1.9f, 4.9f, 7.6f);
  for (float dx : {-5.5f, -1.85f, 1.85f, 5.5f}) window(PC + dx, 2.0f, 8.6f, 9.9f);
  for (float s : {-1.f, 1.f}) {  // the wall that carries it: pilasters at the ends
    m.st = stone;
    gfRect(m, PC + s * (PW * .5f - .35f) - .7f, 1.0f, PC + s * (PW * .5f - .35f) + .7f, 8.2f, 4.0f);
  }
  static const float colx[6] = {-8.2f, -6.0f, -2.0f, 2.0f, 6.0f, 8.2f};
  for (float dx : colx) {
    const float cx = PC + dx;
    m.st = white;  // the columns: stone, a touch lighter than the wall behind
    m.cyl({cx, 1.0f, 4.35f}, {cx, 7.9f, 4.35f}, .62f, .72f, fine ? 18 : 8);
    gfRect(m, cx - .8f, 7.9f, cx + .8f, 8.45f, 4.35f);
    gfRect(m, cx - .95f, 0, cx + .95f, 1.0f, 4.45f);
    if (fine) {  // capitals and bases read even at a distance: rings round them
      m.st = stone;
      for (float y : {1.25f, 7.7f}) m.cyl({cx, y, 4.35f}, {cx, y + .25f, 4.35f}, .8f, .8f, fine ? 18 : 8);
    }
  }
  for (int i = 0; i < 5; i++) {  // the round arches between the columns, dark behind them
    const float x = (colx[i] + colx[i + 1]) * .5f + PC, hw = (colx[i + 1] - colx[i]) * .5f - .45f;
    if (hw < .5f) continue;
    const int N = fine ? 8 : 5;
    for (int k = 0; k < N; k++) {
      const float a0 = PI * k / N, a1 = PI * (k + 1) / N;
      gfBand(m, {x + cosf(a0) * (hw + .35f), 7.9f + sinf(a0) * (hw + .35f)}, {x + cosf(a1) * (hw + .35f), 7.9f + sinf(a1) * (hw + .35f)}, .35f, {x, 4.f}, 0, 4.2f);
    }
    m.st = glass;
    gfRect(m, x - hw, 4.6f, x + hw, 7.9f, 3.2f);
    for (int k = 0; k < N; k++) {
      const float a0 = PI * k / N, a1 = PI * (k + 1) / N;
      gfTri(m, {x, 7.9f}, {x + cosf(a0) * hw, 7.9f + sinf(a0) * hw}, {x + cosf(a1) * hw, 7.9f + sinf(a1) * hw}, 3.2f);
    }
    m.st = stone;  // the arch stones, proud of the wall
    for (int k = 0; k < N; k++) {
      const float a0 = PI * k / N, a1 = PI * (k + 1) / N;
      gfBand(m, {x + cosf(a0) * (hw + .35f), 7.9f + sinf(a0) * (hw + .35f)}, {x + cosf(a1) * (hw + .35f), 7.9f + sinf(a1) * (hw + .35f)}, .35f, {x, 4.f}, 0, 4.25f);
    }
  }
  // the doors: three round-headed openings below, their fanlights lit after dark
  for (float dx : {-2.6f, 0.f, 2.6f}) {
    const float cx = PC + dx, hw = 1.25f, ys = 4.6f;
    m.st = S(0x2a1d14, M_PLAIN, .5f);
    gfRect(m, cx - hw, 0, cx + hw, ys, 3.98f);
    const int N = fine ? 10 : 6;
    for (int k = 0; k < N; k++) {
      const float a0 = PI * k / N, a1 = PI * (k + 1) / N;
      gfTri(m, {cx, ys}, {cx + cosf(a0) * hw, ys + sinf(a0) * hw}, {cx + cosf(a1) * hw, ys + sinf(a1) * hw}, 3.98f);
    }
    m.st = stone;  // their surrounds, like the windows
    for (int k = 0; k < N; k++) {
      const float a0 = PI * k / N, a1 = PI * (k + 1) / N;
      gfBand(m, {cx + cosf(a0) * (hw + .25f), ys + sinf(a0) * (hw + .25f)}, {cx + cosf(a1) * (hw + .25f), ys + sinf(a1) * (hw + .25f)}, .25f, {cx, ys}, 0, 4.15f);
    }
    for (float sg : {-1.f, 1.f}) gfRect(m, cx + sg * (hw + .12f) - .12f, 0, cx + sg * (hw + .12f) + .12f, ys, 4.15f);
    if (fine) {  // the fanlight and the leaves
      m.st = S(0xffe8b0, M_GLOW, .4f, .25f);
      const int M = fine ? 6 : 3;
      for (int k = 0; k < M; k++) {
        const float a0 = PI * (.25f + k * .1f), a1 = PI * (.35f + k * .1f);
        gfTri(m, {cx, ys - .1f}, {cx + cosf(a0) * hw * .8f, ys - .1f + sinf(a0) * hw * .8f}, {cx + cosf(a1) * hw * .8f, ys - .1f + sinf(a1) * hw * .8f}, 4.02f);
      }
      m.st = S(0x3a2a1e, M_PLAIN, .5f);
      gfRect(m, cx - .05f, 0, cx + .05f, ys + hw * .6f, 4.05f);
    }
  }
  // the canopy over them: a dark slab on two slim posts, its edge lit
  m.st = iron;
  gfRect(m, PC - 3.6f, 4.35f, PC + 3.6f, 4.55f, 5.9f);
  for (float s : {-3.4f, 3.4f}) m.cyl({PC + s, 1.0f, 5.75f}, {PC + s, 4.35f, 5.75f}, .09f, .09f, 8);
  m.st = S(0xffe8b0, M_GLOW, .4f, .35f);
  gfRect(m, PC - 3.6f, 4.28f, PC + 3.6f, 4.35f, 5.9f);
  // the banners hanging between the columns (the hall is always full: red banners for the show)
  if (fine) {
    for (float dx : {-6.1f, -2.05f, 2.05f, 6.1f}) {
      m.st = S(0xc8202c, M_SIGN, .85f);
      const float x0 = PC + dx - 1.15f, x1 = PC + dx + 1.15f;
      // a is the bottom-left: quadUV's normal is cross(b - a, c - a), and starting at the top made it face
      // -z, into the building, so the banners never drew (facades.inc: +z is the street) (2026-12-31).
      m.quadUV({x0, 4.9f, 4.2f}, {x1, 4.9f, 4.2f}, {x1, 13.0f, 4.2f}, {x0, 13.0f, 4.2f}, tConcertgebouw[2]);
    }
  }
  // ---- the entablature above the columns: architrave, the name in letters, the cornice
  m.st = stone;
  gfRect(m, PC - PW * .5f - .9f, 8.2f, PC + PW * .5f + .9f, 10.3f, 4.6f);
  m.st = white;
  gfRect(m, PC - PW * .5f - 1.1f, 12.6f, PC + PW * .5f + 1.1f, HP, 5.0f);
  gfRect(m, PC - PW * .5f - .7f, HP - .55f, PC + PW * .5f + .7f, HP, 4.85f);
  // The name on the strip of the entablature the cornice in front of it (z = 5.0, from y = 12.6 up) leaves
  // visible: 10.4 to 12.55. The texture is cut to that same proportion, or the letters stretch and slice.
  m.st = S(0xffffff, M_SIGN, .95f);
  // The ranges go over crossed (u1 v0 u0 v1): taken straight from the atlas the name came out upside down
  // and then mirrored, and this is the combination that stands it upright on a bottom-left-first quad.
  const vec4 tn = tConcertgebouw[0];
  m.quadUV({PC - PW * .5f + 1.2f, 10.4f, 4.75f}, {PC + PW * .5f - 1.2f, 10.4f, 4.75f},
           {PC + PW * .5f - 1.2f, 12.55f, 4.75f}, {PC - PW * .5f + 1.2f, 12.55f, 4.75f}, vec4{tn.z, tn.y, tn.x, tn.w});
  // ---- the pediment on the top of it: its cornice follows the two slopes, the field is recessed
  {
    const float a = PC - PW * .5f - 1.0f, e = PC + PW * .5f + 1.0f;
    m.st = stone;
    for (float s : {0.f, 1.f}) {
      const float x = s ? e : a;
      const vec2 p{PC, HP}, q{x, HP}, r{x, HP + (HPED - HP) * (s ? (e - PC) : (PC - a)) / (e - PC) * (s ? 1.f : 1.f)};
      gfBand(m, s ? q : r, s ? r : q, .5f, {PC, HP}, 0, 4.7f);
    }
    m.st = white;  // the sloping top: from each eave to the apex
    const vec2 l{a, HP}, r2{e, HP}, tp{PC, HPED};
    gfBand(m, l, tp, .5f, {PC, HP + 1.f}, 0, 4.6f);
    gfBand(m, r2, tp, .5f, {PC, HP + 1.f}, 0, 4.6f);
    m.st = S(STONE, M_STONE, .85f);  // the recessed field inside the cornice
    const float k = .86f;
    gfTri(m, {PC + (l.x - PC) * k, HP + (tp.y - HP) * k}, {PC + (r2.x - PC) * k, HP + (tp.y - HP) * k}, {PC, HPED - .5f}, 4.2f);
    // the relief in it: a group of figures (kept simple: shapes and shadows, no faces at this scale)
    if (fine) {
      Rng rr(4);
      m.st = S(0xded6c4, M_STONE, .8f);
      for (int i = 0; i < 9; i++) {
        const float x = PC + (i - 4) * 1.15f, h = rr.r(1.1f, 2.1f);
        gfRect(m, x - .32f, HP + 1.2f, x + .32f, HP + 1.2f + h, 4.35f);
        m.st = S(0xd2c9b6, M_STONE, .8f);
        gfRect(m, x - .42f, HP + 1.2f + h, x + .42f, HP + 1.55f + h * .7f, 4.35f);
        m.st = S(0xded6c4, M_STONE, .8f);
      }
    }
  }
  // ---- the golden lyre on its front: a crown of leaves and seven strings
  {
    const vec2 lp{PC, HPED + .6f};
    m.st = gold;
    m.cyl({lp.x, HPED + .2f, 4.5f}, {lp.x, HPED + 1.1f, 4.5f}, .16f, .2f, 10);
    for (float s : {-1.f, 1.f}) {  // the two arms, curling in
      const int N = 6;
      vec2 prev{lp.x + s * .75f, HPED + 1.0f};
      for (int i = 1; i <= N; i++) {
        const float a = PI * .5f + s * i * .32f, R = .78f - i * .05f;
        const vec2 q{lp.x + s * .75f - s * R + cosf(a) * R, HPED + 1.0f + sinf(a) * .9f + i * .28f};
        gfBand(m, prev, q, .14f, {lp.x, HPED + 1.f}, 0, 4.62f);
        prev = q;
      }
    }
    gfRect(m, lp.x - .85f, HPED + 1.0f, lp.x + .85f, HPED + 1.3f, 4.62f);
    m.st = S(0xf0d488, M_METAL, .3f, .25f);  // the strings
    for (int i = 0; i < 7; i++) gfRect(m, lp.x - .6f + i * .2f, HPED + 1.3f, lp.x - .54f + i * .2f, HPED + 3.1f - fabsf(i - 3) * .22f, 4.6f);
    // the little crown of leaves on top
    for (int i = 0; i < 5; i++) {
      const float a = PI * (.2f + .15f * i);
      m.cyl({lp.x + cosf(a) * .5f, HPED + 3.1f, 4.55f}, {lp.x + cosf(a) * .85f, HPED + 3.7f, 4.55f}, .12f, .03f, 6);
    }
  }
  // ---- the pavilions at each end of the front block: mansards with dormers and iron cresting
  auto pavilion = [&](float a, float e) {
    const float c = (a + e) * .5f;
    m.st = wall;
    gfRect(m, a, HC, e, H2 - 1.6f, .35f);
    m.st = stone;  // the dormers, one in the middle of each face
    gfRect(m, c - 1.3f, HC + .5f, c + 1.3f, H2 - 2.6f, .5f);
    m.st = glass;
    gfRect(m, c - 1.0f, HC + .8f, c + 1.0f, H2 - 2.9f, .56f);
    m.st = stone;
    gfTri(m, {c - 1.5f, H2 - 2.6f}, {c + 1.5f, H2 - 2.6f}, {c, H2 - .8f}, .5f);
    m.st = slate;  // the mansard: steep, flat on top
    gfRect(m, a - .4f, H2 - 1.6f, e + .4f, H2, .95f);
    if (fine) {  // the iron cresting round it, and little obelisks at the corners
      m.st = iron;
      for (float x = a - .2f; x < e + .2f; x += 1.3f) gfRect(m, x - .05f, H2, x + .05f, H2 + .9f, .95f);
      for (float x : {a - .2f, e + .2f}) m.cyl({x, H2, .95f}, {x, H2 + 1.6f, .95f}, .28f, .05f, 6);
      for (float x = a - .2f; x < e + .2f; x += 1.3f) gfRect(m, x - .5f, H2 + .8f, x + .5f, H2 + .88f, .95f);
    }
    m.st = stone;  // the cornice under the mansard
    gfRect(m, a - .5f, HC - .4f, e + .5f, HC, 1.05f);
  };
  pavilion(0, 8.0f);
  pavilion(45.0f, W);
  // ---- the hall behind: its roof rises from the block's eaves to a long ridge, the round end at the back
  {
    const vec2 c{at(26.5f, -31.f)};  // centre of the hall's footprint
    const GtamsLmBox o = gtamsLmBoxOf(b);
    // The hall's roof and ridge spire are placed in world metres, so they need the identity frame:
    // writing them through the facade frame `m` transformed them a second time and dropped the roof
    // over Damrak, baked into every far kit of this block (the P1 floating sheet, 2027-01-02).
    MB r = mb();
    r.st = slate;
    lmRoof(r, b, o, 16.8f, 26.0f, 17.f, x0, x1, z0, z1, fine);
    if (!fine || !lmIn(c, x0, x1, z0, z1)) return;
    r.st = gold;  // the lyre's promise: a ball and spire on the ridge, over the hall
    r.cyl({c.x, 25.4f, c.y}, {c.x, 26.6f, c.y}, .18f, .18f, 8);
    r.ball({c.x, 26.8f, c.y}, {.42f, .5f, .42f}, 10, 7);
  }
  // the collision is still the footprint prism (the kit emits it); here only the front wall's own collision
  if (fine && lmIn({b.cx, b.cz}, x0, x1, z0, z1)) gtamsCollision(b.p, b.tri, b.tn, 0, HC);
}

// ---- Westerkerk (Prinsengracht 263, at the Westermarkt) ----
// H. de Keyser's parish church (1620-21): brown brick bays divided by white pilasters, tall many-paned windows in
// white surrounds, a central bay under a curved pediment, slate roofs with dormers, and at the east end the tower:
// a square shaft with the clock, an octagonal belfry, the bulbous top and the imperial crown (photographs of 2015).
// The frame faces the Prinsengracht: s runs WEST from the east end, +z is toward the water.
void lmWesterkerk(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  const unsigned BRICK = 0x7a4636, TRIM = 0xe8dfca, SLATE = 0x4a5058;
  const float H = 19.f, R = 25.5f;  // the body's eaves and ridge
  const Finish wall = S(BRICK, M_BRICK, .9f), trim = S(TRIM, M_STONE, .85f), slate = S(SLATE, M_ROOF, .6f, 0, .25f),
               glass = S(0x9fb6c2, M_WINDOW, .15f), dark = S(0x14161a, M_PLAIN, .5f),
               gold = S(0xd6a93c, M_METAL, .3f, 0, .9f), blue = S(0x2e4a62, M_ROOF, .5f, 0, .2f),
               red = S(0xa83232, M_PLAIN, .6f);
  GtamsFacadeStyle st;
  st.wallMat = M_BRICK, st.wall = BRICK, st.stone = TRIM;
  // The front stands on the footprint's south edge, the sidewalk and quay side (the OSM way 99205257 spans
  // z -180 to -226). Planted anywhere else, the footprint's own collision became an invisible wall in front
  // of the kerk (user, 2026-12-31). The body then fills the whole footprint: 46 m deep.
  const vec2 A{-1089.0f, -180.0f};
  const vec2 t{-1.f, 0.f}, out{t.y, -t.x};
  if (!lmIn({b.cx, b.cz}, x0, x1, z0, z1)) return;
  MB m = facade({A.x, 0, A.y}, {t.x, 0, t.y}, {out.x, 0, out.y});
  // The body fills the footprint's whole length: a strip east of it was collision without walls, an invisible
  // block beside the tower (user, 2026-12-31). TS starts a little west of the footprint's east edge so the
  // east wall covers it exactly. The tower stands proud of the facade at this end instead.
  const float TS = -0.3f, WL = 53.f, BW = (WL - TS) / 7;
  // ---- the body: wall, pilasters, two storeys of windows, string course and cornice
  m.st = wall;
  gfRect(m, TS, 0, WL, H, 0);
  for (int i = 0; i <= 7; i++) {
    const float s = TS + i * BW;
    m.st = trim;
    m.bbox({s - .4f, 0, 0}, {s + .4f, H - .6f, .24f}, 1 | 2 | 8 | 4);
    if (i == 7) break;
    const float c = s + BW * .5f;
    lmArch(m, c, 6.2f, 1.55f, 13.6f, .03f, glass, trim, .3f, fine, TRIM, 6, 4);  // the tall window of the upper storey
    lmArch(m, c, 1.f, 1.2f, 4.4f, .03f, glass, trim, .26f, fine, TRIM, 4, 2);    // and the lower one
  }
  m.st = trim;
  gfRect(m, TS, 5.5f, WL, 5.9f, .1f);
  gfCornice(m, TS, WL, H, .5f, st, fine);
  // ---- the central bay: it stands a little proud, with the big window and a curved pediment over it
  const float C0 = TS + 2.8f * BW, C1 = TS + 4.2f * BW, CC = (C0 + C1) * .5f;
  m.st = wall;
  gfRect(m, C0, 0, C1, H, .5f);  // proud of the wall by half a metre: it must not stand on the sidewalk
  m.st = trim;
  for (float s : {C0, C1}) m.bbox({s - .5f, 0, 0}, {s + .5f, H, .76f}, 1 | 2 | 8 | 4);
  lmArch(m, CC, 6.5f, 2.3f, 15.f, .53f, glass, trim, .34f, fine, TRIM, 8, 5);
  m.bbox({C0 - .3f, H, 0}, {C1 + .3f, H + 2.2f, .76f}, 4);  // the attic band under the pediment
  for (int i = 0; i < 8; i++) {  // the segmental pediment: a band of arcs over the attic
    const float a0 = PI * (.12f + .76f * i / 8), a1 = PI * (.12f + .76f * (i + 1) / 8);
    const vec2 p0{CC + cosf(a0) * (C1 - C0) * .62f, H + 2.2f + sinf(a0) * 2.6f}, p1{CC + cosf(a1) * (C1 - C0) * .62f, H + 2.2f + sinf(a1) * 2.6f};
    m.st = trim;
    gfBand(m, p0, p1, .5f, {CC, H + 2.2f}, 0.4f, 0.8f);
  }
  for (float s : {C0 - .9f, C1 + .9f})  // the two volutes at its feet
    for (int i = 0; i < 4; i++) {
      const float a0 = PI * .5f * i / 4, a1 = PI * .5f * (i + 1) / 4;
      const vec2 q0{s + (s < CC ? -1.f : 1.f) * cosf(a0) * .8f, H + 2.2f - sinf(a0) * .8f}, q1{s + (s < CC ? -1.f : 1.f) * cosf(a1) * .8f, H + 2.2f - sinf(a1) * .8f};
      m.st = trim;
      gfBand(m, q0, q1, .34f, {s, H + 2.2f}, 0.4f, 0.8f);
    }
  // ---- the roofs: two slopes to a ridge along the length, a gable at the west end, dormers on the south slope
  m.st = slate;
  m.quad({TS, H, 0}, {WL, H, 0}, {WL, R, -23}, {TS, R, -23});
  m.quad({TS, R, -23}, {WL, R, -23}, {WL, H, -46}, {TS, H, -46});
  m.st = wall;
  m.quad({WL, H, 0}, {WL, H, -46}, {WL, R, -23}, {WL, R, -23});  // the west gable end, facing west
  m.quad({WL, 0, 0}, {WL, 0, -46}, {WL, H, -46}, {WL, H, 0});    // the wall under it
  m.quad({TS, 0, -46}, {TS, 0, 0}, {TS, H, 0}, {TS, H, -46});    // the east wall beside the tower
  m.quad({TS, 0, -46}, {WL, 0, -46}, {WL, H, -46}, {TS, H, -46});  // the back wall, facing north
  m.st = trim;  // the west end is dressed, not a blank 46 m of brick: pilaster strips and one tall window
  for (float z : {-8.f, -23.f, -38.f}) m.bbox({WL - .02f, 0, z - .5f}, {WL + .18f, H - .6f, z + .5f}, 1 | 4 | 8);
  m.st = dark;
  m.quad({WL + .02f, 5.5f, -20.f}, {WL + .02f, 5.5f, -26.f}, {WL + .02f, 15.f, -26.f}, {WL + .02f, 15.f, -20.f});
  m.st = trim;
  for (float y : {5.2f, 15.f}) m.bbox({WL, y - .25f, -26.4f}, {WL + .2f, y + .25f, -19.6f}, 1 | 4 | 8);
  const vec3 wc{WL + .06f, H + 2.6f, -23.f};
  m.cyl(wc, wc + vec3{.12f, 0, 0}, 1.5f, 1.5f, fine ? 20 : 10, true);  // its round window
  m.st = dark;
  m.cyl(wc + vec3{.12f, 0, 0}, wc + vec3{.15f, 0, 0}, 1.2f, 1.2f, fine ? 20 : 10, true);
  if (fine)
    for (float s : {16.f, 24.f, 32.f, 40.f}) {
      m.st = wall;
      m.bbox({s - .9f, H + 1.2f, -7.4f}, {s + .9f, H + 3.4f, -5.2f}, 1 | 2);
      m.st = slate;
      m.quad({s - 1.1f, H + 3.4f, -5.f}, {s + 1.1f, H + 3.4f, -5.f}, {s, H + 4.6f, -5.f}, {s, H + 4.6f, -5.f});
      m.st = dark;
      gfRect(m, s - .45f, H + 1.6f, s + .45f, H + 3.f, -5.16f);
    }
  // ---- the tower at the east end: shaft, clock, belfry, cupola and crown
  const float sc = 6.5f, zc = -5.4f, TH = 40.f;  // the shaft at the east end, standing proud of the facade
  m.st = wall;
  m.quad({.5f, 0, .6f}, {12.5f, 0, .6f}, {12.5f, TH, .6f}, {.5f, TH, .6f});
  m.quad({12.5f, 0, -11.4f}, {.5f, 0, -11.4f}, {.5f, TH, -11.4f}, {12.5f, TH, -11.4f});
  m.quad({.5f, 0, -11.4f}, {.5f, 0, .6f}, {.5f, TH, .6f}, {.5f, TH, -11.4f});
  m.quad({12.5f, 0, .6f}, {12.5f, 0, -11.4f}, {12.5f, TH, -11.4f}, {12.5f, TH, .6f});
  m.st = trim;
  for (float s : {.5f, 12.5f})
    for (float z : {.6f, -11.4f}) m.bbox({s - .45f, 0, z - .45f}, {s + .45f, TH, z + .45f}, 8 | 4);
  for (float y : {12.6f, 25.6f}) m.bbox({.1f, y, .2f}, {12.9f, y + .5f, -11.8f}, 8 | 4);  // the string courses
  for (float y : {19.f, 27.f})  // the louvre openings, two on each visible face
    for (float s : {3.5f, 9.5f}) {
      m.st = dark;
      gfRect(m, s - .8f, y, s + .8f, y + 4.4f, .66f);
      m.st = trim;
      gfRect(m, s - 1.1f, y + 4.4f, s + 1.1f, y + 4.8f, .7f);
    }
  for (float s : {-.44f, 13.44f}) {  // and on the east and west faces
    m.st = dark;
    m.quad({s, 19, -2.f}, {s, 19, -10.f}, {s, 23.4f, -10.f}, {s, 23.4f, -2.f});
    m.quad({s, 27, -2.f}, {s, 27, -10.f}, {s, 31.4f, -10.f}, {s, 31.4f, -2.f});
  }
  m.st = trim;  // the clock: a white ring, a red face, two hands
  m.cyl(vec3{sc, 32.5f, .7f}, vec3{sc, 32.5f, 1.1f}, 2.6f, 2.6f, fine ? 24 : 12, true);
  m.st = red;
  m.cyl(vec3{sc, 32.5f, 1.12f}, vec3{sc, 32.5f, 1.18f}, 2.2f, 2.2f, fine ? 24 : 12, true);
  m.st = trim;
  gfRect(m, sc - .1f, 32.5f, sc + .1f, 34.5f, 1.2f);
  gfRect(m, sc, 32.4f, sc + 1.5f, 32.6f, 1.2f);
  m.st = trim;  // the cornice over the shaft, then the octagonal belfry with a column at every corner
  m.bbox({.1f, TH, .2f}, {12.9f, TH + 1.f, -11.8f}, 8 | 4);
  const float BR = 5.f;
  vec2 cp[8];
  for (int i = 0; i < 8; i++) cp[i] = {sc + cosf(TAU * (i + .5f) / 8) * BR, zc + sinf(TAU * (i + .5f) / 8) * BR};
  for (int i = 0; i < 8; i++) {
    const vec2 p0 = cp[i], p1 = cp[(i + 1) % 8];
    m.st = wall;
    m.quad({p0.x, TH + 1, p0.y}, {p1.x, TH + 1, p1.y}, {p1.x, 61, p1.y}, {p0.x, 61, p0.y});
    m.st = dark;  // the belfry opening on every face
    const vec2 q0{sc + (p0.x - sc) * .62f + (p1.x - p0.x) * .18f, zc + (p0.y - zc) * .62f + (p1.y - p0.y) * .18f},
               q1{sc + (p0.x - sc) * .62f + (p1.x - p0.x) * .82f, zc + (p0.y - zc) * .62f + (p1.y - p0.y) * .82f};
    m.quad({q0.x, 45, q0.y}, {q1.x, 45, q1.y}, {q1.x, 57, q1.y}, {q0.x, 57, q0.y});
  }
  for (int i = 0; i < 8; i++) {
    m.st = trim;
    m.cyl(vec3{cp[i].x, TH + 1, cp[i].y}, vec3{cp[i].x, 61, cp[i].y}, .38f, .38f, 8, false);
  }
  m.st = trim;  // the balustrade over it
  m.cyl(vec3{sc, 61, zc}, vec3{sc, 61.5f, zc}, BR + .5f, BR + .5f, 16, true);
  m.cyl(vec3{sc, 62.6f, zc}, vec3{sc, 63.1f, zc}, BR + .5f, BR + .5f, 16, true);
  for (int i = 0; i < 12; i++) {
    const float a = TAU * i / 12;
    m.cyl(vec3{sc + cosf(a) * (BR + .35f), 61.4f, zc + sinf(a) * (BR + .35f)}, vec3{sc + cosf(a) * (BR + .35f), 62.7f, zc + sinf(a) * (BR + .35f)}, .14f, .14f, 6, false);
  }
  m.st = blue;  // the drum, the bulb and the crown above it
  m.cyl(vec3{sc, 63.1f, zc}, vec3{sc, 68.f, zc}, 3.6f, 3.2f, 8, true);
  m.ball(vec3{sc, 70.6f, zc}, {3.5f, 4.f, 3.5f}, 12, 8);
  m.st = gold;
  m.cyl(vec3{sc, 74.2f, zc}, vec3{sc, 74.7f, zc}, 1.9f, 1.9f, 12, true);
  m.cyl(vec3{sc, 77.6f, zc}, vec3{sc, 78.1f, zc}, 2.f, 2.f, 12, true);
  for (int i = 0; i < 8; i++) {
    const float a = TAU * i / 8;
    m.cyl(vec3{sc + cosf(a) * 2.f, 74.6f, zc + sinf(a) * 2.f}, vec3{sc + cosf(a) * .5f, 78.4f, zc + sinf(a) * .5f}, .12f, .12f, 6, false);
  }
  m.ball(vec3{sc, 79.4f, zc}, {.85f, .85f, .85f}, 10, 7);
  m.cyl(vec3{sc, 80.1f, zc}, vec3{sc, 84.f, zc}, .16f, .04f, 6, false);
  // The low annex of the photographs is left out: on this footprint it stands at the BACK (the OSM way's
  // protrusion is at z -216 to -226), inside the body's own depth, so there is nothing to draw. Anything
  // placed in front of the wall would stand on the sidewalk and become the next invisible wall.
  // The walls as one solid volume (user, 2027-01-01): the body is drawn as the rectangular prism it is, so its
  // collision is that prism in two triangles, plus the two pieces that stand proud of it — the central bay with
  // its pilasters and the tower at the east end. The footprint's own serrated polygon left sliver boxes with
  // gaps at the walls; these boxes are the drawn volume, like any other wall (DEV.md 7.2j).
  if (fine) {
    const int rt[2][3] = {{0, 1, 2}, {0, 2, 3}};
    const vec2 bp[4] = {{A.x + t.x * TS, A.y}, {A.x + t.x * WL, A.y},
                        {A.x + t.x * WL, A.y - 46.f}, {A.x + t.x * TS, A.y - 46.f}};
    gtamsCollision(bp, rt, 2, 0, H);
    const float C0 = TS + 2.8f * BW - .5f, C1 = TS + 4.2f * BW + .5f;
    const vec2 cp[4] = {{A.x + t.x * C1, A.y + .76f}, {A.x + t.x * C0, A.y + .76f},
                        {A.x + t.x * C0, A.y}, {A.x + t.x * C1, A.y}};
    gtamsCollision(cp, rt, 2, 0, H);
    const vec2 tp[4] = {{-1090.5f, -179.4f}, {-1100.5f, -179.4f}, {-1100.5f, -191.4f}, {-1090.5f, -191.4f}};
    gtamsCollision(tp, rt, 2, 0, 40.f);
  }
}

// ---- Paradiso (Weteringschans 6) ----
// The meeting house of the Vrije Gemeente (G.B. Salm, 1880), a concert hall since 1968: dark brick, three storeys of round-arched
// windows between stone bands, a frieze of little arches under a blue cornice, the clock in the gable over the stone portal.
// Behind the front block lies the hall with its round end on the Singelgracht. There is always a show on: the windows burn in
// stage colours after dark (the pulsing lights, the beat and the queue are paradiso.inc).
void lmParadiso(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  const unsigned brick = 0x6e463a, stone = 0xb7a88f, blue = 0x1f3a56;
  const float H = 17.6f, HALL = 11.4f, DEPTH = 8.0f;
  const Finish wallF = S(brick, M_BRICK, .9f, 0, .2f), redF = S(0x8a4a34, M_BRICK, .85f, 0, .2f), stoneF = S(stone, M_STONE, .85f, 0, .3f), blueF = S(blue, M_PAINT, .5f);
  const vec2 A{-1107.4f, 1167.5f}, B{-1123.7f, 1154.9f};  // the front, from its left end as you face it
  const float W = len(B - A);
  const vec2 r = (B - A) * (1.f / W), out{-r.y, r.x};
  static const unsigned show[] = {0xff2f9a, 0x3f6bff, 0xffa02a, 0xa23fff, 0x2fe0c0};
  // a round-arched window, w wide from y to the springing at ay; lit: a stage colour behind the leaded glass
  auto arch = [&](MB &m, float cx, float w, float y, float ay, int lit) {
    const float a = w * .5f;
    const int N = fine ? 10 : 6;
    m.st = redF;
    if (fine)
      for (int i = 0; i < N; i++) gfBand(m, {cx + cosf(PI * i / N) * (a + .22f), ay + sinf(PI * i / N) * (a + .22f)}, {cx + cosf(PI * (i + 1) / N) * (a + .22f), ay + sinf(PI * (i + 1) / N) * (a + .22f)}, .22f, {cx, ay}, 0, .1f);
    m.st = lit >= 0 ? S(show[lit % 5], M_GLOW, .4f, .06f, 1.f) : S(0x171b22, M_PLAIN, .2f);
    gfRect(m, cx - a, y, cx + a, ay, .02f);
    for (int i = 0; i < N; i++) gfTri(m, {cx, ay}, {cx + cosf(PI * i / N) * a, ay + sinf(PI * i / N) * a}, {cx + cosf(PI * (i + 1) / N) * a, ay + sinf(PI * (i + 1) / N) * a}, .02f);
    m.st = S(0x14161a, M_METAL, .6f);
    if (fine) {
      const int n = std::max(1, (int)(w / .4f));
      for (int i = 1; i < n; i++) m.bbox({cx - a + w * i / n - .02f, y, .02f}, {cx - a + w * i / n + .02f, ay + a * .7f, .05f}, 16 | 1 | 2);
      for (float q = y + .7f; q < ay + a * .5f; q += .7f) m.bbox({cx - a, q, .02f}, {cx + a, q + .035f, .05f}, 16 | 4);
    }
    m.st = stoneF;
    m.bbox({cx - a - .15f, y - .2f, 0}, {cx + a + .15f, y, .16f}, 16 | 1 | 2 | 4 | 8);
    if (fine) m.bbox({cx - .13f, ay + a, 0}, {cx + .13f, ay + a + .42f, .18f}, 16 | 1 | 2 | 4 | 8);
  };
  auto band = [&](MB &m, float a, float c, float y, float h, float z) {
    m.st = stoneF;
    m.bbox({a, y, 0}, {c, y + h, z}, 16 | 1 | 2 | 4 | 8);
  };
  auto frieze = [&](MB &m, float a, float c, float y) {  // the little arches under the cornice
    m.st = stoneF;
    if (!fine) return m.bbox({a, y + .5f, 0}, {c, y + .7f, .1f}, 16);
    const int n = std::max(1, (int)lroundf((c - a) / .62f));
    for (int i = 0; i < n; i++) {
      const float w = (c - a) / n, x = a + w * (i + .5f);
      m.bbox({x - w * .5f - .07f, y, 0}, {x - w * .5f + .07f, y + .55f, .13f}, 16 | 1 | 2 | 8);
      for (int k = 0; k < 4; k++) gfBand(m, {x + cosf(PI * k / 4) * w * .5f, y + .5f + sinf(PI * k / 4) * w * .5f}, {x + cosf(PI * (k + 1) / 4) * w * .5f, y + .5f + sinf(PI * (k + 1) / 4) * w * .5f}, .1f, {x, y + .5f}, 0, .13f);
    }
  };
  lmBays(b, 4.4f, x0, x1, z0, z1, [&](MB &m, float xa, float xb, float, vec2 nrm, int k, int) {
    const float w = xb - xa, cx = (xa + xb) * .5f;
    const vec3 q = xform(m.X, {cx, 0, 0});
    if (dot(vec2{q.x, q.z} - A, out) > -DEPTH + .2f) return;  // the front block is drawn whole below
    m.st = wallF;
    m.quad({xa, 0, 0}, {xb, 0, 0}, {xb, HALL, 0}, {xa, HALL, 0});
    band(m, xa, xb, 0, .9f, .14f), band(m, xa, xb, 5.3f, .25f, .1f), band(m, xa, xb, HALL - .4f, .4f, .25f);
    if (w < 2.4f) return;
    arch(m, cx, 1.5f, 6.4f, 8.8f, k + 1);
    for (float s : {-.55f, .55f}) arch(m, cx + s, .75f, 2.f, 3.9f, -1);
  });
  {
    MB m = mb();
    m.st = S(0x6b7378, M_ROOF, .6f);
    lmFootCap(m, b, HALL, x0, x1, z0, z1);
    lmRoof(m, b, gtamsLmBoxOf(b), HALL, 14.2f, 7.f, x0, x1, z0, z1, fine);
  }
  if (fine && lmIn({b.cx, b.cz}, x0, x1, z0, z1)) gtamsCollision(b.p, b.tri, b.tn, 0, H);
  if (!lmIn((A + B) * .5f - out * 2.f, x0, x1, z0, z1)) return;
  // ---- the front block ---- x from the left corner as seen from the street, z out of the wall
  MB m = facade({A.x, 0, A.y}, {r.x, 0, r.y}, {out.x, 0, out.y});
  const float C = W * .5f, D = -DEPTH;
  m.st = wallF;
  m.bbox({0, 0, D}, {W, H, 0});
  m.st = S(0x4c4a48, M_ROOF, .7f);  // the low tiled roof, the chimneys
  for (float s : {0.f, 1.f}) {
    const float a = s ? C + 2.6f : -.3f, e = s ? W + .3f : C - 2.6f, h = (e - a) * .5f;
    const vec3 t{(a + e) * .5f, H + 2.6f, D * .5f};
    const vec3 p[4] = {{a, H + .3f, .3f}, {e, H + .3f, .3f}, {e, H + .3f, D - .3f}, {a, H + .3f, D - .3f}};
    (void)h;
    for (int i = 0; i < 4; i++) {
      const vec3 u = p[i], v = p[(i + 1) % 4], n = norm(cross(v - u, t - u));
      const uint32_t k = m.vert(u, n, {0, 0});
      m.vert(v, n, {1, 0}), m.vert(t, n, {.5f, 1});
      m.tri(k, k + 1, k + 2);
    }
  }
  m.st = wallF;
  for (float x : {.8f, W - 1.7f}) {
    m.bbox({x, H, D * .5f - .5f}, {x + .9f, H + 3.6f, D * .5f + .5f});
    m.bbox({x - .1f, H + 3.1f, D * .5f - .6f}, {x + 1.f, H + 3.35f, D * .5f + .6f});
  }
  auto level = [&](MB &f, float w) {  // bands, frieze and cornice round one side
    band(f, 0, w, 0, 1.1f, .18f), band(f, 0, w, 5.5f, .22f, .16f), band(f, 0, w, 6.2f, .22f, .2f), band(f, 0, w, 11.5f, .2f, .18f), band(f, 0, w, 12.2f, .28f, .3f);
    if (fine)
      for (float x = .2f; x < w - .1f; x += .42f)  // the patterned courses between the bands
        for (float y : {5.8f, 11.78f}) {
          f.st = redF;
          f.bbox({x, y, 0}, {x + .22f, y + .26f, .07f}, 16 | 1 | 2 | 4 | 8);
        }
    frieze(f, 0, w, 15.7f);
    f.st = blueF;
    f.bbox({-.3f, H - .45f, 0}, {w + .3f, H - .1f, .45f});
    f.bbox({-.4f, H - .1f, -.2f}, {w + .4f, H + .3f, .65f});
  };
  level(m, W);
  int k = 0;
  for (float x : {2.3f, 5.6f, W - 5.6f, W - 2.3f}) {
    m.st = S(0x20262c, M_WINDOW, .1f);  // tall ground-floor windows
    m.quadUV({x - .8f, 1.5f, .03f}, {x + .8f, 1.5f, .03f}, {x + .8f, 4.9f, .03f}, {x - .8f, 4.9f, .03f}, {k * 3.f, 0, k * 3.f + 1.6f, 3.f});
    band(m, x - 1.f, x + 1.f, 4.9f, .3f, .14f);
    arch(m, x, 1.85f, 7.1f, 9.9f, k);
    for (float s : {-.5f, .5f}) arch(m, x + s, .62f, 12.9f, 14.5f, k & 1 ? k + 2 : -1);
    k++;
  }
  // the middle: two tall windows, three small ones, the clock and the gable
  m.st = wallF;
  m.bbox({C - 2.7f, 6.4f, 0}, {C + 2.7f, H + 1.6f, .35f}, 16 | 1 | 2 | 4);
  m.bbox({C - 2.7f, H, -3.6f}, {C + 2.7f, H + 1.6f, .35f}, 1 | 2 | 32);
  gfTri(m, {C - 2.7f, H + 1.6f}, {C + 2.7f, H + 1.6f}, {C, H + 3.5f}, .35f);
  {
    const vec3 l{C - 2.7f, H + 1.6f, -3.6f}, rr{C + 2.7f, H + 1.6f, -3.6f}, t{C, H + 3.5f, -3.6f}, z{0, 0, 3.95f};
    m.tri(m.vert(rr, {0, 0, -1}, {0, 0}), m.vert(l, {0, 0, -1}, {1, 0}), m.vert(t, {0, 0, -1}, {.5f, 1}));
    m.st = S(0x4c4a48, M_ROOF, .7f);
    m.quad(l, l + z, t + z, t);
    m.quad(rr + z, rr, t, t + z);
  }
  m.X = m.X * mTrans({0, 0, .35f});
  for (float s : {-1.05f, 1.05f}) arch(m, C + s, 1.7f, 7.1f, 9.95f, s < 0 ? 3 : 0);
  for (float s : {-1.1f, 0.f, 1.1f}) arch(m, C + s, .62f, 12.8f, 14.6f, s == 0 ? 2 : -1);
  band(m, C - 2.7f, C + 2.7f, 11.5f, .2f, .18f), band(m, C - 2.7f, C + 2.7f, 12.2f, .28f, .3f);
  const vec3 dial{C, 16.6f, 0};
  m.st = S(0x2a2a2c, M_METAL, .5f);
  m.cyl(dial, dial + vec3{0, 0, .16f}, .85f, .85f, 20, true);
  m.st = S(0xf2efe6, M_PLAIN, .5f, .06f);
  m.cyl(dial + vec3{0, 0, .16f}, dial + vec3{0, 0, .19f}, .74f, .74f, 20, true);
  m.st = S(0x141414, M_METAL, .5f);
  m.bbox(dial + vec3{-.04f, 0, .19f}, dial + vec3{.04f, .6f, .22f}, 16);
  m.bbox(dial + vec3{-.42f, -.04f, .19f}, dial + vec3{0, .05f, .22f}, 16);
  m.st = blueF;
  for (float s : {-1.f, 1.f}) gfBand(m, {C + s * 3.1f, H + 1.55f}, {C, H + 3.75f}, .38f, {C, H}, -1.2f, .45f);
  m.X = m.X * mTrans({0, 0, -.35f});
  // the stone portal: a deep arch under its own little gable, the way in to the show
  const float P = 1.3f, py = 3.3f, pw = .95f;
  m.st = stoneF;
  m.bbox({C - P - pw, 0, 0}, {C - P, 5.9f, 1.1f});
  m.bbox({C + P, 0, 0}, {C + P + pw, 5.9f, 1.1f});
  const int N = 10;
  for (int i = 0; i < N; i++) {
    const vec2 a{C + cosf(PI * i / N) * P, py + sinf(PI * i / N) * P}, c{C + cosf(PI * (i + 1) / N) * P, py + sinf(PI * (i + 1) / N) * P};
    gfTri(m, a, c, {a.x, 5.9f}, 1.1f);
    gfTri(m, c, {c.x, 5.9f}, {a.x, 5.9f}, 1.1f);
    gfBand(m, a, c, .14f, {C, py}, 0, 1.18f);
  }
  gfTri(m, {C - P - pw - .2f, 5.9f}, {C + P + pw + .2f, 5.9f}, {C, 7.5f}, 1.1f);
  for (float s : {-1.f, 1.f}) gfBand(m, {C + s * (P + pw + .3f), 5.85f}, {C, 7.75f}, .32f, {C, 5.f}, 0, 1.32f);
  if (fine)
    for (float s : {-1.f, 1.f})  // the colonnettes
      for (float q : {.12f, .42f}) m.cyl({C + s * (P + q), .9f, 1.16f}, {C + s * (P + q), py, 1.16f}, .10f, .10f, 8);
  m.st = S(0x7a1fb0, M_GLOW, .5f, .10f);  // inside: the lit foyer, its light lines and the heads of the crowd
  gfRect(m, C - P, 0, C + P, py, .12f);
  for (int i = 0; i < N; i++) gfTri(m, {C, py}, {C + cosf(PI * i / N) * P, py + sinf(PI * i / N) * P}, {C + cosf(PI * (i + 1) / N) * P, py + sinf(PI * (i + 1) / N) * P}, .12f);
  for (int i = 0; i < 6; i++) {
    m.st = S(show[i % 5], M_GLOW, .4f, .5f);
    gfTri(m, {C - .9f + i * .36f, 3.9f}, {C - 1.2f + i * .5f, 1.9f}, {C - 1.05f + i * .5f, 1.9f}, .13f);
  }
  m.st = S(0x0c060f, M_PLAIN, .9f);
  Rng hr(5);
  for (int i = 0; i < 9; i++) {
    const float x = C - 1.15f + i * .29f, y = hr.r(1.35f, 1.65f);
    m.bbox({x - .15f, 0, .13f}, {x + .15f, y, .15f}, 16);
    m.ball({x, y + .10f, .14f}, {.10f, .13f, .01f}, 8, 5);
    if (i % 3 == 1) m.bbox({x + .08f, y, .13f}, {x + .14f, y + .55f, .15f}, 16);  // hands in the air
  }
  m.st = S(0x0d0d10, M_PLAIN, .6f);  // the lit name over the portal's windows of posters
  m.bbox({C - 2.2f, 5.0f, 1.12f}, {C + 2.2f, 5.75f, 1.24f});
  decal(m, {C - 2.15f, 5.03f, 1.25f}, {4.3f, 0, 0}, {0, .69f, 0}, tParadiso, .5f);
  if (fine) {
    for (int i = 0; i < 16; i++) {  // the show posters along the foot of the wall
      const float x = i < 8 ? .5f + i * .86f : C + 2.6f + (i - 8) * .86f;
      if (x + .7f < W - .1f) decal(m, {x, .25f, .20f}, {.72f, 0, 0}, {0, .98f, 0}, tPosters[i % 12]);
    }
    m.st = S(0xc9a24a, M_METAL, .3f, 0, .9f);  // the rope that keeps the queue along the wall (left of the portal, paradiso.inc)
    for (int i = 0; i < 5; i++) {
      const float x = .6f + i * 1.75f;
      m.cyl({x, .05f, 2.25f}, {x, .98f, 2.25f}, .03f, .03f, 8);
      m.cyl({x, .05f, 2.25f}, {x, .08f, 2.25f}, .17f, .17f, 12, true);
      m.ball({x, 1.01f, 2.25f}, {.05f, .05f, .05f}, 8, 6);
    }
    m.st = S(0x8c1220, M_CLOTH, .8f);
    for (int i = 0; i < 4; i++)
      for (int q = 0; q < 6; q++) {
        auto pt = [&](float t) { return vec3{.6f + (i + t) * 1.75f, .92f - .6f * t * (1 - t), 2.25f}; };
        m.cyl(pt(q / 6.f), pt((q + 1) / 6.f), .02f, .02f, 5, false);
      }
  }
  // the block's short sides: the same storeys, one blind arch and small windows
  for (float s : {0.f, 1.f}) {
    const vec2 n = s ? r : r * -1.f, rr = gtamsFrontRight(n * -1.f);
    const vec2 q = (s ? B : A) + (dot(rr, out) > 0 ? out * -DEPTH : vec2{0, 0});
    MB f = facade({q.x, 0, q.y}, {rr.x, 0, rr.y}, {n.x, 0, n.y});
    level(f, DEPTH);
    arch(f, DEPTH * .5f, 1.9f, 7.f, 9.4f, -1);
    for (float o : {-2.4f, -.45f, .45f, 2.4f}) arch(f, DEPTH * .5f + o, .62f, 12.9f, 14.5f, fabsf(o) < 1 ? 1 : -1);
    for (float o : {-2.4f, 2.4f}) arch(f, DEPTH * .5f + o, .8f, 1.6f, 4.2f, -1);
  }
}

// Draws the landmark mass b claims (only from its drawing copy).
void gtamsLandmark(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  bool drawer = false;
  const int l = gtamsLandmarkOf(b, &drawer);
  if (l < 0 || !drawer) return;
  int n;
  const GtamsLandmark *L = gtamsLandmarks(n);
  switch (L[l].style) {
    case LM_PALACE: lmPalace(b, x0, x1, z0, z1, fine); break;
    case LM_CENTRAAL: lmCentraal(b, x0, x1, z0, z1, fine); break;
    case LM_SHED: lmShed(b, x0, x1, z0, z1, fine); break;
    case LM_RETIRED:
    case LM_RING: break;  // (ring.inc)
    case LM_CHURCH: lmChurch(b, x0, x1, z0, z1, fine); break;
    case LM_THEATRE: lmCivic(b, x0, x1, z0, z1, fine, 0x8e3f2e, 0xdcc9a3, 19.f, {-1215.f, 975.f}, true, false); break;  // Leidseplein's middle
    case LM_BEURS: lmBeurs(b, x0, x1, z0, z1, fine); break;
    case LM_BIJENKORF: lmCivic(b, x0, x1, z0, z1, fine, 0xc9b48c, 0xdccba6, 21.f, {-470.f, -60.f}, false, false, true); break;  // sandstone, shop windows below
    case LM_INDUSTRIA: lmCivic(b, x0, x1, z0, z1, fine, 0x8a4a36, 0xd8c8a6, 26.f, {-450.f, 0.f}, false, true, true); break;
    case LM_BEURSPLEIN5: lmCivic(b, x0, x1, z0, z1, fine, 0x7c4636, 0xd6c6a4, 21.f, {-330.f, -190.f}, true, false); break;
    case LM_AMERICAN: lmCivic(b, x0, x1, z0, z1, fine, 0x9a5a3a, 0xd8c4a0, 21.f, {-1240.f, 975.f}, false, true); break;
    case LM_HIRSCH: lmHirsch(b, x0, x1, z0, z1, fine); break;
    case LM_PARADISO: lmParadiso(b, x0, x1, z0, z1, fine); break;
    case LM_CONCERTGEBOUW: lmConcertgebouw(b, x0, x1, z0, z1, fine); break;
    case LM_WESTERKERK: lmWesterkerk(b, x0, x1, z0, z1, fine); break;
    case LM_ADAM: lmAdam(b, x0, x1, z0, z1, fine); break;  // (ij.inc)
    case LM_KOLENKIT: lmKolenkit(b, x0, x1, z0, z1, fine); break;  // (west.inc)
    case LM_BOOMKERK: lmBoomkerk(b, x0, x1, z0, z1, fine); break;  // (west_landmarks.inc)
    case LM_JERUZALEM: lmJeruzalem(b, x0, x1, z0, z1, fine); break;
    case LM_JOSEPH: lmJoseph(b, x0, x1, z0, z1, fine); break;
    case LM_MOZAIEK: lmMozaiek(b, x0, x1, z0, z1, fine); break;
    case LM_MERCATOR: lmMercator(b, x0, x1, z0, z1, fine); break;
    case LM_MOSKEE: lmWestermoskee(b, x0, x1, z0, z1, fine); break;
    case LM_SIERAAD: lmSieraad(b, x0, x1, z0, z1, fine); break;
    case LM_WESTEREIND: lmWestereind(b, x0, x1, z0, z1, fine); break;
    case LM_CATHARINA: lmCatharina(b, x0, x1, z0, z1, fine); break;
    case LM_ROE: lmRoe(b, x0, x1, z0, z1, fine); break;
    case LM_GAK: lmGak(b, x0, x1, z0, z1, fine); break;
    case LM_EYE: lmEye(b, x0, x1, z0, z1, fine); break;
    case LM_MARKTHAL: lmMarkthal(b, x0, x1, z0, z1, fine); break;  // (yard.inc)
    case LM_RIJKS: lmRijks(b, x0, x1, z0, z1, fine); break;  // (landmarks2.inc, like the next three)
    case LM_NOORDER: lmNoorder(b, x0, x1, z0, z1, fine); break;
    case LM_ANNEXE: lmAnnexe(b, x0, x1, z0, z1, fine); break;
    case LM_MAGNA: lmMagna(b, x0, x1, z0, z1, fine); break;
    case LM_TUSSAUDS: lmTussauds(b, x0, x1, z0, z1, fine); break;
  }
}
