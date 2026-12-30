// Boats on the canals: glass-roofed tour boats on the wide ones (the Amstel, the harbour front at Centraal,
// the ring), open sloops with a few people everywhere there is room. Scenery with a mind of its own: nobody
// boards or steers them. Each is a function of gTime along its route (boats_data.inc), so a replay shows it
// where it was. They keep to their own side, turn round at the end, and are low enough for the bridges
// (the arches clear 1.9 to 2.2 m above the water). Member functions of Harbor.
static constexpr int AMS_KINDS = 5;  // 0, 1 tour boats; 2 to 4 sloops
GpuMesh ams[AMS_KINDS];
bool amsBuilt = false;
struct AmsBoat {
  int route, kind;
  float s0, v, lane;
};
std::vector<AmsBoat> fleet;
std::vector<vec3> boatsSeen;  // drawn last frame, for the debug dump
std::vector<std::vector<float>> along;  // distance along each route at its points
void amsBuild() {
  amsBuilt = true;
  static const unsigned coat[] = {0x7a1f1c, 0x1f3f6a, 0xf0ece0, 0x24523a, 0xd9822b, 0x2a5a8a, 0x8a2f5a, 0xe0c060};
  auto person = [&](MB &m, float x, float z, int c, float turn) {
    m.st = S(coat[c % 8], M_CLOTH, .8f);
    m.bbox({x - .16f, .62f, z - .2f}, {x + .16f, 1.14f, z + .2f});
    m.st = S(c % 3 ? 0xd8a888 : 0x7a4a34, M_PLAIN, .7f);
    m.ball({x + .03f * turn, 1.3f, z}, {.12f, .14f, .12f}, 8, 6);
    m.st = S(c % 2 ? 0x3a2a1c : 0xc8a050, M_PLAIN, .8f);
    m.ball({x - .02f, 1.36f, z}, {.125f, .12f, .13f}, 8, 5);
  };
  for (int i = 0; i < AMS_KINDS; i++) {
    Kit k;
    MB m = k.mb();
    const bool tour = i < 2;
    const float L = tour ? 17.5f : 6.8f, B = tour ? 3.7f : 2.15f;
    static const unsigned hullC[] = {0xf2efe8, 0x1f3f7a, 0x24463a, 0x2a2a30, 0xe8dcc0};
    Kit::hull(m, L, B, tour ? .55f : .52f, tour ? 1.6f : .9f, S(hullC[i], M_CARPAINT, .4f), tour ? 0x5a1e18 : 0x3a2a20, 12, .62f, .25f, .85f);
    m.st = S(tour ? 0x9a9486 : 0x9a7448, M_PLAIN, .8f);
    Kit::deckTop(m, L, B, tour ? .35f : .18f, .6f, .85f, 0, 10);
    if (tour) {
      const float a = 1.6f, b = L * .80f, w = B * .5f - .35f;
      m.st = S(i ? 0xf2c21a : 0xb01c1c, M_PLAIN, .5f);
      m.bbox({a, .35f, -w - .02f}, {b, .62f, w + .02f}, 4);
      m.st = S(0xffffff, M_WINDOW, .1f);  // the glass sides, lit inside after dark
      for (float q : {-1.f, 1.f}) {
        const vec3 p0{q > 0 ? a : b, .62f, q * w}, p1{q > 0 ? b : a, .62f, q * w};
        m.quadUV(p0, p1, p1 + vec3{0, .82f, 0}, p0 + vec3{0, .82f, 0}, {q * 9, 1, q * 9 + (b - a), 1.82f});
      }
      m.st = S(0x24343a, M_METAL, .1f, 0, .9f);
      m.quad({b, .62f, w}, {b, .62f, -w}, {b - .5f, 1.44f, -w}, {b - .5f, 1.44f, w});
      m.quad({a, .62f, -w}, {a, .62f, w}, {a, 1.44f, w}, {a, 1.44f, -w});
      m.st = S(0xeeece4, M_PLAIN, .45f);
      m.bbox({a - .1f, 1.44f, -w - .1f}, {b - .4f, 1.54f, w + .1f});
      for (float x = a + 1.5f; x < b; x += 1.5f)
        for (float q : {-1.f, 1.f}) m.bbox({x - .05f, .62f, q * w - .03f}, {x + .05f, 1.44f, q * w + .03f});
      person(m, .9f, 0, i * 3 + 1, 1);  // the skipper, aft
    } else {
      m.st = S(0x6a4a2c, M_PLAIN, .8f);
      for (float x : {1.2f, 2.8f, 4.3f}) m.bbox({x - .2f, .3f, -B * .4f}, {x + .2f, .5f, B * .4f});
      m.st = S(0x2a2a2c, M_METAL, .5f);
      m.bbox({.05f, .3f, -.18f}, {.4f, .85f, .18f});  // the outboard
      person(m, 1.1f, .3f, i + 2, 1);
      person(m, 2.8f, -.45f, i * 2, 1);
      person(m, 2.8f, .45f, i * 5 + 1, -1);
      if (i != 3) person(m, 4.2f, .35f, i * 7 + 3, -1);
      if (i == 2) person(m, 4.2f, -.4f, 6, 1);
    }
    k.edges();
    ams[i].upload(k.mesh);
  }
  Rng q(1275);
  along.resize(GTAMS_BOATS_N);
  for (int r = 0; r < GTAMS_BOATS_N; r++) {
    const GtamsBoatRoute &w = GTAMS_BOATS[r];
    along[r].assign(w.n, 0);
    for (int i = 1; i < w.n; i++) along[r][i] = along[r][i - 1] + len(w.p[i] - w.p[i - 1]);
    if (w.room < 2.4f) continue;
    const float L = along[r].back();
    const bool wide = w.room >= 5;
    // one speed per route, evenly spaced on the round trip: nobody runs into the boat ahead
    const float v = q.r(1.7f, 2.3f);
    const int n = std::max(1, (int)(2 * L / (wide ? 120 : 170)));
    const float o = q.f();
    for (int i = 0; i < n; i++) {
      const bool tour = wide && q.chance(.45f);
      fleet.push_back({r, tour ? q.i(2) : 2 + q.i(3), (i + o) / n, v, tour ? std::min(2.4f, w.room - 2.2f) : std::min(wide ? 2.2f : 1.4f, w.room - 1.5f)});
    }
  }
}
void amsDraw(MB &b, const View &v) {
  if (!amsBuilt) amsBuild();
  boatsSeen.clear();
  const float n = gEnv.night(), TURN = 14;  // TURN: metres' worth of time spent turning round at each end
  for (const AmsBoat &a : fleet) {
    const GtamsBoatRoute &w = GTAMS_BOATS[a.route];
    const std::vector<float> &at = along[a.route];
    const float L = at.back(), trip = 2 * (L + TURN), len_ = a.kind < 2 ? 17.5f : 6.8f;
    float s = fmodf(a.s0 * trip + a.v * gTime, trip), back = 0;
    if (s > L + TURN) s -= L + TURN, back = 1;
    const float turn = smooth(0, 1, sat((s - L) / TURN)), d = std::min(s, L), g = back ? L - d : d;
    int i = 1;
    while (i + 1 < w.n && at[i] < g) i++;
    const vec2 e = (w.p[i] - w.p[i - 1]) * (1 / std::max(.01f, at[i] - at[i - 1])), c = w.p[i - 1] + e * (g - at[i - 1]);
    if (fabsf(c.x - v.eye.x) > 380 || fabsf(c.y - v.eye.z) > 380) continue;
    // heading eased round the bends: the way between a little behind and a little ahead
    auto point = [&](float t) {
      t = clampf(t, 0, L);
      int k = 1;
      while (k + 1 < w.n && at[k] < t) k++;
      return w.p[k - 1] + (w.p[k] - w.p[k - 1]) * ((t - at[k - 1]) / std::max(.01f, at[k] - at[k - 1]));
    };
    vec2 h = point(g + 5) - point(g - 5);
    h = len(h) > .1f ? norm(h) : e;
    if (back) h = h * -1.f;
    const float yaw = atan2f(h.y, h.x) + turn * PI, side = a.lane * (1 - 2 * turn), t = gTime + a.route * 3 + a.s0 * 40;
    const vec3 f = yawDir(yaw), right{-h.y, 0, h.x};
    const vec3 mid = vec3{c.x, WATER_Y + .03f * sinf(t * .9f), c.y} + right * side;
    boatsSeen.push_back(mid);
    R.inst(&ams[a.kind], mAt(mid - f * (len_ * .5f), yaw) * mQuat(qaxis({1, 0, 0}, sinf(t * .7f) * (a.kind < 2 ? .008f : .02f))));
    if (turn == 0 && len(mid - v.eye) < 160) {  // the wake
      const float B = a.kind < 2 ? 3.7f : 2.1f;
      const vec3 q{-f.z, 0, f.x}, st = mid - f * (len_ * .5f);
      auto on = [](vec3 p) { return vec3{p.x, WATER_Y + .03f, p.z}; };
      b.st = S(0x9ab0b4, M_PLAIN, .5f);
      for (float k : {-1.f, 1.f}) b.quad(on(st + q * (k * B * .4f)), on(st + q * (k * B * .4f) + f * .2f), on(st + q * (k * (B * .4f + 1.4f)) - f * 6.f), on(st + q * (k * (B * .4f + 1.2f)) - f * 6.4f));
    }
    if (n > .05f) {
      bulb(b, mid + f * (len_ * .42f) + vec3{0, 1.1f, 0}, v.eye, rgb(0xfff2d8), .05f, n);
      if (a.kind < 2 && len(mid - v.eye) < 70) R.light(mid + vec3{0, 1.2f, 0}, rgb(0xffe0a8) * (1.1f * n), 9);
    }
  }
}
