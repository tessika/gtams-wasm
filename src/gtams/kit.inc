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
  // The tile being built (set by the TK_GTAMS cases). A canal touches dozens of tiles, and each used to draw
  // the whole canal and all its quay walls; now each draws the triangles and edges that reach into it.
  float tileX0 = -1e9f, tileX1 = 1e9f, tileZ0 = -1e9f, tileZ1 = 1e9f;
  bool offTile(float ax0, float ax1, float az0, float az1) const { return ax1 < tileX0 - 1 || ax0 > tileX1 + 1 || az1 < tileZ0 - 1 || az0 > tileZ1 + 1; }
  // The bank of a pond in a big park (the Vondelpark) has no quay railing. Point just outside the water.
  static bool gtamsParkBank(vec2 o) {
    static const std::vector<int> big = [] {
      std::vector<int> v;
      for (int i = 0; i < GREENS_N; i++)
        if (GREENS[i].stage == 0 && std::fabs(gtamsArea(GREENS[i].p, GREENS[i].n)) > 20000.f) v.push_back(i);
      return v;
    }();
    for (int i : big)
      if (gtamsPointIn(o.x, o.y, GREENS[i].p, GREENS[i].n)) return true;
    return false;
  }
  void gtamsQuayRing(const vec2 *p, int n, bool solidOn) {
    MB wall = mb();
    wall.st = S(0x6d4336, M_BRICK, .88f);
    MB cope = mb();
    cope.st = S(0xb7b0a4, M_STONE, .72f, 0, .35f);
    const bool flip = gtamsArea(p, n) > 0;
    for (int i = 0; i < n; i++) {
      vec2 a = p[i], b = p[(i + 1) % n];
      if (offTile(std::min(a.x, b.x), std::max(a.x, b.x), std::min(a.y, b.y), std::max(a.y, b.y))) continue;
      if ((a.x == b.x && (a.x <= MAP_X0 || a.x >= MAP_X1)) || (a.y == b.y && (a.y <= MAP_Z0 || a.y >= MAP_Z1))) continue;  // the edge of the map: `horizon` carries the water on
      if (a.x == b.x || a.y == b.y) {  // where two map strips cut one canal: water goes on, no quay there
        bool open = true;
        for (float k : {.1f, .5f, .9f})
          for (float o : {-.4f, .4f}) {
            const vec2 q = a + (b - a) * k;
            open = open && gtamsInWaterPoly(q.x + (a.x == b.x ? o : 0.f), q.y + (a.x == b.x ? 0.f : o));
          }
        if (open) continue;
      }
      if (flip) std::swap(a, b);
      vec2 d = b - a;
      float L = len(d);
      // In pieces: some outlines run 160 m straight, four tiles long, and such a wall went missing in front of the player.
      const int pcs = std::max(1, (int)ceilf(L / 16));
      auto piece = [&](int k, vec2 &u, vec2 &v) {
        u = a + d * ((float)k / pcs), v = a + d * ((k + 1.f) / pcs);
        return !offTile(std::min(u.x, v.x), std::max(u.x, v.x), std::min(u.y, v.y), std::max(u.y, v.y));
      };
      vec2 pu, pv;
      for (int k = 0; k < pcs; k++) {
        if (!piece(k, pu, pv)) continue;
        const vec3 a0{pu.x, GTAMS_CANAL_BED, pu.y}, b0{pv.x, GTAMS_CANAL_BED, pv.y}, b1{pv.x, .18f, pv.y}, a1{pu.x, .18f, pu.y};
        wall.quad(a0, b0, b1, a1);
        wall.quad(b0, a0, a1, b1);
      }
      if (L < .2f) continue;
      vec2 t = d * (1.f / L), outv{t.y, -t.x};
      vec2 mid = (a + b) * .5f;
      if (gtamsInWaterPoly(mid.x + outv.x * .4f, mid.y + outv.y * .4f)) outv = outv * -1.f;
      for (int k = 0; k < pcs; k++) {
        if (!piece(k, pu, pv)) continue;
        vec2 ia = pu - outv * .02f, ib = pv - outv * .02f, oa = pu + outv * .28f, ob = pv + outv * .28f;
        cope.quad({ia.x, .20f, ia.y}, {ib.x, .20f, ib.y}, {ob.x, .20f, ob.y}, {oa.x, .20f, oa.y});
        cope.quad({oa.x, .20f, oa.y}, {ob.x, .20f, ob.y}, {ib.x, .20f, ib.y}, {ia.x, .20f, ia.y});
      }
      const bool bridge = gtamsOnBridge(mid.x, mid.y);
      const bool climbable = gtamsCanalClimbable(mid.x - outv.x * .9f, mid.y - outv.y * .9f);
      bool ladder = false;
      if (!bridge && climbable && L >= 4.f) {
        float walked = i == 0 ? 8.f : 0.f;
        for (float s = walked; s < L - 2.f; s += 22.f)
          if (fabsf(L * .5f - s) < 1.3f) ladder = true;
      }
      if (ladder && L < 30) continue;
      // Railing and wall in runs of about a metre, not one per edge tested at its middle: a long edge
      // ran its railing (and an invisible wall) straight across a bridge. None where both sides are
      // water (two canal outlines overlapping).
      MB rail = mb();
      rail.st = S(0x1c3a24, M_METAL, .42f);
      const int cuts = std::max(1, (int)ceilf(L));
      float from = -1;
      for (int k = 0; k <= cuts; k++) {
        const float s0 = L * k / cuts;
        bool open_ = false;
        if (k < cuts) {
          const vec2 c = a + t * (L * (k + .5f) / cuts), o = c + outv * .4f, q = c - outv * .4f;
          open_ = !offTile(c.x, c.x, c.y, c.y) && !gtamsOnBridge(c.x, c.y) && !gtamsParkBank(o) && !(gtamsInWaterPoly(o.x, o.y) && gtamsInWaterPoly(q.x, q.y));
        }
        if (open_ && from < 0) from = s0;
        if (open_ || from < 0) continue;
        const vec2 ra = a + t * from + outv * .16f, rb = a + t * s0 + outv * .16f;
        rail.cyl({ra.x, .22f, ra.y}, {ra.x, 1.02f, ra.y}, .035f, .035f, 6);
        rail.cyl({ra.x, .98f, ra.y}, {rb.x, .98f, rb.y}, .03f, .03f, 6);
        rail.cyl({ra.x, .58f, ra.y}, {rb.x, .58f, rb.y}, .024f, .024f, 6);
        if (solidOn && s0 - from >= .9f) {
          const vec2 c = a + t * ((from + s0) * .5f) + outv * .08f;
          // Tall enough that a walk stops at the quay. A jump can still clear it into the canal.
          solid(SOL_BOX, {c.x, 0, c.y}, {(s0 - from) * .5f, 0, .18f}, atan2f(t.y, t.x), GTAMS_CANAL_BED, 1.02f, 1.02f, SF_BRICK, true);
        }
        from = -1;
      }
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
  // One straight piece of a way ribbon (carriageway, pavement, bike path). Two junction fixes:
  //  - a pavement or bike ribbon (offset from its street) is not painted where it runs onto ANOTHER
  //    street's carriageway: it lies outside its own road by construction, so any road under it
  //    is the street it meets (tools/harness/ribbons.cpp measures what this removes);
  //  - consecutive pieces of the same ribbon are joined at the bend: drawn as separate quads they
  //    left a wedge-shaped gap on the outside of every curve.
  vec2 ribLastB{1e9f, 1e9f}, ribLastN{0, 0};
  float ribLastW = -1, ribLastOff = 0, ribLastY = 0;
  // A flat paving quad, cut exactly at the quay edge: what lies over open water is left out, or the
  // street looks walkable where the ground is canal (Groenburgwal / Staalkade). Decks keep theirs.
  void gtamsPave(MB &m, vec2 a, vec2 b, vec2 c, vec2 d, float y) {
    const float x0 = std::min({a.x, b.x, c.x, d.x}), x1 = std::max({a.x, b.x, c.x, d.x}), z0 = std::min({a.y, b.y, c.y, d.y}), z1 = std::max({a.y, b.y, c.y, d.y});
    std::vector<Poly> land{Poly{a, b, c, d}}, deck;
    bool cut = false;
    auto water = [&](const vec2 *p, const int tri[][3], int tn, const GtamsBBox &bx) {
      if (giReady && (bx.x0 > x1 || bx.x1 < x0 || bx.z0 > z1 || bx.z1 < z0)) return;
      for (int i = 0; i < tn; i++) {
        vec2 T[3] = {p[tri[i][0]], p[tri[i][1]], p[tri[i][2]]};
        if (std::min({T[0].x, T[1].x, T[2].x}) > x1 || std::max({T[0].x, T[1].x, T[2].x}) < x0 || std::min({T[0].y, T[1].y, T[2].y}) > z1 ||
            std::max({T[0].y, T[1].y, T[2].y}) < z0)
          continue;
        const float w = (T[1].x - T[0].x) * (T[2].y - T[0].y) - (T[1].y - T[0].y) * (T[2].x - T[0].x);
        if (fabsf(w) < 1e-4f) continue;
        if (w < 0) std::swap(T[1], T[2]);
        std::vector<Poly> rest;
        for (Poly q : land) {
          for (int e = 0; e < 3 && q.size() >= 3; e++) {
            const vec2 o = T[e], g = T[(e + 1) % 3] - o, in{-g.y, g.x};
            Poly off = clipPoly(q, o, in * -1.f);
            if (off.size() >= 3 && fabsf(polyArea(off)) > .002f) rest.push_back(off);
            q = clipPoly(q, o, in);
          }
          if (q.size() < 3 || fabsf(polyArea(q)) < .002f) continue;
          vec2 mid{0, 0};
          for (vec2 v : q) mid = mid + v * (1.f / q.size());
          if (gtamsOnBridge(mid.x, mid.y)) deck.push_back(q);
          cut = true;
        }
        land.swap(rest);
      }
    };
    for (const GtamsUnit &u : GTAMS_UNITS)
      for (int i = 0; i < u.waterN; i++)
        if (u.waters[i].p) water(u.waters[i].p, u.waters[i].tri, u.waters[i].tn, giReady ? gi.water[gi.waOff[u.slot] + i] : GtamsBBox{});
    if (!cut) return gtamsFlatQuad(m, a, b, c, d, y, true);
    for (auto *set : {&land, &deck})
      for (const Poly &q : *set)
        for (size_t k = 1; k + 1 < q.size(); k += 2) {
          const vec2 e = k + 2 < q.size() ? q[k + 2] : q[k + 1];
          gtamsFlatQuad(m, q[0], q[k], q[k + 1], e, y, true);
        }
  }
  // Cycle paths lie on top of roads and pavements and run on through the crossings. Their white edge (kind -1) stops
  // where it would run over another cycle path or a road, so meeting paths read as one surface.
  static constexpr float GTAMS_CYCLE_Y = .071f;
  void gtamsRibbonSeg(MB &m, vec2 a, vec2 b, float width, float offset, float y, int kind = 0) {
    vec2 d = b - a;
    float L = len(d);
    if (L < .15f) return;
    vec2 t = d * (1.f / L), nrm{-t.y, t.x};
    const float hw = width * .5f;
    const bool side = fabsf(offset) > .01f && kind != 1;
    if (kind == 1 && y != GTAMS_CYCLE_Y) y += .015f;  // on a bridge deck: above the road ribbon there
    // the joint with the previous piece, when this one continues it
    if (len(a - ribLastB) < .05f && fabsf(ribLastW - width) < .01f && fabsf(ribLastOff - offset) < .01f && fabsf(ribLastY - y) < .002f &&
        dot(ribLastN, nrm) < .9995f) {
      const vec2 c0 = a + ribLastN * offset, c1 = a + nrm * offset;
      if (!side || !gtamsInCarriage((c0.x + c1.x) * .5f, (c0.y + c1.y) * .5f))
        gtamsPave(m, c0 + ribLastN * hw, c1 + nrm * hw, c1 - nrm * hw, c0 - ribLastN * hw, y);
    }
    ribLastB = b, ribLastN = nrm, ribLastW = width, ribLastOff = offset, ribLastY = y;
    auto piece = [&](float s0, float s1) {
      // short steps, so a piece at a bridge mouth is judged on its own
      const int steps = std::max(1, (int)ceilf((s1 - s0) / 3.f));
      for (int k = 0; k < steps; k++) {
        const float e0 = s0 + (s1 - s0) * k / steps, e1 = s0 + (s1 - s0) * (k + 1) / steps;
        const vec2 c0 = a + t * e0 + nrm * offset, c1 = a + t * e1 + nrm * offset;
        gtamsPave(m, c0 + nrm * hw, c1 + nrm * hw, c1 - nrm * hw, c0 - nrm * hw, y);
      }
    };
    if (kind == 1)  // a round end at both vertices closes the gaps at bends and where one way continues in the next
      for (vec2 v : {a, b}) {
        const vec2 c = v + nrm * offset;
        const float q = hw * .7071f;
        gtamsPave(m, c - t * q + nrm * q, c + nrm * hw, c - nrm * hw, c - t * q - nrm * q, y);
        gtamsPave(m, c + nrm * hw, c + t * q + nrm * q, c + t * q - nrm * q, c - nrm * hw, y);
        gtamsPave(m, c - t * hw, c - t * q + nrm * q, c - t * q - nrm * q, c - t * hw, y);
        gtamsPave(m, c + t * q + nrm * q, c + t * hw, c + t * hw, c + t * q - nrm * q, y);
      }
    if (!side) {
      piece(0, L);
      return;
    }
    // pavement / bike ribbon: draw the runs that stay off other streets' carriageways
    const int n = std::max(1, (int)ceilf(L / (kind < 0 ? .25f : 1.f)));
    float run0 = -1;
    for (int i = 0; i < n; i++) {
      const float s0 = L * i / n, s1 = L * (i + 1) / n;
      const vec2 c = a + t * ((s0 + s1) * .5f) + nrm * offset;
      const bool keep = kind < 0 ? !gtamsInCarriage(c.x, c.y, 0) && !gtamsInCyclePath(c.x, c.y) : !gtamsInCarriage(c.x, c.y);
      if (keep && run0 < 0) run0 = s0;
      if (!keep && run0 >= 0) piece(run0, s0), run0 = -1;
    }
    if (run0 >= 0) piece(run0, L);
  }
  void gtamsRibbon(const vec2 *p, int n, float width, float offset, float y, Finish fin) {
    MB m = mb();
    m.st = fin;
    for (int i = 0; i + 1 < n; i++) gtamsRibbonSeg(m, p[i], p[i + 1], width, offset, y);
  }
  void gtamsBikeRacks(float x0, float x1, float z0, float z1) {
    // A fietsnietje is 1.9 m long with its solid box. Small alleys and steegjes keep it out:
    // racks stand only on a pavement wide enough to walk past, never inside a narrow way.
    // The Damrak – Rokin corridor parks bikes shoulder to shoulder like the real streets:
    // same gates, denser spacing and a budget lifted from 16 to 48 per tile.
    const bool dense = gtamsCorridorDense((x0 + x1) * .5f, (z0 + z1) * .5f);
    const int cap = dense ? 48 : 16;
    const float spacing = dense ? 3.2f : 5.5f;
    int placed = 0;
    auto row = [&](const GtamsWay *ways, int n) {
      for (int i = 0; i < n && placed < cap; i++) {
        const GtamsWay &w = ways[i];
        if (w.kind != 2 || w.width < 3.2f || !gtamsHitsTile(w.p, w.n, x0, x1, z0, z1)) continue;
        float walked = 0;
        for (int k = 0; k + 1 < w.n && placed < cap; k++) {
          vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
          float L = len(d);
          if (L < 1.2f) continue;
          vec2 t = d * (1.f / L), nrm{-t.y, t.x};
          walked += L;
          if (walked < spacing) continue;
          walked = 0;
          vec2 c = (a + b) * .5f + nrm * w.offset;
          if (fabsf(w.offset) < .01f) {
            // A pedestrian street of its own (not a sidewalk ribbon): the rack goes to its edge,
            // and only where the street is 8 m between the buildings, so the middle stays walkable.
            if (w.width < 4.f || gtamsStreetCorridor(c.x, c.y) < 8.f) continue;
            c = c + nrm * (((i + k) & 1 ? 1.f : -1.f) * (w.width * .5f - .6f));
          }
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
    for (const GtamsUnit &u : GTAMS_UNITS) row(u.ways, u.wayN);
  }
  void gtamsWays(float x0, float x1, float z0, float z1) {
    const float pad = 1.2f;
    for (int i = 0; i < GTAMS_WAYS_N; i++) {
      const GtamsWay &w = GTAMS_WAYS[i];
      if (!gtamsHitsTile(w.p, w.n, x0, x1, z0, z1)) continue;
      Finish fin = w.kind == 1   ? S(0xc4161c, M_ASPHALT, .58f)
                   : w.kind == 2 ? GTAMS_PAVEMENT
                   : w.kind == 3 ? S(0x2c2e32, M_ASPHALT, .86f)
                                 : S(GTAMS_KLINKER, M_PAVER, .92f);
      float y = w.kind == 1 ? GTAMS_CYCLE_Y : w.kind == 2 ? .068f : w.kind == 3 ? .040f : .038f;
      MB m = mb();
      m.st = fin;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1];
        if (!gtamsClipSeg(a, b, x0 - pad, x1 + pad, z0 - pad, z1 + pad)) continue;
        float ry = y, by = 0;
        vec2 mid = (a + b) * .5f;
        if (gtamsOnBridge(mid.x, mid.y, &by)) ry = by + .02f;
        else if (gtamsInWaterPoly(mid.x, mid.y) || gtamsInWaterPoly(a.x, a.y) || gtamsInWaterPoly(b.x, b.y)) continue;
        gtamsRibbonSeg(m, a, b, w.width, w.offset, ry, w.kind);
        if (w.kind == 1) {
          float side = w.offset >= 0 ? 1.f : -1.f;
          if (fabsf(w.offset) < .01f) side = 1.f;
          m.st = S(0xcfc6b8, M_STONE, .7f);
          gtamsRibbonSeg(m, a, b, .16f, w.offset + side * (w.width * .5f + .08f), .074f, -1);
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
      if (offTile(std::min({a.x, b.x, c.x}), std::max({a.x, b.x, c.x}), std::min({a.y, b.y, c.y}), std::max({a.y, b.y, c.y}))) continue;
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
      deck.st = S(GTAMS_KLINKER, M_PAVER, .88f);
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
            const bool wl = gtamsBridgeRail(b, (cl0 + cl1) * .5f, n), wr = gtamsBridgeRail(b, (cr0 + cr1) * .5f, n * -1.f);
            if (wl) rail.cyl({cl0.x, y0 + .92f, cl0.y}, {cl1.x, y1 + .92f, cl1.y}, .035f, .035f, 6);
            if (wl) rail.cyl({cl0.x, y0 + .52f, cl0.y}, {cl1.x, y1 + .52f, cl1.y}, .028f, .028f, 6);
            if (wr) rail.cyl({cr0.x, y0 + .92f, cr0.y}, {cr1.x, y1 + .92f, cr1.y}, .035f, .035f, 6);
            if (wr) rail.cyl({cr0.x, y0 + .52f, cr0.y}, {cr1.x, y1 + .52f, cr1.y}, .028f, .028f, 6);
            if (wl) rail.cyl({cl0.x, y0, cl0.y}, {cl0.x, y0 + .96f, cl0.y}, .038f, .038f, 6);
            if (wr) rail.cyl({cr0.x, y0, cr0.y}, {cr0.x, y0 + .96f, cr0.y}, .038f, .038f, 6);
          }
        }
        walked += L;
      }
    }
  }
  // The window pattern of a mass wall without house fronts (back yards, very tall blocks): brick with sash windows, a
  // third each of the shader's tenement, pre-war and dark brick patterns, never its office grids. The Nieuwmarkt base
  // unit keeps its own.
  static float gtamsWallStyle(unsigned seed) {
    static const int st[] = {0, 1, 7};
    return st[seed % 3] / 8.f;
  }
  void gtamsMasses(float x0, float x1, float z0, float z1, bool fine) {
    static const unsigned brick[] = {0x8d5b43, 0x7a4638, 0x9a6248, 0x6e4034, 0xa56a4c, 0x84503c, 0x734838};
    for (int i = 0; i < GTAMS_MASSES_N; i++) {
      const GtamsMass &b = GTAMS_MASSES[i];
      if (gtamsLandmarkOf(b) >= 0) {  // a landmark draws its own model (landmarks.inc)
        gtamsLandmark(b, x0, x1, z0, z1, fine);
        continue;
      }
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
    // The base tables hold Nieuwmarkt only; a tile outside their bounds (half-open, the same
    // test every C-unit kit uses) pays nothing for them. The city-wide passes that
    // gtamsNear/gtamsFar also carry run before and after this, untouched.
    if (x1 < GTAMS_BASE_X0 || x0 > GTAMS_BASE_X1 || z1 < GTAMS_BASE_Z0 || z0 > GTAMS_BASE_Z1) return;
#ifdef __EMSCRIPTEN__
    const double bt0 = emscripten_get_now();
#endif
    gtamsWays(x0, x1, z0, z1);
    gtamsWaters(x0, x1, z0, z1);
    gtamsBridges(x0, x1, z0, z1, fine);
    gtamsMasses(x0, x1, z0, z1, fine);
#ifdef __EMSCRIPTEN__
    // The audit's base figure lumps every pass gtamsNear/gtamsFar carries; this separates the
    // boundable base-table scans (ways/waters/bridges/masses over GTAMS_*) from the city-wide
    // passes around them, so an early-out here can be judged by number, not by guess.
    const double bt = emscripten_get_now() - bt0;
    if (farView) gAudit.farTabMs += bt;
    else gAudit.msBaseTab += bt;
#endif
  }
  // Unique A-01 meshes and collision live on the tile that contains the spawn, so neighbouring tiles do not restack the Waag.
  static bool gtamsOwnerTile(float x0, float x1, float z0, float z1) {
    return GTAMS_SPAWN.x >= x0 && GTAMS_SPAWN.x < x1 && GTAMS_SPAWN.z >= z0 && GTAMS_SPAWN.z < z1;
  }
  // The real coffeeshop closest to a street point (GTAMS_SHOPS index), -1 when none is close, and its named board.
  static int gtamsCoffeeShopAt(float x, float z) {
    fascias();  // makes sure the named boards exist
    static const std::vector<char> corner = [] {  // these have their own front (coffee_corners.inc)
      std::vector<char> o(GTAMS_SHOPS_N);
      for (int i = 0; i < GTAMS_SHOPS_N; i++) o[i] = gtamsCornerShop(GTAMS_SHOPS[i].id);
      return o;
    }();
    int best = -1;
    float bd = 13.f * 13.f;
    for (int i = 0; i < GTAMS_SHOPS_N; i++) {
      if (gtamsCoffeeOf[i] < 0 || corner[i]) continue;
      float dx = GTAMS_SHOPS[i].x - x, dz = GTAMS_SHOPS[i].z - z;
      float d = dx * dx + dz * dz;
      if (d < bd) bd = d, best = i;
    }
    return best;
  }
  static int gtamsCoffeeFasciaAt(float x, float z) {
    const int i = gtamsCoffeeShopAt(x, z);
    return i < 0 ? -1 : gtamsCoffeeOf[i];
  }
  // The house a coffeeshop is in: the one with the street wall nearest to its address that can take a front.
  static const GtamsMass *gtamsCoffeeWall(int shop) {
    static const std::vector<const GtamsMass *> v = [] {
      std::vector<const GtamsMass *> o(GTAMS_SHOPS_N, nullptr);
      std::vector<float> best(GTAMS_SHOPS_N, 13.f * 13.f);
      for (const GtamsUnit &u : GTAMS_UNITS) {
        if (!u.fronts) continue;
        for (int i = 0; i < u.massN; i++) {
          const GtamsMass &b = u.masses[i];
          if (b.h < 6.f) continue;
          int near = -1;
          for (int s = 0; s < GTAMS_SHOPS_N && near < 0; s++)
            if (fabsf(GTAMS_SHOPS[s].x - b.cx) < 60 && fabsf(GTAMS_SHOPS[s].z - b.cz) < 60) near = s;
          if (near < 0 || gtamsLandmarkOf(b) >= 0) continue;
          for (int e = 0; e < b.n; e++) {
            const vec2 a = b.p[e], d = b.p[(e + 1) % b.n] - a, mid = a + d * .5f;
            const float w = len(d);
            const int s = w < 4.4f ? -1 : gtamsCoffeeShopAt(mid.x, mid.y);
            if (s < 0) continue;
            const float q = (mid.x - GTAMS_SHOPS[s].x) * (mid.x - GTAMS_SHOPS[s].x) + (mid.y - GTAMS_SHOPS[s].z) * (mid.y - GTAMS_SHOPS[s].z);
            if (q >= best[s]) continue;
            vec2 in = vec2{-d.y, d.x} * (1.f / w);
            if (gtamsArea(b.p, b.n) < 0) in = in * -1.f;
            const vec2 out = mid - in * 2.2f;
            if (gtamsInsideMass(out.x, out.y) || gtamsInWater(out.x, out.y) || gtamsStreetDist(out.x, out.y) > u.shopStreetReach || gtamsStreetCorridor(out.x, out.y) < 6.2f) continue;
            best[s] = q, o[s] = &b;
          }
        }
      }
      return o;
    }();
    return shop < 0 ? nullptr : v[shop];
  }
  // Sanity check: is this wall point already spoken for by a branded retail front? Branded fronts
  // (the real businesses) own their walls; the random block fronts below must not double-allocate
  // the same fascia, which z-fights into two overlapping signs. Deterministic, so tile builds on
  // worker threads stay race-free and order-independent.
  static bool gtamsRetailOwnsWall(float x, float z) {
    for (int i = 0; i < GTAMS_RETAIL_N; i++) {
      const GtamsRetail &s = GTAMS_RETAIL[i];
      if (s.status != 0) continue;
      if (gtamsRetailBoard(i) < 0) continue;
      float dx = s.x - x, dz = s.z - z;
      if (dx * dx + dz * dz < 16.f) return true;  // within 4 m of a branded front's anchor
    }
    return false;
  }
  // The Damrak – Rokin – Nieuwendijk – Spuistraat – Dam corridor is the tourist shopping heart.
  // Damrak runs diagonally from the station mouth (x≈-137, z≈-462) down to Dam (x≈-470, z≈-70),
  // so the window is the whole western box the street thread crosses: x[-560,-100), z[-530,360).
  // That covers C-01..C-05, C-08, C-09 and the base-map Warmoesstraat/Oudezijds tourist streets,
  // and stops short of the deep Jordaan and the east base map. The cap still bounds a tile.
  static bool gtamsCorridorDense(float cx, float cz) {
    return cx >= -560.f && cx < -100.f && cz >= -530.f && cz < 360.f;
  }
  // fascias() starts with this many generic Dutch trade boards (BRUIN CAFE .. PROEFLOKAAL); every
  // board after them is a named brand, a coffeeshop or a hotel and is only drawn at its address.
  static constexpr int GTAMS_GENERIC_FASCIA = 16;
  struct GtamsShopAt {
    vec2 mid, inward;
    float w;
    int fascia;
  };
  std::vector<GtamsShopAt> gtamsShopsAt;  // every front this tile drew, for the terraces and A-boards (street_extras.inc)
  // ---- storefront guards (defects round, user 2027-01-01) ------------------------------------
  // A closed courtyard is a garden, not a shopfront: anonymous boards must not face the lawn inside
  // a block (the C-23 seam had two). PLAZA_GARDEN is the grass the plazas pass bakes there; rasterise
  // it once into a 2 m occupancy grid so a wall edge asks with one lookup and its eight neighbours.
  static const std::vector<char> &gtamsGardenGrid() {
    static std::once_flag once;
    static std::vector<char> g;
    std::call_once(once, [&] {
      const float cs = 2.f;
      const int nx = (int)((MAP_X1 - MAP_X0) / cs) + 2, nz = (int)((MAP_Z1 - MAP_Z0) / cs) + 2;
      g.assign((size_t)nx * nz, 0);
      for (int t = 0; t < PLAZA_GARDEN_N; t++) {
        const vec2 &a = PLAZA_GARDEN[t][0], &b = PLAZA_GARDEN[t][1], &c = PLAZA_GARDEN[t][2];
        int ix0 = std::max(0, (int)((std::min(a.x, std::min(b.x, c.x)) - MAP_X0) / cs));
        int ix1 = std::min(nx - 1, (int)((std::max(a.x, std::max(b.x, c.x)) - MAP_X0) / cs));
        int iz0 = std::max(0, (int)((std::min(a.y, std::min(b.y, c.y)) - MAP_Z0) / cs));
        int iz1 = std::min(nz - 1, (int)((std::max(a.y, std::max(b.y, c.y)) - MAP_Z0) / cs));
        for (int j = iz0; j <= iz1; j++)
          for (int i = ix0; i <= ix1; i++) {
            float px = MAP_X0 + (i + .5f) * cs, pz = MAP_Z0 + (j + .5f) * cs;
            float d1 = (px - a.x) * (b.y - a.y) - (b.x - a.x) * (pz - a.y);
            float d2 = (px - b.x) * (c.y - b.y) - (c.x - b.x) * (pz - b.y);
            float d3 = (px - c.x) * (a.y - c.y) - (a.x - c.x) * (pz - c.y);
            // Inside means the point is on the inner side of all three edges. The triangles wind either
            // way, so take the winding from the cross product and ask with it: a plain sign test also
            // calls the wedge outside one corner "inside", and that wedged the whole map open.
            const float crs = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y);
            const float s = crs >= 0 ? -1.f : 1.f;
            if (s * d1 >= 0 && s * d2 >= 0 && s * d3 >= 0) g[(size_t)j * nx + i] = 1;
          }
      }
      // And the small greens the greens pass bakes inside a block: enclosed the way the plaza baker
      // judges it, less than an eighth of the ring on a street. A park fails that test and keeps its
      // fronts (park frontage is real frontage); a yard behind the houses does not.
      for (int i = 0; i < GREENS_N; i++) {
        const vec2 *p = GREENS[i].p;
        const int n = GREENS[i].n;
        float a2 = 0, bx0 = 1e9f, bx1 = -1e9f, bz0 = 1e9f, bz1 = -1e9f;
        for (int e = 0; e < n; e++) {
          const vec2 a = p[e], b = p[(e + 1) % n];
          a2 += a.x * b.y - b.x * a.y;
          bx0 = std::min(bx0, a.x);
          bx1 = std::max(bx1, a.x);
          bz0 = std::min(bz0, a.y);
          bz1 = std::max(bz1, a.y);
        }
        if (std::fabs(a2) * .5f > 30000.f) continue;
        int near = 0, tot = 0;
        for (int e = 0; e < n; e++) {
          const vec2 a = p[e], b = p[(e + 1) % n];
          const float el = len(b - a);
          if (el < 2.f) continue;
          for (float d = 1.f; d < el; d += 4.f) {
            const vec2 q = a + (b - a) * (d / el);
            tot++;
            if (gtamsStreetDist(q.x, q.y) < 3.5f) near++;
          }
        }
        if (!tot || near * 100 >= tot * 12) continue;  // open onto a street: a square, not a yard
        int ix0 = std::max(0, (int)((bx0 - MAP_X0) / cs));
        int ix1 = std::min(nx - 1, (int)((bx1 - MAP_X0) / cs));
        int iz0 = std::max(0, (int)((bz0 - MAP_Z0) / cs));
        int iz1 = std::min((int)(g.size() / nx) - 1, (int)((bz1 - MAP_Z0) / cs));
        for (int j = iz0; j <= iz1; j++)
          for (int i2 = ix0; i2 <= ix1; i2++) {
            const float px = MAP_X0 + (i2 + .5f) * cs, pz = MAP_Z0 + (j + .5f) * cs;
            if (gtamsPointIn(px, pz, p, n)) g[(size_t)j * nx + i2] = 1;
          }
      }
    });
    return g;
  }
  static bool gtamsGardenFacing(float x, float z) {
    // One cell: the lawn must be right in front of this wall. A ring would also flag a wall across
    // the street from someone else's courtyard, which wears its front as usual.
    const std::vector<char> &g = gtamsGardenGrid();
    const float cs = 2.f;
    const int nx = (int)((MAP_X1 - MAP_X0) / cs) + 2;
    int ix = (int)((x - MAP_X0) / cs), iz = (int)((z - MAP_Z0) / cs);
    if (ix >= 0 && iz >= 0 && ix < nx && iz < (int)g.size() / nx) return g[(size_t)iz * nx + ix] != 0;
    return false;
  }
  // Two boards on one wall plane z-fight (fronts.cpp counts them, the eye sees flicker): remember
  // every span placed, wherever the next tile is, and refuse a new one overlapping it on that plane.
  struct Span {
    vec2 a{}, r{};
    float w = 0;
    vec2 org{};  // the tile that placed it: a rebuild purges its own, never a neighbour's
  };
  static int gtamsSpanNx() { return (int)((MAP_X1 - MAP_X0) / 12.f) + 2; }
  static int gtamsSpanNz() { return (int)((MAP_Z1 - MAP_Z0) / 12.f) + 3; }
  static std::vector<std::vector<Span>> &gtamsSpanCells() {
    static std::vector<std::vector<Span>> cells;
    if (cells.empty()) cells.resize((size_t)gtamsSpanNx() * gtamsSpanNz());  // one integer geometry, add and ask agree
    return cells;
  }
  static void gtamsSpanAdd(vec2 o, vec2 r, float w, vec2 org) {
    auto &cells = gtamsSpanCells();
    const int nx = gtamsSpanNx(), nz = gtamsSpanNz();
    for (float u : {0.f, .5f, 1.f}) {
      vec2 p = o + r * (w * u);
      int i = (int)((p.x - MAP_X0) / 12.f), j = (int)((p.y - MAP_Z0) / 12.f);
      if (i >= 0 && j >= 0 && i < nx && j < nz) cells[(size_t)j * nx + i].push_back({o, r, w, org});
    }
  }
  static bool gtamsSpanHits(vec2 o, vec2 r, float w) {
    const auto &cells = gtamsSpanCells();
    const int nx = gtamsSpanNx(), nz = gtamsSpanNz();
    vec2 m = o + r * (w * .5f);
    int ix = (int)((m.x - MAP_X0) / 12.f), iz = (int)((m.y - MAP_Z0) / 12.f);
    for (int j = iz - 1; j <= iz + 1; j++)
      for (int i = ix - 1; i <= ix + 1; i++) {
        if (i < 0 || j < 0 || i >= nx || j >= nz) continue;
        for (const Span &s : cells[(size_t)j * nx + i]) {
          vec2 sn{-s.r.y, s.r.x};
          vec2 d = m - (s.a + s.r * (s.w * .5f));
          if (fabsf(dot(d, sn)) > .5f) continue;                   // not the same wall plane
          if (fabsf(dot(r, s.r)) < .9f) continue;                  // not facing the same way
          if (fabsf(dot(d, r)) >= (w + s.w) * .5f - .05f) continue;  // spans do not overlap
          return true;
        }
      }
    return false;
  }

  void gtamsShops(float x0, float x1, float z0, float z1) {
    // A tile can be built again when it streams back in: purge the spans of this tile first, or the
    // rebuild would refuse every front against its own earlier record.
    {
      auto &cells = gtamsSpanCells();
      const int nx = gtamsSpanNx(), nz = gtamsSpanNz();
      const int j0 = std::max(0, (int)((z0 - MAP_Z0) / 12.f) - 1), j1 = std::min(nz - 1, (int)((z1 - MAP_Z0) / 12.f) + 1);
      const int i0 = std::max(0, (int)((x0 - MAP_X0) / 12.f) - 1), i1 = std::min(nx - 1, (int)((x1 - MAP_X0) / 12.f) + 1);
      for (int j = j0; j <= j1; j++)
        for (int i = i0; i <= i1; i++) {
          auto &v = cells[(size_t)j * nx + i];
          for (size_t k = 0; k < v.size();)
            if (v[k].org.x == x0 && v[k].org.y == z0) v.erase(v.begin() + k);  // this tile's own record
            else
              k++;
        }
    }
    gtamsShopsAt.clear();
    int fasN = (int)fascias().size();
    // Named coffeeshop boards live past gtamsFasciaBase; random block fronts must never pick one,
    // a shop name belongs to one accurate address only.
    if (gtamsFasciaBase >= 0) fasN = gtamsFasciaBase;
    int placed = 0;
    gtamsShopMids.clear();  // the walls that get a front here; the house fronts pass leaves them alone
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
    auto oneFront = [&](const GtamsMass &b, vec2 mid) {
      if (mid.x > -130 && mid.x < 110 && mid.y > -110 && mid.y < 150) return true;
      return gtamsCoffeeWall(gtamsCoffeeShopAt(mid.x, mid.y)) == &b;
    };
    auto place = [&](const GtamsMass &b, int e, float streetReach) {
      vec2 a = b.p[e], c = b.p[(e + 1) % b.n], d = c - a;
      float w = len(d);
      const bool small = gtamsJordaan(a.x, a.y);  // the Jordaan: small fronts, also in its narrow streets where a real shop stands
      if (w < (small ? 3.8f : 4.4f)) return;
      vec2 t = d * (1.f / w), inward = {-t.y, t.x};
      if (gtamsArea(b.p, b.n) < 0) inward = inward * -1.f;
      vec2 mid = (a + c) * .5f, out = mid - inward * 2.2f;
      for (const GtamsCorner &q : GTAMS_CORNERS)
        if (float u = 0; gtamsSegDist(q.a.x, q.a.y, a, c, u) < .3f && gtamsSegDist(q.b.x, q.b.y, a, c, u) < .3f) return;  // that wall is spoken for
      if (gtamsInsideMass(out.x, out.y) || gtamsInWater(out.x, out.y)) return;
      // The Plein '40-'45 square (user 2027-01-02): a shopping square in the garden-city west, so its
      // ring wears shopfronts on every wall that looks onto the open ground — carriageway or trade
      // board or not. Sheds and low houses stay as they are.
      const bool plein = b.h >= 7.f && gtamsFacesPlein4045(mid, out);
      // Wide streets set their buildings back from the ribbon (Damrak's walls sit ~20 m out);
      // the gate reaches that far so a wall facing a real street still wears a storefront.
      // A pedestrian shopping street (Kalverstraat, Nieuwendijk, the Negen Straatjes' ends) has no carriageway: there a
      // wall counts when a real business stands at it.
      const bool walkStreet = gtamsWayWidthAt(out.x, out.y, 2) >= 3.2f && gtamsTradeBoard(mid, 0) >= 0;
      if (!plein && gtamsStreetDist(out.x, out.y) > (small ? std::min(streetReach, 9.f) : streetReach) && !walkStreet) return;  // no shops in a Jordaan courtyard
      if (!plein && gtamsStreetCorridor(out.x, out.y) < (walkStreet || (small && gtamsTradeBoard(mid, 0) >= 0) ? 4.6f : shopCorridorMin)) return;
      float shopW = std::min(w - .3f, small ? 5.4f : 7.2f);
      // A closed courtyard wears its garden, not a shopfront: ask just in front of the wall, at three
      // points along it (a board is wide; a garden under any third of it hides the board).
      for (float u : {-0.35f, 0.f, 0.35f})
        if (gtamsGardenFacing(mid.x + t.x * (shopW * u) - inward.x * 1.2f, mid.y + t.y * (shopW * u) - inward.y * 1.2f)) return;
      // The joinery is built facing local +z, so the facade normal must point at the street and the
      // frame must stay right-handed (r x up = n) or the lettering mirrors. The right vector comes
      // from the street normal, never from the edge direction: footprints are wound either way.
      vec2 r = gtamsFrontRight(inward), o = mid - r * (shopW * .5f);
      // Occupancy is keyed on the edge-direction end of the span (where the origin used to sit), so
      // every accept/reject decision stays exactly what it was; only the drawn frame changed.
      vec2 key = mid + t * (shopW * .5f);
      if (spotTaken(key.x, key.y) || gtamsRetailOwnsWall(key.x, key.y) || gtamsHotelOwnsWall(b, mid, inward)) return;  // wall already has a front
      if (gtamsSpanHits(o, r, shopW)) return;  // that wall plane already wears a board here: no z-fighting
      if (gtamsBrandSpanHits(o, r, inward, shopW)) {
        // A branded board already covers this stretch: it IS the front here. Count it like a placed
        // front (slot and tile budget) so refusing the overlap changes nothing else in the tile.
        taken.push_back({key.x, key.y});
        gtamsShopMids.push_back(mid);
        placed++;
        return;
      }
      if (!gtamsBoardBacked(o, r, inward, shopW)) return;  // never past the building's corner
      MB m = facade({o.x, 0, o.y}, {r.x, 0, r.y}, {-inward.x, 0, -inward.y});
      // Random fronts deal only the generic trade boards (the first GTAMS_GENERIC_FASCIA entries of
      // fascias()). Named brands belong to their real addresses only: dealing them at random put a
      // McDonald's or a Gucci on any wall.
      int fascia = (b.seed + e) % std::min(fasN, GTAMS_GENERIC_FASCIA);
      if (const int tb = gtamsTradeBoard(mid, b.seed + e); tb >= 0) fascia = tb;
      int cf = gtamsCoffeeFasciaAt(mid.x, mid.y);  // a real coffeeshop wears its own name
      if (cf >= 0 && !oneFront(b, mid)) cf = -1;
      if (cf < 0 && gtamsRedLight(mid.x, mid.y) && gfHash(b.seed, e + 31u) % 100 < 72) return;  // De Wallen: red windows instead (red.inc)
      if (cf < 0 && gtamsOnHomeStreet(mid, inward)) return;
      if (cf < 0 && !plein && gtamsGardenCity(mid.x, mid.y) && !gtamsTradeNear(mid, 16.f)) return;  // the post-war west: flats, a shop only where there is one
      if (cf >= 0) fascia = cf;
      shopLite(m, 0, shopW, std::min(b.h, 12.f), fascia, 0xc8b8a0, b.seed * 17 + e);
      gtamsShopsAt.push_back({mid, inward, shopW, fascia});
      taken.push_back({key.x, key.y});
      gtamsSpanAdd(o, r, shopW, {x0, z0});
      gtamsShopMids.push_back(mid);
      placed++;
    };
    // A coffeeshop is one shop: only the house nearest to its address wears the name (it used to be every front within
    // 13 m). The Nieuwmarkt keeps its fronts as they are. That house goes first, so a full tile never drops it.
    auto coffeeHouse = [&](const GtamsMass &b, int e) {
      const vec2 mid = (b.p[e] + b.p[(e + 1) % b.n]) * .5f;
      const int s = mid.x > -130 && mid.x < 110 && mid.y > -110 && mid.y < 150 ? -1 : gtamsCoffeeShopAt(mid.x, mid.y);
      return s >= 0 && gtamsCoffeeWall(s) == &b;
    };
    // Budget per tile: the dense corridor fills every viable front, a normal tile keeps its ten.
    const int cap = gtamsCorridorDense((x0 + x1) * .5f, (z0 + z1) * .5f) ? 48 : gtamsJordaan((x0 + x1) * .5f, (z0 + z1) * .5f) ? 24 : gtamsPlein4045Ring((x0 + x1) * .5f, (z0 + z1) * .5f) ? 24 : 10;
    // One pass per area, in registry order; each area's own cap and street reach (GTAMS_UNITS).
    for (const bool coffee : {true, false})
    for (const GtamsUnit &u : GTAMS_UNITS) {
      if (!u.fronts) continue;
      const int ucap = std::min(cap, u.shopCap);
      for (int i = 0; i < u.massN && placed < ucap; i++) {
        const GtamsMass &b = u.masses[i];
        if (!(b.cx >= x0 && b.cx < x1 && b.cz >= z0 && b.cz < z1)) continue;
        if (b.h < 6.f || gtamsLandmarkOf(b) >= 0) continue;  // no random shopfronts on a landmark
        for (int e = 0; e < b.n && placed < ucap; e++)
          if (coffee == coffeeHouse(b, e)) place(b, e, u.shopStreetReach);
      }
    }
  }
  // The board of retail row i. Looked up by name once: with hundreds of rows and boards the string search was the
  // most expensive thing in a tile build.
  static int gtamsRetailBoard(int i) {
    static const std::vector<int> v = [] {
      std::vector<int> o(GTAMS_RETAIL_N);
      for (int k = 0; k < GTAMS_RETAIL_N; k++) o[k] = gtamsRetailFascia(GTAMS_RETAIL[k].brand);
      return o;
    }();
    return v[i];
  }
  // The board of an anonymous front: the trade of the real business nearest to the wall (OpenStreetMap, 45 m), one of
  // that trade's boards. Around the Nieuwmarkt, and where nothing is known, the first generic boards as before.
  static int gtamsTradeBoard(vec2 at, int seed) {
    if (gtamsFasciaTrade < 0 || (at.x > -130 && at.x < 110 && at.y > -110 && at.y < 150)) return -1;
    const GtamsTrade *a = GTAMS_TRADES, *z = a + GTAMS_TRADES_N, *hit = nullptr;
    float best = 45.f * 45.f;
    for (const GtamsTrade *q = std::lower_bound(a, z, at.x - 45.f, [](const GtamsTrade &t, float x) { return t.x < x; }); q < z && q->x < at.x + 45.f; q++) {
      const float d = (q->x - at.x) * (q->x - at.x) + (q->z - at.y) * (q->z - at.y);
      if (d < best) best = d, hit = q;
    }
    if (!hit) return -1;
    const int n = GTAMS_TRADE_AT[hit->g + 1] - GTAMS_TRADE_AT[hit->g];
    const unsigned h = (unsigned)(hit->x * 73856093) ^ (unsigned)(hit->z * 19349663) ^ (unsigned)(seed * 83492791);
    return gtamsFasciaTrade + GTAMS_TRADE_AT[hit->g] + (int)((h >> 7) % (unsigned)n);
  }
  static bool gtamsTradeNear(vec2 at, float r) {  // a real business within r metres
    const GtamsTrade *z = GTAMS_TRADES + GTAMS_TRADES_N;
    for (const GtamsTrade *q = std::lower_bound(GTAMS_TRADES, z, at.x - r, [](const GtamsTrade &t, float x) { return t.x < x; }); q < z && q->x < at.x + r; q++)
      if ((q->x - at.x) * (q->x - at.x) + (q->z - at.y) * (q->z - at.y) < r * r) return true;
    return false;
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
    // Accented real names keep their spelling in the data, but draw with the ASCII board.
    if (!strcmp(brand, "Herm\u00e8s")) return named("Hermes");
    if (!strcmp(brand, "Path\u00e9")) return named("Pathe");
    if (!strcmp(brand, "D\u00e9lifrance")) return named("Delifrance");
    if (!strcmp(brand, "Hunkem\u00f6ller")) return named("Hunkemoller");
    // Data keeps the trading name; the board shows the fascia lettering the shop really wears.
    if (!strcmp(brand, "Snipes")) return named("SNIPES");
    if (!strcmp(brand, "Gucci")) return named("GUCCI");
    if (!strcmp(brand, "Hugo Boss")) return named("BOSS");
    if (!strcmp(brand, "Vans")) return named("VANS");
    if (!strcmp(brand, "Normal")) return named("NORMAL");
    if (!strcmp(brand, "New Yorker")) return named("NEW YORKER");
    if (!strcmp(brand, "Sacha")) return named("SACHA");
    if (!strcmp(brand, "Zara")) return named("ZARA");
    if (!strcmp(brand, "Subway")) return named("SUBWAY");
    if (!strcmp(brand, "Uniqlo")) return named("UNIQLO");
    if (!strcmp(brand, "Pull & Bear")) return named("PULL&BEAR");
    if (!strcmp(brand, "Caf\u00e9 Belgique")) return named("Cafe Belgique");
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
  // Storefront frame from the street normal alone. facade(o, r, n) needs r x up = n with n the
  // street-ward normal (-inward); r = (-inward.y, inward.x) satisfies that for any footprint
  // winding. Deriving r from the edge direction instead (as this used to) mirrored every board on
  // a clockwise footprint: about half of C03/C04/C05/C08/C09/C10 (DEV.md "Mirrored storefronts").
  static vec2 gtamsFrontRight(vec2 inward) { return {-inward.y, inward.x}; }
  // The wall a branded anchor snaps to: the nearest building edge within 34 m whose kerb point is
  // open street with at least 6.2 m of corridor. span is that edge's length; the caller decides
  // whether it is long enough. Shared by the draw pass and the hotel wall table so they agree.
  static bool gtamsRetailSnap(const GtamsRetail &s, const GtamsMass *&mass, vec2 &hit, vec2 &inward, float &span, int *edgeOut = nullptr) {
    float best = 34.f;  // how far from the placed point a building face may be
    mass = nullptr;
    auto consider = [&](const GtamsMass &b) {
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
        const vec2 skin = mid - inn * .3f;  // another building stands right against this wall: nobody sees it
        if (gtamsInsideMass(skin.x, skin.y) || gtamsInsideMass(out.x, out.y) || gtamsInWater(out.x, out.y)) continue;
        // Branded fronts belong on the larger roads. A steeg or alley keeps its plain house wall.
        // The corridor is read from the kerb the shopper stands on, not from a point inside the wall:
        // measuring 2.1 m in from the facade throws out fronts on every narrow-ish street.
        float cor = std::min(gtamsStreetCorridor(mid.x, mid.y), gtamsStreetCorridor(out.x, out.y));
        if (cor < 6.2f) continue;
        best = dist;
        mass = &b;
        hit = mid;
        inward = inn;
        span = w;
        if (edgeOut) *edgeOut = e;
      }
    };
    for (const GtamsUnit &u : GTAMS_UNITS)
      if (u.fronts)
        for (int m = 0; m < u.massN; m++) consider(u.masses[m]);
    return mass != nullptr;
  }
  static bool gtamsIsHotelFascia(int fascia) { return gtamsFasciaHotel >= 0 && fascia >= gtamsFasciaHotel; }
  // A hotel is the building, not a shop in it: it takes its whole frontage, so the random block
  // fronts stay off every wall of the hotel's mass within this reach of its entrance.
  static constexpr float GTAMS_HOTEL_FRONTAGE = 30.f;
  struct GtamsHotelWall {
    const GtamsMass *mass;
    vec2 at, inward;
  };
  static const std::vector<GtamsHotelWall> &gtamsHotelWalls() {
    static const std::vector<GtamsHotelWall> v = [] {
      std::vector<GtamsHotelWall> out;
      for (int i = 0; i < GTAMS_RETAIL_N; i++) {
        const GtamsRetail &s = GTAMS_RETAIL[i];
        if (s.status != 0 || !gtamsIsHotelFascia(gtamsRetailBoard(i))) continue;
        const GtamsMass *m = nullptr;
        vec2 hit{}, inward{};
        float span = 0;
        if (gtamsRetailSnap(s, m, hit, inward, span) && span >= 4.2f) out.push_back({m, hit, inward});
      }
      return out;
    }();
    return v;
  }
  // OSM often splits one hotel into several building parts (the Barbizon is a row of canal
  // houses), so a wall belongs to the hotel when it is on the hotel's own mass, or when it continues
  // the hotel's facade: facing the same way and in line with it. Corner walls on a side street stay.
  static bool gtamsHotelOwnsWall(const GtamsMass &b, vec2 p, vec2 inward) {
    for (auto &h : gtamsHotelWalls()) {
      if (len(p - h.at) >= GTAMS_HOTEL_FRONTAGE) continue;
      if (h.mass == &b) return true;
      const bool sameFacing = dot(inward, h.inward) > .9f;
      const bool inLine = fabsf(dot(p - h.at, h.inward)) < 3.f;  // within 3 m of the hotel's facade line
      if (sameFacing && inLine) return true;
    }
    return false;
  }
  // Branded board layout, computed once for the whole map so every tile draws the same thing.
  // Boards that would overlap on the same wall plane are spread out: the later one slides along
  // its wall to the nearest free stretch (staying on the wall), then narrows down to 4 m, else is
  // skipped. Overlapping boards z-fight (the flicker). A board with room keeps its place exactly.
  struct GtamsBrandSlot {
    bool ok = false;
    bool hotel = false;
    vec2 o{}, r{}, inward{};
    float w = 0, h = 12;  // board width; height of the building it sits on
  };
  static constexpr float GTAMS_BOARD_GAP = .2f;   // clear wall between two boards
  static constexpr float GTAMS_BOARD_INSET = .15f;  // clear wall at a corner
  static const std::vector<GtamsBrandSlot> &gtamsBrandLayout() {
    static const std::vector<GtamsBrandSlot> v = [] {
      std::vector<GtamsBrandSlot> out(GTAMS_RETAIL_N);
      for (int i = 0; i < GTAMS_RETAIL_N; i++) {
        const GtamsRetail &s = GTAMS_RETAIL[i];
        if (s.status != 0) continue;
        if (s.x < MAP_X0 + 4 || s.x > MAP_X1 - 4 || s.z < MAP_Z0 + 4 || s.z > MAP_Z1 - 4) continue;
        const int fascia = gtamsRetailBoard(i);
        if (fascia < 0) continue;
        const GtamsMass *mass = nullptr;
        vec2 hit{}, inward{};
        float span = 0;
        int e = -1;
        if (!gtamsRetailSnap(s, mass, hit, inward, span, &e) || span < 4.2f) continue;
        const bool hotel = gtamsIsHotelFascia(fascia);
        const vec2 r = gtamsFrontRight(inward), n = inward * -1.f;
        // The wall's extent along r, measured from the snap point.
        const vec2 A = mass->p[e], C = mass->p[(e + 1) % mass->n];
        const float lo = std::min(dot(A - hit, r), dot(C - hit, r)), hi = std::max(dot(A - hit, r), dot(C - hit, r));
        // Boards already placed on this wall plane, as occupied intervals along r.
        std::vector<std::pair<float, float>> busy;
        for (int j = 0; j < i; j++) {
          const GtamsBrandSlot &q = out[j];
          if (!q.ok || dot(q.inward, inward) < .9f) continue;
          const vec2 qc = q.o + q.r * (q.w * .5f);
          if (fabsf(dot(qc - hit, n)) > .5f) continue;
          const float u = dot(qc - hit, r);
          busy.push_back({u - q.w * .5f - GTAMS_BOARD_GAP, u + q.w * .5f + GTAMS_BOARD_GAP});
        }
        bool placed = false;
        const bool wide = mass->h < 6.f;  // a hall one floor high is all shop (hand_data.inc: Dirk)
        const float W0 = std::min(span - .3f, wide ? 30.f : hotel ? 9.5f : 6.6f), Wmin = std::min(W0, 4.f);
        for (float W = W0; W >= Wmin - 1e-3f && !placed; W -= .5f) {
          const float umin = lo + W * .5f + GTAMS_BOARD_INSET, umax = hi - W * .5f - GTAMS_BOARD_INSET;
          // The board stays as close to its address as it can, but always on its own wall: an
          // address near a corner used to keep the snap point and run the board past the corner,
          // a slice of shopfront standing in the air beside the building.
          // The address point is kept wherever the board fits on the wall at all; only a board
          // that would run past the wall's end is pulled back onto it.
          const float hardMin = lo + W * .5f, hardMax = hi - W * .5f;
          if (hardMin > hardMax + 1e-4f) continue;  // this width does not fit the wall: try narrower
          const float u0 = clampf(0.f, hardMin, hardMax);
          auto freeAt = [&](float u) {
            if (u != u0 && (u < umin - 1e-4f || u > umax + 1e-4f)) return false;
            for (auto &b : busy)
              if (u + W * .5f > b.first && u - W * .5f < b.second) return false;
            return true;
          };
          std::vector<float> cand{u0};
          for (auto &b : busy) {
            cand.push_back(b.first - W * .5f);
            cand.push_back(b.second + W * .5f);
          }
          float best = 0, bestD = 1e9f;
          for (float u : cand)
            if (freeAt(u) && fabsf(u - u0) < bestD) {
              bestD = fabsf(u - u0);
              best = u;
            }
          if (bestD > 1e8f) continue;
          const vec2 street = hit + r * best + n * 2.f;
          if (gtamsInsideMass(street.x, street.y)) continue;  // the neighbour's wall is right in front of it
          GtamsBrandSlot &sl = out[i];
          sl.ok = true;
          sl.hotel = hotel;
          sl.r = r;
          sl.inward = inward;
          sl.w = W;
          sl.h = mass->h;
          sl.o = hit + r * (best - W * .5f);
          placed = true;
        }
      }
      return out;
    }();
    return v;
  }
  // Is there building behind both ends of a board (origin o, right r, width w)? A board whose end
  // has nothing behind it hangs past the corner. Used at layout and at draw time, and by the harness.
  static bool gtamsBoardBacked(vec2 o, vec2 r, vec2 inward, float w) {
    for (float u : {.1f, w - .1f}) {
      vec2 p = o + r * u + inward * .4f;
      if (!gtamsInsideMass(p.x, p.y)) return false;
    }
    return true;
  }
  // Does a generic board (origin o, right r, street normal n, width w) overlap any branded board?
  static bool gtamsBrandSpanHits(vec2 o, vec2 r, vec2 inward, float w) {
    const vec2 c = o + r * (w * .5f);
    for (auto &q : gtamsBrandLayout()) {
      if (!q.ok || fabsf(q.o.x - c.x) > 24.f || fabsf(q.o.y - c.y) > 24.f || dot(q.inward, inward) < .9f) continue;
      const vec2 qc = q.o + q.r * (q.w * .5f);
      if (fabsf(dot(c - qc, inward)) > .5f) continue;
      if (fabsf(dot(c - qc, q.r)) < (w + q.w) * .5f + GTAMS_BOARD_GAP) return true;
    }
    return false;
  }
  void gtamsRetailFronts(float x0, float x1, float z0, float z1) {
    const auto &layout = gtamsBrandLayout();
    for (int i = 0; i < GTAMS_RETAIL_N; i++) {
      const GtamsRetail &s = GTAMS_RETAIL[i];
      if (s.status != 0) continue;
      // Developer tally: which gate rejects a shop and why. Never shown in game.
      if (gRetailTally) {
        if (s.x < MAP_X0 + 4 || s.x > MAP_X1 - 4 || s.z < MAP_Z0 + 4 || s.z > MAP_Z1 - 4) {
          gRetailTally[0]++;
          continue;
        }
        if (gtamsRetailBoard(i) < 0) {
          gRetailTally[1]++;
          continue;
        }
        gRetailTally[5]++;
      }
      if (s.x < x0 - 12 || s.x >= x1 + 12 || s.z < z0 - 12 || s.z >= z1 + 12) continue;
      int fascia = gtamsRetailBoard(i);
      if (fascia < 0) continue;
      const GtamsBrandSlot &sl = layout[i];
      if (!sl.ok) {
        if (gRetailTally) gRetailTally[2]++;  // no wall, a too-short wall, or no free stretch on it
        continue;
      }
      int cf = sl.hotel ? -1 : gtamsCoffeeFasciaAt(s.x, s.z);  // the real coffeeshop keeps its own name on this wall
      if (cf >= 0) fascia = cf;
      const vec2 o = sl.o, r = sl.r;
      if (o.x < x0 - 4 || o.x >= x1 + 4 || o.y < z0 - 4 || o.y >= z1 + 4) continue;
      // Draw-time sanity: both ends of the board must have building behind them.
      if (!gtamsBoardBacked(o, r, sl.inward, sl.w)) continue;
      if (gRetailTally) gRetailTally[4]++;
      MB mesh = facade({o.x, 0, o.y}, {r.x, 0, r.y}, {-sl.inward.x, 0, -sl.inward.y});
      if (sl.hotel) {
        Lot l;
        l.wall = 0xb89a7a;
        l.trim = 0xe4d8c2;
        l.style = 0;
        l.mat = M_FACADE;
        l.G = 4.3f;
        l.F = 3.3f;
        l.H = std::max(sl.h, 12.f);
        l.seed = 9100 + i;
        l.floors = std::max(1, (int)((l.H - l.G) / l.F));
        l.use = US_HOTEL;
        l.corner = false;
        l.main = true;
        hotelDoor(mesh, 0, sl.w, l, GTAMS_INN0 + (fascia - gtamsFasciaHotel));
      } else {
        shopLite(mesh, 0, sl.w, sl.w > 16.f ? sl.h : 12.f, fascia, 0xc8b8a0, 9100 + i);
        gtamsShopsAt.push_back({o + r * (sl.w * .5f), sl.inward, sl.w, fascia});
      }
    }
  }
  void gtamsStreetLife(float x0, float x1, float z0, float z1) {
    int trees = 0, seats = 0, pots = 0;
    // Every area's pedestrian ways, once each (C10 used to be listed twice: stacked props).
    for (const GtamsUnit &u : GTAMS_UNITS)
    for (int i = 0; i < u.wayN; i++) {
      const GtamsWay &w = u.ways[i];
      // Benches, planters and trees only on pedestrian ways wide enough to hold them: a steeg
      // (under 3.2 m, the engine's narrow-way line) stays clear (user: no trees in thin alleys).
      // They stand at the walkway's edge, never in its middle: the way must be 4 m wide so 3 m stays
      // clear to walk, and the street 8 m between the buildings (user: small streets unobstructed).
      if (w.kind != 2 || w.width < 4.f) continue;
      const GtamsBBox &wb = gi.way[gi.wOff[u.slot] + i];  // box first: a way whose box misses the tile cannot hit it
      if (wb.x1 < x0 || wb.x0 > x1 || wb.z1 < z0 || wb.z0 > z1) continue;
      if (!gtamsHitsTile(w.p, w.n, x0, x1, z0, z1)) continue;
      float walked = 0;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d);
        if (L < 1.f) continue;
        vec2 t = d * (1.f / L), n{-t.y, t.x};
        walked += L;
        if (walked < 7.f) continue;
        walked = 0;
        const vec2 mid = (a + b) * .5f + n * w.offset;
        if (gtamsStreetCorridor(mid.x, mid.y) < 8.f) continue;
        vec2 c = mid + n * (((i + k) & 1 ? 1.f : -1.f) * (w.width * .5f - .55f));
        if (c.x < x0 || c.x >= x1 || c.y < z0 || c.y >= z1) continue;
        if (gtamsInWater(c.x, c.y) || gtamsOnBridge(c.x, c.y) || gtamsInsideMass(c.x, c.y)) continue;
        if (!gtamsAside(&c.x, &c.y, .7f)) continue;
        if (len(c - mid) < w.width * .5f - 1.2f) continue;  // pushed back into the middle: leave it out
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
  // The elms along every canal outside the Nieuwmarkt area (gtamsStreetLife plants that one): at the very edge, two
  // cars apart, clear of the road, the cycle path, the bridges and the houses that stand in the water.
  void gtamsQuayTrees(float x0, float x1, float z0, float z1) {
    int trees = 0;
    static const vec2 square[] = {{-920, -780}, {-911, -782}, {-902, -784}, {-894, -785}, {-899, -776}, {-904, -767}, {-909, -758}, {-914, -749}, {-918, -741}, {-918, -756}, {-912, -769}, {-925, -746},  // Noordermarkt
                                  {-753.5f, -213}, {-744, -224}};  // Torensluis
    for (const vec2 &q : square)
      if (q.x >= x0 && q.x < x1 && q.y >= z0 && q.y < z1 && !gtamsOnTravel(q.x, q.y, .6f) && !gtamsInsideMass(q.x, q.y)) prop(PR_TREE_A + (int)(-q.x) % 3, {q.x, .04f, q.y}, (float)((int)-q.y % 6));
    for (const GtamsUnit &u : GTAMS_UNITS) {
      if (u.slot == 0) continue;
      for (int i = 0; i < u.waterN; i++) {
        const GtamsWater &w = u.waters[i];
        if (!w.p) continue;
        const GtamsBBox &wb = gi.water[gi.waOff[u.slot] + i];  // box first (8 m pad): a water that misses the tile cannot hit it
        if (wb.x1 < x0 || wb.x0 > x1 || wb.z1 < z0 || wb.z0 > z1) continue;
        if (!gtamsHitsTile(w.p, w.n, x0, x1, z0, z1)) continue;
        for (int e = 0; e < w.n; e++) {
          const vec2 a = w.p[e], b = w.p[(e + 1) % w.n], d = b - a;
          const float L = len(d);
          if (L < 5.f || std::max(a.x, b.x) < x0 - 2 || std::min(a.x, b.x) > x1 + 2 || std::max(a.y, b.y) < z0 - 2 || std::min(a.y, b.y) > z1 + 2) continue;
          const vec2 t = d * (1.f / L);
          vec2 o{-t.y, t.x};
          const vec2 m = (a + b) * .5f + o * .5f;
          if (gtamsInWaterPoly(m.x, m.y)) o = o * -1.f;
          const int n = std::max(1, (int)(L / 12.f));
          for (int k = 0; k < n; k++) {
            const vec2 at = a + d * ((k + .5f) / n), c = at + o * 1.05f, h = at + o * 3.5f, r = t * 5.f;
            if (c.x < x0 || c.x >= x1 || c.y < z0 || c.y >= z1) continue;
            const unsigned q = gfHash((unsigned)(int)(c.x * 4), (unsigned)(int)(c.y * 4));
            if (q % 7 == 0 || (gLite > 1 && q & 1)) continue;
            if (gtamsInWaterPoly(c.x, c.y) || gtamsOnTravel(c.x, c.y, .45f) || gtamsInsideMass(c.x, c.y) || gtamsInsideMass(h.x, h.y)) continue;
            if (gtamsOnBridge(c.x, c.y) || gtamsOnBridge(c.x + r.x, c.y + r.y) || gtamsOnBridge(c.x - r.x, c.y - r.y)) continue;
            prop(PR_TREE_A + (int)((q >> 4) % 3), {c.x, .04f, c.y}, (float)(q % 6));
            if (++trees >= 10) return;
          }
        }
      }
    }
  }
  static bool gtamsOnCycle(float x, float z) {
    for (const GtamsUnit &u : GTAMS_UNITS)
    for (int i = 0; i < u.wayN; i++) {
      const GtamsWay &w = u.ways[i];
      if (w.kind != 1) continue;
      if (!gtamsBoxHit(gi.way[gi.wOff[u.slot] + i], x, z)) continue;  // reach is under 4 m, inside the box pad (18 m): same answers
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
    for (const GtamsUnit &u : GTAMS_UNITS) scan(u.ways, u.wayN, gi.wOff[u.slot]);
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
    if (solidOn) {
      solid(SOL_CYL, {c.x, 0, c.y}, {.1f, 0, .1f}, 0, 0, 4.8f, 4.8f, SF_METAL, true);
      emit.push_back({5, {c.x, 4.8f, c.y}});  // after dark: a pool of warm light under it (lanternLights)
    }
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
    // Lamps where the street furniture extract has none: GTAMS_LAMP only covers the original
    // Nieuwmarkt-east box, so Damrak, the Dam, Rokin and the west were dark at night. A post
    // every 30 m along each street, alternating sides, on the pavement beside the carriageway.
    {
      auto inLampData = [](vec2 c) { return c.x > -320 && c.x < 320 && c.y > -340 && c.y < 358; };
      int lit = 0;
      for (const GtamsUnit &u : GTAMS_UNITS)
        for (int i = 0; i < u.wayN && lit < 10; i++) {
          const GtamsWay &w = u.ways[i];
          if (fabsf(w.offset) > .01f || !(gtamsCarriage(w.kind) || (w.kind == 2 && w.width >= 4.f))) continue;
          const GtamsBBox &wb = gi.way[gi.wOff[u.slot] + i];  // a way whose box misses the tile cannot hit it: skip the polygon test
          if (wb.x1 < x0 - 4 || wb.x0 > x1 + 4 || wb.z1 < z0 - 4 || wb.z0 > z1 + 4) continue;
          if (!gtamsHitsTile(w.p, w.n, x0 - 4, x1 + 4, z0 - 4, z1 + 4)) continue;
          float walked = (float)(i % 5) * 6.f;  // phase, so neighbouring streets do not line up
          int side = i & 1;
          for (int k = 0; k + 1 < w.n && lit < 10; k++) {
            vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
            const float L = len(d);
            if (L < .5f) continue;
            const vec2 t = d * (1.f / L), n{-t.y, t.x};
            for (float s0 = 30.f - walked; s0 < L; s0 += 30.f) {
              side ^= 1;
              vec2 c = a + t * s0 + n * ((side ? 1.f : -1.f) * (w.width * .5f + 1.1f));
              if (inLampData(c) || gtamsStreetCorridor(c.x, c.y) < 7.f) continue;
              if (!stand(c, .42f)) continue;
              gtamsLampPost(c, gtamsTowardStreet(c.x, c.y), fine);
              lit++;
            }
            walked = fmodf(walked + L, 30.f);
          }
        }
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
      if (!owned(origin)) continue;  // first: every tile build used to pay for every plate in the city
      float yaw = gtamsTowardStreet(origin.x, origin.y);
      vec2 c = origin + vec2{-sinf(yaw), cosf(yaw)} * 4.2f;
      if (!gtamsAside(&c.x, &c.y, .4f)) {
        c = origin - vec2{-sinf(yaw), cosf(yaw)} * 4.2f;
        if (!gtamsAside(&c.x, &c.y, .4f)) continue;
      }
      if (!gtamsDressOpen(c.x, c.y)) continue;
      gtamsStreetPlate(c, yaw, GTAMS_PLATE[i].name);
    }
    auto quay = [&](const vec2 *p, int n) {
      // Amsterdammertjes line the quay edge for its whole length, about every 2.4 m, the way
      // the real quays are studded. They stop at a bridge mouth, a ladder, and a side street.
      for (int i = 0; i < n; i++) {
        vec2 a = p[i], b = p[(i + 1) % n], d = b - a;
        float L = len(d);
        if (L < 2.2f) continue;
        if (std::max(a.x, b.x) + 1.2f < x0 || std::min(a.x, b.x) - 1.2f >= x1 || std::max(a.y, b.y) + 1.2f < z0 || std::min(a.y, b.y) - 1.2f >= z1)
          continue;  // every stud stands within 1.15 m of its edge: an edge clear of the tile has none here
        vec2 t = d * (1.f / L), nrm{-t.y, t.x};
        for (float s = 1.2f; s < L - .6f; s += 2.4f) {
          vec2 mid = a + t * s;
          vec2 c = mid + nrm * 1.15f;
          if (!owned(c) && !owned(mid - nrm * 1.15f)) continue;  // neither side in this tile: skip the water test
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
    gtamsRedWindows(x0, x1, z0, z1, true);  // De Wallen (red.inc): before the houses, which then keep a plain ground floor there
    gtamsSignalPoles(x0, x1, z0, z1, true);
    gtamsCornerShops(x0, x1, z0, z1, true);
    gtamsBosPleinShops(x0, x1, z0, z1, true);  // the plint inside Bos en Lommerplein (bosplein.inc)
    gtamsHouseFronts(x0, x1, z0, z1, true);  // the canal-house fronts (house_fronts.inc)
    gtamsStreetLife(x0, x1, z0, z1);
    gtamsStreetDress(x0, x1, z0, z1, true);
    gtamsStreetExtras(x0, x1, z0, z1);  // terraces, containers, bags, flags (street_extras.inc)
    gtamsBikeRacks(x0, x1, z0, z1);
    gtamsCanalExits(x0, x1, z0, z1);
    if (!gtamsOwnerTile(x0, x1, z0, z1)) return;
    lights.push_back({{0, 4.2f, 28}, rgb(0xffd2a0), 16.f, .55f});
    lights.push_back({{18, 4.2f, -42}, rgb(0xffd2a0), 14.f, .5f});
    lights.push_back({{-25, 4.2f, 70}, rgb(0xffd2a0), 14.f, .5f});
    gtamsWaag(true);
  }
  // Dutch traffic lights: a grey pole with black and white bands, a black housing on a white-edged board; over the larger
  // streets an arm carries a second one (posts: gtamsSignals, roads.inc).
  void gtamsSignalPoles(float x0, float x1, float z0, float z1, bool fine) {
    auto head = [&](MB &m, vec3 c) {
      if (fine) {
        m.st = S(0xf2f2ee, M_PLAIN, .5f);
        m.box(c + vec3{-.115f, 0, 0}, {.008f, .62f, .30f});
      }
      m.st = S(0x101214, M_PLAIN, .5f);
      m.box(c + vec3{-.1f, 0, 0}, {.01f, .58f, .26f});
      m.box(c + vec3{-.05f, 0, 0}, {.06f, .46f, .16f});
      if (!fine) return;
      for (int i = -1; i <= 1; i++)
        for (int k = 0; k < 6; k++) {  // the hoods
          const float a = PI * k / 6 - .1f, e = PI * (k + 1) / 6 + .1f;
          const vec3 p = c + vec3{.01f, i * .3f + sinf(a) * .13f, cosf(a) * .13f}, q = c + vec3{.01f, i * .3f + sinf(e) * .13f, cosf(e) * .13f};
          m.quad(q, p, p + vec3{.17f, -.02f, 0}, q + vec3{.17f, -.02f, 0});
        }
    };
    for (const GtamsSignalPost &s : gtamsSignalPosts) {
      if (s.p.x < x0 || s.p.x >= x1 || s.p.z < z0 || s.p.z >= z1) continue;
      MB m = mb();
      m.X = mAt(s.p, atan2f(s.n.z, s.n.x));
      const float H = s.arm > 0 ? 6.f : 3.4f;
      m.st = S(0x8d9396, M_METAL, .5f, 0, .4f);
      m.cyl({-.1f, 0, 0}, {-.1f, H, 0}, s.arm > 0 ? .085f : .06f, .055f, 8);
      if (s.arm > 0) m.cyl({-.1f, 5.9f, -.1f}, {-.1f, 6.15f, s.arm + .2f}, .05f, .035f, 6), m.cyl({-.1f, 5.85f, s.arm}, {-.1f, 6.1f, s.arm}, .03f, .03f, 5);
      if (fine)
        for (int i = 0; i < 4; i++) {
          m.st = S(i & 1 ? 0xf2f2ee : 0x17181a, M_PLAIN, .55f);
          m.cyl({-.1f, .7f + i * .28f, 0}, {-.1f, .98f + i * .28f, 0}, .092f, .092f, 8, false);
        }
      head(m, {.1f, 2.75f, 0});
      if (s.arm > 0) head(m, {.1f, 5.3f, s.arm});
      if (fine) solid(SOL_CYL, s.p, {.1f, 0, .1f}, 0, 0, H, H, SF_METAL, true);
    }
  }
  void gtamsFar(float x0, float x1, float z0, float z1) {
    farView = true;
    gtamsGround(x0, x1, z0, z1, false);
    gtamsBaseline(x0, x1, z0, z1, false);
    if (gtamsHitsTile(GTAMS_GELDERSEKADE, GTAMS_GELDERSEKADE_N, x0, x1, z0, z1)) gtamsWaterPoly(GTAMS_GELDERSEKADE, GTAMS_GELDERSEKADE_N);
    if (gtamsHitsTile(GTAMS_KLOVENIERSBURGWAL, GTAMS_KLOVENIERSBURGWAL_N, x0, x1, z0, z1)) gtamsWaterPoly(GTAMS_KLOVENIERSBURGWAL, GTAMS_KLOVENIERSBURGWAL_N);
    gtamsShops(x0, x1, z0, z1);
    gtamsRetailFronts(x0, x1, z0, z1);
    gtamsRedWindows(x0, x1, z0, z1, false);  // De Wallen (red.inc): before the houses, which then keep a plain ground floor there
    gtamsSignalPoles(x0, x1, z0, z1, false);
    gtamsCornerShops(x0, x1, z0, z1, false);
    gtamsBosPleinShops(x0, x1, z0, z1, false);  // the plint inside Bos en Lommerplein (bosplein.inc)
    gtamsHouseFronts(x0, x1, z0, z1, false);  // the canal-house fronts (house_fronts.inc)
    gtamsStreetDress(x0, x1, z0, z1, false);
    if (gtamsOwnerTile(x0, x1, z0, z1)) gtamsWaag(false);
    farView = false;
  }
  void gtamsWater() {
    // Canal water is already on the owner tile. The water tile only needs the far horizon.
    horizon();
  }
