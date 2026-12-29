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
  // Collisions: two different boards on the same wall plane, facing the same way, whose spans
  // overlap. Those z-fight (flicker). The same board emitted by two tiles is identical geometry
  // and is counted separately as a duplicate, not a collision.
  int coll = 0, dup = 0;
  for (size_t i = 0; i < gFronts.size(); i++)
    for (size_t j = i + 1; j < gFronts.size(); j++) {
      const HFront &a = gFronts[i], &b = gFronts[j];
      if (fabsf(a.o.x - b.o.x) > 12 || fabsf(a.o.z - b.o.z) > 12) continue;
      if (dot(a.n, b.n) < .9f) continue;
      vec3 ca = a.o + a.r * (a.w * .5f), cb = b.o + b.r * (b.w * .5f), d = cb - ca;
      if (fabsf(dot(d, a.n)) > .5f) continue;                       // not the same wall plane
      if (fabsf(dot(d, a.r)) >= (a.w + b.w) * .5f - .05f) continue;  // spans do not overlap
      if (a.seed == b.seed && a.kind == b.kind && len(d) < .01f) { dup++; continue; }
      coll++;
      fprintf(stderr, "collision %c%d / %c%d at (%.1f,%.1f) overlap %.1f m\n", a.kind, a.seed, b.kind, b.seed, ca.x, ca.z,
              (a.w + b.w) * .5f - fabsf(dot(d, a.r)));
    }
  fprintf(stderr, "board collisions %d  duplicate emits %d\n", coll, dup);
  fprintf(stderr, "fronts %zu  mirrored %d  facing-into-a-building %d\n", gFronts.size(), gMirrored, gInward);
}
