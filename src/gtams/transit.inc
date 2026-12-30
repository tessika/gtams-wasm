// ---- Public transport: GVB bus lines (test: line 16, Centraal - Muntplein) ----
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
  void step(float dt) {
    if (!built) build();
    if (path.size() < 2) return;
    if (ours()) {
      Vehicle &c = cars.v[car];
      // The player took it, or it is wrecked: the line lets it go and runs a new one later. A bus
      // merely bumped (physics woke it) is taken back and carries on: letting it go stranded one
      // bus after another where it was knocked.
      if (c.wrecked || hero.veh == car) {
        c.mission = false;
        old = car, oldGen = gen;
        car = -1;
        respawn = 40;
        return;
      }
      if (c.mode != VM_PARKED) {
        c.mode = VM_PARKED;
        c.w = {0, 0, 0};
      }
    } else {
      car = -1;
      if ((respawn -= dt) > 0) return;
      // one bus on the line, ever: the one it let go is cleared first (unless the player is in it)
      if (old >= 0 && cars.v[old].on && cars.v[old].gen == oldGen) {
        if (hero.veh == old || len(flat(cars.v[old].p - hero.p)) < 30) return;  // wait until he is out of it and away
        cars.remove(old);
      }
      old = -1;
      vec3 p, f;
      pose(s, p, f);
      const int i = cars.spawn(VK_BUS, onLand(p + vec3{0, 1, 0}), atan2f(f.z * dir, f.x * dir), VM_PARKED);
      if (i < 0) return;
      car = i;
      gen = cars.v[i].gen;
      cars.v[i].mission = true;  // the streamer keeps it
      cars.v[i].engine = true;
      cars.v[i].driver = DR_CIVIL;  // somebody at the wheel (passengers are drawn with every bus)
    }
    Vehicle &c = cars.v[car];
    const float L = total(), top = 8.5f;
    float v = 0;
    if (wait > 0)
      wait -= dt;  // at the stop, doors open
    else {
      // ease off into the stop and away from it
      const float left = dir > 0 ? L - s : s;
      v = std::min(top, std::max(1.2f, std::sqrt(2.f * 1.1f * std::max(0.f, left))));
      s += dir * v * dt;
      if (s >= L || s <= 0) {
        s = clampf(s, 0, L);
        dir = -dir;
        wait = 12;
      }
    }
    vec3 p, f;
    pose(s, p, f);
    f = f * dir;
    p.y = W.ground(p.x, p.z, p.y + 3).y;
    const float yaw = atan2f(f.z, f.x);
    c.p = p;
    c.q = qaxis({0, 1, 0}, -yaw);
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
static void gtamsBusLines(float dt) { gtamsLine16.step(dt); }
