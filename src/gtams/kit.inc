  // ---- GTAMS A-01: bouwblok YA75, De Waag, and the Nieuwmarkt square ----
  void gtamsPoly(const vec2 *p, int n, Poly &out) const {
    out.assign(p, p + n);
  }
  void gtamsCap(const vec2 *p, const int tri[][3], int tn, float y, Finish top) {
    MB m = mb();
    m.st = top;
    for (int i = 0; i < tn; i++) {
      vec2 a = p[tri[i][0]], b = p[tri[i][1]], c = p[tri[i][2]];
      uint32_t i0 = m.vert({a.x, y, a.y}, {0, 1, 0}, {a.x, a.y});
      m.vert({b.x, y, b.y}, {0, 1, 0}, {b.x, b.y});
      m.vert({c.x, y, c.y}, {0, 1, 0}, {c.x, c.y});
      m.tri(i0, i0 + 1, i0 + 2);
    }
  }
  static float gtamsArea(const vec2 *p, int n) {
    float a = 0;
    for (int i = 0; i < n; i++) {
      vec2 q = p[i], r = p[(i + 1) % n];
      a += q.x * r.y - r.x * q.y;
    }
    return a;
  }
  // Wall family culls backfaces. Positive-area rings must be walked the other way so the outside face survives.
  void gtamsWalls(const vec2 *p, int n, float y0, float y1, Finish side) {
    MB m = mb();
    m.st = side;
    const bool flip = gtamsArea(p, n) > 0;
    for (int i = 0; i < n; i++) {
      vec2 a = p[i], b = p[(i + 1) % n];
      if (flip) std::swap(a, b);
      m.quad({a.x, y0, a.y}, {b.x, y0, b.y}, {b.x, y1, b.y}, {a.x, y1, a.y});
    }
  }
  void gtamsCollision(const vec2 *p, const int tri[][3], int tn, float y0, float y1) {
    for (int i = 0; i < tn; i++) {
      Poly q = {p[tri[i][0]], p[tri[i][1]], p[tri[i][2]]};
      solidPoly(q, y0, y1, SF_BRICK);
    }
  }
  void gtamsWindows(const vec2 *p, int n, float y0, float y1) {
    MB glass = mb();
    glass.st = S(0x1a2428, M_PANE, .18f, 0, 0);
    MB frame = mb();
    frame.st = S(0xe8e0d2, M_STONE, .55f, 0, .4f);
    for (int i = 0; i < n; i++) {
      vec2 a = p[i], b = p[(i + 1) % n];
      vec2 e = b - a;
      float L = len(e);
      if (L < 2.4f) continue;
      vec2 d = e * (1.f / L), nrm{d.y, -d.x};
      int count = std::max(1, (int)(L / 2.3f));
      for (int k = 0; k < count; k++) {
        float t = (k + .5f) / count;
        vec2 c = a + d * (L * t) + nrm * .04f;
        vec2 u = d * .42f, v = nrm * .02f;
        for (float y : {y0, y1}) {
          vec3 p0{c.x - u.x, y, c.y - u.y}, p1{c.x + u.x, y, c.y + u.y};
          vec3 p2{c.x + u.x, y + 1.55f, c.y + u.y}, p3{c.x - u.x, y + 1.55f, c.y - u.y};
          glass.quad(p0, p1, p2, p3);
          frame.quad(p0 + vec3{v.x, -.06f, v.y}, p1 + vec3{v.x, -.06f, v.y}, p2 + vec3{v.x, .06f, v.y}, p3 + vec3{v.x, .06f, v.y});
        }
      }
    }
  }
  void gtamsBagMesh() {
    auto emit = [&](const int tri[][3], int tn, Finish f) {
      MB m = mb();
      m.st = f;
      for (int i = 0; i < tn; i++) {
        vec3 a = GTAMS_WAAG_MESH[tri[i][0]], b = GTAMS_WAAG_MESH[tri[i][1]], c = GTAMS_WAAG_MESH[tri[i][2]];
        vec3 n = cross(b - a, c - a);
        float L = len(n);
        if (L < 1e-5f) continue;
        n = n * (1.f / L);
        uint32_t i0 = m.vert(a, n, {a.x + a.z, a.y});
        m.vert(b, n, {b.x + b.z, b.y});
        m.vert(c, n, {c.x + c.z, c.y});
        m.tri(i0, i0 + 1, i0 + 2);
      }
    };
    emit(GTAMS_WAAG_ROOFTRI, GTAMS_WAAG_ROOFTRI_N, S(0x3a3d44, M_ROOF, .7f));
  }
  void gtamsHallWindows() {
    MB glass = mb();
    glass.st = S(0x1a2428, M_PANE, .18f, 0, 0);
    MB frame = mb();
    frame.st = S(0xe8e0d2, M_STONE, .55f, 0, .4f);
    for (int i = 0; i < GTAMS_WAAG_N; i++) {
      vec2 a = GTAMS_WAAG[i], b = GTAMS_WAAG[(i + 1) % GTAMS_WAAG_N];
      vec2 e = b - a;
      float L = len(e);
      if (L < 2.4f) continue;
      vec2 mid = (a + b) * .5f;
      bool tower = false;
      for (int t = 0; t < GTAMS_TOWERS_N; t++)
        if (len(mid - vec2{GTAMS_TOWERS[t].x, GTAMS_TOWERS[t].z}) < GTAMS_TOWERS[t].r + .55f) tower = true;
      if (tower) continue;
      vec2 d = e * (1.f / L), nrm{d.y, -d.x};
      int count = std::max(1, (int)(L / 2.3f));
      for (int k = 0; k < count; k++) {
        float t = (k + .5f) / count;
        vec2 c = a + d * (L * t) + nrm * .06f;
        vec2 u = d * .42f, v = nrm * .02f;
        for (float y : {1.7f, 5.3f}) {
          vec3 p0{c.x - u.x, y, c.y - u.y}, p1{c.x + u.x, y, c.y + u.y};
          vec3 p2{c.x + u.x, y + 1.55f, c.y + u.y}, p3{c.x - u.x, y + 1.55f, c.y - u.y};
          glass.quad(p0, p1, p2, p3);
          frame.quad(p0 + vec3{v.x, -.06f, v.y}, p1 + vec3{v.x, -.06f, v.y}, p2 + vec3{v.x, .06f, v.y}, p3 + vec3{v.x, .06f, v.y});
        }
      }
    }
  }
  void gtamsTower(const GtamsTower &t, bool fine) {
    MB m = mb();
    const float shaft = std::max(GTAMS_WAAG_EAVE + 1.4f, t.tip - 5.4f);
    m.st = S(0x8a5a42, M_BRICK, .88f);
    m.cyl({t.x, 0, t.z}, {t.x, shaft, t.z}, t.r, t.r * .96f, fine ? 16 : 10);
    m.st = S(0xd9d0c2, M_STONE, .62f, 0, .5f);
    m.cyl({t.x, shaft - .18f, t.z}, {t.x, shaft + .12f, t.z}, t.r + .08f, t.r + .08f, fine ? 16 : 10);
    m.st = S(0x3a3d44, M_ROOF, .7f);
    m.cyl({t.x, shaft, t.z}, {t.x, t.tip, t.z}, t.r + .12f, .08f, fine ? 16 : 10);
    if (fine) {
      solid(SOL_CYL, {t.x, 0, t.z}, {t.r, 0, t.r}, 0, 0, shaft, shaft, SF_BRICK);
      lights.push_back({{t.x, shaft * .55f, t.z}, rgb(0xffc48a), 7.f, .35f});
    }
  }
  void gtamsWaag(bool fine) {
    // Closed exterior shell first. The hall is not an interior yet, so every outer wall stays solid.
    // Brick starts where the stone base ends: the two used to be coplanar over 0..1.15 m and
    // z-flickered into a white flickering footer band.
    gtamsWalls(GTAMS_WAAG, GTAMS_WAAG_N, 1.15f, GTAMS_WAAG_EAVE, S(0x8d5b43, M_BRICK, .9f));
    gtamsWalls(GTAMS_WAAG, GTAMS_WAAG_N, 0, 1.15f, S(0xcfc6b6, M_STONE, .7f, 0, .45f));
    gtamsBagMesh();
    for (int i = 0; i < GTAMS_TOWERS_N; i++) gtamsTower(GTAMS_TOWERS[i], fine);
    if (fine) {
      gtamsHallWindows();
      gtamsCollision(GTAMS_WAAG, GTAMS_WAAG_TRI, GTAMS_WAAG_TRI_N, 0, GTAMS_WAAG_PEAK);
      for (int i = 0; i < GTAMS_TOWERS_N; i++) {
        const GtamsTower &t = GTAMS_TOWERS[i];
        solid(SOL_CYL, {t.x, 0, t.z}, {t.r, 0, t.r}, 0, 0, t.tip, t.tip, SF_BRICK);
        lights.push_back({{t.x, t.tip * .45f, t.z}, rgb(0xffc48a), 7.f, .35f});
      }
    }
    // Restaurant canopy and sign removed: they read as stray sign blocks and a flickering white
    // footer stuck to the monument, and they do not belong on the Waag. Only the brick shell,
    // stone base, roof, towers, windows and collision remain.
  }
  void gtamsWaterPoly(const vec2 *p, int n) {
    MB m = mb();
    m.st = S(0x2a4a50, M_RIVER, .05f, 0, .3f);
    vec2 c{0, 0};
    for (int i = 0; i < n; i++) c = c + p[i];
    c = c * (1.f / n);
    for (int i = 0; i < n; i++) {
      vec2 a = p[i], b = p[(i + 1) % n];
      uint32_t i0 = m.vert({c.x, WATER_Y, c.y}, {0, 1, 0}, {c.x, c.y});
      m.vert({a.x, WATER_Y, a.y}, {0, 1, 0}, {a.x, a.y});
      m.vert({b.x, WATER_Y, b.y}, {0, 1, 0}, {b.x, b.y});
      m.tri(i0, i0 + 1, i0 + 2);
    }
    gtamsQuayRing(p, n, !farView);
  }
  // Quay walls are seen from the street and from the water. One winding is culled from one of those sides.
  void gtamsQuayRing(const vec2 *p, int n, bool solidOn) {
    MB wall = mb();
    wall.st = S(0x6d4336, M_BRICK, .88f);
    MB cope = mb();
    cope.st = S(0xb7b0a4, M_STONE, .72f, 0, .35f);
    const bool flip = gtamsArea(p, n) > 0;
    for (int i = 0; i < n; i++) {
      vec2 a = p[i], b = p[(i + 1) % n];
      if (flip) std::swap(a, b);
      vec3 a0{a.x, GTAMS_CANAL_BED, a.y}, b0{b.x, GTAMS_CANAL_BED, b.y}, b1{b.x, .18f, b.y}, a1{a.x, .18f, a.y};
      wall.quad(a0, b0, b1, a1);
      wall.quad(b0, a0, a1, b1);
      vec2 d = b - a;
      float L = len(d);
      if (L < .2f) continue;
      vec2 t = d * (1.f / L), outv{t.y, -t.x};
      vec2 mid = (a + b) * .5f;
      if (gtamsInWaterPoly(mid.x + outv.x * .4f, mid.y + outv.y * .4f)) outv = outv * -1.f;
      vec2 ia = a - outv * .02f, ib = b - outv * .02f, oa = a + outv * .28f, ob = b + outv * .28f;
      cope.quad({ia.x, .20f, ia.y}, {ib.x, .20f, ib.y}, {ob.x, .20f, ob.y}, {oa.x, .20f, oa.y});
      cope.quad({oa.x, .20f, oa.y}, {ob.x, .20f, ob.y}, {ib.x, .20f, ib.y}, {ia.x, .20f, ia.y});
      const bool bridge = gtamsOnBridge(mid.x, mid.y);
      const bool climbable = gtamsCanalClimbable(mid.x - outv.x * .9f, mid.y - outv.y * .9f);
      bool ladder = false;
      if (!bridge && climbable && L >= 4.f) {
        float walked = i == 0 ? 8.f : 0.f;
        for (float s = walked; s < L - 2.f; s += 22.f)
          if (fabsf(L * .5f - s) < 1.3f) ladder = true;
      }
      if (!bridge && !ladder) {
        MB rail = mb();
        rail.st = S(0x1c3a24, M_METAL, .42f);
        vec2 ra = a + outv * .16f, rb = b + outv * .16f;
        rail.cyl({ra.x, .22f, ra.y}, {ra.x, 1.02f, ra.y}, .035f, .035f, 6);
        rail.cyl({ra.x, .98f, ra.y}, {rb.x, .98f, rb.y}, .03f, .03f, 6);
        rail.cyl({ra.x, .58f, ra.y}, {rb.x, .58f, rb.y}, .024f, .024f, 6);
      }
      if (!solidOn || bridge || ladder || L < 1.2f) continue;
      vec2 c = mid + outv * .08f;
      float yaw = atan2f(t.y, t.x);
      // Tall enough that a walk stops at the quay. A jump can still clear it into the canal.
      solid(SOL_BOX, {c.x, 0, c.y}, {L * .5f, 0, .18f}, yaw, GTAMS_CANAL_BED, 1.02f, 1.02f, SF_BRICK, true);
    }
  }
  void gtamsCanalExits(float x0, float x1, float z0, float z1) {
    auto exits = [&](const vec2 *p, int n) {
      float walked = 8.f;
      const bool flip = gtamsArea(p, n) > 0;
      for (int i = 0; i < n; i++) {
        vec2 a = p[i], b = p[(i + 1) % n], d = b - a;
        float L = len(d);
        if (L < 4.f) continue;
        vec2 t = d * (1.f / L), outv = flip ? vec2{t.y, -t.x} : vec2{-t.y, t.x};
        for (float s = walked; s < L - 2.f; s += 22.f) {
          vec2 edge = a + t * s;
          if (edge.x < x0 || edge.x >= x1 || edge.y < z0 || edge.y >= z1) continue;
          if (gtamsOnBridge(edge.x, edge.y)) continue;
          vec2 land = edge + outv * .7f;
          if (gtamsInWater(land.x, land.y) || gtamsInsideMass(land.x, land.y)) {
            outv = outv * -1.f;
            land = edge + outv * .7f;
          }
          if (gtamsInWater(land.x, land.y) || gtamsInsideMass(land.x, land.y)) continue;
          vec2 foot = edge - outv * .42f;
          if (!gtamsCanalClimbable(foot.x, foot.y)) continue;
          float yaw = atan2f(-outv.y, -outv.x);
          ladder({foot.x, WATER_Y, foot.y}, yaw, -WATER_Y + .18f);
        }
        walked = 0;
      }
    };
    exits(GTAMS_GELDERSEKADE, GTAMS_GELDERSEKADE_N);
    exits(GTAMS_KLOVENIERSBURGWAL, GTAMS_KLOVENIERSBURGWAL_N);
    for (int i = 0; i < GTAMS_WATERS_N; i++) exits(GTAMS_WATERS[i].p, GTAMS_WATERS[i].n);
  }
  void gtamsGround(float x0, float x1, float z0, float z1, bool fine) {
    MB m = mb();
    auto wet = [](float x, float z) { return gtamsInWater(x, z) || (gtamsOnBridge(x, z) && gtamsInWaterPoly(x, z)); };
    auto cell = [&](float x, float z, float x2, float z2) {
      float mx = (x + x2) * .5f, mz = (z + z2) * .5f;
      if (wet(mx, mz)) {
        m.st = S(0x3a332c, M_STONE, .9f);
        m.quad({x, GTAMS_CANAL_BED, z2}, {x2, GTAMS_CANAL_BED, z2}, {x2, GTAMS_CANAL_BED, z}, {x, GTAMS_CANAL_BED, z});
        return;
      }
      const bool square = gtamsOnSquare(mx, mz);
      m.st = square ? S(0x6d5648, M_PAVER, .86f) : S(0x6e6860, M_STONE, .88f);
      const float y = square ? .02f : 0.f;
      m.quad({x, y, z2}, {x2, y, z2}, {x2, y, z}, {x, y, z});
      if (gtamsWaterGap(mx, mz) < 2.4f) m.quad({x, y, z}, {x2, y, z}, {x2, y, z2}, {x, y, z2});
    };
    const float step = fine ? 2.f : 6.f;
    for (float z = z0; z < z1; z += step)
      for (float x = x0; x < x1; x += step) {
        float x2 = std::min(x + step, x1), z2 = std::min(z + step, z1);
        float mx = (x + x2) * .5f, mz = (z + z2) * .5f;
        bool bank = gtamsWaterGap(mx, mz) < step * 1.2f || wet(x, z) != wet(x2, z2) || wet(x, z2) != wet(x2, z);
        if (fine && bank) {
          const float sub = .5f;
          for (float sz = z; sz < z2 - .01f; sz += sub)
            for (float sx = x; sx < x2 - .01f; sx += sub)
              cell(sx, sz, std::min(sx + sub, x2), std::min(sz + sub, z2));
        } else
          cell(x, z, x2, z2);
      }
  }
  static bool gtamsHitsTile(const vec2 *p, int n, float x0, float x1, float z0, float z1) {
    float minx = 1e9f, maxx = -1e9f, minz = 1e9f, maxz = -1e9f;
    for (int i = 0; i < n; i++) {
      minx = std::min(minx, p[i].x);
      maxx = std::max(maxx, p[i].x);
      minz = std::min(minz, p[i].y);
      maxz = std::max(maxz, p[i].y);
    }
    return maxx >= x0 - 8 && minx < x1 + 8 && maxz >= z0 - 8 && minz < z1 + 8;
  }
  void gtamsFlatQuad(MB &m, vec2 a, vec2 b, vec2 c, vec2 d, float y, bool faceUp) {
    vec3 A{a.x, y, a.y}, B{b.x, y, b.y}, C{c.x, y, c.y}, D{d.x, y, d.y};
    float ny = cross(B - A, C - A).y;
    if (faceUp ? ny < 0 : ny > 0) m.quad(A, D, C, B);
    else m.quad(A, B, C, D);
  }
  static bool gtamsClipSeg(vec2 &a, vec2 &b, float x0, float x1, float z0, float z1) {
    float dx = b.x - a.x, dz = b.y - a.y, t0 = 0, t1 = 1;
    auto edge = [&](float p, float q) {
      if (fabsf(p) < 1e-8f) return q >= 0;
      float r = q / p;
      if (p < 0) {
        if (r > t1) return false;
        if (r > t0) t0 = r;
      } else {
        if (r < t0) return false;
        if (r < t1) t1 = r;
      }
      return true;
    };
    if (!edge(-dx, a.x - x0) || !edge(dx, x1 - a.x) || !edge(-dz, a.y - z0) || !edge(dz, z1 - a.y)) return false;
    vec2 A = a, B = b;
    a = {A.x + t0 * dx, A.y + t0 * dz};
    b = {A.x + t1 * dx, A.y + t1 * dz};
    return len(b - a) > .05f;
  }
  void gtamsRibbonSeg(MB &m, vec2 a, vec2 b, float width, float offset, float y) {
    vec2 d = b - a;
    float L = len(d);
    if (L < .15f) return;
    vec2 t = d * (1.f / L), nrm{-t.y, t.x};
    vec2 c0 = a + nrm * offset, c1 = b + nrm * offset;
    vec2 l0 = c0 + nrm * (width * .5f), r0 = c0 - nrm * (width * .5f);
    vec2 l1 = c1 + nrm * (width * .5f), r1 = c1 - nrm * (width * .5f);
    gtamsFlatQuad(m, l0, l1, r1, r0, y, true);
  }
  void gtamsRibbon(const vec2 *p, int n, float width, float offset, float y, Finish fin) {
    MB m = mb();
    m.st = fin;
    for (int i = 0; i + 1 < n; i++) gtamsRibbonSeg(m, p[i], p[i + 1], width, offset, y);
  }
  void gtamsBikeRacks(float x0, float x1, float z0, float z1) {
    // A fietsnietje is 1.9 m long with its solid box. Small alleys and steegjes keep it out:
    // racks stand only on a pavement wide enough to walk past, never inside a narrow way.
    int placed = 0;
    auto row = [&](const GtamsWay *ways, int n) {
      for (int i = 0; i < n && placed < 16; i++) {
        const GtamsWay &w = ways[i];
        if (w.kind != 2 || w.width < 3.2f || !gtamsHitsTile(w.p, w.n, x0, x1, z0, z1)) continue;
        float walked = 0;
        for (int k = 0; k + 1 < w.n && placed < 16; k++) {
          vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
          float L = len(d);
          if (L < 1.2f) continue;
          vec2 t = d * (1.f / L), nrm{-t.y, t.x};
          walked += L;
          if (walked < 5.5f) continue;
          walked = 0;
          vec2 c = (a + b) * .5f + nrm * w.offset;
          if (c.x < x0 || c.x >= x1 || c.y < z0 || c.y >= z1) continue;
          if (gtamsInWater(c.x, c.y) || gtamsOnBridge(c.x, c.y)) continue;
          if (gtamsOnSquare(c.x, c.y) && len(c) < 16.f) continue;
          if (gtamsInsideMass(c.x, c.y)) continue;
          if (!gtamsAside(&c.x, &c.y, .55f)) continue;
          if (gtamsNarrowNear(c.x, c.y)) continue;  // its box would block a narrow alley branching off here
          gtamsNietjes({c.x, c.y}, atan2f(t.y, t.x), true);
          placed++;
        }
      }
    };
    row(GTAMS_WAYS, GTAMS_WAYS_N);
    row(C01_WAYS, C01_WAYS_N);
    row(C02_WAYS, C02_WAYS_N);
    row(C03_WAYS, C03_WAYS_N);
    row(C05_WAYS, C05_WAYS_N);
    row(C04_WAYS, C04_WAYS_N);
    row(C08_WAYS, C08_WAYS_N);
    row(C09_WAYS, C09_WAYS_N);
    row(C10_WAYS, C10_WAYS_N);
  }
  void gtamsWays(float x0, float x1, float z0, float z1) {
    const float pad = 1.2f;
    for (int i = 0; i < GTAMS_WAYS_N; i++) {
      const GtamsWay &w = GTAMS_WAYS[i];
      if (!gtamsHitsTile(w.p, w.n, x0, x1, z0, z1)) continue;
      Finish fin = w.kind == 1   ? S(0xc4161c, M_ASPHALT, .58f)
                   : w.kind == 2 ? S(0x8d5346, M_PAVER, .9f)
                   : w.kind == 3 ? S(0x2c2e32, M_ASPHALT, .86f)
                                 : S(0x8e4638, M_PAVER, .92f);
      float y = w.kind == 1 ? .050f : w.kind == 2 ? .068f : w.kind == 3 ? .040f : .038f;
      MB m = mb();
      m.st = fin;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1];
        if (!gtamsClipSeg(a, b, x0 - pad, x1 + pad, z0 - pad, z1 + pad)) continue;
        float ry = y, by = 0;
        vec2 mid = (a + b) * .5f;
        if (gtamsOnBridge(mid.x, mid.y, &by)) ry = by + .02f;
        else if (gtamsInWaterPoly(mid.x, mid.y) || gtamsInWaterPoly(a.x, a.y) || gtamsInWaterPoly(b.x, b.y)) continue;
        gtamsRibbonSeg(m, a, b, w.width, w.offset, ry);
        if (w.kind == 1) {
          float side = w.offset >= 0 ? 1.f : -1.f;
          if (fabsf(w.offset) < .01f) side = 1.f;
          m.st = S(0xcfc6b8, M_STONE, .7f);
          gtamsRibbonSeg(m, a, b, .16f, w.offset + side * (w.width * .5f + .08f), .074f);
          m.st = fin;
        }
      }
    }
  }
  void gtamsWaterMesh(const vec2 *p, int n, const int tri[][3], int tn) {
    MB m = mb();
    m.st = S(0x2a4a50, M_RIVER, .05f, 0, .3f);
    for (int i = 0; i < tn; i++) {
      vec2 a = p[tri[i][0]], b = p[tri[i][1]], c = p[tri[i][2]];
      uint32_t i0 = m.vert({a.x, WATER_Y, a.y}, {0, 1, 0}, {a.x, a.y});
      m.vert({b.x, WATER_Y, b.y}, {0, 1, 0}, {b.x, b.y});
      m.vert({c.x, WATER_Y, c.y}, {0, 1, 0}, {c.x, c.y});
      m.tri(i0, i0 + 1, i0 + 2);
    }
    gtamsQuayRing(p, n, true);
  }
  void gtamsWaters(float x0, float x1, float z0, float z1) {
    for (int i = 0; i < GTAMS_WATERS_N; i++) {
      const GtamsWater &w = GTAMS_WATERS[i];
      if (!gtamsHitsTile(w.p, w.n, x0, x1, z0, z1)) continue;
      gtamsWaterMesh(w.p, w.n, w.tri, w.tn);
    }
  }
  void gtamsBridges(float x0, float x1, float z0, float z1, bool fine) {
    auto face = [](MB &m, vec3 A, vec3 B, vec3 C, vec3 D, bool up) {
      float ny = cross(B - A, C - A).y;
      if (up ? ny < 0 : ny > 0) m.quad(A, D, C, B);
      else m.quad(A, B, C, D);
    };
    for (int i = 0; i < GTAMS_BRIDGES_N; i++) {
      const GtamsBridge &b = GTAMS_BRIDGES[i];
      if (!gtamsHitsTile(b.p, b.n, x0, x1, z0, z1)) continue;
      MB deck = mb(), brick = mb(), cope = mb(), rail = mb();
      deck.st = S(0x8e4638, M_PAVER, .88f);
      brick.st = S(0x7a4638, M_BRICK, .86f);
      cope.st = S(0xc4bbae, M_STONE, .7f, 0, .3f);
      rail.st = S(0x1c3a24, M_METAL, .42f);
      float span = gtamsBridgeSpan(b), walked = 0;
      for (int k = 0; k + 1 < b.n; k++) {
        vec2 a = b.p[k], c = b.p[k + 1], d = c - a;
        float L = len(d);
        if (L < .2f) {
          walked += L;
          continue;
        }
        int steps = std::max(2, (int)ceilf(L / 1.15f));
        vec2 t = d * (1.f / L), n{-t.y, t.x};
        float hw = b.width * .5f;
        for (int s = 0; s < steps; s++) {
          float t0 = (float)s / steps, t1 = (float)(s + 1) / steps;
          vec2 p0 = a + d * t0, p1 = a + d * t1;
          float u0 = sat((walked + L * t0) / span), u1 = sat((walked + L * t1) / span);
          float y0 = gtamsBridgeDeckY(b, u0), y1 = gtamsBridgeDeckY(b, u1);
          float s0 = gtamsBridgeSoffitY(b, u0), s1 = gtamsBridgeSoffitY(b, u1);
          vec2 l0 = p0 + n * hw, r0 = p0 - n * hw, l1 = p1 + n * hw, r1 = p1 - n * hw;
          face(deck, {l0.x, y0, l0.y}, {l1.x, y1, l1.y}, {r1.x, y1, r1.y}, {r0.x, y0, r0.y}, true);
          face(brick, {l0.x, s0, l0.y}, {r0.x, s0, r0.y}, {r1.x, s1, r1.y}, {l1.x, s1, l1.y}, false);
          brick.quad({l0.x, s0, l0.y}, {l0.x, y0, l0.y}, {l1.x, y1, l1.y}, {l1.x, s1, l1.y});
          brick.quad({l1.x, s1, l1.y}, {l1.x, y1, l1.y}, {l0.x, y0, l0.y}, {l0.x, s0, l0.y});
          brick.quad({r0.x, y0, r0.y}, {r0.x, s0, r0.y}, {r1.x, s1, r1.y}, {r1.x, y1, r1.y});
          brick.quad({r1.x, y1, r1.y}, {r1.x, s1, r1.y}, {r0.x, s0, r0.y}, {r0.x, y0, r0.y});
          vec2 cl0 = p0 + n * (hw + .08f), cr0 = p0 - n * (hw + .08f), cl1 = p1 + n * (hw + .08f), cr1 = p1 - n * (hw + .08f);
          face(cope, {l0.x, y0 + .04f, l0.y}, {l1.x, y1 + .04f, l1.y}, {cl1.x, y1 + .04f, cl1.y}, {cl0.x, y0 + .04f, cl0.y}, true);
          face(cope, {cr0.x, y0 + .04f, cr0.y}, {cr1.x, y1 + .04f, cr1.y}, {r1.x, y1 + .04f, r1.y}, {r0.x, y0 + .04f, r0.y}, true);
          if (fine) {
            rail.cyl({cl0.x, y0 + .92f, cl0.y}, {cl1.x, y1 + .92f, cl1.y}, .035f, .035f, 6);
            rail.cyl({cl0.x, y0 + .52f, cl0.y}, {cl1.x, y1 + .52f, cl1.y}, .028f, .028f, 6);
            rail.cyl({cr0.x, y0 + .92f, cr0.y}, {cr1.x, y1 + .92f, cr1.y}, .035f, .035f, 6);
            rail.cyl({cr0.x, y0 + .52f, cr0.y}, {cr1.x, y1 + .52f, cr1.y}, .028f, .028f, 6);
            rail.cyl({cl0.x, y0, cl0.y}, {cl0.x, y0 + .96f, cl0.y}, .038f, .038f, 6);
            rail.cyl({cr0.x, y0, cr0.y}, {cr0.x, y0 + .96f, cr0.y}, .038f, .038f, 6);
          }
        }
        walked += L;
      }
    }
  }
  void gtamsMasses(float x0, float x1, float z0, float z1, bool fine) {
    static const unsigned brick[] = {0x8d5b43, 0x7a4638, 0x9a6248, 0x6e4034, 0xa56a4c, 0x84503c, 0x734838};
    for (int i = 0; i < GTAMS_MASSES_N; i++) {
      const GtamsMass &b = GTAMS_MASSES[i];
      const bool owner = b.cx >= x0 && b.cx < x1 && b.cz >= z0 && b.cz < z1;
      // Each tile draws only the shell that crosses it, so a building on a tile edge
      // stays closed without stacking the same wall twice.
      if (!owner && !gtamsHitsTile(b.p, b.n, x0, x1, z0, z1)) continue;
      unsigned col = brick[b.seed % 7];
      const float seam = .04f;
      const bool flip = gtamsArea(b.p, b.n) > 0;
      MB wall = mb();
      wall.st = S(col, M_BRICK, .9f);
      MB face = mb();
      face.st = S(col, M_FACADE, .9f, 0, (b.seed % 5) / 8.f);
      float u = 0;
      vec2 centre{b.cx, b.cz};
      for (int e = 0; e < b.n; e++) {
        vec2 a = b.p[e], c = b.p[(e + 1) % b.n];
        float full = len(c - a);
        vec2 rawA = a, rawC = c;
        if (!gtamsClipSeg(a, c, x0 - seam, x1 + seam, z0 - seam, z1 + seam)) {
          u += full;
          continue;
        }
        vec2 wa = a, wc = c;
        if (flip) std::swap(wa, wc);
        wall.quad({wa.x, 0, wa.y}, {wc.x, 0, wc.y}, {wc.x, b.h, wc.y}, {wa.x, b.h, wa.y});
        vec2 mid = (rawA + rawC) * .5f, out = mid - centre;
        float ol = len(out);
        if (ol > 1e-4f) out = out * (.04f / ol);
        vec2 fa = a + out, fc = c + out;
        if (flip) std::swap(fa, fc);
        float L = len(fc - fa);
        if (L >= .2f) {
          float u0 = u + len(a - rawA);
          face.quadUV({fa.x, .15f, fa.y}, {fc.x, .15f, fc.y}, {fc.x, b.h - .2f, fc.y}, {fa.x, b.h - .2f, fa.y}, {u0, 0, u0 + L, b.h});
        }
        u += full;
      }
      MB roof = mb();
      roof.st = S(0x3a3d44, M_ROOF, .72f);
      for (int t = 0; t < b.tn; t++) {
        vec2 poly[8] = {b.p[b.tri[t][0]], b.p[b.tri[t][1]], b.p[b.tri[t][2]]};
        int pn = 3;
        auto cut = [&](int axis, float edge, bool keepGreater) {
          vec2 outp[8];
          int on = 0;
          for (int i = 0; i < pn; i++) {
            vec2 p = poly[i], q = poly[(i + 1) % pn];
            float pv = axis ? p.y : p.x, qv = axis ? q.y : q.x;
            bool pin = keepGreater ? pv >= edge : pv <= edge;
            bool qin = keepGreater ? qv >= edge : qv <= edge;
            if (pin && on < 8) outp[on++] = p;
            if (pin != qin && on < 8) {
              float den = qv - pv;
              float s = fabsf(den) < 1e-6f ? 0 : (edge - pv) / den;
              outp[on++] = p + (q - p) * s;
            }
          }
          pn = on;
          for (int i = 0; i < pn; i++) poly[i] = outp[i];
        };
        cut(0, x0 - seam, true);
        cut(0, x1 + seam, false);
        cut(1, z0 - seam, true);
        cut(1, z1 + seam, false);
        for (int i = 1; i + 1 < pn; i++) {
          uint32_t i0 = roof.vert({poly[0].x, b.h, poly[0].y}, {0, 1, 0}, {poly[0].x, poly[0].y});
          roof.vert({poly[i].x, b.h, poly[i].y}, {0, 1, 0}, {poly[i].x, poly[i].y});
          roof.vert({poly[i + 1].x, b.h, poly[i + 1].y}, {0, 1, 0}, {poly[i + 1].x, poly[i + 1].y});
          roof.tri(i0, i0 + 1, i0 + 2);
        }
      }
      if (fine && owner) gtamsCollision(b.p, b.tri, b.tn, 0, b.h);
    }
  }
  void gtamsBaseline(float x0, float x1, float z0, float z1, bool fine) {
    gtamsWays(x0, x1, z0, z1);
    gtamsWaters(x0, x1, z0, z1);
    gtamsBridges(x0, x1, z0, z1, fine);
    gtamsMasses(x0, x1, z0, z1, fine);
  }
  // Unique A-01 meshes and collision live on the tile that contains the spawn, so neighbouring tiles do not restack the Waag.
  static bool gtamsOwnerTile(float x0, float x1, float z0, float z1) {
    return GTAMS_SPAWN.x >= x0 && GTAMS_SPAWN.x < x1 && GTAMS_SPAWN.z >= z0 && GTAMS_SPAWN.z < z1;
  }
  // The named board of the real coffeeshop closest to a street point, -1 when none is close.
  int gtamsCoffeeFasciaAt(float x, float z) {
    fascias();  // makes sure the named boards exist
    int best = -1;
    float bd = 13.f * 13.f;
    for (int i = 0; i < GTAMS_SHOPS_N; i++) {
      if (gtamsCoffeeOf[i] < 0) continue;
      float dx = GTAMS_SHOPS[i].x - x, dz = GTAMS_SHOPS[i].z - z;
      float d = dx * dx + dz * dz;
      if (d < bd) {
        bd = d;
        best = gtamsCoffeeOf[i];
      }
    }
    return best;
  }
  // Sanity check: is this wall point already spoken for by a branded retail front? Branded fronts
  // (the real businesses) own their walls; the random block fronts below must not double-allocate
  // the same fascia, which z-fights into two overlapping signs. Deterministic, so tile builds on
  // worker threads stay race-free and order-independent.
  static bool gtamsRetailOwnsWall(float x, float z) {
    for (int i = 0; i < GTAMS_RETAIL_N; i++) {
      const GtamsRetail &s = GTAMS_RETAIL[i];
      if (s.status != 0) continue;
      if (gtamsRetailFascia(s.brand) < 0) continue;
      float dx = s.x - x, dz = s.z - z;
      if (dx * dx + dz * dz < 16.f) return true;  // within 4 m of a branded front's anchor
    }
    return false;
  }
  void gtamsShops(float x0, float x1, float z0, float z1) {
    int fasN = (int)fascias().size();
    // Named coffeeshop boards live past gtamsFasciaBase; random block fronts must never pick one,
    // a shop name belongs to one accurate address only.
    if (gtamsFasciaBase >= 0) fasN = gtamsFasciaBase;
    int placed = 0;
    // OSM splits a block into several masses that can SHARE a wall segment. Without this check
    // each mass drops its own storefront on the shared wall and the two fascias z-fight into a
    // flickering double sign. Function-local and loop-order fixed: deterministic and thread-safe.
    std::vector<std::pair<float, float>> taken;
    auto spotTaken = [&](float x, float z) {
      for (auto &s : taken)
        if (fabsf(s.first - x) < 3.5f && fabsf(s.second - z) < 3.5f) return true;
      return false;
    };
    // A shop module is a deep piece of joinery: pilasters, a fascia band, a door recess. It only
    // belongs on a street wide enough to take it. Narrow alleys and stegen are houses: plain
    // brick, door, window, no storefront. The corridor gate keeps fronts off those walls.
    const float shopCorridorMin = 6.2f;
    for (int i = 0; i < GTAMS_MASSES_N && placed < 10; i++) {
      const GtamsMass &b = GTAMS_MASSES[i];
      if (!(b.cx >= x0 && b.cx < x1 && b.cz >= z0 && b.cz < z1)) continue;
      if (b.h < 6.f) continue;
      for (int e = 0; e < b.n && placed < 10; e++) {
        vec2 a = b.p[e], c = b.p[(e + 1) % b.n], d = c - a;
        float w = len(d);
        if (w < 4.4f) continue;
        vec2 t = d * (1.f / w), inward = {-t.y, t.x};
        if (gtamsArea(b.p, b.n) < 0) inward = inward * -1.f;
        vec2 mid = (a + c) * .5f, out = mid - inward * 2.2f;
        if (gtamsInsideMass(out.x, out.y) || gtamsInWater(out.x, out.y)) continue;
        if (gtamsStreetDist(out.x, out.y) > 11.f) continue;
        if (gtamsStreetCorridor(out.x, out.y) < shopCorridorMin) continue;
        float shopW = std::min(w - .3f, 7.2f);
        // The joinery is built facing local +z, so the facade normal must point at the street and the
        // frame must stay right-handed (r x up = n) or the lettering mirrors. inward points into the
        // block, so flip the tangent and the normal together and take the far end as the origin.
        vec2 o = mid + t * (shopW * .5f);
        if (spotTaken(o.x, o.y) || gtamsRetailOwnsWall(o.x, o.y)) continue;  // sanity: wall already has a front
        MB m = facade({o.x, 0, o.y}, {-t.x, 0, -t.y}, {-inward.x, 0, -inward.y});
        int fascia = (b.seed + e) % std::min(fasN, 16);
        if (fasN > 16 && ((b.seed + e) % 6) == 0) fascia = 16 + (b.seed + e) % (fasN - 16);
        int cf = gtamsCoffeeFasciaAt(mid.x, mid.y);  // a real coffeeshop wears its own name
        if (cf >= 0) fascia = cf;
        shopLite(m, 0, shopW, std::min(b.h, 12.f), fascia, 0xc8b8a0, b.seed * 17 + e);
        taken.push_back({o.x, o.y});
        placed++;
      }
    }
    for (int i = 0; i < C01_MASSES_N && placed < 10; i++) {
      const GtamsMass &b = C01_MASSES[i];
      if (!(b.cx >= x0 && b.cx < x1 && b.cz >= z0 && b.cz < z1)) continue;
      if (b.h < 6.f) continue;
      for (int e = 0; e < b.n && placed < 10; e++) {
        vec2 a = b.p[e], c = b.p[(e + 1) % b.n], d = c - a;
        float w = len(d);
        if (w < 4.4f) continue;
        vec2 t = d * (1.f / w), inward = {-t.y, t.x};
        if (gtamsArea(b.p, b.n) < 0) inward = inward * -1.f;
        vec2 mid = (a + c) * .5f, out = mid - inward * 2.2f;
        if (gtamsInsideMass(out.x, out.y) || gtamsInWater(out.x, out.y)) continue;
        if (gtamsStreetDist(out.x, out.y) > 11.f) continue;
        if (gtamsStreetCorridor(out.x, out.y) < shopCorridorMin) continue;
        float shopW = std::min(w - .3f, 7.2f);
        // The joinery is built facing local +z, so the facade normal must point at the street and the
        // frame must stay right-handed (r x up = n) or the lettering mirrors. inward points into the
        // block, so flip the tangent and the normal together and take the far end as the origin.
        vec2 o = mid + t * (shopW * .5f);
        if (spotTaken(o.x, o.y) || gtamsRetailOwnsWall(o.x, o.y)) continue;  // sanity: wall already has a front
        MB m = facade({o.x, 0, o.y}, {-t.x, 0, -t.y}, {-inward.x, 0, -inward.y});
        int fascia = (b.seed + e) % std::min(fasN, 16);
        if (fasN > 16 && ((b.seed + e) % 6) == 0) fascia = 16 + (b.seed + e) % (fasN - 16);
        int cf = gtamsCoffeeFasciaAt(mid.x, mid.y);  // a real coffeeshop wears its own name
        if (cf >= 0) fascia = cf;
        shopLite(m, 0, shopW, std::min(b.h, 12.f), fascia, 0xc8b8a0, b.seed * 17 + e);
        taken.push_back({o.x, o.y});
        placed++;
      }
    }
    for (int i = 0; i < C02_MASSES_N && placed < 10; i++) {
      const GtamsMass &b = C02_MASSES[i];
      if (!(b.cx >= x0 && b.cx < x1 && b.cz >= z0 && b.cz < z1)) continue;
      if (b.h < 6.f) continue;
      for (int e = 0; e < b.n && placed < 10; e++) {
        vec2 a = b.p[e], c = b.p[(e + 1) % b.n], d = c - a;
        float w = len(d);
        if (w < 4.4f) continue;
        vec2 t = d * (1.f / w), inward = {-t.y, t.x};
        if (gtamsArea(b.p, b.n) < 0) inward = inward * -1.f;
        vec2 mid = (a + c) * .5f, out = mid - inward * 2.2f;
        if (gtamsInsideMass(out.x, out.y) || gtamsInWater(out.x, out.y)) continue;
        if (gtamsStreetDist(out.x, out.y) > 11.f) continue;
        if (gtamsStreetCorridor(out.x, out.y) < shopCorridorMin) continue;
        float shopW = std::min(w - .3f, 7.2f);
        // The joinery is built facing local +z, so the facade normal must point at the street and the
        // frame must stay right-handed (r x up = n) or the lettering mirrors. inward points into the
        // block, so flip the tangent and the normal together and take the far end as the origin.
        vec2 o = mid + t * (shopW * .5f);
        if (spotTaken(o.x, o.y) || gtamsRetailOwnsWall(o.x, o.y)) continue;  // sanity: wall already has a front
        MB m = facade({o.x, 0, o.y}, {-t.x, 0, -t.y}, {-inward.x, 0, -inward.y});
        int fascia = (b.seed + e) % std::min(fasN, 16);
        if (fasN > 16 && ((b.seed + e) % 6) == 0) fascia = 16 + (b.seed + e) % (fasN - 16);
        int cf = gtamsCoffeeFasciaAt(mid.x, mid.y);  // a real coffeeshop wears its own name
        if (cf >= 0) fascia = cf;
        shopLite(m, 0, shopW, std::min(b.h, 12.f), fascia, 0xc8b8a0, b.seed * 17 + e);
        taken.push_back({o.x, o.y});
        placed++;
      }
    }
    for (int i = 0; i < C03_MASSES_N && placed < 10; i++) {
      const GtamsMass &b = C03_MASSES[i];
      if (!(b.cx >= x0 && b.cx < x1 && b.cz >= z0 && b.cz < z1)) continue;
      if (b.h < 6.f) continue;
      for (int e = 0; e < b.n && placed < 10; e++) {
        vec2 a = b.p[e], c = b.p[(e + 1) % b.n], d = c - a;
        float w = len(d);
        if (w < 4.4f) continue;
        vec2 t = d * (1.f / w), inward = {-t.y, t.x};
        if (gtamsArea(b.p, b.n) < 0) inward = inward * -1.f;
        vec2 mid = (a + c) * .5f, out = mid - inward * 2.2f;
        if (gtamsInsideMass(out.x, out.y) || gtamsInWater(out.x, out.y)) continue;
        if (gtamsStreetDist(out.x, out.y) > 11.f) continue;
        if (gtamsStreetCorridor(out.x, out.y) < shopCorridorMin) continue;
        float shopW = std::min(w - .3f, 7.2f);
        // The joinery is built facing local +z, so the facade normal must point at the street and the
        // frame must stay right-handed (r x up = n) or the lettering mirrors. inward points into the
        // block, so flip the tangent and the normal together and take the far end as the origin.
        vec2 o = mid + t * (shopW * .5f);
        if (spotTaken(o.x, o.y) || gtamsRetailOwnsWall(o.x, o.y)) continue;  // sanity: wall already has a front
        MB m = facade({o.x, 0, o.y}, {-t.x, 0, -t.y}, {-inward.x, 0, -inward.y});
        int fascia = (b.seed + e) % std::min(fasN, 16);
        if (fasN > 16 && ((b.seed + e) % 6) == 0) fascia = 16 + (b.seed + e) % (fasN - 16);
        int cf = gtamsCoffeeFasciaAt(mid.x, mid.y);  // a real coffeeshop wears its own name
        if (cf >= 0) fascia = cf;
        shopLite(m, 0, shopW, std::min(b.h, 12.f), fascia, 0xc8b8a0, b.seed * 17 + e);
        taken.push_back({o.x, o.y});
        placed++;
      }
    }
    for (int i = 0; i < C05_MASSES_N && placed < 10; i++) {
      const GtamsMass &b = C05_MASSES[i];
      if (!(b.cx >= x0 && b.cx < x1 && b.cz >= z0 && b.cz < z1)) continue;
      if (b.h < 6.f) continue;
      for (int e = 0; e < b.n && placed < 10; e++) {
        vec2 a = b.p[e], c = b.p[(e + 1) % b.n], d = c - a;
        float w = len(d);
        if (w < 4.4f) continue;
        vec2 t = d * (1.f / w), inward = {-t.y, t.x};
        if (gtamsArea(b.p, b.n) < 0) inward = inward * -1.f;
        vec2 mid = (a + c) * .5f, out = mid - inward * 2.2f;
        if (gtamsInsideMass(out.x, out.y) || gtamsInWater(out.x, out.y)) continue;
        if (gtamsStreetDist(out.x, out.y) > 11.f) continue;
        if (gtamsStreetCorridor(out.x, out.y) < shopCorridorMin) continue;
        float shopW = std::min(w - .3f, 7.2f);
        // The joinery is built facing local +z, so the facade normal must point at the street and the
        // frame must stay right-handed (r x up = n) or the lettering mirrors. inward points into the
        // block, so flip the tangent and the normal together and take the far end as the origin.
        vec2 o = mid + t * (shopW * .5f);
        if (spotTaken(o.x, o.y) || gtamsRetailOwnsWall(o.x, o.y)) continue;  // sanity: wall already has a front
        MB m = facade({o.x, 0, o.y}, {-t.x, 0, -t.y}, {-inward.x, 0, -inward.y});
        int fascia = (b.seed + e) % std::min(fasN, 16);
        if (fasN > 16 && ((b.seed + e) % 6) == 0) fascia = 16 + (b.seed + e) % (fasN - 16);
        int cf = gtamsCoffeeFasciaAt(mid.x, mid.y);  // a real coffeeshop wears its own name
        if (cf >= 0) fascia = cf;
        shopLite(m, 0, shopW, std::min(b.h, 12.f), fascia, 0xc8b8a0, b.seed * 17 + e);
        taken.push_back({o.x, o.y});
        placed++;
      }
    }
    for (int i = 0; i < C04_MASSES_N && placed < 10; i++) {
      const GtamsMass &b = C04_MASSES[i];
      if (!(b.cx >= x0 && b.cx < x1 && b.cz >= z0 && b.cz < z1)) continue;
      if (b.h < 6.f) continue;
      for (int e = 0; e < b.n && placed < 10; e++) {
        vec2 a = b.p[e], c = b.p[(e + 1) % b.n], d = c - a;
        float w = len(d);
        if (w < 4.4f) continue;
        vec2 t = d * (1.f / w), inward = {-t.y, t.x};
        if (gtamsArea(b.p, b.n) < 0) inward = inward * -1.f;
        vec2 mid = (a + c) * .5f, out = mid - inward * 2.2f;
        if (gtamsInsideMass(out.x, out.y) || gtamsInWater(out.x, out.y)) continue;
        if (gtamsStreetDist(out.x, out.y) > 11.f) continue;
        if (gtamsStreetCorridor(out.x, out.y) < shopCorridorMin) continue;
        float shopW = std::min(w - .3f, 7.2f);
        // The joinery is built facing local +z, so the facade normal must point at the street and the
        // frame must stay right-handed (r x up = n) or the lettering mirrors. inward points into the
        // block, so flip the tangent and the normal together and take the far end as the origin.
        vec2 o = mid + t * (shopW * .5f);
        if (spotTaken(o.x, o.y) || gtamsRetailOwnsWall(o.x, o.y)) continue;  // sanity: wall already has a front
        MB m = facade({o.x, 0, o.y}, {-t.x, 0, -t.y}, {-inward.x, 0, -inward.y});
        int fascia = (b.seed + e) % std::min(fasN, 16);
        if (fasN > 16 && ((b.seed + e) % 6) == 0) fascia = 16 + (b.seed + e) % (fasN - 16);
        int cf = gtamsCoffeeFasciaAt(mid.x, mid.y);  // a real coffeeshop wears its own name
        if (cf >= 0) fascia = cf;
        shopLite(m, 0, shopW, std::min(b.h, 12.f), fascia, 0xc8b8a0, b.seed * 17 + e);
        taken.push_back({o.x, o.y});
        placed++;
      }
    }
    for (int i = 0; i < C08_MASSES_N && placed < 10; i++) {
      const GtamsMass &b = C08_MASSES[i];
      if (!(b.cx >= x0 && b.cx < x1 && b.cz >= z0 && b.cz < z1)) continue;
      if (b.h < 6.f) continue;
      for (int e = 0; e < b.n && placed < 10; e++) {
        vec2 a = b.p[e], c = b.p[(e + 1) % b.n], d = c - a;
        float w = len(d);
        if (w < 4.4f) continue;
        vec2 t = d * (1.f / w), inward = {-t.y, t.x};
        if (gtamsArea(b.p, b.n) < 0) inward = inward * -1.f;
        vec2 mid = (a + c) * .5f, out = mid - inward * 2.2f;
        if (gtamsInsideMass(out.x, out.y) || gtamsInWater(out.x, out.y)) continue;
        if (gtamsStreetDist(out.x, out.y) > 11.f) continue;
        if (gtamsStreetCorridor(out.x, out.y) < shopCorridorMin) continue;
        float shopW = std::min(w - .3f, 7.2f);
        // The joinery is built facing local +z, so the facade normal must point at the street and the
        // frame must stay right-handed (r x up = n) or the lettering mirrors. inward points into the
        // block, so flip the tangent and the normal together and take the far end as the origin.
        vec2 o = mid + t * (shopW * .5f);
        if (spotTaken(o.x, o.y) || gtamsRetailOwnsWall(o.x, o.y)) continue;  // sanity: wall already has a front
        MB m = facade({o.x, 0, o.y}, {-t.x, 0, -t.y}, {-inward.x, 0, -inward.y});
        int fascia = (b.seed + e) % std::min(fasN, 16);
        if (fasN > 16 && ((b.seed + e) % 6) == 0) fascia = 16 + (b.seed + e) % (fasN - 16);
        int cf = gtamsCoffeeFasciaAt(mid.x, mid.y);  // a real coffeeshop wears its own name
        if (cf >= 0) fascia = cf;
        shopLite(m, 0, shopW, std::min(b.h, 12.f), fascia, 0xc8b8a0, b.seed * 17 + e);
        taken.push_back({o.x, o.y});
        placed++;
      }
    }
    for (int i = 0; i < C09_MASSES_N && placed < 10; i++) {
      const GtamsMass &b = C09_MASSES[i];
      if (!(b.cx >= x0 && b.cx < x1 && b.cz >= z0 && b.cz < z1)) continue;
      if (b.h < 6.f) continue;
      for (int e = 0; e < b.n && placed < 10; e++) {
        vec2 a = b.p[e], c = b.p[(e + 1) % b.n], d = c - a;
        float w = len(d);
        if (w < 4.4f) continue;
        vec2 t = d * (1.f / w), inward = {-t.y, t.x};
        if (gtamsArea(b.p, b.n) < 0) inward = inward * -1.f;
        vec2 mid = (a + c) * .5f, out = mid - inward * 2.2f;
        if (gtamsInsideMass(out.x, out.y) || gtamsInWater(out.x, out.y)) continue;
        if (gtamsStreetDist(out.x, out.y) > 11.f) continue;
        if (gtamsStreetCorridor(out.x, out.y) < shopCorridorMin) continue;
        float shopW = std::min(w - .3f, 7.2f);
        // The joinery is built facing local +z, so the facade normal must point at the street and the
        // frame must stay right-handed (r x up = n) or the lettering mirrors. inward points into the
        // block, so flip the tangent and the normal together and take the far end as the origin.
        vec2 o = mid + t * (shopW * .5f);
        if (spotTaken(o.x, o.y) || gtamsRetailOwnsWall(o.x, o.y)) continue;  // sanity: wall already has a front
        MB m = facade({o.x, 0, o.y}, {-t.x, 0, -t.y}, {-inward.x, 0, -inward.y});
        int fascia = (b.seed + e) % std::min(fasN, 16);
        if (fasN > 16 && ((b.seed + e) % 6) == 0) fascia = 16 + (b.seed + e) % (fasN - 16);
        int cf = gtamsCoffeeFasciaAt(mid.x, mid.y);  // a real coffeeshop wears its own name
        if (cf >= 0) fascia = cf;
        shopLite(m, 0, shopW, std::min(b.h, 12.f), fascia, 0xc8b8a0, b.seed * 17 + e);
        taken.push_back({o.x, o.y});
        placed++;
      }
    }
    for (int i = 0; i < C10_MASSES_N && placed < 10; i++) {
      const GtamsMass &b = C10_MASSES[i];
      if (!(b.cx >= x0 && b.cx < x1 && b.cz >= z0 && b.cz < z1)) continue;
      if (b.h < 6.f) continue;
      for (int e = 0; e < b.n && placed < 10; e++) {
        vec2 a = b.p[e], c = b.p[(e + 1) % b.n], d = c - a;
        float w = len(d);
        if (w < 4.4f) continue;
        vec2 t = d * (1.f / w), inward = {-t.y, t.x};
        if (gtamsArea(b.p, b.n) < 0) inward = inward * -1.f;
        vec2 mid = (a + c) * .5f, out = mid - inward * 2.2f;
        if (gtamsInsideMass(out.x, out.y) || gtamsInWater(out.x, out.y)) continue;
        if (gtamsStreetDist(out.x, out.y) > 11.f) continue;
        if (gtamsStreetCorridor(out.x, out.y) < shopCorridorMin) continue;
        float shopW = std::min(w - .3f, 7.2f);
        // The joinery is built facing local +z, so the facade normal must point at the street and the
        // frame must stay right-handed (r x up = n) or the lettering mirrors. inward points into the
        // block, so flip the tangent and the normal together and take the far end as the origin.
        vec2 o = mid + t * (shopW * .5f);
        if (spotTaken(o.x, o.y) || gtamsRetailOwnsWall(o.x, o.y)) continue;  // sanity: wall already has a front
        MB m = facade({o.x, 0, o.y}, {-t.x, 0, -t.y}, {-inward.x, 0, -inward.y});
        int fascia = (b.seed + e) % std::min(fasN, 16);
        if (fasN > 16 && ((b.seed + e) % 6) == 0) fascia = 16 + (b.seed + e) % (fasN - 16);
        int cf = gtamsCoffeeFasciaAt(mid.x, mid.y);  // a real coffeeshop wears its own name
        if (cf >= 0) fascia = cf;
        shopLite(m, 0, shopW, std::min(b.h, 12.f), fascia, 0xc8b8a0, b.seed * 17 + e);
        taken.push_back({o.x, o.y});
        placed++;
      }
    }
  }
  static int gtamsRetailFascia(const char *brand) {
    const auto &f = fascias();
    auto named = [&](const char *want) {
      for (int i = 0; i < (int)f.size(); i++)
        if (!strcmp(f[i].name, want)) return i;
      return -1;
    };
    int hit = named(brand);
    if (hit >= 0) return hit;
    if (!strcmp(brand, "AH to go")) return named("Albert Heijn");
    if (!strcmp(brand, "Jumbo City")) return named("Jumbo");
    if (!strcmp(brand, "Rituals")) return named("RITUALS");
    if (!strcmp(brand, "De Bijenkorf")) return named("de Bijenkorf");
    // Historic brown cafés, lunchrooms and souvenir shops keep their real names in
    // the data and minimap, but draw with the classic Dutch trade fascia boards.
    if (!strcmp(brand, "'t Loosje") || !strcmp(brand, "Café Fonteyn") ||
        !strcmp(brand, "Café Internationaal") || !strcmp(brand, "Café Emmelot") ||
        !strcmp(brand, "Café de Engelbewaarder") || !strcmp(brand, "Café Hill Street Blues") ||
        !strcmp(brand, "Dirty Dick's"))
      return named("BRUIN CAFE");
    if (!strcmp(brand, "De Regent")) return named("BRUINE KROEG");
    if (!strcmp(brand, "Bistro Berlage") || !strcmp(brand, "Café Keffer") ||
        !strcmp(brand, "Caffè Italia"))
      return named("EETCAFE");
    if (!strcmp(brand, "Kesting Goodies") || !strcmp(brand, "Star Souvenirs"))
      return named("SOUVENIRS");
    return -1;
  }
  void gtamsRetailFronts(float x0, float x1, float z0, float z1) {
    auto consider = [&](const GtamsMass &b, const GtamsRetail &s, float &best, int &edge, vec2 &hit, vec2 &along, vec2 &inward, float &span) {
      // Reach to a building face. A block centre can be far from any wall it has, so this is the
      // block's half extent plus the search radius, not the centre distance alone.
      float reach = 0.f;
      for (int q = 0; q < b.n; q++) reach = std::max(reach, len(b.p[q] - vec2{b.cx, b.cz}));
      if (fabsf(b.cx - s.x) > reach + 26.f || fabsf(b.cz - s.z) > reach + 26.f) return;
      for (int e = 0; e < b.n; e++) {
        vec2 a = b.p[e], c = b.p[(e + 1) % b.n], d = c - a;
        float w = len(d);
        if (w < 3.0f) continue;  // a shop front can sit on a short wall too
        float t = 0, dist = gtamsSegDist(s.x, s.z, a, c, t);
        if (dist >= best) continue;
        vec2 tangent = d * (1.f / w), inn = {-tangent.y, tangent.x};
        if (gtamsArea(b.p, b.n) < 0) inn = inn * -1.f;
        vec2 mid = a + d * t;
        vec2 out = mid - inn * 2.1f;
        if (gtamsInsideMass(out.x, out.y) || gtamsInWater(out.x, out.y)) continue;
        // Branded fronts belong on the larger roads. A steeg or alley keeps its plain house wall.
        // The corridor is read from the kerb the shopper stands on, not from a point inside the wall:
        // measuring 2.1 m in from the facade throws out fronts on every narrow-ish street.
        float cor = std::min(gtamsStreetCorridor(mid.x, mid.y), gtamsStreetCorridor(out.x, out.y));
        if (cor < 6.2f) continue;
        best = dist;
        edge = e;
        hit = mid;
        along = tangent;
        inward = inn;
        span = w;
      }
    };
    for (int i = 0; i < GTAMS_RETAIL_N; i++) {
      const GtamsRetail &s = GTAMS_RETAIL[i];
      if (s.status != 0) continue;
      // Developer tally: which gate rejects a shop and why. Never shown in game.
      if (gRetailTally) {
        if (s.x < MAP_X0 + 4 || s.x > MAP_X1 - 4 || s.z < MAP_Z0 + 4 || s.z > MAP_Z1 - 4) {
          gRetailTally[0]++;
          continue;
        }
        if (gtamsRetailFascia(s.brand) < 0) {
          gRetailTally[1]++;
          continue;
        }
        gRetailTally[5]++;
      }
      if (s.x < x0 - 12 || s.x >= x1 + 12 || s.z < z0 - 12 || s.z >= z1 + 12) continue;
      int fascia = gtamsRetailFascia(s.brand);
      if (fascia < 0) continue;
      int cf = gtamsCoffeeFasciaAt(s.x, s.z);  // the real coffeeshop keeps its own name on this wall
      if (cf >= 0) fascia = cf;
      float best = 34.f;  // how far from the placed point a building face may be
      int edge = -1;
      vec2 hit{}, along{}, inward{};
      float span = 0;
      for (int m = 0; m < GTAMS_MASSES_N; m++) consider(GTAMS_MASSES[m], s, best, edge, hit, along, inward, span);
      for (int m = 0; m < C01_MASSES_N; m++) consider(C01_MASSES[m], s, best, edge, hit, along, inward, span);
      for (int m = 0; m < C02_MASSES_N; m++) consider(C02_MASSES[m], s, best, edge, hit, along, inward, span);
      for (int m = 0; m < C03_MASSES_N; m++) consider(C03_MASSES[m], s, best, edge, hit, along, inward, span);
      for (int m = 0; m < C05_MASSES_N; m++) consider(C05_MASSES[m], s, best, edge, hit, along, inward, span);
      for (int m = 0; m < C04_MASSES_N; m++) consider(C04_MASSES[m], s, best, edge, hit, along, inward, span);
      for (int m = 0; m < C08_MASSES_N; m++) consider(C08_MASSES[m], s, best, edge, hit, along, inward, span);
      for (int m = 0; m < C09_MASSES_N; m++) consider(C09_MASSES[m], s, best, edge, hit, along, inward, span);
      for (int m = 0; m < C10_MASSES_N; m++) consider(C10_MASSES[m], s, best, edge, hit, along, inward, span);
      if (gRetailTally) {
        if (edge < 0) gRetailTally[2]++;        // no building edge inside 18 m
        else if (span < 4.2f) gRetailTally[3]++;  // every edge too short for a front
      }
      if (edge < 0 || span < 4.2f) continue;
      float shopW = std::min(span - .3f, 6.6f);
      // Same as the block shops above: the joinery faces local +z, so the normal must face the street
      // and the frame stays right-handed. inward points into the block, so flip tangent and normal.
      vec2 o = hit + along * (shopW * .5f);
      if (o.x < x0 - 4 || o.x >= x1 + 4 || o.y < z0 - 4 || o.y >= z1 + 4) continue;
      if (gRetailTally) gRetailTally[4]++;
      MB mesh = facade({o.x, 0, o.y}, {-along.x, 0, -along.y}, {-inward.x, 0, -inward.y});
      shopLite(mesh, 0, shopW, 12.f, fascia, 0xc8b8a0, 9100 + i);
    }
  }
  void gtamsStreetLife(float x0, float x1, float z0, float z1) {
    int trees = 0, seats = 0, pots = 0;
    for (int i = 0; i < GTAMS_WAYS_N; i++) {
      const GtamsWay &w = GTAMS_WAYS[i];
      if (w.kind != 2 || !gtamsHitsTile(w.p, w.n, x0, x1, z0, z1)) continue;
      float walked = 0;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d);
        if (L < 1.f) continue;
        vec2 t = d * (1.f / L), n{-t.y, t.x};
        walked += L;
        if (walked < 7.f) continue;
        walked = 0;
        vec2 c = (a + b) * .5f + n * w.offset;
        if (c.x < x0 || c.x >= x1 || c.y < z0 || c.y >= z1) continue;
        if (gtamsInWater(c.x, c.y) || gtamsOnBridge(c.x, c.y) || gtamsInsideMass(c.x, c.y)) continue;
        if (!gtamsAside(&c.x, &c.y, .7f)) continue;
        float yaw = atan2f(t.y, t.x);
        int roll = (i * 13 + k * 7) & 7;
        if (seats < 3 && roll == 2) {
          prop(PR_BENCH, {c.x, .04f, c.y}, yaw + PI * .5f);
          seats++;
        } else if (pots < 4 && roll == 4) {
          prop(PR_PLANTER, {c.x, .04f, c.y}, yaw);
          pots++;
        } else if (trees < 4 && roll == 5) {
          prop(PR_TREE_A + ((i + k) % 3), {c.x, .04f, c.y}, yaw);
          trees++;
        }
      }
    }
    for (int i = 0; i < C01_WAYS_N; i++) {
      const GtamsWay &w = C01_WAYS[i];
      if (w.kind != 2 || !gtamsHitsTile(w.p, w.n, x0, x1, z0, z1)) continue;
      float walked = 0;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d);
        if (L < 1.f) continue;
        vec2 t = d * (1.f / L), n{-t.y, t.x};
        walked += L;
        if (walked < 7.f) continue;
        walked = 0;
        vec2 c = (a + b) * .5f + n * w.offset;
        if (c.x < x0 || c.x >= x1 || c.y < z0 || c.y >= z1) continue;
        if (gtamsInWater(c.x, c.y) || gtamsOnBridge(c.x, c.y) || gtamsInsideMass(c.x, c.y)) continue;
        if (!gtamsAside(&c.x, &c.y, .7f)) continue;
        float yaw = atan2f(t.y, t.x);
        int roll = (i * 13 + k * 7) & 7;
        if (seats < 3 && roll == 2) {
          prop(PR_BENCH, {c.x, .04f, c.y}, yaw + PI * .5f);
          seats++;
        } else if (pots < 4 && roll == 4) {
          prop(PR_PLANTER, {c.x, .04f, c.y}, yaw);
          pots++;
        } else if (trees < 4 && roll == 5) {
          prop(PR_TREE_A + ((i + k) % 3), {c.x, .04f, c.y}, yaw);
          trees++;
        }
      }
    }
    for (int i = 0; i < C02_WAYS_N; i++) {
      const GtamsWay &w = C02_WAYS[i];
      if (w.kind != 2 || !gtamsHitsTile(w.p, w.n, x0, x1, z0, z1)) continue;
      float walked = 0;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d);
        if (L < 1.f) continue;
        vec2 t = d * (1.f / L), n{-t.y, t.x};
        walked += L;
        if (walked < 7.f) continue;
        walked = 0;
        vec2 c = (a + b) * .5f + n * w.offset;
        if (c.x < x0 || c.x >= x1 || c.y < z0 || c.y >= z1) continue;
        if (gtamsInWater(c.x, c.y) || gtamsOnBridge(c.x, c.y) || gtamsInsideMass(c.x, c.y)) continue;
        if (!gtamsAside(&c.x, &c.y, .7f)) continue;
        float yaw = atan2f(t.y, t.x);
        int roll = (i * 13 + k * 7) & 7;
        if (seats < 3 && roll == 2) {
          prop(PR_BENCH, {c.x, .04f, c.y}, yaw + PI * .5f);
          seats++;
        } else if (pots < 4 && roll == 4) {
          prop(PR_PLANTER, {c.x, .04f, c.y}, yaw);
          pots++;
        } else if (trees < 4 && roll == 5) {
          prop(PR_TREE_A + ((i + k) % 3), {c.x, .04f, c.y}, yaw);
          trees++;
        }
      }
    }
    for (int i = 0; i < C03_WAYS_N; i++) {
      const GtamsWay &w = C03_WAYS[i];
      if (w.kind != 2 || !gtamsHitsTile(w.p, w.n, x0, x1, z0, z1)) continue;
      float walked = 0;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d);
        if (L < 1.f) continue;
        vec2 t = d * (1.f / L), n{-t.y, t.x};
        walked += L;
        if (walked < 7.f) continue;
        walked = 0;
        vec2 c = (a + b) * .5f + n * w.offset;
        if (c.x < x0 || c.x >= x1 || c.y < z0 || c.y >= z1) continue;
        if (gtamsInWater(c.x, c.y) || gtamsOnBridge(c.x, c.y) || gtamsInsideMass(c.x, c.y)) continue;
        if (!gtamsAside(&c.x, &c.y, .7f)) continue;
        float yaw = atan2f(t.y, t.x);
        int roll = (i * 13 + k * 7) & 7;
        if (seats < 3 && roll == 2) {
          prop(PR_BENCH, {c.x, .04f, c.y}, yaw + PI * .5f);
          seats++;
        } else if (pots < 4 && roll == 4) {
          prop(PR_PLANTER, {c.x, .04f, c.y}, yaw);
          pots++;
        } else if (trees < 4 && roll == 5) {
          prop(PR_TREE_A + ((i + k) % 3), {c.x, .04f, c.y}, yaw);
          trees++;
        }
      }
    }
    for (int i = 0; i < C05_WAYS_N; i++) {
      const GtamsWay &w = C05_WAYS[i];
      if (w.kind != 2 || !gtamsHitsTile(w.p, w.n, x0, x1, z0, z1)) continue;
      float walked = 0;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d);
        if (L < 1.f) continue;
        vec2 t = d * (1.f / L), n{-t.y, t.x};
        walked += L;
        if (walked < 7.f) continue;
        walked = 0;
        vec2 c = (a + b) * .5f + n * w.offset;
        if (c.x < x0 || c.x >= x1 || c.y < z0 || c.y >= z1) continue;
        if (gtamsInWater(c.x, c.y) || gtamsOnBridge(c.x, c.y) || gtamsInsideMass(c.x, c.y)) continue;
        if (!gtamsAside(&c.x, &c.y, .7f)) continue;
        float yaw = atan2f(t.y, t.x);
        int roll = (i * 13 + k * 7) & 7;
        if (seats < 3 && roll == 2) {
          prop(PR_BENCH, {c.x, .04f, c.y}, yaw + PI * .5f);
          seats++;
        } else if (pots < 4 && roll == 4) {
          prop(PR_PLANTER, {c.x, .04f, c.y}, yaw);
          pots++;
        } else if (trees < 4 && roll == 5) {
          prop(PR_TREE_A + ((i + k) % 3), {c.x, .04f, c.y}, yaw);
          trees++;
        }
      }
    }
    for (int i = 0; i < C04_WAYS_N; i++) {
      const GtamsWay &w = C04_WAYS[i];
      if (w.kind != 2 || !gtamsHitsTile(w.p, w.n, x0, x1, z0, z1)) continue;
      float walked = 0;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d);
        if (L < 1.f) continue;
        vec2 t = d * (1.f / L), n{-t.y, t.x};
        walked += L;
        if (walked < 7.f) continue;
        walked = 0;
        vec2 c = (a + b) * .5f + n * w.offset;
        if (c.x < x0 || c.x >= x1 || c.y < z0 || c.y >= z1) continue;
        if (gtamsInWater(c.x, c.y) || gtamsOnBridge(c.x, c.y) || gtamsInsideMass(c.x, c.y)) continue;
        if (!gtamsAside(&c.x, &c.y, .7f)) continue;
        float yaw = atan2f(t.y, t.x);
        int roll = (i * 13 + k * 7) & 7;
        if (seats < 3 && roll == 2) {
          prop(PR_BENCH, {c.x, .04f, c.y}, yaw + PI * .5f);
          seats++;
        } else if (pots < 4 && roll == 4) {
          prop(PR_PLANTER, {c.x, .04f, c.y}, yaw);
          pots++;
        } else if (trees < 4 && roll == 5) {
          prop(PR_TREE_A + ((i + k) % 3), {c.x, .04f, c.y}, yaw);
          trees++;
        }
      }
    }
    for (int i = 0; i < C08_WAYS_N; i++) {
      const GtamsWay &w = C08_WAYS[i];
      if (w.kind != 2 || !gtamsHitsTile(w.p, w.n, x0, x1, z0, z1)) continue;
      float walked = 0;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d);
        if (L < 1.f) continue;
        vec2 t = d * (1.f / L), n{-t.y, t.x};
        walked += L;
        if (walked < 7.f) continue;
        walked = 0;
        vec2 c = (a + b) * .5f + n * w.offset;
        if (c.x < x0 || c.x >= x1 || c.y < z0 || c.y >= z1) continue;
        if (gtamsInWater(c.x, c.y) || gtamsOnBridge(c.x, c.y) || gtamsInsideMass(c.x, c.y)) continue;
        if (!gtamsAside(&c.x, &c.y, .7f)) continue;
        float yaw = atan2f(t.y, t.x);
        int roll = (i * 13 + k * 7) & 7;
        if (seats < 3 && roll == 2) {
          prop(PR_BENCH, {c.x, .04f, c.y}, yaw + PI * .5f);
          seats++;
        } else if (pots < 4 && roll == 4) {
          prop(PR_PLANTER, {c.x, .04f, c.y}, yaw);
          pots++;
        } else if (trees < 4 && roll == 5) {
          prop(PR_TREE_A + ((i + k) % 3), {c.x, .04f, c.y}, yaw);
          trees++;
        }
      }
    }
    for (int i = 0; i < C09_WAYS_N; i++) {
      const GtamsWay &w = C09_WAYS[i];
      if (w.kind != 2 || !gtamsHitsTile(w.p, w.n, x0, x1, z0, z1)) continue;
      float walked = 0;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d);
        if (L < 1.f) continue;
        vec2 t = d * (1.f / L), n{-t.y, t.x};
        walked += L;
        if (walked < 7.f) continue;
        walked = 0;
        vec2 c = (a + b) * .5f + n * w.offset;
        if (c.x < x0 || c.x >= x1 || c.y < z0 || c.y >= z1) continue;
        if (gtamsInWater(c.x, c.y) || gtamsOnBridge(c.x, c.y) || gtamsInsideMass(c.x, c.y)) continue;
        if (!gtamsAside(&c.x, &c.y, .7f)) continue;
        float yaw = atan2f(t.y, t.x);
        int roll = (i * 13 + k * 7) & 7;
        if (seats < 3 && roll == 2) {
          prop(PR_BENCH, {c.x, .04f, c.y}, yaw + PI * .5f);
          seats++;
        } else if (pots < 4 && roll == 4) {
          prop(PR_PLANTER, {c.x, .04f, c.y}, yaw);
          pots++;
        } else if (trees < 4 && roll == 5) {
          prop(PR_TREE_A + ((i + k) % 3), {c.x, .04f, c.y}, yaw);
          trees++;
        }
      }
    }
for (int i = 0; i < C10_WAYS_N; i++) {
      const GtamsWay &w = C10_WAYS[i];
      if (w.kind != 2 || !gtamsHitsTile(w.p, w.n, x0, x1, z0, z1)) continue;
      float walked = 0;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d);
        if (L < 1.f) continue;
        vec2 t = d * (1.f / L), n{-t.y, t.x};
        walked += L;
        if (walked < 7.f) continue;
        walked = 0;
        vec2 c = (a + b) * .5f + n * w.offset;
        if (c.x < x0 || c.x >= x1 || c.y < z0 || c.y >= z1) continue;
        if (gtamsInWater(c.x, c.y) || gtamsOnBridge(c.x, c.y) || gtamsInsideMass(c.x, c.y)) continue;
        if (!gtamsAside(&c.x, &c.y, .7f)) continue;
        float yaw = atan2f(t.y, t.x);
        int roll = (i * 13 + k * 7) & 7;
        if (seats < 3 && roll == 2) {
          prop(PR_BENCH, {c.x, .04f, c.y}, yaw + PI * .5f);
          seats++;
        } else if (pots < 4 && roll == 4) {
          prop(PR_PLANTER, {c.x, .04f, c.y}, yaw);
          pots++;
        } else if (trees < 4 && roll == 5) {
          prop(PR_TREE_A + ((i + k) % 3), {c.x, .04f, c.y}, yaw);
          trees++;
        }
      }
    }
for (int i = 0; i < C10_WAYS_N; i++) {
      const GtamsWay &w = C10_WAYS[i];
      if (w.kind != 2 || !gtamsHitsTile(w.p, w.n, x0, x1, z0, z1)) continue;
      float walked = 0;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d);
        if (L < 1.f) continue;
        vec2 t = d * (1.f / L), n{-t.y, t.x};
        walked += L;
        if (walked < 7.f) continue;
        walked = 0;
        vec2 c = (a + b) * .5f + n * w.offset;
        if (c.x < x0 || c.x >= x1 || c.y < z0 || c.y >= z1) continue;
        if (gtamsInWater(c.x, c.y) || gtamsOnBridge(c.x, c.y) || gtamsInsideMass(c.x, c.y)) continue;
        if (!gtamsAside(&c.x, &c.y, .7f)) continue;
        float yaw = atan2f(t.y, t.x);
        int roll = (i * 13 + k * 7) & 7;
        if (seats < 3 && roll == 2) {
          prop(PR_BENCH, {c.x, .04f, c.y}, yaw + PI * .5f);
          seats++;
        } else if (pots < 4 && roll == 4) {
          prop(PR_PLANTER, {c.x, .04f, c.y}, yaw);
          pots++;
        } else if (trees < 4 && roll == 5) {
          prop(PR_TREE_A + ((i + k) % 3), {c.x, .04f, c.y}, yaw);
          trees++;
        }
      }
    }
    auto quay = [&](const vec2 *p, int n) {
      // A tree line follows the quay edge, one tree every 14 m or so, standing between the
      // parked row and the water. Trees, planters and benches stay off the bridge spans.
      for (int i = 0; i < n && trees < 14; i++) {
        vec2 a = p[i], b = p[(i + 1) % n], d = b - a;
        float L = len(d);
        if (L < 6.f) continue;
        vec2 t = d * (1.f / L), nrm{-t.y, t.x};
        for (float s = 7.f; s < L - 4.f; s += 14.f) {
          if (trees >= 14) break;
          vec2 mid = a + t * s;
          vec2 c = mid + nrm * 2.4f;
          if (gtamsInWaterPoly(c.x, c.y)) c = mid - nrm * 2.4f;
          if (c.x < x0 || c.x >= x1 || c.y < z0 || c.y >= z1) continue;
          if (gtamsInWater(c.x, c.y) || gtamsOnBridge(c.x, c.y) || gtamsInsideMass(c.x, c.y)) continue;
          if (!gtamsAside(&c.x, &c.y, .75f)) continue;
          prop(PR_TREE_A + ((i + (int)s) % 3), {c.x, .04f, c.y}, atan2f(t.y, t.x));
          trees++;
          if (pots < 5) {
            float px = c.x + t.x * 1.6f, pz = c.y + t.y * 1.6f;
            if (gtamsAside(&px, &pz, .55f)) prop(PR_PLANTER, {px, .04f, pz}, 0);
            pots++;
          }
        }
      }
    };
    if (gtamsHitsTile(GTAMS_GELDERSEKADE, GTAMS_GELDERSEKADE_N, x0, x1, z0, z1)) quay(GTAMS_GELDERSEKADE, GTAMS_GELDERSEKADE_N);
    if (gtamsHitsTile(GTAMS_KLOVENIERSBURGWAL, GTAMS_KLOVENIERSBURGWAL_N, x0, x1, z0, z1)) quay(GTAMS_KLOVENIERSBURGWAL, GTAMS_KLOVENIERSBURGWAL_N);
    for (int i = 0; i < GTAMS_WATERS_N && trees < 8; i++)
      if (gtamsHitsTile(GTAMS_WATERS[i].p, GTAMS_WATERS[i].n, x0, x1, z0, z1)) quay(GTAMS_WATERS[i].p, GTAMS_WATERS[i].n);
  }
  static bool gtamsOnCycle(float x, float z) {
    for (int i = 0; i < GTAMS_WAYS_N; i++) {
      const GtamsWay &w = GTAMS_WAYS[i];
      if (w.kind != 1) continue;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d), t = 0;
        if (L < 1e-3f) continue;
        vec2 n{-d.y / L, d.x / L};
        if (gtamsSegDist(x, z, a + n * w.offset, b + n * w.offset, t) < w.width * .5f + .2f) return true;
      }
    }
    for (int i = 0; i < C01_WAYS_N; i++) {
      const GtamsWay &w = C01_WAYS[i];
      if (w.kind != 1) continue;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d), t = 0;
        if (L < 1e-3f) continue;
        vec2 n{-d.y / L, d.x / L};
        if (gtamsSegDist(x, z, a + n * w.offset, b + n * w.offset, t) < w.width * .5f + .2f) return true;
      }
    }
    for (int i = 0; i < C02_WAYS_N; i++) {
      const GtamsWay &w = C02_WAYS[i];
      if (w.kind != 1) continue;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d), t = 0;
        if (L < 1e-3f) continue;
        vec2 n{-d.y / L, d.x / L};
        if (gtamsSegDist(x, z, a + n * w.offset, b + n * w.offset, t) < w.width * .5f + .2f) return true;
      }
    }
    for (int i = 0; i < C03_WAYS_N; i++) {
      const GtamsWay &w = C03_WAYS[i];
      if (w.kind != 1) continue;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d), t = 0;
        if (L < 1e-3f) continue;
        vec2 n{-d.y / L, d.x / L};
        if (gtamsSegDist(x, z, a + n * w.offset, b + n * w.offset, t) < w.width * .5f + .2f) return true;
      }
    }
    for (int i = 0; i < C05_WAYS_N; i++) {
      const GtamsWay &w = C05_WAYS[i];
      if (w.kind != 1) continue;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d), t = 0;
        if (L < 1e-3f) continue;
        vec2 n{-d.y / L, d.x / L};
        if (gtamsSegDist(x, z, a + n * w.offset, b + n * w.offset, t) < w.width * .5f + .2f) return true;
      }
    }
    for (int i = 0; i < C04_WAYS_N; i++) {
      const GtamsWay &w = C04_WAYS[i];
      if (w.kind != 1) continue;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d), t = 0;
        if (L < 1e-3f) continue;
        vec2 n{-d.y / L, d.x / L};
        if (gtamsSegDist(x, z, a + n * w.offset, b + n * w.offset, t) < w.width * .5f + .2f) return true;
      }
    }
    for (int i = 0; i < C08_WAYS_N; i++) {
      const GtamsWay &w = C08_WAYS[i];
      if (w.kind != 1) continue;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d), t = 0;
        if (L < 1e-3f) continue;
        vec2 n{-d.y / L, d.x / L};
        if (gtamsSegDist(x, z, a + n * w.offset, b + n * w.offset, t) < w.width * .5f + .2f) return true;
      }
    }
    for (int i = 0; i < C09_WAYS_N; i++) {
      const GtamsWay &w = C09_WAYS[i];
      if (w.kind != 1) continue;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d), t = 0;
        if (L < 1e-3f) continue;
        vec2 n{-d.y / L, d.x / L};
        if (gtamsSegDist(x, z, a + n * w.offset, b + n * w.offset, t) < w.width * .5f + .2f) return true;
      }
    }
    return false;
  }
  static bool gtamsDressOpen(float x, float z) {
    return !gtamsInWater(x, z) && !gtamsOnBridge(x, z) && !gtamsInsideMass(x, z) && !gtamsOnTravel(x, z, .28f);
  }
  static float gtamsTowardStreet(float x, float z) {
    float best = 1e9f;
    vec2 hit{x + 1.f, z};
    auto scan = [&](const GtamsWay *ways, int n, int off) {
      for (int i = 0; i < n; i++) {
        const GtamsWay &w = ways[i];
        if (!gtamsCarriage(w.kind)) continue;
        if (!gtamsBoxHit(gi.way[off + i], x, z)) continue;
        for (int k = 0; k + 1 < w.n; k++) {
          float t = 0, d = gtamsSegDist(x, z, w.p[k], w.p[k + 1], t);
          if (d < best) {
            best = d;
            hit = w.p[k] + (w.p[k + 1] - w.p[k]) * t;
          }
        }
      }
    };
    scan(GTAMS_WAYS, GTAMS_WAYS_N, gi.wOff[0]);
    scan(C01_WAYS, C01_WAYS_N, gi.wOff[1]);
    scan(C02_WAYS, C02_WAYS_N, gi.wOff[2]);
    scan(C03_WAYS, C03_WAYS_N, gi.wOff[3]);
    scan(C05_WAYS, C05_WAYS_N, gi.wOff[4]);
    scan(C04_WAYS, C04_WAYS_N, gi.wOff[6]);
    scan(C08_WAYS, C08_WAYS_N, gi.wOff[7]);
    scan(C09_WAYS, C09_WAYS_N, gi.wOff[8]);
    scan(C10_WAYS, C10_WAYS_N, gi.wOff[9]);
    return atan2f(hit.y - z, hit.x - x);
  }
  void gtamsNietjes(vec2 c, float yaw, bool solidOn) {
    MB m = mb();
    m.X = mAt({c.x, .04f, c.y}, yaw);
    m.st = S(0x3a3e42, M_METAL, .42f, 0, .55f);
    for (int i = 0; i < 3; i++) {
      float q = (i - 1) * .78f;
      m.cyl({q, 0, -.28f}, {q, .78f, -.28f}, .022f, .022f, 8);
      m.cyl({q, 0, .28f}, {q, .78f, .28f}, .022f, .022f, 8);
      m.cyl({q, .78f, -.28f}, {q, .78f, .28f}, .022f, .022f, 8);
    }
    if (solidOn) solidBox({c.x - .95f, 0, c.y - .32f}, {c.x + .95f, .82f, c.y + .32f}, SF_METAL, true);
  }
  void gtamsBollard(vec2 c, bool solidOn) {
    MB m = mb();
    m.X = mAt({c.x, .02f, c.y});
    m.st = S(0x4a1c1c, M_METAL, .48f, 0, .25f);
    m.cyl({0, 0, 0}, {0, .06f, 0}, .09f, .082f, 10);
    m.cyl({0, .06f, 0}, {0, .62f, 0}, .078f, .072f, 10);
    m.cyl({0, .62f, 0}, {0, .74f, 0}, .086f, .07f, 10);
    m.ball({0, .76f, 0}, {.055f, .04f, .055f}, 10, 6);
    m.st = S(0xf2efe6, M_PLAIN, .55f);
    for (int i = 0; i < 3; i++) {
      float y = .46f + i * .055f;
      m.box({.07f, y, 0}, {.01f, .016f, .01f});
    }
    if (solidOn) solid(SOL_CYL, {c.x, 0, c.y}, {.09f, 0, .09f}, 0, 0, .8f, .8f, SF_METAL, true);
  }
  void gtamsLampPost(vec2 c, float yaw, bool solidOn) {
    MB m = mb();
    m.X = mAt({c.x, .02f, c.y}, yaw);
    m.st = S(0x1d3a32, M_METAL, .48f, 0, .28f);
    m.cyl({0, 0, 0}, {0, .42f, 0}, .09f, .07f, 10);
    m.cyl({0, .42f, 0}, {0, 4.6f, 0}, .055f, .042f, 8);
    m.cyl({0, 4.45f, 0}, {0, 4.72f, 0}, .05f, .07f, 8);
    m.st = S(0x1a2824, M_METAL, .4f);
    m.box({0, 4.92f, 0}, {.16f, .18f, .16f});
    m.box({0, 5.14f, 0}, {.07f, .05f, .07f});
    m.st = S(0xffe2b0, M_GLOW, .4f, .5f);
    m.box({0, 4.86f, 0}, {.12f, .1f, .12f});
    if (solidOn) solid(SOL_CYL, {c.x, 0, c.y}, {.1f, 0, .1f}, 0, 0, 4.8f, 4.8f, SF_METAL, true);
  }
  void gtamsDutchSignal(vec2 c, float yaw, bool solidOn) {
    MB m = mb();
    m.X = mAt({c.x, .02f, c.y}, yaw);
    m.st = S(0x1a1c1c, M_METAL, .5f, 0, .3f);
    m.cyl({0, 0, 0}, {0, 3.35f, 0}, .055f, .048f, 8);
    m.st = S(0xf2f0ea, M_PLAIN, .5f);
    for (float y : {.7f, 1.35f, 2.0f, 2.55f}) m.cyl({0, y, 0}, {0, y + .16f, 0}, .058f, .058f, 8);
    m.st = S(0xc5c0b4, M_PLAIN, .55f);
    m.box({.12f, 2.85f, 0}, {.08f, .42f, .12f});
    m.box({.12f, 1.85f, .28f}, {.06f, .22f, .08f});
    const unsigned lamp[] = {0xc4281c, 0xe0a020, 0x2f9a45};
    for (int i = 0; i < 3; i++) {
      m.st = S(lamp[i], M_GLOW, .35f, i == 0 ? .35f : .08f);
      m.cyl({.21f, 3.12f - i * .26f, 0}, {.24f, 3.12f - i * .26f, 0}, .07f, .07f, 10);
    }
    m.st = S(0xc4281c, M_GLOW, .35f, .2f);
    m.cyl({.19f, 1.96f, .28f}, {.22f, 1.96f, .28f}, .045f, .045f, 8);
    m.st = S(0x2f9a45, M_GLOW, .35f, .05f);
    m.cyl({.19f, 1.74f, .28f}, {.22f, 1.74f, .28f}, .045f, .045f, 8);
    if (solidOn) solid(SOL_CYL, {c.x, 0, c.y}, {.08f, 0, .08f}, 0, 0, 3.4f, 3.4f, SF_METAL, true);
  }
  void gtamsBinColumn(vec2 c, int frac, float yaw, bool solidOn) {
    unsigned hood = frac == 2 ? 0xd6c23a : frac == 3 ? 0x1d5fbf : 0x6d7174;
    MB m = mb();
    m.X = mAt({c.x, .01f, c.y}, yaw);
    m.st = S(0x9aa0a2, M_METAL, .38f, 0, .75f);
    m.box({0, .015f, 0}, {.80f, .015f, .80f});
    m.st = S(0x6d7174, M_METAL, .46f, 0, .3f);
    m.box({0, .50f, 0}, {.34f, .48f, .30f});
    m.st = S(hood, M_PLAIN, .48f);
    m.box({0, 1.00f, 0}, {.35f, .05f, .31f});
    m.st = S(0xc5c8ca, M_METAL, .28f, 0, .85f);
    if (frac == 2) {
      m.cyl({.34f, .70f, -.09f}, {.38f, .70f, -.09f}, .07f, .07f, 10);
      m.cyl({.34f, .70f, .09f}, {.38f, .70f, .09f}, .07f, .07f, 10);
    } else if (frac == 3) {
      m.box({.35f, .72f, 0}, {.02f, .06f, .18f});
    } else {
      m.cyl({.34f, .70f, 0}, {.40f, .70f, 0}, .14f, .14f, 12);
    }
    m.st = S(0xf2efe6, M_PLAIN, .5f);
    for (int i = 0; i < 3; i++) m.box({-.30f, .42f + i * .08f, .31f}, {.012f, .02f, .008f});
    if (solidOn) solidBox({c.x - .36f, 0, c.y - .32f}, {c.x + .36f, 1.06f, c.y + .32f}, SF_METAL);
  }
  void gtamsBasket(vec2 c, bool solidOn) {
    MB m = mb();
    m.X = mAt({c.x, .02f, c.y});
    m.st = S(0x3a3d40, M_METAL, .5f, 0, .25f);
    m.box({0, .52f, 0}, {.18f, .50f, .26f});
    m.box({0, 1.06f, 0}, {.20f, .06f, .28f});
    m.st = S(0x1c1e20, M_PLAIN, .6f);
    m.box({.16f, .92f, -.08f}, {.03f, .05f, .07f});
    m.box({.16f, .92f, .08f}, {.03f, .05f, .07f});
    m.st = S(0xf2efe6, M_PLAIN, .5f);
    for (int i = 0; i < 3; i++) m.box({.185f, .48f + i * .08f, 0}, {.008f, .02f, .012f});
    if (solidOn) solidBox({c.x - .22f, 0, c.y - .3f}, {c.x + .22f, 1.14f, c.y + .3f}, SF_METAL, true);
  }
  void gtamsStreetPlate(vec2 c, float yaw, int name) {
    MB m = mb();
    m.X = mAt({c.x, .02f, c.y}, yaw);
    m.st = S(0x2c3034, M_METAL, .45f, 0, .4f);
    m.cyl({0, 0, 0}, {0, 2.28f, 0}, .035f, .03f, 8);
    if (name >= 0 && name < (int)tGtamsPlate.size()) {
      sign(xform(m.X, {-.85f, 2.16f, .02f}), xdir(m.X, {1.7f, 0, 0}), {0, .22f, 0}, tGtamsPlate[name], 0, {1, 1, 1}, true);
      sign(xform(m.X, {.85f, 2.16f, -.02f}), xdir(m.X, {-1.7f, 0, 0}), {0, .22f, 0}, tGtamsPlate[name], 0, {1, 1, 1}, true);
    } else {
      m.st = S(0x1a2744, M_SIGN, .45f, 0, 1);
      m.box({0, 2.27f, 0}, {.7f, .12f, .02f});
    }
  }
  void gtamsStreetDress(float x0, float x1, float z0, float z1, bool fine) {
    auto owned = [&](vec2 p) { return p.x >= x0 && p.x < x1 && p.y >= z0 && p.y < z1; };
    auto stand = [&](vec2 &c, float margin) { return owned(c) && gtamsAside(&c.x, &c.y, margin) && gtamsDressOpen(c.x, c.y); };
    for (int i = 0; i < GTAMS_BIN_N; i++) {
      vec2 c = GTAMS_BIN[i];
      if (!stand(c, .55f)) continue;
      gtamsBinColumn(c, GTAMS_BIN_FRAC[i], gtamsTowardStreet(c.x, c.y) + PI, fine);
    }
    for (int i = 0; i < GTAMS_LAMP_N; i++) {
      vec2 c = GTAMS_LAMP[i];
      if (!stand(c, .42f)) continue;
      gtamsLampPost(c, gtamsTowardStreet(c.x, c.y), fine);
    }
    for (int i = 0; i < GTAMS_SIGNAL_N; i++) {
      vec2 c = GTAMS_SIGNAL[i];
      if (!stand(c, .42f)) continue;
      gtamsDutchSignal(c, gtamsTowardStreet(c.x, c.y) + PI, fine);
    }
    for (int i = 0; i < GTAMS_BASKET_N; i++) {
      vec2 c = GTAMS_BASKET[i];
      if (!stand(c, .4f)) continue;
      gtamsBasket(c, fine);
    }
    if (fine) {
      for (int i = 0; i < GTAMS_RACK_N; i++) {
        vec2 c = GTAMS_RACK[i];
        if (!stand(c, .7f)) continue;
        // A fietsnietje is 1.9 m long. It stands on a pavement, never inside a small
        // alley or steeg: skip any rack whose way under it is narrower than a walk past.
        if (gtamsWayWidthAt(c.x, c.y, 2) < 3.2f) continue;
        if (gtamsNarrowNear(c.x, c.y)) continue;  // ...and none whose box reaches into a narrow alley mouth
        gtamsNietjes(c, gtamsTowardStreet(c.x, c.y) + PI * .5f, true);
      }
    }
    for (int i = 0; i < GTAMS_PLATE_N; i++) {
      vec2 origin = GTAMS_PLATE[i].p;
      float yaw = gtamsTowardStreet(origin.x, origin.y);
      vec2 c = origin + vec2{-sinf(yaw), cosf(yaw)} * 4.2f;
      if (!gtamsAside(&c.x, &c.y, .4f)) {
        c = origin - vec2{-sinf(yaw), cosf(yaw)} * 4.2f;
        if (!gtamsAside(&c.x, &c.y, .4f)) continue;
      }
      if (!owned(origin) || !gtamsDressOpen(c.x, c.y)) continue;
      gtamsStreetPlate(c, yaw, GTAMS_PLATE[i].name);
    }
    auto quay = [&](const vec2 *p, int n) {
      // Amsterdammertjes line the quay edge for its whole length, about every 2.4 m, the way
      // the real quays are studded. They stop at a bridge mouth, a ladder, and a side street.
      for (int i = 0; i < n; i++) {
        vec2 a = p[i], b = p[(i + 1) % n], d = b - a;
        float L = len(d);
        if (L < 2.2f) continue;
        vec2 t = d * (1.f / L), nrm{-t.y, t.x};
        for (float s = 1.2f; s < L - .6f; s += 2.4f) {
          vec2 mid = a + t * s;
          vec2 c = mid + nrm * 1.15f;
          if (gtamsInWaterPoly(c.x, c.y)) c = mid - nrm * 1.15f;
          if (!owned(c) || !gtamsAside(&c.x, &c.y, .35f) || !gtamsDressOpen(c.x, c.y)) continue;
          gtamsBollard(c, fine);
        }
      }
    };
    if (gtamsHitsTile(GTAMS_GELDERSEKADE, GTAMS_GELDERSEKADE_N, x0, x1, z0, z1)) quay(GTAMS_GELDERSEKADE, GTAMS_GELDERSEKADE_N);
    if (gtamsHitsTile(GTAMS_KLOVENIERSBURGWAL, GTAMS_KLOVENIERSBURGWAL_N, x0, x1, z0, z1)) quay(GTAMS_KLOVENIERSBURGWAL, GTAMS_KLOVENIERSBURGWAL_N);
    for (int i = 0; i < GTAMS_WATERS_N; i++)
      if (gtamsHitsTile(GTAMS_WATERS[i].p, GTAMS_WATERS[i].n, x0, x1, z0, z1)) quay(GTAMS_WATERS[i].p, GTAMS_WATERS[i].n);
  }
  void gtamsNear(float x0, float x1, float z0, float z1) {
    gtamsGround(x0, x1, z0, z1, true);
    if (gtamsOwnerTile(x0, x1, z0, z1))
      gtamsCap(GTAMS_SQUARE, GTAMS_SQUARE_TRI, GTAMS_SQUARE_TRI_N, .028f, S(0x6a5346, M_PAVER, .84f));
    gtamsBaseline(x0, x1, z0, z1, true);
    if (gtamsHitsTile(GTAMS_GELDERSEKADE, GTAMS_GELDERSEKADE_N, x0, x1, z0, z1)) gtamsWaterPoly(GTAMS_GELDERSEKADE, GTAMS_GELDERSEKADE_N);
    if (gtamsHitsTile(GTAMS_KLOVENIERSBURGWAL, GTAMS_KLOVENIERSBURGWAL_N, x0, x1, z0, z1)) gtamsWaterPoly(GTAMS_KLOVENIERSBURGWAL, GTAMS_KLOVENIERSBURGWAL_N);
    gtamsShops(x0, x1, z0, z1);
    gtamsRetailFronts(x0, x1, z0, z1);
    gtamsStreetLife(x0, x1, z0, z1);
    gtamsStreetDress(x0, x1, z0, z1, true);
    gtamsBikeRacks(x0, x1, z0, z1);
    gtamsCanalExits(x0, x1, z0, z1);
    if (!gtamsOwnerTile(x0, x1, z0, z1)) return;
    lights.push_back({{0, 4.2f, 28}, rgb(0xffd2a0), 16.f, .55f});
    lights.push_back({{18, 4.2f, -42}, rgb(0xffd2a0), 14.f, .5f});
    lights.push_back({{-25, 4.2f, 70}, rgb(0xffd2a0), 14.f, .5f});
    gtamsWaag(true);
  }
  void gtamsFar(float x0, float x1, float z0, float z1) {
    farView = true;
    gtamsGround(x0, x1, z0, z1, false);
    gtamsBaseline(x0, x1, z0, z1, false);
    if (gtamsHitsTile(GTAMS_GELDERSEKADE, GTAMS_GELDERSEKADE_N, x0, x1, z0, z1)) gtamsWaterPoly(GTAMS_GELDERSEKADE, GTAMS_GELDERSEKADE_N);
    if (gtamsHitsTile(GTAMS_KLOVENIERSBURGWAL, GTAMS_KLOVENIERSBURGWAL_N, x0, x1, z0, z1)) gtamsWaterPoly(GTAMS_KLOVENIERSBURGWAL, GTAMS_KLOVENIERSBURGWAL_N);
    gtamsShops(x0, x1, z0, z1);
    gtamsRetailFronts(x0, x1, z0, z1);
    gtamsStreetDress(x0, x1, z0, z1, false);
    if (gtamsOwnerTile(x0, x1, z0, z1)) gtamsWaag(false);
    farView = false;
  }
  void gtamsWater() {
    // Canal water is already on the owner tile. The water tile only needs the far horizon.
    horizon();
  }
