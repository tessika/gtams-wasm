// GTAMS story runtime. One function per job keeps later chapters out of the engine file.
// Add a job: extend story_data.inc, then add a case here. Do not grow Missions::script with Amsterdam lines.
// The drop point of a stop: the door coordinate, pushed out of any building mass onto the kerb,
// then stood on the ground. The beacon and the arrival check both use this, so what the player
// sees is always what completes the run — a point left inside a mass can never be reached.
static vec3 gtamsStopSnap(vec3 p) {
  float x = p.x, z = p.z;
  if (gtamsInsideMass(x, z)) gtamsAside(&x, &z, .8f);
  return onLand({x, 1.f, z});
}
static void gtamsDeliver(Missions &job, const GtamsStop *stops, int n, const char *doneLine) {
  if (job.st == 0) {
    if (job.fresh) {
      job.phone(C_MINA, job.cur == 0 ? "You are hired as a roadie. Pick up the refill packs on the Nieuwmarkt. Deliver them. Do not get caught."
                                     : "Next packs are ready. Same rule: drop them off and stay out of sight.");
    }
    const vec3 p = gtamsStopSnap(GTAMS_PICKUP);
    job.goal(p, "Pick up the refill packs", 2.4f);
    if (job.at(p, 3.f)) {
      job.say(C_DEX, "Packs are in. Keep the drops quiet.");
      job.next();
    }
    return;
  }
  if (job.st == 1) {
    police.cap = 2.f;
    if (hero.heat >= 2.f) {
      job.fail("Caught with the packs. The run is off.");
      return;
    }
    const int i = std::min(job.cnt, n - 1);
    const GtamsStop &stop = stops[i];
    if (job.fresh) job.phone(C_MINA, "Next drop is marked. Walk it in and leave.");
    // The beacon stands on the snapped point; so must the check. A raw door coordinate can sit
    // inside a mass or across a wall, and then nobody can walk within range and the run stalls.
    const vec3 d = gtamsStopSnap(stop.at);
    char line[96];
    std::snprintf(line, sizeof line, "Deliver to %s  %d/%d", stop.shop, i + 1, n);
    job.goal(d, line, 3.2f);
    // The packs are in his hands for this whole leg: keep the drop hard on the map — a big ring
    // and a named blip — so it can never be the stop that goes unmarked.
    beacons.add(d, 4.5f, 0x7af08a);
    gDash.blip(d, 0x7af08a, BI_GOAL, true, stop.shop);
    // Walk into the bubble and the drop is done — no keypress to discover or miss. The check sits
    // a little outside the drawn ring, so stepping into the light always completes the run.
    if (job.at(d, 4.2f)) {
      job.cnt++;
      job.enter = true;
      if (job.cnt >= n) job.next();
    }
    return;
  }
  job.pass(doneLine);
}

void Missions::gtamsScript(float dt) {
  (void)dt;
  if (cur == 0) gtamsDeliver(*this, GTAMS_RUN0, GTAMS_RUN0_N, "The shops are stocked. Another run will come.");
  else pass();
}

// ---------------------------------------------------------------------------
// The roadie loop. After the tutorial the city simply keeps ordering: a random
// coffeeshop runs low, Mina rings, and there is a run to make — collect at one
// spot, deliver to the shop, before the clock runs out. Nothing is scripted:
// the shops come from the baked OSM table, the pickup is a random street point
// not too far from the drop. Reputation is the stake — clean drops and clean
// get-aways from the police build it, getting busted or wiped with the goods
// dents it, and a low rep means fewer calls and worse pay.
// ---------------------------------------------------------------------------

// The drop point of a shop: its OSM door, nudged to the kerb so the beacon stands on
// pavement instead of inside the mass. Falls back to the door itself when the queries
// find nowhere better.
static vec3 gtamsRoadieDrop(const GtamsShop &s) {
  vec2 p{s.x, s.z};
  float x = p.x, z = p.y;
  if (!gtamsInsideMass(x, z)) return {x, 1.f, z};
  gtamsAside(&x, &z, .8f);
  return {x, 1.f, z};
}

// A random street point 50..230 m from the drop, on dry pavement, near a carriageway.
static bool gtamsRoadiePickup(Missions::Roadie &q, vec3 &out) {
  for (int tries = 0; tries < 24; tries++) {
    float a = q.r.r(0, TAU), d = q.r.r(50, 230);
    vec2 c{q.drop.x + cosf(a) * d, q.drop.z + sinf(a) * d};
    if (c.x < MAP_X0 + 20 || c.x > MAP_X1 - 20 || c.y < MAP_Z0 + 20 || c.y > MAP_Z1 - 20) continue;
    if (gtamsInWater(c.x, c.y) || gtamsInsideMass(c.x, c.y)) continue;
    float street = gtamsStreetDist(c.x, c.y);
    if (street > 24) continue;  // must be a street-side point, not the middle of a park
    vec3 p{c.x, 1.f, c.y};
    p = Player::dryNear(p);
    if (len2(flat(p - q.drop)) < 40 * 40) continue;
    out = p;
    return true;
  }
  return false;
}

// The next call. Pay and patience scale with the distance and with reputation: a trusted
// roadie gets the long runs at good money; a man who keeps getting lifted gets short,
// cheap errands and has to wait for them.
void Missions::roadieStart() {
  Roadie &q = roadie;
  const float rep = sat(q.rep / 100);  // 0..1
  // Shop candidates: open, inside the baked city, not the same one twice in a row.
  std::vector<const GtamsShop *> pool;
  for (int i = 0; i < GTAMS_SHOPS_N; i++) {
    const GtamsShop &s = GTAMS_SHOPS[i];
    if (s.status != 0) continue;
    if (s.x < MAP_X0 + 24 || s.x > MAP_X1 - 24 || s.z < MAP_Z0 + 24 || s.z > MAP_Z1 - 24) continue;
    if (q.shop && !strcmp(s.id, q.shop->id)) continue;
    pool.push_back(&s);
  }
  if (pool.empty()) return;
  const GtamsShop *s = pool[q.r.i((int)pool.size())];
  q.shop = s;
  q.drop = gtamsRoadieDrop(*s);
  if (!gtamsRoadiePickup(q, q.pickup)) {
    q.shop = nullptr;
    q.cool = 6;  // nowhere to collect around that shop: try a different one shortly
    return;
  }
  float dist = len(flat(q.drop - q.pickup));
  q.pay = (long)(60 + dist * .45f + q.runs * 4) * (long)(.55f + .45f * rep);
  q.left = 70 + dist * .55f + 40 * rep;  // seconds: more room for the far runs, and for a trusted roadie
  q.carry = false;
  q.on = true;
  const char *street = gtamsStreetName(q.drop.x, q.drop.z);
  std::string what = std::string(s->name) + (street[0] ? std::string(", ") + street : std::string());
  phone(C_MINA, fmt("%s is low. Collect the packs and bring them over. %s%s on the line.", s->name, street[0] ? street : "The marked spot",
                    q.left > 150 ? " You have a while." : " Clock is running."));
  gDash.say("NEW JOB", what, 0xffd040, 3.5f);
  snd.play(SX_PAGER, .5f);
}

// One tick of the loop: the clock, the two bubbles, and what reputation does.
void Missions::roadieStep(float dt) {
  Roadie &q = roadie;
  if (q.on) {
    q.left -= dt;
    gDash.timer = std::max(0.f, q.left);  // the HUD chip counts down and turns red under ten seconds
    gDash.countName = q.carry ? "GOODS" : "COLLECT";
    gDash.countMax = 0;
    if (q.left <= 0) {
      // Too slow. No fine, but word gets around: a longer wait and a little rep lost.
      q.on = q.carry = false;
      gDash.timer = -1;
      gDash.countName.clear();
      q.cool = 20 + (1 - sat(q.rep / 100)) * 25;
      q.rep = std::max(0.f, q.rep - 6);
      gDash.say("JOB LOST", "The shop bought elsewhere. Try not to make a habit of it.", 0xff5a4a, 4);
      snd.play(SX_FAILED, .5f);
      return;
    }
    if (!q.carry) {
      // The beacon stands on the snapped point; the check must use that same point, or a drop
      // that resolves across a wall can never be reached and the run stalls for good. The check
      // sits a little outside the drawn ring, so walking into the light always completes the run.
      const vec3 p = onLand(q.pickup);
      goal(p, fmt("Collect the packs for %s", q.shop->name), 2.6f);
      if (at(p, 3.2f)) {
        q.carry = true;
        snd.play(SX_CHECKPOINT, .55f);
        say(C_DEX, "Packs in the bag. Move.");
      }
      return;
    }
    // Carrying: the goods are the stake, so the drop stays tracked hard — a big beacon ring, a
    // goal marker on the map, and the yellow route line, every tick until it is handed over.
    const vec3 d = onLand(q.drop);
    goal(d, fmt("Deliver to %s", q.shop->name), 5.f);
    beacons.add(d, 5.f, 0x7af08a);  // a second, greener ring: the drop reads from across the block
    gDash.blip(d, 0x7af08a, BI_GOAL, true, q.shop->name);
    if (at(d, 4.2f)) {
      q.on = q.carry = false;
      gDash.timer = -1;
      gDash.countName.clear();
      q.runs++;
      q.rep = std::min(100.f, q.rep + 5);
      long pay = q.pay;
      q.cool = 8 + (1 - sat(q.rep / 100)) * 20;  // a trusted roadie barely waits; a shaky one hears less
      places.pay(pay, fmt("Roadie run: %s", q.shop->name).c_str());
      gDash.say("DELIVERED", fmt("%s%s  ·  rep %d", GTAMS_CUR, commas(pay).c_str(), (int)lroundf(q.rep)), 0x7af08a, 4);
      snd.play(SX_CASH, .6f);
      phone(C_MINA, q.r.chance(.5f) ? "Smooth. The shop sends its thanks — and the next one is already ringing."
                                    : "Good run. Keep it up and the good drops stay yours.");
    }
    return;
  }
  // Between jobs: the clock chip is off, rep trickles back, then the phone rings again.
  gDash.timer = -1;
  gDash.countName.clear();
  q.rep = std::min(100.f, q.rep + dt * .12f);
  q.cool -= dt;
  if (q.cool <= 0 && inPlay && cur < 0 && !hero.dead && !hero.busted && restT <= 0) roadieStart();
}

// Reputation events: a clean get-away builds it; being lifted with the goods costs it.
void Missions::roadieEvents() {
  Roadie &q = roadie;
  for (auto &e : gEvents.last) {
    if (e.type == EV_ESCAPED && e.by == 0) {
      q.rep = std::min(100.f, q.rep + 2);
      gDash.hint("Word is you got away. The shops notice.  ·  rep +2", 3);
    }
    // Wasted and busted are hero-only events; both arrive with by = -1.
    if (e.type == EV_BUSTED || e.type == EV_WASTED) {
      if (q.on && q.carry) {
        q.on = q.carry = false;
        q.cool = 18;
        q.rep = std::max(0.f, q.rep - 25);
        gDash.say("GOODS LOST", "The packs went with you. The shops remember.  ·  rep -25", 0xff5a4a, 4.5f);
      } else if (q.on) {
        q.on = q.carry = false;
        q.cool = 12;
        q.rep = std::max(0.f, q.rep - 8);
      }
    }
  }
}