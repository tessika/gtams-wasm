// ---- Landmarks, second set: Noorderkerk, Magna Plaza, Madame Tussauds / P&C, Rijksmuseum ----
// Members of Kit, called from gtamsLandmark (landmarks.inc has the rules and the shared helpers).

// A front of our own between two points: x runs from the left end (seen from the street), y up, z out of the wall.
// `inside` is any point behind it, `fwd` shifts the plane out towards the street.
MB lmFront(vec2 a, vec2 b, vec2 inside, float fwd, float &W) {
  W = len(b - a);
  const vec2 t = (b - a) * (1.f / W);
  vec2 n{t.y, -t.x};
  if (dot(n, inside - a) > 0) n = n * -1.f;
  const vec2 r = gtamsFrontRight(n * -1.f), o = (dot(r, t) > 0 ? a : b) + n * fwd;
  return facade({o.x, 0, o.y}, {r.x, 0, r.y}, {n.x, 0, n.y});
}
vec2 lmWorld(MB &m, float x, float z = 0) const {
  const vec3 q = xform(m.X, {x, 0, z});
  return {q.x, q.z};
}
// A round-arched opening: glass (or a dark hole), its stone ring and, near by, `bars` upright and `rows` level glazing bars.
// ys is where the arch springs, hw half the width.
void lmArch(MB &m, float cx, float y, float hw, float ys, float z, const Finish &in, const Finish &ring, float rw, bool fine, unsigned frame = 0, int bars = 0,
            int rows = 0) {
  const int N = fine ? 10 : 6;
  vec2 p[12];
  for (int i = 0; i <= N; i++) p[i] = {cx + cosf(PI * i / N) * hw, ys + sinf(PI * i / N) * hw};
  m.st = in;
  if (in.mat == M_WINDOW) {
    const float u = floorf(cx * .7f + y) * 3.1f + 1.55f;
    m.quadUV({cx - hw, y, z}, {cx + hw, y, z}, {cx + hw, ys, z}, {cx - hw, ys, z}, {u - std::min(hw, 1.2f), .9f, u + std::min(hw, 1.2f), 2.7f});
    m.st = S(0x222b33, M_PLAIN, .15f);
  } else
    gfRect(m, cx - hw, y, cx + hw, ys, z);
  for (int i = 0; i < N; i++) gfTri(m, {cx, ys}, p[i], p[i + 1], z);
  m.st = ring;
  if (rw > 0) {
    for (int i = 0; i < N; i++) {
      const float a0 = PI * i / N, a1 = PI * (i + 1) / N, R = hw + rw;
      gfBand(m, {cx + cosf(a0) * R, ys + sinf(a0) * R}, {cx + cosf(a1) * R, ys + sinf(a1) * R}, rw, {cx, ys}, z - .02f, z + .08f);
    }
    for (float s : {-1.f, 1.f}) gfRect(m, cx + s * (hw + rw * .5f) - rw * .5f, y, cx + s * (hw + rw * .5f) + rw * .5f, ys, z + .08f);
  }
  if (!fine || !bars) return;
  m.st = S(frame, M_PLAIN, .5f);
  for (int i = 0; i <= bars; i++) {
    const float x = -hw + 2 * hw * i / bars, h = i % 2 ? .035f : .06f;
    gfRect(m, cx + x - h, y, cx + x + h, ys + sqrtf(std::max(0.f, hw * hw - x * x)), z + .04f);
  }
  for (int i = 0; i <= rows; i++) {
    const float yy = y + (ys - y) * i / rows;
    gfRect(m, cx - hw, yy - .04f, cx + hw, yy + .04f, z + .045f);
  }
}
// A gable: the wall over a front from x0 to x1, foot y0, top at `top`, in `steps` steps with stone caps (0: a plain triangle).
void lmGable(MB &m, float x0, float x1, float y0, float top, float zb, float zf, int steps, const Finish &wall, const Finish &stone) {
  const float c = (x0 + x1) * .5f, h = (x1 - x0) * .5f;
  if (!steps) {
    const vec2 p[3] = {{x0, y0}, {x1, y0}, {c, top}};
    m.st = wall;
    gfTri(m, p[0], p[1], p[2], zf);
    gfTri(m, p[0], p[1], p[2], zb, true);
    m.st = stone;
    gfBand(m, p[2], p[0], .35f, {c, y0}, zb, zf + .12f);
    gfBand(m, p[1], p[2], .35f, {c, y0}, zb, zf + .12f);
    return;
  }
  for (int i = 0; i < steps; i++) {
    const float w = h * (steps - i) / steps, a = y0 + (top - y0) * i / steps, b = y0 + (top - y0) * (i + 1) / steps;
    m.st = wall;
    m.bbox({c - w, a, zb}, {c + w, b, zf}, 4);
    m.st = stone;
    m.bbox({c - w - .07f, b - .02f, zb - .05f}, {c + w + .07f, b + .14f, zf + .08f}, 4);
  }
}
// A steep roof on a square (or oblong) foot that ends flat: half sizes a -> b between y0 and y1, in the frame's axes.
void lmHip(MB &m, vec3 c, vec2 a, vec2 b, float y1) {
  const vec3 p[4] = {{c.x - a.x, c.y, c.z + a.y}, {c.x + a.x, c.y, c.z + a.y}, {c.x + a.x, c.y, c.z - a.y}, {c.x - a.x, c.y, c.z - a.y}};
  const vec3 q[4] = {{c.x - b.x, y1, c.z + b.y}, {c.x + b.x, y1, c.z + b.y}, {c.x + b.x, y1, c.z - b.y}, {c.x - b.x, y1, c.z - b.y}};
  for (int i = 0; i < 4; i++) m.quad(p[i], p[(i + 1) % 4], q[(i + 1) % 4], q[i]);
  m.quad(q[0], q[1], q[2], q[3]);
}

// ---- Noorderkerk (Noordermarkt) ----
// Hendrick de Keyser's Greek cross (1623): four arms of the same length in brown brick, two very tall many-paned windows in each
// end wall, a gable with a round window between stone scrolls and a little pediment, slate roofs that cross, a small
// lantern on the crossing.
void lmNoorder(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  const float H = 13.f, R = 20.5f;
  const unsigned brick = 0x6b4a3a, stone = 0xd2c6ac, slate = 0x454a52;
  const Finish wallF = S(brick, M_BRICK, .9f, 0, .2f), stoneF = S(stone, M_STONE, .85f, 0, .3f), slateF = S(slate, M_ROOF, .6f, 0, .25f),
               glass = S(0xffffff, M_WINDOW, .1f);
  GtamsFacadeStyle st;
  st.wallMat = M_BRICK, st.wall = brick, st.stone = stone;
  const vec2 C{-946.6f, -769.f};
  static const vec2 ends[4][2] = {
      {{-928.083f, -768.258f}, {-931.679f, -782.724f}}, {{-945.047f, -789.454f}, {-959.281f, -785.367f}}, {{-964.939f, -774.180f}, {-961.375f, -759.690f}}, {{-947.493f, -744.423f}, {-934.608f, -747.683f}}};
  lmBays(b, 5.f, x0, x1, z0, z1, [&](MB &m, float xa, float xb, float L, vec2, int, int) {
    const float cx = (xa + xb) * .5f, w = xb - xa;
    m.st = wallF;
    m.quad({xa, 0, 0}, {xb, 0, 0}, {xb, H, 0}, {xa, H, 0});
    m.st = stoneF;
    m.bbox({xa, 0, 0}, {xb, 1.1f, .14f}, 1 | 2 | 16 | 4);
    gfCornice(m, xa, xb, H, .45f, st, fine);
    if (L < 12.5f && w > 3.f) lmArch(m, cx, 4.6f, 1.05f, 9.4f, .03f, glass, stoneF, .28f, fine, 0xe9e5da, 4, 6);
  });
  if (!lmIn(C, x0, x1, z0, z1)) return;
  if (fine) gtamsCollision(b.p, b.tri, b.tn, 0, H);
  {
    MB m = mb();
    m.st = slateF;
    lmFootCap(m, b, H, -1e5f, 1e5f, -1e5f, 1e5f);
  }
  for (auto &e : ends) {
    float W;
    MB m = lmFront(e[0], e[1], C, .03f, W);
    const float c = W * .5f, D = dot((e[0] + e[1]) * .5f - C, norm((e[0] + e[1]) * .5f - C));
    // the arm's roof, from its gable to the crossing
    m.st = slateF;
    m.quad({-.3f, H, -.4f}, {-.3f, H, -D}, {c, R, -D}, {c, R, -.4f});
    m.quad({W + .3f, H, -D}, {W + .3f, H, -.4f}, {c, R, -.4f}, {c, R, -D});
    m.st = wallF;
    gfTri(m, {0, H}, {W, H}, {c, R}, -.35f);
    // two tall windows, a low door between them
    for (float s : {-1.f, 1.f}) lmArch(m, c + s * 3.1f, 2.9f, 1.75f, 9.3f, .03f, glass, stoneF, .38f, fine, 0xe9e5da, 6, 9);
    for (float x : {0.f, W - .8f}) {
      m.st = wallF;
      m.bbox({x, 0, 0}, {x + .8f, H - .5f, .22f}, 16 | 4);
    }
    // the gable: a wall 7.6 m wide with the round window, scrolls down to the eaves, a cornice and a pediment
    const float g = 3.8f, G = 18.2f;
    m.st = wallF;
    m.bbox({c - g, H, -.5f}, {c + g, G, .06f}, 4);
    m.st = stoneF;
    for (float s : {-1.f, 1.f}) {
      m.bbox({c + s * (g - .35f) - .35f, H, 0}, {c + s * (g - .35f) + .35f, G, .16f}, 16 | 4);
      vec2 last{c + s * g, H + 3.9f};
      for (int i = 1; i <= 6; i++) {  // the scroll: a hollow curve from the gable's shoulder out to the corner
        const float a = PI * .5f * i / 6;
        const vec2 q{c + s * (g + (c - g - .2f) * (1 - cosf(a))), H + 3.9f * (1 - sinf(a)) + .1f};
        m.st = wallF;
        gfTri(m, {c + s * g, H}, last, q, .04f);
        gfTri(m, {c + s * g, H}, last, q, -.45f, true);
        m.st = stoneF;
        gfBand(m, last, q, .42f, {c + s * g, H}, -.45f, .16f);
        last = q;
      }
    }
    m.bbox({c - g - .3f, G, -.7f}, {c + g + .3f, G + .4f, .45f});
    lmGable(m, c - g, c + g, G + .4f, G + 2.1f, -.5f, .1f, 0, wallF, stoneF);
    const vec3 rc{c, H + 2.7f, .06f};
    m.cyl(rc, rc + vec3{0, 0, .12f}, 1.75f, 1.75f, fine ? 24 : 12, true);
    m.st = S(0x222b33, M_PLAIN, .15f);
    m.cyl(rc + vec3{0, 0, .12f}, rc + vec3{0, 0, .15f}, 1.4f, 1.4f, fine ? 24 : 12, true);
    m.st = stoneF;
    if (fine) {
      for (int i = 0; i < 8; i++) {
        const float a = TAU * i / 8;
        const vec2 d{cosf(a), sinf(a)};
        gfBand(m, vec2{rc.x, rc.y} + d * .45f, vec2{rc.x, rc.y} + d * 1.4f, .09f, {rc.x + d.y * 9, rc.y - d.x * 9}, .2f, .24f);
      }
      m.cyl(rc + vec3{0, 0, .15f}, rc + vec3{0, 0, .22f}, .5f, .5f, 12, true);
    }
  }
  // the lantern on the crossing
  MB m = mb();
  const vec3 c{C.x, 0, C.y};
  m.st = slateF;
  m.cyl(c + vec3{0, R - 2.5f, 0}, c + vec3{0, R + 1.6f, 0}, 2.5f, 1.9f, 8, true);
  m.st = S(0xe4ddcc, M_PLAIN, .7f);
  m.cyl(c + vec3{0, R + 1.6f, 0}, c + vec3{0, R + 2.1f, 0}, 2.1f, 2.1f, 8, true);
  for (int i = 0; i < 8; i++) {
    const vec3 q = c + vec3{cosf(TAU * (i + .5f) / 8), 0, sinf(TAU * (i + .5f) / 8)} * 1.6f;
    m.cyl(q + vec3{0, R + 2.1f, 0}, q + vec3{0, R + 5.f, 0}, .17f, .17f, 6, false);
  }
  m.cyl(c + vec3{0, R + 5.f, 0}, c + vec3{0, R + 5.4f, 0}, 2.1f, 2.1f, 8, true);
  m.st = S(0x3c4a4c, M_ROOF, .5f, 0, .25f);
  m.ball(c + vec3{0, R + 5.4f, 0}, {1.75f, 2.1f, 1.75f}, 8, 6);
  m.cyl(c + vec3{0, R + 7.3f, 0}, c + vec3{0, R + 9.6f, 0}, .3f, .05f, 6, false);
  m.st = S(0xd6a93c, M_METAL, .3f, 0, .9f);
  m.ball(c + vec3{0, R + 9.7f, 0}, {.3f, .3f, .3f}, 8, 6);
}

// The one-storey annexe against its east wall.
void lmAnnexe(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  const float H = 3.8f;
  GtamsFacadeStyle st;
  st.wall = 0x7c5443, st.stone = 0xd2c6ac;
  lmBays(b, 3.4f, x0, x1, z0, z1, [&](MB &m, float xa, float xb, float, vec2, int k, int) {
    m.st = S(st.wall, M_BRICK, .9f, 0, .2f);
    m.quad({xa, 0, 0}, {xb, 0, 0}, {xb, H, 0}, {xa, H, 0});
    if (xb - xa > 2) gfWindow(m, (xa + xb) * .5f - .55f, 1.1f, 1.1f, 1.7f, st, fine, k, b.seed);
    gfCornice(m, xa, xb, H, .25f, st, fine);
  });
  MB m = mb();
  m.st = S(0x55585c, M_ROOF, .7f);
  lmFootCap(m, b, H, x0, x1, z0, z1);
  if (fine && lmIn({b.cx, b.cz}, x0, x1, z0, z1)) gtamsCollision(b.p, b.tri, b.tn, 0, H);
}

// ---- Magna Plaza (Nieuwezijds Voorburgwal) ----
// The old head post office (C.P. Peters, 1899): red brick with a cream stripe every metre, tall arched windows at street
// level, pairs of windows above, a row of small stepped gables along the eaves, two thin towers with pear-shaped tops
// beside the entrance and a turret on every corner.
void lmMagna(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  const GtamsLmBox o = gtamsLmBoxOf(b);
  const float H = 17.5f, HT = 24.f, D = 8.f;
  const unsigned brick = 0x8a4b38, stone = 0xdccba4, slate = 0x4a5057, lead = 0x7d868a;
  const Finish wallF = S(brick, M_BRICK, .9f, 0, .2f), stoneF = S(stone, M_STONE, .85f, 0, .3f), glass = S(0xffffff, M_WINDOW, .1f);
  GtamsFacadeStyle st;
  st.wallMat = M_BRICK, st.wall = brick, st.stone = stone, st.frame = 0x4b3a2e, st.smallPanes = false;
  lmBays(b, 3.7f, x0, x1, z0, z1, [&](MB &m, float xa, float xb, float, vec2, int k, int) {
    const float cx = (xa + xb) * .5f, w = xb - xa;
    m.st = wallF;
    m.quad({xa, 0, 0}, {xb, 0, 0}, {xb, H, 0}, {xa, H, 0});
    m.st = stoneF;
    m.bbox({xa, 0, 0}, {xb, 1.3f, .16f}, 1 | 2 | 16 | 4);
    for (float y = 2.1f; y < H - 1; y += 1.05f) gfRect(m, xa, y, xb, y + .3f, .015f);  // the stripes
    for (float y : {6.9f, 12.1f}) m.bbox({xa, y, 0}, {xb, y + .35f, .2f}, 1 | 2 | 16);
    gfCornice(m, xa, xb, H, .5f, st, fine, fine);
    if (w < 2.4f) return;
    lmArch(m, cx, 1.9f, .98f, 5.1f, .04f, glass, stoneF, .3f, fine, st.frame, 2, 3);
    for (float s : {-.72f, .72f}) {
      lmArch(m, cx + s, 7.8f, .5f, 10.6f, .04f, glass, stoneF, .17f, fine, st.frame, 2, 2);
      gfWindow(m, cx + s - .48f, 13.f, .96f, 2.8f, st, fine, k, b.seed + 5);
    }
    m.st = stoneF;
    m.cyl({cx, 7.8f, .14f}, {cx, 10.6f, .14f}, .12f, .12f, 6, false);
    if (k % 2 == 0) {  // a stepped gable with its own window, and its roof running back into the big one
      lmGable(m, cx - 1.4f, cx + 1.4f, H, H + 3.4f, -.5f, .05f, 3, wallF, stoneF);
      gfWindow(m, cx - .42f, H + .5f, .84f, 1.4f, st, false, k, b.seed + 9);
    } else {
      m.st = stoneF;  // a parapet with a pinnacle between them
      m.bbox({xa, H, -.35f}, {xb, H + .9f, .02f}, 4);
      lmPyramid(m, {cx, H + .9f, -.17f}, .25f, H + 2.2f);
    }
  });
  {
    MB m = mb();
    m.st = S(slate, M_ROOF, .6f, 0, .25f);
    lmFootCap(m, b, H, x0, x1, z0, z1);
    lmRoof(m, b, o, H, HT, D, x0, x1, z0, z1, fine);
  }
  if (fine && lmIn({b.cx, b.cz}, x0, x1, z0, z1)) gtamsCollision(b.p, b.tri, b.tn, 0, H);
  // a tower's top: an open lantern, the lead pear, the spike (c: its foot; r: half the tower)
  auto crown = [&](MB &m, vec3 c, float r, float h) {
    m.st = stoneF;
    m.cyl(c, c + vec3{0, .4f, 0}, r * 1.3f, r * 1.3f, 8, true);
    for (int i = 0; i < 8; i++) {
      const vec3 q = c + vec3{cosf(TAU * i / 8), 0, sinf(TAU * i / 8)} * r;
      m.cyl(q + vec3{0, .4f, 0}, q + vec3{0, h * .3f, 0}, r * .13f, r * .13f, 5, false);
    }
    m.st = S(lead, M_ROOF, .5f, 0, .2f);
    m.cyl(c + vec3{0, h * .3f, 0}, c + vec3{0, h * .34f, 0}, r * 1.35f, r * 1.2f, 8, true);
    m.cyl(c + vec3{0, h * .34f, 0}, c + vec3{0, h * .48f, 0}, r * 1.1f, r * .5f, 8, false);
    m.ball(c + vec3{0, h * .56f, 0}, {r * .72f, h * .11f, r * .72f}, 8, 6);
    m.cyl(c + vec3{0, h * .62f, 0}, c + vec3{0, h, 0}, r * .32f, .03f, 8, false);
    m.st = S(0xd6a93c, M_METAL, .3f, 0, .9f);
    m.ball(c + vec3{0, h, 0}, {.18f, .18f, .18f}, 6, 4);
  };
  const vec2 in{b.cx, b.cz};
  // the corner turrets: eight-sided, striped, from the first floor up
  static const vec2 corner[4] = {{-688.39f, -36.43f}, {-683.84f, 12.33f}, {-720.15f, -38.65f}, {-725.8f, 33.4f}};
  for (int i = 0; i < 4; i++) {
    const vec2 q = corner[i] + norm(in - corner[i]) * 1.2f;
    if (!lmIn(q, x0, x1, z0, z1)) continue;
    MB m = mb();
    const vec3 c{q.x, 0, q.y};
    m.st = wallF;
    m.cyl(c + vec3{0, 6.f, 0}, c + vec3{0, 21.5f, 0}, 2.1f, 2.1f, 8, true);
    m.st = stoneF;
    m.cyl(c + vec3{0, 4.6f, 0}, c + vec3{0, 6.f, 0}, 1.f, 2.2f, 8, false);
    for (float y = 6.f; y < 21.6f; y += fine ? 1.55f : 5.2f) m.cyl(c + vec3{0, y, 0}, c + vec3{0, y + .3f, 0}, 2.16f, 2.16f, 8, true);
    crown(m, c + vec3{0, 21.5f, 0}, 1.7f, 12.f);
  }
  // the entrance on the Voorburgwal: two towers, three arches between them and a glass canopy
  float W;
  MB m = lmFront({-687.124f, -30.202f}, {-683.752f, 5.963f}, in, .05f, W);
  const float mid = W * .5f;
  if (!lmIn(lmWorld(m, mid), x0, x1, z0, z1)) return;
  const float ta = mid - 6.2f, tb = mid + 6.2f;
  m.st = wallF;
  m.bbox({ta, 0, -1.f}, {tb, 20.5f, .4f}, 4);
  lmGable(m, mid - 3.8f, mid + 3.8f, 20.5f, 26.f, -1.f, .4f, 4, wallF, stoneF);
  for (float y = 2.1f; y < 20; y += 1.05f) gfRect(m, ta, y, tb, y + .3f, .415f);
  m.bbox({ta, 6.9f, .4f}, {tb, 7.3f, .65f}, 16);
  for (float s : {-2.7f, 0.f, 2.7f}) {
    lmArch(m, mid + s, 0, 1.05f, 4.4f, .44f, S(0x17120e, M_PLAIN, .9f), stoneF, .28f, fine);
    lmArch(m, mid + s, 8.4f, .85f, 13.6f, .44f, glass, stoneF, .24f, fine, st.frame, 2, 4);
    gfRect(m, mid + s - 1.2f, 16.f, mid + s + 1.2f, 16.35f, .5f);
  }
  m.st = S(0x222b33, M_PLAIN, .15f);
  m.cyl({mid, 21.9f, .4f}, {mid, 21.9f, .5f}, .9f, .9f, 16, true);
  for (float cx : {ta, tb}) {
    m.st = wallF;
    m.bbox({cx - 1.6f, 0, -2.6f}, {cx + 1.6f, 27.f, .7f}, 4);
    m.st = stoneF;
    m.bbox({cx - 1.7f, 0, -2.7f}, {cx + 1.7f, 1.3f, .85f}, 4);
    for (float y = 2.1f; y < 27; y += fine ? 1.55f : 5.2f) m.bbox({cx - 1.63f, y, -2.63f}, {cx + 1.63f, y + .3f, .73f}, 4 | 8);
    for (float y : {4.f, 9.f, 14.f, 19.f, 23.f}) {
      m.st = S(0x222b33, M_PLAIN, .15f);
      gfRect(m, cx - .3f, y, cx + .3f, y + 2.1f, .75f);
    }
    crown(m, {cx, 27.f, -.95f}, 1.45f, 15.f);
  }
  m.st = S(0x23282a, M_METAL, .5f, 0, .5f);  // the canopy on its rods
  m.bbox({mid - 5.f, 4.9f, .4f}, {mid + 5.f, 5.05f, 3.6f});
  m.bbox({mid - 5.f, 4.7f, 3.5f}, {mid + 5.f, 5.2f, 3.65f});
  for (float s : {-4.6f, 4.6f}) m.cyl({mid + s, 5.05f, 3.4f}, {mid + s, 8.f, .45f}, .05f, .05f, 5, false);
  m.st = S(0xefe9dc, M_CLOTH, .8f);  // the two long banners
  for (float s : {-1.f, 1.f}) m.bbox({mid + s * 8.6f - .5f, 7.5f, .8f}, {mid + s * 8.6f + .5f, 15.f, .85f});
}

// ---- Madame Tussauds and Peek & Cloppenburg (Dam 20) ----
// The 1917 department store: grey sandstone, windows in tall groups between piers, a middle part that steps forward under a
// flat gable with a round window, a steep green-grey hipped roof with two copper turrets and the shop's name along the ridge.
void lmTussauds(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  const GtamsLmBox o = gtamsLmBoxOf(b);
  const float H = 23.5f, HT = 32.f, D = 8.f;
  const unsigned wall = 0xa39b8a, stone = 0xb4ab98;
  const Finish wallF = S(wall, M_STONE, .9f, 0, .2f), stoneF = S(stone, M_STONE, .85f, 0, .3f), roofF = S(0x5d675f, M_ROOF, .6f, 0, .25f), copper = S(0x5f9480, M_ROOF, .45f, 0, .3f);
  GtamsFacadeStyle st;
  st.wallMat = M_STONE, st.wall = wall, st.stone = stone, st.frame = 0x3a3f3c;
  // one bay of the front: a shop window, then five floors of a paired window between two piers
  auto bay = [&](MB &m, float xa, float xb, int k, float top) {
    const float cx = (xa + xb) * .5f, w = xb - xa;
    if (w < 2.2f) return;
    m.st = S(0xffffff, M_SHOPWIN, .1f);
    const float h = std::min(1.7f, w * .4f);
    m.quadUV({cx - h, .6f, .03f}, {cx + h, .6f, .03f}, {cx + h, 4.f, .03f}, {cx - h, 4.f, .03f}, {k * 4.f, 0, k * 4.f + h * 2, 2.7f});
    m.st = S(0x2c2f2e, M_METAL, .5f, 0, .5f);
    m.bbox({cx - h - .1f, 4.f, 0}, {cx + h + .1f, 4.3f, .35f}, 16);
    const float ww = std::min(1.35f, w * .36f);
    for (float y = 5.6f; y + 2.4f < top; y += 3.55f)
      for (float s : {-1.f, 1.f}) gfWindow(m, cx + s * (ww * .5f + .07f) - ww * .5f, y, ww, 2.35f, st, fine, k, b.seed + (unsigned)y, false, false);
    m.st = stoneF;
    for (float x : {xa, xb - .28f}) m.bbox({x, 4.6f, 0}, {x + .28f, top + .2f, .2f}, 16 | 4);
  };
  const vec2 A{-560.889f, 7.354f}, B{-518.009f, 10.395f}, in{b.cx, b.cz};
  float W;
  MB f = lmFront(A, B, in, .65f, W);
  const vec2 fo = norm(lmWorld(f, 0, 1) - lmWorld(f, 0, 0));
  lmBays(b, 4.2f, x0, x1, z0, z1, [&](MB &m, float xa, float xb, float L, vec2 n, int k, int) {
    m.st = wallF;
    m.quad({xa, 0, 0}, {xb, 0, 0}, {xb, H, 0}, {xa, H, 0});
    if (dot(lmWorld(m, (xa + xb) * .5f) - A, fo) > -1.6f && dot(n, fo) > -.2f) return;  // behind the front below
    m.st = stoneF;
    m.bbox({xa, 0, 0}, {xb, .6f, .14f}, 1 | 2 | 16 | 4);
    m.bbox({xa, 4.6f, 0}, {xb, 4.95f, .25f}, 1 | 2 | 16);
    gfCornice(m, xa, xb, H, .7f, st, fine, fine);
    if (L > 3) bay(m, xa, xb, k, H - 1);
  });
  {
    MB m = mb();
    m.st = roofF;
    lmFootCap(m, b, H, x0, x1, z0, z1);
    lmRoof(m, b, o, H, HT, D, x0, x1, z0, z1, fine);
  }
  if (fine && lmIn({b.cx, b.cz}, x0, x1, z0, z1)) gtamsCollision(b.p, b.tri, b.tn, 0, H);
  if (!lmIn(lmWorld(f, W * .5f), x0, x1, z0, z1)) return;
  MB &m = f;
  const float c = W * .5f, g = 6.3f, G = 26.f;  // the middle part: half its width, its height
  m.st = wallF;
  m.bbox({0, 0, -2.f}, {W, H, 0}, 4);
  m.st = stoneF;
  m.bbox({0, 0, 0}, {W, .6f, .14f}, 16 | 4);
  m.bbox({0, 4.6f, 0}, {W, 4.95f, .3f}, 16);
  gfCornice(m, 0, c - g, H, .8f, st, fine, fine);
  gfCornice(m, c + g, W, H, .8f, st, fine, fine);
  for (int s = 0; s < 2; s++)
    for (int i = 0; i < 4; i++) {
      const float w = (c - g) / 4, xa = s ? c + g + w * i : w * i;
      bay(m, xa, xa + w, s * 7 + i, H - 1);
    }
  // the middle part stands .7 m forward
  MB q = m;
  q.X = q.X * mTrans({0, 0, .7f});
  q.st = wallF;
  q.bbox({c - g, 0, -1.6f}, {c + g, G, 0}, 4);
  lmGable(q, c - g, c + g, G, G + 3.3f, -1.6f, 0, 0, wallF, stoneF);
  q.st = stoneF;
  q.bbox({c - g - .1f, 0, 0}, {c + g + .1f, .6f, .14f}, 16 | 4);
  q.bbox({c - g - .1f, 4.6f, 0}, {c + g + .1f, 4.95f, .3f}, 16);
  q.bbox({c - g - .1f, G - .2f, 0}, {c + g + .1f, G + .2f, .4f}, 16);
  for (int i = -1; i <= 1; i++) bay(q, c + i * 4.1f - 2.05f, c + i * 4.1f + 2.05f, 5 + i, 18.6f);
  q.cyl({c, 23.6f, 0}, {c, 23.6f, .18f}, 1.75f, 1.75f, 24, true);
  q.st = S(0x222b33, M_PLAIN, .15f);
  q.cyl({c, 23.6f, .18f}, {c, 23.6f, .21f}, 1.4f, 1.4f, 24, true);
  decal(q, {c - 5.4f, 19.5f, .1f}, {10.8f, 0, 0}, {0, 1.35f, 0}, tTussauds, .25f);
  q.st = roofF;  // the gable's own little roof back into the big one
  q.quad({c - g, G, -1.6f}, {c - g, G, -9.f}, {c, G + 3.3f, -9.f}, {c, G + 3.3f, -1.6f});
  q.quad({c + g, G, -9.f}, {c + g, G, -1.6f}, {c, G + 3.3f, -1.6f}, {c, G + 3.3f, -9.f});
  // red banners at the piers
  for (float x : {c - 9.5f, c + 9.5f, c + 16.f}) {
    m.st = S(0xc8402a, M_CLOTH, .8f);
    m.bbox({x - .45f, 4.9f, .5f}, {x + .45f, 9.4f, .55f});
    m.st = S(0x2c2f2e, M_METAL, .5f, 0, .5f);
    m.cyl({x - .5f, 9.4f, .52f}, {x + .5f, 9.4f, .52f}, .04f, .04f, 5);
  }
  // dormers, the copper turrets at the ends of the ridge and the name standing on it
  for (int i = 0; i < 6; i++) {
    const float x = i < 3 ? 4.f + i * 3.6f : W - 4.f - (i - 3) * 3.6f;
    m.st = roofF;
    m.bbox({x - .8f, H + 1.6f, -5.5f}, {x + .8f, H + 3.7f, -2.4f}, 4 | 16);
    gfWindow(m, x - .55f, H + 1.9f, 1.1f, 1.4f, st, false, i, b.seed);
  }
  for (float x : {9.f, W - 9.f}) {
    const vec3 p{x, HT, -10.f};
    m.st = copper;
    m.cyl(p + vec3{0, -.5f, 0}, p + vec3{0, 2.f, 0}, 1.1f, 1.1f, 8, true);
    m.ball(p + vec3{0, 2.f, 0}, {1.35f, 1.3f, 1.35f}, 8, 6);
    m.cyl(p + vec3{0, 3.2f, 0}, p + vec3{0, 5.f, 0}, .1f, .03f, 5, false);
  }
  decal(m, {c - 9.f, HT + .5f, -8.8f}, {18.f, 0, 0}, {0, 1.9f, 0}, tPeek, .3f);
  decal(m, {c + 9.f, HT + .5f, -8.85f}, {-18.f, 0, 0}, {0, 1.9f, 0}, tPeek, .3f);
  m.st = S(0x2c2f2e, M_METAL, .5f, 0, .5f);
  m.bbox({c - 9.f, HT + .4f, -8.86f}, {c + 9.f, HT + .5f, -8.79f});
  for (int i = 0; i <= 6; i++) m.cyl({c - 9.f + i * 3.f, HT - .6f, -8.83f}, {c - 9.f + i * 3.f, HT + 2.2f, -8.83f}, .04f, .04f, 5, false);
}

// ---- Rijksmuseum (P.J.H. Cuypers, 1885) ----
// Two halves either side of the passage. Wings: grey stone base, red brick with cream bands, two floors of paired windows,
// ornate dormers on a slate roof, hipped pavilions at the corners. The street front of the passage (two square towers with
// steep spires, the arches, the great window under a gable) and the hall over the passage come with the east half.
void lmRijks(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  const GtamsLmBox o = gtamsLmBoxOf(b);
  const float H = 17.f, HT = 25.f, D = 8.f;
  const unsigned brick = 0x8d3f2e, stone = 0xdccfac, grey = 0x9b9a94, slate = 0x4b515a;
  const Finish wallF = S(brick, M_BRICK, .9f, 0, .2f), stoneF = S(stone, M_STONE, .85f, 0, .3f), greyF = S(grey, M_STONE, .85f, 0, .3f), slateF = S(slate, M_ROOF, .6f, 0, .25f),
               glass = S(0xffffff, M_WINDOW, .1f), dark = S(0x15120f, M_PLAIN, .9f), iron = S(0x23282a, M_METAL, .5f, 0, .5f);
  GtamsFacadeStyle st;
  st.wallMat = M_BRICK, st.wall = brick, st.stone = stone, st.frame = 0xd9cfb8;
  // The passage's frame: x 0 at the east tower's outer corner, running west; z out over the street.
  const vec2 EA{-986.9f, 1399.9f}, WB{-1019.4f, 1373.1f}, mid{-1026.f, 1420.f};
  float W;
  MB f = lmFront(EA, WB, mid, .12f, W);
  const vec2 fo = norm(lmWorld(f, 0, 1) - lmWorld(f, 0, 0)), fr = norm(lmWorld(f, 1) - lmWorld(f, 0)), org = lmWorld(f, 0);
  const float T = 11.3f, PA = 11.2f, PB = W - 11.2f, DEEP = 70.f;  // tower width; the passage from PA to PB; how deep it runs

  lmBays(b, 4.6f, x0, x1, z0, z1, [&](MB &m, float xa, float xb, float L, vec2 n, int k, int) {
    const float cx = (xa + xb) * .5f, w = xb - xa;
    const vec2 q = lmWorld(m, cx) - org;
    const float px = dot(q, fr), pz = dot(q, fo);
    const bool pass = px > PA - 1.5f && px < PB + 1.5f && pz < 1 && pz > -DEEP - 1 && fabsf(dot(n, fr)) > .7f;  // a wall of the passage
    m.st = wallF;
    m.quad({xa, 0, 0}, {xb, 0, 0}, {xb, H, 0}, {xa, H, 0});
    if (pz > -1.5f && px > -.5f && px < W + .5f) return;  // behind the towers
    m.st = greyF;
    m.bbox({xa, 0, 0}, {xb, 2.f, .18f}, 1 | 2 | 16 | 4);
    m.st = stoneF;
    for (float y : {3.2f, 4.6f, 6.f, 9.4f, 11.f, 12.6f, 14.2f}) {
      if (pass && y > 7) break;
      gfRect(m, xa, y, xb, y + .28f, .015f);
    }
    if (pass) {  // blind arches along the walk
      if (w > 2.5f) lmArch(m, cx, 2.f, std::min(1.4f, w * .33f), 4.6f, .04f, glass, stoneF, .25f, fine, 0x2e3330, 2, 3);
      return;
    }
    m.bbox({xa, 7.6f, 0}, {xb, 8.f, .2f}, 1 | 2 | 16);
    gfCornice(m, xa, xb, H, .6f, st, fine, fine);
    if (w < 3.f) return;
    for (float s : {-.78f, .78f}) {
      gfWindow(m, cx + s - .6f, 3.1f, 1.2f, 3.1f, st, fine, k, b.seed + 3);
      gfWindow(m, cx + s - .6f, 9.6f, 1.2f, 3.4f, st, fine, k, b.seed + 7);
    }
    m.st = stoneF;
    if (fine) {  // the pointed relief over the big windows
      m.bbox({cx - 1.6f, 13.2f, 0}, {cx + 1.6f, 13.5f, .16f}, 16);
      gfTri(m, {cx - 1.2f, 13.5f}, {cx + 1.2f, 13.5f}, {cx, 14.7f}, .05f);
    }
    if (L > 9 && k % 2 == 0) {  // a dormer of stone and brick
      lmGable(m, cx - 1.25f, cx + 1.25f, H, H + 4.f, -2.6f, -.4f, 3, wallF, stoneF);
      MB d = m;
      d.X = d.X * mTrans({0, 0, -.4f});
      gfWindow(d, cx - .5f, H + .5f, 1.f, 1.5f, st, false, k, b.seed + 9);
    }
  });
  {
    MB m = mb();
    m.st = slateF;
    lmFootCap(m, b, H, x0, x1, z0, z1);
    lmRoof(m, b, o, H, HT, D, x0, x1, z0, z1, fine);
  }
  if (fine && lmIn({b.cx, b.cz}, x0, x1, z0, z1)) gtamsCollision(b.p, b.tri, b.tn, 0, H);
  // the corner pavilions: a steep hipped roof with an iron crest
  static const vec2 pav[3] = {{-966.4f, 1433.6f}, {-1056.6f, 1359.f}, {-998.f, 1473.2f}};
  for (const vec2 &p : pav) {
    if (!lmIn(p, x0, x1, z0, z1) || !gtamsPointIn(p.x, p.y, b.p, b.n)) continue;
    MB m = facade({p.x, 0, p.y}, {fr.x, 0, fr.y}, {fo.x, 0, fo.y});
    m.st = slateF;
    lmHip(m, {0, H + .1f, 0}, {8.2f, 7.8f}, {3.2f, 2.8f}, H + 13.f);
    m.st = iron;
    for (float s : {-1.f, 1.f}) {
      m.bbox({-3.2f, H + 13.f, s * 2.8f - .04f}, {3.2f, H + 13.7f, s * 2.8f + .04f}, 4);
      m.cyl({s * 3.2f, H + 13.f, 0}, {s * 3.2f, H + 15.f, 0}, .08f, .03f, 5, false);
    }
  }
  if (b.cx < -1040.f) return;  // the west half: everything on the passage comes with the east one
  MB &m = f;
  const float c = W * .5f;
  // ---- the hall over the passage, in slices so that every tile draws its own ----
  const float U = 7.6f, HH = 20.f, HR = 27.f;  // its underside, eaves and ridge
  const int NS = 10;
  for (int i = 0; i < NS; i++) {
    const float zb = -DEEP * (i + 1) / NS, zf = i ? -DEEP * i / NS : -.8f;
    if (!lmIn(lmWorld(m, c, (zb + zf) * .5f), x0, x1, z0, z1)) continue;
    m.st = wallF;
    for (int s = 0; s < 2; s++) {
      const float x = s ? PB + .4f : PA - .4f;
      if (s) m.quad({x, H - .5f, zf}, {x, H - .5f, zb}, {x, HH, zb}, {x, HH, zf});
      else m.quad({x, H - .5f, zb}, {x, H - .5f, zf}, {x, HH, zf}, {x, HH, zb});
    }
    m.st = slateF;
    m.quad({PA - .8f, HH - .2f, zb}, {PA - .8f, HH - .2f, zf}, {c, HR, zf}, {c, HR, zb});
    m.quad({PB + .8f, HH - .2f, zf}, {PB + .8f, HH - .2f, zb}, {c, HR, zb}, {c, HR, zf});
    m.st = S(0xcdbf9c, M_STONE, .9f, 0, .2f);  // the ceiling, with a rib at every slice
    m.quad({PA - .5f, U, zb}, {PB + .5f, U, zb}, {PB + .5f, U, zf}, {PA - .5f, U, zf});
    m.st = wallF;
    m.bbox({PA - .4f, U - .6f, zb}, {PB + .4f, U, zb + .7f}, 8);
    m.st = S(0xffe2ac, M_GLOW, .5f, .5f, .3f);  // lamps
    for (float x : {PA + 2.4f, c, PB - 2.4f}) m.ball({x, U - .9f, (zb + zf) * .5f}, {.22f, .22f, .22f}, 8, 6);
  }
  // the two rows of piers along the bicycle road, with the glass walls of the museum's hall between them
  for (int r = 0; r < 2; r++) {
    const float x = r ? 25.7f : 16.3f;
    for (int i = 0; i < 17; i++) {
      const float z = -1.6f - i * 4.f;
      if (!lmIn(lmWorld(m, x, z), x0, x1, z0, z1)) continue;
      m.st = greyF;
      m.bbox({x - .75f, 0, z - .45f}, {x + .75f, 1.1f, z + .45f}, 4);
      m.st = wallF;
      m.bbox({x - .6f, 1.1f, z - .35f}, {x + .6f, U, z + .35f}, 4 | 8);
      m.st = stoneF;
      m.bbox({x - .72f, 5.2f, z - .45f}, {x + .72f, 5.6f, z + .45f});
      {
        const float zz = i == 16 ? z - .45f : z - 3.65f;
        if (fine) solidPoly({lmWorld(m, x - .6f, z + .45f), lmWorld(m, x + .6f, z + .45f), lmWorld(m, x + .6f, zz), lmWorld(m, x - .6f, zz)}, 0, U, SF_BRICK);
      }
      if (i == 16) continue;
      m.st = glass;
      for (float s : {-.3f, .3f}) {
        const float u = (i * 3 + r) * 3.1f + .35f, za = z - .35f, zz = z - 3.65f;
        if (s > 0) m.quadUV({x + s, .5f, za}, {x + s, .5f, zz}, {x + s, 5.2f, zz}, {x + s, 5.2f, za}, {u, .9f, u + 2.4f, 2.7f});
        else m.quadUV({x + s, .5f, zz}, {x + s, .5f, za}, {x + s, 5.2f, za}, {x + s, 5.2f, zz}, {u, .9f, u + 2.4f, 2.7f});
      }
      m.st = iron;
      m.bbox({x - .33f, 0, z - 3.65f}, {x + .33f, .5f, z - .35f}, 4);
      m.bbox({x - .33f, 5.2f, z - 3.65f}, {x + .33f, 5.5f, z - .35f});
      m.bbox({x - .34f, .5f, z - 2.04f}, {x + .34f, 5.2f, z - 1.96f}, 4 | 8);
      m.st = wallF;
      m.bbox({x - .33f, 5.5f, z - 3.65f}, {x + .33f, U, z - .35f}, 4 | 8);
    }
  }
  // ---- the front between the towers: four arches, a relief, the great window, a gable ---- (also at the museum square end)
  auto middle = [&](MB &q, float a, float z, float hw, bool street) {
    const float cc = (a + z) * .5f, w = z - a, GT = 21.f;
    const float px[5] = {a, cc - 4.7f, cc, cc + 4.7f, z};
    const float pw[5] = {.35f, .75f, .4f, .75f, .35f};
    for (int i = 0; i < 5; i++) {
      q.st = greyF;
      q.bbox({px[i] - pw[i], 0, -.9f}, {px[i] + pw[i], 3.4f, .1f}, 4);
      if (fine && i == 2) {  // the pier in the middle of the road has to stop a car
        const vec2 pp[4] = {lmWorld(q, cc - .4f, .1f), lmWorld(q, cc + .4f, .1f), lmWorld(q, cc + .4f, -.9f), lmWorld(q, cc - .4f, -.9f)};
        solidPoly({pp[0], pp[1], pp[2], pp[3]}, 0, 6.f, SF_BRICK);
      }
    }
    for (int i = 0; i < 4; i++) {  // the wall above each arch, cut to its curve
      const float xa = px[i] + pw[i], xb = px[i + 1] - pw[i + 1], ax = (xa + xb) * .5f, r = (xb - xa) * .5f;
      const int N = 10;
      for (int j = 0; j < N; j++) {
        const float a0 = PI * j / N, a1 = PI * (j + 1) / N;
        const vec2 p0{ax + cosf(a0) * r, 3.4f + sinf(a0) * r}, p1{ax + cosf(a1) * r, 3.4f + sinf(a1) * r};
        q.st = wallF;
        for (bool back : {false, true}) {
          gfTri(q, p0, p1, {p1.x, U}, back ? -.9f : 0, back);
          gfTri(q, p0, {p1.x, U}, {p0.x, U}, back ? -.9f : 0, back);
        }
        q.st = stoneF;
        gfBand(q, {ax + cosf(a0) * (r + .3f), 3.4f + sinf(a0) * (r + .3f)}, {ax + cosf(a1) * (r + .3f), 3.4f + sinf(a1) * (r + .3f)}, .3f, {ax, 3.4f}, 0, .1f);
        q.quad({p0.x, p0.y, 0}, {p0.x, p0.y, -.9f}, {p1.x, p1.y, -.9f}, {p1.x, p1.y, 0});  // the arch's own underside
      }
      q.st = wallF;
      for (bool back : {false, true}) {
        gfRect(q, i ? px[i] : px[i] - pw[i], 3.4f, xa, U, back ? -.9f : 0, back);
        gfRect(q, xb, 3.4f, i < 3 ? px[i + 1] : px[i + 1] + pw[i + 1], U, back ? -.9f : 0, back);
      }
    }
    q.st = wallF;
    q.bbox({a - .2f, U, -.9f}, {z + .2f, GT, 0});
    q.st = stoneF;
    q.bbox({a, 7.6f, 0}, {z, 7.9f, .3f}, 16);
    q.bbox({a, 7.9f, 0}, {z, 9.3f, .08f}, 16);  // the relief
    q.bbox({a, 9.3f, 0}, {z, 9.6f, .3f}, 16);
    if (fine) {
      q.st = S(0xb9a981, M_STONE, .9f);
      for (int i = 0; i < 26; i++) {
        const float x = a + .5f + (w - 1.f) * i / 26, h = .85f + .1f * ((i * 7) % 3);
        q.bbox({x, 8.f, .08f}, {x + .32f, 8.f + h, .17f}, 16 | 4);
      }
    }
    lmArch(q, cc, 10.2f, 2.9f, 15.4f, .04f, S(0x26313b, M_PLAIN, .15f), stoneF, .45f, fine, 0xd9cfb8, 6, 5);
    for (float s : {-1.f, 1.f}) {
      gfWindow(q, cc + s * 5.7f - .6f, 10.6f, 1.2f, 3.2f, st, fine, 3, b.seed);
      gfWindow(q, cc + s * 7.7f - .6f, 10.6f, 1.2f, 3.2f, st, fine, 4, b.seed);
      q.st = stoneF;
      for (float x : {3.75f, 4.75f}) q.cyl({cc + s * (x + .1f), 9.6f, .15f}, {cc + s * (x + .1f), GT - .4f, .15f}, .22f, .22f, 8, false);
    }
    q.st = stoneF;
    for (float y : {14.6f, 16.2f, 17.8f, 19.4f})
      for (float s : {-1.f, 1.f}) gfRect(q, cc + std::min(s * 5.1f, s * hw), y, cc + std::max(s * 5.1f, s * hw), y + .28f, .015f);
    gfCornice(q, a, z, GT, .5f, st, fine, fine);
    lmGable(q, cc - 4.4f, cc + 4.4f, GT, GT + 7.f, -.9f, .05f, 5, wallF, stoneF);
    for (float s : {-1.6f, 0.f, 1.6f}) lmArch(q, cc + s, GT + .7f, .5f, GT + 2.5f - fabsf(s) * .4f, .08f, glass, stoneF, .16f, fine);
    q.st = S(0xb9a981, M_STONE, .9f);  // the winged figure on top
    const vec3 tp{cc, GT + 7.1f, -.4f};
    q.cyl(tp, tp + vec3{0, 1.6f, 0}, .32f, .16f, 8);
    q.ball(tp + vec3{0, 1.8f, 0}, {.17f, .2f, .17f}, 8, 6);
    for (float s : {-1.f, 1.f}) q.bbox({cc + s * .45f - .3f, tp.y + 1.f, -.6f}, {cc + s * .45f + .3f, tp.y + 1.9f, -.5f});
    for (float s : {-1.f, 1.f}) {  // two small turrets where the gable meets the towers
      if (street) break;
      q.st = wallF;
      q.bbox({cc + s * (hw - .7f) - 1.3f, U, -2.6f}, {cc + s * (hw - .7f) + 1.3f, 26.f, .25f});
      q.st = slateF;
      lmPyramid(q, {cc + s * (hw - .7f), 26.f, -1.2f}, 1.7f, 34.f);
    }
  };
  if (lmIn(lmWorld(m, c), x0, x1, z0, z1)) {
    MB q = m;
    q.X = q.X * mTrans({0, 0, -.35f});
    middle(q, PA, PB, c - PA, true);
    for (int t = 0; t < 2; t++) {  // ---- the towers ----
      const float a = t ? W - T : 0, cx = a + T * .5f, TT = 32.f, zb = -T;
      m.st = wallF;
      m.bbox({a, 0, zb}, {a + T, TT, 0}, 4);
      m.st = greyF;
      m.bbox({a - .1f, 0, zb}, {a + T + .1f, 2.f, .18f}, 4 | 16);
      m.st = stoneF;
      for (float y = 3.2f; y < TT - 1; y += 1.6f) {
        gfRect(m, a, y, a + T, y + .28f, .015f);
        if (y > H) m.bbox({a - .02f, y, zb - .02f}, {a + T + .02f, y + .28f, -.05f}, 32 | 4 | 8);
      }
      for (float y : {8.f, 21.6f, 26.6f, TT - .3f}) m.bbox({a - .2f, y, zb - .2f}, {a + T + .2f, y + .45f, .25f});
      for (float s : {-1.f, 1.f}) m.bbox({cx + s * (T * .5f - .5f) - .5f, 2.f, 0}, {cx + s * (T * .5f - .5f) + .5f, TT, .16f}, 16 | 4);  // corner piers
      // the entrance door with its canopy, a window over it
      m.st = dark;
      gfRect(m, cx - 1.2f, 0, cx + 1.2f, 3.2f, .2f);
      gfWindow(m, cx - 1.1f, 5.f, 2.2f, 2.2f, st, fine, t, b.seed);
      m.st = S(0x3e5a4c, M_METAL, .5f, 0, .4f);
      m.bbox({cx - 4.f, 3.7f, .1f}, {cx + 4.f, 3.95f, 2.6f});
      for (float s : {-3.6f, 3.6f}) m.cyl({cx + s, 0, 2.3f}, {cx + s, 3.7f, 2.3f}, .08f, .08f, 6, false);
      decal(m, {cx - 4.1f, 9.4f, .3f}, {8.2f, 0, 0}, {0, 11.7f, 0}, tRijks[t]);
      for (float s : {-2.5f, 0.f, 2.5f}) {
        gfWindow(m, cx + s - .6f, 22.8f, 1.2f, 3.f, st, fine, t, b.seed + 5);
        lmArch(m, cx + s, 28.f, .75f, 29.8f, .05f, S(0xb8894a, M_PLAIN, .8f), stoneF, .22f, fine);  // the tile pictures
      }
      // the steep roof: a skirt, the slope, a lantern and its spike; a clock dormer to the street
      const vec3 rc{cx, TT + .15f, -T * .5f};
      m.st = slateF;
      lmHip(m, rc, {T * .5f + .4f, T * .5f + .4f}, {3.6f, 3.6f}, TT + 6.f);
      lmHip(m, {cx, TT + 6.f, rc.z}, {3.6f, 3.6f}, {1.6f, 1.6f}, TT + 13.f);
      m.bbox({cx - 1.5f, TT + 13.f, rc.z - 1.5f}, {cx + 1.5f, TT + 15.f, rc.z + 1.5f}, 4);
      lmPyramid(m, {cx, TT + 15.f, rc.z}, 2.f, TT + 20.f);
      m.st = iron;
      m.cyl({cx, TT + 19.5f, rc.z}, {cx, TT + 22.f, rc.z}, .08f, .03f, 5, false);
      for (float sx : {-1.f, 1.f})
        for (float sz : {-1.f, 1.f}) {
          m.st = stoneF;
          const vec3 p{cx + sx * (T * .5f - .4f), TT, rc.z + sz * (T * .5f - .4f)};
          m.bbox(p - vec3{.5f, 0, .5f}, p + vec3{.5f, 2.f, .5f}, 4);
          m.st = slateF;
          lmPyramid(m, p + vec3{0, 2.f, 0}, .6f, TT + 5.f);
        }
      lmGable(m, cx - 1.7f, cx + 1.7f, TT + .1f, TT + 5.4f, -3.4f, -.6f, 4, wallF, stoneF);
      const vec3 dc{cx, TT + 2.3f, -.6f};
      m.st = S(t ? 0x26313b : 0x1c1c1e, M_PAINT, .5f);
      m.cyl(dc, dc + vec3{0, 0, .1f}, 1.05f, 1.05f, 20, true);
      if (!t) {
        m.st = S(0xe6c050, M_METAL, .3f, 0, .9f);
        for (int h = 0; h < 12 && fine; h++) m.box(dc + vec3{cosf(TAU * h / 12) * .85f, sinf(TAU * h / 12) * .85f, .12f}, {.05f, .05f, .02f}, 16);
        m.bbox(dc + vec3{-.04f, -.1f, .1f}, dc + vec3{.04f, .8f, .15f}, 16);
        m.bbox(dc + vec3{-.1f, -.05f, .1f}, dc + vec3{.55f, .05f, .15f}, 16);
      }
    }
  }
  float W2;
  MB back = lmFront(lmWorld(m, PA, -DEEP), lmWorld(m, PB, -DEEP), mid, 0, W2);
  if (lmIn(lmWorld(back, W2 * .5f), x0, x1, z0, z1)) middle(back, 0, W2, W2 * .5f, false);
}
