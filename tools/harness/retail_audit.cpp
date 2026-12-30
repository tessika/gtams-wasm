// Retail audit: compiles the engine's real prelude, baked data and query.inc, runs
// gtamsRetailFronts (extracted verbatim from kit.inc by tools/harness/run.sh) for every anchor and
// lists the status-0 anchors the engine does NOT draw. Explain any of them with
//   anchor --at x z   (which wall it snaps to, and which gate rejects it)
// Exit 1 when a must-draw anchor (MUST below: the station-front hotels) is not drawn.
#include "harness_prelude.inc"
#include <vector>
#include "kit_stub.h"
int main() {
  static const char *MUST[] = {"hotel-victoria-damrak-1", "hotel-barbizon-phk-59", "hotel-artotel-phk-33", "hotel-exchange-damrak-50",
                               "damstraat-dragon-city-18", "damstraat-la-stego-12", "damstraat-rentabike-20", "nieuwendijk-nelson-schoenen-208"};
  Kit k;
  gtamsBuildIndex();
  k.gtamsRetailFronts(MAP_X0, MAP_X1, MAP_Z0, MAP_Z1);
  static int gDrawn[GTAMS_RETAIL_N + 1];
  static float gAt[GTAMS_RETAIL_N + 1][2], gW[GTAMS_RETAIL_N + 1], gN[GTAMS_RETAIL_N + 1][2];
  for (auto &f : gFronts) {
    vec3 c = f.o + f.r * (f.w * .5f);  // board centre
    gDrawn[f.seed - 9100]++; gAt[f.seed - 9100][0] = c.x; gAt[f.seed - 9100][1] = c.z; gW[f.seed - 9100] = f.w; gN[f.seed - 9100][0] = f.n.x; gN[f.seed - 9100][1] = f.n.z;
    if (f.inward) printf("INWARD %s at (%.1f,%.1f)\n", GTAMS_RETAIL[f.seed - 9100].id, c.x, c.z);
  }
  int drawn = 0, live = 0, fail = 0;
  for (int i = 0; i < GTAMS_RETAIL_N; i++) {
    const GtamsRetail &s = GTAMS_RETAIL[i];
    if (s.status != 0) continue;
    live++;
    drawn += gDrawn[i] > 0;
    bool inMap = !(s.x < MAP_X0 + 4 || s.x > MAP_X1 - 4 || s.z < MAP_Z0 + 4 || s.z > MAP_Z1 - 4);
    bool must = false;
    for (const char *m : MUST) must |= !strcmp(m, s.id);
    if (!gDrawn[i]) printf("%s %-36s (%7.1f,%7.1f)%s\n", must ? "MISSING" : "undrawn", s.id, s.x, s.z, inMap ? "" : "  [outside live map]");
    if (must && !gDrawn[i]) fail++;
  }
  // Two branded boards facing the same way whose spans overlap share a wall and z-fight.
  int ov = 0;
  for (int i = 0; i < GTAMS_RETAIL_N; i++)
    for (int j = i + 1; j < GTAMS_RETAIL_N; j++)
      if (gDrawn[i] && gDrawn[j] && gN[i][0] * gN[j][0] + gN[i][1] * gN[j][1] > .9f &&
          hypotf(gAt[i][0] - gAt[j][0], gAt[i][1] - gAt[j][1]) < (gW[i] + gW[j]) * .5f - .1f) {
        ov++;
        printf("overlap %s / %s %.1f m\n", GTAMS_RETAIL[i].id, GTAMS_RETAIL[j].id, hypotf(gAt[i][0] - gAt[j][0], gAt[i][1] - gAt[j][1]));
      }
  int hotels = 0, past = 0;
  for (auto &f : gFronts) hotels += f.kind == 'H';
  // A board whose end has no building behind it hangs past the corner (a slice in the air).
  for (auto &f : gFronts)
    for (float u : {.1f, f.w - .1f}) {
      vec3 p = f.o + f.r * u - f.n * .4f;
      if (!gtamsInsideMass(p.x, p.z)) {
        past++;
        printf("PAST CORNER seed %d at (%.1f,%.1f)\n", f.seed, p.x, p.z);
        break;
      }
    }
  printf("boards past a building corner: %d\n", past);
  printf("retail: %d of %d status-0 anchors drawn (%d hotel entrances); must-draw missing: %d; overlapping boards: %d; mirrored frames: %d; facing into a building: %d\n",
         drawn, live, hotels, fail, ov, gMirrored, gInward);
  return fail || gMirrored || gInward ? 1 : 0;
}
