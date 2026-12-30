// Junction ribbon scan: pavement and bike ribbons (ways with an offset) painted across ANOTHER
// street's carriageway, sampled every 0.5 m along each ribbon's centre, and sharp folds where an
// offset ribbon turns back on itself at a tight bend. Reports totals and the worst spots.
#include "nav_prelude.inc"
#include <map>
int main() {
  gtamsBuildIndex();
  double across = 0, total = 0;
  int folds = 0;
  std::map<std::pair<int, int>, float> spot;  // 20 m cells -> metres across a road
  for (const GtamsUnit &u : GTAMS_UNITS)
    for (int i = 0; i < u.wayN; i++) {
      const GtamsWay &w = u.ways[i];
      if (fabsf(w.offset) < .01f || (w.kind != 1 && w.kind != 2)) continue;
      vec2 pd{0, 0};
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d);
        if (L < .15f) continue;
        vec2 t = d * (1.f / L), n{-t.y, t.x};
        // a fold: the offset edge runs backwards when the bend radius is under the offset
        if (k > 0 && dot(t, pd) < .2f && fabsf(w.offset) > 2.f) folds++;
        pd = t;
        for (float s = .25f; s < L; s += .5f) {
          vec2 p = a + t * s + n * w.offset;
          total += .5;
          if (gtamsInCarriage(p.x, p.y)) {
            across += .5;
            spot[{(int)floorf(p.x / 20), (int)floorf(p.y / 20)}] += .5f;
          }
        }
      }
    }
  std::vector<std::pair<float, std::pair<int, int>>> v;
  for (auto &e : spot) v.push_back({e.second, e.first});
  std::sort(v.rbegin(), v.rend());
  for (size_t i = 0; i < v.size() && i < 8; i++) printf("  %5.0f m across a road near (%d,%d)\n", v[i].first, v[i].second.first * 20 + 10, v[i].second.second * 20 + 10);
  printf("ribbon scan: %.0f m of pavement/bike ribbon over another street's road (of %.0f m; gtamsRibbonSeg leaves these out), %d sharp folds\n", across, total, folds);
}
