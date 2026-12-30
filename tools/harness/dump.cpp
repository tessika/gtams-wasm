// Dumps the answers of the box-indexed queries on a 1.5 m grid (index live, as the game runs) and
// the retail front each anchor draws, so two source trees can be diffed: tools/harness/diff.sh.
#include "harness_prelude.inc"
#include <vector>
#include "kit_stub.h"
int main(int argc, char **argv) {
  gtamsBuildIndex();
  FILE *f = fopen(argv[1], "wb");
  // pure: 1 when no mass/way/water/bridge of any unit but the base (Nieuwmarkt) lies within 30 m.
  auto nearPoly = [](const vec2 *p, int n, float x, float z, float r, bool ring) {
    if (!p || n < 1) return false;
    for (int k = 0; k + (ring ? 0 : 1) < n; k++) {
      float t; if (gtamsSegDist(x, z, p[k], p[(k + 1) % n], t) < r) return true;
    }
    return n == 1 && len(p[0] - vec2{x, z}) < r;
  };
  auto foreign = [&](float x, float z) {
    const float R = 30.f;
    for (const GtamsUnit &u : GTAMS_UNITS) {
      if (u.slot == 0) continue;  // the base itself
      for (int i = 0; i < u.massN; i++) if (nearPoly(u.masses[i].p, u.masses[i].n, x, z, R, true) || gtamsPointIn(x, z, u.masses[i].p, u.masses[i].n)) return true;
      for (int i = 0; i < u.wayN; i++) if (nearPoly(u.ways[i].p, u.ways[i].n, x, z, R, false)) return true;
      for (int i = 0; i < u.bridgeN; i++) if (nearPoly(u.bridges[i].p, u.bridges[i].n, x, z, R, false)) return true;
      for (int i = 0; i < u.waterN; i++) if (u.waters[i].p && (nearPoly(u.waters[i].p, u.waters[i].n, x, z, R, true) || gtamsPointIn(x, z, u.waters[i].p, u.waters[i].n))) return true;
    }
    return false;
  };
  // Fixed grid (independent of MAP_*, so trees with different bounds compare point for point).
  const float GX0 = -880, GX1 = 320, GZ0 = -800, GZ1 = 720;
  for (float z = GZ0; z <= GZ1; z += 1.5f)
    for (float x = GX0; x <= GX1; x += 1.5f) {
      float v[9] = {x, z, gtamsStreetCorridor(x, z), std::min(gtamsStreetDist(x, z), 30.f), (float)gtamsInsideMass(x, z),
                    (float)gtamsInWaterPoly(x, z) + 2.f * gtamsOnBridge(x, z), (float)gtamsOnTravel(x, z, .28f), gtamsWayWidthAt(x, z, 2), (float)!foreign(x, z)};
      fwrite(v, sizeof v, 1, f);
    }
  fclose(f);
  Kit k;
  k.gtamsRetailFronts(MAP_X0, MAP_X1, MAP_Z0, MAP_Z1);
  static int gDrawn[GTAMS_RETAIL_N + 1];
  static float gHit[GTAMS_RETAIL_N + 1][2];
  for (auto &f : gFronts) { gDrawn[f.seed - 9100]++; gHit[f.seed - 9100][0] = f.o.x; gHit[f.seed - 9100][1] = f.o.z; }
  for (int i = 0; i < GTAMS_RETAIL_N; i++)
    printf("%d|%s|%.1f|%.1f|%d|%.2f|%.2f\n", i, GTAMS_RETAIL[i].brand, GTAMS_RETAIL[i].x, GTAMS_RETAIL[i].z, gDrawn[i], gHit[i][0], gHit[i][1]);
}
