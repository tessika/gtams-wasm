// Paving over open water: ribbons (streets, pavements, bike paths) laid where the ground query says
// canal, with no bridge under them. "edge" is the paved area that spills past a quay (gtamsRibbonSeg
// clips it when drawing); "middle" is a street whose own centre line crosses open water: a missing or
// short bridge, to fix in the strip's bake. Prints totals and the worst spots.
#include "nav_prelude.inc"
#include <map>
int main() {
  gtamsBuildIndex();
  double edge = 0, mid = 0, all = 0;
  std::map<std::pair<int, int>, std::pair<float, const char *>> E, M;
  auto wet = [](vec2 p) { return gtamsInWaterPoly(p.x, p.y) && !gtamsOnBridge(p.x, p.y); };
  for (const GtamsUnit &u : GTAMS_UNITS)
    for (int i = 0; i < u.wayN; i++) {
      const GtamsWay &w = u.ways[i];
      for (int k = 0; k + 1 < w.n; k++) {
        const vec2 a = w.p[k], d = w.p[k + 1] - a;
        const float L = len(d);
        if (L < .15f) continue;
        const vec2 t = d * (1 / L), n{-t.y, t.x};
        for (float s = .5f; s < L; s += 1) {
          const vec2 c = a + t * s;
          if (fabsf(w.offset) < .01f && wet(c)) {
            mid += 1;
            auto &q = M[{(int)floorf(c.x / 20), (int)floorf(c.y / 20)}];
            q.first += 1, q.second = u.tag;
          }
          for (float v = -w.width * .5f + .25f; v < w.width * .5f; v += .5f) {
            const vec2 p = c + n * (w.offset + v);
            all += .5;
            if (!wet(p)) continue;
            edge += .5;
            auto &q = E[{(int)floorf(p.x / 20), (int)floorf(p.y / 20)}];
            q.first += .5f, q.second = u.tag;
          }
        }
      }
    }
  auto top = [](const char *name, std::map<std::pair<int, int>, std::pair<float, const char *>> &m, int most) {
    std::vector<std::pair<float, std::pair<int, int>>> v;
    for (auto &e : m) v.push_back({e.second.first, e.first});
    std::sort(v.rbegin(), v.rend());
    for (int i = 0; i < (int)v.size() && i < most; i++)
      printf("  %s %6.1f near (%d,%d) %s\n", name, v[i].first, v[i].second.first * 20 + 10, v[i].second.second * 20 + 10, m[v[i].second].second);
  };
  top("edge m2", E, 10);
  top("middle m", M, 40);
  printf("paved over water: %.0f m2 of %.0f m2 (%zu places, clipped when drawn); street middles over open water: %.0f m (%zu places)\n", edge, all, E.size(), mid, M.size());
}
