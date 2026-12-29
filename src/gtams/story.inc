// GTAMS story runtime. One function per job keeps later chapters out of the engine file.
// Add a job: extend story_data.inc, then add a case here. Do not grow Missions::script with Amsterdam lines.
// The drop point of a stop must stand on open, reachable ground: the arrival check is a circle
// around it, so a point left inside a building mass (or in a courtyard) can never be completed.
// gtamsOpenGround spirals out from a door coordinate until the whole arrival circle is clear —
// no mass, no water, and mostly not carriageway — so every pickup and drop is walkable by
// construction. Returns false only when nothing within ~30 m qualifies; callers then skip the spot.
static bool gtamsOpenGround(float &x, float &z, float need = 4.6f) {
  auto clear = [&](float px, float pz) {
    if (gtamsInsideMass(px, pz) || gtamsInWater(px, pz)) return false;
    // The arrival circle must read as pavement, not road: sample its rim and require the
    // carriageway to stay away. A point hard against the traffic lane is still reachable;
    // one in the middle of it is not somewhere a customer stands.
    for (int k = 0; k < 8; k++) {
      float a = TAU * k / 8.f;
      if (gtamsStreetDist(px + cosf(a) * need, pz + sinf(a) * need) < 1.1f) return false;
    }
    return true;
  };
  if (clear(x, z)) return true;
  // Spiral out in rings until open ground shows up. Rings step 1.2 m so nothing slips between
  // them; 26 rings reach ~31 m, past any Amsterdam block.
  for (float r = 1.2f; r <= 31.f; r += 1.2f) {
    const int n = std::max(8, (int)(r * 5.f));
    for (int k = 0; k < n; k++) {
      float a = TAU * k / n + r * .7f;  // the offset keeps successive rings from lining up
      float px = x + cosf(a) * r, pz = z + sinf(a) * r;
      if (clear(px, pz)) {
        x = px;
        z = pz;
        return true;
      }
    }
  }
  return false;
}
// The drop point of a stop: the door coordinate, pushed out to open ground, then stood on the
// ground. The beacon and the arrival check both use this, so what the player sees is always
// what completes the run.
static vec3 gtamsStopSnap(vec3 p) {
  float x = p.x, z = p.z;
  gtamsOpenGround(x, z);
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

// The endless jobs after the tutorial (the roadie loop, taxi, courier, ...) are careers:
// src/gtams/careers.inc.
