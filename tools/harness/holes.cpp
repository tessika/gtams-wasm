// Street-over-water scan: every way centreline sampled every 1 m; a sample in a water polygon
// that no bridge deck covers is a hole a vehicle falls through to the canal bed.
#include "harness_prelude.inc"
#include <map>
int main() {
  gtamsBuildIndex();
  std::map<std::string, int> per;
  int holes = 0, runs = 0;
  for (const GtamsUnit &u : GTAMS_UNITS)
    for (int i = 0; i < u.wayN; i++) {
      const GtamsWay &w = u.ways[i];
      if (fabsf(w.offset) > .01f) continue;  // centrelines only: offset sidewalk ribbons overhang quay edges by design
      bool inRun = false;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d);
        if (L < 1e-3f) continue;
        vec2 t = d * (1.f / L), n{-t.y, t.x};
        for (float s = 0; s <= L; s += 1.f) {
          vec2 p = a + t * s + n * w.offset;
          bool hole = gtamsInWaterPoly(p.x, p.y) && !gtamsOnBridge(p.x, p.y);
          if (hole) {
            holes++;
            if (!inRun) {
              runs++;
              printf("HOLE %s_WAY[%d] kind %d w %.1f '%s' at (%.1f,%.1f)\n", u.tag, i, w.kind, w.width, w.name, p.x, p.y);
            }
          }
          inRun = hole;
        }
      }
    }
  printf("street samples over open water: %d in %d runs\n", holes, runs);
}
