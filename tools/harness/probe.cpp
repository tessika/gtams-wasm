// probe x z: nearest street (name/kind/width/dist), corridor, inside/water flags at a point.
#include "harness_prelude.inc"
int main(int c, char **v) {
  gtamsBuildIndex();
  for (int a = 1; a + 1 < c; a += 2) {
    float x = atof(v[a]), z = atof(v[a + 1]);
    float bd = 1e9f; const GtamsWay *bw = nullptr;
    auto scan = [&](const GtamsWay *ws, int n) { for (int i = 0; i < n; i++) { const GtamsWay &w = ws[i];
      if (!gtamsCarriage(w.kind) && !(w.kind == 2 && w.width >= 3.2f)) continue;
      for (int k = 0; k + 1 < w.n; k++) { float t, d = gtamsSegDist(x, z, w.p[k], w.p[k + 1], t); if (d < bd) { bd = d; bw = &w; } } } };
    scan(GTAMS_WAYS, GTAMS_WAYS_N); scan(C01_WAYS, C01_WAYS_N); scan(C02_WAYS, C02_WAYS_N); scan(C03_WAYS, C03_WAYS_N); scan(C05_WAYS, C05_WAYS_N);
    scan(C04_WAYS, C04_WAYS_N); scan(C08_WAYS, C08_WAYS_N); scan(C09_WAYS, C09_WAYS_N); scan(C10_WAYS, C10_WAYS_N);
    printf("(%.1f,%.1f) street '%s' kind %d width %.1f dist %.1f | streetDist %.1f corridor %.1f inside %d water %d\n", x, z,
           bw ? bw->name : "-", bw ? bw->kind : -1, bw ? bw->width : 0, bd, gtamsStreetDist(x, z), gtamsStreetCorridor(x, z), gtamsInsideMass(x, z), gtamsInWater(x, z));
  }
}
