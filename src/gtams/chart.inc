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
  c.ears(p, n, col);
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

static void gtamsChartFog(Chart &c);
static void gtamsChartBuild(Chart &c) {
  auto C = [](unsigned h, float a = 1) { return Ink::C(h, a); };
  const vec4 land = C(0x6a6258), mass = C(0x3a342e), plaza = C(0x8d8478), walk = C(0x9a948a);
  const vec4 bike = C(0xc4161c), klinker = C(GTAMS_KLINKER), asphalt = C(0x2c2e32), canal = C(0x1d4c58), deck = C(0xc8bba2);
  const vec4 green = C(0x44562c), sand = C(0xb09a6e), court = C(0x39434a);

  // Land under everything built; beyond it the plan is water, a margin filler so the edges of a
  // growing map read as the city on its water rather than an unbuilt grey border.
  const GtamsExtent &ext = gtamsBuiltExtent(), &fut = gtamsZonesExtent();
  c.rect(std::min(ext.x0 - 2000, fut.x0 - 1500), std::min(ext.z0 - 2000, fut.z0 - 1500), std::max(ext.x1 + 2000, fut.x1 + 1500),
         std::max(ext.z1 + 2000, fut.z1 + 1500), canal);
  c.rect(ext.x0 - 20, ext.z0 - 20, ext.x1 + 20, ext.z1 + 20, land);
  c.cut({(ext.x0 + ext.x1) * .5f, (ext.z0 + ext.z1) * .5f}, 1e9f);  // the base water and land are always drawn

  auto massOf = [&](const GtamsMass &b) {
    gtamsMapFill(c, b.p, b.n, mass);
    vec2 mid{b.cx, b.cz};
    c.cut(mid, gtamsMapReach(b.p, b.n, mid) + 4);
  };
  // Every area's buildings; C06's station masses sit under C03's Centraal shell, which draws it.
  for (const GtamsUnit &u : GTAMS_UNITS)
    if (u.fronts)
      for (int i = 0; i < u.massN; i++) massOf(u.masses[i]);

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

  for (int i = 0; i < RING_ALL_N; i++) {  // the A10, in the red of a Dutch road map's motorways
    const GtamsMass &g = RING_MASSES[i];
    gtamsMapFill(c, g.p, g.n, C(0x9c3a2c));
    const vec2 mid{g.cx, g.cz};
    c.cut(mid, gtamsMapReach(g.p, g.n, mid) + 4);
  }

  for (int k = 0; k < 2; k++)  // the ring railway on its dyke
    for (int i = 0; i < (k ? DYKE_DECKS_N : DYKE_TOPS_N); i++) {
      const GtamsMass &g = k ? DYKE_DECKS[i] : DYKE_TOPS[i];
      gtamsMapFill(c, g.p, g.n, C(0x55585c));
      const vec2 mid{g.cx, g.cz};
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
    for (const GtamsUnit &u : GTAMS_UNITS)
      for (int i = 0; i < u.wayN; i++) drawWay(u.ways[i]);
  }

  auto water = [&](const vec2 *p, int n) {
    gtamsMapFill(c, p, n, canal);
    vec2 mid = gtamsMapMid(p, n);
    c.cut(mid, gtamsMapReach(p, n, mid) + 6);
  };
  water(GTAMS_GELDERSEKADE, GTAMS_GELDERSEKADE_N);
  water(GTAMS_KLOVENIERSBURGWAL, GTAMS_KLOVENIERSBURGWAL_N);
  for (int i = 0; i < GTAMS_WATERS_N; i++) water(GTAMS_WATERS[i].p, GTAMS_WATERS[i].n);
  for (const GtamsUnit &u : GTAMS_UNITS) {
    if (u.slot == 0) continue;  // base waters above
    for (int i = 0; i < u.waterN; i++)
      if (u.waters[i].p && u.waters[i].n >= 3) water(u.waters[i].p, u.waters[i].n);
  }
  const vec4 bloom = C(0x2f5a3c);
  for (const GtamsBloomBay &b : gtamsBloomBays()) {  // the Bloemenmarkt on its pontoons
    const vec2 q[4] = {b.at(0, -GTAMS_BLOOM_BACK), b.at(b.L, -GTAMS_BLOOM_BACK), b.at(b.L, b.D), b.at(0, b.D)};
    gtamsMapFill(c, q, 4, bloom);
    c.cut(b.at(b.L * .5f, 0), 10);
  }

  auto bridgeOf = [&](const GtamsBridge &b) {
    if (b.n < 2 || !b.p) return;
    gtamsMapBand(c, b.p, b.n, b.width * .5f + .4f, 1.1f, deck);
    vec2 mid = gtamsMapMid(b.p, b.n);
    c.cut(mid, gtamsMapReach(b.p, b.n, mid) + b.width);
  };
  for (const GtamsUnit &u : GTAMS_UNITS)
    for (int i = 0; i < u.bridgeN; i++) bridgeOf(u.bridges[i]);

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
    for (const GtamsUnit &u : GTAMS_UNITS) scan(u.ways, u.wayN);
  }
  c.band(std::vector<vec2>(GTAMS_REDLIGHT, GTAMS_REDLIGHT + GTAMS_REDLIGHT_N), 40, 0, Ink::C(0xd01830, .30f));  // the Red Light District, tinted
  gtamsChartFog(c);  // the undiscovered future districts, over everything
}

// Undiscovered areas, as on a GTA map: the unbuilt parts of the future zones are a flat grey with
// the district names on them (cloud discs read as blotches); built parts always show.
// Called at the end of gtamsChartBuild, so it lies over everything else.
static void gtamsChartFog(Chart &c) {
  // Where the city really is: a 25 m grid marking every cell any building, street or canal
  // touches, grown by one cell. The fog fills only unmarked cells, so it follows the city's own
  // outline (no rectangle) and never hides anything that is built, even past the map bounds.
  const GtamsExtent &fut = gtamsZonesExtent();
  const float C = 25.f;
  const int NX = (int)((fut.x1 - fut.x0) / C) + 2, NZ = (int)((fut.z1 - fut.z0) / C) + 2;
  std::vector<uint8_t> built(NX * NZ, 0);
  auto mark = [&](float x, float z) {
    const int i = (int)((x - fut.x0) / C), j = (int)((z - fut.z0) / C);
    if (i >= 0 && j >= 0 && i < NX && j < NZ) built[j * NX + i] = 1;
  };
  auto line = [&](vec2 a, vec2 b) {
    const float L = std::max(len(b - a), 1e-3f);
    for (float t = 0; t <= L; t += C * .5f) mark(a.x + (b.x - a.x) * (t / L), a.y + (b.y - a.y) * (t / L));
    mark(b.x, b.y);
  };
  auto ringOf = [&](const vec2 *p, int n) {
    for (int k = 0; k < n; k++) line(p[k], p[(k + 1) % n]);
  };
  for (const GtamsUnit &u : GTAMS_UNITS) {
    for (int i = 0; i < u.massN; i++) ringOf(u.masses[i].p, u.masses[i].n);
    for (int i = 0; i < u.wayN; i++)
      for (int k = 0; k + 1 < u.ways[i].n; k++) line(u.ways[i].p[k], u.ways[i].p[k + 1]);
    for (int i = 0; i < u.waterN; i++) ringOf(u.waters[i].p, u.waters[i].n);
  }
  std::vector<uint8_t> near_ = built;  // grown by one cell
  for (int j = 0; j < NZ; j++)
    for (int i = 0; i < NX; i++)
      if (built[j * NX + i])
        for (int dj = -1; dj <= 1; dj++)
          for (int di = -1; di <= 1; di++) {
            const int a = i + di, b = j + dj;
            if (a >= 0 && b >= 0 && a < NX && b < NZ) near_[b * NX + a] = 1;
          }
  for (int zi = 0; zi < GTAMS_ZONES_N; zi++) {
    const GtamsZone &z = GTAMS_ZONES[zi];
    if (z.status >= 3) continue;
    const vec4 col = Ink::C(z.status == 2 ? 0x8c9096 : 0x9a9ea4);  // one flat, opaque haze
    const int i0 = std::max(0, (int)((z.x0 - fut.x0) / C)), i1 = std::min(NX - 1, (int)((z.x1 - fut.x0) / C));
    const int j0 = std::max(0, (int)((z.z0 - fut.z0) / C)), j1 = std::min(NZ - 1, (int)((z.z1 - fut.z0) / C));
    for (int j = j0; j <= j1; j++) {
      int run = -1;
      for (int i = i0; i <= i1 + 1; i++) {
        const bool fog = i <= i1 && !near_[j * NX + i];
        if (fog && run < 0) run = i;
        if (!fog && run >= 0) {
          c.rect(std::max(z.x0, fut.x0 + run * C), std::max(z.z0, fut.z0 + j * C), std::min(z.x1, fut.x0 + i * C), std::min(z.z1, fut.z0 + (j + 1) * C), col);
          run = -1;
        }
      }
    }
    c.cut({(z.x0 + z.x1) * .5f, (z.z0 + z.z1) * .5f}, len(vec2{z.x1 - z.x0, z.z1 - z.z0}) * .5f + 50);
  }
}
static void gtamsChartMarks(Chart &c) {
  c.marks = {{"DE WAAG", {0, 0}, 0}, {"NIEUWMARKT", {0, 18}, 0}, {"LASTAGE", {170, 20}, 1}, {"RED LIGHT DISTRICT", {-110, -110}, 0}, {"DAMSTRAAT", {-360, 68}, 1}, {"BEURSPLEIN", {-370, -150}, 1}};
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
  for (const GtamsUnit &u : GTAMS_UNITS)
    for (int i = 0; i < u.wayN; i++) nameWay(u.ways[i]);
  // The future districts, named on their fog when the map is zoomed out to them.
  if (k < .3f)
    for (int i = 0; i < GTAMS_ZONES_N; i++) {
      const GtamsZone &z = GTAMS_ZONES[i];
      if (z.status >= 3) continue;
      c.name(FN_DIN, clampf(13.f * sqrtf(k / .1f), 10.f, 16.f), {(z.x0 + z.x1) * .5f, (z.z0 + z.z1) * .5f}, Ink::C(0x3a3f46, .85f), z.name, 0, .04f, 1.6f,
             false, 2);
    }
}
