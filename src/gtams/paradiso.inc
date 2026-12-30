// ---- Paradiso: always a show on ----
// A queue along the rope left of the portal and a doorman. The front one walks in, the rest shuffle up, somebody new joins at the
// tail. They are ordinary people of the street (Life::hire): hit one and he reacts, and the queue closes up without him. With the
// queue comes the beat through the walls. The building is lmParadiso, its pulsing lights gtamsParadisoLights.
struct GtamsParadiso {
  struct Guest {
    int i, id;
  };
  std::vector<Guest> q;  // the front one first
  Guest door{-1, 0}, in{-1, 0};
  float nextIn = 6, nextJoin = 0, beat = 0;
  int bar = 0;
  Rng r{4711};
  static vec3 at(float x, float z) {  // x along the front from its left corner as seen from the street, z out of the wall
    const vec2 A{-1107.4f, 1167.5f}, d = norm(vec2{-1123.7f, 1154.9f} - A), p = A + d * x + vec2{-d.y, d.x} * z;
    return {p.x, 0, p.y};
  }
  static vec3 spot(int k) { return at(8.0f - .82f * k, 1.35f); }
  static bool ok(const Guest &g) { return g.i >= 0 && life.npc[g.i].on && life.npc[g.i].id == g.id && life.npc[g.i].puppet && life.npc[g.i].rag < 0; }
  Guest hire(vec3 p, vec3 to, bool doorman) {
    p.y = W.ground(p.x, p.z, 1.5f).y;
    const Look l = roleLook(doorman ? RL_CLERK : RL_ANY, r);
    const vec3 f = to - p;
    const int i = life.hire(l, p, atan2f(f.z, f.x));
    if (i >= 0 && doorman) {
      Look &k = life.npc[i].look;
      k.fem = false, k.topT = 2, k.top = k.top2 = rgb(0x111114), k.pants = rgb(0x131316), k.hatT = 0, k.bulk = 1.2f, k.scale = 1.06f, k.wear = 0;
      life.npc[i].lk = gWardrobe.put(k);
    }
    return {i, i >= 0 ? life.npc[i].id : 0};
  }
  static bool walk(const Guest &g, vec3 to, float face, float dt, float speed) {  // true once he is there
    auto &n = life.npc[g.i];
    vec3 d = flat(to - n.p);
    const float L = len(d);
    const bool go = L > (len(n.v) > .1f ? .08f : .25f);
    const float want = go ? atan2f(d.z, d.x) : face;
    n.yaw += clampf(wrapPi(want - n.yaw), -5 * dt, 5 * dt);
    n.v = go ? d * (std::min(speed, L / std::max(dt, .01f)) / L) : vec3{0, 0, 0};
    n.p += n.v * dt;
    n.p.y = W.ground(n.p.x, n.p.z, n.p.y + .5f).y;
    return !go;
  }
  void clear() {
    for (Guest &g : q)
      if (ok(g)) life.drop(g.i);
    for (Guest *g : {&door, &in})
      if (ok(*g)) life.drop(g->i), g->i = -1;
    q.clear();
  }
  void step(float dt) {
    const vec3 gate = at(10.3f, 1.6f);
    const float far = len(flat(hero.p - gate));
    if (far > 110) return clear();
    if (far < 70 && (beat -= dt) <= 0) {  // four to the floor, heard through the wall
      beat += 60.f / 124;
      if (beat < 0) beat = 60.f / 124;
      snd.at(SX_THUD, at(10.3f, .5f), .30f, .62f);
      if (++bar % 32 == 0) snd.at(SX_CHEER, at(10.3f, -2.f), .16f, .9f);
    }
    if (far > 95 && q.empty()) return;
    const int full = gLite > 1 ? 5 : 9;
    for (size_t k = 0; k < q.size();)
      if (ok(q[k])) k++;
      else {
        if (q[k].i >= 0 && life.npc[q[k].i].on && life.npc[q[k].i].id == q[k].id && life.npc[q[k].i].puppet) life.release(q[k].i);  // knocked over: he is on his own now
        q.erase(q.begin() + k);
      }
    const float ahead = atan2f((spot(0) - spot(1)).z, (spot(0) - spot(1)).x);
    if (!ok(door)) door = hire(at(12.3f, 1.75f), gate, true);
    if (ok(door)) walk(door, at(12.3f, 1.75f), wrapPi(ahead + PI), dt, 1.2f);
    if ((nextJoin -= dt) <= 0 && (int)q.size() < full) {
      const int k = (int)q.size();
      const vec3 from = far > 60 || life.seen(spot(k)) ? at(-6.f, 1.6f + .5f * (k & 1)) : spot(k);
      if (from.x == spot(k).x || !life.seen(from) || q.size() < 3) {
        const Guest g = hire(from, spot(k), false);
        if (g.i >= 0) q.push_back(g);
      }
      nextJoin = k < 4 ? .05f : r.r(1.5f, 5.f);
    }
    for (size_t k = 0; k < q.size(); k++)  // everybody looks to the door, some turn to a friend
      walk(q[k], spot((int)k), ahead + ((q[k].id % 3) == 0 ? 2.5f : .25f * ((q[k].id % 5) - 2)), dt, 1.25f);
    if ((nextIn -= dt) <= 0 && !ok(in) && q.size() > 3) {
      in = q.front();
      q.erase(q.begin());
      nextIn = r.r(7, 13);
    }
    if (ok(in)) {  // past the doorman, into the portal
      const vec3 n = life.npc[in.i].p;
      const bool lined = fabsf(dot(flat(n - at(10.3f, 0)), norm(flat(at(11.f, 0) - at(10.f, 0))))) < .35f;
      if (walk(in, lined ? at(10.3f, .25f) : at(10.3f, 1.7f), ahead, dt, 1.3f) && lined) life.drop(in.i), in.i = -1;
    }
  }
};
static GtamsParadiso gParadiso;
