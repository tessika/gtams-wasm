// ---- Landmarks of Bos en Lommer (members of Kit): De Boomkerk, the Jeruzalemkerk, the Sint-Josephkerk, Podium Mozaïek
// and the GAK building. Each is drawn whole by the tile its middle is in. Inside a front frame (lmFront) x runs along the
// front, y is up, z points at the viewer, so the building runs back into -z. ----
void wlTri(MB &m, vec3 A, vec3 B, vec3 C, vec3 out) {
  if (dot(cross(B - A, C - A), out) > 0) m.quad(A, B, C, C);
  else m.quad(A, C, B, B);
}
// A gable roof on x0..x1, zb..zf; the ridge runs back (alongX = false) or across.
void wlGable(MB &m, float x0, float x1, float zb, float zf, float ye, float yr, bool alongX, const Finish &roof, const Finish &wall) {
  const float xm = (x0 + x1) * .5f, zm = (zb + zf) * .5f, o = .35f;
  m.st = roof;
  if (alongX) {
    ijFace(m, {x0, ye, zf + o}, {x1, ye, zf + o}, {x1, yr, zm}, {x0, yr, zm}, {0, 1, 1});
    ijFace(m, {x0, ye, zb - o}, {x1, ye, zb - o}, {x1, yr, zm}, {x0, yr, zm}, {0, 1, -1});
    m.st = wall;
    for (float x : {x0, x1}) wlTri(m, {x, ye, zb}, {x, ye, zf}, {x, yr - .1f, zm}, {x == x0 ? -1.f : 1.f, 0, 0});
  } else {
    ijFace(m, {x0 - o, ye, zb}, {x0 - o, ye, zf}, {xm, yr, zf}, {xm, yr, zb}, {-1, 1, 0});
    ijFace(m, {x1 + o, ye, zb}, {x1 + o, ye, zf}, {xm, yr, zf}, {xm, yr, zb}, {1, 1, 0});
    m.st = wall;
    for (float z : {zb, zf}) wlTri(m, {x0, ye, z}, {x1, ye, z}, {xm, yr - .1f, z}, {0, 0, z == zb ? -1.f : 1.f});
  }
}
// The whole footprint as a low block: both faces of every wall (outlines run either way), and its flat roof.
void wlBase(const GtamsMass &b, float H, const Finish &wall, const Finish &roof) {
  MB m = mb();
  m.st = wall;
  for (int i = 0; i < b.n; i++) {
    const vec2 a = b.p[i], c = b.p[(i + 1) % b.n];
    const vec3 A{a.x, 0, a.y}, B{c.x, 0, c.y}, C{c.x, H, c.y}, D{a.x, H, a.y};
    const float L = len(c - a);
    if (L < .05f) continue;
    m.quadUV(A, B, C, D, {0, 0, L, H});
    m.quadUV(B, A, D, C, {0, 0, L, H});
  }
  m.st = roof;
  lmFootCap(m, b, H, b.cx - 200, b.cx + 200, b.cz - 200, b.cz + 200);
}
// The world point of a spot in a front frame, and a frame on the side wall between two of them.
MB wlSide(MB &m, float xa, float za, float xb, float zb, float xi, float zi, float &W) { return lmFront(lmWorld(m, xa, za), lmWorld(m, xb, zb), lmWorld(m, xi, zi), 0, W); }

// Sint-Franciscus van Assisi, "De Boomkerk" (P.J. Bekkers 1911): a dark brick basilica in Romanesque dress on the Admiraal de
// Ruijterweg: tower with a stone spire on the corner of the Van Gentstraat, rose window, transept, apse with an ambulatory.
void lmBoomkerk(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  if (!lmIn({b.cx, b.cz}, x0, x1, z0, z1)) return;
  const Finish brick = S(0x6e4534, M_BRICK, .9f), slate = S(0x3d4249, M_ROOF, .6f), stone = S(0xc9bda2, M_STONE, .85f), glass = S(0x232b33, M_PLAIN, .15f),
               door = S(0x4a2f1e, M_WOOD, .7f);
  wlBase(b, 6.f, brick, slate);
  float W;
  MB m = lmFront({-3377.6f, -1144.f}, {-3398.3f, -1159.2f}, {-3370, -1170}, 0, W);  // W 25.7; the tower stands at the right-hand end
  const bool right = len(lmWorld(m, W) - vec2{-3377.6f, -1144.f}) < 1.f;
  auto X = [&](float x) { return right ? x : W - x; };  // x measured from the end away from the tower
  auto box = [&](float xa, float xb, float ya, float yb, float za, float zb) { m.bbox({std::min(X(xa), X(xb)), ya, za}, {std::max(X(xa), X(xb)), yb, zb}); };
  const float c = 10.2f, nh = 5.2f, EY = 15.f, RY = 21.5f;  // the nave's middle and half width, eaves and ridge
  m.st = brick;
  box(c - nh, c + nh, 0, EY, -39, .1f);
  box(1.2f, W - 1.2f, 0, EY, -37.5f, -28.f);  // the transept
  wlGable(m, std::min(X(c - nh), X(c + nh)), std::max(X(c - nh), X(c + nh)), -39, .1f, EY, RY, false, slate, brick);
  wlGable(m, 1.2f, W - 1.2f, -37.5f, -28.f, EY, RY - .4f, true, slate, brick);
  m.st = slate;  // lean-to roofs over the aisles
  for (float s : {-1.f, 1.f}) {
    const float xi = c + s * nh, xo = s < 0 ? .3f : W - .3f;
    ijFace(m, {X(xo), 6.f, -.2f}, {X(xo), 6.f, -28}, {X(xi), 9.4f, -28}, {X(xi), 9.4f, -.2f}, {0, 1, 0});
    m.st = brick;
    wlTri(m, {X(xo), 6, .05f}, {X(xi), 6, .05f}, {X(xi), 9.4f, .05f}, {0, 0, 1});
    m.st = slate;
  }
  // the apse and its ring
  const float ax = X(c), az = -39.f;
  m.st = brick;
  m.cyl({ax, 0, az}, {ax, 12.5f, az}, 5.f, 5.f, fine ? 16 : 10, false);
  m.st = slate;
  m.cyl({ax, 12.5f, az}, {ax, 17.8f, az}, 5.4f, .05f, fine ? 16 : 10, false);
  m.cyl({ax, 6.f, az}, {ax, 8.6f, az}, 7.8f, 5.f, fine ? 16 : 10, false);
  // the front: three doors, the rose window in its stone ring, a row of little arches under the gable
  const float fx = X(c);
  for (int k = -1; k < 2; k++) lmArch(m, fx + k * 3.1f, 0, k ? .75f : 1.05f, k ? 2.3f : 2.9f, .16f, door, stone, .22f, fine);
  m.st = stone;
  gfRect(m, fx - nh, 6.f, fx + nh, 6.3f, .16f);
  gfRect(m, fx - nh, 14.6f, fx + nh, 14.9f, .16f);
  const int RN = fine ? 16 : 10;
  for (int i = 0; i < RN; i++) {
    const float a = 2 * PI * i / RN, e = 2 * PI * (i + 1) / RN;
    const vec2 r0{fx, 10.6f}, p{fx + cosf(a) * 2.7f, 10.6f + sinf(a) * 2.7f}, q{fx + cosf(e) * 2.7f, 10.6f + sinf(e) * 2.7f};
    m.st = stone;
    gfTri(m, r0, p, q, .15f);
    m.st = glass;
    gfTri(m, r0, r0 + (p - r0) * .84f, r0 + (q - r0) * .84f, .18f);
    if (!fine || i % 2) continue;
    m.st = stone;  // spokes
    const vec2 d{cosf(a), sinf(a)}, n{-d.y * .07f, d.x * .07f};
    gfTri(m, r0 + n, r0 - n, r0 + d * 2.3f - n, .2f), gfTri(m, r0 + n, r0 + d * 2.3f - n, r0 + d * 2.3f + n, .2f);
  }
  for (int k = -2; k < 3; k++) lmArch(m, fx + k * 1.05f, 15.6f, .3f, 16.6f + (k ? 0.f : .8f) + (abs(k) == 1 ? .4f : 0.f), .16f, glass, stone, .1f, false);
  // the clerestory and the transept ends
  for (float s : {-1.f, 1.f}) {
    float w;
    MB f = wlSide(m, X(c + s * nh), .1f, X(c + s * nh), -28.f, X(c), -14, w);
    for (int k = 0; k < 6; k++)
      for (int q = -1; q < 2; q++) lmArch(f, w * (k + .5f) / 6 + q * .95f, 10.3f, .34f, 12.6f + (q ? 0.f : .6f), .05f, glass, stone, fine ? .1f : 0.f, false);
    MB t = wlSide(m, X(s < 0 ? 1.2f : W - 1.2f), -28.f, X(s < 0 ? 1.2f : W - 1.2f), -37.5f, X(c), -33, w);
    for (int q = -1; q < 2; q++) lmArch(t, w * .5f + q * 2.f, 8.f, .65f, 12.f + (q ? 0.f : 1.8f), .05f, glass, stone, .18f, false);
    MB a = wlSide(m, X(s < 0 ? 0.f : W), 0, X(s < 0 ? 0.f : W), -28.f, X(c), -14, w);
    for (int k = 0; k < 6; k++) lmArch(a, w * (k + .5f) / 6, 1.8f, .6f, 3.9f, .12f, glass, stone, .14f, false);
  }
  // the tower: sunk panels, a dwarf gallery, gables on all four sides and the spire
  const float tx = W - 3.7f, TH = 29.f, tw = 3.6f;
  m.st = brick;
  box(tx - tw, tx + tw, 0, TH, -7.1f, .2f);
  const vec3 mid{X(tx), 0, -3.45f};
  for (int e = 0; e < 4; e++) {
    const vec2 k[4] = {{-1, 1}, {1, 1}, {1, -1}, {-1, -1}};
    const vec2 A{mid.x + k[e].x * tw, mid.z + k[e].y * 3.65f}, B{mid.x + k[(e + 1) % 4].x * tw, mid.z + k[(e + 1) % 4].y * 3.65f};
    float w;
    MB f = wlSide(m, A.x, A.y, B.x, B.y, mid.x, mid.z, w);
    for (float s : {-1.f, 1.f}) {
      lmArch(f, w * .5f + s * 1.5f, 10.f, .42f, 14.5f, .05f, glass, stone, .12f, false);
      lmArch(f, w * .5f + s * 1.35f, 22.4f, .85f, 26.4f, .05f, glass, stone, .2f, fine);  // the bell chamber
    }
    f.st = stone;
    for (float y : {7.f, 17.f, 21.4f, 28.7f}) f.bbox({-.12f, y, -.1f}, {w + .12f, y + .35f, .14f});
    if (fine)
      for (int q = 0; q < 6; q++) lmArch(f, w * (q + .5f) / 6, 18.2f, .34f, 20.2f, .05f, S(0x3a2620, M_BRICK, .9f), stone, .09f, false);
    f.st = brick;
    gfTri(f, {0, TH}, {w, TH}, {w * .5f, TH + 4.6f}, .02f);
    lmArch(f, w * .5f, TH + .6f, .4f, TH + 1.9f, .05f, glass, stone, .1f, false);
    const vec3 top{mid.x, 45.f, mid.z};
    m.st = S(0x59605f, M_ROOF, .6f);
    // the spire: a steep pyramid standing on the points of the four gables
    const vec2 g0 = (A + B) * .5f;
    const vec3 gt{g0.x, TH + 4.6f, g0.y}, ca{A.x, TH, A.y}, cb{B.x, TH, B.y}, o{g0.x - mid.x, .6f, g0.y - mid.z};
    wlTri(m, ca, gt, top, o), wlTri(m, gt, cb, top, o);
  }
  m.st = S(0xd6a93c, M_METAL, .3f, 0, .9f);
  m.cyl({mid.x, 44.6f, mid.z}, {mid.x, 47.4f, mid.z}, .07f, .05f, 6, false);
  m.bbox({mid.x - .55f, 46.2f, mid.z - .05f}, {mid.x + .55f, 46.35f, mid.z + .05f});
  if (fine) gtamsCollision(b.p, b.tri, b.tn, 0, 15.f);
}

// Jeruzalemkerk (F.B. Jantzen 1929), the late Amsterdam School: stepped flat-roofed blocks of orange brick, a tall window in
// three strips between brick ribs that climb into a squat bell tower, three wooden doors on the Jan Maijenplein.
void lmJeruzalem(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  if (!lmIn({b.cx, b.cz}, x0, x1, z0, z1)) return;
  const Finish brick = S(0xb3543a, M_BRICK, .88f), dark = S(0x5b3a30, M_BRICK, .9f), roof = S(0x4a4b4c, M_ROOF, .9f), glass = S(0x232b33, M_PLAIN, .15f),
               stone = S(0xb9b2a3, M_STONE, .85f), door = S(0xa8541f, M_WOOD, .6f);
  wlBase(b, 9.5f, brick, roof);
  float W;
  MB m = lmFront({-3298.3f, 158.4f}, {-3285.9f, 154.9f}, {-3296, 142}, .05f, W);
  m.st = brick;
  m.bbox({0, 0, -24}, {W, 13.6f, 0});
  m.st = roof;
  m.bbox({.2f, 13.6f, -23.8f}, {W - .2f, 13.7f, -.2f});
  const float c = W * .5f;
  m.st = dark;  // the plinth
  m.bbox({-.08f, 0, -24.f}, {W + .08f, 1.f, .1f});
  m.st = stone;
  m.bbox({-.1f, 1.f, -24.f}, {W + .1f, 1.18f, .14f});
  m.bbox({-.08f, 13.35f, -24.1f}, {W + .08f, 13.6f, .08f});
  m.st = brick;  // the stepped middle: a low porch, the shaft, the bell tower
  m.bbox({c - 4.6f, 0, -.1f}, {c + 4.6f, 5.2f, 1.f});
  m.bbox({c - 2.9f, 5.2f, -.1f}, {c + 2.9f, 6.4f, .7f});
  m.bbox({c - 2.5f, 6.4f, -2.6f}, {c + 2.5f, 15.4f, .45f});
  m.bbox({c - 1.9f, 15.4f, -2.3f}, {c + 1.9f, 16.8f, .3f});
  for (int k = 0; k < 4; k++) {  // the ribs, through to the crown
    const float x = c + (k - 1.5f) * 1.05f;
    m.st = brick;
    m.bbox({x - .17f, 5.6f, .3f}, {x + .17f, k == 0 || k == 3 ? 17.5f : 18.3f, .78f});
    m.bbox({x - .17f, 16.f, -2.2f}, {x + .17f, k == 0 || k == 3 ? 17.5f : 18.3f, .3f});
  }
  for (int k = -1; k < 2; k++) {
    const float x = c + k * 1.05f;
    m.st = glass;
    gfRect(m, x - .35f, 7.f, x + .35f, 13.4f, .5f);
    m.st = stone;
    if (fine)
      for (float y = 7.6f; y < 13.4f; y += .62f) gfRect(m, x - .35f, y, x + .35f, y + .06f, .53f);
    m.st = stone;
    m.bbox({c + k * 3.f - 1.05f, 0, 1.f}, {c + k * 3.f + 1.05f, 3.1f, 1.08f});
    m.st = door;
    gfRect(m, c + k * 3.f - .85f, .02f, c + k * 3.f - .03f, 2.85f, 1.12f), gfRect(m, c + k * 3.f + .03f, .02f, c + k * 3.f + .85f, 2.85f, 1.12f);
    m.st = glass;
    for (float s : {-.44f, .44f}) gfRect(m, c + k * 3.f + s - .22f, 1.5f, c + k * 3.f + s + .22f, 2.5f, 1.14f);
  }
  m.st = stone;  // stone blocks either side of the shaft's head
  for (float s : {-1.f, 1.f})
    for (int k = 0; k < 4; k++) m.bbox({c + s * 2.6f - .22f, 13.6f + k * .42f, .1f}, {c + s * 2.6f + .22f, 13.8f + k * .42f, .62f});
  m.bbox({c - 5.f, 0, 1.f}, {c + 5.f, .15f, 2.2f});  // two steps
  for (float s : {-1.f, 1.f}) {  // the sides: ribs with narrow windows between them, a row of low windows below
    float w;
    MB f = wlSide(m, s < 0 ? 0 : W, 0, s < 0 ? 0 : W, -24, c, -12, w);
    for (int k = 0; k <= 12; k++) {
      const float x = w * (k + .5f) / 13.f;
      f.st = brick;
      f.bbox({x - .2f, 9.4f, -.1f}, {x + .2f, 12.9f, .32f});
      f.st = glass;
      if (k < 12) gfRect(f, x + .5f, 9.7f, x + 1.3f, 12.6f, .03f);
    }
  }
  for (int i = 0; i < b.n; i++) {  // the low block: slits in threes
    const vec2 a = b.p[i], e = b.p[(i + 1) % b.n];
    if (len(e - a) < 5.f || (a.y > 154 && e.y > 154)) continue;
    float w;
    MB f = lmFront(a, e, {-3296, 143}, 0, w);
    for (float x = 1.8f; x < w - 1.5f; x += 3.6f)
      for (int q = -1; q < 2; q++) {
        f.st = glass;
        gfRect(f, x + q * .62f - .19f, 2.6f, x + q * .62f + .19f, 7.6f, .03f);
      }
    f.st = stone;
    f.bbox({0, 9.25f, -.1f}, {w, 9.5f, .08f});
  }
  if (fine) gtamsCollision(b.p, b.tri, b.tn, 0, 13.6f);
}

// Sint-Josephkerk (G.H.M. Holt and K.P. Tholens 1952), one of the first concrete churches of the country: a basilica in grey
// panels behind a square tower with an open crown, a pergola round the forecourt. A children's play hall today.
void lmJoseph(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  if (!lmIn({b.cx, b.cz}, x0, x1, z0, z1)) return;
  const Finish conc = S(0x97907f, M_STONE, .9f), panel = S(0x857e70, M_STONE, .92f), brick = S(0x9b7a5c, M_BRICK, .9f), roof = S(0x55585a, M_ROOF, .9f),
               glass = S(0x262f36, M_PLAIN, .15f);
  wlBase(b, 6.5f, panel, roof);
  float W;
  MB m = lmFront({-3766.4f, -55.7f}, {-3765.7f, -43.6f}, {-3740, -50}, .05f, W);
  const float TD = 11.5f, TH = 24.f;
  m.st = panel;
  m.bbox({0, 0, -TD}, {W, TH - 4.f, 0});
  m.st = conc;
  auto post = [&](float x, float z, float ya, float yb, float r) { m.bbox({x - r, ya, z - r}, {x + r, yb, z + r}); };
  for (int k = 0; k <= 5; k++) {  // the open crown: posts under a ring beam
    const float x = .35f + (W - .7f) * k / 5, z = -.35f - (TD - .7f) * k / 5;
    post(x, -.35f, TH - 4.f, TH - .8f, .3f), post(x, -TD + .35f, TH - 4.f, TH - .8f, .3f);
    post(.35f, z, TH - 4.f, TH - .8f, .3f), post(W - .35f, z, TH - 4.f, TH - .8f, .3f);
  }
  m.bbox({0, TH - .8f, -.8f}, {W, TH, 0}), m.bbox({0, TH - .8f, -TD}, {W, TH, -TD + .8f});
  m.bbox({0, TH - .8f, -TD + .8f}, {.8f, TH, -.8f}), m.bbox({W - .8f, TH - .8f, -TD + .8f}, {W, TH, -.8f});
  // the nave with its clerestory, a shallow roof on it
  m.st = brick;
  m.bbox({.3f, 0, -55.f}, {W - .3f, 15.5f, -TD});
  wlGable(m, .3f, W - .3f, -55.f, -TD, 15.5f, 17.6f, false, roof, brick);
  // panels: the frame of the concrete standing proud of the walls
  for (int e = 0; e < 4; e++) {
    float w;
    MB f = e == 0   ? wlSide(m, 0, 0, W, 0, W * .5f, -5, w)
           : e == 1 ? wlSide(m, 0, 0, 0, -TD, W * .5f, -5, w)
           : e == 2 ? wlSide(m, W, 0, W, -TD, W * .5f, -5, w)
                    : wlSide(m, 0, -TD, W, -TD, W * .5f, -5, w);
    f.st = conc;
    for (float x : {.25f, w * .5f, w - .25f}) f.bbox({x - .25f, 0, -.1f}, {x + .25f, TH - 4.f, .1f});
    for (float y : {6.4f, 13.2f, 19.7f}) f.bbox({0, y, -.1f}, {w, y + .35f, .1f});
    f.st = S(0x6f695e, M_STONE, .95f);
    if (fine)
      for (float y = 1.4f; y < 19.5f; y += 1.36f) gfRect(f, .5f, y, w - .5f, y + .05f, .03f);
  }
  for (float x : {.3f, W - .3f}) {
    float w;
    MB f = wlSide(m, x, -TD, x, -55, W * .5f, -30, w);
    for (int k = 0; k < 9; k++) {
      f.st = conc;
      f.bbox({w * k / 9.f - .2f, 0, -.1f}, {w * k / 9.f + .2f, 15.5f, .22f});
      f.st = glass;
      gfRect(f, w * k / 9.f + .7f, 9.6f, w * (k + 1) / 9.f - .7f, 13.8f, .03f);
      f.st = conc;
      if (fine)
        for (int q = 1; q < 4; q++) gfRect(f, w * k / 9.f + .7f + (w / 9.f - 1.4f) * q / 4.f - .06f, 9.6f, w * k / 9.f + .7f + (w / 9.f - 1.4f) * q / 4.f + .06f, 13.8f, .08f);
    }
    f.st = conc;
    f.bbox({0, 15.1f, -.1f}, {w, 15.5f, .3f});
  }
  // the entrance under the tower and the pergola before it
  m.st = S(0x5a3a26, M_WOOD, .7f);
  gfRect(m, W * .5f - 1.8f, 0, W * .5f + 1.8f, 3.2f, .12f);
  m.st = conc;
  for (float x : {.4f, W - .4f})
    for (float z : {3.8f, 7.6f}) post(x, z, 0, 3.6f, .22f);
  for (float x : {.4f, W - .4f}) m.bbox({x - .25f, 3.6f, .1f}, {x + .25f, 4.05f, 7.9f});
  for (float z : {3.8f, 7.6f}) m.bbox({0, 3.6f, z - .25f}, {W, 4.1f, z + .25f});
  if (fine) {
    for (float x : {.4f, W - .4f})
      for (float z : {3.8f, 7.6f}) {
        const vec2 p = lmWorld(m, x, z);
        solidBox({p.x - .22f, 0, p.y - .22f}, {p.x + .22f, 3.6f, p.y + .22f}, SF_CONCRETE);
      }
    gtamsCollision(b.p, b.tri, b.tn, 0, 15.5f);
  }
}

// Podium Mozaïek, the former Pniëlkerk (B.T. Boeyinga 1954), "het Theelichtje": white concrete tiles with fields of small
// glass lozenges that let the light out in the evening.
void lmMozaiek(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  if (!lmIn({b.cx, b.cz}, x0, x1, z0, z1)) return;
  const Finish white = S(0xe6e6e1, M_PLAIN, .6f), roof = S(0x6a6e70, M_ROOF, .9f), joint = S(0xb9bbb8, M_PLAIN, .8f), blue = S(0x26344a, M_PAINT, .5f),
               glass = S(0x4a4532, M_PLAIN, .15f);
  const float H = 11.f;
  const vec2 P[] = {{-3133.5f, -838.1f}, {-3111.f, -816.9f}, {-3120.3f, -807.f}, {-3146.7f, -798.5f}, {-3156.4f, -813.8f}}, C{-3133.5f, -816.f};
  wlBase(b, H, white, roof);
  for (int e = 0; e < 5; e++) {
    float w;
    MB f = lmFront(P[e], P[(e + 1) % 5], C, .06f, w);
    f.st = white;
    gfRect(f, 0, 0, w, H, 0);
    f.st = white;
    f.bbox({-.4f, H - .02f, -.8f}, {w + .4f, H + .3f, .8f});  // the thin eaves
    f.st = joint;
    if (fine) {
      for (float y = 1.25f; y < H; y += 1.25f) gfRect(f, 0, y, w, y + .03f, .01f);
      for (float x = 1.8f; x < w; x += 1.8f) gfRect(f, x, 0, x + .03f, H, .01f);
    }
    auto lozenges = [&](float xa, float xb, float ya, float yb) {
      if (!fine) {
        f.st = S(0x8f8d80, M_PLAIN, .4f);
        gfRect(f, xa, ya, xb, yb, .02f);
        return;
      }
      f.st = glass;
      for (float y = ya + .3f; y < yb; y += .6f)
        for (float x = xa + .3f; x < xb; x += .6f) gfTri(f, {x - .24f, y}, {x + .24f, y}, {x, y + .24f}, .02f), gfTri(f, {x - .24f, y}, {x + .24f, y}, {x, y - .24f}, .02f);
    };
    const int nb = std::max(1, (int)(w / 5.4f));
    const float bw = w / nb;
    for (int k = 0; k < nb; k++) {
      const float xa = bw * k + .5f, xb = bw * (k + 1) - .5f;
      lozenges(xa, xb, 8.6f, 10.4f);
      if (k == nb / 2) {  // the way in, under a full-height field of lozenges
        lozenges(xa, xb, 3.8f, 8.f);
        f.st = blue;
        f.bbox({(xa + xb) * .5f - 1.4f, 3.f, -.1f}, {(xa + xb) * .5f + 1.4f, 3.3f, .9f});
        f.st = S(0x20272d, M_PLAIN, .12f);
        gfRect(f, (xa + xb) * .5f - 1.1f, 0, (xa + xb) * .5f + 1.1f, 2.9f, .03f);
      } else {
        lozenges(xa, xb, 5.f, 6.2f);
        f.st = S(0xffffff, M_WINDOW, .1f);
        gfRect(f, xa, 3.2f, xb, 4.8f, .02f);
        f.st = white;
        for (float x = xa + 1.1f; x < xb - .3f; x += 1.1f) gfRect(f, x - .06f, 3.2f, x + .06f, 4.8f, .05f);
        gfRect(f, xa, 3.95f, xb, 4.05f, .05f);
      }
    }
  }
  float w;
  MB m = lmFront(P[0], P[1], C, .06f, w);  // the slim tower beside the hall, on the Bos en Lommerweg side
  m.st = white;
  m.bbox({3.f, H, -7.f}, {7.2f, 22.f, -2.8f});
  m.st = glass;
  for (float y = 17.f; y < 21.2f; y += .6f)
    for (float x = 3.6f; x < 6.9f; x += .6f) gfTri(m, {x - .24f, y}, {x + .24f, y}, {x, y + .24f}, -2.78f), gfTri(m, {x - .24f, y}, {x + .24f, y}, {x, y - .24f}, -2.78f);
  m.st = white;
  m.bbox({2.7f, 22.f, -7.3f}, {7.5f, 22.3f, -2.5f});
  if (fine) gtamsCollision(b.p, b.tri, b.tn, 0, H);
}

// The GAK building (Merkelbach and Elling 1960): two office slabs, 155 m together, of aluminium and greenish glass between
// blank ends, joined by a taller block of stairs and lifts. Homes for students since 2014.
void lmGak(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  if (!lmIn({b.cx, b.cz}, x0, x1, z0, z1)) return;
  const Finish alu = S(0xc3c6c3, M_METAL, .45f), glass = S(0x3b4a4d, M_PLAIN, .1f), end = S(0xcfcabd, M_PLAIN, .8f), roof = S(0x5a5d5f, M_ROOF, .9f), dark = S(0x2a3136, M_PLAIN, .2f);
  struct Slab {
    vec2 p[4];
    float H;
  } S3[] = {{{{-3829.9f, -326.9f}, {-3812.3f, -322.4f}, {-3796.1f, -385.5f}, {-3813.7f, -390.f}}, 40.4f},
            {{{-3817.6f, -406.f}, {-3800.9f, -408.2f}, {-3783.8f, -475.2f}, {-3800.f, -479.4f}}, 36.8f},
            {{{-3821.f, -391.9f}, {-3789.1f, -383.7f}, {-3784.f, -403.8f}, {-3816.2f, -411.8f}}, 44.f}};
  for (const Slab &s : S3) {
    const vec2 C = (s.p[0] + s.p[1] + s.p[2] + s.p[3]) * .25f;
    MB m = mb();
    m.st = roof;
    lmCap(m, s.p, 4, s.H, x0 - 200, x1 + 200, z0 - 200, z1 + 200);
    const bool core = s.H > 42.f;
    for (int e = 0; e < 4; e++) {
      float w;
      MB f = lmFront(s.p[e], s.p[(e + 1) % 4], C, 0, w);
      if (!core && !(e & 1)) {  // the blank ends, a line of small windows up the middle
        f.st = end;
        gfRect(f, 0, 0, w, s.H + .8f, 0);
        f.st = S(0xb0aca0, M_PLAIN, .85f);
        for (float y = 3.6f; y < s.H; y += 3.6f) gfRect(f, 0, y - .04f, w, y + .04f, .02f);
        f.st = glass;
        for (float y = 4.6f; y < s.H - 2; y += 3.6f) gfRect(f, w * .5f - .6f, y, w * .5f + .6f, y + 1.8f, .03f);
        continue;
      }
      f.st = glass;
      gfRect(f, 0, 0, w, s.H, 0);
      f.st = dark;
      gfRect(f, 0, 0, w, 3.5f, .02f);
      f.st = alu;
      for (float y = 3.6f; y < s.H; y += 3.6f) f.bbox({0, y - .1f, -.1f}, {w, y + 1.15f, .1f});
      f.bbox({0, s.H - .3f, -.3f}, {w, s.H + .8f, .12f});
      const float st = fine ? 1.85f : 5.55f;
      const int n = std::max(1, (int)(w / st + .5f));
      for (int k = 0; k <= n; k++) {
        const float x = std::clamp(w * k / n, .08f, w - .08f);
        gfRect(f, x - (fine ? .06f : .14f), 3.6f, x + (fine ? .06f : .14f), s.H, .13f);
      }
      if (fine && !core)  // the cleaning balconies every second floor
        for (float y = 7.1f; y < s.H - 2; y += 7.2f) f.bbox({.3f, y, 0}, {w - .3f, y + .08f, .75f});
    }
    if (core) {  // the plant room
      m.st = end;
      const vec2 u = norm(s.p[1] - s.p[0]) * 9.f, v = norm(s.p[2] - s.p[1]) * 5.f;
      const vec2 r[4] = {C - u - v, C + u - v, C + u + v, C - u + v};
      for (int e = 0; e < 4; e++) {
        float w;
        MB f = lmFront(r[e], r[(e + 1) % 4], C, 0, w);
        f.st = end;
        gfRect(f, 0, s.H, w, s.H + 3.4f, 0);
      }
      m.st = roof;
      lmCap(m, r, 4, s.H + 3.4f, x0 - 200, x1 + 200, z0 - 200, z1 + 200);
    }
  }
  if (fine) gtamsCollision(b.p, b.tri, b.tn, 0, 40.f);
}
