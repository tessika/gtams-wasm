// Fast travel destinations (TOOLS menu) and the soft wall round the built city.
// A new strip adds its main place to GTAMS_TRAVEL (one row: the menu builds itself from this table) and
// nothing for the wall, which follows whatever GTAMS_UNITS holds. Included after nav.inc.
struct GtamsTravel {
  const char *name;
  float x, z, yaw;  // snapped to the nearest street on arrival
};
static const GtamsTravel GTAMS_TRAVEL[] = {
    {"NIEUWMARKT", 0, 28, -PI / 2},
    {"CENTRAAL STATION", -48, -588, -.96f},
    {"DAM SQUARE", -480, -40, PI},
    {"RED LIGHT DISTRICT", -100, -62, -PI / 2},
    {"JORDAAN", -850, -250, PI / 2},
    {"NINE STREETS", -960, 420, PI / 2},
    {"MUNTPLEIN", -481, 621, 0},
    {"BLOEMENMARKT", -640, 660, 0},
    {"WATERLOOPLEIN", 60, 470, 0},
    {"REMBRANDTPLEIN", -240, 770, 0},
    {"MAGERE BRUG", 90, 1030, 0},
    {"LEIDSEPLEIN", -1210, 1010, 0},
    {"RIJKSMUSEUM", -900, 1400, PI / 2},
    {"VONDELPARK", -1950, 1490, PI},
    {"DE BAARSJES", -2820, -125, -PI / 2},
    {"BOS EN LOMMERWEG", -3050, -1150, -PI / 2},
    {"MERCATORPLEIN", -3398, 372, -.43f},
    {"WESTERMOSKEE", -2732, 739, -1.09f},
    {"ERASMUSPARK", -3605, -80, 0},
    {"DE KOLENKIT", -3895, -575, PI * .8f},
    {"PLEIN '40-'45", -5345, -752, -2.2f},
};
static const int GTAMS_TRAVEL_N = (int)(sizeof GTAMS_TRAVEL / sizeof GTAMS_TRAVEL[0]);

// Metres to the edge of the built city (positive inside), from a 12.5 m grid of every cell a street,
// building or canal touches, grown by one cell. Only land joined to the outside counts as outside, so a
// lawn or a harbour in the middle never gets a wall. grad: the way back in.
static float gtamsEdgeDist(float x, float z, vec2 *grad = nullptr) {
  static const float C = 12.5f, PAD = 100;
  // the cells keep their places when the map grows, or the wall would shift by half a street along every old edge
  static const float X0 = -5620 + C * floorf((MAP_X0 - PAD + 5620) / C), Z0 = -1380 + C * floorf((MAP_Z0 - PAD + 1380) / C);
  static const int NX = (int)((MAP_X1 + PAD - X0) / C) + 1, NZ = (int)((MAP_Z1 + PAD - Z0) / C) + 1;
  static std::vector<float> D;
  if (D.empty()) {
    std::vector<uint8_t> in(NX * NZ, 0);
    auto mark = [&](float px, float pz) {
      if (px < MAP_X0 || px > MAP_X1 || pz < MAP_Z0 || pz > MAP_Z1) return;
      const int i = (int)((px - X0) / C), j = (int)((pz - Z0) / C);
      for (int dj = -1; dj <= 1; dj++)
        for (int di = -1; di <= 1; di++) {  // never past the map's own bounds: there is no ground there
          const float cx = X0 + (i + di + .5f) * C, cz = Z0 + (j + dj + .5f) * C;
          if (cx > MAP_X0 && cx < MAP_X1 && cz > MAP_Z0 && cz < MAP_Z1) in[(j + dj) * NX + i + di] = 1;
        }
    };
    auto line = [&](vec2 a, vec2 b) {
      const float L = len(b - a);
      const int n = std::max(1, (int)(L / 6));
      for (int k = 0; k <= n; k++) mark(a.x + (b.x - a.x) * k / n, a.y + (b.y - a.y) * k / n);
    };
    for (const GtamsUnit &u : GTAMS_UNITS) {
      for (int i = 0; i < u.massN; i++)
        for (int k = 0; k < u.masses[i].n; k++) line(u.masses[i].p[k], u.masses[i].p[(k + 1) % u.masses[i].n]);
      for (int i = 0; i < u.wayN; i++)
        for (int k = 0; k + 1 < u.ways[i].n; k++) line(u.ways[i].p[k], u.ways[i].p[k + 1]);
      for (int i = 0; i < u.waterN; i++)
        for (int k = 0; k < u.waters[i].n; k++) line(u.waters[i].p[k], u.waters[i].p[(k + 1) % u.waters[i].n]);
    }
    std::vector<uint8_t> out(NX * NZ, 0);
    std::vector<int> q{0};
    out[0] = 1;
    while (!q.empty()) {
      const int c = q.back();
      q.pop_back();
      const int i = c % NX, j = c / NX;
      for (int d = 0; d < 4; d++) {
        const int a = i + (d == 0) - (d == 1), b = j + (d == 2) - (d == 3);
        if (a < 0 || b < 0 || a >= NX || b >= NZ || out[b * NX + a] || in[b * NX + a]) continue;
        out[b * NX + a] = 1;
        q.push_back(b * NX + a);
      }
    }
    // signed distance: two chamfer sweeps each way
    auto field = [&](bool o) {
      std::vector<float> f(NX * NZ);
      for (int c = 0; c < NX * NZ; c++) f[c] = (bool)out[c] == o ? 0.f : 1e6f;
      auto rel = [&](int c, int i, int j, float w) {
        if (i >= 0 && j >= 0 && i < NX && j < NZ) f[c] = std::min(f[c], f[j * NX + i] + w);
      };
      for (int j = 0; j < NZ; j++)
        for (int i = 0; i < NX; i++) rel(j * NX + i, i - 1, j, C), rel(j * NX + i, i, j - 1, C), rel(j * NX + i, i - 1, j - 1, C * 1.414f), rel(j * NX + i, i + 1, j - 1, C * 1.414f);
      for (int j = NZ - 1; j >= 0; j--)
        for (int i = NX - 1; i >= 0; i--) rel(j * NX + i, i + 1, j, C), rel(j * NX + i, i, j + 1, C), rel(j * NX + i, i + 1, j + 1, C * 1.414f), rel(j * NX + i, i - 1, j + 1, C * 1.414f);
      return f;
    };
    const std::vector<float> a = field(true), b = field(false);
    D.resize(NX * NZ);
    for (int c = 0; c < NX * NZ; c++) D[c] = a[c] - b[c];
  }
  auto at = [&](float px, float pz) {
    const float u = clampf((px - X0) / C - .5f, 0, NX - 1.001f), v = clampf((pz - Z0) / C - .5f, 0, NZ - 1.001f);
    const int i = (int)u, j = (int)v;
    const float s = u - i, t = v - j;
    return lerp(lerp(D[j * NX + i], D[j * NX + i + 1], s), lerp(D[(j + 1) * NX + i], D[(j + 1) * NX + i + 1], s), t);
  };
  if (grad) {
    const vec2 g{at(x + 6, z) - at(x - 6, z), at(x, z + 6) - at(x, z - 6)};
    const float L = len(g);
    *grad = L > 1e-3f ? g * (1 / L) : vec2{0, 0};
  }
  return at(x, z);
}
// One tick of the soft wall for a body at p moving at v: its speed toward the edge may be no more than a
// steady 30 m/s2 brake could still stop 2 m short of it, so a walker feels it in the last metre or two
// and a fast bike slows down early and evenly. Speed along or away from the edge is left alone. Never
// more than 1.2 m/s in a tick: a rider is thrown at 3.2. Returns true when it is being held back.
static bool gtamsSoftWall(vec3 &p, vec3 &v, float dt) {
  vec2 g;
  const float d = gtamsEdgeDist(p.x, p.z, &g);
  if (d > 110 || (g.x == 0 && g.y == 0)) return false;
  const float out = -(v.x * g.x + v.z * g.y), most = sqrtf(60 * std::max(0.f, d - 2));
  const bool held = out > most + .05f;
  if (held) {
    const float cut = std::min(out - most, 1.2f);
    v.x += g.x * cut;
    v.z += g.y * cut;
  }
  if (d < 1.5f) {
    const float back = std::min(1.5f - d, 3 * dt);
    p.x += g.x * back;
    p.z += g.y * back;
  }
  return held && d < 40;
}
