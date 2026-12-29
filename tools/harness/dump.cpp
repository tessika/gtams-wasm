// Dumps the answers of the box-indexed queries on a 1.5 m grid (index live, as the game runs) and
// the retail front each anchor draws, so two source trees can be diffed: tools/harness/diff.sh.
#include "harness_prelude.inc"
static int gRetailTally[6];
static int gDrawn[512];
static float gHit[512][2];
struct Kit {
  static float gtamsArea(const vec2 *p, int n) {
    float a = 0;
    for (int i = 0; i < n; i++) a += p[i].x * p[(i + 1) % n].y - p[(i + 1) % n].x * p[i].y;
    return a * .5f;
  }
  int gtamsRetailFascia(const char *) { return 0; }
  int gtamsCoffeeFasciaAt(float, float) { return -1; }
  vec3 lastO;
  MB facade(vec3 o, vec3, vec3) { lastO = o; return MB(nullptr); }
  void shopLite(MB &, int, float, float, int, unsigned, int seed) { gDrawn[seed - 9100]++; gHit[seed - 9100][0] = lastO.x; gHit[seed - 9100][1] = lastO.z; }
#include "retail_fronts.inc"
};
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
#define MS(U) for (int i = 0; i < U##_MASSES_N; i++) if (nearPoly(U##_MASSES[i].p, U##_MASSES[i].n, x, z, R, true) || gtamsPointIn(x, z, U##_MASSES[i].p, U##_MASSES[i].n)) return true;
#define WS(U) for (int i = 0; i < U##_WAYS_N; i++) if (nearPoly(U##_WAYS[i].p, U##_WAYS[i].n, x, z, R, false)) return true;
#define BS(U) for (int i = 0; i < U##_BRIDGES_N; i++) if (nearPoly(U##_BRIDGES[i].p, U##_BRIDGES[i].n, x, z, R, false)) return true;
#define WA(U) for (int i = 0; i < U##_WATERS_N; i++) if (U##_WATERS[i].p && (nearPoly(U##_WATERS[i].p, U##_WATERS[i].n, x, z, R, true) || gtamsPointIn(x, z, U##_WATERS[i].p, U##_WATERS[i].n))) return true;
    MS(C01) MS(C02) MS(C03) MS(C05) MS(C06) MS(C04) MS(C08) MS(C09) MS(C10)
    WS(C01) WS(C02) WS(C03) WS(C05) WS(C04) WS(C08) WS(C09) WS(C10)
    BS(C01) BS(C02) BS(C03) BS(C04) BS(C08) BS(C09) BS(C10)
    WA(C01) WA(C02) WA(C03) WA(C05) WA(C04) WA(C08) WA(C09) WA(C10)
    return false;
  };
  for (float z = MAP_Z0; z <= MAP_Z1; z += 1.5f)
    for (float x = MAP_X0; x <= MAP_X1; x += 1.5f) {
      float v[9] = {x, z, gtamsStreetCorridor(x, z), std::min(gtamsStreetDist(x, z), 30.f), (float)gtamsInsideMass(x, z),
                    (float)gtamsInWaterPoly(x, z) + 2.f * gtamsOnBridge(x, z), (float)gtamsOnTravel(x, z, .28f), gtamsWayWidthAt(x, z, 2), (float)!foreign(x, z)};
      fwrite(v, sizeof v, 1, f);
    }
  fclose(f);
  Kit k;
  k.gtamsRetailFronts(MAP_X0, MAP_X1, MAP_Z0, MAP_Z1);
  for (int i = 0; i < GTAMS_RETAIL_N; i++)
    printf("%d|%s|%.1f|%.1f|%d|%.2f|%.2f\n", i, GTAMS_RETAIL[i].brand, GTAMS_RETAIL[i].x, GTAMS_RETAIL[i].z, gDrawn[i], gHit[i][0], gHit[i][1]);
}
