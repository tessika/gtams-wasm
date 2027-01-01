// ---- Careers: modular ways to make a living in the city ----
//
// A career is a job loop the player picks: roadie runs to the coffeeshops, a taxi shift, food
// courier work. Every career shares ONE loop, written once below:
//
//     the phone rings -> collect at the pickup -> carry it, against the clock -> deliver -> paid
//
// with reputation as the stake (fast, clean runs build it; losing the load, or being too slow,
// costs it; low rep means fewer, cheaper calls). A career supplies only what is its own: where
// its jobs come from (plan), what it needs to do them (needs), its words, and how it reacts to
// trouble. Adding a career is one GTAMS_CAREERS row plus its plan() — see MAP_EXTEND.md /
// DEV.md "Careers". Rows are append-only: the save file stores the active career's index.
//
// Places come from the map data, never hardcoded spots: coffeeshops (GTAMS_SHOPS), branded
// fronts (GTAMS_RETAIL: food brands, hotels, landmarks), and street points found with the
// queries. A career can name a special kind of place it needs and get it from the same tables.

// GtamsCareerJob / GtamsCareerState live in careers_state.inc (Missions stores them).
struct GtamsCareer {
  const char *id, *title, *pitch;
  int caller, sayer;          // who phones with the jobs; who speaks at the pickup
  bool afterTutorial;         // only once the ROADIE RUN tutorial is done
  bool (*plan)(GtamsCareerState &, GtamsCareerJob &);  // the next job; false = try again shortly
  const char *(*needs)();     // the rule at the pickup: nullptr when met, else the hint shown
  const char *chipCollect, *chipCarry;  // HUD clock chip while collecting / carrying
  const char *collectSay;     // said at the pickup
  const char *doneTitle;      // HUD title on delivery
  const char *thanks[2];      // phone after a delivery
  const char *lostLine;       // too slow
  const char *escapeLine;     // a get-away from the police builds rep (nullptr: it does not)
  float repBustCarrying, repBust;  // rep lost when busted or wiped out with / without the load
  const char *loadLost;       // HUD line when the load goes with him
  float bumpPenalty;          // share of the pay lost per crash while carrying (0: none)
  unsigned color;             // drop beacon / blip colour
  int ride;                   // the vehicle the career provides in front of the player (-1: none)
  unsigned rideCol;           // its paint
  float rideTough;            // its damage divisor (Vehicle::tough): 1 stock
  bool carryKeeps;            // the load never walks off: past the clock it still rides along, the pay runs out instead
  bool passenger;             // a person is the load: they wait at the kerb, get in, and walk to the door at the drop
  int outfit;                 // what the player wears on the job (gHeroOutfit: 0 own clothes, 1 driver's suit, 2 courier hi-vis + cube bag)
};

// ---- shared place helpers ----
// A stop dmin..dmax from `around`, at least `avoidR` from `avoid`, snapped onto the reachable
// navigation graph (nav.inc) for `mode`: a taxi's stops on a street a car can reach from the
// rest of the city, a courier's or roadie's anywhere reachable on foot. Never on water, never on
// a bridge deck, never inside a building.
static bool gtamsCareerStreetPoint(Rng &r, vec3 around, float dmin, float dmax, vec3 avoid, float avoidR, vec3 &out,
                                   int mode = GTAMS_NAV_FOOT) {
  for (int tries = 0; tries < 24; tries++) {
    float a = r.r(0, TAU), d = r.r(dmin, dmax);
    vec2 c{around.x + cosf(a) * d, around.z + sinf(a) * d};
    if (c.x < MAP_X0 + 20 || c.x > MAP_X1 - 20 || c.y < MAP_Z0 + 20 || c.y > MAP_Z1 - 20) continue;
    if (gtamsInWater(c.x, c.y) || gtamsInsideMass(c.x, c.y)) continue;
    vec3 p;
    if (!gtamsNavStop(mode, c.x, c.y, 30, p)) continue;  // y = 1: a probe height for onLand, so the beacon stands on the pavement
    if (len2(flat(p - avoid)) < avoidR * avoidR) continue;
    out = p;
    return true;
  }
  return false;
}
// A door's standing point: escaped to open ground with the whole arrival circle clear.
static vec3 gtamsCareerDoor(float x, float z) {
  gtamsOpenGround(x, z);
  // A door point inside a mass or on the road is not a door (user, 2027-01-01): step it out to the first open
  // point around it, so no story spot is ever hidden inside a building or in the carriageway.
  if (gtamsInsideMass(x, z) || gtamsInCarriage(x, z))
    for (float r = .5f; r <= 6.f; r += .5f)
      for (int k = 0; k < 8; k++) {
        const float a = .785398f * k, nx = x + cosf(a) * r, nz = z + sinf(a) * r;
        if (!gtamsInsideMass(nx, nz) && !gtamsInCarriage(nx, nz) && !gtamsInWater(nx, nz)) return {nx, 1.f, nz};
      }
  return {x, 1.f, z};
}
// The point in front of a retail row's SIGN, on the footway facing its front (user, 2027-01-01): the sign is
// the centre of the front, so a pickup computed from it is visible by design. False when the row has no front
// this wide or nothing open in front of it.
static bool gtamsCareerSignFront(const GtamsRetail &s, vec2 &hit, vec2 &inward) {
  const GtamsMass *m = nullptr;
  float span = 0;
  if (!Kit::gtamsRetailSnap(s, m, hit, inward, span)) return false;
  const vec2 p = hit + inward * 1.8f;
  return span >= 3.f && !gtamsInCarriage(p.x, p.y) && !gtamsInsideMass(p.x, p.y);
}
static bool gtamsCareerInMap(float x, float z, float m = 24) {
  return x > MAP_X0 + m && x < MAP_X1 - m && z > MAP_Z0 + m && z < MAP_Z1 - m;
}
static std::string gtamsCareerWhere(vec3 p, const char *name) {
  const char *street = gtamsStreetName(p.x, p.z);
  return std::string(name) + (street[0] ? std::string(", ") + street : std::string());
}

// Coffeeshops with open, reachable ground around the door (cached per shop; failures only).
static std::array<uint8_t, GTAMS_SHOPS_N> gtamsShopReach{};
static bool gtamsShopReachable(int i) {
  if (gtamsShopReach[i]) return gtamsShopReach[i] == 1;
  const GtamsShop &s = GTAMS_SHOPS[i];
  float x = s.x, z = s.z;
  gtamsShopReach[i] = gtamsOpenGround(x, z) ? 1 : 2;
  return gtamsShopReach[i] == 1;
}
// Branded places by kind, from GTAMS_RETAIL: the food counters a courier collects at, and the
// destinations a taxi fare asks for (hotels first, then the big names).
static bool gtamsIsFoodBrand(const char *b) {
  static const char *FOOD[] = {"McDonald's", "KFC", "Burger King", "FEBO", "Smullers", "Subway", "New York Pizza",
                               "Manneken Pis", "Maoz", "D\u00e9lifrance", "Wok to Walk", "Wok To Go", "Five Guys", "Domino's",
                               "Chipsy King", "The Mexican", "Dragon City", "La Stego", "Leonidas", "Jamin", "The Stroopist"};
  for (const char *f : FOOD)
    if (!strcmp(b, f)) return true;
  // The delivery-story kitchens and every restaurant or pizza board (user, 2027-01-01): the courier collects
  // at a real kitchen, so the pool is the boards' trade, not a list that goes stale with the data.
  const int f = Kit::gtamsRetailFascia(b);
  if (f >= 0) {
    const char t = Kit::fascias()[f].trade;
    return t == 'r' || t == 'p';
  }
  return false;
}
static bool gtamsIsHotelBrand(const char *b) { return Kit::gtamsIsHotelFascia(Kit::gtamsRetailFascia(b)); }  // any hotel board
static std::vector<const GtamsRetail *> gtamsRetailWhere(bool (*keep)(const char *)) {
  std::vector<const GtamsRetail *> v;
  for (int i = 0; i < GTAMS_RETAIL_N; i++) {
    const GtamsRetail &s = GTAMS_RETAIL[i];
    if (s.status == 0 && gtamsCareerInMap(s.x, s.z) && keep(s.brand)) v.push_back(&s);
  }
  return v;
}

// ---- career: ROADIE (the coffeeshop runs; behaviour as before the registry) ----
static bool gtamsRoadiePlan(GtamsCareerState &S, GtamsCareerJob &q) {
  const float rep = sat(S.rep / 100);
  std::vector<const GtamsShop *> pool;
  for (int i = 0; i < GTAMS_SHOPS_N; i++) {
    const GtamsShop &s = GTAMS_SHOPS[i];
    if (s.status != 0 || !gtamsCareerInMap(s.x, s.z) || !gtamsShopReachable(i)) continue;
    if (q.last == &s) continue;
    pool.push_back(&s);
  }
  if (pool.empty()) return false;
  const GtamsShop *s = pool[S.r.i((int)pool.size())];
  q.drop = gtamsCareerDoor(s->x, s->z);
  if (!gtamsCareerStreetPoint(S.r, q.drop, 50, 230, q.drop, 40, q.pickup)) return false;  // nowhere to collect: another shop shortly
  q.last = s;
  float dist = len(flat(q.drop - q.pickup));
  q.pay = (long)(60 + dist * .45f + S.runs * 4) * (long)(.55f + .45f * rep);
  q.left = 70 + dist * .55f + 40 * rep;
  const char *street = gtamsStreetName(q.drop.x, q.drop.z);
  q.call = fmt("%s is low. Collect the packs and bring them over. %s%s on the line.", s->name, street[0] ? street : "The marked spot",
               q.left > 150 ? " You have a while." : " Clock is running.");
  q.what = gtamsCareerWhere(q.drop, s->name);
  q.collectGoal = fmt("Collect the packs for %s", s->name);
  q.deliverGoal = fmt("Deliver to %s", s->name);
  q.dropName = s->name;
  q.payNote = fmt("Roadie run: %s", s->name);
  return true;
}

// ---- career: TAXI (fares hail from the street and ask for a real destination) ----
static const char *gtamsTaxiNeeds() { return hero.mode == PM_CAR && hero.veh >= 0 ? nullptr : "Get a car: fares do not walk."; }
static bool gtamsTaxiPlan(GtamsCareerState &S, GtamsCareerJob &q) {
  const float rep = sat(S.rep / 100);
  // The fare waits on a street a car can reach (the car graph's connected streets).
  if (!gtamsCareerStreetPoint(S.r, hero.p, 60, 260, hero.p, 30, q.pickup, GTAMS_NAV_CAR)) return false;
  // Destinations: hotels and branded places 250..1100 m away; a hotel when one is in range.
  std::vector<const GtamsRetail *> hotels = gtamsRetailWhere(gtamsIsHotelBrand), any = gtamsRetailWhere([](const char *) { return true; });
  std::vector<const GtamsRetail *> pool;
  for (auto *v : {&hotels, &any}) {
    for (const GtamsRetail *s : *v) {
      float d = len(vec2{s->x - q.pickup.x, s->z - q.pickup.z});
      if (d > 250 && d < 1100 && s != q.last) pool.push_back(s);
    }
    if (!pool.empty() && S.r.chance(.4f)) break;  // often a hotel, not always
  }
  // A cab stops in the street outside, not at the door: the destination must have a car-reachable
  // street within 45 m, or it is not offered.
  const GtamsRetail *s = nullptr;
  for (int tries = 0; tries < 16 && !pool.empty() && !s; tries++) {
    const int k = S.r.i((int)pool.size());
    if (gtamsNavStop(GTAMS_NAV_CAR, pool[k]->x, pool[k]->z, 45, q.drop)) s = pool[k], q.door = gtamsCareerDoor(s->x, s->z);
    else pool.erase(pool.begin() + k);
  }
  if (!s) return false;
  q.last = s;
  float dist = len(flat(q.drop - q.pickup));
  q.pay = (long)((18 + dist * .32f) * (.7f + .3f * rep));
  q.left = 45 + dist * .12f + 20 * rep;
  q.call = fmt("Fare waiting on %s. Wants %s. Pick them up.", gtamsStreetName(q.pickup.x, q.pickup.z)[0] ? gtamsStreetName(q.pickup.x, q.pickup.z) : "the marked corner", s->sign);
  q.what = "Fare to " + gtamsCareerWhere(q.drop, s->sign);
  q.collectGoal = "Pick up the fare";
  q.deliverGoal = fmt("Drive the fare to %s", s->sign);
  q.dropName = s->sign;
  q.payNote = fmt("Taxi fare: %s", s->sign);
  return true;
}

// ---- career: FIETSFOOD courier (collect at a real food counter, deliver to a doorstep) ----
// A vehicle is optional (user, 2027-01-01): the courier collects and delivers on foot just as
// well — only the player matters at a pickup or a door. A ride is offered in front of him,
// never required.
static const char *gtamsCourierNeeds() { return nullptr; }
static bool gtamsCourierPlan(GtamsCareerState &S, GtamsCareerJob &q) {
  const float rep = sat(S.rep / 100);
  std::vector<const GtamsRetail *> food = gtamsRetailWhere(gtamsIsFoodBrand), pool;
  for (const GtamsRetail *s : food) {
    float d = len(vec2{s->x - hero.p.x, s->z - hero.p.z});
    if (d < 700 && s != q.last) pool.push_back(s);
  }
  // The counter must open onto something reachable on foot, and the collect point itself — in front of the
  // shop's SIGN on the footway facing it (user, 2027-01-01), the door point only as a fallback — must be
  // reachable too: a pickup the player cannot walk to is not a job. The pool is every retail row whose
  // board is a restaurant or pizza trade, the delivery-story kitchens among them; adding a kitchen needs no
  // code here (see the KITCHENS comment in the fascias builder, kit.inc side of gtams.cpp).
  const GtamsRetail *s = nullptr;
  vec3 path, pick{};
  vec2 hit{}, inward{};
  for (int tries = 0; tries < 16 && !pool.empty() && !s; tries++) {
    const int k = S.r.i((int)pool.size());
    const GtamsRetail *c = pool[k];
    if (!gtamsNavStop(GTAMS_NAV_FOOT, c->x, c->z, 25, path)) {
      pool.erase(pool.begin() + k);
      continue;
    }
    const vec3 p = gtamsCareerSignFront(*c, hit, inward) ? vec3{hit.x + inward.x * 1.8f, 1.f, hit.y + inward.y * 1.8f}
                                                         : gtamsCareerDoor(c->x, c->z);
    if (!gtamsNavStop(GTAMS_NAV_FOOT, p.x, p.z, 6, path)) {
      pool.erase(pool.begin() + k);
      continue;
    }
    s = c;
    pick = p;
  }
  if (!s) return false;
  q.pickup = pick;
  if (!gtamsCareerStreetPoint(S.r, q.pickup, 140, 600, q.pickup, 100, q.drop)) return false;  // the customer's doorstep
  q.last = s;
  float dist = len(flat(q.drop - q.pickup));
  q.pay = (long)((9 + dist * .06f + S.runs * .5f) * (.6f + .4f * rep));
  // The clock (user, 2027-01-01): time scales with the distance and knows there will be
  // accidents. Only the fancy houses run a hard clock — past it dispatch cancels the job;
  // every other kitchen (pizza, fast food, and whatever comes next) gets a loose one: past it
  // the order goes cold and the pay drops by the second, but the job is never lost. A new
  // fancy house joins FANCY by its board name; loose is the default for everyone else.
  static const char *FANCY[] = {"Tandoori Expresso", "Tandoori Restaurante", "Kam Yum", "Kibbutz Grill", "Roti Shoppe"};
  bool fancy = false;
  for (const char *f : FANCY)
    if (!strcmp(s->sign, f)) fancy = true;
  q.left = fancy ? 70.f + dist * .38f + 10.f * rep : 140.f + dist * .8f;
  q.loose = !fancy;
  q.call = fmt("New order at %s. Pick it up hot.", s->sign);
  q.what = "Order from " + gtamsCareerWhere(q.pickup, s->sign);
  q.collectGoal = fmt("Collect the order at %s", s->sign);
  const char *street = gtamsStreetName(q.drop.x, q.drop.z);
  q.deliverGoal = fmt("Deliver the order%s%s", street[0] ? " to " : "", street);
  q.dropName = "CUSTOMER";
  q.payNote = fmt("FietsFood order: %s", s->sign);
  return true;
}

// The registry. Append only: the save file stores the active career's index.
static const GtamsCareer GTAMS_CAREERS[] = {
    {"roadie", "ROADIE", "Coffeeshop runs for Mina: collect the packs, deliver, stay out of sight.", C_MINA, C_DEX, true, gtamsRoadiePlan,
     nullptr, "COLLECT", "GOODS", "Packs in the bag. Move.", "DELIVERED",
     {"Smooth. The shop sends its thanks — and the next one is already ringing.", "Good run. Keep it up and the good drops stay yours."},
     "The shop bought elsewhere. Try not to make a habit of it.", "Word is you got away. The shops notice.", 25, 8,
     "The packs went with you. The shops remember.", 0, 0x7af08a, -1, 0, 1.f, false, false, 0},
    {"taxi", "TAXI DRIVER", "Dot's dispatch: pick up fares across the centre, drive them where they ask. Smooth rides tip.", C_DOT, C_FARE, false,
     gtamsTaxiPlan, gtamsTaxiNeeds, "PICKUP", "FARE", "Evening. And easy on the corners, please.", "FARE PAID",
     {"Good ride. Dispatch has another one coming.", "Fare's happy. Stay on the line."}, "The fare took a tram. Faster next time.", nullptr, 15, 8,
     "Your fare ran off.", .12f, 0xf5c518, VK_CAB, 0xeee8da, 4.f, true, true, 1},
    {"courier", "FIETSFOOD COURIER", "Bea's FietsFood: collect orders at the food counters, get them to the door while they are hot.", C_BEA,
     C_BEA, false, gtamsCourierPlan, gtamsCourierNeeds, "COLLECT", "ORDER", "Bag's closed. Go go go.", "DELIVERED",
     {"Five stars. Next order's in.", "Customer says thanks. Keep pedalling."}, "Order went cold. They cancelled.", nullptr, 10, 6,
     "The order is lost.", .08f, 0xff7a3a, VK_SCOOTER, 0xff7a3a, 2.5f, false, false, 2},
    // No plan(): no story, no calls, no jobs, until another career is picked.
    {"unemployed", "UNEMPLOYED", "No story, no calls, no jobs. The city is yours until you pick a career.", C_MINA, C_MINA, false, nullptr, nullptr, "", "", "", "",
     {"", ""}, "", nullptr, 0, 0, "", 0, 0x9ad0ff, -1, 0, 1.f, false, false, 0},
};
static const int GTAMS_CAREER_N = (int)(sizeof GTAMS_CAREERS / sizeof GTAMS_CAREERS[0]);
static_assert(GTAMS_CAREER_N <= Missions::CAREER_SLOTS, "grow Missions::CAREER_SLOTS");

// ---- the shared loop ----
// The career's own ride: a cab for the taxi shift, a scooter for FietsFood. It is handed over in
// front of the player when the career starts (menu pick, NEW GAME, CONTINUE), is kept by the
// streamer (mission flag), and any other suitable vehicle works too. Wreck it during a job and
// the job is lost; a fresh one is provided.
bool Missions::careerRideOk() const {
  return careerRide.i >= 0 && cars.v[careerRide.i].on && cars.v[careerRide.i].gen == careerRide.gen;
}
void Missions::careerDropRide() {
  if (careerRideOk() && hero.veh != careerRide.i) {
    cars.v[careerRide.i].mission = false;
    cars.remove(careerRide.i);
  }
  careerRide = Slot();
}
void Missions::careerProvide() {
  const GtamsCareer &C = GTAMS_CAREERS[career];
  if (C.ride < 0) return;
  if (careerRideOk() && !cars.v[careerRide.i].wrecked && len(cars.v[careerRide.i].p - hero.p) < 60) return;  // still at hand
  if (hero.riding() && hero.veh >= 0 && cars.v[hero.veh].kind == C.ride && !cars.v[hero.veh].wrecked) return;  // already in a working one
  if (C.needs && !C.needs() && hero.veh >= 0 && !cars.v[hero.veh].wrecked) return;  // driving something else that does the job: his choice
  careerDropRide();
  // A free spot a few metres ahead, else to either side or behind: dry, open, off the buildings.
  const vec3 f = yawDir(hero.yaw), sd{-f.z, 0, f.x};
  const vec3 tries[4] = {f * 5.5f, sd * 4.5f, sd * -4.5f, f * -5.f};
  for (const vec3 &o : tries) {
    vec3 p = hero.p + o;
    if (!gtamsAside(&p.x, &p.z, VEH[C.ride].half.x + .4f) || gtamsInWater(p.x, p.z) || gtamsInsideMass(p.x, p.z)) continue;
    bool wet = false;  // the whole vehicle on land, clear of the quay edge
    for (float u : {-1.f, 1.f})
      for (float v : {-1.f, 1.f}) {
        const vec3 q = p + f * (u * (VEH[C.ride].half.x + .8f)) + sd * (v * (VEH[C.ride].half.z + .8f));
        wet |= gtamsInWater(q.x, q.z);
      }
    if (wet) continue;
    for (auto &c : cars.v)
      if (c.on && c.driver < 0 && c.id != hero.veh && !c.mission && len(c.p - p) < VEH[C.ride].half.x + c.s().half.x + .6f) cars.remove(c.id);
    const int i = cars.spawn(C.ride, onLand(p), hero.yaw, VM_PARKED, rgb(C.rideCol));
    if (i < 0) continue;
    cars.v[i].mission = true;
    cars.v[i].tough = C.rideTough;
    careerRide = {i, cars.v[i].gen};
    gDash.hint(fmt("Your %s is here. Hop in.", VEH[C.ride].name), 4);
    return;
  }
}
// Every way a job can fail ends here: the clock chip and the goal go, rep drops, dispatch rests
// for a while, and a fresh ride is handed over as soon as he is back on his feet. Nothing is left
// half-running, so the next call always comes.
void Missions::careerLose(const char *title, const std::string &line, float cool, float rep) {
  GtamsCareerState &S = cs[career];
  S.job.on = S.job.carry = false;
  gDash.clearJob();  // the goal, its GPS line and the clock chip go with the job
  act[CAREER_ACT].on = false;  // the waiting passenger leaves too
  S.cool = cool;
  S.rep = std::max(0.f, S.rep - rep);
  if (title) {
    gDash.say(title, line, 0xff5a4a, 4.5f);
    snd.play(SX_FAILED, .5f);
  }
  rideDue = true;
}
void Missions::careerPick(int i) {
  GtamsCareerJob &q = cs[career].job;
  q.on = q.carry = false;
  gDash.clearJob();
  act[CAREER_ACT].on = false;
  careerDropRide();
  rideDue = true;
  career = (i % GTAMS_CAREER_N + GTAMS_CAREER_N) % GTAMS_CAREER_N;
  pickedCareer = career;  // survives NEW GAME / CONTINUE (Saves::apply)
  scripted = GTAMS_CAREERS[career].afterTutorial;
  // A scripted story job in progress (the roadie tutorial) belongs to the roadie: a career that
  // does not run the story drops it, quietly, so the new career's calls can start.
  if (!scripted && cur >= 0) {
    save.m = -1;
    clean();
    cur = -1;
    story = false;
    restT = 0;
    gDash.clearJob();
  }
  cs[career].cool = 4;
  const GtamsCareer &C = GTAMS_CAREERS[career];
  if (!C.plan) call.clear();  // nobody rings somebody without a job
  gDash.say("CAREER", C.title, C.color, 3);
}
void Missions::careerStart() {
  const GtamsCareer &C = GTAMS_CAREERS[career];
  GtamsCareerState &S = cs[career];
  GtamsCareerJob q;
  q.last = S.job.last;
  if (!C.plan(S, q)) {
    S.cool = 6;  // no job could be planned around here: try again shortly
    return;
  }
  q.on = true;
  S.job = q;
  rideDue = true;  // the career's ride is put back in front of him if he left it behind (careerProvide keeps one within 60 m)
  phone(C.caller, q.call);
  gDash.say("NEW JOB", q.what, 0xffd040, 3.5f);
  snd.play(SX_PAGER, .5f);
}
void Missions::careerStep(float dt) {
  const GtamsCareer &C = GTAMS_CAREERS[career];
  GtamsCareerState &S = cs[career];
  GtamsCareerJob &q = S.job;
  if (!C.plan) return;  // unemployed: free roaming
  if (C.afterTutorial && !(done & 1)) return;
  if (rideDue && inPlay && !hero.dead && !hero.busted) {
    careerProvide();
    rideDue = false;
  }
  if (q.on) {
    // A wreck ends the job: the vehicle he is in, or the career's own ride while he is not
    // driving something else. A fresh ride is put in front of him (careerLose).
    // A burnt-out wreck is removed after a while: a ride that is no longer there counts as wrecked.
    const bool inWreck = hero.veh >= 0 && cars.v[hero.veh].on && cars.v[hero.veh].wrecked;
    const bool rideDead = careerRide.i >= 0 && (!careerRideOk() || cars.v[careerRide.i].wrecked);
    // The career's ride dying ends the job only while he is actually in one: a courier on foot
    // (user, 2027-01-01: only the player matters) does not lose it to a parked bike in traffic.
    const bool rideGone = C.ride >= 0 && rideDead && hero.riding() && !(hero.veh >= 0 && hero.veh != careerRide.i && !cars.v[hero.veh].wrecked);
    const bool fareCarGone = q.carry && q.fareVeh >= 0 &&
                             (!cars.v[q.fareVeh].on || cars.v[q.fareVeh].gen != q.fareGen || cars.v[q.fareVeh].wrecked);
    if (q.carry && q.fareVeh >= 0 && !fareCarGone && len(flat(cars.v[q.fareVeh].p - hero.p)) > 300) {
      careerLose("FARE LOST", "You left your fare sitting in the cab. They called another one.", 12, C.repBustCarrying);
      return;
    }
    if (fareCarGone) {
      careerLose("FARE LOST", "Your fare climbed out of the wreck and limped off. No pay.", 12, C.repBustCarrying);
      return;
    }
    if (inWreck || rideGone) {
      const char *what = inWreck ? cars.v[hero.veh].s().name : VEH[C.ride].name;
      careerLose("JOB LOST", fmt("The %s is wrecked. Dispatch pulled the job.", what), 12, 6);
      return;
    }
  }
  if (q.on) {
    q.left -= dt;
    q.bumpT = std::max(0.f, q.bumpT - dt);
    gDash.timer = std::max(0.f, q.left);
    gDash.countName = q.late ? "LATE" : q.carry ? C.chipCarry : C.chipCollect;
    gDash.countMax = 0;
    if (q.left <= 0 && q.carry && C.carryKeeps) {
      // A fare in the back does not vanish: past the clock the ride goes on and the pay runs out.
      if (!q.late) {
        q.late = true;
        gDash.hint("You're late. The meter's still running, the fare's patience isn't: the pay drops by the second.", 4);
        snd.play(SX_FAILED, .3f);
      }
    } else if (q.left <= 0) {
      if (q.loose) {
        // A loose clock (pizza, fast food — user, 2027-01-01): the order goes cold instead of
        // being cancelled, and the pay runs out past it, the same way a fare's patience does.
        if (!q.late) {
          q.late = true;
          gDash.hint("The order's going cold. They'll still take it, but the pay drops by the second.", 4);
          snd.play(SX_FAILED, .3f);
        }
      } else {
        careerLose("JOB LOST", C.lostLine, 20 + (1 - sat(S.rep / 100)) * 25, 6);
        return;
      }
    }
    if (!q.carry) {
      const vec3 p = onLand(q.pickup);
      goal(p, q.collectGoal, 2.6f);
      const char *need = C.needs ? C.needs() : nullptr;
      if (need && len2(flat(p - hero.p)) < 40 * 40) gDash.hint(need, .2f);
      if (C.passenger) {
        // The fare stands at the kerb while he is near; stop beside them and they walk over and get in.
        CastMember &a = act[CAREER_ACT];
        const float d = len(flat(p - hero.p));
        if (!a.on && d < 150 && Driver::loaded(p)) {
          vec3 kerb = p;
          gtamsAside(&kerb.x, &kerb.z, .35f);  // the stop is on the carriageway: the fare waits on the pavement beside it
          a.put(C_FARE, kerb + vec3{0, .5f, 0}, 0, S.r.next());
          a.face = atan2f(hero.p.z - a.p.z, hero.p.x - a.p.x);
        } else if (a.on && d > 220)
          a.on = false;
        if (a.on && !need && hero.veh >= 0) {
          const Vehicle &c = cars.v[hero.veh];
          const float dc = len(flat(a.p - c.p));
          if (dc < 10 && fabsf(c.speed()) < 1.5f) {
            a.walk(c.at({-.4f, 0, c.local(a.p).z > 0 ? 1.5f : -1.5f}), 2.4f);
            if (dc < 3.f) {
              a.on = false;
              snd.play(SX_DOOR);
              q.carry = true;
              q.fareVeh = hero.veh;
              q.fareGen = c.gen;
              say(C.sayer, C.collectSay);
            }
          } else if (dc < 30 && fmodf(gTime, 2.f) < dt)
            a.face = atan2f(c.p.z - a.p.z, c.p.x - a.p.x);  // they watch the cab come
          if (dc < 14 && fabsf(c.speed()) >= 1.5f) gDash.hint("Stop next to the fare", .2f);
        }
        return;
      }
      const float reach = hero.riding() ? 5.5f : 3.2f;  // a car's centre stops a little further from the kerb
      if (!need && at(p, reach)) {
        q.carry = true;
        snd.play(SX_CHECKPOINT, .55f);
        say(C.sayer, C.collectSay);
      }
      return;
    }
    // Carrying: the drop stays tracked hard (big ring, named blip, the route line).
    const vec3 d = onLand(q.drop);
    goal(d, q.deliverGoal, 5.f);
    beacons.add(d, 5.f, C.color);
    gDash.blip(d, C.color, BI_GOAL, true, q.dropName.c_str());
    bool arrived = at(d, hero.riding() ? 6.f : 4.2f);
    if (C.passenger && arrived) {
      // The fare rides in their cab: arriving in another car, or on foot, does not count.
      if (hero.veh != q.fareVeh) {
        gDash.hint("Your fare is still in the other car.", .3f);
        arrived = false;
      } else if (fabsf(cars.v[hero.veh].speed()) > 1.5f) {
        gDash.hint("Stop to let the fare out", .3f);
        arrived = false;
      } else {
        const Vehicle &c = cars.v[hero.veh];
        CastMember &a = act[CAREER_ACT];
        a.put(C_FARE, c.at({-.4f, 0, 1.6f}), c.yaw(), S.r.next());
        a.walk(q.door, 1.6f, true);  // out of the cab and off to the door, then gone
        snd.play(SX_DOOR);
      }
    }
    if (arrived) {
      q.on = q.carry = false;
      gDash.clearJob();
      S.runs++;
      S.rep = q.late ? std::max(0.f, S.rep - 3) : std::min(100.f, S.rep + 5);  // late still counts as done, but costs rep
      long pay = (long)(q.pay * std::max(.4f, 1 - q.bumps * C.bumpPenalty));
      if (q.late) pay = (long)(pay * sat(1 + q.left / 40.f));  // late: nothing left after 40 s over the clock
      S.cool = 8 + (1 - sat(S.rep / 100)) * 20;
      places.pay(pay, q.payNote.c_str());
      gDash.say(C.doneTitle, fmt("%s%s  ·  rep %d", GTAMS_CUR, commas(pay).c_str(), (int)lroundf(S.rep)), C.color, 4);
      snd.play(SX_CASH, .6f);
      phone(C.caller, C.thanks[S.r.chance(.5f) ? 0 : 1]);
    }
    return;
  }
  // Between jobs: no goal, no GPS line, no clock chip; rep trickles back, then the phone rings again.
  gDash.clearJob();
  S.rep = std::min(100.f, S.rep + dt * .12f);
  // The career's ride wrecked between jobs: replace it before the next call, not after.
  if (C.ride >= 0 && careerRideOk() && cars.v[careerRide.i].wrecked && !rideDue) rideDue = true;
  S.cool -= dt;
  if (S.cool <= 0 && inPlay && cur < 0 && !hero.dead && !hero.busted && restT <= 0) careerStart();
}
void Missions::careerEvents() {
  const GtamsCareer &C = GTAMS_CAREERS[career];
  if (!C.plan) {
    call.clear();
    return;
  }
  GtamsCareerState &S = cs[career];
  GtamsCareerJob &q = S.job;
  for (auto &e : gEvents.last) {
    if (e.type == EV_ESCAPED && e.by == 0 && C.escapeLine) {
      S.rep = std::min(100.f, S.rep + 2);
      gDash.hint(fmt("%s  ·  rep +2", C.escapeLine), 3);
    }
    if (e.type == EV_CRASH && e.by == 0 && q.on && q.carry && C.bumpPenalty > 0 && q.bumpT <= 0) {
      q.bumps++;
      q.bumpT = 1.5f;
      gDash.hint(fmt("Easy. That one comes off the pay  ·  -%d%%", (int)lroundf(C.bumpPenalty * 100)), 2);
    }
    // Wasted and busted are hero-only events; both arrive with by = -1.
    // Either way the job is over, and he gets a fresh ride once he is back on his feet.
    if (e.type == EV_BUSTED || e.type == EV_WASTED) {
      const char *how = e.type == EV_BUSTED ? "BUSTED" : "WIPED OUT";
      if (q.on && q.carry)
        careerLose("LOAD LOST", fmt("%s  ·  rep -%d", C.loadLost, (int)C.repBustCarrying), 18, C.repBustCarrying);
      else if (q.on)
        careerLose("JOB LOST", fmt("%s. Dispatch gave the job to someone else.", how), 12, C.repBust);
      else
        rideDue = true;
    }
  }
}
