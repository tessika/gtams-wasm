// Map-wide proof that the box index never changes an answer: every box-filtered query in
// query.inc is evaluated on a 1.5 m grid over the playable map with the index live and with it
// off (exact). Unbounded nearest-distance queries are compared up to the reach callers use.
#include "harness_prelude.inc"
#include <map>
#include <string>
int main() {
  gtamsBuildIndex();
  std::map<std::string, long> bad, total;
  auto check = [&](const char *name, auto fn) {
    // fn() returns a comparable float; evaluate indexed then exact.
    for (float z = MAP_Z0; z <= MAP_Z1; z += 1.5f)
      for (float x = MAP_X0; x <= MAP_X1; x += 1.5f) {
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
    scan(GTAMS_WAYS, GTAMS_WAYS_N); scan(C01_WAYS, C01_WAYS_N); scan(C02_WAYS, C02_WAYS_N); scan(C03_WAYS, C03_WAYS_N); scan(C05_WAYS, C05_WAYS_N);
    scan(C04_WAYS, C04_WAYS_N); scan(C08_WAYS, C08_WAYS_N); scan(C09_WAYS, C09_WAYS_N); scan(C10_WAYS, C10_WAYS_N);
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
