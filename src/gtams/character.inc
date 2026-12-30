// The character editor: the player's own look instead of the default hero (DEV.md 1.2c).
//
// A character is a small flat record of whole numbers, one per row of CHAR_FIELD. The page (web/index.html) builds its
// controls from that table, stores the record and reads and writes the .json files; everything is clamped here, so a
// value from a file can never leave its range. "Gira la moda": four wheels (head, top, bottom, shoes) turn through the
// clothes that the game's own people wear. Their strips are cut from the generators that dress everybody (citizenLook,
// roleLook, castLook ...), so new clothes given to those turn up here by themselves.
enum CharKind { CK_CHOICE, CK_SWITCH, CK_SLIDER, CK_COLOUR };
enum CharStrip { CS_NONE, CS_HEAD, CS_TOP, CS_BOTTOM, CS_SHOES, CS_N };
static const char *CHAR_TAB[] = {"Clothes", "Body", "Face", "Extras"};
static const char *CHAR_WHEEL[] = {"Head", "Top", "Bottom", "Shoes"};
enum CharField {
  CF_BODY, CF_HEIGHT, CF_WEIGHT, CF_BELLY, CF_SKIN,
  CF_FACE, CF_HAIR, CF_HAIRC, CF_BEARD, CF_GLASSES,
  CF_HAT, CF_HATC, CF_CAPBACK, CF_PHONES,
  CF_TOP, CF_TOPC, CF_TOP2C, CF_TRIMC, CF_SLEEVES, CF_OPEN, CF_STRIPES, CF_PRINT,
  CF_BOTTOM, CF_BOTTOMC, CF_FIT,
  CF_SHOE, CF_SHOEC, CF_SOLEC,
  CF_BAG, CF_BAGC,
  CF_SCARF, CF_TIE, CF_CAMERA, CF_POUCH, CF_BELT, CF_VEST, CF_APRON, CF_BADGE, CF_PATCH, CF_BRASS, CF_POLITIE,
  CF_WORK,
  CF_N
};
// key: the name in the file, never changed. lo, hi: the range; for a choice hi is its last option. Options are only ever
// added at the end, so that older files keep their meaning. tab: where the control stands. strip: which wheel turns it.
struct CharRow {
  const char *key, *label;
  int tab, kind, lo, hi, strip;
  const char *opt;
};
static const CharRow CHAR_FIELD[CF_N] = {
    {"body", "Body", 1, CK_CHOICE, 0, 1, CS_NONE, "Man|Woman"},
    {"height", "Height", 1, CK_SLIDER, 90, 106, CS_NONE, ""},   // the range of the people in the street
    {"weight", "Weight", 1, CK_SLIDER, 90, 122, CS_NONE, ""},
    {"belly", "Belly", 1, CK_SLIDER, 0, 110, CS_NONE, ""},
    {"skin", "Skin", 1, CK_COLOUR, 0, 0xffffff, CS_NONE, ""},
    {"face", "Face", 2, CK_CHOICE, 0, 4, CS_NONE, "Classic|Round|Long|Slim|Square"},
    {"hair", "Hair", 2, CK_CHOICE, 0, 9, CS_NONE, "Short|Long|Afro|Shaved|Ponytail|Bob|Spiky|Cornrows|Receding|Bun"},
    {"hairColour", "Hair colour", 2, CK_COLOUR, 0, 0xffffff, CS_NONE, ""},
    {"beard", "Beard", 2, CK_CHOICE, 0, 3, CS_NONE, "None|Goatee|Full|Stubble"},
    {"glasses", "Glasses", 2, CK_SWITCH, 0, 1, CS_NONE, ""},
    {"hat", "Hat", 0, CK_CHOICE, 0, 8, CS_HEAD, "No hat|Beanie|Cap|Bucket hat|Fedora|Hood up|Service cap|Hard hat|Cook's hat"},
    {"hatColour", "Hat colour", 0, CK_COLOUR, 0, 0xffffff, CS_HEAD, ""},
    {"capBack", "Cap backwards", 0, CK_SWITCH, 0, 1, CS_HEAD, ""},
    {"headphones", "Headphones", 0, CK_SWITCH, 0, 1, CS_HEAD, ""},
    {"top", "Top", 0, CK_CHOICE, 0, 6, CS_TOP, "T-shirt|Hoodie|Jacket|Long coat|Suit|Puffer|Track top"},
    {"topColour", "Colour", 0, CK_COLOUR, 0, 0xffffff, CS_TOP, ""},
    {"secondColour", "Sleeves, shirt, scarf", 0, CK_COLOUR, 0, 0xffffff, CS_TOP, ""},
    {"trimColour", "Tie, stripes, tights", 0, CK_COLOUR, 0, 0xffffff, CS_TOP, ""},
    {"longSleeves", "Long sleeves", 0, CK_SWITCH, 0, 1, CS_TOP, ""},
    {"open", "Worn open", 0, CK_SWITCH, 0, 1, CS_TOP, ""},
    {"stripes", "Stripes", 0, CK_SWITCH, 0, 1, CS_TOP, ""},
    {"print", "XXX print", 0, CK_SWITCH, 0, 1, CS_TOP, ""},
    {"bottom", "Bottom", 0, CK_CHOICE, 0, 3, CS_BOTTOM, "Trousers|Shorts|Skirt and tights|Skirt"},
    {"bottomColour", "Colour", 0, CK_COLOUR, 0, 0xffffff, CS_BOTTOM, ""},
    {"fit", "Fit", 0, CK_SLIDER, 100, 160, CS_BOTTOM, ""},
    {"shoes", "Shoes", 0, CK_CHOICE, 0, 2, CS_SHOES, "Sneakers|Leather shoes|Boots"},
    {"shoeColour", "Colour", 0, CK_COLOUR, 0, 0xffffff, CS_SHOES, ""},
    {"soleColour", "Soles", 0, CK_COLOUR, 0, 0xffffff, CS_SHOES, ""},
    {"bag", "Bag", 3, CK_CHOICE, 0, 3, CS_NONE, "None|Backpack|Shoulder bag|Delivery cube"},
    {"bagColour", "Bag colour", 3, CK_COLOUR, 0, 0xffffff, CS_NONE, ""},
    {"scarf", "Scarf", 3, CK_SWITCH, 0, 1, CS_TOP, ""},
    {"tie", "Collar and tie", 3, CK_SWITCH, 0, 1, CS_TOP, ""},
    {"camera", "Camera", 3, CK_SWITCH, 0, 1, CS_TOP, ""},
    {"pouch", "Waist pouch", 3, CK_SWITCH, 0, 1, CS_TOP, ""},
    {"belt", "Duty belt", 3, CK_SWITCH, 0, 1, CS_TOP, ""},
    {"vest", "Safety vest", 3, CK_SWITCH, 0, 1, CS_TOP, ""},
    {"apron", "Apron", 3, CK_SWITCH, 0, 1, CS_TOP, ""},
    {"badge", "Badge", 3, CK_SWITCH, 0, 1, CS_TOP, ""},
    {"patch", "Shoulder patches", 3, CK_SWITCH, 0, 1, CS_TOP, ""},
    {"brass", "Brass buttons", 3, CK_SWITCH, 0, 1, CS_TOP, ""},
    {"politie", "Police stripes", 3, CK_SWITCH, 0, 1, CS_TOP, ""},
    {"work", "On a job, wear", 3, CK_CHOICE, 0, 1, CS_NONE, "Work clothes|Own clothes"},
};
// A control that does nothing with these clothes is not shown: it needs field f at one of the options in mask.
struct CharNeed {
  int of, f, mask;
};
static const CharNeed CHAR_NEED[] = {{CF_HATC, CF_HAT, ~1}, {CF_CAPBACK, CF_HAT, 1 << 2}, {CF_BAGC, CF_BAG, ~1}, {CF_SLEEVES, CF_TOP, 1 << 0},
                                     {CF_OPEN, CF_TOP, 1 << 2 | 1 << 3 | 1 << 5 | 1 << 6}, {CF_PRINT, CF_BAG, 1 << 0 | 1 << 2}, {CF_FIT, CF_BOTTOM, 1 << 0 | 1 << 1}};
struct CharRec {
  int v[CF_N];
};
static const int CHAR_BAG[] = {0, 1, 4, 5};  // Look::bag of each option; what is carried in a hand is in the way of handlebars and weapons
static const int CHAR_WEAR[] = {WR_SCARF, WR_TIE, WR_CAMERA, WR_POUCH, WR_BELT, WR_VEST, WR_APRON, WR_BADGE, WR_PATCH, WR_BRASS, WR_POLITIE};  // from CF_SCARF on

static int charClamp(int f, double v) {
  const CharRow &r = CHAR_FIELD[f];
  return v >= r.lo ? v <= r.hi ? (int)(v + .5) : r.hi : r.lo;  // not a number ends at lo
}
static CharRec charOf(const Look &l) {
  auto c = [](vec3 k) { return (int)(sat(k.x) * 255 + .5f) << 16 | (int)(sat(k.y) * 255 + .5f) << 8 | (int)(sat(k.z) * 255 + .5f); };
  CharRec r{};
  int *v = r.v;
  v[CF_BODY] = l.fem;
  v[CF_HEIGHT] = (int)(l.scale * 100 + .5f);
  v[CF_WEIGHT] = (int)(l.bulk * 100 + .5f);
  v[CF_BELLY] = (int)(l.belly * 100 + .5f);
  v[CF_SKIN] = c(l.skin);
  v[CF_FACE] = l.face;
  v[CF_HAIR] = l.hairT;
  v[CF_HAIRC] = c(l.hair);
  v[CF_BEARD] = l.beard;
  v[CF_GLASSES] = l.glasses;
  v[CF_HAT] = l.hatT;
  v[CF_HATC] = c(l.hat);
  v[CF_CAPBACK] = l.capBack && l.hatT == 2;
  v[CF_PHONES] = l.phones;
  v[CF_TOP] = l.topT;
  v[CF_TOPC] = c(l.top);
  v[CF_TOP2C] = c(l.top2);
  v[CF_TRIMC] = c(l.trim);
  v[CF_SLEEVES] = l.longS;
  v[CF_OPEN] = l.open;
  v[CF_STRIPES] = l.stripes;
  v[CF_PRINT] = l.hero && !l.plain;
  v[CF_BOTTOM] = l.skirt ? l.trim.x == l.skin.x ? 3 : 2 : l.wear & WR_SHORTS ? 1 : 0;
  v[CF_BOTTOMC] = c(l.pants);
  v[CF_FIT] = (int)(l.baggy * 100 + .5f);
  v[CF_SHOE] = l.shoeT;
  v[CF_SHOEC] = c(l.shoe);
  v[CF_SOLEC] = c(l.sole);
  for (int i = 0; i < 4; i++)
    if (CHAR_BAG[i] == l.bag) v[CF_BAG] = i;
  v[CF_BAGC] = c(l.bagC);
  for (int i = 0; i < 11; i++) v[CF_SCARF + i] = (l.wear & CHAR_WEAR[i]) != 0;
  for (int i = 0; i < CF_N; i++) v[i] = charClamp(i, v[i]);
  return r;
}
static Look charLook(const CharRec &r) {
  const int *v = r.v;
  Look l;
  l.hero = true;
  l.fem = v[CF_BODY];
  l.scale = v[CF_HEIGHT] * .01f;
  l.bulk = v[CF_WEIGHT] * .01f;
  l.belly = v[CF_BELLY] * .01f;
  l.skin = rgb(v[CF_SKIN]);
  l.face = v[CF_FACE];
  l.hairT = v[CF_HAIR];
  l.hair = rgb(v[CF_HAIRC]);
  l.beard = v[CF_BEARD];
  l.glasses = v[CF_GLASSES];
  l.hatT = v[CF_HAT];
  l.hat = rgb(v[CF_HATC]);
  l.capBack = v[CF_CAPBACK];
  l.phones = v[CF_PHONES];
  l.topT = v[CF_TOP];
  l.top = rgb(v[CF_TOPC]);
  l.top2 = rgb(v[CF_TOP2C]);
  l.trim = v[CF_BOTTOM] == 3 ? l.skin : rgb(v[CF_TRIMC]);  // bare legs under a skirt: the renderer draws them in the trim colour
  l.longS = v[CF_SLEEVES];
  l.open = v[CF_OPEN];
  l.stripes = v[CF_STRIPES];
  l.plain = !v[CF_PRINT];
  l.skirt = v[CF_BOTTOM] > 1;
  l.wear = v[CF_BOTTOM] == 1 ? WR_SHORTS : 0;
  l.pants = rgb(v[CF_BOTTOMC]);
  l.baggy = v[CF_FIT] * .01f;
  l.shoeT = v[CF_SHOE];
  l.shoe = rgb(v[CF_SHOEC]);
  l.sole = rgb(v[CF_SOLEC]);
  l.bag = CHAR_BAG[v[CF_BAG]];
  l.bagC = rgb(v[CF_BAGC]);
  for (int i = 0; i < 11; i++)
    if (v[CF_SCARF + i]) l.wear |= CHAR_WEAR[i];
  return l;
}
static Look charDefault() {  // the hero in his own clothes, whatever job is on and whatever has been edited
  const int job = gHeroOutfit;
  const bool own = gHeroOwnOn;
  gHeroOutfit = 0;
  gHeroOwnOn = false;
  const Look l = skaterLook();
  gHeroOutfit = job;
  gHeroOwnOn = own;
  return l;
}

struct CharEditor {
  struct Model {
    CharRec r;
    const char *who;
  };
  bool open = false;
  CharRec rec{};
  std::vector<Model> model;       // everybody the strips are cut from; made when the editor opens for the first time
  std::vector<int> strip[CS_N];   // the models with something of their own there
  int at[CS_N] = {};              // which one each wheel shows
  Rng r{1};
  int out_ = 0, pose = 0;         // which outfit is on; how the character stands
  int man[3] = {0, 0, -1}, woman[3] = {0, 0, -1};  // hair, beard and hat of either, for turning back
  float yaw = 0, turnAt = 0, twirl = -1, glad = 0, phase = 0, cx = .5f, cy = .5f, room = .9f, close = 0, zoom = 0, t = 0;  // the turntable, and the free part of the picture
  std::string out;

  void init() {
    if (!model.empty()) return;
    r = Rng((int)fmod(emscripten_get_now() * 7, 1e6) + 1);
    auto add = [&](const Look &l, const char *who) { model.push_back({charOf(l), who}); };
    add(charDefault(), "The skater");
    for (int job = 1; job < 3; job++) {
      const int was = gHeroOutfit;
      const bool own = gHeroOwnOn;
      gHeroOutfit = job;
      gHeroOwnOn = false;
      add(skaterLook(), job == 1 ? "Taxi driver" : "FietsFood courier");
      gHeroOutfit = was;
      gHeroOwnOn = own;
    }
    for (int i = C_DEX; i < C_FARE; i++) add(castLook(i), CAST_NAME[i]);
    static const char *ROLE[RL_N] = {"", "Police", "Builder", "Tourist", "Cook", "Nurse", "Doorman", "Courier", "Clerk"};
    Rng q(2002);
    for (int k = 0; k < 3; k++)
      for (int i = RL_COP; i < RL_N; i++) add(roleLook(i, q), ROLE[i]);
    for (int i = 0; i < 4; i++) add(thugLook(q, i), "The crew");
    add(bootLook(q), "Lott's man");
    for (int i = 0; i < 4; i++) add(riyadhLook(q), "Traveller");
    for (int i = 0; i < 48; i++) add(citizenLook(q), "In the street");
    for (int s = CS_HEAD; s < CS_N; s++)
      for (int i = 0; i < (int)model.size(); i++) {
        bool seen = false;
        for (int k : strip[s]) seen |= same(model[k].r, model[i].r, s);
        if (!seen) strip[s].push_back(i);
      }
  }
  static bool same(const CharRec &a, const CharRec &b, int s) {
    const int hat = s == CS_HEAD && !a.v[CF_HAT] && !b.v[CF_HAT];
    for (int i = 0; i < CF_N; i++)
      if (CHAR_FIELD[i].strip == s && a.v[i] != b.v[i] && !(hat && i == CF_HATC)) return false;  // the colour of no hat is all one
    return true;
  }
  void find() {  // turns every wheel to what the character has on
    for (int s = CS_HEAD; s < CS_N; s++)
      for (int k = 0; k < (int)strip[s].size(); k++)
        if (same(model[strip[s][k]].r, rec, s)) at[s] = k;
  }
  void wear() {  // from the record to the player
    gHeroOwn = charLook(rec);
    gHeroOwnAtWork = rec.v[CF_WORK];
    gHeroOwnOn = true;
    player.look = skaterLook();
  }
  void reset() {
    gHeroOwnOn = false;
    rec = charOf(charDefault());
    find();
    player.look = skaterLook();
  }
  void turn(int s, int by) {
    const int n = (int)strip[s].size();
    at[s] = ((at[s] + by) % n + n) % n;
    const CharRec &m = model[strip[s][at[s]]].r;
    for (int i = 0; i < CF_N; i++)
      if (CHAR_FIELD[i].strip == s) rec.v[i] = m.v[i];
    wear();
  }
  // A whole outfit from the street or the story: clothes, hat, shoes and bag on the player's own body.
  const char *outfit(int by) {
    std::vector<int> all;
    for (int i = 0; i < (int)model.size(); i++) {
      bool seen = !strcmp(model[i].who, "In the street");
      for (int k : all) seen |= !strcmp(model[k].who, model[i].who);
      if (!seen) all.push_back(i);
    }
    const int n = (int)all.size();
    const Model &m = model[all[out_ = ((out_ + by) % n + n) % n]];
    if (by) {
      for (int i = 0; i < CF_N; i++)
        if (CHAR_FIELD[i].strip != CS_NONE || i == CF_BAG || i == CF_BAGC) rec.v[i] = m.r.v[i];
      find();
      wear();
    }
    bool on = true;
    for (int s = CS_HEAD; s < CS_N; s++) on &= same(m.r, rec, s);
    return on ? m.who : "Your own mix";
  }
  void gender(bool f) {  // hair and beard change with it, and come back when it is changed back
    int *v = rec.v, *from = v[CF_BODY] ? woman : man, *to = f ? woman : man;
    if ((v[CF_BODY] != 0) == f) return;
    from[0] = v[CF_HAIR], from[1] = v[CF_BEARD], from[2] = 1;
    if (to[2] < 0) {
      static const int W_[] = {4, 1, 5, 9};
      to[0] = f ? W_[r.i(4)] : 0, to[1] = f ? 0 : r.i(4);
    }
    v[CF_BODY] = f, v[CF_HAIR] = to[0], v[CF_BEARD] = to[1];
    wear();
  }
  void flourish(int kind) {
    if (kind < 3 && twirl < 0) twirl = 0;
    if (kind == 2) glad = 1.6f;
    if (kind == 2) snd.play(SX_STAR, .5f);
    else snd.play(SX_TAPE, .22f, 0, kind == 3 ? 1.5f : 1.1f);
  }
  void person(int keep) {  // somebody else altogether, dressed by the wheels, but for what is locked
    if (!(keep & 16)) {
      CharRec p = charOf(citizenLook(r));
      for (int k = 0; k < 60 && p.v[CF_BODY] != rec.v[CF_BODY]; k++) p = charOf(citizenLook(r));  // the switch above the picture stays where it is
      p.v[CF_FACE] = r.i(CHAR_FIELD[CF_FACE].hi + 1);
      for (int i = 0; i < CF_N; i++)
        if (CHAR_FIELD[i].strip == CS_NONE && i != CF_WORK) rec.v[i] = p.v[i];
      wear();
    }
    for (int s = CS_HEAD; s < CS_N; s++)
      if (!(keep >> (s - 1) & 1)) turn(s, r.i((int)strip[s].size()));
  }
  const char *label(int s) {
    static const int F[CS_N] = {0, CF_HAT, CF_TOP, CF_BOTTOM, CF_SHOE};
    const char *p = CHAR_FIELD[F[s]].opt;
    for (int k = rec.v[F[s]]; k > 0; k--) p = strchr(p, '|') + 1;
    out.assign(p, strcspn(p, "|"));
    const Model &m = model[strip[s][at[s]]];
    if (same(m.r, rec, s)) out += std::string("\n") + m.who;
    return out.c_str();
  }
  // The table for the page. A colour field comes with the colours that the game's people have there, a hue at a time.
  const char *schema() {
    init();
    const CharRec def = charOf(charDefault());
    auto esc = [](const char *s) { return "\"" + std::string(s) + "\""; };
    out = "{\"format\":\"gtams-character\",\"version\":1,\"tabs\":[";
    for (const char *t_ : CHAR_TAB) out += (t_ == CHAR_TAB[0] ? "" : ",") + esc(t_);
    out += "],\"wheels\":[";
    for (const char *w : CHAR_WHEEL) out += (w == CHAR_WHEEL[0] ? "" : ",") + esc(w);
    out += "],\"fields\":[";
    for (int f = 0; f < CF_N; f++) {
      const CharRow &c = CHAR_FIELD[f];
      out += std::string(f ? "," : "") + "{\"key\":" + esc(c.key) + ",\"label\":" + esc(c.label) + ",\"options\":" + esc(c.opt);
      for (const CharNeed &q : CHAR_NEED)
        if (q.of == f) out += fmt(",\"need\":%d,\"mask\":%d", q.f, q.mask);
      out += fmt(",\"tab\":%d,\"kind\":%d,\"lo\":%d,\"hi\":%d,\"strip\":%d,\"def\":%d,\"colours\":[", c.tab, c.kind, c.lo, c.hi, c.strip, def.v[f]);
      if (c.kind == CK_COLOUR) {
        std::vector<int> col;
        for (auto &m : model)
          if (std::find(col.begin(), col.end(), m.r.v[f]) == col.end() && col.size() < 40) col.push_back(m.r.v[f]);
        auto key = [&](int h) {  // greys first, then round the colour wheel; skin and hair simply from light to dark
          const int a = h >> 16, b = h >> 8 & 255, d = h & 255, hi = std::max(a, std::max(b, d)), lo = std::min(a, std::min(b, d));
          if (f == CF_SKIN || f == CF_HAIRC || hi - lo < 26) return -(a * 3 + b * 6 + d) / 10 - 1000;
          const float e = (float)(hi - lo), hue = hi == a ? (b - d) / e : hi == b ? 2 + (d - a) / e : 4 + (a - b) / e;
          return (int)((hue < 0 ? hue + 6 : hue) * 4) * 1000 - hi;
        };
        std::sort(col.begin(), col.end(), [&](int a, int b) { return key(a) < key(b); });
        for (size_t i = 0; i < col.size(); i++) out += fmt(i ? ",%d" : "%d", col[i]);
      }
      out += "]}";
    }
    out += "]}";
    return out.c_str();
  }

  // How the character stands: 0 at ease, 1 walking on the spot, 2 dancing, 3 hands up, 4 shadow boxing.
  Skel stand(vec3 p, float a, const Look &l, float dt) {
    const float was = gTime;
    gTime = t;  // the world's clock stands still behind the editor
    phase += dt * 1.35f * 4.75f;
    glad = std::max(0.f, glad - dt);
    Skel k;
    if (pose == 1) k = walkSkel(p, a, phase, 1.35f, 0, 0, false, l, 0);
    else if (pose == 2 || glad > 0) k = walkSkel(p, a + (pose == 2 ? .35f * sinf(t * 2.1f) : 0), 0, 0, 0, pose == 2 ? 1.f : sat(glad * 2), false, l, 0);
    else if (pose == 3) k = clipSkel(p, a, CL_HANDSUP, .5f + .5f * sinf(t * .9f), l);
    else if (pose == 4) {
      static const Clip *c[] = {&CL_JAB, &CL_CROSS, &CL_HOOK, &CL_KICK};
      const float q = t / .75f;
      k = clipSkel(p, a, *c[(int)q & 3], (q - floorf(q)) * .75f, l, 1);
    } else k = sized(solveBody(moveBody(p, a, Move(), l, t)), p, l.scale);
    gTime = was;
    return k;
  }
  // The turntable: a round stand over the roofs of the Nieuwmarkt in the light of the late afternoon.
  // Nothing of the game moves meanwhile; the hour and the weather are only borrowed.
  void frame(float dt, GLuint fb, int pw, int ph, float scale) {
    t += dt;
    zoom += (close - zoom) * (1 - expf(-dt * 7));
    turnAt += (yaw - turnAt) * (1 - expf(-dt * 12));
    if (twirl >= 0 && (twirl += dt / .55f) >= 1) twirl = -1;
    const float hour = gEnv.hour, rain = gEnv.rain, wet = gEnv.wet, fog = gEnv.fog;
    gEnv.hour = 17.4f;
    gEnv.rain = gEnv.wet = gEnv.fog = 0;
    R.resize(std::max(64, (int)(pw * scale)), std::max(64, (int)(ph * scale)));
    R.insts.clear();
    R.lights.clear();
    R.parts.clear();
    const vec3 p{GTAMS_SPAWN.x, 34, GTAMS_SPAWN.z}, f = yawDir(FACE), side = cross(f, vec3{0, 1, 0});
    View v;
    v.fov = .42f;
    const float tall = lerp(2.15f, .72f, zoom) / std::max(.2f, room), d = tall * .5f / tanf(v.fov * .5f), wide = tall * pw / std::max(1, ph);
    const float size = gHeroOwnOn ? gHeroOwn.scale : 1.f;
    v.at = p + vec3{0, lerp(.93f, 1.60f * size, zoom) + (cy - .5f) * tall, 0} + side * ((cx - .5f) * wide);  // off the middle by as much as the panel takes
    v.eye = v.at + f * d + vec3{0, d * .10f, 0};
    W.draw(v.eye, norm(v.at - v.eye));
    static Mesh m;
    m.clear();
    MB b(&m);
    b.st = S(0x24222a, M_PLAIN, .6f);
    b.cyl(p - vec3{0, .14f, 0}, p - vec3{0, .012f, 0}, .74f, .74f, 48);
    b.st = S(0xfbb51c, M_PLAIN, .5f);
    b.cyl(p - vec3{0, .012f, 0}, p, .70f, .70f, 48);
    b.st = S(0x3a3742, M_PLAIN, .7f);
    b.cyl(p, p + vec3{0, .002f, 0}, .64f, .64f, 48);
    const Look l = gHeroOwnOn ? gHeroOwn : charDefault();
    drawPerson(b, stand(p, FACE + turnAt + (twirl >= 0 ? TAU * smooth(0, 1, twirl) : 0), l, dt), l, 0);
    R.dyn.upload(m, true);
    R.render(v, p + vec3{0, .8f, 0}, fb, pw, ph);
    gEnv.hour = hour;
    gEnv.rain = rain;
    gEnv.wet = wet;
    gEnv.fog = fog;
  }
  static constexpr float FACE = 1.4f;  // towards the late sun, with the Waag and the Nicolaaskerk behind
};
static CharEditor charEd;
