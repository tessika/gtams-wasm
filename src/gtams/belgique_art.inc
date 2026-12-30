// ---- The painted wall beside Café Belgique (Gravenstraat 2): atlas art ----
// Our own pieces in the spirit of the real wall: two rows of black stencil faces pasted up over a black shopfront, a spray-can
// cat with a boombox, chalk drawings, and a big red paste-up of a black wolf and a girl in a purple hat. 200 px to the metre.
static void belgiqueWallArt(Paint &p) {
  Rng r(77);
  auto P = [&](float x, float y, float s, std::initializer_list<vec2> v) {
    std::vector<vec2> o;
    for (vec2 q : v) o.push_back({x + q.x * s, y + q.y * s});
    return o;
  };
  p.all(0x131316);
  // the pasted-up faces: 7 x 2 sheets
  const float cw = 200, ch = 186;
  p.fill(0xf0eeea, 0, 388, 1400, 372);
  for (int j = 0; j < 2; j++)
    for (int i = 0; i < 7; i++) {
      const float x = i * cw, y = 388 + j * ch, cx = x + cw * .5f, cy = y + ch * .5f;
      const unsigned k = 0x17171a, w = 0xf0eeea;
      p.fill(k, x + 5, y + 5, cw - 10, ch - 10);
      p.fill(w, x + 9, y + 9, cw - 18, ch - 18);
      p.fill(k, x + 12, y + 12, cw - 24, ch - 24);
      p.fill(w, x + 15, y + 15, cw - 30, ch - 30);
      for (float s : {-1.f, 1.f}) {  // hair, brows, eyes, cheek shadows
        p.poly(k, {{cx + s * 84, cy + 77}, {cx + s * 14, cy + 77}, {cx + s * 40, cy + 62}, {cx + s * 60, cy + 40}, {cx + s * 64, cy + 6}, {cx + s * 74, cy - 14}, {cx + s * 84, cy - 10}});
        p.poly(k, {{cx + s * 8, cy + 26}, {cx + s * 14, cy + 40}, {cx + s * 36, cy + 47}, {cx + s * 55, cy + 34}, {cx + s * 34, cy + 36}});
        p.poly(k, {{cx + s * 10, cy + 15}, {cx + s * 27, cy + 27}, {cx + s * 50, cy + 17}, {cx + s * 30, cy + 8}});
        p.disc(w, cx + s * 29, cy + 18, 7, 5);
        p.disc(k, cx + s * 29, cy + 18, 3.4f);
        p.poly(k, {{cx + s * 58, cy - 6}, {cx + s * 62, cy - 30}, {cx + s * 40, cy - 58}, {cx + s * 46, cy - 30}});
        p.poly(k, {{cx + s * 4, cy - 12}, {cx + s * 15, cy - 9}, {cx + s * 13, cy - 19}, {cx + s * 3, cy - 18}});
      }
      p.poly(k, {{cx + 5, cy + 22}, {cx + 11, cy + 12}, {cx + 9, cy - 6}, {cx + 5, cy - 8}});
      p.poly(k, {{cx - 27, cy - 34}, {cx - 8, cy - 27}, {cx, cy - 30}, {cx + 8, cy - 27}, {cx + 27, cy - 34}, {cx + 10, cy - 48}, {cx - 10, cy - 48}});
      p.line(w, cx - 24, cy - 35, cx + 24, cy - 35, 2.2f);
      p.poly(k, {{cx - 20, cy - 58}, {cx + 20, cy - 58}, {cx, cy - 66}});
    }
  for (int i = 0; i < 6; i++) p.disc(0xe89aae, r.r(560, 1380), r.r(400, 720), r.r(12, 32), -1, .75f);  // paint bombs
  for (int i = 0; i < 14; i++) p.line(0xd9d5cc, r.r(0, 1400), r.r(400, 740), r.r(0, 1400), r.r(400, 740), .8f);
  // the cat on the door: orange, big blue eyes, a boombox
  p.fill(0x3a2f28, 14, 0, 276, 380);
  p.fill(0x1f6f92, 24, 8, 256, 362);
  for (int i = 0; i < 26; i++) p.disc(i & 1 ? 0xf2c436 : 0x2fa3c0, r.r(30, 275), r.r(14, 365), r.r(14, 34), -1, .4f);
  p.poly(0xd9791c, {{60, 330}, {74, 372}, {116, 344}});
  p.poly(0xd9791c, {{190, 344}, {232, 372}, {246, 330}});
  p.disc(0xb95d12, 152, 262, 116, 98);
  p.disc(0xf09a26, 152, 266, 108, 90);
  for (float x : {128.f, 152.f, 176.f}) p.poly(0x7a3a0c, {{x - 7, 356}, {x + 7, 356}, {x, 322}});
  for (float s : {-1.f, 1.f}) {
    p.disc(0x16161a, 152 + s * 46, 278, 47);
    p.disc(0xf6f4ee, 152 + s * 46, 278, 42);
    p.disc(0x1c57b8, 152 + s * 42, 274, 30);
    p.disc(0x48a6ea, 152 + s * 42, 268, 22);
    p.disc(0x0c0c10, 152 + s * 42, 274, 13);
    p.disc(0xffffff, 152 + s * 42 - 10, 286, 6);
    for (int k = 0; k < 3; k++) p.line(0xf6e7c8, 152 + s * 34, 214 - k * 9.f, 152 + s * 104, 220 - k * 18.f, 2.4f);
  }
  p.poly(0x2a1712, {{138, 232}, {166, 232}, {152, 216}});
  p.poly(0x5a4a42, {{152, 218}, {112, 196}, {104, 208}, {130, 222}});  // the moustache
  p.poly(0x5a4a42, {{152, 218}, {192, 196}, {200, 208}, {174, 222}});
  p.disc(0xd9791c, 152, 116, 92, 62);
  p.fill(0x14142a, 56, 28, 196, 104);
  p.fill(0x47b4cc, 62, 34, 184, 92);
  for (float x : {98.f, 210.f}) {
    p.disc(0x14142a, x, 72, 33);
    p.disc(0xe8d9a0, x, 72, 26);
    p.disc(0x14142a, x, 72, 15);
  }
  p.fill(0xf3e27a, 134, 92, 40, 24);
  for (int i = 0; i < 5; i++) p.disc(0xf2f2ee, 138 + i * 8.f, 50, 3);
  // chalk on the black boards: a face jug, a bottle, a small sheet
  auto chalk = [&](std::initializer_list<vec2> v, float lw) {
    for (auto q = v.begin(); q + 1 != v.end(); ++q) p.line(0xe9e7e0, q->x, q->y, q[1].x, q[1].y, lw);
  };
  chalk({{360, 356}, {352, 330}, {336, 300}, {332, 262}, {348, 226}, {402, 226}, {418, 262}, {414, 300}, {398, 330}, {392, 356}, {360, 356}}, 4);
  chalk({{414, 300}, {440, 312}, {442, 336}, {420, 350}, {394, 344}}, 4);
  chalk({{348, 296}, {368, 300}}, 3);
  chalk({{384, 300}, {404, 296}}, 3);
  chalk({{376, 292}, {370, 268}, {382, 266}}, 3);
  chalk({{358, 250}, {376, 244}, {396, 252}}, 4);
  p.ring(0xe9e7e0, 358, 286, 7, 2.5f);
  p.ring(0xe9e7e0, 394, 286, 7, 2.5f);
  chalk({{520, 196}, {520, 160}, {500, 120}, {506, 78}, {496, 18}, {560, 18}, {550, 78}, {556, 120}, {536, 160}, {536, 196}, {520, 196}}, 4);
  chalk({{504, 104}, {552, 104}}, 3);
  chalk({{503, 66}, {553, 66}}, 3);
  p.text("BIER", F_MARK, 24, 528, 84, 0xe9e7e0, 44);
  p.fill(0xdcd8cf, 336, 36, 118, 160);
  p.fill(0x1c1c20, 344, 88, 102, 100);
  p.disc(0xdcd8cf, 395, 142, 27, 33);
  for (float s : {-1.f, 1.f}) p.disc(0x1c1c20, 395 + s * 10, 146, 6, 4);
  p.line(0x1c1c20, 384, 124, 406, 124, 4);
  p.text("PURE", F_IMPACT, 34, 395, 70, 0x2f8fd6, 100);
  p.text("MAGIE", F_IMPACT, 34, 395, 40, 0x2f8fd6, 100);
  p.disc(0xe9e7e0, 470, 262, 13, 17);
  p.fill(0xe9e7e0, 462, 226, 17, 26);
  // the red paste-up in its frame
  p.fill(0x060607, 622, 0, 772, 384);
  p.fill(0xa92a20, 636, 0, 744, 372);
  for (int i = 0; i < 60; i++) p.disc(i % 3 ? 0xc8402c : 0x7c1a16, r.r(660, 1360), r.r(10, 350), r.r(14, 46), -1, .22f);
  p.text("SUIKER RUSH", F_IMPACT, 78, 860, 330, 0xf2e9dc, 420, 0, 0x2a0c0a, 5);
  p.text("GEVONDEN VOORWERPEN", F_COND, 20, 860, 284, 0xf6b8a4, 380);
  p.disc(0xf2ede4, 1290, 292, 66);
  p.disc(0xa92a20, 1290, 292, 58);
  p.disc(0xf2ede4, 1290, 292, 50);
  p.disc(0x15151a, 1290, 288, 22, 34);  // the penguin
  p.disc(0xf2ede4, 1290, 280, 13, 24);
  p.disc(0x15151a, 1290, 322, 13);
  p.poly(0xe8941e, {{1300, 326}, {1300, 318}, {1316, 321}});
  p.text("NIETS IS", F_IMPACT, 30, 1150, 330, 0x1a0a0a, 130);
  p.text("WAT HET LIJKT", F_IMPACT, 24, 1150, 300, 0x1a0a0a, 140);
  static const char *line[] = {"FACE IT", "TOXIC", "020 - 1012", "DRIVE", "FACE IT", "NIEMAND"};
  for (int i = 0; i < 6; i++) p.text(line[i], F_COND, 26, 704, 246 - i * 38.f, i & 1 ? 0xf2c9b8 : 0x3a0d0c, 110);
  for (int i = 0; i < 4; i++) {  // small sheets down the right edge
    p.fill(0xeceae4, 1322, 18 + i * 50.f, 48, 42);
    p.disc(0x1a1a1e, 1346, 39 + i * 50.f, 14, 10);
  }
  // the wolf: standing, ears up, head turned to the wall
  const float wx = 780, wy = 8;
  const unsigned fur = 0x17130f;
  p.poly(fur, P(wx, wy, 1, {{60, 250}, {66, 294}, {90, 262}, {112, 262}, {136, 296}, {142, 250}, {150, 214}, {172, 196}, {206, 170}, {220, 120}, {214, 60}, {222, 0}, {196, 0}, {190, 56}, {176, 92}, {160, 60}, {160, 0}, {136, 0}, {134, 66}, {112, 82}, {106, 0}, {80, 0}, {80, 78}, {62, 120}, {56, 170}, {64, 214}}));
  p.disc(fur, wx + 101, wy + 232, 45, 40);
  p.poly(fur, P(wx, wy, 1, {{214, 130}, {252, 84}, {250, 40}, {232, 84}, {212, 96}}));
  for (int i = 0; i < 90; i++) {  // the coat, dry brushed
    const float x = wx + r.r(66, 206), y = wy + r.r(90, 235);
    p.line(i % 3 ? 0x4a3a2a : 0x86684a, x, y, x + r.r(-7, 7), y - r.r(8, 22), 1.6f);
  }
  p.poly(0x3a2c20, P(wx, wy, 1, {{82, 232}, {120, 232}, {112, 196}, {101, 186}, {90, 196}}));
  p.disc(0x0a0808, wx + 101, wy + 198, 9, 7);
  for (float s : {-1.f, 1.f}) p.disc(0xf0b83a, wx + 101 + s * 19, wy + 238, 5.5f, 4);
  // the girl: purple hat, green jacket, blue jeans
  const float gx = 1110, gy = 6;
  p.poly(0x2f62a8, P(gx, gy, 1, {{-6, 118}, {92, 118}, {104, 0}, {58, 0}, {46, 78}, {30, 0}, {-18, 0}}));
  for (int i = 0; i < 16; i++) p.line(0x6f9ad8, gx + r.r(-8, 92), gy + r.r(12, 108), gx + r.r(-8, 92), gy + r.r(12, 108), 1.2f);
  p.fill(0xe8e4dc, gx - 24, gy - 6, 56, 13);
  p.fill(0xe8e4dc, gx + 56, gy - 6, 56, 13);
  p.poly(0x3f7a34, P(gx, gy, 1, {{-8, 104}, {-20, 176}, {6, 212}, {76, 212}, {118, 178}, {128, 112}, {104, 106}, {98, 148}, {92, 104}}));
  p.poly(0x7ab84a, P(gx, gy, 1, {{4, 116}, {-4, 170}, {16, 202}, {34, 204}, {30, 112}}));
  p.line(0x1a2a14, gx + 42, gy + 206, gx + 40, gy + 108, 3);
  p.poly(0x2a1a14, P(gx, gy, 1, {{-4, 250}, {-10, 196}, {12, 206}, {66, 206}, {88, 194}, {84, 250}}));
  p.disc(0xf0cdb2, gx + 40, gy + 240, 33, 36);
  p.disc(0x8d5aa8, gx + 40, gy + 264, 40, 28);
  p.fill(0x6f4488, gx - 1, gy + 250, 82, 13);
  p.disc(0x8d5aa8, gx + 40, gy + 292, 8);
  for (float s : {-1.f, 1.f}) {
    p.disc(0x1c1412, gx + 40 + s * 13, gy + 238, 7, 6);
    p.disc(0xf4f2ee, gx + 38 + s * 13, gy + 240, 2);
  }
  p.line(0x9a3f3a, gx + 33, gy + 219, gx + 47, gy + 219, 4);
  p.disc(0xf0cdb2, gx + 116, gy + 104, 10);
  p.text("ZEG HET NIEMAND", F_COND, 19, 1052, 118, 0x2a0c0a, 90);
}
static void belgiqueSign(Paint &p) {  // the hanging sign: red, three hills and the name
  p.all(0xc01f1c);
  p.frame(0x2a0a08, 5, 8);
  p.poly(0xf6f2ea, {{34, 104}, {84, 150}, {118, 122}, {152, 162}, {196, 122}, {226, 144}, {268, 104}});
  p.poly(0x1a1a1c, {{50, 104}, {86, 134}, {118, 110}, {152, 146}, {194, 110}, {224, 128}, {252, 104}});
  p.text("Caf\u00e9 Belgique", F_BRUSH, 62, 150, 58, 0xffffff, 262);
}
