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

enum GtamsLandmarkStyle { LM_PALACE, LM_CENTRAAL, LM_SHED, LM_RETIRED };  // retired: a superseded mass, drawn by nothing
struct GtamsLandmark {
  const char *name;
  const char *unit;  // the unit whose mass it claims (GTAMS_UNITS tag), nullptr: any
  float x, z;        // a point inside the footprint it claims
  float minArea;  // m², so a small building that happens to hold the point is never claimed
  int style;
};
static const GtamsLandmark *gtamsLandmarks(int &n) {
  static const GtamsLandmark L[] = {
      {"Paleis op de Dam", "C11", -612.f, -40.f, 3000.f, LM_PALACE},
      {"Amsterdam Centraal", "C06", 0.f, -630.f, 15000.f, LM_CENTRAAL},
      {"Centraal train shed", "C06", 61.f, -738.f, 15000.f, LM_SHED},
      // C-03 baked the station and its sheds as one 40 m stone monolith; C-06 re-baked them as the
      // building and the shed, but the monolith kept drawing around them. Retired here.
      {"C-03 station monolith", "C03", 0.f, -630.f, 40000.f, LM_RETIRED},
      // C-06's placeholder tower block (60 m) inside the station footprint: the towers are modelled.
      {"C-06 placeholder tower", "C06", -6.8f, -614.4f, 10.f, LM_RETIRED},
  };
  n = (int)(sizeof L / sizeof L[0]);
  return L;
}
static float gtamsLmArea(const vec2 *p, int n) {
  float a = 0;
  for (int k = 0; k < n; k++) a += p[k].x * p[(k + 1) % n].y - p[(k + 1) % n].x * p[k].y;
  return fabsf(a) * .5f;
}
// The landmark this mass is (or -1); drawer: whether this copy draws it.
static int gtamsLandmarkOf(const GtamsMass &b, bool *drawer = nullptr) {
  static std::unordered_map<const GtamsMass *, int> claim;
  static bool built = false;
  if (!built) {
    built = true;
    int n;
    const GtamsLandmark *L = gtamsLandmarks(n);
    std::vector<bool> taken(n, false);
    for (const GtamsUnit &u : GTAMS_UNITS)
      for (int i = 0; i < u.massN; i++) {
        const GtamsMass &m = u.masses[i];
        for (int l = 0; l < n; l++)
          if ((!L[l].unit || !strcmp(L[l].unit, u.tag)) && gtamsPointIn(L[l].x, L[l].z, m.p, m.n) && gtamsLmArea(m.p, m.n) >= L[l].minArea) {
            claim[&m] = l * 2 + (taken[l] ? 0 : 1);
            taken[l] = true;
            break;
          }
      }
  }
  auto it = claim.find(&b);
  if (it == claim.end()) return -1;
  if (drawer) *drawer = it->second & 1;
  return it->second >> 1;
}

// The footprint's oriented box: u the long axis, v the short one; hu, hv half extents.
struct GtamsLmBox {
  vec2 c, u, v;
  float hu, hv;
};
static GtamsLmBox gtamsLmBoxOf(const GtamsMass &b) {
  vec2 m{0, 0};
  for (int k = 0; k < b.n; k++) m = m + b.p[k];
  m = m * (1.f / b.n);
  float xx = 0, zz = 0, xz = 0;
  for (int k = 0; k < b.n; k++) {
    vec2 d = b.p[k] - m;
    xx += d.x * d.x, zz += d.y * d.y, xz += d.x * d.y;
  }
  const float th = .5f * atan2f(2 * xz, xx - zz);
  GtamsLmBox o;
  o.u = {cosf(th), sinf(th)};
  o.v = {-o.u.y, o.u.x};
  float u0 = 1e9f, u1 = -1e9f, v0 = 1e9f, v1 = -1e9f;
  for (int k = 0; k < b.n; k++) {
    vec2 d = b.p[k] - m;
    u0 = std::min(u0, dot(d, o.u)), u1 = std::max(u1, dot(d, o.u));
    v0 = std::min(v0, dot(d, o.v)), v1 = std::max(v1, dot(d, o.v));
  }
  o.c = m + o.u * ((u0 + u1) * .5f) + o.v * ((v0 + v1) * .5f);
  o.hu = (u1 - u0) * .5f, o.hv = (v1 - v0) * .5f;
  return o;
}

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
  const float H = 27.f, HT = 31.5f, D = 5.5f;  // eaves, top of the lead roof, how far in the roof rises
  GtamsFacadeStyle st;
  st.kind = GFK_CANAL;
  st.wallMat = M_STONE;
  st.wall = 0xb6a07c;   // weathered Bentheimer sandstone
  st.stone = 0xc9b58f;  // the dressing a shade lighter
  st.frame = 0xe9e4d6;
  st.smallPanes = true;
  const unsigned lead = 0x565c63;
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
    m.st = S(lead, M_ROOF, .55f, 0, .2f);
    if (L > 6) lmSkirt(m, xa, xb, H, HT, D);
  });
  // flat roof under the skirts, the lead top, and the pediments and cupola on the centre
  {
    MB m = mb();
    m.st = S(lead, M_ROOF, .6f);
    lmFootCap(m, b, H, x0, x1, z0, z1);
    lmBoxCap(m, o, D, D, HT, x0, x1, z0, z1);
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
    if (L > 8) lmSkirt(m, xa, xb, H, HT, D);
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
    lmBoxCap(m, o, D, D, HT, x0, x1, z0, z1);
  }
  // A gable over the front: stepped, brick with stone copings, one big arched window in it.
  auto gable = [&](float at, float halfW, float rise, bool clock) {
    vec2 c;
    MB m = lmSideFrame(o, front, at, halfW, &c);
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
        // rails: two pairs per vault
        m.st = S(0x3a3a3c, M_METAL, .4f);
        for (float off : {-.3f, .3f})
          for (float rv : {-.75f, .75f}) {
            for (float g : {-.72f, .72f}) {
              const float v = vc + half * rv * off * 2 + g;
              vec2 qa = o.c + o.u * ua + o.v * v, qb = o.c + o.u * ub + o.v * v;
              vec2 t = o.v * .04f;
              m.quad({qa.x - t.x, .95f, qa.y - t.y}, {qa.x + t.x, .95f, qa.y + t.y}, {qb.x + t.x, .95f, qb.y + t.y}, {qb.x - t.x, .95f, qb.y - t.y});
            }
          }
      }
    }
  }
  if (fine && lmIn({b.cx, b.cz}, x0, x1, z0, z1)) gtamsCollision(b.p, b.tri, b.tn, 0, spring + rise);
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
    case LM_RETIRED: break;
  }
}
