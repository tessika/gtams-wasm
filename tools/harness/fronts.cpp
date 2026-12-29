// Replays the game's per-tile storefront pass (gtamsShops + gtamsRetailFronts, verbatim from
// kit.inc) over every 40 m TK_GTAMS tile and prints one line per drawn front:
// kind (S block shop, R branded, H hotel entrance), seed, origin, street normal.
#include "harness_prelude.inc"
#include <vector>
#include "kit_stub.h"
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
  for (auto &f : gFronts) printf("%c %d %.2f %.2f %.3f %.3f %d\n", f.kind, f.seed, f.o.x, f.o.z, f.n.x, f.n.z, (int)f.mirrored);
  fprintf(stderr, "fronts %zu  mirrored %d  facing-into-a-building %d\n", gFronts.size(), gMirrored, gInward);
}
