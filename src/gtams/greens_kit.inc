// ---- GTAMS G-01: green spaces over the live map ----
// Parks, gardens, grass, playgrounds and sports pitches baked from OSM by
// tools/bake_gtams_greens.py. Every green is a flat cap above the ground plane;
// collision is emitted only for the slide mound on the big playground, so the
// lawns stay walkable and no route is ever blocked. Trees, benches and racks are
// placed deterministically from the ring index, so rebuilds do not jitter.
// A big park is dressed per tile, not along its rim only: trees over the lawns, benches facing
// the paths and a kiosk now and then where paths meet. Every pick is keyed to its world cell, so
// neighbouring tiles agree and rebuilds never jitter. Paths and ways stay clear.
// A full-grown park tree (the big trees of the park in New York, on flat ground): spreading, or an elm.
void gtamsBigTree(vec2 at, float h, unsigned leaf, int seed, bool elm, bool fine) {
  Rng r(seed);
  MB m = mb();
  const float R0 = h * (elm ? .34f : .30f), rt = h * .027f;
  const vec3 b{at.x, .03f, at.y}, c = b + vec3{0, h * (elm ? .72f : .64f), 0}, e{R0, h * (elm ? .25f : .33f), R0};
  m.st = S(0x51443a, M_WOOD, .95f, 0, 1);
  if (!fine) {
    m.cyl(b, b + vec3{0, h * .5f, 0}, h * .03f, h * .02f, 3, false);
    m.crown(c, e, rgb(leaf), (float)seed);
    return;
  }
  const vec3 lean{r.r(-.05f, .05f) * h, 0, r.r(-.05f, .05f) * h}, t1 = b + vec3{0, h * .38f, 0} + lean;
  m.cyl(b - vec3{0, .3f, 0}, b + vec3{0, .5f, 0} + lean * .05f, rt * 1.7f, rt * 1.05f, 8, false);
  m.cyl(b + vec3{0, .5f, 0} + lean * .05f, t1, rt * 1.05f, rt * .8f, 8, false);
  const int limbs = elm ? 6 : 5;
  for (int i = 0; i < limbs; i++) {
    const float a = TAU * i / limbs + r.r(-.4f, .4f), q = r.r(.45f, .75f);
    const vec3 t2 = lerp(t1, c, r.r(.2f, .5f)) + vec3{cosf(a) * R0 * q * .6f, 0, sinf(a) * R0 * q * .6f},
               t3 = c + vec3{cosf(a) * R0 * q, e.y * r.r(.0f, .5f), sinf(a) * R0 * q};
    m.cyl(t1 - vec3{0, h * .04f * (i & 1), 0}, t2, rt * .5f, rt * .32f, 5, false);
    m.cyl(t2, t3, rt * .32f, rt * .1f, 4, false);
  }
  const vec3 lc = rgb(leaf);
  for (int i = 0; i < 126; i++) {
    const bool in = i >= 92;  // an inner, coarser layer closes the crown
    const vec3 d = r.dir(), cc = in ? c + vec3{0, e.y * .1f, 0} : c, hh = in ? e * .7f : e;
    const vec3 t = cc + d * hh * r.r(.72f, 1), nn = norm(d + r.dir() * .7f), u = norm(cross(nn, r.dir())), w = cross(nn, u), ln = norm(d * 1.3f + nn * .4f);
    const float sz = h * (in ? .075f : .066f) * r.r(.75f, 1.25f), q = r.r(.70f, 1.14f) * (.86f + .16f * d.y);
    m.st = S(vec3{lc.x * q, lc.y * q * r.r(.9f, 1.1f), lc.z * q}, M_LEAF, .8f);
    const vec2 o{(float)r.i(9), (float)r.i(9)};
    uint32_t a = 0;
    for (int k = 0; k < 5; k++) {
      const float x = cosf(TAU * k / 5) * 1.2f, y = sinf(TAU * k / 5) * 1.2f;
      const uint32_t v = m.vert(t + u * (sz * x) + w * (sz * y), ln, {o.x + .5f + x * .41f, o.y + .5f + y * .41f});
      if (!k) a = v;
    }
    for (uint32_t k = 1; k < 4; k++) m.tri(a, a + k, a + k + 1);
  }
  solid(SOL_CYL, b, {rt * 1.15f, 0, rt * 1.15f}, 0, -.5f, h * .5f, h * .5f, SF_WOOD);
}
// The Vondelpark's fence (GREENS_FENCE, baked with an opening at every way in): spear-headed iron bars on a
// bluestone base, and at the carriage gates stone piers with a ball on top.
void gtamsParkFence(float x0, float x1, float z0, float z1, bool fine) {
  const float H = 1.75f, B = .28f;
  for (int i = 0; i + 1 < GREENS_FENCE_N; i += 2) {
    const vec2 a0 = GREENS_FENCE[i], b0 = GREENS_FENCE[i + 1], d = b0 - a0;
    if (std::max(a0.x, b0.x) < x0 || std::min(a0.x, b0.x) > x1 || std::max(a0.y, b0.y) < z0 || std::min(a0.y, b0.y) > z1) continue;
    const float L0 = len(d);
    const int parts = std::max(1, (int)ceilf(L0 / 6));
    const vec2 t = d * (1.f / L0);
    for (int k = 0; k < parts; k++) {  // each stretch of up to 6 m belongs to the tile its middle is in
      const vec2 a = a0 + d * ((float)k / parts), b = a0 + d * ((k + 1.f) / parts), c = (a + b) * .5f;
      if (c.x < x0 || c.x >= x1 || c.y < z0 || c.y >= z1) continue;
      const float L = L0 / parts, yaw = atan2f(t.y, t.x);
      MB m = mb();
      m.X = mAt({c.x, 0, c.y}, 0);
      const vec3 u{t.x, 0, t.y}, s{-t.y, 0, t.x}, up{0, 1, 0}, A = u * (-L * .5f);
      m.st = S(0x6d7072, M_STONE, .85f, 0, .5f);
      for (float side : {-1.f, 1.f}) {
        const vec3 p = A + s * (side * .13f), q = p + u * L;
        side < 0 ? m.quad(p, q, q + up * B, p + up * B) : m.quad(q, p, p + up * B, q + up * B);
      }
      m.quad(A - s * .13f + up * B, A + u * L - s * .13f + up * B, A + u * L + s * .13f + up * B, A + s * .13f + up * B);
      m.quad(A + s * .13f + up * B, A + u * L + s * .13f + up * B, A + u * L - s * .13f + up * B, A - s * .13f + up * B);
      if (!fine) {
        m.st = S(0x1b2420, M_FENCE);
        m.quadUV(A + up * B, A + u * L + up * B, A + u * L + up * H, A + up * H, {0, 0, L, H - B});
        continue;
      }
      m.st = S(0x1b2420, M_METAL, .45f);
      for (float y : {B + .10f, H - .22f}) {
        const vec3 p = A + up * y;
        m.quad(p, p + u * L, p + u * L + up * .05f, p + up * .05f);
        m.quad(p + u * L, p, p + up * .05f, p + u * L + up * .05f);
      }
      const int n = std::max(1, (int)(L / .17f));
      for (int j = 0; j < n; j++) {
        const vec3 p = A + u * (L * (j + .5f) / n) + up * B, e = u * .011f, g = s * .011f, h = up * (H - B);
        m.quad(p - e, p + e, p + e * .2f + h, p - e * .2f + h);
        m.quad(p + e, p - e, p - e * .2f + h, p + e * .2f + h);
        m.quad(p - g, p + g, p + g * .2f + h, p - g * .2f + h);
        m.quad(p + g, p - g, p - g * .2f + h, p + g * .2f + h);
      }
      m.box(A + up * (H * .53f), {.035f, H * .53f, .035f});
      m.ball(A + up * (H * 1.08f), {.06f, .07f, .06f}, 6, 4);
      solid(SOL_BOX, {c.x, 0, c.y}, {L * .5f, 0, .10f}, yaw, -.1f, H, H, SF_METAL, true);
    }
  }
  for (int i = 0; i < GREENS_PIER_N; i++) {
    const vec2 c = GREENS_PIER[i];
    if (c.x < x0 || c.x >= x1 || c.y < z0 || c.y >= z1) continue;
    MB m = mb();
    m.X = mAt({c.x, 0, c.y}, 0);
    m.st = S(0xb9b0a0, M_STONE, .8f, 0, .7f);
    m.box({0, .25f, 0}, {.42f, .25f, .42f});
    m.box({0, 1.35f, 0}, {.32f, 1.1f, .32f});
    m.box({0, 2.52f, 0}, {.42f, .08f, .42f});
    m.ball({0, 2.88f, 0}, {.27f, .28f, .27f}, 10, 7);
    if (fine) solid(SOL_BOX, {c.x, 0, c.y}, {.4f, 0, .4f}, 0, -.1f, 2.6f, 2.6f, SF_BRICK);
  }
}
void gtamsParkScatter(const GtamsMass &g, float x0, float x1, float z0, float z1, bool fine) {
  struct Seg {
    vec2 a, b;
    float r;
  };
  std::vector<Seg> segs;  // every way reaching into this tile (park paths included)
  for (const GtamsUnit &u : GTAMS_UNITS)
    for (int i = 0; i < u.wayN; i++) {
      const GtamsWay &w = u.ways[i];
      const GtamsBBox &wb = gi.way[gi.wOff[u.slot] + i];  // box first: a way whose box misses the tile (8 m reach) has no segment here
      if (wb.x1 < x0 - 8 || wb.x0 > x1 + 8 || wb.z1 < z0 - 8 || wb.z0 > z1 + 8) continue;
      for (int k = 0; k + 1 < w.n; k++) {
        const vec2 a = w.p[k], b = w.p[k + 1];
        if (std::max(a.x, b.x) < x0 - 8 || std::min(a.x, b.x) > x1 + 8 || std::max(a.y, b.y) < z0 - 8 || std::min(a.y, b.y) > z1 + 8) continue;
        const vec2 d = b - a;
        const float L = len(d);
        const vec2 nn = L > 1e-3f ? vec2{-d.y / L, d.x / L} : vec2{0, 0};
        segs.push_back({a + nn * w.offset, b + nn * w.offset, w.width * .5f});
      }
    }
  auto pathGap = [&](vec2 q, vec2 *dir) {  // distance past the nearest path's edge (negative: on it)
    float best = 1e9f;
    for (const Seg &sg : segs) {
      float t = 0, d = gtamsSegDist(q.x, q.y, sg.a, sg.b, t) - sg.r;
      if (d < best) {
        best = d;
        if (dir) *dir = sg.b - sg.a;
      }
    }
    return best;
  };
  auto hash = [](int a, int b, int salt) {
    uint32_t h = (uint32_t)a * 73856093u ^ (uint32_t)b * 19349663u ^ (uint32_t)salt * 83492791u;
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    return (h ^ (h >> 15)) & 0xffffu;
  };
  auto clear = [&](vec2 q) { return gtamsPointIn(q.x, q.y, g.p, g.n) && !gtamsInWater(q.x, q.y) && !gtamsOnBridge(q.x, q.y) && !gtamsInsideMass(q.x, q.y); };
  // trees: one chance per 11 m cell, jittered inside it, kept 2.5 m off any path
  const bool wood = g.stage == 5, grave = g.stage == 6;
  const float C = wood ? 7.f : 11.f;
  for (int cj = (int)floorf(z0 / C); cj * C < z1; cj++)
    for (int ci = (int)floorf(x0 / C); ci * C < x1; ci++) {
      const uint32_t h = hash(ci, cj, 1);
      if ((int)(h % 100) >= (wood ? 78 : grave ? 42 : 62)) continue;
      const vec2 q{(ci + .15f + .7f * ((h >> 7) & 63) / 63.f) * C, (cj + .15f + .7f * ((h >> 1) & 63) / 63.f) * C};
      const bool big = (h >> 9) % 5 < 2;  // two in five are full-grown, among the small ones
      if (!big && !fine) continue;
      if (q.x < x0 || q.x >= x1 || q.y < z0 || q.y >= z1 || !clear(q) || pathGap(q, nullptr) < 2.5f) continue;
      if (big) {
        static const unsigned LEAF[4] = {0x4f6a2a, 0x5d7430, 0x44602c, 0x6f7a30};
        gtamsBigTree(q, 10.5f + (h & 31) * .2f, LEAF[(h >> 3) & 3], (int)h * 7 + ci, (h >> 2) & 1, fine);
        continue;
      }
      prop(PR_TREE_A + (int)(h % 3), {q.x, .04f, q.y}, (float)(h % 6));
    }
  if (wood) {  // undergrowth
    MB m = mb();
    const float U = fine ? 3.6f : 7.2f;
    for (int cj = (int)floorf(z0 / U); cj * U < z1; cj++)
      for (int ci = (int)floorf(x0 / U); ci * U < x1; ci++) {
        const uint32_t h = hash(ci, cj, 3);
        const vec2 q{(ci + .2f + .6f * ((h >> 7) & 63) / 63.f) * U, (cj + .2f + .6f * ((h >> 1) & 63) / 63.f) * U};
        if (h % 100 >= 58 || q.x < x0 || q.x >= x1 || q.y < z0 || q.y >= z1 || !clear(q) || pathGap(q, nullptr) < 1.1f) continue;
        static const unsigned LEAF[4] = {0x46592a, 0x55652c, 0x3d5228, 0x7a6a30};
        const float r = .75f + (h & 15) * .05f;
        m.crown({q.x, r * .62f, q.y}, {r, r * .75f, r}, rgb(LEAF[(h >> 11) & 3]), (float)(h & 7));
      }
  }
  if (!fine || wood) return;
  if (grave) {  // rows of headstones, each before its bed, with the paths kept free
    MB m = mb();
    static const unsigned STONE[5] = {0x4a4a4c, 0x8b8985, 0xc9c5ba, 0x6d6660, 0x35373a};
    const vec2 u{.965f, .262f}, v{-.262f, .965f};  // (Vredenhof lies along the canal)
    for (int j = (int)floorf(std::min(z0 * v.y + x0 * v.x, z0 * v.y + x1 * v.x) / 3.1f); j * 3.1f < std::max(z1 * v.y + x0 * v.x, z1 * v.y + x1 * v.x); j++)
      for (int i = (int)floorf((x0 * u.x + z0 * u.y) / 1.7f); i * 1.7f < x1 * u.x + z1 * u.y; i++) {
        const uint32_t h = hash(i, j, 4);
        const vec2 q = u * (i * 1.7f) + v * (j * 3.1f);
        if (h % 100 >= 74 || q.x < x0 || q.x >= x1 || q.y < z0 || q.y >= z1 || !clear(q) || pathGap(q, nullptr) < 1.3f) continue;
        MB t = mb();
        t.X = mAt({q.x, .035f, q.y}, atan2f(u.y, u.x));
        const float w = .3f + ((h >> 8) & 3) * .05f, y = .7f + ((h >> 10) & 7) * .08f;
        t.st = S(STONE[(h >> 4) % 5], M_PLAIN, .5f);
        t.bbox({-w, 0, -.07f}, {w, y, .07f}, 8);
        t.bbox({-w - .05f, 0, .1f}, {w + .05f, .1f, 1.8f}, 8);
        if ((h >> 13) & 1) t.crown({0, .22f, .5f}, {.2f, .18f, .2f}, rgb((h >> 14) & 1 ? 0xb84a5a : 0xd8c050));
      }
  }
  // benches and bins along the paths, one chance per 16 m cell, set 1 m off the path edge facing it
  const float B = 16.f;
  for (int cj = (int)floorf(z0 / B); cj * B < z1; cj++)
    for (int ci = (int)floorf(x0 / B); ci * B < x1; ci++) {
      const uint32_t h = hash(ci, cj, 2);
      if (h % 100 >= 55) continue;
      vec2 q{(ci + .5f) * B, (cj + .5f) * B}, dir{1, 0}, nb{0, 1};
      // walk to the nearest path: the first path point within 9 m
      float best = 1e9f;
      vec2 at = q;
      for (const Seg &sg : segs) {
        float t = 0, d = gtamsSegDist(q.x, q.y, sg.a, sg.b, t);
        if (d < best && d < 9.f && sg.r < 3.f) {  // park paths, not carriageways
          best = d;
          at = sg.a + (sg.b - sg.a) * t;
          dir = sg.b - sg.a;
          vec2 n{-dir.y, dir.x};
          const float nl = len(n);
          if (nl < 1e-3f) continue;
          n = n * (1.f / nl);
          if (dot(n, q - at) < 0) n = n * -1.f;
          at = at + n * (sg.r + 1.0f);
          nb = n;
        }
      }
      if (best > 9.f || at.x < x0 || at.x >= x1 || at.y < z0 || at.y >= z1 || !clear(at) || pathGap(at, nullptr) < .6f) continue;
      const float yaw = atan2f(dir.y, dir.x);
      const bool kiosk = h % 100 < 5;  // now and then something to eat, its counter to the path
      if (kiosk) {
        static const int K[4] = {PR_HOTDOG, PR_CART, PR_HARING, PR_NEWSSTAND};
        const int kd = K[(h >> 9) & 3];
        const vec2 p = at + nb * (kd == PR_HARING ? 1.1f : .6f);
        if (clear(p) && pathGap(p, nullptr) > (kd == PR_HARING ? 1.4f : 1.f)) prop(kd, {p.x, .04f, p.y}, kd == PR_NEWSSTAND ? yaw : gtamsStandYaw(kd, nb * -1.f));
      } else if ((h >> 5) % 5 == 0)
        prop(PR_TRASH, {at.x, .04f, at.y}, yaw);
      else
        prop(PR_BENCH, {at.x, .04f, at.y}, atan2f(-nb.x, nb.y));  // the rim benches' convention: it faces -nb, the path
    }
}
// The Marnix Bowl (issue #15): the concrete skate park by the Marnixstraat, on its real outline (a green of the map). All of
// it is the skateboard's own kit: quarter pipes in concrete round a bowl, a ledge, a flat bar, a kicker, and the tags.
static bool gtamsIsMarnixBowl(const GtamsMass &g) { return len(vec2{g.cx + 1346.f, g.cz + 958.f}) < 9 && g.n == 6; }
void gtamsMarnixBowl(bool fine) {
  const float Y = .04f;
  const Finish con = S(0xaca89e, M_STONE, .75f), iron = S(0xb8bcc0, M_METAL, .3f, 0, .9f);
  // A straight low wall anywhere: painted, steel edges to grind, tags on both faces.
  auto wall = [&](vec2 a, vec2 b, float h, float th, Finish s, const char *name, int tag) {
    const vec2 d = b - a;
    const float L = len(d) * .5f, yaw = atan2f(d.y, d.x);
    const vec3 c{(a.x + b.x) * .5f, 0, (a.y + b.y) * .5f}, f{d.x / (2 * L), 0, d.y / (2 * L)}, r{-f.z, 0, f.x};
    MB m = mb();
    m.X = mAt(c, yaw);
    m.st = s;
    m.box({0, Y + h * .5f, 0}, {L, h * .5f, th});
    if (!fine) return;
    m.st = iron;
    for (float q : {-1.f, 1.f}) m.box({0, Y + h - .02f, q * th}, {L, .025f, .02f});
    solid(SOL_BOX, c, {L, 0, th}, yaw, 0, Y + h, Y + h, SF_CONCRETE, h < 1.2f);
    for (float q : {-1.f, 1.f}) rail({c - f * L + r * (q * th) + vec3{0, Y + h, 0}, c + f * L + r * (q * th) + vec3{0, Y + h, 0}}, SF_METAL, name);
    if (tag < 0) return;
    const float w = h * 2.2f;
    for (int i = 0; i < (int)(2 * L / (w * 1.25f)); i++)
      for (float q : {-1.f, 1.f}) sign(c + f * (q * (-L + .3f + i * w * 1.25f)) + r * (q * (th + .012f)) + vec3{0, Y + h * .06f, 0}, f * (q * w), {0, h * .84f, 0}, tTags[(tag + i * 3 + (q > 0)) & 7]);
  };
  wall({-1354.6f, -948.f}, {-1362.2f, -957.8f}, .62f, .16f, S(0x6e3626, M_STONE, .8f, 0, .5f), "Marnix Wall", 1);
  wall({-1362.2f, -957.8f}, {-1361.2f, -962.4f}, .62f, .16f, S(0x6e3626, M_STONE, .8f, 0, .5f), "Marnix Wall", 4);
  const vec2 B{-1340.7f, -964.9f};  // the middle of the bowl
  const float yaw0 = .358f;         // its back is parallel to the Marnixstraat
  static const unsigned PAINT[4] = {0xb9b2a6, 0x2f62b8, 0xd98aa6, 0xb7c0b4};
  if (!fine) {
    for (int k = 0; k < 4; k++) {
      const float a = yaw0 + (k - 1) * PI / 4;
      MB m = mb();
      m.X = mAt({B.x + cosf(a) * 7.4f, 0, B.y + sinf(a) * 7.4f}, a);
      m.st = S(PAINT[k], M_STONE, .6f);
      m.box({0, .85f, 0}, {1.2f, .85f, 3.1f});
    }
    return;
  }
  // A tag laid over the curve of a quarter pipe (x, z, yaw, L, h as given to quarter()).
  auto mural = [&](float x, float z, float yaw, float L, float h, float w, vec4 uv) {
    const float R = (4 * L * L + h * h) / (2 * h), top = asinf(2 * L / R);
    MB m = mb();
    m.X = mAt({x, 0, z}, yaw);
    m.st = S(0xffffff, M_SIGN, .55f);
    auto at = [&](float u) { return vec3{-L + (R - .012f) * sinf(top * u), Y + R - (R - .012f) * cosf(top * u), 0}; };
    for (int i = 0; i < 8; i++) {
      const float u0 = .22f + .7f * i / 8, u1 = .22f + .7f * (i + 1) / 8;
      const vec3 a = at(u0), b = at(u1), s{0, 0, w};
      m.quadUV(a - s, a + s, b + s, b - s, {uv.x, lerp(uv.y, uv.w, i / 8.f), uv.z, lerp(uv.y, uv.w, (i + 1) / 8.f)});
    }
  };
  for (int k = 0; k < 4; k++) {
    const float a = yaw0 + (k - 1) * PI / 4, x = B.x + cosf(a) * 6.2f, z = B.y + sinf(a) * 6.2f, h = 1.7f + k * .004f;
    rampPaint = PAINT[k];
    quarter(x, z, a, 1.5f, 3.4f, h, .5f, "Marnix Bowl", Y);
    mural(x, z, a, 1.5f, h, 2.1f, tTags[(k * 3 + 2) & 7]);
  }
  const vec2 q{-1348.1f, -947.95f};  // the ramp on the south side, beside the painted hut
  rampPaint = 0xe6e0cc;
  quarter(q.x, q.y, 1.968f, 1.4f, 3.2f, 1.55f, .65f, "Marnix Quarter", Y);
  mural(q.x, q.y, 1.968f, 1.4f, 1.55f, 2.6f, tTags[6]);
  rampPaint = 0;
  wall({-1343.6f, -946.6f}, {-1341.1f, -945.6f}, 2.5f, 1.0f, S(0x3c4046, M_STONE, .85f), "Marnix Hut", 2);
  wall({-1352.4f, -957.2f}, {-1348.4f, -958.8f}, .34f, .26f, S(0x3f7d52, M_STONE, .6f), "Green Ledge", -1);
  kicker(-1354.6f, -962.1f, -.38f, 1.1f, .8f, .5f, Y);
  pipeRail({-1356.4f, Y + .42f, -954.4f}, {-1351.2f, Y + .42f, -952.6f}, .034f, S(0xf2c21a, M_METAL, .35f), "Marnix Flat Bar", 2.6f, true);
  static const float ART[4][3] = {{-1357.6f, -958.6f, 4}, {-1346.6f, -953.6f, 1}, {-1345.8f, -961.4f, 7}, {-1340.6f, -964.6f, 3}};
  for (auto &e : ART) groundArt({e[0], 0, e[1]}, {2.9f, 0, -1.17f}, {-.47f, 0, -1.17f}, tTags[(int)e[2]], Y + .012f);
  prop(PR_BENCH, {-1349.5f, Y, -966.4f}, -.38f);
  prop(PR_TRASH, {-1346.6f, Y, -967.4f}, 0);
  for (int i = 0; i < 3; i++) {  // the bikes along the wall
    float x = -1356.2f - i * 2.4f, z = -950.0f + (i ? -1 : -.9f) * i * 3.1f;
    x -= 1.5f, z += 1.1f;
    if (gtamsAside(&x, &z, .9f)) prop(PR_BIKERACK, {x, Y, z}, .911f);
  }
}
void gtamsGreens(float x0, float x1, float z0, float z1, bool fine) {
  for (int i = 0; i < GREENS_N; i++) {
    const GtamsMass &g = GREENS[i];
    const GtamsBBox &gb = gGreenBox[i];  // box first: a green outside the tile box can own nothing here
    if (gb.x1 < x0 || gb.x0 > x1 || gb.z1 < z0 || gb.z0 > z1) continue;
    const bool owner = g.cx >= x0 && g.cx < x1 && g.cz >= z0 && g.cz < z1;
    if (!owner && !gtamsHitsTile(g.p, g.n, x0, x1, z0, z1)) continue;
    const bool bowl = gtamsIsMarnixBowl(g);
    const int kind = g.stage;  // 0 grass, 1 playground sand, 2 asphalt court, 3 gravel pitch, 4 mown pitch
    Finish top;
    if (bowl)
      top = S(0xb4b0a6, M_SIDEWALK, .75f);
    else if (kind == 1)
      top = S(0xc9b183, M_PLAIN, .95f, 0, .8f);  // sand
    else if (kind == 2)
      top = S(0x3e4a52, M_ASPHALT, .9f);  // court
    else if (kind == 3)
      top = S(0x9a8d74, M_PLAIN, .95f, 0, .9f);  // gravel pitch
    else if (kind == 4)
      top = S(0x5a6a34, M_GRASS, .95f);  // mown pitch
    else if (kind == 5)
      top = S(0x3d4526, M_GRASS, .97f);  // the floor of a wood
    else
      top = S((i & 1) ? 0x4c5e2c : 0x55682e, M_GRASS, .95f);
    // A green that straddles a tile boundary is drawn by both tiles; coplanar caps z-fight into
    // flicker. A deterministic hair's lift per tile (same for every green in that tile, max 3 mm,
    // invisible at this scale) keeps the two copies cleanly stacked instead of fighting.
    const float lift = fmodf((x0 + 600.f) * .137f + (z0 + 900.f) * .311f, 1.f) * .003f;
    if (std::fabs(gtamsArea(g.p, g.n)) > 20000.f) {
      // A big park (the Vondelpark, the Museumplein) is clipped to this tile, not drawn whole by
      // every tile it touches: most of the Vondelpark lies beyond the map's west edge.
      MB m = mb();
      m.st = top;
      for (int t = 0; t < g.tn; t++) {
        const vec2 tri[3] = {g.p[g.tri[t][0]], g.p[g.tri[t][1]], g.p[g.tri[t][2]]};
        lmCap(m, tri, 3, .035f, x0, x1, z0, z1);
      }
    } else
      gtamsCap(g.p, g.tri, g.tn, .035f + lift, top);
    if (bowl) {
      if (owner) gtamsMarnixBowl(fine);
      continue;
    }
    if (!fine) {
      if (kind >= 5 || (std::fabs(gtamsArea(g.p, g.n)) > 20000.f && kind == 0)) gtamsParkScatter(g, x0, x1, z0, z1, false);
      continue;
    }

    if (kind >= 5) {
      gtamsParkScatter(g, x0, x1, z0, z1, true);
      continue;
    }
    // Court markings: painted pairs around the asphalt basketball court.
    if (kind == 2 && GREENS_MARK_N >= 2) {
      MB paint = mb();
      paint.st = S(0xe8e4d8, M_PLAIN, .7f);
      for (int k = 0; k + 1 < GREENS_MARK_N; k += 2) {
        vec2 a = GREENS_MARK[k], b = GREENS_MARK[k + 1];
        paint.quad({a.x, .045f, a.y}, {b.x, .045f, a.y}, {b.x, .045f, b.y}, {a.x, .045f, b.y});
      }
    }

    const float area = std::fabs(gtamsArea(g.p, g.n));
    if (area < 25.f) continue;  // tiny strips stay plain grass
    if (area > 20000.f && kind == 0) gtamsParkScatter(g, x0, x1, z0, z1, true);
    vec2 cen{g.cx, g.cz};
    int trees = 0, seats = 0, pots = 0;
    const int treeWant = kind == 1 ? 4 : (int)std::min(8.f, area / 130.f);
    const int seatWant = (kind == 0 || kind == 1) ? (int)std::min(3.f, area / 220.f) : 0;
    // Walk the rim, step inward, and drop props where the ground is clear.
    auto rim = [&](float inset) {
      for (int e = 0; e < g.n; e++) {
        vec2 a = g.p[e], b = g.p[(e + 1) % g.n], d = b - a;
        float L = len(d);
        if (L < 2.2f) continue;
        vec2 t = d * (1.f / L), n0{-t.y, t.x};
        vec2 mid = (a + b) * .5f;
        vec2 toC = cen - mid;
        vec2 nrm = dot(n0, toC) >= 0 ? n0 : n0 * -1.f;
        int steps = std::max(1, (int)(L / 3.4f));
        for (int s = 1; s <= steps; s++) {
          vec2 q = a + d * ((float)s / (steps + 1)) + nrm * inset;
          if (!gtamsPointIn(q.x, q.y, g.p, g.n)) continue;
          if (gtamsInWater(q.x, q.y) || gtamsOnBridge(q.x, q.y)) continue;
          if (trees < treeWant) {
            float px = q.x, pz = q.y;
            if (gtamsAside(&px, &pz, .55f)) {
              prop(PR_TREE_A + ((i + e) % 3), {px, .04f, pz}, (float)((i * 7 + e) % 6));
              trees++;
              continue;
            }
          }
          if (seats < seatWant && ((i + e) & 1) == 0) {
            float px = q.x, pz = q.y;
            if (gtamsAside(&px, &pz, .5f)) {
              prop(PR_BENCH, {px, .04f, pz}, atan2f(nrm.x, -nrm.y));
              seats++;
              continue;
            }
          }
          if (pots < 3 && ((i + e) & 3) == 1) {
            float px = q.x, pz = q.y;
            if (gtamsAside(&px, &pz, .5f)) {
              prop(PR_PLANTER, {px, .04f, pz}, 0);
              pots++;
            }
          }
        }
      }
    };
    rim(2.0f);
    rim(4.2f);

    // Playgrounds get real equipment, the way an Amsterdam speeltuin looks: a
    // wooden climbing tower with a slide, a swing frame, a roundabout, plus a
    // bench pair and a bike rack. Everything is placed inside the ring with a
    // clearance test so nothing intersects the rim trees.
    if (kind == 1) {
      // Local frame: u along the widest ring axis, v across it, origin at centroid.
      float x0r = 1e9f, z0r = 1e9f, x1r = -1e9f, z1r = -1e9f;
      for (int e = 0; e < g.n; e++) {
        x0r = std::min(x0r, g.p[e].x);
        x1r = std::max(x1r, g.p[e].x);
        z0r = std::min(z0r, g.p[e].y);
        z1r = std::max(z1r, g.p[e].y);
      }
      const float hw = (x1r - x0r) * .5f, hh = (z1r - z0r) * .5f;
      const bool wide = hw >= hh;
      // inField keeps a point at least m inside the bounding ring (conservative).
      auto inField = [&](float u, float v, float m) {
        float a = wide ? hw - m : hw + m, b = wide ? hh + m : hh - m;
        return fabsf(u) <= a && fabsf(v) <= b;
      };
      auto at = [&](float u, float v) { return vec2{g.cx + (wide ? u : v), g.cz + (wide ? v : u)}; };
      // Tower + slide at the west end, swings along the north edge, roundabout east.
      const float tu = wide ? -hw * .45f : 0, tv = wide ? 0 : -hh * .45f;
      vec2 T = at(tu, tv);
      MB wood = mb();
      wood.st = S(0x8a6242, M_WOOD, .85f);
      const float legH = 2.3f;
      for (float du : {-1.1f, 1.1f})
        for (float dv : {-1.1f, 1.1f}) {
          vec2 q = at(tu + du, tv + dv);
          wood.cyl({q.x, .03f, q.y}, {q.x, legH, q.y}, .09f, .09f, 8);
        }
      // Platform and pyramid roof.
      vec2 pc = at(tu, tv);
      wood.bbox({pc.x - 1.25f, legH - .1f, pc.y - 1.25f}, {pc.x + 1.25f, legH + .06f, pc.y + 1.25f});
      wood.cyl({pc.x, legH + .06f, pc.y}, {pc.x, legH + 1.15f, pc.y}, 1.5f, .05f, 4);
      // Slide: chute from the platform down to the sand, facing east (or south).
      MB slide = mb();
      slide.st = S(0xc2b280, M_METAL, .4f, 0, .5f);
      vec2 d = wide ? vec2{1, 0} : vec2{0, 1};
      vec2 nrm{-d.y, d.x};
      vec2 a0 = at(tu + (wide ? 1.2f : 0), tv + (wide ? 0 : 1.2f));
      vec2 a1 = at(tu + (wide ? 4.6f : 0), tv + (wide ? 0 : 4.6f));
      float wHalf = .45f;
      slide.quad({a0.x + nrm.x * wHalf, legH - .15f, a0.y + nrm.y * wHalf}, {a1.x + nrm.x * wHalf, .1f, a1.y + nrm.y * wHalf},
                 {a1.x - nrm.x * wHalf, .1f, a1.y - nrm.y * wHalf}, {a0.x - nrm.x * wHalf, legH - .15f, a0.y - nrm.y * wHalf});
      MB leg = mb();
      leg.st = S(0x6a6f72, M_METAL, .5f);
      vec2 mid = at(tu + (wide ? 4.3f : 0), tv + (wide ? 0 : 4.3f));
      leg.cyl({mid.x, .03f, mid.y}, {mid.x, .8f, mid.y}, .06f, .06f, 6);
      // Tower collision: solid box so players climb the structure, not drive through.
      solidBox({pc.x - 1.2f, 0, pc.y - 1.2f}, {pc.x + 1.2f, legH + .05f, pc.y + 1.2f}, SF_WOOD);

      // Swing frame: two A-frames and a crossbar, seats hanging, ~7 m east of the tower.
      float su = wide ? -hw * .45f + 7.5f : 0, sv = wide ? 0 : -hh * .35f;
      if (inField(su + 1.6f, sv, 1.2f) && inField(su - 1.6f, sv, 1.2f)) {
        vec2 s0 = at(su - 1.6f, sv), s1 = at(su + 1.6f, sv);
        MB frame = mb();
        frame.st = S(0x3f6e4e, M_METAL, .45f, 0, .3f);
        float barH = 2.1f;
        for (vec2 q : {s0, s1}) frame.cyl({q.x, .03f, q.y}, {q.x, barH, q.y}, .06f, .06f, 8);
        frame.cyl({s0.x, barH, s0.y}, {s1.x, barH, s1.y}, .05f, .05f, 8);
        MB seat = mb();
        seat.st = S(0x2a2c30, M_PLAIN, .7f);
        for (float t : {-0.55f, 0.55f}) {
          vec2 top = at(su + t, sv);
          seat.cyl({top.x, barH - .05f, top.y}, {top.x, .75f, top.y}, .012f, .012f, 4);
          seat.bbox({top.x - .18f, .55f, top.y - .12f}, {top.x + .18f, .62f, top.y + .12f});
        }
        solidBox({s0.x - .2f, 0, s0.y - .2f}, {s1.x + .2f, barH, s1.y + .2f}, SF_METAL);
      }

      // Roundabout: low pole with four arms and seats, placed on the free side.
      float ru = wide ? hw * .45f : 0, rv = wide ? 0 : hh * .45f;
      if (inField(ru, rv, 2.f)) {
        vec2 R = at(ru, rv);
        MB pole = mb();
        pole.st = S(0xb03a2e, M_METAL, .45f, 0, .2f);
        pole.cyl({R.x, .03f, R.y}, {R.x, .5f, R.y}, .14f, .1f, 10);
        for (int k2 = 0; k2 < 4; k2++) {
          float ang = TAU * k2 / 4 + .4f;
          vec2 e{R.x + cosf(ang) * 1.3f, R.y + sinf(ang) * 1.3f};
          pole.cyl({R.x, .42f, R.y}, {e.x, .34f, e.y}, .045f, .045f, 6);
          pole.cyl({e.x, .34f, e.y}, {e.x, .12f, e.y}, .03f, .03f, 6);
        }
        solidPoly({{R.x - .3f, R.y - .3f}, {R.x + .3f, R.y - .3f}, {R.x + .3f, R.y + .3f}, {R.x - .3f, R.y + .3f}}, .03f, .55f, SF_METAL);
      }

      if (area > 100) {
        vec2 rk = at(wide ? -hw * .7f : -hh * .5f, wide ? hh * .55f : -hw * .7f);
        if (gtamsPointIn(rk.x, rk.y, g.p, g.n)) prop(PR_BIKERACK, {rk.x, .04f, rk.y}, .4f);
        vec2 b1 = at(wide ? hw * .6f : hh * .55f, wide ? -hh * .5f : hw * .6f);
        if (gtamsPointIn(b1.x, b1.y, g.p, g.n)) prop(PR_BENCH, {b1.x, .04f, b1.y}, atan2f(-(b1.x - g.cx), b1.y - g.cz) + PI);
        vec2 b2 = at(wide ? hw * .1f : -hh * .6f, wide ? hh * .62f : hw * .15f);
        if (gtamsPointIn(b2.x, b2.y, g.p, g.n)) prop(PR_BENCH, {b2.x, .04f, b2.y}, atan2f(-(b2.x - g.cx), b2.y - g.cz) + PI);
      }
    }
  }
}
void gtamsGreensNear(float x0, float x1, float z0, float z1) {
  if (x1 < GREENS_X0 || x0 > GREENS_X1 || z1 < GREENS_Z0 || z0 > GREENS_Z1) return;
  gtamsGreens(x0, x1, z0, z1, true);
  gtamsParkFence(x0, x1, z0, z1, true);
}
void gtamsGreensFar(float x0, float x1, float z0, float z1) {
  if (x1 < GREENS_X0 || x0 > GREENS_X1 || z1 < GREENS_Z0 || z0 > GREENS_Z1) return;
  gtamsGreens(x0, x1, z0, z1, false);
  gtamsParkFence(x0, x1, z0, z1, false);
}