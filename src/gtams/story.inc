// GTAMS story runtime. One function per job keeps later chapters out of the engine file.
// Add a job: extend story_data.inc, then add a case here. Do not grow Missions::script with Amsterdam lines.
static void gtamsDeliver(Missions &job, const GtamsStop *stops, int n, const char *doneLine) {
  if (job.st == 0) {
    if (job.fresh) {
      job.phone(C_MINA, job.cur == 0 ? "You are hired as a roadie. Pick up the refill packs on the Nieuwmarkt. Deliver them. Do not get caught."
                                     : "Next packs are ready. Same rule: drop them off and stay out of sight.");
    }
    job.goal(GTAMS_PICKUP, "Pick up the refill packs", 2.4f);
    if (job.at(GTAMS_PICKUP, 2.6f)) {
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
    char line[96];
    std::snprintf(line, sizeof line, "Deliver to %s  %d/%d", stop.shop, i + 1, n);
    job.goal(stop.at, line, 3.2f);
#if GTAMS
    // The drop completes with a GET IN at the marked coffeeshop, no interior needed yet.
    if (job.at(stop.at, 3.4f)) {
      const GtamsShop *sh = gtamsShopAt(hero.p, 6.f);
      gDash.hint(sh ? std::string("E: GET IN, ") + sh->name : "E: GET IN", .2f);
      if (gKeys.act) {
        gKeys.act = false;
        job.cnt++;
        job.enter = true;
        if (job.cnt >= n) job.next();
      }
    }
#else
    if (job.at(stop.at, 3.4f)) {
      job.cnt++;
      job.enter = true;
      if (job.cnt >= n) job.next();
    }
#endif
    return;
  }
  job.pass(doneLine);
}

void Missions::gtamsScript(float dt) {
  (void)dt;
  if (cur == 0) gtamsDeliver(*this, GTAMS_RUN0, GTAMS_RUN0_N, "The shops are stocked. Another run will come.");
  else if (cur == 1) gtamsDeliver(*this, GTAMS_RUN1, GTAMS_RUN1_N, "Second run is done. The city can take more drops later.");
  else pass();
}
