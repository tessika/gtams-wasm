// ---- West of the A10: the post-war garden city (1948-1965) and its landmarks ----
// Long rows of flats and family houses in open green: plain light or red brick, wide windows, concrete balconies with coloured
// panels, a glazed stair over every porch, storage behind small windows on the ground floor, a low tiled roof with a white gutter.

// One porch of a block, in a facade frame (gtamsFacadeFrame). `hash` is the block's: a whole row shares brick, frames and panels.
void gtamsGardenFront(MB &m, float w, float wallH, unsigned hash, unsigned seed, bool shop, bool fine) {
  static const unsigned bricks[] = {0xb08a62, 0x9a5a40, 0xa8754e, 0xbd9c74, 0x8a4c38, 0xa06a4a};
  static const unsigned panels[] = {0xd8d6cc, 0x5f86a0, 0xc9b04e, 0x9fb0a0, 0xb85c44, 0xd8d6cc};
  static const unsigned doors[] = {0x2f5a78, 0x7a2f28, 0x35563c, 0xc7a13c, 0x33383c};
  const unsigned brick = bricks[hash % 6], panel = panels[(hash >> 4) % 6];
  const Finish white = S(0xe9e7df, M_PLAIN, .6f), slab = S(0xbfbcb2, M_PLAIN, .85f);
  const bool house = wallH < 10.f && !shop;  // a family house: a front door and a parlour window, no balconies
  GtamsFacadeStyle st;
  st.wall = brick;
  st.frame = 0xe9e7df;
  st.door = doors[(house ? seed : hash >> 7) % 5];
  st.smallPanes = false;
  st.bands = false;
  const float G = shop ? 3.4f : 2.7f;
  const int n = std::max(1, (int)roundf((wallH - G - .3f) / 2.85f));
  const float F = (wallH - G - .3f) / n;
  m.st = S(brick, M_BRICK, .9f);
  gfRect(m, 0, 0, w, wallH, 0);
  if (fine) {  // the gutter
    m.st = white;
    m.bbox({0, wallH - .16f, 0}, {w, wallH + .06f, .42f}, 16);
  } else {
    m.st = white;
    gfRect(m, 0, wallH - .16f, w, wallH, .03f);
  }
  const float sw = std::min(1.9f, w * .28f), side = (hash >> 9) & 1 ? w - sw : 0;  // the stair, at one end of the porch
  const float r0 = side > 0 ? 0 : sw, rw = w - sw;                                // the rooms take the rest
  auto pane = [&](float x, float y, float ww, float wh, int k) { gfWindow(m, x, y, ww, wh, st, fine, k, seed * 7 + k, false, false); };
  if (!shop) {
    gfDoor(m, side + sw * .5f - .5f, .02f, 1.f, 2.2f, st, fine, seed);
    if (fine) {
      m.st = slab;
      m.bbox({side + .1f, 2.3f, 0}, {side + sw - .1f, 2.42f, .8f}, 0);  // the canopy
    }
    if (house)
      pane(r0 + .3f, .7f, std::max(.8f, rw - .7f), 1.5f, 1);
    else
      for (int k = 0; k < 3; k++) pane(r0 + rw * (k + .5f) / 3 - .4f, 1.35f, .8f, .65f, k);  // the storage rooms
  } else {
    m.st = S(0x5f625f, M_STONE, .8f, 0, .6f);
    gfRect(m, 0, 0, w, .45f, .015f);
  }
  for (int f = 0; f < n; f++) {
    const float y = G + f * F;
    if (!house && sw > 1.1f) {  // the stair's light
      m.st = S(0xffffff, M_WINDOW, .1f);
      const float u = (seed % 97) * 31.f + f * 3.1f;
      m.quadUV({side + .35f, y + .1f, .02f}, {side + sw - .35f, y + .1f, .02f}, {side + sw - .35f, y + F - .35f, .02f}, {side + .35f, y + F - .35f, .02f},
               {u, .9f, u + sw - .7f, 2.7f});
      if (fine) {
        m.st = white;
        gfRect(m, side + .3f, y + F - .35f, side + sw - .3f, y + F - .28f, .04f);
        gfRect(m, side + sw * .5f - .03f, y + .1f, side + sw * .5f + .03f, y + F - .35f, .04f);
      }
    } else if (sw > 1.1f)
      pane(side + .4f, y + .9f, sw - .8f, F - 1.5f, 20 + f);
    // the living room, and beside it a balcony with its door
    const bool balc = !house && rw > 3.6f;
    const float bw = balc ? std::min(2.8f, rw * .5f) : 0, lw = rw - bw;
    const float bx = side > 0 ? r0 + lw : r0, lx = side > 0 ? r0 : r0 + bw;
    pane(lx + .3f, y + .75f, std::max(.8f, lw - .6f), F - 1.25f, 30 + f);
    if (!balc) continue;
    pane(bx + .3f, y + .12f, bw - .6f, F - .62f, 50 + f);
    m.st = slab;
    if (fine)
      m.bbox({bx, y - .1f, 0}, {bx + bw, y + .06f, 1.05f}, 0);
    m.st = S(panel, M_PLAIN, .7f);
    if (fine) {
      m.bbox({bx, y + .06f, .99f}, {bx + bw, y + .92f, 1.05f}, 0);
      m.st = white;
      m.bbox({bx, y + .92f, .97f}, {bx + bw, y + .98f, 1.07f}, 0);
      for (float e : {bx, bx + bw - .04f}) m.bbox({e, y + .06f, 0}, {e + .04f, y + .95f, 1.f}, 0);
    } else
      gfRect(m, bx, y - .1f, bx + bw, y + .92f, .5f);
  }
}
// The low tiled roof over a four-cornered block; the ridge runs along the row (from party wall to party wall), or along its length.
void gtamsGardenRoof(const GtamsMass &b) {
  vec2 q[4];
  int n = 0;
  for (int i = 0; i < b.n; i++) {  // the corners that count
    const vec2 p = b.p[(i + b.n - 1) % b.n], c = b.p[i], d = b.p[(i + 1) % b.n];
    const vec2 e = norm(c - p), f = norm(d - c);
    if (fabsf(e.x * f.y - e.y * f.x) < .2f) continue;
    if (n == 4) return;
    q[n++] = c;
  }
  if (n != 4) return;
  float area = 0;
  for (int i = 0; i < 4; i++) area += q[i].x * q[(i + 1) & 3].y - q[i].y * q[(i + 1) & 3].x;
  area = fabsf(area) * .5f;
  if (area < .93f * fabsf(gtamsArea(b.p, b.n)) || area > 1.07f * fabsf(gtamsArea(b.p, b.n))) return;
  auto party = [&](int i) {
    const vec2 a = q[i], c = q[(i + 1) & 3], mid = (a + c) * .5f, d = norm(mid - vec2{b.cx, b.cz});
    return gtamsInsideMass(mid.x + d.x * .7f, mid.y + d.y * .7f);
  };
  const float l0 = len(q[1] - q[0]) + len(q[3] - q[2]), l1 = len(q[2] - q[1]) + len(q[0] - q[3]);
  const int p0 = party(0) + party(2), p1 = party(1) + party(3);
  const int g = p0 != p1 ? (p0 > p1 ? 0 : 1) : (l0 < l1 ? 0 : 1);  // the gable ends are sides g and g + 2
  const vec2 a = q[g], c = q[(g + 1) & 3], d = q[(g + 2) & 3], e = q[(g + 3) & 3];
  const float span = (len(c - a) + len(e - d)) * .5f;
  if (span < 5.f || span > 16.f) return;
  const float y = b.h + .02f, top = y + span * .17f;
  const vec2 r0 = (a + c) * .5f, r1 = (d + e) * .5f;
  static const unsigned tiles[] = {0x8a4a34, 0x5a5550, 0x74412f, 0x4c4a48};
  const unsigned hash = gfHash((unsigned)(int)floorf(b.cx / 120), (unsigned)(int)floorf(b.cz / 120));
  MB m = mb();
  auto up = [&](vec3 A, vec3 B, vec3 C, vec3 D) {
    if (cross(B - A, C - A).y < 0) m.quad(A, D, C, B);
    else m.quad(A, B, C, D);
  };
  m.st = S(tiles[(hash >> 3) & 3], M_ROOF, .85f);
  up({c.x, y, c.y}, {d.x, y, d.y}, {r1.x, top, r1.y}, {r0.x, top, r0.y});
  up({e.x, y, e.y}, {a.x, y, a.y}, {r0.x, top, r0.y}, {r1.x, top, r1.y});
  m.st = S(0x9a6a4c, M_BRICK, .9f);
  for (int s = 0; s < 2; s++) {  // the gable ends
    const vec2 A = s ? d : a, C = s ? e : c, R = s ? r1 : r0;
    const vec2 o = R - vec2{b.cx, b.cz};
    vec3 v0{A.x, y, A.y}, v1{C.x, y, C.y}, v2{R.x, top, R.y};
    const vec3 nn = cross(v1 - v0, v2 - v0);
    if (nn.x * o.x + nn.z * o.y < 0) std::swap(v0, v1);
    const vec3 N = norm(cross(v1 - v0, v2 - v0));
    const uint32_t i = m.vert(v0, N, {0, 0});
    m.vert(v1, N, {span, 0});
    m.vert(v2, N, {span * .5f, top - y});
    m.tri(i, i + 1, i + 2);
  }
}

// De Kolenkit, the Opstandingskerk (M.F. Duintjer, 1956): red brick, a hall whose walls fold like a fan with a strip of glass in every
// fold, a glazed parish centre round its foot, and the 48 m bell tower with its slanting top, like a coal scuttle.
void lmKolenkit(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  if (!lmIn({b.cx, b.cz}, x0, x1, z0, z1)) return;
  const Finish brick = S(0xa4573c, M_BRICK, .88f), glass = S(0x26343c, M_PLAIN, .12f), white = S(0xe4e0d4, M_PLAIN, .6f), roofF = S(0x45474a, M_ROOF, .9f);
  auto wall = [&](vec2 a, vec2 c, vec2 inside, float ya, float yc, float base, Finish fin) {  // a wall with a sloping top, facing away from `inside`
    MB m = mb();
    m.st = fin;
    const float L = len(c - a);
    (void)inside;
    for (int k = 0; k < 2; k++, std::swap(a, c), std::swap(ya, yc))  // both faces: the folds look every way
      m.quadUV({c.x, base, c.y}, {a.x, base, a.y}, {a.x, ya, a.y}, {c.x, yc, c.y}, {0, base, L, std::max(ya, yc)});
  };
  // the parish centre: the outline from OSM, one storey
  const float LOW = 4.f;
  const vec2 mid{-3921, -550.5f};
  for (int i = 0; i < b.n; i++) {
    const vec2 a = b.p[i], c = b.p[(i + 1) % b.n], in = a.y > -537 && c.y > -537.6f ? vec2{-3908.8f, -531} : mid;
    wall(a, c, in, LOW, LOW, 0, S(0xb06a4c, M_BRICK, .88f));
    if (!fine || len(c - a) < .75f || a.x > -3913) continue;
    const vec2 t = norm(c - a), o = norm((a + c) * .5f - in) * .05f;
    wall(a + t * .12f + o, c - t * .12f + o, in, 3.3f, 3.3f, 1.1f, glass);
    wall(a + t * .02f + o * 1.6f, a + t * .12f + o * 1.6f, in, LOW, LOW, 0, white);
  }
  {
    MB m = mb();
    m.st = roofF;
    for (int t = 0; t < b.tn; t++) {
      const vec2 q[3] = {b.p[b.tri[t][0]], b.p[b.tri[t][1]], b.p[b.tri[t][2]]};
      lmCap(m, q, 3, LOW, x0 - 60, x1 + 60, z0 - 60, z1 + 60);
    }
  }
  // the hall: the front is flat with a low gable; the sides fold, higher towards the choir in the west
  std::vector<vec2> h;
  std::vector<float> y;
  auto add = [&](float x, float z, float t) { h.push_back({x, z}), y.push_back(t); };
  const int FOLDS = 9;
  add(-3905.7f, -556.2f, 13.f);
  for (int i = 0; i < FOLDS; i++) {  // the north side
    const float s = (float)i / FOLDS, x = -3908.5f - s * 24.f, bulge = 3.6f * sinf(s * PI * .62f);
    add(x, -556.9f - bulge + .1f, 13.5f + s * 5.f), add(x - 1.9f, -558.3f - bulge, 15.6f + s * 5.f);
  }
  for (int i = 1; i < 6; i++) {  // round the choir
    const float a = -PI * .5f - i * PI / 6;
    add(-3932.f + cosf(a) * 6.2f, -553.f + sinf(a) * 8.f * -1.f * -1.f, i & 1 ? 19.f : 20.8f);
  }
  for (int i = FOLDS - 1; i >= 0; i--) {  // the south side
    const float s = (float)i / FOLDS, x = -3908.5f - s * 24.f, bulge = 2.2f * sinf(s * PI * .62f);
    add(x - 1.9f, -541.9f + bulge * .4f - s * 2.f, 15.6f + s * 5.f), add(x, -543.2f + bulge * .4f - s * 2.f, 13.5f + s * 5.f);
  }
  add(-3905.7f, -543.6f, 13.f);
  const int hn = (int)h.size();
  const vec2 hm{-3920, -549.9f};
  for (int i = 0; i < hn; i++) {
    const int j = (i + 1) % hn;
    if (j == 0) {  // the front: 13 m wide, a grid of small panes over three blue doors
      const vec2 A = h[hn - 1], B = h[0], R = (A + B) * .5f;
      wall(A, R, hm, 13.f, 15.2f, 0, brick), wall(R, B, hm, 15.2f, 13.f, 0, brick);
      float W;
      MB f = lmFront(A, B, hm, .04f, W);
      f.st = glass;
      if (fine)
        for (int r = 0; r < 7; r++)
          for (int k = 0; k < 9; k++)
            if ((r + k) & 1) gfRect(f, W * .5f + (k - 4) * .95f - .24f, 5.4f + r * .95f, W * .5f + (k - 4) * .95f + .24f, 5.9f + r * .95f, .01f);
      for (int k = -1; k < 2; k++) {
        f.st = white;
        gfRect(f, W * .5f + k * 1.9f - .72f, 0, W * .5f + k * 1.9f + .72f, 2.6f, .01f);
        f.st = S(0x2c5f9c, M_PAINT, .5f);
        gfRect(f, W * .5f + k * 1.9f - .62f, .02f, W * .5f + k * 1.9f + .62f, 2.5f, .03f);
      }
      continue;
    }
    wall(h[i], h[j], hm, y[i], y[j], 0, brick);
    const float L = len(h[j] - h[i]);
    if (L > 1.f && L < 2.7f && h[i].x > h[j].x == (h[i].y > hm.y)) {  // the strip of glass in the fold
      const vec2 t = norm(h[j] - h[i]), o = norm((h[i] + h[j]) * .5f - hm) * .05f;
      wall(h[i] + t * .35f + o, h[i] + t * .95f + o, hm, std::min(y[i], y[j]) - 1.f, std::min(y[i], y[j]) - 1.f, LOW + .4f, glass);
    }
  }
  {  // the hall's roof, behind the wall tops
    MB m = mb();
    m.st = roofF;
    for (int i = 0; i < hn; i++) {
      const int j = (i + 1) % hn;
      vec3 A{h[i].x, y[i] - .5f, h[i].y}, B{h[j].x, y[j] - .5f, h[j].y}, C{hm.x, 15.f, hm.y};
      if (cross(B - A, C - A).y < 0) std::swap(A, B);
      const vec3 N = norm(cross(B - A, C - A));
      const uint32_t k = m.vert(A, N, {A.x, A.z});
      m.vert(B, N, {B.x, B.z}), m.vert(C, N, {C.x, C.z});
      m.tri(k, k + 1, k + 2);
    }
  }
  // the tower: a triangle with a rounded edge to the north, the top sloping down to the south
  const vec2 T[] = {{-3904.9f, -555.6f}, {-3905.7f, -561.7f}, {-3906.2f, -562.6f}, {-3907.1f, -562.9f}, {-3908.1f, -562.5f}, {-3910.2f, -555.6f}};
  const int tn = 6;
  const vec2 tm{-3907.5f, -558.6f};
  auto topAt = [](vec2 p) { return 48.f - (p.y + 562.9f) * 1.42f; };
  auto taper = [&](vec2 p, float k) { return tm + (p - tm) * k; };
  MB m = mb();
  for (int i = 0; i < tn; i++) {
    const vec2 a = T[i], c = T[(i + 1) % tn];
    wall(a, c, tm, topAt(a), topAt(c), 0, brick);
  }
  m.st = white;
  {
    vec3 v[tn];
    for (int i = 0; i < tn; i++) {
      const vec2 p = taper(T[i], 1.05f);
      v[i] = {p.x, topAt(p) + .08f, p.y};
    }
    for (int i = 1; i + 1 < tn; i++) {
      vec3 A = v[0], B = v[i], C = v[i + 1];
      if (cross(B - A, C - A).y < 0) std::swap(B, C);
      const vec3 N = norm(cross(B - A, C - A));
      const uint32_t k = m.vert(A, N, {0, 0});
      m.vert(B, N, {1, 0}), m.vert(C, N, {1, 1});
      m.tri(k, k + 1, k + 2);
    }
  }
  m.st = S(0x3c4044, M_METAL, .5f);  // the gutter, jutting out like a gargoyle
  m.bbox({-3910.6f, 37.2f, -555.5f}, {-3904.5f, 37.6f, -554.5f}, 0);
  m.st = S(0x15181a, M_PLAIN, .9f);  // the bell chamber, open east and west, with the white cross in it
  for (float s : {-1.f, 1.f}) {
    const vec2 a = s > 0 ? T[0] : T[5], c = s > 0 ? T[1] : T[4], t = norm(c - a), o = norm((a + c) * .5f - tm) * .06f;
    wall(a + t * 1.5f + o, a + t * 4.1f + o, tm, 34.4f, 34.4f, 30.8f, S(0x15181a, M_PLAIN, .9f));
    wall(a + t * 2.65f + o * 1.6f, a + t * 2.9f + o * 1.6f, tm, 34.f, 34.f, 30.8f, white);
    wall(a + t * 2.f + o * 1.6f, a + t * 3.6f + o * 1.6f, tm, 33.2f, 33.2f, 32.95f, white);
  }
  if (fine) gtamsCollision(b.p, b.tri, b.tn, 0, 13.f);
}

// ---- Plein '40-'45 ----
// The street market on its field (OSM's marketplace: four corners), the Vrijheidscarillon by Dick Slebos (1960, 15 m: eight slanting
// concrete columns in pairs, the frame with 31 bells, a cabin under a canopy) with its speaker's platform and 18 m flagpole.
void gtamsMarketStall(vec2 c, float yaw, int kind, bool fine) {
  static const unsigned stripe[6] = {0x2f6fa8, 0xb8302a, 0x3a7a46, 0xd8a03a, 0x6a4a8a, 0x2a8a8a};
  static const unsigned goods[4][6] = {{0xd8401f, 0x4f9a34, 0xf0b428, 0xe87a24, 0x7a2f5a, 0x8ab84a},   // fruit and vegetables
                                       {0x2f4f8f, 0xc84a6a, 0xe8e2d2, 0x3a3a42, 0x8a5aa0, 0x58a0a0},   // clothes and cloth
                                       {0xd8c08a, 0xb88a4a, 0xe8d8a8, 0xc89a5a, 0x9a6a34, 0xe0c890},   // bread, nuts, cheese
                                       {0xc8d0d4, 0xe8e8e4, 0xd89a8a, 0xb8c4c8, 0xe0b0a0, 0xa8b4ba}};  // fish on ice
  const int g = kind & 3;
  const int role = kind >> 8;  // 1 flowers, 2 food: the square recycles its flower market and food stalls (user 2027-01-02)
  MB m = mb();
  m.X = mAt({c.x, .03f, c.y}, yaw);
  m.st = S(0x9aa0a4, M_METAL, .5f);
  for (float x : {-1.9f, 1.9f})
    for (float z : {-1.f, 1.f}) m.bbox({x - .03f, 0, z - .03f}, {x + .03f, z > 0 ? 2.35f : 2.6f, z + .03f});
  for (int i = 0; i < 6; i++) {  // the striped sail, lower at the front
    m.st = S(i & 1 ? 0xf0ece0 : stripe[kind % 6], M_CLOTH, .9f);
    const float a = -2.1f + i * .7f, b = a + .7f;
    m.quad({a, 2.25f, 1.6f}, {b, 2.25f, 1.6f}, {b, 2.65f, -1.15f}, {a, 2.65f, -1.15f});
    m.quad({a, 2.63f, -1.15f}, {b, 2.63f, -1.15f}, {b, 2.23f, 1.6f}, {a, 2.23f, 1.6f});
    m.quad({a, 2.02f, 1.6f}, {b, 2.02f, 1.6f}, {b, 2.25f, 1.6f}, {a, 2.25f, 1.6f});
  }
  m.st = S(g == 1 ? 0x35506a : 0x3f6b3c, M_CLOTH, .9f);
  m.bbox({-1.85f, 0, -.35f}, {1.85f, .82f, .95f});
  if (!role) {
    for (int i = 0; i < 6; i++) {
      m.st = S(goods[g][(i + kind) % 6], g == 1 ? M_CLOTH : M_PLAIN, .8f);
      const float x = -1.55f + i * .62f, h = .08f + .05f * ((i * 7 + kind) % 3);
      m.bbox({x - .27f, .82f, .32f}, {x + .27f, .84f + h, .9f});
      if (fine) m.st = S(goods[g][(i + kind + 3) % 6], g == 1 ? M_CLOTH : M_PLAIN, .8f), m.bbox({x - .27f, .82f, -.3f}, {x + .27f, .92f + h, .26f});
      if (fine && g == 1) m.bbox({x - .2f, 1.25f, -.98f}, {x + .2f, 2.2f, -.92f});  // on hangers along the back
    }
  } else if (role == 1) {  // flowers: stepped crates of tulips, the Bloemenmarkt's show on a market stall
    static const unsigned tulip[] = {0xf2c81e, 0xd8301f, 0xe8622a, 0xd84a8a, 0xf0ece0, 0x7a2f8a};
    for (int j = 0; j < 3; j++) {
      const float y = .84f + .26f * j, z = .78f - .4f * j;
      m.st = S(0x8a6a42, M_WOOD, .85f);
      m.bbox({-1.7f, y - .24f, z - .17f}, {1.7f, y, z + .17f});
      for (int i = 0; i < 9; i++) {
        const float x = -1.5f + 3.f * (i + .5f) / 9;
        m.st = S(0xf1eee6, M_PLAIN, .85f);
        m.cyl({x, y, z}, {x, y + .18f, z}, .07f, .12f, 6, false);
        m.st = S(0x4f8a34, M_PLAIN, .9f);
        m.cyl({x, y + .16f, z}, {x, y + .24f, z}, .1f, .12f, 6, false);
        m.st = S(tulip[(i / 3 + j * 2 + kind) % 6], M_PLAIN, .7f);
        m.ball({x, y + .29f, z}, {.13f, .1f, .13f}, 6, 4);
      }
    }
  } else {  // food: a pot steaming at one end, warm loaves stacked at the other
    m.st = S(0x9aa0a4, M_METAL, .45f, 0, .6f);
    m.cyl({-1.25f, .82f, -.05f}, {-1.25f, 1.42f, -.05f}, .3f, .34f, 10, false);
    m.st = S(0x6a4a32, M_WOOD, .8f);
    m.ball({-1.25f, 1.46f, -.05f}, {.34f, .08f, .34f}, 10, 5);
    for (int i = 0; i < 6; i++) {
      m.st = S(i & 1 ? 0xb08a52 : 0xc89a5a, M_PLAIN, .8f);
      m.ball({.15f + (i % 3) * .55f, .9f + (i / 3) * .18f, .45f - (i % 2) * .3f}, {.2f, .12f, .14f}, 8, 5);
    }
  }
  if (fine) solid(SOL_BOX, {c.x, 0, c.y}, {2.f, 0, 1.05f}, yaw, 0, 2.2f, 2.2f, SF_WOOD, true);
}
void gtamsCarillon(vec2 c, float yaw, bool fine) {
  MB m = mb();
  m.X = mAt({c.x, 0, c.y}, yaw);
  const Finish concrete = S(0xb9b5a8, M_PLAIN, .85f), bronze = S(0x5f6b4e, M_METAL, .5f, 0, .7f), steel = S(0x3f5560, M_METAL, .5f, 0, .5f);
  m.st = concrete;
  m.bbox({-3.6f, 0, -3.6f}, {3.6f, .35f, 3.6f});
  for (float sx : {-1.f, 1.f})
    for (float sz : {-1.f, 1.f})  // four pairs, leaning towards each other
      for (float q : {-1.f, 1.f}) m.cyl({sx * (2.6f + q * .55f), .3f, sz * 2.5f}, {sx * (2.6f - q * .25f), 10.6f, sz * 2.f}, .2f, .15f, 8, false);
  m.st = steel;
  for (float y : {8.f, 10.6f, 13.6f}) {
    for (float s : {-1.f, 1.f}) m.bbox({-3.f, y, s * 2.05f - .1f}, {3.f, y + .2f, s * 2.05f + .1f}), m.bbox({s * 2.9f - .1f, y, -2.05f}, {s * 2.9f + .1f, y + .2f, 2.05f});
  }
  for (float sx : {-2.9f, -1.f, 1.f, 2.9f})
    for (float sz : {-2.05f, 2.05f}) m.bbox({sx - .07f, 8.f, sz - .07f}, {sx + .07f, 14.2f, sz + .07f});
  m.st = S(0x8fa3a8, M_PLAIN, .25f);  // the player's cabin
  m.bbox({-1.2f, 8.2f, -1.1f}, {1.2f, 10.5f, 1.1f});
  m.st = concrete;  // the canopy
  m.bbox({-3.5f, 14.2f, -2.7f}, {3.5f, 14.45f, 2.7f});
  m.bbox({-3.f, 14.45f, -2.2f}, {3.f, 15.f, 2.2f});
  m.st = bronze;
  int n = 0;
  for (int row = 0; row < 4 && n < 31; row++)
    for (int i = 0; i < 9 && n < 31; i++, n++) {
      const float r = .42f - n * .009f, y = row & 1 ? 12.6f : 13.7f, z = row < 2 ? 1.6f : -1.6f, x = -2.6f + i * .65f;
      m.cyl({x, y - r * 1.6f, z}, {x, y - r * .35f, z}, r, r * .55f, fine ? 10 : 6, true);
    }
  if (fine) solid(SOL_BOX, {c.x, 0, c.y}, {3.4f, 0, 2.9f}, yaw, 0, 10.6f, 10.6f, SF_BRICK, true);
  // the speaker's platform and the flag
  m.st = concrete;
  m.bbox({5.f, 0, -1.6f}, {8.2f, .9f, 1.6f});
  m.bbox({8.2f, 0, -1.1f}, {8.8f, .45f, 1.1f});
  if (fine) solid(SOL_BOX, xform(m.X, {6.6f, 0, 0}), {1.6f, 0, 1.6f}, yaw, 0, .9f, .9f, SF_BRICK, true);
  m.st = S(0xf0f0ec, M_METAL, .4f);
  m.cyl({9.8f, 0, 0}, {9.8f, 18.f, 0}, .09f, .05f, 8);
  static const unsigned flag[3] = {0xae1c28, 0xf4f4f0, 0x21468b};
  for (int i = 0; i < 3; i++) {
    m.st = S(flag[i], M_CLOTH, .8f);
    m.bbox({9.88f, 17.2f - i * .55f, -.015f}, {12.4f, 17.75f - i * .55f, .015f});
  }
}
void gtamsCuypMarket(float x0, float x1, float z0, float z1, bool fine) {
  if (x1 < -615 || x0 > 72 || z1 < 1680 || z0 > 1990) return;
  for (const GtamsStall &b : gtamsCuypStalls())
    if (b.c.x >= x0 && b.c.x < x1 && b.c.y >= z0 && b.c.y < z1) gtamsMarketStall(b.c, b.yaw, b.kind, fine);
}
void gtamsPlein4045(float x0, float x1, float z0, float z1, bool fine) {
  if (x1 < -5440 || x0 > -5290 || z1 < -900 || z0 > -680) return;
  auto in = [&](vec2 p) { return p.x >= x0 && p.x < x1 && p.y >= z0 && p.y < z1; };
  const vec2 bell{-5391.f, -770.5f};
  if (in(bell)) gtamsCarillon(bell, -1.326f, fine);
  const vec2 A{-5402.f, -778.f}, u = norm(vec2{24.f, -96.f}), v{-u.y, u.x};  // along the field, and across it to the east
  const float yaw = atan2f(u.y, u.x);
  for (int row = 0; row < 4; row++)
    for (int i = 0; i < 17; i++) {
      if (i == 8) continue;  // the cross aisle
      const vec2 p = A + u * (10.f + i * 4.8f) + v * (7.f + row * 11.5f);
      if (!in(p) || gtamsInsideMass(p.x, p.y) || gtamsInWater(p.x, p.y) || gtamsInCarriage(p.x, p.y, -2.2f)) continue;
      int kind = row * 5 + i * 3 + i / 4;
      if (i % 6 == 2) kind |= 1 << 8;       // a flower stall among them, as on the Bloemenmarkt
      else if (i % 9 == 5) kind |= 2 << 8;  // and the food stalls the square recycles
      gtamsMarketStall(p, yaw + (row & 1 ? PI : 0), kind, fine);
    }
  if (!fine) return;
  for (int i = 0; i < 12; i++) {  // trees and benches on both long sides
    for (float s : {-3.f, 53.f}) {
      const vec2 p = A + u * (i * 8.6f + 2.f) + v * s;
      if (in(p) && len(p - bell) > 9 && !gtamsInsideMass(p.x, p.y) && !gtamsInCarriage(p.x, p.y, -1.5f)) put(i % 3 == 1 ? PR_BENCH : PR_TREE_A, p.x, p.y, i % 3 == 1 ? yaw : i * 1.3f);
    }
  }
}

// ---- Winkelcentrum Plein '40-'45: the centre and its anchor row (user 2027-01-02) ----
// The centre's own site is an indoor centre with an underground garage, and from outside the whole
// block is one building; the row at Plein '40-'45 12-13 carries Jumbo and Action, with Tanger above
// Jumbo. Both read as housing today: plain brick shells under garden-city fronts. This pass dresses
// their outsides as retail — a ground-floor glazing band with entrance portals, a fascia line at the
// shop head, light cladding over and a parapet on the flat roof — so the block reads as a shop from
// every side. The names come from the retail rows (Jumbo at 12, Action at 13); Tanger waits for an
// upper-band fascia. Picked by position, not by index: the four masses of the centre and its row.
void gtamsPleinMall(float x0, float x1, float z0, float z1, bool fine) {
  if (x1 < -5372 || x0 > -5256 || z1 < -932 || z0 > -756) return;
  const Finish glass = S(0x2a3a44, M_WINDOW, .15f), clad = S(0xb9b5ac, M_PLAIN, .75f), band = S(0xe9e7e1, M_PLAIN, .6f),
               steel = S(0x5a5f63, M_METAL, .45f, 0, .6f), dark = S(0x24282c, M_PLAIN, .7f);
  for (int i = 0; i < C43_MASSES_N; i++) {
    const GtamsMass &b = C43_MASSES[i];
    if (!gtamsPleinMallMass(b.cx, b.cz)) continue;
    if (!(b.cx >= x0 && b.cx < x1 && b.cz >= z0 && b.cz < z1)) continue;  // the owner tile dresses it
    const bool ccw = gtamsArea(b.p, b.n) >= 0;
    for (int e = 0; e < b.n; e++) {
      vec2 a = b.p[e], c = b.p[(e + 1) % b.n], d = c - a;
      const float w = len(d);
      if (w < 4.f) continue;
      vec2 t = d * (1.f / w), inward{-t.y, t.x};
      if (!ccw) inward = inward * -1.f;
      const vec2 mid = (a + c) * .5f, out = mid - inward * 2.2f;
      if (gtamsInsideMass(out.x, out.y) || gtamsInWater(out.x, out.y)) continue;  // a party wall
      const vec2 r = gtamsFrontRight(inward), o = a - inward * .06f;
      MB m = facade({o.x, 0, o.y}, {r.x, 0, r.y}, {-inward.x, 0, -inward.y});
      m.st = dark;  // the plinth under the glazing
      gfRect(m, 0, 0, w, .35f, .03f);
      {  // the glazing band, one bay every three metres, with its post; party walls never reach here
        for (float x = .2f; x + 2.8f < w; x += 3.f) {
          m.st = glass;
          m.quad({x, .35f, .02f}, {x + 2.8f, .35f, .02f}, {x + 2.8f, 3.55f, .02f}, {x, 3.55f, .02f});
          if (fine) {
            m.st = steel;
            m.bbox({x - .07f, .3f, 0}, {x + .07f, 3.6f, .14f});
            m.bbox({x + 2.8f - .07f, .3f, 0}, {x + 2.8f + .07f, 3.6f, .14f});
          }
        }
      }
      m.st = band;  // the fascia line at the shop head
      gfRect(m, 0, 3.6f, w, 4.55f, .04f);
      m.st = steel;
      gfRect(m, 0, 4.55f, w, 4.7f, .02f);
      if (fine) {
        m.st = glass;  // the high strip of the hall behind it
        for (float x = 1.5f; x + 2.f < w; x += 4.5f) m.quad({x, 8.f, .02f}, {x + 2.f, 8.f, .02f}, {x + 2.f, 9.6f, .02f}, {x, 9.6f, .02f});
        if (w > 12.f) {  // an entrance: a recess, a canopy and two posts
          m.st = dark;
          gfRect(m, w * .5f - 2.f, 0, w * .5f + 2.f, 3.2f, .2f);
          m.st = steel;
          m.bbox({w * .5f - 2.5f, 3.3f, 0}, {w * .5f + 2.5f, 3.52f, 1.35f});
          for (float s : {-2.2f, 2.2f}) m.cyl({w * .5f + s, 0, 1.2f}, {w * .5f + s, 3.3f, 1.2f}, .07f, .07f, 8);
        }
      }
      m.st = clad;  // the parapet on the flat roof, on every edge
      gfRect(m, 0, b.h - .9f, w, b.h + .35f, .06f);
      m.st = band;
      gfRect(m, 0, b.h + .35f, w, b.h + .52f, .1f);
    }
  }
}
