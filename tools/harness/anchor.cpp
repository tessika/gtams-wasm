// anchor <substring>: for each retail anchor whose brand/id matches, list every building edge the
// engine's gtamsRetailFronts would consider (within 34 m) and the first gate that rejects it.
// Same arithmetic as kit.inc consider(); use it to answer "why is this front not drawn".
// anchor --at x z: evaluate a hypothetical anchor and print the wall the engine would pick
// (nearest edge that passes the gates, then the 4.2 m span check), to place data that works.
#include "harness_prelude.inc"
static float area(const vec2 *p, int n) { float a = 0; for (int i = 0; i < n; i++) a += p[i].x * p[(i + 1) % n].y - p[(i + 1) % n].x * p[i].y; return a; }
int main(int c, char **v) {
  gtamsBuildIndex();
  struct U { const char *n; const GtamsMass *m; int k; } us[] = {{"GTAMS", GTAMS_MASSES, GTAMS_MASSES_N}, {"C01", C01_MASSES, C01_MASSES_N}, {"C02", C02_MASSES, C02_MASSES_N},
    {"C03", C03_MASSES, C03_MASSES_N}, {"C05", C05_MASSES, C05_MASSES_N}, {"C04", C04_MASSES, C04_MASSES_N}, {"C08", C08_MASSES, C08_MASSES_N}, {"C09", C09_MASSES, C09_MASSES_N}, {"C10", C10_MASSES, C10_MASSES_N}};
  if (!strcmp(v[1], "--at")) {
    float x = atof(v[2]), z = atof(v[3]), best = 34.f, span = 0; vec2 hit{}; const char *un = "-"; int bm = -1, be = -1; vec2 outP{};
    for (auto &u : us)
      for (int m = 0; m < u.k; m++) {
        const GtamsMass &b = u.m[m];
        float reach = 0; for (int q = 0; q < b.n; q++) reach = std::max(reach, len(b.p[q] - vec2{b.cx, b.cz}));
        if (fabsf(b.cx - x) > reach + 26.f || fabsf(b.cz - z) > reach + 26.f) continue;
        for (int e = 0; e < b.n; e++) {
          vec2 a = b.p[e], cc = b.p[(e + 1) % b.n], d = cc - a; float w = len(d);
          if (w < 3.f) continue;
          float t = 0, dist = gtamsSegDist(x, z, a, cc, t);
          if (dist >= best) continue;
          vec2 tg = d * (1.f / w), inn = {-tg.y, tg.x}; if (area(b.p, b.n) < 0) inn = inn * -1.f;
          vec2 mid = a + d * t, out = mid - inn * 2.1f;
          if (gtamsInsideMass(out.x, out.y) || gtamsInWater(out.x, out.y)) continue;
          if (std::min(gtamsStreetCorridor(mid.x, mid.y), gtamsStreetCorridor(out.x, out.y)) < 6.2f) continue;
          best = dist; span = w; hit = mid; un = u.n; bm = m; be = e; outP = out;
        }
      }
    // name the street the front looks onto: nearest corridor-qualifying way to the kerb point
    float sd = 1e9f; const char *sn = "-";
    auto sc = [&](const GtamsWay *ws, int n) { for (int i = 0; i < n; i++) { const GtamsWay &w = ws[i];
      if (!gtamsCarriage(w.kind) && !(w.kind == 2 && w.width >= 3.2f)) continue;
      for (int k = 0; k + 1 < w.n; k++) { float t, d = gtamsSegDist(outP.x, outP.y, w.p[k], w.p[k + 1], t); if (d < sd) { sd = d; sn = w.name; } } } };
    sc(GTAMS_WAYS, GTAMS_WAYS_N); sc(C01_WAYS, C01_WAYS_N); sc(C02_WAYS, C02_WAYS_N); sc(C03_WAYS, C03_WAYS_N); sc(C05_WAYS, C05_WAYS_N);
    sc(C04_WAYS, C04_WAYS_N); sc(C08_WAYS, C08_WAYS_N); sc(C09_WAYS, C09_WAYS_N); sc(C10_WAYS, C10_WAYS_N);
    printf("(%.1f,%.1f) -> %s#%d e%d mid(%.1f,%.1f) kerb(%.1f,%.1f) faces '%s' %.1fm dist %.1f span %.1f %s\n", x, z, un, bm, be, hit.x, hit.y, outP.x, outP.y, sn, sd, best, span,
           bm < 0 ? "NO WALL" : span < 4.2f ? "REJECTED span<4.2" : "DRAWN");
    return 0;
  }
  for (int r = 0; r < GTAMS_RETAIL_N; r++) {
    const GtamsRetail &s = GTAMS_RETAIL[r];
    if (!strstr(s.brand, v[1]) && !strstr(s.id, v[1])) continue;
    printf("== %s [%s] (%.1f,%.1f) status %d\n", s.brand, s.id, s.x, s.z, s.status);
    for (auto &u : us)
      for (int m = 0; m < u.k; m++) {
        const GtamsMass &b = u.m[m];
        for (int e = 0; e < b.n; e++) {
          vec2 a = b.p[e], cc = b.p[(e + 1) % b.n], d = cc - a; float w = len(d);
          float t = 0, dist = gtamsSegDist(s.x, s.z, a, cc, t);
          if (dist >= 34.f) continue;
          vec2 tg = d * (1.f / std::max(w, 1e-4f)), inn = {-tg.y, tg.x}; if (area(b.p, b.n) < 0) inn = inn * -1.f;
          vec2 mid = a + d * t, out = mid - inn * 2.1f;
          const char *why = "OK";
          float cor = -1;
          if (w < 3.f) why = "edge<3m";
          else if (gtamsInsideMass(out.x, out.y)) why = "out inside a mass";
          else if (gtamsInWater(out.x, out.y)) why = "out in water";
          else if ((cor = std::min(gtamsStreetCorridor(mid.x, mid.y), gtamsStreetCorridor(out.x, out.y))) < 6.2f) why = "corridor<6.2";
          else if (w < 4.2f) why = "OK-but-span<4.2";
          printf("  %s#%-4d e%-2d dist %5.1f span %5.1f mid(%7.1f,%7.1f) cor %5.1f  %s\n", u.n, m, e, dist, w, mid.x, mid.y, cor, why);
        }
      }
  }
}
