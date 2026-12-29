// Builds the A-01 road graph. Nieuwmarkt is a square, so the graph carries the
// streets that touch it rather than a Manhattan lattice.
static void gtamsBuildRoads(RoadMap &m) {
  for (auto &g : m.grid)
    for (int &v : g) v = -1;
  // OSM ways that meet share an endpoint. Snap those ends onto one junction so the original lane logic can turn.
  auto nodeAt = [&](vec3 p) {
    for (int i = 0; i < (int)m.node.size(); i++)
      if (len(flat(m.node[i].p - p)) < 3.4f) return i;
    return m.addNode(p, 2.0f, 2.0f, false);
  };
  for (int i = 0; i < GTAMS_WAYS_N; i++) {
    const GtamsWay &w = GTAMS_WAYS[i];
    if (!gtamsCarriage(w.kind) || w.n < 2) continue;
    std::vector<vec3> line;
    line.reserve(w.n);
    for (int k = 0; k < w.n; k++) line.push_back({w.p[k].x, 0, w.p[k].y});
    float span = 0;
    for (int k = 0; k + 1 < w.n; k++) span += len(line[k + 1] - line[k]);
    if (span < 8.f) continue;
    const int a = nodeAt(line.front());
    const int b = nodeAt(line.back());
    if (a == b) continue;
    // The corridor is measured along the whole way, not once at its midpoint: a quay can be wide at
    // the middle and pinched at either end, and a single sample there signed the whole street as
    // two-way and put two cars face to face in the pinch. The narrowest stretch decides.
    float corW = 9.f;
    {
      corW = 1e9f;
      for (size_t q = 0; q + 1 < line.size(); q++) {
        vec3 d = line[q + 1] - line[q];
        float L = len(d);
        if (L < 1e-2f) continue;
        d = d * (1.f / L);
        for (float u = .2f; u < 1.f; u += .2f) {
          vec3 s = line[q] + d * (L * u);
          corW = std::min(corW, gtamsCorridor(s.x, s.z, -d.z, d.x));
        }
      }
      if (!(corW < 1e8f)) corW = 9.f;
    }
    const float half = std::max(1.2f, corW * .5f - 1.05f);  // 1.05 m: half a car body plus the kerb gap
    const float lane = std::min(w.width < 5.4f ? 1.15f : 1.65f, half);
    const float open = gtamsNarrowQuay(w) ? std::min(gtamsOpenLane(w), half) : lane;
    // A canal street or a steeg is one way, and the test is not the raw width but whether moving
    // traffic can still get past: a kerb row of parked cars eats roughly 2.2 m of the corridor, and
    // two cars meeting need both lanes clear. Measure the lane left beside the parked row and make
    // the street one-way when it cannot carry two directions. This is how the real quays are signed,
    // and it is what stops two vehicles facing each other with nowhere to pass.
    const float parked = gtamsParkableQuay(w) && gtamsKerbRowFits(corW, gtamsQuayCarHalf(w.width)) ? 2.2f : 0.f;
    const bool oneWay = corW - parked < 6.5f;
    const std::vector<float> fwd = {oneWay ? 0.f : open};
    const std::vector<float> back = oneWay ? std::vector<float>{} : std::vector<float>{gtamsNarrowQuay(w) ? -open : lane};
    m.addRoad(w.name && w.name[0] ? w.name : "STREET", RK_STREET, line, w.width * .5f, fwd, back, w.kind == 3 ? 8.f : 6.f, a, b);
  }
  for (int i = 0; i < C01_WAYS_N; i++) {
    const GtamsWay &w = C01_WAYS[i];
    if (!gtamsCarriage(w.kind) || w.n < 2) continue;
    std::vector<vec3> line;
    line.reserve(w.n);
    for (int k = 0; k < w.n; k++) line.push_back({w.p[k].x, 0, w.p[k].y});
    float span = 0;
    for (int k = 0; k + 1 < w.n; k++) span += len(line[k + 1] - line[k]);
    if (span < 8.f) continue;
    const int a = nodeAt(line.front());
    const int b = nodeAt(line.back());
    if (a == b) continue;
    // The corridor is measured along the whole way, not once at its midpoint: a quay can be wide at
    // the middle and pinched at either end, and a single sample there signed the whole street as
    // two-way and put two cars face to face in the pinch. The narrowest stretch decides.
    float corW = 9.f;
    {
      corW = 1e9f;
      for (size_t q = 0; q + 1 < line.size(); q++) {
        vec3 d = line[q + 1] - line[q];
        float L = len(d);
        if (L < 1e-2f) continue;
        d = d * (1.f / L);
        for (float u = .2f; u < 1.f; u += .2f) {
          vec3 s = line[q] + d * (L * u);
          corW = std::min(corW, gtamsCorridor(s.x, s.z, -d.z, d.x));
        }
      }
      if (!(corW < 1e8f)) corW = 9.f;
    }
    const float half = std::max(1.2f, corW * .5f - 1.05f);  // 1.05 m: half a car body plus the kerb gap
    const float lane = std::min(w.width < 5.4f ? 1.15f : 1.65f, half);
    const float open = gtamsNarrowQuay(w) ? std::min(gtamsOpenLane(w), half) : lane;
    // A canal street or a steeg is one way, and the test is not the raw width but whether moving
    // traffic can still get past: a kerb row of parked cars eats roughly 2.2 m of the corridor, and
    // two cars meeting need both lanes clear. Measure the lane left beside the parked row and make
    // the street one-way when it cannot carry two directions. This is how the real quays are signed,
    // and it is what stops two vehicles facing each other with nowhere to pass.
    const float parked = gtamsParkableQuay(w) && gtamsKerbRowFits(corW, gtamsQuayCarHalf(w.width)) ? 2.2f : 0.f;
    const bool oneWay = corW - parked < 6.5f;
    const std::vector<float> fwd = {oneWay ? 0.f : open};
    const std::vector<float> back = oneWay ? std::vector<float>{} : std::vector<float>{gtamsNarrowQuay(w) ? -open : lane};
    m.addRoad(w.name && w.name[0] ? w.name : "STREET", RK_STREET, line, w.width * .5f, fwd, back, w.kind == 3 ? 8.f : 6.f, a, b);
  }
  for (int i = 0; i < C02_WAYS_N; i++) {
    const GtamsWay &w = C02_WAYS[i];
    if (!gtamsCarriage(w.kind) || w.n < 2) continue;
    std::vector<vec3> line;
    line.reserve(w.n);
    for (int k = 0; k < w.n; k++) line.push_back({w.p[k].x, 0, w.p[k].y});
    float span = 0;
    for (int k = 0; k + 1 < w.n; k++) span += len(line[k + 1] - line[k]);
    if (span < 8.f) continue;
    const int a = nodeAt(line.front());
    const int b = nodeAt(line.back());
    if (a == b) continue;
    // The corridor is measured along the whole way, not once at its midpoint: a quay can be wide at
    // the middle and pinched at either end, and a single sample there signed the whole street as
    // two-way and put two cars face to face in the pinch. The narrowest stretch decides.
    float corW = 9.f;
    {
      corW = 1e9f;
      for (size_t q = 0; q + 1 < line.size(); q++) {
        vec3 d = line[q + 1] - line[q];
        float L = len(d);
        if (L < 1e-2f) continue;
        d = d * (1.f / L);
        for (float u = .2f; u < 1.f; u += .2f) {
          vec3 s = line[q] + d * (L * u);
          corW = std::min(corW, gtamsCorridor(s.x, s.z, -d.z, d.x));
        }
      }
      if (!(corW < 1e8f)) corW = 9.f;
    }
    const float half = std::max(1.2f, corW * .5f - 1.05f);  // 1.05 m: half a car body plus the kerb gap
    const float lane = std::min(w.width < 5.4f ? 1.15f : 1.65f, half);
    const float open = gtamsNarrowQuay(w) ? std::min(gtamsOpenLane(w), half) : lane;
    // A canal street or a steeg is one way, and the test is not the raw width but whether moving
    // traffic can still get past: a kerb row of parked cars eats roughly 2.2 m of the corridor, and
    // two cars meeting need both lanes clear. Measure the lane left beside the parked row and make
    // the street one-way when it cannot carry two directions. This is how the real quays are signed,
    // and it is what stops two vehicles facing each other with nowhere to pass.
    const float parked = gtamsParkableQuay(w) && gtamsKerbRowFits(corW, gtamsQuayCarHalf(w.width)) ? 2.2f : 0.f;
    const bool oneWay = corW - parked < 6.5f;
    const std::vector<float> fwd = {oneWay ? 0.f : open};
    const std::vector<float> back = oneWay ? std::vector<float>{} : std::vector<float>{gtamsNarrowQuay(w) ? -open : lane};
    m.addRoad(w.name && w.name[0] ? w.name : "STREET", RK_STREET, line, w.width * .5f, fwd, back, w.kind == 3 ? 8.f : 6.f, a, b);
  }
  for (int i = 0; i < C03_WAYS_N; i++) {
    const GtamsWay &w = C03_WAYS[i];
    if (!gtamsCarriage(w.kind) || w.n < 2) continue;
    std::vector<vec3> line;
    line.reserve(w.n);
    for (int k = 0; k < w.n; k++) line.push_back({w.p[k].x, 0, w.p[k].y});
    float span = 0;
    for (int k = 0; k + 1 < w.n; k++) span += len(line[k + 1] - line[k]);
    if (span < 8.f) continue;
    const int a = nodeAt(line.front());
    const int b = nodeAt(line.back());
    if (a == b) continue;
    // The corridor is measured along the whole way, not once at its midpoint: a quay can be wide at
    // the middle and pinched at either end, and a single sample there signed the whole street as
    // two-way and put two cars face to face in the pinch. The narrowest stretch decides.
    float corW = 9.f;
    {
      corW = 1e9f;
      for (size_t q = 0; q + 1 < line.size(); q++) {
        vec3 d = line[q + 1] - line[q];
        float L = len(d);
        if (L < 1e-2f) continue;
        d = d * (1.f / L);
        for (float u = .2f; u < 1.f; u += .2f) {
          vec3 s = line[q] + d * (L * u);
          corW = std::min(corW, gtamsCorridor(s.x, s.z, -d.z, d.x));
        }
      }
      if (!(corW < 1e8f)) corW = 9.f;
    }
    const float half = std::max(1.2f, corW * .5f - 1.05f);  // 1.05 m: half a car body plus the kerb gap
    const float lane = std::min(w.width < 5.4f ? 1.15f : 1.65f, half);
    const float open = gtamsNarrowQuay(w) ? std::min(gtamsOpenLane(w), half) : lane;
    // A canal street or a steeg is one way, and the test is not the raw width but whether moving
    // traffic can still get past: a kerb row of parked cars eats roughly 2.2 m of the corridor, and
    // two cars meeting need both lanes clear. Measure the lane left beside the parked row and make
    // the street one-way when it cannot carry two directions. This is how the real quays are signed,
    // and it is what stops two vehicles facing each other with nowhere to pass.
    const float parked = gtamsParkableQuay(w) && gtamsKerbRowFits(corW, gtamsQuayCarHalf(w.width)) ? 2.2f : 0.f;
    const bool oneWay = corW - parked < 6.5f;
    const std::vector<float> fwd = {oneWay ? 0.f : open};
    const std::vector<float> back = oneWay ? std::vector<float>{} : std::vector<float>{gtamsNarrowQuay(w) ? -open : lane};
    m.addRoad(w.name && w.name[0] ? w.name : "STREET", RK_STREET, line, w.width * .5f, fwd, back, w.kind == 3 ? 8.f : 6.f, a, b);
  }
  for (int i = 0; i < C05_WAYS_N; i++) {
    const GtamsWay &w = C05_WAYS[i];
    if (!gtamsCarriage(w.kind) || w.n < 2) continue;
    std::vector<vec3> line;
    line.reserve(w.n);
    for (int k = 0; k < w.n; k++) line.push_back({w.p[k].x, 0, w.p[k].y});
    float span = 0;
    for (int k = 0; k + 1 < w.n; k++) span += len(line[k + 1] - line[k]);
    if (span < 8.f) continue;
    const int a = nodeAt(line.front());
    const int b = nodeAt(line.back());
    if (a == b) continue;
    // The corridor is measured along the whole way, not once at its midpoint: a quay can be wide at
    // the middle and pinched at either end, and a single sample there signed the whole street as
    // two-way and put two cars face to face in the pinch. The narrowest stretch decides.
    float corW = 9.f;
    {
      corW = 1e9f;
      for (size_t q = 0; q + 1 < line.size(); q++) {
        vec3 d = line[q + 1] - line[q];
        float L = len(d);
        if (L < 1e-2f) continue;
        d = d * (1.f / L);
        for (float u = .2f; u < 1.f; u += .2f) {
          vec3 s = line[q] + d * (L * u);
          corW = std::min(corW, gtamsCorridor(s.x, s.z, -d.z, d.x));
        }
      }
      if (!(corW < 1e8f)) corW = 9.f;
    }
    const float half = std::max(1.2f, corW * .5f - 1.05f);  // 1.05 m: half a car body plus the kerb gap
    const float lane = std::min(w.width < 5.4f ? 1.15f : 1.65f, half);
    const float open = gtamsNarrowQuay(w) ? std::min(gtamsOpenLane(w), half) : lane;
    // A canal street or a steeg is one way, and the test is not the raw width but whether moving
    // traffic can still get past: a kerb row of parked cars eats roughly 2.2 m of the corridor, and
    // two cars meeting need both lanes clear. Measure the lane left beside the parked row and make
    // the street one-way when it cannot carry two directions. This is how the real quays are signed,
    // and it is what stops two vehicles facing each other with nowhere to pass.
    const float parked = gtamsParkableQuay(w) && gtamsKerbRowFits(corW, gtamsQuayCarHalf(w.width)) ? 2.2f : 0.f;
    const bool oneWay = corW - parked < 6.5f;
    const std::vector<float> fwd = {oneWay ? 0.f : open};
    const std::vector<float> back = oneWay ? std::vector<float>{} : std::vector<float>{gtamsNarrowQuay(w) ? -open : lane};
    m.addRoad(w.name && w.name[0] ? w.name : "STREET", RK_STREET, line, w.width * .5f, fwd, back, w.kind == 3 ? 8.f : 6.f, a, b);
  }
  for (int i = 0; i < C04_WAYS_N; i++) {
    const GtamsWay &w = C04_WAYS[i];
    if (!gtamsCarriage(w.kind) || w.n < 2) continue;
    std::vector<vec3> line;
    line.reserve(w.n);
    for (int k = 0; k < w.n; k++) line.push_back({w.p[k].x, 0, w.p[k].y});
    float span = 0;
    for (int k = 0; k + 1 < w.n; k++) span += len(line[k + 1] - line[k]);
    if (span < 8.f) continue;
    const int a = nodeAt(line.front());
    const int b = nodeAt(line.back());
    if (a == b) continue;
    // The corridor is measured along the whole way, not once at its midpoint: a quay can be wide at
    // the middle and pinched at either end, and a single sample there signed the whole street as
    // two-way and put two cars face to face in the pinch. The narrowest stretch decides.
    float corW = 9.f;
    {
      corW = 1e9f;
      for (size_t q = 0; q + 1 < line.size(); q++) {
        vec3 d = line[q + 1] - line[q];
        float L = len(d);
        if (L < 1e-2f) continue;
        d = d * (1.f / L);
        for (float u = .2f; u < 1.f; u += .2f) {
          vec3 s = line[q] + d * (L * u);
          corW = std::min(corW, gtamsCorridor(s.x, s.z, -d.z, d.x));
        }
      }
      if (!(corW < 1e8f)) corW = 9.f;
    }
    const float half = std::max(1.2f, corW * .5f - 1.05f);  // 1.05 m: half a car body plus the kerb gap
    const float lane = std::min(w.width < 5.4f ? 1.15f : 1.65f, half);
    const float open = gtamsNarrowQuay(w) ? std::min(gtamsOpenLane(w), half) : lane;
    // A canal street or a steeg is one way, and the test is not the raw width but whether moving
    // traffic can still get past: a kerb row of parked cars eats roughly 2.2 m of the corridor, and
    // two cars meeting need both lanes clear. Measure the lane left beside the parked row and make
    // the street one-way when it cannot carry two directions. This is how the real quays are signed,
    // and it is what stops two vehicles facing each other with nowhere to pass.
    const float parked = gtamsParkableQuay(w) && gtamsKerbRowFits(corW, gtamsQuayCarHalf(w.width)) ? 2.2f : 0.f;
    const bool oneWay = corW - parked < 6.5f;
    const std::vector<float> fwd = {oneWay ? 0.f : open};
    const std::vector<float> back = oneWay ? std::vector<float>{} : std::vector<float>{gtamsNarrowQuay(w) ? -open : lane};
    m.addRoad(w.name && w.name[0] ? w.name : "STREET", RK_STREET, line, w.width * .5f, fwd, back, w.kind == 3 ? 8.f : 6.f, a, b);
  }
  for (int i = 0; i < C08_WAYS_N; i++) {
    const GtamsWay &w = C08_WAYS[i];
    if (!gtamsCarriage(w.kind) || w.n < 2) continue;
    std::vector<vec3> line;
    line.reserve(w.n);
    for (int k = 0; k < w.n; k++) line.push_back({w.p[k].x, 0, w.p[k].y});
    float span = 0;
    for (int k = 0; k + 1 < w.n; k++) span += len(line[k + 1] - line[k]);
    if (span < 8.f) continue;
    const int a = nodeAt(line.front());
    const int b = nodeAt(line.back());
    if (a == b) continue;
    // The corridor is measured along the whole way, not once at its midpoint: a quay can be wide at
    // the middle and pinched at either end, and a single sample there signed the whole street as
    // two-way and put two cars face to face in the pinch. The narrowest stretch decides.
    float corW = 9.f;
    {
      corW = 1e9f;
      for (size_t q = 0; q + 1 < line.size(); q++) {
        vec3 d = line[q + 1] - line[q];
        float L = len(d);
        if (L < 1e-2f) continue;
        d = d * (1.f / L);
        for (float u = .2f; u < 1.f; u += .2f) {
          vec3 s = line[q] + d * (L * u);
          corW = std::min(corW, gtamsCorridor(s.x, s.z, -d.z, d.x));
        }
      }
      if (!(corW < 1e8f)) corW = 9.f;
    }
    const float half = std::max(1.2f, corW * .5f - 1.05f);  // 1.05 m: half a car body plus the kerb gap
    const float lane = std::min(w.width < 5.4f ? 1.15f : 1.65f, half);
    const float open = gtamsNarrowQuay(w) ? std::min(gtamsOpenLane(w), half) : lane;
    // A canal street or a steeg is one way, and the test is not the raw width but whether moving
    // traffic can still get past: a kerb row of parked cars eats roughly 2.2 m of the corridor, and
    // two cars meeting need both lanes clear. Measure the lane left beside the parked row and make
    // the street one-way when it cannot carry two directions. This is how the real quays are signed,
    // and it is what stops two vehicles facing each other with nowhere to pass.
    const float parked = gtamsParkableQuay(w) && gtamsKerbRowFits(corW, gtamsQuayCarHalf(w.width)) ? 2.2f : 0.f;
    const bool oneWay = corW - parked < 6.5f;
    const std::vector<float> fwd = {oneWay ? 0.f : open};
    const std::vector<float> back = oneWay ? std::vector<float>{} : std::vector<float>{gtamsNarrowQuay(w) ? -open : lane};
    m.addRoad(w.name && w.name[0] ? w.name : "STREET", RK_STREET, line, w.width * .5f, fwd, back, w.kind == 3 ? 8.f : 6.f, a, b);
  }
  for (int i = 0; i < C09_WAYS_N; i++) {
    const GtamsWay &w = C09_WAYS[i];
    if (!gtamsCarriage(w.kind) || w.n < 2) continue;
    std::vector<vec3> line;
    line.reserve(w.n);
    for (int k = 0; k < w.n; k++) line.push_back({w.p[k].x, 0, w.p[k].y});
    float span = 0;
    for (int k = 0; k + 1 < w.n; k++) span += len(line[k + 1] - line[k]);
    if (span < 8.f) continue;
    const int a = nodeAt(line.front());
    const int b = nodeAt(line.back());
    if (a == b) continue;
    // The corridor is measured along the whole way, not once at its midpoint: a quay can be wide at
    // the middle and pinched at either end, and a single sample there signed the whole street as
    // two-way and put two cars face to face in the pinch. The narrowest stretch decides.
    float corW = 9.f;
    {
      corW = 1e9f;
      for (size_t q = 0; q + 1 < line.size(); q++) {
        vec3 d = line[q + 1] - line[q];
        float L = len(d);
        if (L < 1e-2f) continue;
        d = d * (1.f / L);
        for (float u = .2f; u < 1.f; u += .2f) {
          vec3 s = line[q] + d * (L * u);
          corW = std::min(corW, gtamsCorridor(s.x, s.z, -d.z, d.x));
        }
      }
      if (!(corW < 1e8f)) corW = 9.f;
    }
    const float half = std::max(1.2f, corW * .5f - 1.05f);  // 1.05 m: half a car body plus the kerb gap
    const float lane = std::min(w.width < 5.4f ? 1.15f : 1.65f, half);
    const float open = gtamsNarrowQuay(w) ? std::min(gtamsOpenLane(w), half) : lane;
    // A canal street or a steeg is one way, and the test is not the raw width but whether moving
    // traffic can still get past: a kerb row of parked cars eats roughly 2.2 m of the corridor, and
    // two cars meeting need both lanes clear. Measure the lane left beside the parked row and make
    // the street one-way when it cannot carry two directions. This is how the real quays are signed,
    // and it is what stops two vehicles facing each other with nowhere to pass.
    const float parked = gtamsParkableQuay(w) && gtamsKerbRowFits(corW, gtamsQuayCarHalf(w.width)) ? 2.2f : 0.f;
    const bool oneWay = corW - parked < 6.5f;
    const std::vector<float> fwd = {oneWay ? 0.f : open};
    const std::vector<float> back = oneWay ? std::vector<float>{} : std::vector<float>{gtamsNarrowQuay(w) ? -open : lane};
    m.addRoad(w.name && w.name[0] ? w.name : "STREET", RK_STREET, line, w.width * .5f, fwd, back, w.kind == 3 ? 8.f : 6.f, a, b);
  }
  for (int i = 0; i < C10_WAYS_N; i++) {
    const GtamsWay &w = C10_WAYS[i];
    if (!gtamsCarriage(w.kind) || w.n < 2) continue;
    std::vector<vec3> line;
    line.reserve(w.n);
    for (int k = 0; k < w.n; k++) line.push_back({w.p[k].x, 0, w.p[k].y});
    float span = 0;
    for (int k = 0; k + 1 < w.n; k++) span += len(line[k + 1] - line[k]);
    if (span < 8.f) continue;
    const int a = nodeAt(line.front());
    const int b = nodeAt(line.back());
    if (a == b) continue;
    // The corridor is measured along the whole way, not once at its midpoint: a quay can be wide at
    // the middle and pinched at either end, and a single sample there signed the whole street as
    // two-way and put two cars face to face in the pinch. The narrowest stretch decides.
    float corW = 9.f;
    {
      corW = 1e9f;
      for (size_t q = 0; q + 1 < line.size(); q++) {
        vec3 d = line[q + 1] - line[q];
        float L = len(d);
        if (L < 1e-2f) continue;
        d = d * (1.f / L);
        for (float u = .2f; u < 1.f; u += .2f) {
          vec3 s = line[q] + d * (L * u);
          corW = std::min(corW, gtamsCorridor(s.x, s.z, -d.z, d.x));
        }
      }
      if (!(corW < 1e8f)) corW = 9.f;
    }
    const float half = std::max(1.2f, corW * .5f - 1.05f);  // 1.05 m: half a car body plus the kerb gap
    const float lane = std::min(w.width < 5.4f ? 1.15f : 1.65f, half);
    const float open = gtamsNarrowQuay(w) ? std::min(gtamsOpenLane(w), half) : lane;
    // A canal street or a steeg is one way, and the test is not the raw width but whether moving
    // traffic can still get past: a kerb row of parked cars eats roughly 2.2 m of the corridor, and
    // two cars meeting need both lanes clear. Measure the lane left beside the parked row and make
    // the street one-way when it cannot carry two directions. This is how the real quays are signed,
    // and it is what stops two vehicles facing each other with nowhere to pass.
    const float parked = gtamsParkableQuay(w) && gtamsKerbRowFits(corW, gtamsQuayCarHalf(w.width)) ? 2.2f : 0.f;
    const bool oneWay = corW - parked < 6.5f;
    const std::vector<float> fwd = {oneWay ? 0.f : open};
    const std::vector<float> back = oneWay ? std::vector<float>{} : std::vector<float>{gtamsNarrowQuay(w) ? -open : lane};
    m.addRoad(w.name && w.name[0] ? w.name : "STREET", RK_STREET, line, w.width * .5f, fwd, back, w.kind == 3 ? 8.f : 6.f, a, b);
  }
  // Leftover Manhattan lookups still index this table. Point every slot at a real node.
  const int nS = m.node.empty() ? m.addNode({0, 0, 28}, 2, 2, false) : 0;
  for (auto &g : m.grid)
    for (int &v : g) v = nS;
  m.connect();
  m.bin.assign(RoadMap::BX * RoadMap::BZ, {});
  for (int id = 0; id < (int)m.lane.size(); id++) {
    int last = -1;
    const Lane &l = m.lane[id];
    for (float s = 0; s <= l.len + 6; s += 6) {
      vec3 p = m.at(id, s);
      int b = m.binOf(p.x, p.z);
      if (b >= 0 && b != last && std::find(m.bin[b].begin(), m.bin[b].end(), id) == m.bin[b].end()) m.bin[b].push_back(id);
      last = b;
    }
  }
}
