// ---- Public transport: GVB bus lines (lines 16, 24, 7 and 1) ----
// A line is a fixed path along the car-reachable streets (nav.inc's car graph) between two stops.
// One bus drives it at bus pace, waits at each end and drives back. It is moved along the path
// directly (not by the traffic AI, whose car network the car-free centre still splits), sits on
// the ground under it and faces along it; other traffic and walkers treat it as an obstacle.
// If the player takes it over, wrecks it or it leaves the pool, the line lets it go and puts a
// fresh bus on the route a little later. More lines: another GtamsBusLine with its two stops.
struct GtamsBusLine {
  const char *name;
  std::vector<vec2> via;  // the stops and turning points, first and last are the end stops (local metres)
  std::vector<vec3> path;
  std::vector<float> at;  // distance along path at each point
  int car = -1, old = -1;  // the bus on the line; the one it let go (cleared before the next)
  uint32_t gen = 0, oldGen = 0;
  float s = 0, dir = 1, wait = 0, respawn = 0;
  bool built = false;

  void build() {
    // Along the street, not by shortest path: the bus follows its waypoints, sampled every 5 m and
    // snapped onto the carriageway, so it keeps to the street through the curves.
    built = true;
    path.clear();
    for (size_t k = 0; k + 1 < via.size(); k++) {
      const vec2 p0 = via[k], p1 = via[k + 1];
      const float L = len(p1 - p0);
      for (float d = 0; d < L; d += 5.f) {
        const vec2 q = gtamsSnapToStreet(p0.x + (p1.x - p0.x) * (d / L), p0.y + (p1.y - p0.y) * (d / L), 10.f);
        if (path.empty() || len(flat(path.back() - vec3{q.x, 0, q.y})) > 1.f) path.push_back({q.x, 0, q.y});
      }
    }
    path.push_back({via.back().x, 0, via.back().y});
    at.assign(path.size(), 0.f);
    for (size_t i = 1; i < path.size(); i++) at[i] = at[i - 1] + len(flat(path[i] - path[i - 1]));
  }
  float total() const { return at.empty() ? 0 : at.back(); }
  void pose(float d, vec3 &p, vec3 &f) const {
    size_t i = 1;
    while (i + 1 < at.size() && at[i] < d) i++;
    const float t = sat((d - at[i - 1]) / std::max(.01f, at[i] - at[i - 1]));
    p = path[i - 1] + (path[i] - path[i - 1]) * t;
    f = norm(flat(path[i] - path[i - 1]) + vec3{1e-4f, 0, 0});
  }
  bool ours() const { return car >= 0 && cars.v[car].on && cars.v[car].gen == gen; }
  static constexpr float SEEN = 280;  // a line keeps its bus in the vehicle pool only this near the player
  // The nearest other bus to p, whoever runs it.
  static float otherBus(vec3 p, int skip) {
    float d = 1e9f;
    for (auto &v : cars.v)
      if (v.on && v.kind == VK_BUS && v.id != skip) d = std::min(d, len(flat(v.p - p)));
    return d;
  }
  void step(float dt) {
    if (!built) build(), s = total() * .5f;  // out on its route from the start, not queueing at the terminus
    if (path.size() < 2) return;
    // The player took it, or it is wrecked: the line lets it go and runs a new one later. A bus merely
    // bumped (physics woke it) is taken back and carries on: letting it go stranded one bus after
    // another where it was knocked.
    if (ours() && (cars.v[car].wrecked || hero.veh == car)) {
      cars.v[car].mission = false;
      old = car, oldGen = gen;
      car = -1;
      respawn = 40;
    } else if (!ours())
      car = -1;
    respawn = std::max(0.f, respawn - dt);
    // where the bus is on its line, seen or not
    const float L = total(), top = 8.5f;
    float v = 0;
    vec3 p, f;
    pose(s, p, f);
    if (wait > 0)
      wait -= dt;  // at the stop, doors open
    else {
      const float left = dir > 0 ? L - s : s;  // ease off into the stop and away from it
      v = std::min(top, std::max(1.2f, std::sqrt(2.f * 1.1f * std::max(0.f, left))));
      if (ours() && otherBus(p + f * (dir * 11.f), car) < 11) v = 0;  // another bus just ahead: wait behind it
      s += dir * v * dt;
      if (s >= L || s <= 0) {
        s = clampf(s, 0, L);
        dir = -dir;
        wait = 12;
      }
      pose(s, p, f);
    }
    const float D = len(flat(p - hero.p));
    if (ours() && D > SEEN + 40) {
      cars.v[car].mission = false;
      cars.remove(car);
      car = -1;
    }
    if (!ours()) {
      if (D > SEEN || respawn > 0 || (D < 60 && gTime > 20)) return;  // it drives into view, it does not pop up beside him
      // one bus on the line, ever: the one it let go is cleared first (unless the player is in it)
      if (old >= 0 && cars.v[old].on && cars.v[old].gen == oldGen) {
        if (hero.veh == old || len(flat(cars.v[old].p - hero.p)) < 30) return;  // wait until he is out of it and away
        cars.remove(old);
      }
      old = -1;
      if (otherBus(p, -1) < 22) return;  // never on top of another line's bus
      const int i = cars.spawn(VK_BUS, onLand(p + vec3{0, 1, 0}), atan2f(f.z * dir, f.x * dir), VM_PARKED);
      if (i < 0) return;
      car = i;
      gen = cars.v[i].gen;
      cars.v[i].mission = true;  // the streamer keeps it
      cars.v[i].engine = true;
      cars.v[i].driver = DR_CIVIL;  // somebody at the wheel (passengers are drawn with every bus)
    }
    Vehicle &c = cars.v[car];
    c.mode = VM_PARKED;
    f = f * dir;
    p.y = W.ground(p.x, p.z, p.y + 3).y;
    c.p = p;
    c.q = qaxis({0, 1, 0}, -atan2f(f.z, f.x));
    c.v = f * v;
    c.w = {0, 0, 0};
    c.lights = (gEnv.lamps() ? VL_HEAD : 0) | (v < 1 ? VL_BRAKE : 0);
  }
};
// Line 16 (test): Stationsplein in front of Centraal, down Damrak, across the Dam, down Rokin to
// Muntplein (waypoints on the Damrak and Rokin carriageway centrelines).
static GtamsBusLine gtamsLine16{"16", {{-113.f, -467.f}, {-158.f, -454.f}, {-264.f, -325.f}, {-387.f, -163.f}, {-400.f, -148.f}, {-465.f, -68.f},
                                       {-476.f, -49.f}, {-496.f, 7.f}, {-511.f, 180.f}, {-558.f, 393.f}, {-562.f, 410.f}, {-557.f, 442.f},
                                       {-549.f, 462.f}, {-538.f, 484.f}, {-526.f, 503.f}, {-474.f, 572.f}, {-463.f, 582.f}, {-462.f, 600.f}}};
// The other lines share no street with each other, so two buses never meet head-on: 24 down the
// Vijzelstraat from the Munt, 7 along the Weteringschans from the Leidseplein, 1 along the Overtoom.
static GtamsBusLine gtamsLine24{"24", {{-484.f, 682.f}, {-488.f, 709.f}, {-493.f, 740.f}, {-509.f, 824.f}, {-515.f, 853.f}, {-519.f, 872.f}, {-536.f, 952.f},
                                       {-541.f, 975.f}, {-548.f, 1007.f}, {-552.f, 1025.f}, {-563.f, 1076.f}, {-569.f, 1107.f}, {-574.f, 1128.f}, {-581.f, 1159.f},
                                       {-589.f, 1193.f}}};
static GtamsBusLine gtamsLine7{"7", {{-1132.f, 1137.f}, {-1095.f, 1168.f}, {-1054.f, 1200.f}, {-991.f, 1250.f}, {-954.f, 1279.f}, {-938.f, 1295.f}, {-923.f, 1284.f},
                                     {-915.f, 1292.f}, {-872.f, 1325.f}, {-831.f, 1359.f}, {-770.f, 1407.f}}};
static GtamsBusLine gtamsLine1{"1", {{-1929.f, 1200.f}, {-1958.f, 1212.f}, {-2212.f, 1319.f}, {-2359.f, 1373.f}, {-2418.f, 1397.f}}};
static void gtamsStationBikesStep(float dt);
static void gtamsBusLines(float dt) {
  for (GtamsBusLine *l : {&gtamsLine16, &gtamsLine24, &gtamsLine7, &gtamsLine1}) l->step(dt);
  gtamsStationBikesStep(dt);
}

// ---- The stream of cyclists between Centraal and the Damrak (user: that crossing is always busy) ----
// Riders moved along the station bridge the way the buses are, two directions, each on its own side of
// the way, only while the player is near. One that is hit, taken or knocked over drops out for good (it
// is cleared once he is away) and another joins later.
struct GtamsBikeStream {
  static constexpr int N = 9;
  struct Rider {
    float s = 0, v = 5.5f, side = 2, rest = 0;
    int dir = 1, car = -1;
    uint32_t gen = 0;
  } r[N];
  GtamsBusLine way;
  std::vector<std::pair<int, uint32_t>> fallen;
  bool ready = false;
  void step(float dt) {
    if (!gtamsStationMouth(hero.p.x, hero.p.z) && len(flat(hero.p - vec3{-130, 0, -500})) > 190 && !ready) return;
    if (!ready) {
      ready = true;
      Rng q(616);
      way.via = {{-62, -580}, {-79, -564}, {-102, -539}, {-122, -512}, {-142, -478}, {-158, -454}, {-264, -325}, {-330, -238}};
      way.build();
      for (int i = 0; i < N; i++) {
        r[i].dir = i % 2 ? 1 : -1;
        r[i].s = way.total() * (i + .5f) / N;
        r[i].v = q.r(4.6f, 6.4f);
        r[i].side = q.r(1.3f, 2.6f);
      }
    }
    for (size_t i = 0; i < fallen.size();) {
      Vehicle &c = cars.v[fallen[i].first];
      const bool gone = !c.on || c.gen != fallen[i].second;
      if (!gone && (hero.veh == c.id || player.target == c.id || len(flat(c.p - hero.p)) < 45)) {
        i++;
        continue;
      }
      if (!gone) cars.remove(c.id);
      fallen[i] = fallen.back();
      fallen.pop_back();
    }
    const float L = way.total();
    for (Rider &k : r) {
      const bool ours = k.car >= 0 && cars.v[k.car].on && cars.v[k.car].gen == k.gen;
      if (ours && (cars.v[k.car].mode != VM_RAIL || cars.v[k.car].driver != DR_CIVIL || hero.veh == k.car || cars.v[k.car].wrecked)) {
        cars.v[k.car].mission = false;
        fallen.push_back({k.car, k.gen});
        k.car = -1;
        k.rest = 25;
        continue;
      }
      if (!ours) k.car = -1;
      vec3 p, f;
      auto at = [&] {
        way.pose(k.s, p, f);
        f = f * (float)k.dir;
        p += vec3{-f.z, 0, f.x} * k.side;  // keep right
      };
      at();
      // give way: to him, and to anything standing in front
      float v = k.v;
      const vec3 ahead = p + f * 2.6f;
      if (len(flat(ahead - hero.p)) < 1.7f) v = 0;
      for (auto &c : cars.v)
        if (c.on && c.id != k.car && len(flat(c.p - ahead)) < 1.f + c.s().half.x * .6f && dot(c.v, f) < k.v * .5f) v = 0;
      k.s += v * dt;
      k.s -= v * dt * (k.dir < 0 ? 2 : 0);
      if (k.s > L) k.s = 0;
      if (k.s < 0) k.s = L;
      at();
      const float D = len(flat(p - hero.p));
      if (k.car >= 0 && (D > 170 || (D > 40 && (k.s < 1 || k.s > L - 1)))) {
        cars.v[k.car].mission = false;
        cars.remove(k.car);
        k.car = -1;
      }
      if (k.car < 0) {
        if ((k.rest -= dt) > 0 || D < 35 || D > 150 || cars.nearest(p + vec3{0, .5f, 0}, 1.6f) >= 0) continue;
        int free_ = 0;
        for (auto &c : cars.v) free_ += !c.on;
        if (free_ < 10) continue;
        const int i = cars.spawn(VK_BMX, onLand(p + vec3{0, 1, 0}), atan2f(f.z, f.x), VM_RAIL);
        if (i < 0) continue;
        k.car = i, k.gen = cars.v[i].gen;
        cars.v[i].mission = true;
        cars.v[i].driver = DR_CIVIL;
      }
      Vehicle &c = cars.v[k.car];
      p.y = W.ground(p.x, p.z, p.y + 3).y;
      c.p = p;
      c.q = qslerpYaw(c.q, atan2f(f.z, f.x), dt);
      c.v = f * v;
      c.w = {0, 0, 0};
      c.lane = -1;
      c.spin[0] = c.spin[2] = fmodf(c.spin[2] + v * dt / c.s().wheelR, TAU * 40);
    }
  }
  static quat qslerpYaw(const quat &q, float yaw, float dt) { return qlerp(q, qaxis({0, 1, 0}, -yaw), 1 - expf(-7 * dt)); }
};
static GtamsBikeStream gtamsStationBikes;
static void gtamsStationBikesStep(float dt) { gtamsStationBikes.step(dt); }
