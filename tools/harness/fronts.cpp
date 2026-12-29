// Replays the game's per-tile storefront pass (gtamsShops + gtamsRetailFronts, verbatim from
// kit.inc) over every 40 m TK_GTAMS tile and prints one line per drawn front: kind, seed, origin.
// Fascia/coffee lookups are stubbed identically for both trees, so a diff isolates query changes.
#include "harness_prelude.inc"
static int gRetailTally[6];
struct Fa { const char *name; };
struct Kit {
  static float gtamsArea(const vec2 *p, int n) {
    float a = 0;
    for (int i = 0; i < n; i++) a += p[i].x * p[(i + 1) % n].y - p[(i + 1) % n].x * p[i].y;
    return a * .5f;
  }
  static const std::vector<Fa> &fascias() { static std::vector<Fa> f(40, Fa{""}); return f; }
  int gtamsFasciaBase = -1;
  static int gtamsRetailFascia(const char *) { return 0; }
  static int gtamsCoffeeFasciaAt(float, float) { return -1; }
  vec3 lastO, lastN;
  MB facade(vec3 o, vec3, vec3 n) { lastO = o; lastN = n; return MB(nullptr); }
  void shopLite(MB &, int, float, float, int fascia, unsigned, int seed) {
    printf("%s %d %.2f %.2f %.3f %.3f\n", seed >= 9100 && seed < 9100 + 512 ? "R" : "S", seed, lastO.x, lastO.z, lastN.x, lastN.z);
  }
#include "shops.inc"
#include "retail_fronts.inc"
};
int main() {
  gtamsBuildIndex();
  Kit k;
  const float gtw = 40.f, gtd = 40.f;
  const int nx = (int)ceilf((MAP_X1 - MAP_X0) / gtw), nz = (int)ceilf((MAP_Z1 - MAP_Z0) / gtd);
  for (int iz = 0; iz < nz; iz++)
    for (int ix = 0; ix < nx; ix++) {
      float x0 = MAP_X0 + ix * gtw, x1 = std::min(MAP_X1, MAP_X0 + (ix + 1) * gtw), z0 = MAP_Z0 + iz * gtd, z1 = std::min(MAP_Z1, MAP_Z0 + (iz + 1) * gtd);
      k.gtamsShops(x0, x1, z0, z1);
      k.gtamsRetailFronts(x0, x1, z0, z1);
    }
}
