// ---- GTAMS C-05: Nieuwendijk corridor and Dam noordoost ----
// Draws only C05_* skeleton, the same way c01_kit.inc, c02_kit.inc and c03_kit.inc do.
// Baseline, C-01, C-02 and C-03 ways cover the live map around this strip. Collision emits
// on the near pass for masses whose centroid sits in this tile. This unit baked no canal
// bridges and no new water, so there is no bridge or water mesh here; the square itself is
// dressed by the plaza pass, not by this skeleton.
void gtamsC05Ways(float x0, float x1, float z0, float z1) {
  const float pad = 1.2f;
  for (int i = 0; i < C05_WAYS_N; i++) {
    const GtamsWay &w = C05_WAYS[i];
    if (!gtamsHitsTile(w.p, w.n, x0, x1, z0, z1)) continue;
    Finish fin = w.kind == 1   ? S(0xc4161c, M_ASPHALT, .58f)
                  : w.kind == 2 ? S(0x8d5346, M_PAVER, .9f)
                  : w.kind == 3 ? S(0x2c2e32, M_ASPHALT, .86f)
                                : S(0x8e4638, M_PAVER, .92f);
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
void gtamsC05Waters(float x0, float x1, float z0, float z1) {
  for (int i = 0; i < C05_WATERS_N; i++) {
    const GtamsWater &w = C05_WATERS[i];
    if (!gtamsHitsTile(w.p, w.n, x0, x1, z0, z1)) continue;
    gtamsWaterMesh(w.p, w.n, w.tri, w.tn);
  }
}
void gtamsC05Masses(float x0, float x1, float z0, float z1, bool fine) {
  static const unsigned brick[] = {0x8d5b43, 0x7a4638, 0x9a6248, 0x6e4034, 0xa56a4c, 0x84503c, 0x734838};
  for (int i = 0; i < C05_MASSES_N; i++) {
    const GtamsMass &b = C05_MASSES[i];
    if (gtamsLandmarkOf(b) >= 0) {  // a landmark draws its own model (landmarks.inc)
      gtamsLandmark(b, x0, x1, z0, z1, fine);
      continue;
    }
    const bool owner = b.cx >= x0 && b.cx < x1 && b.cz >= z0 && b.cz < z1;
    if (!owner && !gtamsHitsTile(b.p, b.n, x0, x1, z0, z1)) continue;
    // Institutional blocks read stone, not quay brick.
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
void gtamsC05Baseline(float x0, float x1, float z0, float z1, bool fine) {
  gtamsC05Ways(x0, x1, z0, z1);
  gtamsC05Waters(x0, x1, z0, z1);
  gtamsC05Masses(x0, x1, z0, z1, fine);
}
void gtamsC05Near(float x0, float x1, float z0, float z1) {
  if (x1 < C05_X0 || x0 > C05_X1 || z1 < C05_Z0 || z0 > C05_Z1) return gtamsC05Waters(x0, x1, z0, z1);  // a canal runs on past the strip that baked it
  gtamsC05Baseline(x0, x1, z0, z1, true);
}
void gtamsC05Far(float x0, float x1, float z0, float z1) {
  if (x1 < C05_X0 || x0 > C05_X1 || z1 < C05_Z0 || z0 > C05_Z1) return gtamsC05Waters(x0, x1, z0, z1);  // a canal runs on past the strip that baked it
  gtamsC05Baseline(x0, x1, z0, z1, false);
}
