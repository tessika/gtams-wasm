// Retail audit: compiles the engine's real prelude, baked data and query.inc, runs
// gtamsRetailFronts (extracted verbatim from kit.inc by tools/harness/run.sh) for every anchor and
// lists the status-0 anchors the engine does NOT draw. Explain any of them with
//   anchor --at x z   (which wall it snaps to, and which gate rejects it)
// Exit 1 when a must-draw anchor (MUST below: the station-front hotels) is not drawn.
#include "harness_prelude.inc"
static int gRetailTally[6];
static int gDrawn[512];
static float gAt[512][2];
struct Kit {
  static float gtamsArea(const vec2 *p, int n) {
    float a = 0;
    for (int i = 0; i < n; i++) a += p[i].x * p[(i + 1) % n].y - p[(i + 1) % n].x * p[i].y;
    return a * .5f;
  }
  int gtamsRetailFascia(const char *) { return 0; }
  int gtamsCoffeeFasciaAt(float, float) { return -1; }
  vec3 o;
  MB facade(vec3 a, vec3, vec3) { o = a; return MB(nullptr); }
  void shopLite(MB &, int, float, float, int, unsigned, int seed) { gDrawn[seed - 9100]++; gAt[seed - 9100][0] = o.x; gAt[seed - 9100][1] = o.z; }
#include "retail_fronts.inc"
};
int main() {
  static const char *MUST[] = {"hotel-victoria-damrak-1", "hotel-barbizon-phk-59", "hotel-artotel-phk-33", "hotel-exchange-damrak-50",
                               "damstraat-dragon-city-18", "damstraat-la-stego-12", "damstraat-rentabike-20", "nieuwendijk-nelson-schoenen-208"};
  Kit k;
  gtamsBuildIndex();
  k.gtamsRetailFronts(MAP_X0, MAP_X1, MAP_Z0, MAP_Z1);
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
  // Two branded boards closer than one board width (6.6 m) share a wall and z-fight.
  int ov = 0;
  for (int i = 0; i < GTAMS_RETAIL_N; i++)
    for (int j = i + 1; j < GTAMS_RETAIL_N; j++)
      if (gDrawn[i] && gDrawn[j] && hypotf(gAt[i][0] - gAt[j][0], gAt[i][1] - gAt[j][1]) < 6.6f) {
        ov++;
        printf("overlap %s / %s %.1f m\n", GTAMS_RETAIL[i].id, GTAMS_RETAIL[j].id, hypotf(gAt[i][0] - gAt[j][0], gAt[i][1] - gAt[j][1]));
      }
  printf("retail: %d of %d status-0 anchors drawn; must-draw missing: %d; overlapping boards: %d\n", drawn, live, fail, ov);
  return fail ? 1 : 0;
}
