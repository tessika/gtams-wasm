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
    for (vec2 o : {vec2{-3000, 1459}, vec2{-5400, -560}, vec2{0, 2100}, vec2{260, 100}, vec2{MAP_X1 - 120, 2000}}) {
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
  // a wall that is never reached is no wall: the open country must be outside, and the runs above must end at the edge
  const bool open = gtamsEdgeDist(MAP_X0 - 60, MAP_Z0 - 60) < 0 && gtamsEdgeDist(MAP_X1 + 60, LAND_Z1 + 60) < 0, none = !open || deep > 20;
  if (none) printf("soft wall: THERE IS NO WALL (open country %s)\n", open ? "is outside" : "counts as city");
  // the maps: every unit whole on the big map as it opens, whatever the screen; no broken or far-off points
  long stray = 0, off = 0;
  for (const GtamsUnit &u : GTAMS_UNITS) {
    auto look = [&](const vec2 *p, int n, const char *what, int i) {
      for (int k = 0; p && k < n; k++) {
        if (!gtamsSanePoint(p[k])) { if (stray++ < 8) printf("  %s %s %d has a point at (%.0f,%.0f)\n", u.tag, what, i, p[k].x, p[k].y); continue; }
        for (vec2 s : {vec2{1280, 720}, vec2{1720, 720}, vec2{960, 720}, vec2{720, 1280}, vec2{720, 1560}}) {
          const GtamsMapFrame f = gtamsMapFrame(s.x, s.y);
          const float m = f.fit(gtamsBuiltExtent());
          const vec2 q = (p[k] - f.look(gtamsBuiltExtent(), m, s.x, s.y)) * m + s * .5f;
          off += q.x < f.x || q.x > f.x + f.w || q.y < f.y || q.y > f.y + f.h;
        }
      }
    };
    for (int i = 0; i < u.massN; i++) look(u.masses[i].p, u.masses[i].n, "building", i);
    for (int i = 0; i < u.wayN; i++) look(u.ways[i].p, u.ways[i].n, "way", i);
    for (int i = 0; i < u.waterN; i++) look(u.waters[i].p, u.waters[i].n, "water", i);
  }
  const GtamsExtent &x = gtamsBuiltExtent();
  printf("map: city x [%.0f, %.0f] z [%.0f, %.0f]; %ld points off the opening view, %ld broken or far-off points\n", x.x0, x.x1, x.z0, x.z1, off, stray);
  // sliding fast along a ragged inner corner may cut it by a few centimetres: there is ground there, half a metre is the limit
  return far || deep < -.5f || jolt > 2.5f || none || off || stray;
}
