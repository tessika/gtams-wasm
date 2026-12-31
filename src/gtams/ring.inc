// ---- The A10 ring road ----
// Closed to everyone: a road on its embankment behind noise screens, over the streets on decks, into the dark under the
// buildings at the Bos en Lommerplein. Data and heights: ring_data.inc (tools/bake_gtams_ring.py). Its slabs are unit "RING", so
// nothing else is put on them; a landmark claim (LM_RING) keeps windows and shops off.
void gtamsRing(float x0, float x1, float z0, float z1, bool fine) {
  auto in = [&](vec2 p) { return p.x >= x0 && p.x < x1 && p.y >= z0 && p.y < z1; };
  MB m = mb();
  const Finish concrete = S(0x9a9a92, M_PLAIN, .9f), green = S(0x4c5e38, M_PLAIN, .95f), steel = S(0x8b9296, M_METAL, .5f, 0, .5f), white = S(0xe9e9e4, M_PAINT, .7f);
  for (int i = 0; i < RING_ALL_N; i++) {
    const GtamsMass &b = RING_MASSES[i];
    if (!in({b.cx, b.cz})) continue;
    for (int s = 0; s <= b.stage; s++) {  // the road; under a deck also its underside
      m.st = s ? concrete : S(0x35373a, M_ASPHALT, .95f);
      for (int t = 0; t < b.tn; t++) {
        vec2 q[3] = {b.p[b.tri[t][0]], b.p[b.tri[t][1]], b.p[b.tri[t][2]]};
        if (((q[1].x - q[0].x) * (q[2].y - q[0].y) - (q[1].y - q[0].y) * (q[2].x - q[0].x) > 0) != (s == 1)) std::swap(q[1], q[2]);
        uint32_t k = 0;
        for (int j = 0; j < 3; j++) {
          const uint32_t v = m.vert({q[j].x, gtamsRingY(q[j].y) - (s ? 1.2f : 0), q[j].y}, {0, s ? -1.f : 1.f, 0}, q[j]);
          if (!j) k = v;
        }
        m.tri(k, k + 1, k + 2);
      }
    }
    if (fine && !b.stage) gtamsCollision(b.p, b.tri, b.tn, 0, b.h);
  }
  for (const GtamsRingEdge &e : RING_EDGES) {
    const vec2 d = e.b - e.a;
    const float L = len(d);
    const vec2 t = d * (1.f / L), n{t.y, -t.x};  // the slabs run counter-clockwise in x and z: outward is on this side
    const int parts = std::max(1, (int)ceilf(L / 4.f));
    for (int k = 0; k < parts; k++) {
      const vec2 a = e.a + d * ((float)k / parts), b = e.a + d * ((k + 1.f) / parts);
      if (!in((a + b) * .5f)) continue;
      const float ya = gtamsRingY(a.y), yb = gtamsRingY(b.y);
      auto wall = [&](float la, float lb, float ha, float hb, float out) {  // both faces of a wall standing on the edge
        const vec2 p = a + n * out, q = b + n * out;
        m.quad({q.x, lb, q.y}, {p.x, la, p.y}, {p.x, ha, p.y}, {q.x, hb, q.y});
        m.quad({p.x, la, p.y}, {q.x, lb, q.y}, {q.x, hb, q.y}, {p.x, ha, p.y});
      };
      if (e.kind == 3) {  // under the buildings: a dark mouth
        m.st = S(0x0c0d0e, M_PLAIN, .95f);
        wall(0, 0, 4.7f, 4.7f, -.05f);
        m.st = concrete;
        wall(4.7f, 4.7f, 5.9f, 5.9f, -.06f);
        continue;
      }
      if (e.kind == 2) {
        m.st = concrete;
        wall(0, 0, ya, yb, 0);
        continue;
      }
      // ivy on the embankment wall, a concrete edge beam, the screen on it: steel posts, green glass
      const float fa = e.kind == 1 ? ya - 1.2f : 0, fb = e.kind == 1 ? yb - 1.2f : 0;
      if (e.kind == 0) {
        m.st = green;
        wall(0, 0, ya, yb, 0);
      }
      m.st = concrete;
      wall(e.kind == 1 ? fa : std::max(0.f, ya - .5f), e.kind == 1 ? fb : std::max(0.f, yb - .5f), ya + .9f, yb + .9f, .06f);
      m.st = S((k + (int)fabsf(e.a.x)) % 3 ? 0x5f7f78 : 0x6d8c82, M_PLAIN, .25f);
      wall(ya + .9f, yb + .9f, ya + 3.f, yb + 3.f, .02f);
      m.st = steel;
      m.bbox({a.x - .07f, ya + .8f, a.y - .07f}, {a.x + .07f, ya + 3.15f, a.y + .07f}, 4);
    }
  }
  m.st = white;
  const int marks = (int)(sizeof RING_MARKS / sizeof RING_MARKS[0]);
  for (int i = 0; i + 1 < marks; i++) {
    const vec3 &p = RING_MARKS[i], &q = RING_MARKS[i + 1];
    if (p.z < 0 || !in({p.x, p.y})) continue;
    const vec2 a{p.x, p.y}, d = vec2{q.x, q.y} - a;
    const float L = len(d), run = p.z > 0 ? std::min(3.f, L) : L;
    const vec2 b = a + d * (run / L), s = vec2{-d.y, d.x} * (.08f / L);
    const float ya = gtamsRingY(a.y) + .03f, yb = gtamsRingY(b.y) + .03f;
    m.quad({a.x + s.x, ya, a.y + s.y}, {b.x + s.x, yb, b.y + s.y}, {b.x - s.x, yb, b.y - s.y}, {a.x - s.x, ya, a.y - s.y});
  }
  for (const vec2 &p : RING_PIERS)
    if (in(p)) {
      m.st = concrete;
      const float y = gtamsRingY(p.y) - 1.2f;
      m.cyl({p.x, 0, p.y}, {p.x, y, p.y}, .55f, .55f, 12, false);
      m.bbox({p.x - 4.f, y - .7f, p.y - .6f}, {p.x + 4.f, y, p.y + .6f});
      if (fine) solidPoly({{p.x - .5f, p.y - .5f}, {p.x + .5f, p.y - .5f}, {p.x + .5f, p.y + .5f}, {p.x - .5f, p.y + .5f}}, 0, y, SF_BRICK);
    }
  for (const vec2 &p : RING_LAMPS)
    if (in(p)) {
      m.st = steel;
      const float y = gtamsRingY(p.y);
      m.cyl({p.x, y, p.y}, {p.x, y + 11.f, p.y}, .13f, .08f, 6, false);
      m.bbox({p.x - 2.2f, y + 11.f, p.y - .06f}, {p.x + 2.2f, y + 11.12f, p.y + .06f});
      m.st = S(0xffe6b8, M_GLOW, .5f, .6f, .3f);
      for (float s : {-1.8f, 1.8f}) m.bbox({p.x + s - .4f, y + 10.9f, p.y - .12f}, {p.x + s + .4f, y + 11.f, p.y + .12f});
    }
}
