  // ---- GTAMS A-02: bouwblok YA58, Nieuwmarkt / Zeedijk north-west corner ----
  // Unique meshes and collision emit only on the tile that contains the YA58 centroid.
  // Baker orients LoD2.2 walls CCW from outside, matching A-01 / FM_WALL.
  static bool gtamsA02OwnerTile(float x0, float x1, float z0, float z1) {
    return A02_CENTROID.x >= x0 && A02_CENTROID.x < x1 && A02_CENTROID.y >= z0 && A02_CENTROID.y < z1;
  }
  void gtamsA02Mesh() {
    MB wall = mb();
    wall.st = S(0x8d5b43, M_BRICK, .9f);
    MB roof = mb();
    roof.st = S(0x3d4148, M_ROOF, .72f);
    for (int i = 0; i < A02_MESH_T_N; i++) {
      MB &m = A02_MESH_K[i] ? roof : wall;
      vec3 a{A02_MESH_V[A02_MESH_T[i][0]].x, A02_MESH_V[A02_MESH_T[i][0]].y, A02_MESH_V[A02_MESH_T[i][0]].z};
      vec3 b{A02_MESH_V[A02_MESH_T[i][1]].x, A02_MESH_V[A02_MESH_T[i][1]].y, A02_MESH_V[A02_MESH_T[i][1]].z};
      vec3 c{A02_MESH_V[A02_MESH_T[i][2]].x, A02_MESH_V[A02_MESH_T[i][2]].y, A02_MESH_V[A02_MESH_T[i][2]].z};
      vec3 n = cross(b - a, c - a);
      float L = len(n);
      if (L < 1e-5f) continue;
      n = n * (1.f / L);
      uint32_t i0 = m.vert(a, n, {a.x + a.z, a.y});
      m.vert(b, n, {b.x + b.z, b.y});
      m.vert(c, n, {c.x + c.z, c.y});
      m.tri(i0, i0 + 1, i0 + 2);
    }
  }
  void gtamsA02Collision() {
    for (int i = 0; i < A02_BUILDINGS_N; i++) {
      const A02Building &b = A02_BUILDINGS[i];
      gtamsCollision(b.p, b.tri, b.tn, 0, b.peak);
    }
  }
  void gtamsA02Near(float x0, float x1, float z0, float z1) {
    if (!gtamsA02OwnerTile(x0, x1, z0, z1)) return;
    gtamsA02Mesh();
    gtamsA02Collision();
  }
  void gtamsA02Far(float x0, float x1, float z0, float z1) {
    if (!gtamsA02OwnerTile(x0, x1, z0, z1)) return;
    gtamsA02Mesh();
  }
