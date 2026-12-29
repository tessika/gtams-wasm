// Dead-end scan: an end of a walkable centreline (offset 0) that touches no other way and stops
// within 2.5 m of a building wall. Those are the "wall instead of a connecting street" spots.
#include "harness_prelude.inc"
#include <vector>
struct W { const char *u; int i; const GtamsWay *w; };
int main(int c, char **v) {
  gtamsBuildIndex();
  std::vector<W> all;
#define ADD(U) for (int i = 0; i < U##_WAYS_N; i++) if (fabsf(U##_WAYS[i].offset) < .01f && U##_WAYS[i].n >= 2) all.push_back({#U, i, &U##_WAYS[i]});
  ADD(GTAMS) ADD(C01) ADD(C02) ADD(C03) ADD(C05) ADD(C04) ADD(C08) ADD(C09) ADD(C10)
  float bx0 = c > 4 ? atof(v[1]) : -1e9f, bx1 = c > 4 ? atof(v[2]) : 1e9f, bz0 = c > 4 ? atof(v[3]) : -1e9f, bz1 = c > 4 ? atof(v[4]) : 1e9f;
  int n = 0;
  for (auto &a : all)
    for (int end = 0; end < 2; end++) {
      vec2 p = end ? a.w->p[a.w->n - 1] : a.w->p[0], q = end ? a.w->p[a.w->n - 2] : a.w->p[1];
      if (p.x < bx0 || p.x > bx1 || p.y < bz0 || p.y > bz1) continue;
      if (p.x < MAP_X0 + 2 || p.x > MAP_X1 - 2 || p.y < MAP_Z0 + 2 || p.y > MAP_Z1 - 2) continue;  // map edge
      bool joined = false;
      for (auto &b : all) {
        if (b.w == a.w) continue;
        for (int k = 0; k + 1 < b.w->n && !joined; k++) { float t; if (gtamsSegDist(p.x, p.y, b.w->p[k], b.w->p[k + 1], t) < 1.0f) joined = true; }
        if (joined) break;
      }
      if (joined) continue;
      // continue straight on 2.5 m: does it run into a building?
      vec2 d = norm(p - q); bool wall = false; float at = 0;
      for (float s = .25f; s <= 2.5f; s += .25f) { vec2 r = p + d * s; if (gtamsInsideMass(r.x, r.y)) { wall = true; at = s; break; } }
      if (!wall) continue;
      n++;
      printf("DEAD END %s_WAY[%d] kind %d w %.1f '%s' end (%.1f,%.1f): wall %.2f m ahead\n", a.u, a.i, a.w->kind, a.w->width, a.w->name, p.x, p.y, at);
    }
  printf("dead ends into a wall: %d\n", n);
}
