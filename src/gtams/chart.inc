// Amsterdam city plan for the radar and the big map.
// Built once from the baked skeleton: land, masses, square, streets, bike paths, canals, bridges.
// Included after struct Chart. Keep this drawing lean so a larger city stays usable in the browser.

// The street audit layer. Developer tooling only, filled while the map is built and drawn over the
// top only while wasm_toggle_audit() has the flag on. GtamsAuditBand and gAuditBands are declared
// with gEnv near the top of the file; this only fills them.
static void gtamsAuditBand(const vec2 *p, int n, float hw, float least, vec4 col) {
  if (n < 2) return;
  std::vector<vec2> line;
  line.reserve(n);
  for (int i = 0; i < n; i++)
    if (line.empty() || len(p[i] - line.back()) > .35f) line.push_back(p[i]);
  if (line.size() < 2) return;
  gAuditBands.push_back({line, hw, least, col});
}

static void gtamsMapFill(Chart &c, const vec2 *p, int n, vec4 col) {
  if (n < 3) return;
  vec2 m{0, 0};
  for (int i = 0; i < n; i++) m = m + p[i];
  m = m * (1.f / (float)n);
  for (int i = 0; i < n; i++) {
    const vec2 &a = p[i], &b = p[(i + 1) % n];
    c.put(m, {0, 0}, 0, 0, 0, col);
    c.put(a, {0, 0}, 0, 0, 0, col);
    c.put(b, {0, 0}, 0, 0, 0, col);
  }
}

static void gtamsMapBand(Chart &c, const vec2 *p, int n, float hw, float least, vec4 col) {
  if (n < 2) return;
  std::vector<vec2> line;
  line.reserve(n);
  for (int i = 0; i < n; i++)
    if (line.empty() || len(p[i] - line.back()) > .35f) line.push_back(p[i]);
  if (line.size() < 2) return;
  c.band(line, hw, least, col);
}

static vec2 gtamsMapMid(const vec2 *p, int n, float *rad = nullptr) {
  vec2 a = p[0], b = p[n - 1];
  float best = -1;
  int at = 0;
  for (int i = 0; i + 1 < n; i++) {
    float L = len(p[i + 1] - p[i]);
    if (L > best) {
      best = L;
      at = i;
      a = p[i];
      b = p[i + 1];
    }
  }
  if (rad) *rad = atan2f(b.y - a.y, b.x - a.x);
  (void)at;
  return (a + b) * .5f;
}

static float gtamsMapReach(const vec2 *p, int n, vec2 mid) {
  float r = 8;
  for (int i = 0; i < n; i++) r = std::max(r, len(p[i] - mid));
  return r;
}

static void gtamsChartBuild(Chart &c) {
  auto C = [](unsigned h, float a = 1) { return Ink::C(h, a); };
  const vec4 land = C(0x6a6258), mass = C(0x3a342e), plaza = C(0x8d8478), walk = C(0x8d5346);
  const vec4 bike = C(0xc4161c), klinker = C(0x8e4638), asphalt = C(0x2c2e32), canal = C(0x1d4c58), deck = C(0xc8bba2);
  const vec4 green = C(0x44562c), sand = C(0xb09a6e), court = C(0x39434a);

  // Land under everything built; beyond it the plan is water, a margin filler so the edges of a
  // growing map read as the city on its water rather than an unbuilt grey border.
  const GtamsExtent &ext = gtamsBuiltExtent();
  c.rect(ext.x0 - 2000, ext.z0 - 2000, ext.x1 + 2000, ext.z1 + 2000, canal);
  c.rect(ext.x0 - 20, ext.z0 - 20, ext.x1 + 20, ext.z1 + 20, land);
  c.cut({(ext.x0 + ext.x1) * .5f, (ext.z0 + ext.z1) * .5f}, 1e9f);  // the base water and land are always drawn

  auto massOf = [&](const GtamsMass &b) {
    gtamsMapFill(c, b.p, b.n, mass);
    vec2 mid{b.cx, b.cz};
    c.cut(mid, gtamsMapReach(b.p, b.n, mid) + 4);
  };
  for (int i = 0; i < GTAMS_MASSES_N; i++) massOf(GTAMS_MASSES[i]);
  for (int i = 0; i < C01_MASSES_N; i++) massOf(C01_MASSES[i]);
  for (int i = 0; i < C02_MASSES_N; i++) massOf(C02_MASSES[i]);
  for (int i = 0; i < C03_MASSES_N; i++) massOf(C03_MASSES[i]);
  for (int i = 0; i < C05_MASSES_N; i++) massOf(C05_MASSES[i]);
  for (int i = 0; i < C04_MASSES_N; i++) massOf(C04_MASSES[i]);
  for (int i = 0; i < C08_MASSES_N; i++) massOf(C08_MASSES[i]);
  for (int i = 0; i < C09_MASSES_N; i++) massOf(C09_MASSES[i]);
  for (int i = 0; i < C10_MASSES_N; i++) massOf(C10_MASSES[i]);

  gtamsMapFill(c, GTAMS_SQUARE, GTAMS_SQUARE_N, plaza);
  c.cut({0, 8}, 48);

  // G-01 greens: parks, gardens, playgrounds and pitches read as turf on the plan.
  for (int i = 0; i < GREENS_N; i++) {
    const GtamsMass &g = GREENS[i];
    const vec4 col = g.stage == 1 ? sand : g.stage == 2 ? court : green;
    gtamsMapFill(c, g.p, g.n, col);
    vec2 mid{g.cx, g.cz};
    c.cut(mid, gtamsMapReach(g.p, g.n, mid) + 4);
  }

  for (int pass = 0; pass < 3; pass++) {
    const int want = pass == 0 ? 2 : pass == 1 ? 1 : 0;
    auto drawWay = [&](const GtamsWay &w) {
      if (w.n < 2) return;
      if (want == 0) {
        if (!gtamsCarriage(w.kind)) return;
      } else if (w.kind != want) return;
      vec4 col = w.kind == 1 ? bike : w.kind == 2 ? walk : w.kind == 3 ? asphalt : klinker;
      float least = w.kind == 1 ? .55f : w.kind == 3 ? .95f : .7f;
      if (fabsf(w.offset) < .01f)
        gtamsMapBand(c, w.p, w.n, w.width * .5f, least, col);
      else {
        std::vector<vec2> line;
        for (int k = 0; k + 1 < w.n; k++) {
          vec2 a = w.p[k], bpt = w.p[k + 1], d = bpt - a;
          float L = len(d);
          if (L < .2f) continue;
          vec2 n{-d.y / L, d.x / L};
          line.push_back(a + n * w.offset);
          line.push_back(bpt + n * w.offset);
        }
        if (line.size() >= 2) c.band(line, w.width * .5f, least, col);
      }
      vec2 mid = gtamsMapMid(w.p, w.n);
      c.cut(mid, gtamsMapReach(w.p, w.n, mid) + w.width);
    };
    for (int i = 0; i < GTAMS_WAYS_N; i++) drawWay(GTAMS_WAYS[i]);
    for (int i = 0; i < C01_WAYS_N; i++) drawWay(C01_WAYS[i]);
    for (int i = 0; i < C02_WAYS_N; i++) drawWay(C02_WAYS[i]);
    for (int i = 0; i < C03_WAYS_N; i++) drawWay(C03_WAYS[i]);
    for (int i = 0; i < C05_WAYS_N; i++) drawWay(C05_WAYS[i]);
    for (int i = 0; i < C04_WAYS_N; i++) drawWay(C04_WAYS[i]);
    for (int i = 0; i < C08_WAYS_N; i++) drawWay(C08_WAYS[i]);
    for (int i = 0; i < C09_WAYS_N; i++) drawWay(C09_WAYS[i]);
    for (int i = 0; i < C10_WAYS_N; i++) drawWay(C10_WAYS[i]);
  }

  auto water = [&](const vec2 *p, int n) {
    gtamsMapFill(c, p, n, canal);
    vec2 mid = gtamsMapMid(p, n);
    c.cut(mid, gtamsMapReach(p, n, mid) + 6);
  };
  water(GTAMS_GELDERSEKADE, GTAMS_GELDERSEKADE_N);
  water(GTAMS_KLOVENIERSBURGWAL, GTAMS_KLOVENIERSBURGWAL_N);
  for (int i = 0; i < GTAMS_WATERS_N; i++) water(GTAMS_WATERS[i].p, GTAMS_WATERS[i].n);
  for (int i = 0; i < C01_WATERS_N; i++)
    if (C01_WATERS[i].p && C01_WATERS[i].n >= 3) water(C01_WATERS[i].p, C01_WATERS[i].n);
  for (int i = 0; i < C02_WATERS_N; i++)
    if (C02_WATERS[i].p && C02_WATERS[i].n >= 3) water(C02_WATERS[i].p, C02_WATERS[i].n);
  for (int i = 0; i < C03_WATERS_N; i++)
    if (C03_WATERS[i].p && C03_WATERS[i].n >= 3) water(C03_WATERS[i].p, C03_WATERS[i].n);
  for (int i = 0; i < C04_WATERS_N; i++)
    if (C04_WATERS[i].p && C04_WATERS[i].n >= 3) water(C04_WATERS[i].p, C04_WATERS[i].n);
  for (int i = 0; i < C08_WATERS_N; i++)
    if (C08_WATERS[i].p && C08_WATERS[i].n >= 3) water(C08_WATERS[i].p, C08_WATERS[i].n);
  for (int i = 0; i < C09_WATERS_N; i++)
    if (C09_WATERS[i].p && C09_WATERS[i].n >= 3) water(C09_WATERS[i].p, C09_WATERS[i].n);
  for (int i = 0; i < C10_WATERS_N; i++)
    if (C10_WATERS[i].p && C10_WATERS[i].n >= 3) water(C10_WATERS[i].p, C10_WATERS[i].n);

  auto bridgeOf = [&](const GtamsBridge &b) {
    if (b.n < 2 || !b.p) return;
    gtamsMapBand(c, b.p, b.n, b.width * .5f + .4f, 1.1f, deck);
    vec2 mid = gtamsMapMid(b.p, b.n);
    c.cut(mid, gtamsMapReach(b.p, b.n, mid) + b.width);
  };
  for (int i = 0; i < GTAMS_BRIDGES_N; i++) bridgeOf(GTAMS_BRIDGES[i]);
  for (int i = 0; i < C01_BRIDGES_N; i++) bridgeOf(C01_BRIDGES[i]);
  for (int i = 0; i < C02_BRIDGES_N; i++) bridgeOf(C02_BRIDGES[i]);
  for (int i = 0; i < C03_BRIDGES_N; i++) bridgeOf(C03_BRIDGES[i]);
  for (int i = 0; i < C04_BRIDGES_N; i++) bridgeOf(C04_BRIDGES[i]);
  for (int i = 0; i < C08_BRIDGES_N; i++) bridgeOf(C08_BRIDGES[i]);
  for (int i = 0; i < C09_BRIDGES_N; i++) bridgeOf(C09_BRIDGES[i]);
  for (int i = 0; i < C10_BRIDGES_N; i++) bridgeOf(C10_BRIDGES[i]);

  // ---- audit overlay: where the street plan disagrees with itself ----
  // Developer tooling only, gated by wasm_toggle_audit(); never reachable from gameplay.
  //   magenta  a two-way carriageway whose real corridor is too narrow for two vehicles to pass.
  //            That is the head-on holdup: two cars meet and neither can back up. Every one of
  //            these has to become one way, the way a real Amsterdam quay is signed.
  //   cyan     a carriageway too tight for a kerb row, so no cars park there.
  gAuditBands.clear();
  {
    const vec4 bad = C(0xff2bd0, .95f), tight = C(0x24e8ff, .8f);
    auto scan = [&](const GtamsWay *ways, int n) {
      for (int i = 0; i < n; i++) {
        const GtamsWay &w = ways[i];
        if (w.n < 2 || !gtamsCarriage(w.kind)) continue;
        for (int k = 0; k + 1 < w.n; k++) {
          vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
          float L = len(d);
          if (L < 6.f) continue;
          vec2 t = d * (1.f / L), nn{-t.y, t.x};
          vec2 mid = (a + b) * .5f;
          float corW = gtamsCorridor(mid.x, mid.y, nn.x, nn.y);
          if (corW < 4.35f) {
            gtamsAuditBand(w.p, w.n, w.width * .5f + .2f, .9f, tight);
            continue;
          }
          if (corW < 5.6f) gtamsAuditBand(w.p, w.n, w.width * .5f + .55f, 1.4f, bad);
        }
      }
    };
    scan(GTAMS_WAYS, GTAMS_WAYS_N);
    scan(C01_WAYS, C01_WAYS_N);
    scan(C02_WAYS, C02_WAYS_N);
    scan(C03_WAYS, C03_WAYS_N);
    scan(C05_WAYS, C05_WAYS_N);
    scan(C04_WAYS, C04_WAYS_N);
    scan(C08_WAYS, C08_WAYS_N);
    scan(C09_WAYS, C09_WAYS_N);
    scan(C10_WAYS, C10_WAYS_N);
  }
}

static void gtamsChartMarks(Chart &c) {
  c.marks = {{"DE WAAG", {0, 0}, 0}, {"NIEUWMARKT", {0, 18}, 0}, {"LASTAGE", {170, 20}, 1}, {"DE WALLEN", {-90, -140}, 1}, {"DAMSTRAAT", {-360, 68}, 1}, {"BEURSPLEIN", {-370, -150}, 1}};
#if defined(GTAMS_SHOPS_N)
  for (int i = 0; i < GTAMS_SHOPS_N; i++) {
    const GtamsShop &s = GTAMS_SHOPS[i];
    if (s.x == 0 && s.z == 0) continue;
    if (s.x < MAP_X0 || s.x > MAP_X1 || s.z < MAP_Z0 || s.z > MAP_Z1) continue;
    c.marks.push_back({s.name, {s.x, s.z}, 1});
  }
#endif
  for (int i = 0; i < GTAMS_RETAIL_N; i++) {
    const GtamsRetail &s = GTAMS_RETAIL[i];
    if (s.status != 0) continue;
    if (s.x < MAP_X0 || s.x > MAP_X1 || s.z < MAP_Z0 || s.z > MAP_Z1) continue;
    c.marks.push_back({s.brand, {s.x, s.z}, 1});
  }
}

static void gtamsChartNames(Chart &c, float k) {
  struct Seen {
    const char *name;
    vec2 p;
  };
  std::vector<Seen> seen;
  const float fs = clampf(10.5f * sqrtf(k / .45f), 9.6f, 15);
  auto nameWay = [&](const GtamsWay &w) {
    if (!gtamsCarriage(w.kind) || !w.name || !w.name[0] || w.n < 2) return;
    if (k < .55f && w.kind != 3) return;
    if (k < .38f) return;
    float rot = 0;
    vec2 at = gtamsMapMid(w.p, w.n, &rot);
    bool near = false;
    for (auto &s : seen)
      if ((!strcmp(s.name, w.name) && len(s.p - at) < 90) || len(s.p - at) < 28) near = true;
    if (near) return;
    seen.push_back({w.name, at});
    if (rot > PI * .5f) rot -= PI;
    if (rot < -PI * .5f) rot += PI;
    c.name(FN_DIN, fs, at, Ink::C(Ink::PAPER, .88f), w.name, rot, .04f, 1.6f, false, 2);
  };
  for (int i = 0; i < GTAMS_WAYS_N; i++) nameWay(GTAMS_WAYS[i]);
  for (int i = 0; i < C01_WAYS_N; i++) nameWay(C01_WAYS[i]);
  for (int i = 0; i < C02_WAYS_N; i++) nameWay(C02_WAYS[i]);
  for (int i = 0; i < C03_WAYS_N; i++) nameWay(C03_WAYS[i]);
  for (int i = 0; i < C05_WAYS_N; i++) nameWay(C05_WAYS[i]);
  for (int i = 0; i < C04_WAYS_N; i++) nameWay(C04_WAYS[i]);
  for (int i = 0; i < C08_WAYS_N; i++) nameWay(C08_WAYS[i]);
  for (int i = 0; i < C09_WAYS_N; i++) nameWay(C09_WAYS[i]);
  for (int i = 0; i < C10_WAYS_N; i++) nameWay(C10_WAYS[i]);
}
