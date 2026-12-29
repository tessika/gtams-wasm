// Navigation graph check (src/gtams/nav.inc): how connected the GPS graphs are, whether routes
// between random reachable stops always exist, and how many branded places a taxi / courier can use.
#include "nav_prelude.inc"
int main() {
  gtamsBuildIndex();
  for (int mode = 0; mode < 2; mode++) {
    gtamsNavBuild(mode);
    auto &N = gtamsNavG[mode];
    int inMain = 0;
    for (int c : N.comp) inMain += c == N.main;
    Rng r(5);
    int ok = 0, fail = 0;
    for (int t = 0; t < 400; t++) {
      vec3 a, b;
      if (!gtamsNavStop(mode, r.r(-700, 250), r.r(-650, 600), 40, a) || !gtamsNavStop(mode, r.r(-700, 250), r.r(-650, 600), 40, b)) continue;
      (gtamsNavRoute(mode, a, b).empty() ? fail : ok)++;
    }
    printf("nav %s: %d of %zu nodes reachable; routes ok %d, failed %d\n", mode ? "foot" : "car", inMain, N.p.size(), ok, fail);
  }
  int n = 0, car = 0, foot = 0;
  for (int i = 0; i < GTAMS_RETAIL_N; i++) {
    const GtamsRetail &s = GTAMS_RETAIL[i];
    if (s.status) continue;
    n++;
    vec3 p;
    car += gtamsNavStop(GTAMS_NAV_CAR, s.x, s.z, 45, p);
    foot += gtamsNavStop(GTAMS_NAV_FOOT, s.x, s.z, 25, p);
  }
  printf("nav stops: %d branded places, %d with a car-reachable street (taxi), %d reachable on foot\n", n, car, foot);
}
