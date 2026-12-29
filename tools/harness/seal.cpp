// Global sealed-route scan: every way of every unit, sampled every 0.5 m along its (offset)
// centreline, checked against every unit's masses. Reports each blocking (way, mass) pair once.
#include "harness_prelude.inc"
#include <set>
#include <vector>
#include <string>
struct U { const char *n; const GtamsWay *w; int wn; };
struct M { const char *n; const GtamsMass *m; int mn; };
int main(int c, char **v) {
  std::vector<U> us;
  std::vector<M> ms;
  for (const GtamsUnit &u : GTAMS_UNITS) {
    if (u.wayN) us.push_back({u.tag, u.ways, u.wayN});
    ms.push_back({u.tag, u.masses, u.massN});
  }
  std::set<std::string> seen;
  int total = 0, cross = 0;
  for (auto &u : us)
    for (int i = 0; i < u.wn; i++) {
      const GtamsWay &w = u.w[i];
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a; float L = len(d); if (L < 1e-3f) continue;
        vec2 t = d * (1.f / L), nrm{-t.y, t.x};
        if (fabsf(w.offset) > .01f) break;  // centrelines only: offset sidewalk ribbons graze facades by design
        for (float s = 0; s <= L; s += .25f) {
          vec2 p = a + t * s + nrm * w.offset;
          // A seal is any centreline sample inside a mass, except within 1.2 m of the way's own
          // ends (a way that stops at a facade is normal). Thin walls (< 1 m) count.
          float walkedHere = 0; for (int q = 0; q < k; q++) walkedHere += len(w.p[q + 1] - w.p[q]);
          float wayLen = 0; for (int q = 0; q + 1 < w.n; q++) wayLen += len(w.p[q + 1] - w.p[q]);
          if (walkedHere + s < 1.2f || wayLen - (walkedHere + s) < 1.2f) continue;
          for (auto &m : ms)
            for (int j = 0; j < m.mn; j++) {
              const GtamsMass &g = m.m[j];
              if (fabsf(g.cx - p.x) > 80 || fabsf(g.cz - p.y) > 80) continue;
              if (!gtamsPointIn(p.x, p.y, g.p, g.n)) continue;
              char key[96]; snprintf(key, 96, "%s_WAY[%d] x %s_MASS[%d]", u.n, i, m.n, j);
              if (seen.insert(key).second) {
                total++; bool x = strcmp(u.n, m.n) != 0; cross += x;
                printf("%s %-28s kind %d w %.1f '%s' at (%.1f,%.1f)%s\n", x ? "CROSS" : "SAME ", key, w.kind, w.width, w.name, p.x, p.y, x ? "  <- different units" : "");
              }
            }
        }
      }
    }
  printf("blocking (way, mass) pairs: %d, of which across units: %d\n", total, cross);
}
