// ---- GTAMS facade library: Amsterdam centrum house fronts (asset kit, Kit member functions) ----
// Parameterised house fronts for every street of the historic centre (shopping streets, stegen,
// squares and canal quays alike; the "canal house" is the type, not the location): spout, step, neck
// and bell gables, raised and flat cornices, a plain pitched gable, plus three generic variants (19th-
// century stucco block, early-20th-century brick block with Amsterdam School hints, narrow corner
// house). Style notes, colours and the per-district mix are in ASSETS.md, "Amsterdam centrum facades".
//
// This file only DEFINES assets. Nothing here is called by the city passes: the units' masses stay
// plain extruded blocks until a later pass calls gtamsFacadeWall() / gtamsCanalHouse() on them. The
// only caller is the dev showcase (facades_showcase in this file), which draws nothing while it is off
// (the default).
//
// Frame: every piece is drawn into a facade frame MB from facade(o, r, n): local +x runs along the
// wall from 0 to w, +y is up from the pavement, z = 0 is the wall plane and +z points to the street.
// The frame must be right-handed (r x up == n) or every detail mirrors: build it with
// gtamsFacadeFrame() / gtamsFrontRight(inward), never from the edge direction.
//
// Collision: none. A facade is decoration on an existing building mass; the stoop (about 1.9 m deep
// with its steps) is walk-through. A caller that wants it solid can add hold()-style boxes itself.
//
// Triangle budget: tools/harness/facade_tris.cpp measures every type (numbers in ASSETS.md).

enum GtamsGable : uint8_t { GG_SPOUT, GG_STEP, GG_NECK, GG_BELL, GG_RAISED, GG_CORNICE, GG_PLAIN, GG_N };
enum GtamsFacadeKind : uint8_t { GFK_CANAL, GFK_STUCCO19, GFK_BRICK20, GFK_CORNER, GFK_N };
enum GtamsGroundKind : uint8_t {
  GGR_STOOP,      // raised bel-etage: front door up a stone stoop with iron railings, cellar lights
  GGR_PLAIN,      // plain ground floor (plinth + stone fascia band) for a shopfront: shopLite(m, 0, w, G, ...)
  GGR_WAREHOUSE,  // pakhuis: loading doors up the middle bay, shuttered windows beside them
  GGR_N
};
enum GtamsFacadeDistrict : uint8_t {
  GFD_MIXED,       // anything goes, weighted to the commonest types
  GFD_GRACHTEN,    // Herengracht, Keizersgracht, Prinsengracht, Singel: neck/bell gables, cornices, stoops
  GFD_WALLEN,      // Wallen, Zeedijk, Warmoesstraat, the stegen: older, narrower, step/spout gables, shops and bars
  GFD_DAMRAK,      // Damrak, Rokin, Dam: 19th-century stucco and cornices, early-20th brick, all shops
  GFD_JORDAAN,     // modest bell/spout/plain gables, shutters, mixed shops and doors
  GFD_NIEUWMARKT,  // Nieuwmarkt, Kloveniersburgwal, Geldersekade: warehouses (spout) among step/neck gables
  GFD_BEGIJNHOF,   // Begijnhof, Spui: light stucco and brick, bell/neck gables, doors not shops
  GFD_SHOPSTREET,  // Kalverstraat, Nieuwendijk, Leidsestraat, Damstraat: old gables over shopfronts, some 19th/20th
  GFD_BELT20,      // west of the Kostverlorenvaart (De Baarsjes, Bos en Lommer): 1910-1940 brick blocks, flat tops, no gables
  GFD_N
};
struct GtamsFacadeStyle {
  uint8_t kind = GFK_CANAL;   // GtamsFacadeKind
  uint8_t gable = GG_NECK;    // GtamsGable (the stucco / brick-20 variants draw their own crown)
  uint8_t bays = 0;           // window bays across the front; 0 = from the plot width
  uint8_t ground = GGR_STOOP; // GtamsGroundKind
  uint8_t quoins = 0;         // bit 1: stone corner blocks on the left edge, bit 2: on the right edge
  bool smallPanes = true;     // 18th-century small-pane sashes (else two-light sashes)
  bool bands = true;          // stone string courses at the floor lines
  bool segmental = false;     // crown of neck/step gables: segmental (true) or triangular pediment
  Mat wallMat = M_BRICK;      // M_BRICK for brick (painted or not), M_PLAIN for stucco
  unsigned wall = 0x7c3a2a;   // brick or paint colour
  unsigned stone = 0xe2dccd;  // sandstone dressing: gable edges, ornaments, lintels, bands, cornices
  unsigned frame = 0xf3f0e8;  // window frames and sashes
  unsigned door = 0x1f3a2c;   // front door, wooden boards of spout gables, warehouse doors
  unsigned shutter = 0;       // 0 = no shutters; else the shutter colour (Jordaan, warehouses)
  float groundH = 3.9f;       // ground floor / bel-etage storey height, 3.6..4.4
  float floorH = 3.1f;        // upper storey height target, 2.8..3.4 (rounded to fit wallH)
  float gableK = .95f;        // gable height as a share of the plot width
};
// One house-width piece of a building wall, ready for gtamsFacadeFrame().
struct GtamsFacadePlot {
  vec3 o, r, n;  // frame origin (left end seen from the street, at the pavement), right vector, street normal
  float w;       // plot width along r
  unsigned seed;
};
// How far the facade plane stands out from the mass wall: in front of the mass's own M_FACADE overlay
// (which sits 0.04 m out), so the two never z-fight.
static constexpr float GTAMS_FACADE_OUT = .06f;

// ---- small geometry helpers, all in facade-frame space ----
// Rectangle on the plane z facing +z (the street), or facing -z (back of a gable) when back is set.
static void gfRect(MB &m, float x0, float y0, float x1, float y1, float z, bool back = false) {
  if (x1 - x0 < .004f || y1 - y0 < .004f) return;
  if (back)
    m.quad({x1, y0, z}, {x0, y0, z}, {x0, y1, z}, {x1, y1, z});
  else
    m.quad({x0, y0, z}, {x1, y0, z}, {x1, y1, z}, {x0, y1, z});
}
// Triangle on the plane z; winding is fixed up so it always faces +z (or -z with back).
static void gfTri(MB &m, vec2 a, vec2 b, vec2 c, float z, bool back = false) {
  float cz = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
  if (fabsf(cz) < 1e-6f) return;
  if ((cz < 0) != back) std::swap(b, c);
  vec3 n{0, 0, back ? -1.f : 1.f};
  uint32_t i = m.vert({a.x, a.y, z}, n, {back ? -a.x : a.x, a.y});
  m.vert({b.x, b.y, z}, n, {back ? -b.x : b.x, b.y});
  m.vert({c.x, c.y, z}, n, {back ? -c.x : c.x, c.y});
  m.tri(i, i + 1, i + 2);
}
// Convex polygon (any winding) as a fan.
static void gfFan(MB &m, const vec2 *p, int n, float z, bool back = false) {
  for (int i = 1; i + 1 < n; i++) gfTri(m, p[0], p[i], p[i + 1], z, back);
}
// Front and back of a convex gable piece: the back faces the roof behind the gable.
static void gfSlab(MB &m, const vec2 *p, int n, float zb) {
  gfFan(m, p, n, 0);
  gfFan(m, p, n, zb, true);
}
// Side face of a slab along the outline segment p -> q, from the back plane zb to z1, facing away
// from `inside` (any point inside the outline).
static void gfEdge(MB &m, vec2 p, vec2 q, vec2 inside, float zb, float z1 = 0) {
  vec3 a{p.x, p.y, zb}, b{q.x, q.y, zb}, c{q.x, q.y, z1}, d{p.x, p.y, z1};
  vec3 nn = cross(b - a, c - a);
  vec2 mid = (p + q) * .5f;
  if (nn.x * (inside.x - mid.x) + nn.y * (inside.y - mid.y) > 0)
    m.quad(b, a, d, c);
  else
    m.quad(a, b, c, d);
}
// A dressing band along the outline segment p -> q, `wd` wide toward `inside`, standing out to z1:
// the street face plus its outer edge face.
static void gfBand(MB &m, vec2 p, vec2 q, float wd, vec2 inside, float zb, float z1) {
  vec2 d = q - p;
  float L = len(d);
  if (L < .02f) return;
  vec2 o = vec2{-d.y, d.x} * (wd / L), mid = (p + q) * .5f;
  if (o.x * (inside.x - mid.x) + o.y * (inside.y - mid.y) < 0) o = o * -1.f;
  vec2 po = p + o, qo = q + o;
  gfTri(m, p, q, qo, z1);
  gfTri(m, p, qo, po, z1);
  gfEdge(m, p, q, inside, zb, z1);
}
static unsigned gfHash(unsigned a, unsigned b) {
  unsigned h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u + (a << 6) + (a >> 2));
  h ^= h >> 15;
  h *= 0x2C1B3C6Du;
  h ^= h >> 12;
  return h;
}

// ---- openings ----
// One window: glass, frame, glazing bars, stone sill and lintel. (x, y) bottom-left, ww x wh.
// Far: the glass alone. M_WINDOW draws a room behind the glass and lights it at night; its uv is laid
// out the way windowAt() does it (3.1 m bays, 0.9 m sill) so the shader sees a normal opening.
void gfWindow(MB &m, float x, float y, float ww, float wh, const GtamsFacadeStyle &st, bool fine, int bay, unsigned hash,
              bool shutters = false, bool lintel = true) {
  m.st = S(0xffffff, M_WINDOW, .1f);
  float u0 = bay * 3.1f + (3.1f - ww) * .5f + (hash % 97) * 31.f;
  m.quadUV({x, y, .02f}, {x + ww, y, .02f}, {x + ww, y + wh, .02f}, {x, y + wh, .02f}, {u0, .9f, u0 + ww, .9f + std::min(wh, 1.8f)});
  if (!fine) return;
  const float t = .075f, b = .035f, zf = .05f;
  m.st = S(st.frame, M_PLAIN, .5f);
  gfRect(m, x, y, x + t, y + wh, zf);
  gfRect(m, x + ww - t, y, x + ww, y + wh, zf);
  gfRect(m, x + t, y + wh - t, x + ww - t, y + wh, zf);
  gfRect(m, x + t, y, x + ww - t, y + t, zf);
  // meeting rail of the sash, and glazing bars
  float my = y + wh * .52f;
  gfRect(m, x + t, my - .04f, x + ww - t, my + .03f, zf - .005f);
  if (ww > .7f) gfRect(m, x + ww * .5f - b * .5f, y + t, x + ww * .5f + b * .5f, y + wh - t, zf - .01f);
  if (st.smallPanes) {
    gfRect(m, x + t, y + wh * .77f - b * .5f, x + ww - t, y + wh * .77f + b * .5f, zf - .01f);
    gfRect(m, x + t, y + wh * .27f - b * .5f, x + ww - t, y + wh * .27f + b * .5f, zf - .01f);
  }
  // stone sill (front and top), lintel strip above
  m.st = S(st.stone, M_STONE, .8f, 0, .3f);
  m.bbox({x - .07f, y - .09f, 0}, {x + ww + .07f, y, .11f}, 16 | 4 | 1 | 2);
  if (lintel) gfRect(m, x - .09f, y + wh, x + ww + .09f, y + wh + .17f, .03f);
  if (shutters && st.shutter) {
    m.st = S(st.shutter, M_PAINT, .6f);
    float sw = ww * .5f;
    gfRect(m, x - sw - .02f, y, x - .02f, y + wh, .04f);
    gfRect(m, x + ww + .02f, y, x + ww + sw + .02f, y + wh, .04f);
  }
}
// A door leaf with a fanlight over it and a stone surround; y is its sill.
void gfDoor(MB &m, float x, float y, float dw, float dh, const GtamsFacadeStyle &st, bool fine, unsigned hash) {
  const float fl = fine ? .55f : 0;  // fanlight height
  m.st = S(st.door, M_PAINT, .45f);
  gfRect(m, x, y, x + dw, y + dh - fl, .03f);
  if (!fine) return;
  m.st = S(0xffffff, M_WINDOW, .1f);
  float u0 = (hash % 89) * 31.f;
  m.quadUV({x + .06f, y + dh - fl + .06f, .025f}, {x + dw - .06f, y + dh - fl + .06f, .025f}, {x + dw - .06f, y + dh - .06f, .025f},
           {x + .06f, y + dh - .06f, .025f}, {u0, .9f, u0 + dw, .9f + fl});
  m.st = S(st.frame, M_PLAIN, .5f);
  gfRect(m, x, y + dh - fl - .03f, x + dw, y + dh - fl + .06f, .05f);
  gfRect(m, x + dw * .5f - .02f, y + dh - fl + .06f, x + dw * .5f + .02f, y + dh, .045f);
  // two raised panels on the leaf
  m.st = S(rgb(st.door) * 1.25f, M_PAINT, .45f);
  gfRect(m, x + .14f, y + .25f, x + dw * .5f - .07f, y + dh - fl - .25f, .045f);
  gfRect(m, x + dw * .5f + .07f, y + .25f, x + dw - .14f, y + dh - fl - .25f, .045f);
  // stone surround and a little cornice over the door
  m.st = S(st.stone, M_STONE, .8f, 0, .3f);
  gfRect(m, x - .2f, y, x, y + dh, .06f);
  gfRect(m, x + dw, y, x + dw + .2f, y + dh, .06f);
  m.bbox({x - .3f, y + dh, 0}, {x + dw + .3f, y + dh + .22f, .16f}, 16 | 1 | 2);
}

// ---- cornices ----
// A moulded cornice across x0..x1 whose top is y: frieze, bed moulding and projecting corona.
void gfCornice(MB &m, float x0, float x1, float y, float depth, const GtamsFacadeStyle &st, bool fine, bool consoles = false) {
  m.st = S(st.stone, st.wallMat == M_PLAIN ? M_PLAIN : M_STONE, .75f, 0, .3f);
  if (!fine) {
    m.bbox({x0 - .1f, y - .35f, 0}, {x1 + .1f, y, depth}, 16 | 1 | 2);
    return;
  }
  gfRect(m, x0, y - .75f, x1, y - .4f, .03f);                                    // frieze
  m.bbox({x0 - .04f, y - .4f, 0}, {x1 + .04f, y - .26f, depth * .45f}, 16 | 8);  // bed moulding (no top)
  m.bbox({x0 - .12f, y - .26f, 0}, {x1 + .12f, y, depth}, 16);                   // corona
  if (consoles) {
    int n = std::max(2, (int)((x1 - x0) / 1.4f) + 1);
    for (int i = 0; i < n; i++) {
      float cx = x0 + .25f + (x1 - x0 - .5f) * i / (n - 1);
      m.bbox({cx - .09f, y - .72f, 0}, {cx + .09f, y - .26f, depth * .8f}, 16 | 8 | 4);
    }
  }
}
// The hoist beam (hijsbalk) under the roof ridge, with its hook.
void gfHoist(MB &m, float cx, float y, bool fine) {
  m.st = S(0x2a2420, M_WOOD, .8f);
  m.bbox({cx - .09f, y - .12f, 0}, {cx + .09f, y + .12f, fine ? .95f : .8f}, fine ? 16 : 16 | 4 | 1 | 2);
  if (!fine) return;
  m.st = S(0x2a2c2c, M_METAL, .5f);
  m.cyl({cx, y - .12f, .82f}, {cx, y - .5f, .82f}, .022f, .022f, 4, false);
}

// ---- gables: everything above wallH ----
// Draws the crown of one house between x 0..w above the eaves line yb. The gable is a slab .32 m
// thick standing on the front edge of the roof; its back is drawn so it reads from behind too.
void gfGable(MB &m, float w, float yb, const GtamsFacadeStyle &st, bool fine, unsigned seed) {
  const float T = .32f, zb = -T;
  const Finish wallF = S(st.wall, st.wallMat, .9f, 0, .5f), stoneF = S(st.stone, M_STONE, .78f, 0, .3f), woodF = S(st.door, M_PAINT, .6f);
  const float cx = w * .5f;
  const float gH = std::max(2.4f, std::min(9.f, st.gableK * w));
  const int bayHash = (int)(seed % 7);
  // stone band at the foot of every gable (the cornice types draw their own cornice instead)
  auto footBand = [&]() {
    m.st = stoneF;
    if (fine)
      m.bbox({-.02f, yb - .16f, 0}, {w + .02f, yb + .04f, .1f}, 16 | 4);
    else
      gfRect(m, 0, yb - .16f, w, yb + .04f, .04f);
  };
  // the attic window (or loading hatch) and the hoist beam, on the axis of the gable
  auto attic = [&](float y0, float hgt, float wid, bool hatch, float beamY) {
    if (hatch) {
      m.st = woodF;
      gfRect(m, cx - wid * .5f, y0, cx + wid * .5f, y0 + hgt, .03f);
      if (fine) {
        m.st = stoneF;
        gfRect(m, cx - wid * .5f - .12f, y0 + hgt, cx + wid * .5f + .12f, y0 + hgt + .14f, .04f);
        m.st = S(rgb(st.door) * .7f, M_PAINT, .6f);
        gfRect(m, cx - .02f, y0 + .05f, cx + .02f, y0 + hgt - .05f, .04f);
      }
    } else
      gfWindow(m, cx - wid * .5f, y0, wid, hgt, st, fine, bayHash, seed, false, true);
    gfHoist(m, cx, beamY, fine);
  };
  switch (st.gable) {
    case GG_SPOUT: {  // tuitgevel: a pointed brick tuit between sloping wooden shoulder boards
      const float sw = w * .28f, ys = yb + gH * .42f, yn = yb + gH * .84f, yt = yb + gH;
      vec2 mid[5] = {{sw, yb}, {w - sw, yb}, {w - sw, yn}, {cx, yt}, {sw, yn}};
      m.st = wallF;
      gfSlab(m, mid, 5, zb);
      vec2 L[3] = {{0, yb}, {sw, yb}, {sw, ys}}, R[3] = {{w - sw, yb}, {w, yb}, {w - sw, ys}};
      m.st = woodF;
      gfSlab(m, L, 3, zb);
      gfSlab(m, R, 3, zb);
      if (fine) {
        const vec2 in{cx, yb + gH * .3f};
        gfEdge(m, L[0], L[2], L[1], zb);
        gfEdge(m, R[1], R[2], R[0], zb);
        m.st = wallF;
        gfEdge(m, mid[1], mid[2], in, zb);
        gfEdge(m, mid[4], mid[0], in, zb);
        m.st = stoneF;
        gfBand(m, mid[2], mid[3], .14f, in, zb, .07f);
        gfBand(m, mid[3], mid[4], .14f, in, zb, .07f);
        m.bbox({cx - .1f, yt - .05f, -.2f}, {cx + .1f, yt + .35f, .1f}, 4);  // finial
      }
      footBand();
      attic(yb + gH * .18f, std::min(1.9f, gH * .42f), std::min(1.1f, w * .2f), true, yb + gH * .76f);
    } break;
    case GG_STEP: {  // trapgevel: stepped brick gable, stone treads and banding (speklagen)
      const int s = w < 5.4f ? 2 : 3;
      const float topHW = std::max(.55f, w * .16f), dx = (cx - topHW) / s, sh = gH / (s + 1.4f);
      for (int i = 0; i <= s; i++) {
        float xa = i * dx, xb = w - i * dx, ya = yb + i * sh, yc = ya + sh;
        m.st = wallF;
        vec2 q[4] = {{xa, ya}, {xb, ya}, {xb, yc}, {xa, yc}};
        gfSlab(m, q, 4, zb);
        if (fine) {
          gfEdge(m, q[0], q[3], {cx, ya + .1f}, zb);
          gfEdge(m, q[1], q[2], {cx, ya + .1f}, zb);
          m.st = stoneF;
          gfRect(m, xa, ya + sh * .45f, xb, ya + sh * .58f, .02f);  // speklaag
          if (i < s) {                                              // the tread of this step, both sides
            m.bbox({xa - .05f, yc - .02f, zb - .04f}, {xa + dx, yc + .12f, .1f}, 4);
            m.bbox({xb - dx, yc - .02f, zb - .04f}, {xb + .05f, yc + .12f, .1f}, 4);
          }
        }
      }
      // crown: a pediment over the top step
      const float ya = yb + (s + 1) * sh, x0 = cx - topHW - .12f, x1 = cx + topHW + .12f;
      m.st = stoneF;
      if (st.segmental) {
        vec2 a[6];
        a[0] = {cx, ya};
        for (int k = 0; k < 5; k++) {
          float th = PI * k / 4;
          a[k + 1] = {cx + cosf(th) * (topHW + .12f), ya + sinf(th) * sh * .4f};
        }
        gfSlab(m, a, 6, zb);
      } else {
        vec2 a[3] = {{x0, ya}, {x1, ya}, {cx, ya + sh * .4f}};
        gfSlab(m, a, 3, zb);
      }
      if (fine) m.bbox({x0 - .02f, ya - .04f, zb - .02f}, {x1 + .02f, ya + .1f, .12f}, 4);
      footBand();
      attic(yb + sh * .35f, std::min(1.5f, sh * 1.3f), std::min(1.f, w * .18f), false, yb + (s + .55f) * sh);
    } break;
    case GG_NECK:    // halsgevel: a tall neck between sandstone claw pieces (klauwstukken), pediment on top
    case GG_BELL: {  // klokgevel: a bell-curved outline framed in stone, a segmental cap
      const bool bell = st.gable == GG_BELL;
      const float capH = gH * .14f, bodyH = gH - capH, yc = yb + bodyH;
      const float nhw = std::max(.95f, w * .23f);  // half the neck / cap width
      if (!bell) {
        const float n0 = cx - nhw, n1 = cx + nhw, ch = bodyH * .5f;
        m.st = wallF;
        vec2 nk[4] = {{n0, yb}, {n1, yb}, {n1, yc}, {n0, yc}};
        gfSlab(m, nk, 4, zb);
        // claw pieces: a quarter fan from the neck foot out to the eaves
        const int seg = fine ? 4 : 2;
        m.st = stoneF;
        for (int side = 0; side < 2; side++) {
          vec2 c = side ? vec2{n1, yb} : vec2{n0, yb};
          float rx = side ? w - n1 : n0;
          vec2 prev = side ? vec2{w, yb} : vec2{0, yb};
          for (int k = 1; k <= seg; k++) {
            float th = (PI * .5f) * k / seg;
            vec2 p = side ? vec2{n1 + rx * cosf(th), yb + ch * sinf(th)} : vec2{n0 - rx * cosf(th), yb + ch * sinf(th)};
            gfTri(m, c, prev, p, .03f);
            gfTri(m, c, prev, p, zb, true);
            if (fine) gfEdge(m, prev, p, c, zb, .03f);
            prev = p;
          }
        }
        if (fine) {
          m.st = wallF;
          gfEdge(m, nk[1], nk[2], {cx, yb + .1f}, zb);
          gfEdge(m, nk[0], nk[3], {cx, yb + .1f}, zb);
          m.st = stoneF;
          gfRect(m, n0, yb + ch, n0 + .16f, yc, .04f);  // pilaster strips on the neck
          gfRect(m, n1 - .16f, yb + ch, n1, yc, .04f);
        }
      } else {
        // bell outline: near-vertical at the eaves, sweeping in, near-vertical under the cap
        const int k = fine ? 5 : 3;
        auto hw = [&](float t) {
          float s = t * t * (3 - 2 * t);
          return nhw + (cx - nhw) * (1 - s);
        };
        for (int i = 0; i < k; i++) {
          float t0 = (float)i / k, t1 = (float)(i + 1) / k, y0 = yb + bodyH * t0, y1 = yb + bodyH * t1;
          vec2 q[4] = {{cx - hw(t0), y0}, {cx + hw(t0), y0}, {cx + hw(t1), y1}, {cx - hw(t1), y1}};
          m.st = wallF;
          gfSlab(m, q, 4, zb);
          if (fine) {
            m.st = stoneF;  // white stone frame following the bell
            gfBand(m, q[1], q[2], .18f, {cx, y0}, zb, .06f);
            gfBand(m, q[3], q[0], .18f, {cx, y0}, zb, .06f);
          }
        }
      }
      // crown over the neck / bell
      m.st = stoneF;
      const float px0 = cx - nhw - .14f, px1 = cx + nhw + .14f;
      if (fine) m.bbox({px0, yc - .05f, zb - .02f}, {px1, yc + .12f, .12f}, 4);
      if (bell || st.segmental) {
        vec2 a[8];
        const int n = fine ? 7 : 4;
        a[0] = {cx, yc + .12f};
        for (int i = 0; i < n; i++) {
          float th = PI * i / (n - 1);
          a[i + 1] = {cx + cosf(th) * (nhw + .14f), yc + .12f + sinf(th) * capH};
        }
        gfSlab(m, a, n + 1, zb);
      } else {
        vec2 a[3] = {{px0, yc + .12f}, {px1, yc + .12f}, {cx, yc + .12f + capH}};
        gfSlab(m, a, 3, zb);
      }
      if (fine) m.bbox({cx - .09f, yc + .1f + capH, -.12f}, {cx + .09f, yc + .5f + capH, .08f}, 4);  // vase / finial
      footBand();
      attic(yb + bodyH * .2f, std::min(1.6f, bodyH * .42f), std::min(1.05f, nhw * 1.1f), false, yb + bodyH * .86f);
    } break;
    case GG_RAISED: {  // verhoogde lijstgevel: cornice with a raised central attic
      gfCornice(m, 0, w, yb + .2f, .55f, st, fine);
      const float aw = std::max(1.6f, w * .42f), a0 = cx - aw * .5f, a1 = cx + aw * .5f, ah = std::min(1.9f, gH * .36f);
      m.st = st.wallMat == M_PLAIN ? S(st.wall, M_PLAIN, .85f) : wallF;
      vec2 q[4] = {{a0, yb + .2f}, {a1, yb + .2f}, {a1, yb + .2f + ah}, {a0, yb + .2f + ah}};
      gfSlab(m, q, 4, zb);
      if (fine) {
        gfEdge(m, q[1], q[2], {cx, yb + 1}, zb);
        gfEdge(m, q[0], q[3], {cx, yb + 1}, zb);
      }
      gfCornice(m, a0, a1, yb + .2f + ah + .22f, .3f, st, fine);
      m.st = stoneF;
      vec2 cr[3] = {{a0 + .1f, yb + .42f + ah}, {a1 - .1f, yb + .42f + ah}, {cx, yb + .42f + ah + .55f}};
      gfSlab(m, cr, 3, zb);
      // the hoist door in the attic, beam above it
      m.st = woodF;
      gfRect(m, cx - .4f, yb + .3f, cx + .4f, yb + .2f + ah * .62f, .03f);
      gfHoist(m, cx, yb + .2f + ah * .8f, fine);
    } break;
    case GG_CORNICE: {  // lijstgevel: a flat top behind a heavy moulded cornice with consoles
      gfCornice(m, 0, w, yb + .3f, .65f, st, fine, true);
      gfHoist(m, cx, yb - .55f, fine);
    } break;
    default: {  // GG_PLAIN: a modest pitched gable with wooden barge boards
      const float yt = yb + std::min(gH * .62f, w * .5f);
      vec2 t[3] = {{0, yb}, {w, yb}, {cx, yt}};
      const vec2 in{cx, yb + .3f};
      m.st = wallF;
      gfSlab(m, t, 3, zb);
      if (fine) {
        m.st = woodF;
        gfBand(m, t[1], t[2], .16f, in, zb, .08f);
        gfBand(m, t[2], t[0], .16f, in, zb, .08f);
      }
      footBand();
      attic(yb + (yt - yb) * .18f, std::min(1.2f, (yt - yb) * .4f), std::min(.9f, w * .16f), false, yb + (yt - yb) * .72f);
    } break;
  }
}

// ---- the house ----
// One house front (any centrum street, canal or not) into a facade frame: x 0..w along the wall,
// y up from the pavement, z = 0 the wall plane, +z toward the street. wallH is the eaves / cornice
// line (use the mass height); the gable rises above it. fine: near detail; !fine: far silhouette.
void gtamsCanalHouse(MB &m, float w, float wallH, const GtamsFacadeStyle &st, unsigned seed, bool fine) {
  if (w < 2.f || wallH < 3.f) return;
  const bool stucco = st.kind == GFK_STUCCO19, b20 = st.kind == GFK_BRICK20;
  const Finish wallF = S(st.wall, st.wallMat, .9f, 0, .5f), stoneF = S(st.stone, M_STONE, .8f, 0, .3f);
  // storeys: a taller ground floor, then whole upper floors fitted under the eaves
  const float G = std::min(st.groundH, std::max(2.8f, wallH * .55f));
  const float upper = wallH - G - (st.gable == GG_CORNICE || st.gable == GG_RAISED || stucco || b20 ? .75f : .2f);
  const int nUp = upper >= 2.6f ? std::max(1, (int)floorf(upper / st.floorH + .35f)) : 0;
  const float F = nUp ? upper / nUp : 0;
  // bays
  int bays = st.bays ? st.bays
             : stucco ? std::max(2, std::min(8, (int)roundf(w / 1.75f)))
             : b20    ? std::max(2, std::min(6, (int)roundf(w / 2.3f)))
                      : std::max(2, std::min(4, (int)roundf(w / 1.95f)));
  if (st.kind == GFK_CORNER) bays = std::max(1, std::min(2, (int)(w / 2.2f)));
  const float qL = st.quoins & 1 ? .45f : 0, qR = st.quoins & 2 ? .45f : 0, iw = w - qL - qR, bw = iw / bays;
  auto bayX = [&](int i) { return qL + bw * (i + .5f); };
  const float ww = std::max(.75f, std::min(b20 ? 1.9f : 1.45f, bw * (b20 ? .68f : .56f)));

  // the wall itself: one quad; everything else is mounted in front of it
  m.st = wallF;
  gfRect(m, 0, 0, w, wallH, 0);

  // ---- ground floor ----
  const int doorBay = bays == 1 ? 0 : (seed >> 3) & 1 ? bays - 1 : 0;
  if (st.ground == GGR_STOOP) {
    const float sH = std::min(1.05f, G * .25f), dw = std::min(1.15f, bw * .72f), dx = bayX(doorBay) - dw * .5f,
                dh = std::min(G - sH - .45f, 2.75f);
    m.st = S(0x5f625f, M_STONE, .8f, 0, .6f);  // hardstone plinth
    gfRect(m, 0, 0, w, sH * .8f, .015f);
    gfDoor(m, dx, sH, dw, dh, st, fine, seed);
    // the stoop: a landing at bel-etage level, steps down to the pavement, iron railings
    m.st = S(0x6a6c6a, M_STONE, .8f, 0, .5f);
    const float x0 = dx - .3f, x1 = dx + dw + .3f;
    if (fine) {
      m.bbox({x0, 0, 0}, {x1, sH, .9f}, 16 | 4);
      for (int k = 1; k < 4; k++) m.bbox({x0 + .05f, 0, .62f + k * .28f}, {x1 - .05f, sH * (1 - k / 4.f), .9f + k * .28f}, 16 | 4);
      m.st = S(0x18201c, M_METAL, .45f);
      for (float sx : {x0 + .04f, x1 - .04f}) {
        m.cyl({sx, sH + .9f, .1f}, {sx, sH + .9f, .85f}, .022f, .022f, 4, false);
        m.cyl({sx, sH + .9f, .85f}, {sx, .9f, 1.85f}, .022f, .022f, 4, false);
        m.cyl({sx, 0, 1.85f}, {sx, .95f, 1.85f}, .03f, .03f, 4, false);
      }
    } else
      m.bbox({x0, 0, 0}, {x1, sH, 1.5f}, 16 | 4 | 1 | 2);
    // bel-etage windows in the other bays, cellar lights under them
    for (int i = 0; i < bays; i++) {
      if (i == doorBay) continue;
      const float wx = bayX(i) - ww * .5f, wy = sH + .55f, wh = std::min(G - wy - .4f, 2.4f);
      gfWindow(m, wx, wy, ww, wh, st, fine, i, seed + i, st.shutter != 0);
      if (fine && sH > .6f) {
        m.st = S(0xffffff, M_WINDOW, .1f);
        gfRect(m, wx + .1f, .12f, wx + ww - .1f, sH - .12f, .02f);
        m.st = S(0x18201c, M_METAL, .45f);
        for (int b = 1; b < 4; b++) gfRect(m, wx + .1f + (ww - .2f) * b / 4 - .015f, .12f, wx + .1f + (ww - .2f) * b / 4 + .015f, sH - .12f, .03f);
      }
    }
  } else if (st.ground == GGR_PLAIN) {
    // left plain for a shopfront: shopLite(m, 0, w, G, fascia, trim, seed) fits x 0..w, y 0..G
    m.st = S(0x5f625f, M_STONE, .8f, 0, .6f);
    gfRect(m, 0, 0, w, .45f, .015f);
    m.st = stoneF;
    if (fine)
      m.bbox({0, G - .3f, 0}, {w, G, .14f}, 16 | 1 | 2);
    else
      gfRect(m, 0, G - .3f, w, G, .03f);
  } else {  // GGR_WAREHOUSE: big loading doors in the middle, shuttered windows either side
    const int mid = bays / 2;
    const float dw = std::min(1.8f, bw * .8f), dx = bayX(mid) - dw * .5f, dt = std::min(G - .4f, 3.f);
    m.st = S(st.door, M_PAINT, .6f);
    gfRect(m, dx, 0, dx + dw, dt, .03f);
    if (fine) {
      m.st = S(rgb(st.door) * .7f, M_PAINT, .6f);
      gfRect(m, dx + dw * .5f - .025f, .05f, dx + dw * .5f + .025f, dt - .05f, .04f);
      m.st = stoneF;
      gfRect(m, dx - .14f, dt, dx + dw + .14f, dt + .18f, .04f);
    }
    for (int i = 0; i < bays; i++) {
      if (i == mid) continue;
      gfWindow(m, bayX(i) - ww * .5f, .9f, ww, std::min(G - 1.4f, 1.9f), st, fine, i, seed + i, true);
    }
  }

  // ---- upper floors ----
  for (int f = 0; f < nUp; f++) {
    const float y = G + f * F;
    if (fine && (st.bands || stucco) && f > 0) {
      m.st = stucco ? S(st.stone, M_PLAIN, .8f) : stoneF;
      m.bbox({0, y - .07f, 0}, {w, y + .07f, .06f}, 16 | 4 | 1 | 2);
    }
    if (fine && b20 && f > 0) {  // darker brick bands at the sill lines
      m.st = S(rgb(st.wall) * .72f, M_BRICK, .9f);
      gfRect(m, 0, y + F * .1f, w, y + F * .2f, .015f);
    }
    const float wh = std::min(F - .75f, F * (f == 0 ? .66f : .6f)), wy = y + std::min(.8f, F * .24f);
    for (int i = 0; i < bays; i++) {
      const float wx = bayX(i) - ww * .5f;
      if (st.ground == GGR_WAREHOUSE && i == bays / 2) {  // stacked loading doors (luiken)
        const float top = y + std::min(F - .35f, 2.2f);
        m.st = S(st.door, M_PAINT, .6f);
        gfRect(m, wx, y + .25f, wx + ww, top, .03f);
        if (fine) {
          m.st = stoneF;
          gfRect(m, wx - .1f, top, wx + ww + .1f, top + .15f, .04f);
          m.st = S(rgb(st.door) * .7f, M_PAINT, .6f);
          gfRect(m, wx + ww * .5f - .025f, y + .3f, wx + ww * .5f + .025f, top - .05f, .04f);
        }
        continue;
      }
      gfWindow(m, wx, wy, ww, wh, st, fine, i, seed * 7 + f * 13 + i, st.shutter != 0 && (f == 0 || st.ground == GGR_WAREHOUSE), !stucco);
      if (fine && stucco) {  // architraves, and pediments over the piano-nobile windows
        m.st = S(st.stone, M_PLAIN, .75f);
        gfRect(m, wx - .14f, wy, wx, wy + wh, .04f);
        gfRect(m, wx + ww, wy, wx + ww + .14f, wy + wh, .04f);
        m.bbox({wx - .22f, wy + wh, 0}, {wx + ww + .22f, wy + wh + .16f, .12f}, 16 | 1 | 2);
        if (f == 0) gfTri(m, {wx - .25f, wy + wh + .16f}, {wx + ww + .25f, wy + wh + .16f}, {wx + ww * .5f, wy + wh + .5f}, .1f);
      }
    }
  }
  // an oriel (erker) on the early-20th-century block, floors 1-2, middle
  if (b20 && fine && nUp >= 2 && w >= 7.5f) {
    const float ox0 = w * .5f - 1.3f, ox1 = w * .5f + 1.3f, oy0 = G + .1f, oy1 = G + 2 * F - .2f, od = .7f;
    m.st = wallF;
    m.bbox({ox0, oy0, 0}, {ox1, oy1, od}, 16);
    m.st = S(0xffffff, M_WINDOW, .1f);
    for (int f = 0; f < 2; f++) {
      float a = G + f * F + .7f, b = a + F * .55f;
      m.quadUV({ox0 + .2f, a, od + .01f}, {ox1 - .2f, a, od + .01f}, {ox1 - .2f, b, od + .01f}, {ox0 + .2f, b, od + .01f},
               {f * 3.1f, .9f, f * 3.1f + 2.2f, .9f + (b - a)});
    }
    m.st = stoneF;
    m.bbox({ox0 - .08f, oy1, -.02f}, {ox1 + .08f, oy1 + .14f, od + .1f}, 16 | 4);
  }
  // quoins: alternating long and short stone blocks up the house corner(s)
  if (fine && st.quoins) {
    m.st = stoneF;
    for (int side = 0; side < 2; side++) {
      if (!(st.quoins & (1 << side))) continue;
      int k = 0;
      for (float y = .5f; y + .3f < wallH; y += .6f, k++) {
        const float lw = k & 1 ? .6f : .4f, a = side ? w - lw : 0, b = side ? w : lw;
        gfRect(m, a, y, b, y + .3f, .025f);
      }
    }
  }

  // ---- crown ----
  if (stucco) {
    gfCornice(m, 0, w, wallH + .25f, .7f, st, fine, true);
    m.st = S(st.wall, M_PLAIN, .85f);  // low parapet behind the cornice
    vec2 q[4] = {{0, wallH + .25f}, {w, wallH + .25f}, {w, wallH + .85f}, {0, wallH + .85f}};
    gfSlab(m, q, 4, -.3f);
    if (st.gable == GG_RAISED) {  // a raised attic over the middle
      const float aw = std::max(2.f, w * .3f), a0 = w * .5f - aw * .5f, a1 = w * .5f + aw * .5f;
      vec2 a[4] = {{a0, wallH + .85f}, {a1, wallH + .85f}, {a1, wallH + 2.f}, {a0, wallH + 2.f}};
      gfSlab(m, a, 4, -.3f);
      gfCornice(m, a0, a1, wallH + 2.25f, .35f, st, fine);
      m.st = S(st.stone, M_PLAIN, .75f);
      vec2 p[3] = {{a0, wallH + 2.25f}, {a1, wallH + 2.25f}, {w * .5f, wallH + 2.9f}};
      gfSlab(m, p, 3, -.3f);
    }
  } else if (b20) {  // brick parapet with a rounded rise over the middle (Amsterdam School hint)
    m.st = stoneF;
    if (fine)
      m.bbox({-.02f, wallH - .15f, 0}, {w + .02f, wallH + .05f, .12f}, 16 | 4);
    else
      gfRect(m, 0, wallH - .15f, w, wallH + .05f, .04f);
    m.st = wallF;
    vec2 q[4] = {{0, wallH}, {w, wallH}, {w, wallH + .9f}, {0, wallH + .9f}};
    gfSlab(m, q, 4, -.3f);
    const float rw = std::min(2.2f, w * .22f);
    vec2 a[8];
    const int n = fine ? 7 : 4;
    a[0] = {w * .5f, wallH + .9f};
    for (int i = 0; i < n; i++) {
      float th = PI * i / (n - 1);
      a[i + 1] = {w * .5f + cosf(th) * rw, wallH + .9f + sinf(th) * rw * .55f};
    }
    gfSlab(m, a, n + 1, -.3f);
    if (fine) {
      m.st = stoneF;
      m.bbox({-.02f, wallH + .9f, -.32f}, {w + .02f, wallH + 1.f, .06f}, 4);
    }
  } else
    gfGable(m, w, wallH, st, fine, seed);
}

// ---- styles ----
// Deterministic style pick for one house. district: GtamsFacadeDistrict. Same seed, same house.
GtamsFacadeStyle gtamsCanalStyle(unsigned seed, int district) {
  Rng r(gfHash(seed, 0x5eedu + (unsigned)district));
  GtamsFacadeStyle st;
  const int d = district >= 0 && district < GFD_N ? district : GFD_MIXED;
  // gable weights per district: spout, step, neck, bell, raised cornice, cornice, plain
  static const uint8_t W[GFD_N][GG_N] = {
      {2, 2, 3, 3, 1, 3, 2},  // mixed
      {1, 1, 5, 4, 3, 5, 0},  // grachtengordel
      {3, 4, 3, 2, 1, 2, 2},  // wallen / zeedijk
      {0, 1, 1, 1, 3, 5, 0},  // damrak (most of it is the stucco / brick variants, below)
      {3, 1, 2, 4, 0, 2, 4},  // jordaan
      {4, 3, 3, 3, 1, 2, 2},  // nieuwmarkt
      {0, 1, 3, 4, 0, 2, 1},  // begijnhof
      {1, 2, 3, 3, 2, 4, 2},  // shopping streets
      {0, 0, 0, 0, 0, 1, 0},  // the 1910-1940 belt
  };
  int tot = 0;
  for (int i = 0; i < GG_N; i++) tot += W[d][i];
  int pick = r.i(tot);
  for (int i = 0; i < GG_N; i++) {
    if (pick < W[d][i]) {
      st.gable = (uint8_t)i;
      break;
    }
    pick -= W[d][i];
  }
  // generic variants: the Damrak and the shopping streets carry most 19th/20th-century fronts
  const float pStucco = d == GFD_BELT20 ? 0.f : d == GFD_DAMRAK ? .45f : d == GFD_SHOPSTREET ? .2f : d == GFD_GRACHTEN ? .08f : .04f;
  const float pB20 = d == GFD_BELT20 ? 1.f : d == GFD_DAMRAK ? .25f : d == GFD_SHOPSTREET ? .15f : d == GFD_JORDAAN ? .06f : .03f;
  const float q = r.f();
  st.kind = q < pStucco ? GFK_STUCCO19 : q < pStucco + pB20 ? GFK_BRICK20 : GFK_CANAL;
  // wall colour families: red-brown brick, dark brown brick, near-black paint, grey-green paint, cream stucco
  static const unsigned redBrown[] = {0x8a3f2c, 0x7c3a2a, 0x93503a, 0x9a5a40}, darkBrown[] = {0x5a3528, 0x4c2c22, 0x63402e},
                        black[] = {0x26262a, 0x1f2224, 0x2e2a28}, greyGreen[] = {0x5d6a5c, 0x6b7565, 0x4f5c55},
                        cream[] = {0xe3dccb, 0xd8cdb5, 0xece6d8, 0xc9b48a};
  static const uint8_t CW[GFD_N][5] = {{5, 3, 2, 1, 1}, {4, 3, 3, 2, 2}, {5, 3, 1, 1, 1}, {3, 2, 1, 1, 3},
                                       {5, 3, 1, 2, 1}, {5, 3, 2, 1, 1}, {3, 2, 1, 1, 4}, {4, 3, 2, 1, 2}, {4, 3, 0, 0, 0}};
  int ct = 0;
  for (int i = 0; i < 5; i++) ct += CW[d][i];
  int cp = r.i(ct), fam = 0;
  for (; fam < 4; fam++) {
    if (cp < CW[d][fam]) break;
    cp -= CW[d][fam];
  }
  switch (fam) {
    case 0: st.wall = redBrown[r.i(4)]; break;
    case 1: st.wall = darkBrown[r.i(3)]; break;
    case 2: st.wall = black[r.i(3)]; break;
    case 3: st.wall = greyGreen[r.i(3)]; break;
    default: st.wall = cream[r.i(4)]; break;
  }
  st.wallMat = fam == 4 ? M_PLAIN : M_BRICK;
  // stone: white-painted sandstone on dark and painted fronts, Bentheimer cream on bare brick
  st.stone = fam >= 2 ? 0xefebe2 : r.chance(.5f) ? 0xe2dccd : 0xd6cbb0;
  st.frame = r.chance(.85f) ? 0xf3f0e8 : 0xe6dcc0;
  static const unsigned doors[] = {0x1f3a2c, 0x16181a, 0x4a1a18, 0x1d2b3d, 0x5c3b22, 0x2c3e2a};
  st.door = doors[r.i(6)];
  st.smallPanes = r.chance(.7f);
  st.bands = r.chance(.55f);
  st.segmental = r.chance(.4f);
  st.groundH = r.r(3.6f, 4.4f);
  st.floorH = r.r(2.85f, 3.3f);
  st.gableK = st.gable == GG_STEP ? r.r(.95f, 1.2f) : st.gable == GG_SPOUT ? r.r(.95f, 1.15f) : r.r(.8f, 1.05f);
  // ground floor: stoops on the canals and in the Begijnhof, shops on the busy streets
  const float pShop = d == GFD_DAMRAK || d == GFD_SHOPSTREET ? 1.f
                      : d == GFD_WALLEN                      ? .65f
                      : d == GFD_NIEUWMARKT                  ? .5f
                      : d == GFD_MIXED                       ? .45f
                      : d == GFD_JORDAAN                     ? .4f
                                                             : .12f;
  st.ground = r.chance(pShop) ? GGR_PLAIN : GGR_STOOP;
  if (st.gable == GG_SPOUT && st.kind == GFK_CANAL && st.ground == GGR_STOOP && r.chance(d == GFD_NIEUWMARKT || d == GFD_JORDAAN ? .7f : .5f))
    st.ground = GGR_WAREHOUSE;
  st.shutter = 0;
  if (st.ground == GGR_WAREHOUSE || (d == GFD_JORDAAN && r.chance(.4f)) || r.chance(.06f)) {
    static const unsigned sh[] = {0x8a1f1a, 0x2c4a30, 0x1f2a22, 0x7a2a20};
    st.shutter = sh[r.i(4)];
  }
  if (st.kind == GFK_STUCCO19) {
    st.wall = cream[r.i(4)];
    st.wallMat = M_PLAIN;
    st.stone = 0xf0ece2;
    st.gable = r.chance(.3f) ? GG_RAISED : GG_CORNICE;
    st.floorH = r.r(3.3f, 3.7f);
    st.bands = true;
    st.smallPanes = false;
    st.shutter = 0;
    if (st.ground == GGR_WAREHOUSE) st.ground = GGR_PLAIN;
  } else if (st.kind == GFK_BRICK20) {
    static const unsigned b[] = {0x6e3428, 0x5a2e24, 0x7a4030, 0x4e3a30, 0x9a5638, 0xa8744c, 0x86482f};  // the last three: the belt's lighter brick
    st.wall = b[r.i(d == GFD_BELT20 ? 7 : 4)];
    st.wallMat = M_BRICK;
    st.stone = 0xcfc6b2;
    st.frame = r.chance(.5f) ? 0xf3f0e8 : 0x2d4436;
    st.floorH = r.r(3.1f, 3.4f);
    st.smallPanes = true;
    st.bands = false;
    st.shutter = 0;
    if (st.ground == GGR_WAREHOUSE) st.ground = GGR_PLAIN;
  }
  return st;
}
// The narrow corner-house variant, for a block end: quoins on the corner side, a shop or café below.
GtamsFacadeStyle gtamsCornerStyle(unsigned seed, int district, bool cornerOnRight) {
  GtamsFacadeStyle st = gtamsCanalStyle(seed, district);
  if (st.kind != GFK_CANAL) {  // the corner house is always an old narrow gabled house
    st.wall = 0x7c3a2a;
    st.wallMat = M_BRICK;
    st.stone = 0xe2dccd;
  }
  st.kind = GFK_CORNER;
  if (st.gable == GG_CORNICE || st.gable == GG_RAISED || st.gable == GG_STEP) st.gable = (seed & 1) ? GG_SPOUT : GG_PLAIN;
  st.quoins = cornerOnRight ? 2 : 1;
  st.ground = GGR_PLAIN;
  st.shutter = 0;
  st.bays = 0;
  return st;
}

// ---- mapping a building wall to facade frames ----
// Splits the wall edge (a, c) of a mass into house-width plots (minW..maxW wide, deterministic by
// seed) and returns how many it wrote to out (at most maxN, at most 64). inward is the unit normal
// pointing INTO the building. Frames come from gtamsFrontRight(inward), so they are right-handed for
// any footprint winding; each plot's origin is its left end seen from the street, set
// GTAMS_FACADE_OUT in front of the mass wall. A wall shorter than 2 m gives no plot; one shorter than
// minW gives a single narrow plot.
int gtamsFacadePlots(vec2 a, vec2 c, vec2 inward, unsigned seed, GtamsFacadePlot *out, int maxN, float minW = 4.f, float maxW = 9.f) const {
  if (maxN <= 0) return 0;
  const vec2 r = gtamsFrontRight(inward);
  const float sa = a.x * r.x + a.y * r.y, sc = c.x * r.x + c.y * r.y;
  const vec2 start = sa <= sc ? a : c;
  const float L = fabsf(sc - sa);
  if (L < 2.f) return 0;
  const int cap = std::min(maxN, 64);
  int n = std::max(1, (int)roundf(L / 6.2f));
  while (L / n > maxW && n < cap) n++;
  while (n > 1 && L / n < minW) n--;
  n = std::min(n, cap);
  float wt[64], wd[64];
  Rng rr(gfHash(seed, 0xfacau));
  for (int i = 0; i < n; i++) wt[i] = rr.r(.72f, 1.28f);
  for (int pass = 0; pass < 6; pass++) {
    float sum = 0;
    for (int i = 0; i < n; i++) sum += wt[i];
    bool ok = true;
    for (int i = 0; i < n; i++) {
      wd[i] = L * wt[i] / sum;
      if (n > 1 && (wd[i] < minW - 1e-3f || wd[i] > maxW + 1e-3f)) ok = false;
    }
    if (ok) break;
    for (int i = 0; i < n; i++) wt[i] = pass >= 4 ? 1.f : 1.f + (wt[i] - 1.f) * .5f;  // flatten toward even plots
  }
  const vec2 o2 = start - inward * GTAMS_FACADE_OUT;
  float s = 0;
  for (int i = 0; i < n; i++) {
    const vec2 p = o2 + r * s;
    out[i].o = {p.x, 0, p.y};
    out[i].r = {r.x, 0, r.y};
    out[i].n = {-inward.x, 0, -inward.y};
    out[i].w = wd[i];
    out[i].seed = gfHash(seed, (unsigned)i + 1);
    s += wd[i];
  }
  return n;
}
MB gtamsFacadeFrame(const GtamsFacadePlot &p) { return facade(p.o, p.r, p.n); }
// Everything for one street wall: split it into plots, pick each plot's style for the district, draw.
// Call it from the tile that owns the mass (the kit's usual rule) with the mass height as wallH.
// The two end plots of a wall that is a block corner can use gtamsCornerStyle instead.
void gtamsFacadeWall(vec2 a, vec2 c, vec2 inward, float wallH, unsigned seed, int district, bool fine) {
  GtamsFacadePlot pl[24];
  const int n = gtamsFacadePlots(a, c, inward, seed, pl, 24);
  for (int i = 0; i < n; i++) {
    MB m = gtamsFacadeFrame(pl[i]);
    const GtamsFacadeStyle st = gtamsCanalStyle(pl[i].seed, district);
    gtamsCanalHouse(m, pl[i].w, wallH, st, pl[i].seed, fine);
  }
}
