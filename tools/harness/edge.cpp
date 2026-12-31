// The soft wall round the built city (travel.inc): walks every street point and reports how many lie in or
// beyond the wall's 10 m band although they are not at the map's edge, and the wall's distance past the
// end of the streets on each side. Also every fast travel destination must be well inside.
#include "nav_prelude.inc"
int main(int argc, char **argv) {
  gtamsBuildIndex();
  if (argc > 2) { for (int i = 1; i + 1 < argc; i += 2) { vec2 g; float d = gtamsEdgeDist(atof(argv[i]), atof(argv[i + 1]), &g); printf("(%s,%s) edge %.1f m, back in (%.2f,%.2f)\n", argv[i], argv[i + 1], d, g.x, g.y); } return 0; }
  long n = 0, held = 0, bad = 0;
  for (const GtamsUnit &u : GTAMS_UNITS)
    for (int i = 0; i < u.wayN; i++)
      for (int k = 0; k < u.ways[i].n; k++) {
        const vec2 p = u.ways[i].p[k];
        if (p.x < MAP_X0 + 5 || p.x > MAP_X1 - 5 || p.y < MAP_Z0 + 5 || p.y > MAP_Z1 - 5) continue;
        n++;
        const float d = gtamsEdgeDist(p.x, p.y);
        held += d < 10;
        if (d < 3 && bad++ < 8) printf("  street point (%.0f,%.0f) %s %s is %.1f m from the wall\n", p.x, p.y, u.tag, u.ways[i].name, d);
      }
  // driving straight at the wall with the throttle held (8 m/s2), every tick: how deep, and the hardest jolt
  // (the three starts must face an open edge: move them when the city grows there)
  float deep = 1e9f, jolt = 0, rest = 0;
  for (float sp : {3.f, 8.f, 20.f, 40.f, 70.f})
    for (vec2 o : {vec2{-3000, 1459}, vec2{MAP_X0 + 120, -500}, vec2{0, 1090}, vec2{MAP_X1 - 120, 100}}) {
      vec2 g;
      gtamsEdgeDist(o.x, o.y, &g);
      vec3 p{o.x, 0, o.y}, dir{o.x < -2000 ? -1.f : o.x > 0 ? 1.f : 0.f, 0, o.x == 0 ? 1.f : 0.f}, v = dir * sp;
      for (int k = 0; k < 120 * 60; k++) {
        const vec3 a = v;
        gtamsSoftWall(p, v, 1 / 120.f);
        jolt = std::max(jolt, len(v - a));
        if (dot(v, dir) < sp) v += dir * (8 / 120.f);
        p += v * (1 / 120.f);
        deep = std::min(deep, gtamsEdgeDist(p.x, p.z));
      }
      rest = std::max(rest, len(v));
    }
  printf("soft wall at 10-250 km/h, throttle held 60 s: never past %.1f m from the edge, hardest jolt %.2f m/s in a tick (a rider is thrown at 3.2), creeps at %.2f m/s\n", deep, jolt, rest);
  int far = 0;
  for (const GtamsTravel &t : GTAMS_TRAVEL) if (gtamsEdgeDist(t.x, t.z) < 30) far++, printf("  %s is too near the edge\n", t.name);
  printf("soft wall: %ld of %ld street points within its 10 m band, %ld closer than 3 m; destinations too near the edge: %d\n", held, n, bad, far);
  // sliding fast along a ragged inner corner may cut it by a few centimetres: there is ground there, half a metre is the limit
  return far || deep < -.5f || jolt > 2.5f;
}
