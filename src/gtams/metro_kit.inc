// ---- GTAMS M-01: metro station fills over the covered strips ----
// The southern Nieuwmarkt hall is underground, so bake_gtams_base.py skips it
// and the lot next to the square stays empty. This kit drops the street-level
// entrance there: a glass and steel pavilion over the stair opening with the
// Amsterdam metro roundel (white M on blue, red foot) on the roof, name board
// on the fascia, bike racks and planters around it. Above-ground stops get a
// sign post. One station first; replicate after it reads right.
//
// Local frame everywhere: +x is the approach direction (the steps run along
// it), +z is right of the approach, y up.

// A metro roundel: a cube with the M on all four sides, centred at (0, cy, 0)
// with half-size s, so it reads from every approach. Built in the caller's
// local frame; decals sit a hair outside each face.
static void gtamsRoundelCube(MB &m, float cy, float s) {
  m.st = S(0x141414, M_METAL, .5f);
  m.bbox({-s, cy - s, -s}, {s, cy + s, s});
  const float e = s + .012f;
  decal(m, {-e, cy - s, -e}, {0, 0, 2 * s}, {0, 2 * s, 0}, tMLogo, .10f);
  decal(m, {e, cy - s, e}, {0, 0, -2 * s}, {0, 2 * s, 0}, tMLogo, .10f);
  decal(m, {e, cy - s, -e}, {-2 * s, 0, 0}, {0, 2 * s, 0}, tMLogo, .10f);
  decal(m, {-e, cy - s, e}, {2 * s, 0, 0}, {0, 2 * s, 0}, tMLogo, .10f);
}

void gtamsMetroPavilion(vec2 c, float yaw, bool fine, vec4 board) {
  const float hx = 4.6f, hz = 3.2f, h = 3.1f;  // half extents along the steps and across, wall height
  mat4 X = mAt({c.x, 0, c.y}, yaw);
  MB m = mb();
  m.X = X;
  MB paneM(&glass);  // panes blend last; keep them in the Kit's glass mesh
  paneM.X = X;
  paneM.st = S(0x8fb0a8, M_PANE, .08f);

  // Steel posts at the corners and mid-spans.
  Finish steel = S(0x3a3e42, M_METAL, .4f, 0, .6f);
  m.st = steel;
  for (float u : {-hx, 0.f, hx})
    for (float v : {-hz, hz}) m.box({u, h * .5f, v}, {.09f, h * .5f, .09f}, 4 | 8);
  // Glass walls between the posts.
  auto pane = [&](float u0, float u1, float v) {
    paneM.quad({u0, .25f, v}, {u1, .25f, v}, {u1, h - .15f, v}, {u0, h - .15f, v});
  };
  pane(-hx, 0, -hz);
  pane(0, hx, -hz);
  pane(-hx, 0, hz);
  pane(0, hx, hz);
  // Both ends are open: he can walk in under the roof. Inside, a dark stair well drawn on the floor
  // between two stone parapets, with steps fading down into it.
  m.st = S(0x8a8a84, M_STONE, .85f);
  for (float q : {-1.f, 1.f}) m.bbox({-hx, 0, q * hz - .12f}, {hx, .28f, q * hz + .12f}, 4);
  for (int k = 0; k < 9; k++) {
    const float u = -2.4f + k * .55f, f = 1 - k / 10.f;
    m.st = S(rgb(0x8a8a84) * (f * f), M_STONE, .85f);
    m.quad({u, .02f, 1.5f}, {u + .5f, .02f, 1.5f}, {u + .5f, .02f, -1.5f}, {u, .02f, -1.5f});
  }
  m.st = steel;
  for (float q : {-1.6f, 1.6f}) {  // handrails either side of the steps
    m.cyl({-2.4f, .95f, q}, {2.5f, .95f, q}, .035f, .035f, 6);
    for (float u : {-2.4f, 0.f, 2.5f}) m.cyl({u, 0, q}, {u, .95f, q}, .03f, .03f, 6);
  }
  // Roof slab with an overhang.
  m.st = S(0x2e3236, M_METAL, .5f);
  m.bbox({-hx - .5f, h, -hz - .5f}, {hx + .5f, h + .22f, hz + .5f});
  m.st = S(0x141414, M_METAL, .5f);
  m.bbox({-hx - .5f, h + .22f, -hz - .5f}, {hx + .5f, h + .3f, hz + .5f});

  // The roundel: one cube with the M on all four sides, on two stub posts
  // above the roof, so it reads from every approach.
  const float s = 1.15f, cy = h + 2.1f;
  m.st = steel;
  for (float q : {-1.f, 1.f}) m.box({0, h + .95f, q * (s - .35f)}, {.05f, .65f, .05f}, 4 | 8);
  gtamsRoundelCube(m, cy, s);

  // The name board: the town's own transit sign texture (tMetro) on a dark box
  // on the west end wall. decal() writes through m.X like the rest of the kit;
  // sign() would ignore the transform and lose it in raw coordinates.
  const float nw = 4.6f, nh = .86f;
  m.st = S(0x141414, M_METAL, .5f);
  for (float e : {-1.f, 1.f}) {  // over both openings
    const float u = e * (hx + .07f);
    m.st = S(0x141414, M_METAL, .5f);
    m.bbox({u - .05f, h - nh - .08f, -nw * .5f}, {u + .05f, h - .04f, nw * .5f});
    decal(m, {u + e * .06f, h - nh - .04f, e * -nw * -.5f}, {0, 0, -e * nw}, {0, nh, 0}, board, .10f);
  }

  if (!fine) return;
  // The glass sides and the roof only: one box round it all was an invisible wall across the openings.
  for (float q : {-1.f, 1.f}) {
    const vec3 w = xform(X, {0, 0, q * hz});
    solid(SOL_BOX, {w.x, 0, w.z}, {hx + .1f, 0, .12f}, yaw, 0, CURB + h, CURB + h, SF_METAL, true);
  }
  solid(SOL_BOX, {c.x, 0, c.y}, {hx + .5f, 0, hz + .5f}, yaw, h, CURB + h + .3f, CURB + h + .3f, SF_METAL);
  // Warm light under the roof so the entrance reads at night.
  lights.push_back({xform(X, {0, h - .4f, 0}), rgb(0xffe8c0), 12.f, .8f});
}

void gtamsMetroStop(float x, float z, int kind, const char *name, bool fine) {
  (void)kind;
  (void)name;
  // The OSM node sits in the bus bay on the carriageway; nudge the post onto
  // the pavement so traffic never clips it.
  if (!gtamsAside(&x, &z, .5f)) return;
  MB m = mb();
  m.X = mAt({x, 0, z}, 0);
  // Sign post with the metro roundel on top.
  m.st = S(0x3a3e42, M_METAL, .4f, 0, .6f);
  m.cyl({0, 0, 0}, {0, 3.1f, 0}, .05f, .045f, 8);
  gtamsRoundelCube(m, 3.1f + .55f, .55f);
  if (!fine) return;
  solid(SOL_CYL, {x, 0, z}, {.08f, 0, .08f}, 0, 0, CURB, CURB + 3.1f, SF_METAL, true);
}

void gtamsMetro(float x0, float x1, float z0, float z1, bool fine) {
  for (int i = 0; i < GTAMS_METROS_N; i++) {
    const GtamsMetro &g = *GTAMS_METROS[i];
    if (!gtamsHitsTile(g.p, g.n, x0, x1, z0, z1)) continue;
    // The pavilion covers the stair opening: use the baked hole when there is
    // one, else the hall centroid. The hole's long side gives the facing.
    vec2 c{g.cx, g.cz};
    float yaw = 0;
    if (g.holeN > 0 && g.hole[0]) {
      const vec2 *h = g.hole[0];
      float sx = 0, sz = 0;
      for (int k = 0; k < 4; k++) {
        sx += h[k].x;
        sz += h[k].y;
      }
      c = {sx * .25f, sz * .25f};
      vec2 d = h[1] - h[2];  // long side of the hole quad, along the steps
      if (len(d) > 1e-3f) yaw = atan2f(d.y, d.x);
    }
    gtamsMetroPavilion(c, yaw, fine, tMetro);
    if (!fine) continue;
    // Local frame around the pavilion: u along the steps, v across them.
    auto at = [&](float u, float v) {
      float co = cosf(yaw), si = sinf(yaw);
      return vec2{c.x + u * co - v * si, c.y + u * si + v * co};
    };
    // A row of bike racks on the open side, the way the real entrance has them.
    for (int k = 0; k < 6; k++) {
      vec2 q = at(-3.4f + k * 1.5f, 4.6f);
      if (!gtamsPointIn(q.x, q.y, g.p, g.n)) continue;
      if (gtamsAside(&q.x, &q.y, .55f)) put(PR_BIKERACK, q.x, q.y, yaw + .06f * k);
    }
    // Planters flanking the approach, a tree behind the racks.
    for (float s : {-1.f, 1.f}) {
      vec2 q = at(-6.4f, s * 2.4f);
      if (gtamsAside(&q.x, &q.y, .5f)) put(PR_PLANTER, q.x, q.y, 0);
    }
    vec2 t1 = at(6.6f, 3.4f);
    if (gtamsAside(&t1.x, &t1.y, .7f)) put(PR_TREE_A, t1.x, t1.y, 1.2f);
  }
  // The other stations at their real entrances (OSM railway=subway_entrance, data/gtams/metro_osm.json), each
  // the nearest spot where the building fits clear of walls, water and lanes. board: tMetroAt index.
  // A new strip adds its stations here and their name board in gtams.cpp.
  static const struct {
    int board;
    float x, z, yaw;
  } at_[] = {{0, -64, -577, .785f}, {0, 88, -481, 0}, {1, -537, 352, 0}, {1, -497, 103, 1.571f}, {2, -607, 1214, 0}, {2, -590, 1464, 0}, {3, 94, 619, 2.094f}, {3, 123, 545, 0}, {4, -4240, -722, 0}, {5, -4439, -4, .25f}, {6, -659, 1980, 0}, {6, -653, 2210, 0}};
  for (auto &s : at_)
    if (s.x >= x0 && s.x < x1 && s.z >= z0 && s.z < z1) gtamsMetroPavilion({s.x, s.z}, s.yaw, fine, tMetroAt[s.board]);
  for (int i = 0; i < GTAMS_BUSSTOPS_N; i++) {
    const GtamsBusStop &s = GTAMS_BUSSTOPS[i];
    if (s.x < x0 || s.x >= x1 || s.z < z0 || s.z >= z1) continue;
    gtamsMetroStop(s.x, s.z, s.kind, s.name, fine);
  }
}
void gtamsMetroNear(float x0, float x1, float z0, float z1) { gtamsMetro(x0, x1, z0, z1, true); }
void gtamsMetroFar(float x0, float x1, float z0, float z1) { gtamsMetro(x0, x1, z0, z1, false); }