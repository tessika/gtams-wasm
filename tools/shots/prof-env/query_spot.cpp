// Targeted indexed-vs-exact probe for the cell-grid queries changed on perf/render-optimization:
// gtamsWayWidthAt (all kinds) and gtamsNarrowNear. Same method as query_audit (giReady on/off)
// but sampled where the functions are actually called: every furniture candidate position, plus
// uniform random points and points jittered around way segments across the whole map.
#include "harness_prelude.inc"
#include <map>
#include <string>
#include <random>

int main() {
  gtamsBuildIndex();
  std::map<std::string, long> bad, total;
  auto one = [&](const char *name, auto fn, float x, float z) {
    giReady = true;
    float a = fn(x, z);
    giReady = false;
    float b = fn(x, z);
    giReady = true;
    total[name]++;
    if (fabsf(a - b) > 1e-4f) {
      if (bad[name] < 5) printf("  %s differs at (%.2f,%.2f): indexed=%.3f exact=%.3f\n", name, x, z, a, b);
      bad[name]++;
    }
  };
  auto probePoint = [&](float x, float z) {
    one("gtamsNarrowNear", [](float x, float z) { return (float)gtamsNarrowNear(x, z); }, x, z);
    for (int k = 0; k <= 4; k++) {
      const char *nm = k == 0 ? "gtamsWayWidthAt kind 0" : k == 1 ? "gtamsWayWidthAt kind 1" : k == 2 ? "gtamsWayWidthAt kind 2" : k == 3 ? "gtamsWayWidthAt kind 3" : "gtamsWayWidthAt kind 4";
      one(nm, [k](float x, float z) { return gtamsWayWidthAt(x, z, k); }, x, z);
    }
  };
  // 1. every street-furniture candidate (the real call sites of these two queries)
  long nf = 0;
  for (int i = 0; i < GTAMS_RACK_N; i++) probePoint(GTAMS_RACK[i].x, GTAMS_RACK[i].y), nf++;
  for (int i = 0; i < GTAMS_PLATE_N; i++) probePoint(GTAMS_PLATE[i].p.x, GTAMS_PLATE[i].p.y), nf++;
  for (int i = 0; i < GTAMS_LAMP_N; i++) probePoint(GTAMS_LAMP[i].x, GTAMS_LAMP[i].y), nf++;
  for (int i = 0; i < GTAMS_BIN_N; i++) probePoint(GTAMS_BIN[i].x, GTAMS_BIN[i].y), nf++;
  for (int i = 0; i < GTAMS_SIGNAL_N; i++) probePoint(GTAMS_SIGNAL[i].x, GTAMS_SIGNAL[i].y), nf++;
  for (int i = 0; i < GTAMS_BASKET_N; i++) probePoint(GTAMS_BASKET[i].x, GTAMS_BASKET[i].y), nf++;
  printf("furniture candidate points: %ld\n", nf);
  // 2. uniform random points over the map
  std::mt19937 rng(20270101);
  std::uniform_real_distribution<float> ux(MAP_X0, MAP_X1), uz(MAP_Z0, MAP_Z1), off(-5.f, 5.f), seg(0.f, 1.f);
  for (int i = 0; i < 20000; i++) probePoint(ux(rng), uz(rng));
  // 3. points jittered around way segments (where the queries are meaningful)
  long ns = 0;
  for (const GtamsUnit &u : GTAMS_UNITS)
    for (int i = 0; i < u.wayN; i++) {
      const GtamsWay &w = u.ways[i];
      for (int s = 0; s < 10; s++) {
        if (w.n < 2) break;
        int k = (int)(seg(rng) * (w.n - 1));
        float t = seg(rng);
        vec2 p = w.p[k] + (w.p[k + 1] - w.p[k]) * t;
        probePoint(p.x + off(rng), p.y + off(rng));
        ns++;
      }
    }
  printf("way-jitter points: %ld\n", ns);
  long nb = 0;
  for (auto &t : total) {
    printf("%-24s %9ld samples  %7ld differ\n", t.first.c_str(), t.second, bad[t.first]);
    nb += bad[t.first];
  }
  printf("TOTAL DIFFER: %ld\n", nb);
  return nb ? 1 : 0;
}
