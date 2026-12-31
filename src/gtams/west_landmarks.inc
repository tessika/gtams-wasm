// ---- Landmarks of Bos en Lommer and De Baarsjes (members of Kit): De Boomkerk, the Jeruzalemkerk, the Sint-Josephkerk, Podium Mozaïek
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

// ---- De Baarsjes ----
// A dome from the ring at y0 (radius r) up to height h, in bands.
void wlDome(MB &m, vec2 c, float y0, float r, float h, int seg, int bands) {
  for (int i = 0; i < bands; i++) {
    const float a = PI * .5f * i / bands, e = PI * .5f * (i + 1) / bands;
    m.cyl({c.x, y0 + sinf(a) * h, c.y}, {c.x, y0 + sinf(e) * h, c.y}, cosf(a) * r, std::max(.02f, cosf(e) * r), seg, false);
  }
}
// Mercatorplein (H.P. Berlage 1927): a 35 m brick tower with a clock beside an arched gate over the street, on two corners of
// the square. x runs along the front as one stands on the square: the tower on tx0..tx1, the gate on gx0..gx1, `back` behind it.
void wlMercator(vec2 A, vec2 B, vec2 inside, float tx0, float tx1, float gx0, float gx1, float ax, float hw, float back, bool fine) {
  const Finish brick = S(0x8a4634, M_BRICK, .88f), stone = S(0xb4aea2, M_STONE, .85f), tile = S(0x9a4a32, M_ROOF, .8f), white = S(0xe9e4d6, M_PLAIN, .6f),
               glass = S(0x232b33, M_PLAIN, .15f), clock = S(0xf0ead8, M_PLAIN, .5f), dark = S(0x24211f, M_PLAIN, .8f);
  float W;
  MB m = lmFront(A, B, inside, 0, W);
  const float D = 8.8f, tw = tx1 - tx0, tc = (tx0 + tx1) * .5f;
  // the shaft, the narrower head with the clocks
  m.st = brick;
  m.bbox({tx0, 0, -D}, {tx1, 28.f, 0});
  const float hh = tw * .36f, hz = -D * .5f;
  m.bbox({tc - hh, 28.f, hz - hh}, {tc + hh, 34.6f, hz + hh});
  m.bbox({tx0 + .3f, 28.f, hz - 1.1f}, {tx1 - .3f, 30.4f, hz + 1.1f});  // shoulders
  m.bbox({tc - 1.1f, 28.f, -D + .3f}, {tc + 1.1f, 30.4f, -.3f});
  m.st = stone;
  m.bbox({tx0 - .06f, 0, -D - .06f}, {tx1 + .06f, 1.1f, .06f});
  m.bbox({tx0 - .06f, 27.7f, -D - .06f}, {tx1 + .06f, 28.05f, .06f});
  m.bbox({tc - hh - .1f, 34.6f, hz - hh - .1f}, {tc + hh + .1f, 35.f, hz + hh + .1f});
  for (int e = 0; e < 4; e++) {
    const vec2 k[4] = {{-1, 1}, {1, 1}, {1, -1}, {-1, -1}}, p = k[e], q = k[(e + 1) % 4];
    float w;
    MB h = wlSide(m, tc + p.x * hh, hz + p.y * hh, tc + q.x * hh, hz + q.y * hh, tc, hz, w);
    const int N = fine ? 16 : 8;
    for (int i = 0; i < N; i++) {
      const float a = 2 * PI * i / N, c = 2 * PI * (i + 1) / N, R = w * .4f;
      h.st = clock;
      gfTri(h, {w * .5f, 32.4f}, {w * .5f + cosf(a) * R, 32.4f + sinf(a) * R}, {w * .5f + cosf(c) * R, 32.4f + sinf(c) * R}, .05f);
    }
    h.st = dark;
    gfRect(h, w * .5f - .07f, 32.4f, w * .5f + .07f, 32.4f + w * .32f, .08f), gfRect(h, w * .5f, 32.33f, w * .5f + w * .24f, 32.47f, .08f);
    MB s = wlSide(m, tc + p.x * tw * .5f, hz + p.y * D * .5f, tc + q.x * tw * .5f, hz + q.y * D * .5f, tc, hz, w);
    for (float y = 4.4f; y < 27; y += 3.7f) {  // small windows in threes, balconies on the corners higher up
      s.st = white;
      gfRect(s, w * .5f - 1.25f, y - .1f, w * .5f + 1.25f, y + 1.7f, .03f);
      s.st = glass;
      for (int i = -1; i < 2; i++) gfRect(s, w * .5f + i * .8f - .34f, y, w * .5f + i * .8f + .34f, y + 1.6f, .05f);
      if (y < 15) continue;
      s.st = white;
      s.bbox({w - 1.5f, y - .5f, -.1f}, {w + .5f, y + .35f, .55f});
    }
  }
  // the gate: a wall over a pointed arch, a room above it with a wide bay window, a steep tiled roof
  const float EY = 10.6f, SY = 3.f, TY = 6.2f, zb = -back, zg = -back - D;
  const int N = fine ? 12 : 6;
  auto arch = [&](float x) {
    const float t = fabsf(x - ax) / hw;
    return t >= 1 ? 0.f : SY + (TY - SY) * powf(1 - t, .62f);
  };
  for (int i = 0; i < N; i++) {
    const float xa = ax - hw + 2 * hw * i / N, xb = ax - hw + 2 * hw * (i + 1) / N;
    const float ya = i ? arch(xa) : SY, yb = i + 1 < N ? arch(xb) : SY;
    m.st = brick;
    ijFace(m, {xa, ya, zb}, {xb, yb, zb}, {xb, EY, zb}, {xa, EY, zb}, {0, 0, 1});
    ijFace(m, {xa, ya, zg}, {xb, yb, zg}, {xb, EY, zg}, {xa, EY, zg}, {0, 0, -1});
    m.st = S(0xa5745a, M_BRICK, .9f);
    ijFace(m, {xa, ya, zb}, {xb, yb, zb}, {xb, yb, zg}, {xa, ya, zg}, {0, -1, 0});
    m.st = stone;  // the ring of stone round the arch
    ijFace(m, {xa, ya, zb + .06f}, {xb, yb, zb + .06f}, {xb, yb + .4f, zb + .06f}, {xa, ya + .4f, zb + .06f}, {0, 0, 1});
  }
  m.st = brick;
  if (ax - hw > gx0 + .05f) m.bbox({gx0, 0, zg}, {ax - hw, EY, zb});
  if (gx1 > ax + hw + .05f) m.bbox({ax + hw, 0, zg}, {gx1, EY, zb});
  wlGable(m, gx0, gx1, zg, zb, EY, EY + 5.2f, true, tile, brick);
  for (int s = 0; s < 2; s++) {
    float w;
    MB f = s ? wlSide(m, gx0, zg, gx1, zg, ax, zb, w) : wlSide(m, gx0, zb, gx1, zb, ax, zg, w);
    const float c = s ? gx1 - ax : ax - gx0;
    f.st = white;
    f.bbox({c - 2.f, 7.4f, -.1f}, {c + 2.f, 9.9f, .6f});
    f.st = glass;
    for (int i = 0; i < 5; i++) gfRect(f, c - 1.88f + i * .77f, 7.9f, c - 1.88f + i * .77f + .67f, 9.6f, .63f);
    f.st = stone;
    f.bbox({0, 6.75f, -.1f}, {w, 7.f, .07f});
  }
  if (!fine) return;
  auto solid4 = [&](float xa, float xb, float za, float zc, float y0, float y1) {
    const Poly q = {lmWorld(m, xa, za), lmWorld(m, xb, za), lmWorld(m, xb, zc), lmWorld(m, xa, zc)};
    solidPoly(q, y0, y1, SF_BRICK);
  };
  solid4(tx0, tx1, 0, -D, 0, 35.f);
  if (ax - hw > gx0 + .3f) solid4(gx0, ax - hw, zb, zg, 0, EY);
  if (gx1 > ax + hw + .3f) solid4(ax + hw, gx1, zb, zg, 0, EY);
  solid4(gx0, gx1, zb, zg, TY, EY + 2.f);
}
void lmMercator(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  if (!lmIn({b.cx, b.cz}, x0, x1, z0, z1)) return;
  if (b.cz < 330) wlMercator({-3357.5f, 260.7f}, {-3335.8f, 254.6f}, {-3344, 246}, 11.2f, 18.9f, 0.f, 11.2f, 5.6f, 5.f, 0, fine);  // north, over the Mercatorstraat
  else wlMercator({-3369.7f, 420.5f}, {-3391.f, 426.6f}, {-3378, 436}, 0.f, 6.9f, 6.9f, 22.f, 13.8f, 4.9f, 3.6f, fine);           // south, over the Van Spilbergenstraat
}

// Westermoskee (M. and N. Breitman 2015): an Ottoman mosque in Dutch red brick with stone bands: a ribbed lead dome of 25 m,
// four quarter domes, an arcade of seven arches with seven little domes, and a minaret of 42 m.
void lmWestermoskee(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  if (!lmIn({b.cx, b.cz}, x0, x1, z0, z1)) return;
  const Finish brick = S(0x8c3f2e, M_BRICK, .88f), stone = S(0xdcd3bf, M_STONE, .8f), lead = S(0x7d868c, M_METAL, .55f), pale = S(0xc9ced0, M_METAL, .5f),
               glass = S(0x26323c, M_PLAIN, .15f), gold = S(0xd6a93c, M_METAL, .3f, 0, .9f), roof = S(0x6b7074, M_ROOF, .8f);
  const vec2 P0{-2701.5f, 747.f}, d1{-.8f, -.6f}, d2{.6f, -.8f};
  auto at = [&](float a, float c) { return P0 + d1 * a + d2 * c; };
  wlBase(b, 5.6f, brick, roof);
  const vec2 C = at(13.8f, 14.2f);
  auto block = [&](float a0, float a1, float c0, float c1, float y0, float y1, auto &&deco) {
    const vec2 q[4] = {at(a0, c0), at(a1, c0), at(a1, c1), at(a0, c1)};
    MB r = mb();
    r.st = roof;
    lmCap(r, q, 4, y1, x0 - 90, x1 + 90, z0 - 90, z1 + 90);
    for (int e = 0; e < 4; e++) {
      float w;
      MB f = lmFront(q[e], q[(e + 1) % 4], at((a0 + a1) * .5f, (c0 + c1) * .5f), 0, w);
      f.st = brick;
      f.quad({0, y0, 0}, {w, y0, 0}, {w, y1, 0}, {0, y1, 0});
      deco(f, w, e);
      f.st = stone;
      f.bbox({-.15f, y1 - .4f, -.2f}, {w + .15f, y1, .2f});
    }
  };
  block(0, 27.4f, .2f, 28.3f, 0, 11.5f, [&](MB &f, float w, int e) {
    f.st = stone;
    for (float y = 1.f; y < 11; y += 1.25f) gfRect(f, 0, y, w, y + .16f, .02f);
    const int n = 5;
    for (int k = 0; k < n; k++) {
      const float x = w * (k + .5f) / n;
      lmArch(f, x, 1.6f, .8f, 3.6f, .04f, glass, stone, .2f, fine, 0xe9e4d6, 3, 3);
      lmArch(f, x, 6.6f, .7f, 8.8f, .04f, glass, stone, .2f, fine, 0xe9e4d6, 2, 3);
    }
  });
  block(4.3f, 23.3f, 4.7f, 23.7f, 11.5f, 16.2f, [&](MB &f, float w, int) {  // the cube under the dome: a great arch on each side
    lmArch(f, w * .5f, 11.5f, 5.6f, 11.6f, .03f, S(0x9d5a46, M_BRICK, .9f), stone, .5f, false);
    for (int k = -2; k < 3; k++) lmArch(f, w * .5f + k * 1.7f, 11.9f, .45f, 13.2f + (abs(k) == 2 ? 0 : .7f), .06f, glass, stone, .1f, false);
  });
  MB m = mb();
  const int sg = fine ? 28 : 14;
  m.st = brick;
  m.cyl({C.x, 16.2f, C.y}, {C.x, 18.f, C.y}, 8.7f, 8.7f, sg, false);
  m.st = stone;
  m.cyl({C.x, 17.9f, C.y}, {C.x, 18.2f, C.y}, 9.1f, 9.1f, sg);
  for (int k = 0; k < 20; k++) {  // windows round the drum
    const float a = 2 * PI * k / 20, da = .055f, R = 8.74f;
    m.st = glass;
    ijFace(m, {C.x + cosf(a - da) * R, 16.5f, C.y + sinf(a - da) * R}, {C.x + cosf(a + da) * R, 16.5f, C.y + sinf(a + da) * R}, {C.x + cosf(a + da) * R, 17.7f, C.y + sinf(a + da) * R},
           {C.x + cosf(a - da) * R, 17.7f, C.y + sinf(a - da) * R}, {cosf(a), 0, sinf(a)});
  }
  m.st = lead;
  wlDome(m, C, 18.2f, 8.8f, 6.4f, sg, fine ? 8 : 4);
  if (fine)  // the ribs in the lead
    for (int k = 0; k < 28; k++) {
      const float a = 2 * PI * k / 28;
      m.st = S(0x676f75, M_METAL, .6f);
      for (int i = 0; i < 6; i++) {
        const float p = PI * .5f * i / 6, q = PI * .5f * (i + 1) / 6;
        m.cyl({C.x + cosf(a) * cosf(p) * 8.84f, 18.2f + sinf(p) * 6.44f, C.y + sinf(a) * cosf(p) * 8.84f}, {C.x + cosf(a) * cosf(q) * 8.84f, 18.2f + sinf(q) * 6.44f, C.y + sinf(a) * cosf(q) * 8.84f},
              .06f, .06f, 3, false);
      }
    }
  m.st = gold;
  m.cyl({C.x, 24.5f, C.y}, {C.x, 26.2f, C.y}, .12f, .03f, 6, false);
  m.st = lead;
  for (float a : {4.3f, 23.3f})  // the corner domes
    for (float c : {4.7f, 23.7f}) wlDome(m, at(a, c), 11.5f, 3.3f, 3.4f, fine ? 14 : 8, 4);
  // the arcade on the Piri Reïsplein, and the row of little domes on the water side
  {
    float w;
    MB f = lmFront(at(33.9f, 1.3f), at(33.9f, 27.6f), C, .04f, w);
    for (int k = 0; k < 7; k++) {
      const float x = w * (k + .5f) / 7;
      lmArch(f, x, 0, 1.35f, 3.1f, .02f, S(0x3a2a26, M_PLAIN, .9f), stone, .28f, fine);
      f.st = S(0xe6e1d4, M_STONE, .7f);
      f.cyl({w * k / 7 + .02f, 0, .3f}, {w * k / 7 + .02f, 3.1f, .3f}, .2f, .17f, 8, false);
    }
    f.st = stone;
    f.bbox({0, 5.2f, -.2f}, {w, 5.65f, .3f});
  }
  m.st = pale;
  for (int k = 0; k < 7; k++) wlDome(m, at(30.7f, 1.3f + 26.3f * (k + .5f) / 7), 5.6f, 1.6f, 1.6f, fine ? 12 : 8, 3);
  for (int k = 0; k < 9; k++) wlDome(m, at(1.8f + k * 3.f, 26.6f), 11.5f, 1.15f, 1.2f, fine ? 10 : 6, 3);
  // the minaret on the corner of the arcade
  const vec2 q = at(28.4f, 1.6f);
  auto shaft = [&](float ya, float yb, float ra, float rb, const Finish &f) {
    m.st = f;
    m.cyl({q.x, ya, q.y}, {q.x, yb, q.y}, ra, rb, 10, false);
  };
  shaft(0, 11.5f, 1.75f, 1.75f, brick), shaft(11.5f, 13.f, 1.75f, 1.2f, stone), shaft(13.f, 22.f, 1.2f, 1.15f, brick);
  for (float y : {22.f, 29.5f}) {
    shaft(y, y + 1.1f, 1.15f, 1.9f, stone), shaft(y + 1.1f, y + 2.1f, 1.9f, 1.9f, stone);
    m.cyl({q.x, y + 1.1f, q.y}, {q.x, y + 1.25f, q.y}, 1.9f, 1.9f, 10);
  }
  shaft(23.f, 29.5f, 1.05f, 1.f, brick), shaft(30.5f, 34.f, .9f, .9f, brick), shaft(34.f, 34.4f, 1.2f, 1.2f, stone), shaft(34.4f, 40.4f, 1.15f, .05f, lead);
  shaft(40.3f, 42.f, .09f, .03f, gold);
  if (fine) gtamsCollision(b.p, b.tri, b.tn, 0, 11.5f);
}

// Het Sieraad, the trade school on the water (A.J. Westerman 1924): purple-brown brick, bands of stone, long rows of white
// windows with small panes, a curved slate roof.
void lmSieraad(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  const Finish brick = S(0x6f4a3e, M_BRICK, .9f), stone = S(0xcfc6b2, M_STONE, .85f), white = S(0xece8dc, M_PLAIN, .55f), glass = S(0x2a343c, M_PLAIN, .15f);
  const float H = 12.4f;
  lmBays(b, 3.3f, x0, x1, z0, z1, [&](MB &m, float xa, float xb, float L, vec2, int k, int nb) {
    m.st = brick;
    m.quad({xa, 0, 0}, {xb, 0, 0}, {xb, H, 0}, {xa, H, 0});
    m.st = stone;
    for (float y : {.9f, 4.7f, 8.4f, H - .4f}) m.bbox({xa, y, -.05f}, {xb, y + (y < 12 ? .25f : .4f), y < 12 ? .08f : .35f});
    m.st = S(0x59616a, M_ROOF, .5f);  // the foot of the roof, up from the gutter
    m.bbox({xa, H, -.5f}, {xb, H + 1.1f, .05f});
    if (xb - xa < 1.8f) return;
    for (float y : {1.8f, 5.5f, 9.2f}) {
      m.st = white;
      gfRect(m, xa + .35f, y, xb - .35f, y + 2.3f, .03f);
      m.st = glass;
      const int nx = fine ? 4 : 2, ny = fine ? 3 : 1;
      const float cw = (xb - xa - .8f) / nx, ch = 2.2f / ny;
      for (int i = 0; i < nx; i++)
        for (int j = 0; j < ny; j++) gfRect(m, xa + .4f + cw * i + .04f, y + .05f + ch * j + .04f, xa + .4f + cw * (i + 1) - .04f, y + .05f + ch * (j + 1) - .04f, .05f);
    }
  });
  const GtamsLmBox o = gtamsLmBoxOf(b);
  MB m = mb();
  m.st = S(0x3f454c, M_ROOF, .6f);
  lmFootCap(m, b, H, x0, x1, z0, z1);
  lmRoof(m, b, o, H, H + 3.4f, 8.f, x0, x1, z0, z1, fine);
  if (fine && lmIn({b.cx, b.cz}, x0, x1, z0, z1)) gtamsCollision(b.p, b.tri, b.tn, 0, H);
}

// ---- Slotermeer north (1063) ----
// The Westereindflat (Jan Rietveld and P.R. Bloemsma, 1958) on the Harry Koningsbergerstraat, beside the railway: ten floors on a
// grid of four metres, white, on a grey-blue base with a passage through it; windows from column to column that stand proud of the
// wall, round balconies, windows round the corners, the lift tower at the back by the water.
void lmWestereind(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  if (!lmIn({b.cx, b.cz}, x0, x1, z0, z1)) return;
  const Finish white = S(0xeceae3, M_PLAIN, .6f), base = S(0x74828e, M_PLAIN, .75f), dark = S(0x23282c, M_PLAIN, .4f), roof = S(0x6a6e70, M_ROOF, .9f),
               rail = S(0x9aa4aa, M_PLAIN, .5f), shade = S(0x4a4f52, M_PLAIN, .8f);
  const float G = 4.1f, F = 3.02f, H = G + 9 * F + .75f;
  float W;
  MB m = lmFront({-4249.4f, -1222.2f}, {-4251.56f, -1296.f}, {-4240, -1260}, 0, W);  // the street side; 0 at the Haarlemmerweg end
  const float D = 11.f;
  m.st = base;
  m.bbox({0, 0, -D}, {W, G, 0});
  m.st = white;
  m.bbox({0, G, -D}, {W, H, 0});
  m.st = roof;
  m.bbox({.3f, H, -D + .3f}, {W - .3f, H + .06f, -.3f});
  m.st = white;
  m.bbox({40.6f, 0, -D - 2.1f}, {48.8f, H + 1.6f, -D + 2.f});  // the tower of the lifts and stairs
  m.bbox({12, H, -8}, {17, H + 2.2f, -4}), m.bbox({60, H, -8}, {64, H + 2.2f, -4});
  m.st = base;
  m.bbox({40.55f, 0, -D - 2.15f}, {48.85f, G, -D});
  // one opening: a black frame, the glass and its upright bars, standing just out of the wall
  auto window = [&](MB &f, float a, float c, float y, int id) {
    const float ya = y + .8f, yb = y + 2.55f;
    f.st = dark;
    if (fine) f.bbox({a, ya, 0}, {c, yb, .12f});
    else gfRect(f, a, ya, c, yb, .05f);
    f.st = S(0xffffff, M_WINDOW, .1f);
    const float z = fine ? .13f : .06f, u = (id % 53) * 7.f;
    f.quadUV({a + .07f, ya + .07f, z}, {c - .07f, ya + .07f, z}, {c - .07f, yb - .07f, z}, {a + .07f, yb - .07f, z}, {u, .9f, u + c - a, 2.6f});
    if (!fine) return;
    f.st = dark;
    const int n = std::max(2, (int)roundf((c - a) / .95f));
    for (int i = 1; i < n; i++) gfRect(f, a + (c - a) * i / n - .03f, ya, a + (c - a) * i / n + .03f, yb, .14f);
    gfRect(f, a, ya + 1.2f, c, ya + 1.25f, .14f);
  };
  auto side = [&](MB &f, float w, int bays, int seed, auto balcony) {
    const float B = w / bays;
    for (int j = 0; j < 9; j++)
      for (int k = 0; k < bays; k++) {
        const float a = B * k + .2f, c = B * (k + 1) - .2f, y = G + F * j;
        if (!balcony(k)) {
          window(f, a, c, y, seed + j * 31 + k * 7);
          continue;
        }
        window(f, a, a + (c - a) * .42f, y, seed + j * 29 + k * 5);
        f.st = shade;  // the recess with its door, and the round balcony before it
        gfRect(f, a + (c - a) * .5f, y + .05f, c, y + 2.55f, .03f);
        const float x = a + (c - a) * .75f, r = (c - a) * .27f;
        f.st = white;
        f.cyl({x, y - .12f, .1f}, {x, y + .04f, .1f}, r, r, fine ? 12 : 6);
        f.st = rail;
        f.cyl({x, y + .04f, .1f}, {x, y + .98f, .1f}, r - .03f, r - .03f, fine ? 12 : 6, false);
      }
  };
  side(m, W, 18, 3, [](int k) { return k % 4 == 2; });
  float w;
  MB back = wlSide(m, 0, -D, W, -D, W * .5f, -5, w);
  side(back, w, 18, 401, [](int k) { return k % 5 == 3; });
  for (float x : {0.f, W}) {
    MB e = wlSide(m, x, 0, x, -D, W * .5f, -5, w);
    side(e, w, 3, 811 + (int)x, [](int k) { return k == 1; });
  }
  // the base: the entrance, the passage to the water, small windows of the stores
  m.st = S(0x1c2126, M_PLAIN, .8f);
  gfRect(m, 28.9f, .02f, 36.9f, 3.3f, .04f);
  m.st = base;
  m.bbox({32.7f, 0, 0}, {33.1f, 3.3f, .1f});
  m.st = white;
  m.bbox({44.5f, 2.9f, 0}, {50.5f, 3.12f, 2.f});
  m.st = S(0xffffff, M_WINDOW, .1f);
  m.quadUV({45, .05f, .05f}, {50, .05f, .05f}, {50, 2.8f, .05f}, {45, 2.8f, .05f}, {3, 0, 8, 2.7f});
  for (int i = 0; i < 18; i++) {
    const float x = W * (i + .5f) / 18;
    if ((x > 27 && x < 39) || (x > 42 && x < 53)) continue;
    m.st = dark;
    gfRect(m, x - 1.4f, 2.2f, x + 1.4f, 3.1f, .04f);
  }
  if (fine) {
    m.st = S(0x8a9094, M_METAL, .5f);
    m.cyl({62, H + 2.2f, -6}, {62, H + 7, -6}, .06f, .03f, 5);
    gtamsCollision(b.p, b.tri, b.tn, 0, H);
  }
}
// The Sint-Catharinakerk (A. Evers and G.J.M. Sarlemijn, 1956), since 1993 the Syrian Orthodox Mor Sharbil: a yellow-brown brick
// basilica after early Christian ones. Low walls all round with a stone band and round-arched doors, over them the nave with a hipped
// roof, an open bell turret over the porch on the Burgemeester Eliasstraat, apses at the back.
void lmCatharina(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  if (!lmIn({b.cx, b.cz}, x0, x1, z0, z1)) return;
  const Finish brick = S(0x94805f, M_BRICK, .92f), stone = S(0xb3a88f, M_STONE, .88f), tile = S(0x5c5a55, M_ROOF, .85f), flat = S(0x66645f, M_ROOF, .9f),
               door = S(0x4e3322, M_WOOD, .7f), glass = S(0x262c30, M_PLAIN, .2f), lead = S(0x6f7a7c, M_METAL, .6f);
  const float L = 5.9f, N = 10.f, T = 13.9f;
  wlBase(b, L, brick, flat);
  float W;
  MB m = lmFront({-4965.84f, -1149.89f}, {-4966.55f, -1175.5f}, {-4950, -1163}, .02f, W);
  // the band along the top of the low walls: brick, stone, a parapet
  for (int i = 0; i < b.n; i++) {
    const vec2 a = b.p[i], c = b.p[(i + 1) % b.n];
    if (len(c - a) < 1.5f) continue;
    float w;
    MB f = lmFront(a, c, {b.cx, b.cz}, 0, w);
    const vec2 q = lmWorld(f, w * .5f, .6f);
    if (gtamsPointIn(q.x, q.y, b.p, b.n)) continue;  // an inner corner looks the other way: the next edge covers it
    f.st = stone;
    f.bbox({0, L - .95f, -.1f}, {w, L - .75f, .1f}), f.bbox({0, L, -.32f}, {w, L + .14f, .08f});
    if (fine) {
      f.st = brick;
      for (float x = .2f; x < w - .1f; x += .42f) f.bbox({x, L - .72f, 0}, {x + .2f, L - .55f, .07f});
    }
  }
  // the nave
  const float a = 5.2f, c = W - 5.2f, zf = -3.6f, zb = -33.f, o = .8f, xm = W * .5f, h = (c - a) * .5f;
  m.st = brick;
  m.bbox({a, L - .5f, zb}, {c, N, zf});
  m.st = stone;
  m.bbox({a - .1f, N - .5f, zb - .1f}, {c + .1f, N - .3f, zf + .1f});
  m.st = tile;
  const vec3 A{a - o, N, zf + o}, B{c + o, N, zf + o}, C{c + o, N, zb - o}, D{a - o, N, zb - o}, R{xm, T, zf - h}, Q{xm, T, zb + h};
  ijFace(m, A, D, Q, R, {-1, 1, 0}), ijFace(m, B, C, Q, R, {1, 1, 0});
  wlTri(m, A, B, R, {0, 1, 1}), wlTri(m, D, C, Q, {0, 1, -1});
  m.st = S(0x4a4640, M_PLAIN, .9f);
  m.quad(D, C, B, A);  // the eaves from below
  m.quad(A, B, C, D);
  m.st = lead;
  m.bbox({xm - .05f, T - .1f, R.z - .05f}, {xm + .05f, T + 1.7f, R.z + .05f}), m.bbox({xm - .42f, T + 1.05f, R.z - .05f}, {xm + .42f, T + 1.16f, R.z + .05f});
  for (int s = 0; s < 4; s++) {  // small round-headed windows under the eaves
    float w;
    MB f = s == 0 ? wlSide(m, a, zf, c, zf, xm, -10, w) : s == 1 ? wlSide(m, a, zb, c, zb, xm, -10, w) : s == 2 ? wlSide(m, a, zf, a, zb, xm, -10, w) : wlSide(m, c, zf, c, zb, xm, -10, w);
    const int n = s < 2 ? 5 : 9;
    for (int i = 0; i < n; i++) lmArch(f, w * (i + .5f) / n, 7.3f, .5f, 8.1f, .03f, glass, brick, .16f, fine);
  }
  // the front: three doors under white tympanums, two carved blocks on the parapet, lanterns
  for (float x : {W * .13f, W * .5f, W * .87f}) {
    lmArch(m, x, 0, 1.25f, 2.7f, .04f, stone, brick, .35f, fine);
    m.st = door;
    gfRect(m, x - 1.05f, .05f, x + 1.05f, 2.55f, .1f);
    m.st = stone;
    m.bbox({x - 1.7f, 0, 0}, {x + 1.7f, .16f, 1.f});
  }
  m.st = stone;
  for (float x : {2.9f, W - 2.9f}) {
    m.bbox({x - 1.6f, L + .1f, -.9f}, {x + 1.6f, L + 1.15f, .1f}), m.bbox({x - 1.8f, L + 1.15f, -1.f}, {x + 1.8f, L + 1.35f, .2f});
  }
  m.bbox({xm - .5f, 4.45f, 0}, {xm + .5f, 5.0f, .08f});
  m.st = S(0x2a2c2c, M_METAL, .5f);
  for (float x : {xm - 1.9f, xm + 1.9f}) m.bbox({x - .16f, 4.2f, .15f}, {x + .16f, 4.8f, .45f});
  // the porch on the corner with its iron gate, the bell turret on it
  {
    float w;
    MB p = lmFront({-4956.56f, -1145.47f}, {-4961.61f, -1145.34f}, {-4959, -1150}, .02f, w);
    lmArch(p, w * .5f, 0, 1.2f, 3.1f, .04f, S(0x17191a, M_PLAIN, .9f), brick, .35f, fine, 0x2a2c2c, 5, 2);
    MB q = lmFront({-4961.61f, -1145.34f}, {-4961.78f, -1150.f}, {-4958, -1147}, .02f, w);
    lmArch(q, w * .5f, 0, 1.2f, 3.1f, .04f, S(0x17191a, M_PLAIN, .9f), brick, .35f, fine, 0x2a2c2c, 5, 2);
    MB t = mb();
    const vec3 o_{-4959.1f, L, -1147.7f};
    t.st = stone;
    t.cyl(o_, o_ + vec3{0, .5f, 0}, 1.5f, 1.5f, 8);
    for (int i = 0; i < 8; i++) {
      const float g = i * TAU / 8;
      const vec3 u = o_ + vec3{cosf(g) * 1.25f, .5f, sinf(g) * 1.25f};
      t.st = brick;
      t.cyl(u, u + vec3{0, 2.1f, 0}, .19f, .19f, 6, false);
    }
    t.st = stone;
    t.cyl(o_ + vec3{0, 2.6f, 0}, o_ + vec3{0, 2.95f, 0}, 1.55f, 1.6f, 8);
    t.st = lead;
    t.cyl(o_ + vec3{0, 2.95f, 0}, o_ + vec3{0, 3.7f, 0}, 1.7f, .1f, 8);
    t.st = S(0x8a6a34, M_METAL, .4f, 0, .8f);
    t.cyl(o_ + vec3{0, 1.2f, 0}, o_ + vec3{0, 2.1f, 0}, .55f, .25f, 10);
  }
  if (fine) {
    gtamsCollision(b.p, b.tri, b.tn, 0, L);
    const vec2 mid = lmWorld(m, xm, (zf + zb) * .5f), e = lmWorld(m, W, 0) - lmWorld(m, 0, 0);
    solid(SOL_BOX, {mid.x, 0, mid.y}, {h, 0, (zf - zb) * .5f}, atan2f(e.y, e.x), L, N + 1.5f, N + 1.5f, SF_BRICK);
  }
}
// De 1200 Roe (1632), the polder mill on the Haarlemmerweg, 1200 rods from the old city gate: an eight-sided thatched mill that
// stands on the ground, white sails' beams with half-reefed brown cloth, a thatched cap with a tail to turn it by.
void lmRoe(const GtamsMass &b, float x0, float x1, float z0, float z1, bool fine) {
  if (!lmIn({b.cx, b.cz}, x0, x1, z0, z1)) return;
  const Finish thatch = S(0x7d7364, M_PLAIN, .98f), old = S(0x5a5248, M_PLAIN, .98f), brick = S(0x7a4a3a, M_BRICK, .9f), white = S(0xeeece2, M_PLAIN, .5f),
               wood = S(0x4a3b2e, M_WOOD, .8f), green = S(0x2c4a38, M_PLAIN, .6f), cloth = S(0x6b5148, M_CLOTH, .95f);
  const vec3 c{b.cx, 0, b.cz};
  MB m = mb();
  m.X = mAt(c, -2.35f);  // +x: where the wind comes from, over the Haarlemmerweg
  auto eight = [&](float ya, float yb, float ra, float rb) {  // flat faces, not a round tower
    for (int i = 0; i < 8; i++) {
      const float p = (i - .5f) * TAU / 8, q = (i + .5f) * TAU / 8;
      const vec3 A{cosf(p) * ra, ya, sinf(p) * ra}, B{cosf(q) * ra, ya, sinf(q) * ra}, C{cosf(q) * rb, yb, sinf(q) * rb}, D{cosf(p) * rb, yb, sinf(p) * rb};
      ijFace(m, A, B, C, D, {cosf((p + q) * .5f), 0, sinf((p + q) * .5f)});
    }
  };
  m.st = brick;
  eight(0, 1.1f, 5.25f, 5.15f);
  m.st = thatch;
  eight(1.1f, 6.f, 5.35f, 4.15f), eight(6.f, 11.6f, 4.15f, 3.05f);
  m.st = green;
  m.cyl({0, 11.4f, 0}, {0, 11.9f, 0}, 3.35f, 3.35f, 16);
  // doors and little white windows
  for (int i : {0, 4}) {
    const float g = i * TAU / 8 + TAU / 8;
    const vec3 n{cosf(g), 0, sinf(g)}, s{-n.z, 0, n.x};
    m.st = green;
    const vec3 p = n * 4.98f, u{-n.x * .5f, 2.1f, -n.z * .5f};
    ijFace(m, p - s * .6f, p + s * .6f, p + s * .6f + u, p - s * .6f + u, n);
  }
  for (int i = 0; i < 8; i += 2)
    for (float y : {4.f, 8.6f}) {
      const float g = i * TAU / 8, r = (y < 6 ? lerp(5.35f, 4.15f, (y - 1.1f) / 4.9f) : lerp(4.15f, 3.05f, (y - 6) / 5.6f)) * .924f + .04f;
      const vec3 n{cosf(g), 0, sinf(g)}, s{-n.z, 0, n.x}, p = n * r + vec3{0, y, 0}, u = vec3{0, .8f, 0} - n * .18f;
      m.st = white;
      ijFace(m, p - s * .36f, p + s * .36f, p + s * .36f + u, p - s * .36f + u, n);
      m.st = S(0x2a3238, M_PLAIN, .2f);
      const vec3 p2 = p + n * .03f + u * .12f;
      ijFace(m, p2 - s * .26f, p2 + s * .26f, p2 + s * .26f + u * .76f, p2 - s * .26f + u * .76f, n);
    }
  // the cap: a thatched boat upside down, its painted front board
  m.st = old;
  for (int i = 0; i < 6; i++) {
    auto rib = [&](float x, float side) { return vec3{x, 11.8f, side * (x > 0 ? 2.7f - x * .22f : 2.7f + x * .32f)}; };
    const float p = -3.4f + i * 1.1f, q = p + 1.1f;
    auto top = [&](float x) { return vec3{x, 14.9f - (x < 0 ? x * x * .13f : 0.f), 0}; };
    for (float s : {-1.f, 1.f}) {
      auto mid = [&](float x) { return vec3{x, 13.7f - (x < 0 ? x * x * .1f : 0.f), rib(x, s).z * .72f}; };
      ijFace(m, rib(p, s), rib(q, s), mid(q), mid(p), {0, .3f, s}), ijFace(m, mid(p), mid(q), top(q), top(p), {0, 1, s * .6f});
    }
  }
  m.st = green;
  for (float s : {-1.f, 1.f}) ijFace(m, {3.2f, 11.8f, 0}, {3.2f, 11.8f, s * 2.f}, {3.2f, 13.7f, s * 1.44f}, {3.2f, 14.9f, 0}, {1, 0, 0});
  m.st = white;
  m.bbox({3.15f, 12.1f, -1.7f}, {3.32f, 12.4f, 1.7f});
  // the tail: long beams from the cap down to the ground, the wheel to haul it round
  const vec3 foot{-8.6f, .7f, 0};
  m.st = white;
  m.cyl({-2.8f, 12.6f, 0}, foot, .16f, .2f, 6);
  m.bbox({-1.7f, 12.3f, -5.2f}, {-1.45f, 12.6f, 5.2f});
  for (float s : {-1.f, 1.f}) m.cyl({-1.6f, 12.4f, s * 5.1f}, foot, .1f, .12f, 6), m.cyl({1.2f, 12.3f, s * 3.4f}, {-1.6f, 12.4f, s * 5.1f}, .08f, .08f, 5);
  m.st = wood;
  for (int i = 0; i < 4; i++) {
    const float g = i * PI / 4;
    m.cyl(foot + vec3{0, .6f + sinf(g) * 1.f, cosf(g) * 1.f}, foot + vec3{0, .6f - sinf(g) * 1.f, -cosf(g) * 1.f}, .05f, .05f, 5);
  }
  // the sails
  const vec3 hub{4.35f, 13.f, 0};
  m.st = wood;
  m.cyl({2.6f, 12.8f, 0}, hub + vec3{.35f, .04f, 0}, .34f, .3f, 8);
  const float SL = 12.2f;
  for (int i = 0; i < 4; i++) {
    const float g = .5f + i * PI / 2;
    const vec3 u{0, sinf(g), cosf(g)}, s{0, cosf(g), -sinf(g)}, h0 = hub + vec3{i & 1 ? .22f : 0.f, 0, 0};
    m.st = white;
    m.cyl(h0, h0 + u * SL, .2f, .1f, 6);
    ijFace(m, h0 + u * 2.2f, h0 + u * SL, h0 + u * SL - s * .42f, h0 + u * 2.2f - s * .5f, {1, 0, 0}), ijFace(m, h0 + u * 2.2f, h0 + u * SL, h0 + u * SL - s * .42f, h0 + u * 2.2f - s * .5f, {-1, 0, 0});
    m.st = wood;
    const int n = fine ? 22 : 8;
    for (int k = 0; k <= n; k++) {
      const vec3 p = h0 + u * lerp(2.2f, SL - .1f, (float)k / n);
      m.cyl(p, p + s * 1.95f + vec3{.12f, 0, 0}, .028f, .028f, 4, false);
    }
    for (float q : {.65f, 1.3f, 1.95f}) m.cyl(h0 + u * 2.2f + s * q, h0 + u * (SL - .1f) + s * q, .025f, .025f, 4, false);
    m.st = cloth;  // half a cloth, rolled towards the beam
    for (float d : {1.f, -1.f}) ijFace(m, h0 + u * 2.3f + vec3{.06f, 0, 0}, h0 + u * (SL - .3f) + vec3{.06f, 0, 0}, h0 + u * (SL - .3f) + s * .5f + vec3{.09f, 0, 0}, h0 + u * 2.3f + s * 1.8f + vec3{.14f, 0, 0}, {d, 0, 0});
  }
  if (fine) gtamsCollision(b.p, b.tri, b.tn, 0, 11.8f);
}
