// ---- GTAMS C-17: Westerkerk and the Anne Frank Huis ----
// Draws only C17_* skeleton, the same way c01_kit.inc, c02_kit.inc, c03_kit.inc and c05_kit.inc
// do. Baseline and C-01..C-09 ways cover the live map around this strip. Collision emits on the
// near pass for masses whose centroid sits in this tile. This strip carries the Prins Hendrikkade
// quay row, the Geldersekaade blocks, the Oosterdok docks and the Odebrug; the blocks are ordinary
// closed shells until a facade unit dresses them. Per the light-map rule (user 2026-12-29),
// block-interior footprints the player cannot see or reach were never baked — only street-fronting
// buildings are present.
void gtamsC17Ways(float x0, float x1, float z0, float z1) {
  const float pad = 1.2f;
  for (int i = 0; i < C17_WAYS_N; i++) {
    const GtamsWay &w = C17_WAYS[i];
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
void gtamsC17Waters(float x0, float x1, float z0, float z1) {
  for (int i = 0; i < C17_WATERS_N; i++) {
    const GtamsWater &w = C17_WATERS[i];
    if (!gtamsHitsTile(w.p, w.n, x0, x1, z0, z1)) continue;
    gtamsWaterMesh(w.p, w.n, w.tri, w.tn);
  }
}
void gtamsC17Bridges(float x0, float x1, float z0, float z1, bool fine) {
  auto face = [](MB &m, vec3 A, vec3 B, vec3 C, vec3 D, bool up) {
    float ny = cross(B - A, C - A).y;
    if (up ? ny < 0 : ny > 0) m.quad(A, D, C, B);
    else m.quad(A, B, C, D);
  };
  for (int i = 0; i < C17_BRIDGES_N; i++) {
    const GtamsBridge &b = C17_BRIDGES[i];
    if (!gtamsHitsTile(b.p, b.n, x0, x1, z0, z1)) continue;
    float bcx = 0, bcz = 0;
    for (int k = 0; k < b.n; k++) { bcx += b.p[k].x; bcz += b.p[k].y; }
    bcx /= b.n; bcz /= b.n;
    const bool railsOff = gtamsRailFreeBridge(bcx, bcz);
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
        if (fine && !railsOff) {
          // A railing only where its edge is over open water: where a deck meets a quay or a
          // crossing street (merged lane decks, the decks over thin water slivers) a railing over
          // land fenced the street off.
          const bool wl = gtamsBridgeRail(b, (cl0 + cl1) * .5f, n), wr = gtamsBridgeRail(b, (cr0 + cr1) * .5f, n * -1.f);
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
void gtamsC17Masses(float x0, float x1, float z0, float z1, bool fine) {
  static const unsigned brick[] = {0x8d5b43, 0x7a4638, 0x9a6248, 0x6e4034, 0xa56a4c, 0x84503c, 0x734838};
  for (int i = 0; i < C17_MASSES_N; i++) {
    const GtamsMass &b = C17_MASSES[i];
    if (gtamsLandmarkOf(b) >= 0) {  // a landmark draws its own model (landmarks.inc)
      gtamsLandmark(b, x0, x1, z0, z1, fine);
      continue;
    }
    const bool owner = b.cx >= x0 && b.cx < x1 && b.cz >= z0 && b.cz < z1;
    if (!owner && !gtamsHitsTile(b.p, b.n, x0, x1, z0, z1)) continue;
    // The station shell and the big institutional blocks read stone, not quay brick.
    const bool stone = b.h >= 30.f || (i % 23) == 0;
    unsigned col = stone ? (b.seed % 2 ? 0xb0a898 : 0x9a948a) : brick[b.seed % 7];
    const float seam = .04f;
    const bool flip = gtamsArea(b.p, b.n) > 0;
    MB wall = mb();
    wall.st = S(col, stone ? M_STONE : M_BRICK, .9f);
    MB face = mb();
    face.st = S(col, M_FACADE, .9f, 0, gtamsWallStyle(b.seed));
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
// ---- The Westermarkt round the kerk (user, 2026-12-31): trees in pits, benches, bike racks and planters on the
// square, hand-placed because the square is small and its shape is known (south strip z -180 to -163 by the
// quay, north strip z -226 to -252). Guards as in every dressing pass: never inside a mass, in water or on the
// carriageway. The plaza table (plazas_data.inc) is baked for the big squares; a dozen props do not belong in it.
void gtamsC17Square(float x0, float x1, float z0, float z1, bool fine) {  // not static: it calls Kit::prop
  if (!fine || x1 < -1162 || x0 > -1052 || z1 < -256 || z0 > -148) return;
  auto ok = [](float x, float z) { return !gtamsInsideMass(x, z) && !gtamsInWater(x, z) && !gtamsInCarriage(x, z, -1.5f); };
  static const int KIND[4] = {PR_TREE_A, PR_BENCH, PR_BIKERACK, PR_PLANTER};
  int n = 0;
  for (int row = 0; row < 2; row++)
    for (float x = -1156.f; x <= -1060.f; x += 6.f) {
      const float z = row ? -241.f + ((int)x & 1) * 6.f : -172.f + ((int)x & 1) * 5.f;
      if (!ok(x, z)) continue;
      const int k = (n + row) % 4;
      prop(KIND[k] + (k ? 0 : n % 3), {x, 0, z}, k == 1 ? (row ? PI : 0.f) : n * .7f);
      n++;
    }
}
void gtamsC17Baseline(float x0, float x1, float z0, float z1, bool fine) {
  gtamsC17Ways(x0, x1, z0, z1);
  gtamsC17Waters(x0, x1, z0, z1);
  gtamsC17Bridges(x0, x1, z0, z1, fine);
  gtamsC17Masses(x0, x1, z0, z1, fine);
}
void gtamsC17Near(float x0, float x1, float z0, float z1) {
  if (x1 < C17_X0 || x0 > C17_X1 || z1 < C17_Z0 || z0 > C17_Z1) return gtamsC17Waters(x0, x1, z0, z1);  // a canal runs on past the strip that baked it
  gtamsC17Baseline(x0, x1, z0, z1, true);
  gtamsC17Square(x0, x1, z0, z1, true);
}
void gtamsC17Far(float x0, float x1, float z0, float z1) {
  if (x1 < C17_X0 || x0 > C17_X1 || z1 < C17_Z0 || z0 > C17_Z1) return gtamsC17Waters(x0, x1, z0, z1);  // a canal runs on past the strip that baked it
  gtamsC17Baseline(x0, x1, z0, z1, false);
}