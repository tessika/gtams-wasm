// Map-wide proof that the box index never changes an answer: every box-filtered query in
// query.inc is evaluated on a 1.5 m grid over the playable map with the index live and with it
// off (exact). Unbounded nearest-distance queries are compared up to the reach callers use.
#include "harness_prelude.inc"
#include <cstdio>
#include <map>
#include <string>
// query_audit [i n]: only grid rows i, i+n, ... (run.sh shares the same grid out over n processes)
int main(int argc, char **argv) {
  const int part = argc > 2 ? atoi(argv[1]) : 0, parts = argc > 2 ? atoi(argv[2]) : 1;
  const float step = getenv("QA_STEP") ? (float)atof(getenv("QA_STEP")) : 1.5f;  // CI and scoped runs use coarser grids
  // QA_BOX=x0,z0,x1,z1: audit one area at a dense step in minutes (a strip or the area a PR touched).
  float bx0 = MAP_X0, bx1 = MAP_X1, bz0 = MAP_Z0, bz1 = MAP_Z1;
  if (const char *b = getenv("QA_BOX")) {
    float v[4];
    if (sscanf(b, "%f,%f,%f,%f", &v[0], &v[1], &v[2], &v[3]) == 4) bx0 = v[0], bz0 = v[1], bx1 = v[2], bz1 = v[3];
  }
  gtamsBuildIndex();
  std::map<std::string, long> bad, total;
  auto check = [&](const char *name, auto fn) {
    // fn() returns a comparable float; evaluate indexed then exact.
    int row = 0;
    for (float z = bz0; z <= bz1; z += step) {
      if (row++ % parts != part) continue;
      for (float x = bx0; x <= bx1; x += step) {
        giReady = true;
        float a = fn(x, z);
        giReady = false;
        float b = fn(x, z);
        giReady = true;
        total[name]++;
        if (fabsf(a - b) > 1e-4f) {
          if (bad[name] < 3) printf("  %s differs at (%.1f,%.1f): indexed=%.3f exact=%.3f\n", name, x, z, a, b);
          bad[name]++;
        }
      }
    }
  };
  // The corridor gives up at 26 m but way boxes only reach GTAMS_WAY_PAD past the kerb; beyond the
  // pad the box is the rule (DEV.md "Box index"), so exactness is checked inside it.
  auto nearQual = [](float x, float z) {
    float bd = 1e9f;
    auto scan = [&](const GtamsWay *ws, int n) {
      for (int i = 0; i < n; i++) {
        const GtamsWay &w = ws[i];
        if (!gtamsCarriage(w.kind) && !(w.kind == 2 && w.width >= 3.2f)) continue;
        for (int k = 0; k + 1 < w.n; k++) { float t, d = gtamsSegDist(x, z, w.p[k], w.p[k + 1], t); bd = std::min(bd, d); }
      }
    };
    for (const GtamsUnit &g : GTAMS_UNITS) scan(g.ways, g.wayN);
    return bd;
  };
  check("gtamsStreetCorridor(<=pad)", [&](float x, float z) { return nearQual(x, z) <= GTAMS_WAY_PAD ? gtamsStreetCorridor(x, z) : 0.f; });
  check("gtamsStreetDist<=18", [](float x, float z) { return std::min(gtamsStreetDist(x, z), GTAMS_WAY_PAD); });
  check("gtamsInsideMass", [](float x, float z) { return (float)gtamsInsideMass(x, z); });
  check("gtamsInWaterPoly", [](float x, float z) { return (float)gtamsInWaterPoly(x, z); });
  check("gtamsOnBridge", [](float x, float z) { return (float)gtamsOnBridge(x, z); });
  check("gtamsOnSquare", [](float x, float z) { return (float)gtamsOnSquare(x, z); });
  check("gtamsOnTravel", [](float x, float z) { return (float)gtamsOnTravel(x, z, .28f); });
  check("gtamsNarrowNear", [](float x, float z) { return (float)gtamsNarrowNear(x, z); });
  check("gtamsCamOpen", [](float x, float z) { return (float)gtamsCamOpen(x, z); });
  check("gtamsWaterGap<=8", [](float x, float z) { return std::min(gtamsWaterGap(x, z), 8.f); });
  for (int k = 0; k <= 4; k++)
    check(("gtamsWayWidthAt kind " + std::to_string(k)).c_str(), [k](float x, float z) { return gtamsWayWidthAt(x, z, k); });
  long nb = 0;
  for (auto &t : total) {
    printf("%-26s %9ld samples  %7ld differ\n", t.first.c_str(), t.second, bad[t.first]);
    nb += bad[t.first];
  }
  return nb ? 1 : 0;
}
