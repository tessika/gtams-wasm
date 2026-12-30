// ---- GTAMS C-06a: Amsterdam Centraal silhouette masses ----
// This block covers the silhouette: three straight extrusions replacing the C-03 monolith —
// facade block, clock tower, train shed. Facade detail, props and forecourt ways are the
// next blocks and build on these masses.
// Materials follow the real station: Pierre Cuypers' rich red brick facade with pale stone
// trim, the clock tower in the same red under a green copper cap, and the slate train shed.
void gtamsC06Masses(float x0, float x1, float z0, float z1, bool fine) {
  // Mass order from the baker: 0 = facade block, 1 = tower, 2 = shed.
  static const unsigned col[3] = {0x9c281c, 0x9c281c, 0x5a6b7a};     // Dutch red brick, red brick, slate blue
  static const unsigned roofCol[3] = {0x3a3d44, 0x2d6b52, 0x4a5560}; // dark roof, green copper, slate roof
  for (int i = 0; i < C06_MASSES_N; i++) {
    const GtamsMass &b = C06_MASSES[i];
    if (gtamsLandmarkOf(b) >= 0) {  // a landmark draws its own model (landmarks.inc)
      gtamsLandmark(b, x0, x1, z0, z1, fine);
      continue;
    }
    const bool owner = b.cx >= x0 && b.cx < x1 && b.cz >= z0 && b.cz < z1;
    if (!owner && !gtamsHitsTile(b.p, b.n, x0, x1, z0, z1)) continue;
    const float seam = .04f;
    const bool flip = gtamsArea(b.p, b.n) > 0;
    MB wall = mb();
    wall.st = S(col[i], M_BRICK, .9f);
    MB face = mb();
    face.st = S(col[i], M_FACADE, .9f, 0, gtamsWallStyle(b.seed));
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
    roof.st = S(roofCol[i], M_ROOF, .72f);
    for (int t = 0; t < b.tn; t++) {
      vec2 poly[8] = {b.p[b.tri[t][0]], b.p[b.tri[t][1]], b.p[b.tri[t][2]]};
      int pn = 3;
      auto cut = [&](int axis, float edge, bool keepGreater) {
        vec2 outp[8];
        int on = 0;
        for (int i = 0; i < pn; i++) {
          vec2 p = poly[i], q = poly[(i + 1) % pn];
          if (pn >= 8) break;
          float pv = axis ? p.y : p.x, qv = axis ? q.y : q.x;
          bool pin = keepGreater ? pv >= edge : pv <= edge;
          bool qin = keepGreater ? qv >= edge : qv <= edge;
          if (pin && on < 8) outp[on++] = p;
          if (pin != qin && on < 8) {
            float den = qv - pv;
            if (fabsf(den) < 1e-6f) continue;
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
void gtamsC06Near(float x0, float x1, float z0, float z1) {
  if (x1 < C06_X0 || x0 > C06_X1 || z1 < C06_Z0 || z0 > C06_Z1) return;
  gtamsC06Masses(x0, x1, z0, z1, true);
}
void gtamsC06Far(float x0, float x1, float z0, float z1) {
  if (x1 < C06_X0 || x0 > C06_X1 || z1 < C06_Z0 || z0 > C06_Z1) return;
  gtamsC06Masses(x0, x1, z0, z1, false);
}