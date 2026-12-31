// Builds the A-01 road graph. Nieuwmarkt is a square, so the graph carries the
// streets that touch it rather than a Manhattan lattice.
#include "signals_data.inc"
// A pole with lights at a stop line: foot, the way the lamps face (towards the drivers), how far its arm reaches over the
// road, whose light it shows. Filled with the roads; drawn by Kit::gtamsSignalPoles, lit by Traffic::drawSignals.
struct GtamsSignalPost {
  vec3 p, n;
  float arm;
  int phase, node;
};
static std::vector<GtamsSignalPost> gtamsSignalPosts;
// The large junctions get their lights (GTAMS_SIGNAL_AT, from OpenStreetMap). On our map such a junction is several road
// nodes close together. Everything that drives into the group stops at its edge; the short stretches inside always have the
// green (phase 2), so nobody is caught in the middle. One rhythm per group, its two phases along the axes of its own streets.
static void gtamsSignals(RoadMap &m) {
  gtamsSignalPosts.clear();
  for (const GtamsSignalAt &g : GTAMS_SIGNAL_AT) {
    if (g.x > -130 && g.x < 110 && g.z > -110 && g.z < 150) continue;  // the Nieuwmarkt stays as it is
    std::vector<int> nd;
    auto in = [&](int i) { return std::find(nd.begin(), nd.end(), i) != nd.end(); };
    for (int i = 0; i < (int)m.node.size(); i++)
      if (!m.node[i].signal && !m.node[i].in.empty() && len(flat(m.node[i].p - vec3{g.x, 0, g.z})) < clampf(g.r + 5, 16, 34)) nd.push_back(i);
    struct Way {
      int lane;
      vec3 e, d;
      float hw;
    };
    std::vector<Way> way;
    vec2 ax{0, 0};
    int big = 0;
    for (int i : nd)
      for (int l : m.node[i].in) {
        if (in(m.lane[l].n0)) continue;
        Way w{l, {}, {}, m.road[m.lane[l].road].hw};
        w.e = m.at(l, m.lane[l].len, &w.d);
        const float a = 2 * atan2f(w.d.z, w.d.x);
        ax = ax + vec2{cosf(a), sinf(a)} * (w.hw * w.hw);
        big += w.hw >= 3.2f;
        way.push_back(w);
      }
    if (way.size() < 3 || big < 2) continue;  // small streets do without
    const float axis = .5f * atan2f(ax.y, ax.x);
    const vec3 A{cosf(axis), 0, sinf(axis)};
    int sides[2] = {0, 0};
    for (const Way &w : way) sides[fabsf(dot(w.d, A)) < .707f]++;
    if (!sides[0] || !sides[1]) continue;  // nothing crosses here
    for (int i : nd) {
      m.node[i].signal = true;
      m.node[i].off = fabsf(g.x * .37f + g.z * .61f);
      for (int l : m.node[i].in)
        if (in(m.lane[l].n0)) m.lane[l].phase = 2;
    }
    for (const Way &w : way) {
      const int ph = fabsf(dot(w.d, A)) < .707f;
      m.lane[w.lane].phase = ph;
      const Lane &L = m.lane[w.lane];
      const vec3 r{-w.d.z, 0, w.d.x};
      const Road &rd = m.road[L.road];
      const float off = rd.fwd.empty() ? 0 : rd.back.empty() && !rd.fwd.empty() ? rd.fwd[0] : 1.65f;
      const vec3 q = w.e + r * std::max(1.4f, w.hw - off + .55f);
      float x = q.x, z = q.z;
      if (!gtamsAside(&x, &z, .35f)) continue;
      const vec3 p{x, 0, z}, to = w.e - p;
      const float side = dot(to, r) * -1.f;
      if (len(p - q) > 7 || side < .8f || fabsf(dot(to, w.d)) > 5) continue;
      bool dup = false;
      for (const GtamsSignalPost &o : gtamsSignalPosts) dup |= len(o.p - p) < 2.5f && dot(o.n, w.d) < -.8f;
      if (!dup) gtamsSignalPosts.push_back({p, w.d * -1.f, w.hw >= 3.2f ? clampf(side, 0, 7) : 0, ph, L.n1});
    }
  }
}
static void gtamsBuildRoads(RoadMap &m) {
  for (auto &g : m.grid)
    for (int &v : g) v = -1;
  // OSM ways that meet share an endpoint. Snap those ends onto one junction so the original lane logic can turn.
  auto nodeAt = [&](vec3 p) {
    for (int i = 0; i < (int)m.node.size(); i++)
      if (len(flat(m.node[i].p - p)) < 4.05f) return i;  // a cut within 4 m of an end is not made below, so what meets there joins that end
    return m.addNode(p, 2.0f, 2.0f, false);
  };
  // Every area's carriageways, in registry order (GTAMS_UNITS).
  struct Carriage {
    const GtamsWay *w;
    std::vector<vec3> line;
    float lo[2], hi[2];  // box, padded
  };
  std::vector<Carriage> ways, small;
  for (const GtamsUnit &u : GTAMS_UNITS)
    for (int i = 0; i < u.wayN; i++) {
      const GtamsWay &w = u.ways[i];
      if (!gtamsCarriage(w.kind) || w.n < 2) continue;
      Carriage c{&w, {}, {1e9f, 1e9f}, {-1e9f, -1e9f}};
      float span = 0;
      for (int k = 0; k < w.n; k++) {
        c.line.push_back({w.p[k].x, 0, w.p[k].y});
        if (k) span += len(c.line[k] - c.line[k - 1]);
        c.lo[0] = std::min(c.lo[0], w.p[k].x - 4), c.lo[1] = std::min(c.lo[1], w.p[k].y - 4);
        c.hi[0] = std::max(c.hi[0], w.p[k].x + 4), c.hi[1] = std::max(c.hi[1], w.p[k].y + 4);
      }
      if (span >= 8.f) ways.push_back(std::move(c));
      else if (span > .1f) small.push_back(std::move(c));
    }
  // Pieces too short to be a road of their own still join two others: OSM cuts a way at every change of tags. Each one is
  // hung on the street whose end it touches. Dropping them left dead ends metres apart (issue 16: a crowd at the Odebrug).
  auto lies = [&](vec3 p, const Carriage *not1, const Carriage *not2) {
    for (const std::vector<Carriage> *v : {&ways, &small})
      for (const Carriage &o : *v)
        if (&o != not1 && &o != not2 && p.x > o.lo[0] && p.x < o.hi[0] && p.z > o.lo[1] && p.z < o.hi[1])
          for (size_t k = 0; k + 1 < o.line.size(); k++) {
            const vec3 d = o.line[k + 1] - o.line[k];
            if (len(flat(o.line[k] + d * sat(dot(p - o.line[k], d) / std::max(dot(d, d), 1e-4f)) - p)) < .6f) return true;
          }
    return false;
  };
  for (bool more = true; more;) {
    more = false;
    for (size_t i = 0; i < small.size(); i++) {
      Carriage &s = small[i];
      for (Carriage &o : ways) {
        const vec3 a = s.line.front(), b = s.line.back(), of = o.line.front(), ob = o.line.back();
        const bool head = len(flat(a - of)) < .6f || len(flat(b - of)) < .6f, tail = len(flat(a - ob)) < .6f || len(flat(b - ob)) < .6f;
        if (head == tail) continue;
        const vec3 at = head ? of : ob;
        const bool turn = len(flat(b - at)) < .6f;  // the piece is laid the other way round
        if (!lies(turn ? a : b, &s, &o)) continue;  // it leads nowhere
        std::vector<vec3> add = s.line;
        if (turn) std::reverse(add.begin(), add.end());
        if (head) {
          std::reverse(add.begin(), add.end());
          add.insert(add.end(), o.line.begin() + 1, o.line.end());
          o.line = add;
        } else
          o.line.insert(o.line.end(), add.begin() + 1, add.end());
        for (int k = 0; k < 2; k++) o.lo[k] = std::min(o.lo[k], s.lo[k]), o.hi[k] = std::max(o.hi[k], s.hi[k]);
        small.erase(small.begin() + i--);
        more = true;
        break;
      }
    }
  }
  // Streets meet in the middle of each other too: at a shared vertex, where they cross, and where
  // one ends against the side of another (a T). Joining only shared END points left most of the
  // graph in pieces, and traffic drove into dead ends it could not leave. Split every way at those
  // points (the GPS graph in nav.inc does the same), so each meeting is a junction.
  struct Cut {
    int seg;
    float t;
  };
  std::vector<std::vector<Cut>> cuts(ways.size());
  auto overlap = [&](const Carriage &a, const Carriage &b) {
    return a.lo[0] <= b.hi[0] && b.lo[0] <= a.hi[0] && a.lo[1] <= b.hi[1] && b.lo[1] <= a.hi[1];
  };
  for (size_t i = 0; i < ways.size(); i++)
    for (size_t j = 0; j < ways.size(); j++) {
      if (i == j || !overlap(ways[i], ways[j])) continue;
      const auto &A = ways[i].line, &B = ways[j].line;
      for (size_t s0 = 0; s0 + 1 < A.size(); s0++) {
        const vec3 a0 = A[s0], a1 = A[s0 + 1], d = a1 - a0;
        const float L2 = dot(d, d);
        if (L2 < 1e-4f) continue;
        // the other way's ends and corners touching this segment
        for (size_t k = 0; k < B.size(); k++) {
          const float t = sat(dot(B[k] - a0, d) / L2);
          if (len(flat(a0 + d * t - B[k])) < (k == 0 || k + 1 == B.size() ? 3.4f : 1.2f)) cuts[i].push_back({(int)s0, t});
        }
        // proper crossings
        if (i < j)
          for (size_t q = 0; q + 1 < B.size(); q++) {
            const vec3 r = a1 - a0, e = B[q + 1] - B[q], w = B[q] - a0;
            const float den = r.x * e.z - r.z * e.x;
            if (fabsf(den) < 1e-6f) continue;
            const float t = (w.x * e.z - w.z * e.x) / den, u = (w.x * r.z - w.z * r.x) / den;
            if (t <= .001f || t >= .999f || u <= .001f || u >= .999f) continue;
            cuts[i].push_back({(int)s0, t});
            cuts[j].push_back({(int)q, u});
          }
      }
    }
  // Each way becomes pieces between its cuts (none shorter than 4 m), each piece one road.
  struct Piece {
    const GtamsWay *w;
    std::vector<vec3> line;
    int a, b;
    bool oneWay;
    float open, lane;
  };
  std::vector<Piece> pieces;
  for (size_t i = 0; i < ways.size(); i++) {
    const GtamsWay &w = *ways[i].w;
    const std::vector<vec3> &line = ways[i].line;
    // The corridor is measured along the whole way, not once at its midpoint: a quay can be wide at
    // the middle and pinched at either end, and a single sample there signed the whole street as
    // two-way and put two cars face to face in the pinch. The narrowest stretch decides.
    float corW = 9.f;
    {
      corW = 1e9f;
      for (size_t q = 0; q + 1 < line.size(); q++) {
        vec3 d = line[q + 1] - line[q];
        float L = len(d);
        if (L < 1e-2f) continue;
        d = d * (1.f / L);
        for (float u = .2f; u < 1.f; u += .2f) {
          vec3 s = line[q] + d * (L * u);
          corW = std::min(corW, gtamsCorridor(s.x, s.z, -d.z, d.x));
        }
      }
      if (!(corW < 1e8f)) corW = 9.f;
    }
    const float half = std::max(1.2f, corW * .5f - 1.05f);  // 1.05 m: half a car body plus the kerb gap
    const float lane = std::min(w.width < 5.4f ? 1.15f : 1.65f, half);
    const float open = gtamsNarrowQuay(w) ? std::min(gtamsOpenLane(w), half) : lane;
    // A canal street or a steeg is one way, and the test is not the raw width but whether moving
    // traffic can still get past: a kerb row of parked cars eats roughly 2.2 m of the corridor, and
    // two cars meeting need both lanes clear. Measure the lane left beside the parked row and make
    // the street one-way when it cannot carry two directions. This is how the real quays are signed,
    // and it is what stops two vehicles facing each other with nowhere to pass.
    const float parked = gtamsParkableQuay(w) && gtamsKerbRowFits(corW, gtamsQuayCarHalf(w.width)) ? 2.2f : 0.f;
    const bool oneWay = corW - parked < 6.5f;
    // Walk the way, cutting at every cut point (ordered along it).
    auto &cu = cuts[i];
    std::sort(cu.begin(), cu.end(), [](const Cut &x, const Cut &y) { return x.seg != y.seg ? x.seg < y.seg : x.t < y.t; });
    std::vector<vec3> cur{line[0]};
    float run = 0;
    size_t c = 0;
    auto emit = [&](bool last) {
      if (cur.size() < 2 || (run < 4.f && !last)) return false;
      if (run < 4.f && last && !pieces.empty() && pieces.back().w == &w) {  // a stub at the end joins the piece before it
        Piece &pb = pieces.back();
        for (size_t k = 1; k < cur.size(); k++) pb.line.push_back(cur[k]);
        return true;
      }
      if (run >= 2.f) pieces.push_back({&w, cur, -1, -1, oneWay, open, lane});
      return true;
    };
    for (size_t s0 = 0; s0 + 1 < line.size(); s0++) {
      for (; c < cu.size() && cu[c].seg == (int)s0; c++) {
        const vec3 p = line[s0] + (line[s0 + 1] - line[s0]) * cu[c].t;
        if (len(flat(p - cur.back())) < .5f) continue;
        run += len(flat(p - cur.back()));
        cur.push_back(p);
        if (len(flat(p - line.back())) < 4.f) continue;  // too close to the way's end to be worth a junction
        if (emit(false)) {
          cur = {p};
          run = 0;
        }
      }
      run += len(flat(line[s0 + 1] - cur.back()));
      cur.push_back(line[s0 + 1]);
    }
    emit(true);
  }
  for (Piece &p : pieces) {
    p.a = nodeAt(p.line.front());
    p.b = nodeAt(p.line.back());
  }
  // A one-way stub that ends in nothing (a dead end) runs both ways, or traffic sent in is trapped.
  std::vector<int> degree(m.node.size(), 0);
  for (const Piece &p : pieces)
    if (p.a != p.b) degree[p.a]++, degree[p.b]++;
  for (const Piece &p : pieces) {
    if (p.a == p.b) continue;
    const GtamsWay &w = *p.w;
    const bool oneWay = p.oneWay && degree[p.a] > 1 && degree[p.b] > 1;
    const std::vector<float> fwd = {oneWay ? 0.f : p.open};
    const std::vector<float> back = oneWay ? std::vector<float>{} : std::vector<float>{gtamsNarrowQuay(w) ? -p.open : p.lane};
    m.addRoad(w.name && w.name[0] ? w.name : "STREET", RK_STREET, p.line, w.width * .5f, fwd, back, w.kind == 3 ? 8.f : 6.f, p.a, p.b);
  }
  // Leftover Manhattan lookups still index this table. Point every slot at a real node.
  const int nS = m.node.empty() ? m.addNode({0, 0, 28}, 2, 2, false) : 0;
  for (auto &g : m.grid)
    for (int &v : g) v = nS;
  gtamsSignals(m);  // before the turns are laid: a turn has the light of the lane it comes from
  m.connect();
  m.bin.assign(RoadMap::BX * RoadMap::BZ, {});
  for (int id = 0; id < (int)m.lane.size(); id++) {
    int last = -1;
    const Lane &l = m.lane[id];
    for (float s = 0; s <= l.len + 6; s += 6) {
      vec3 p = m.at(id, s);
      int b = m.binOf(p.x, p.z);
      if (b >= 0 && b != last && std::find(m.bin[b].begin(), m.bin[b].end(), id) == m.bin[b].end()) m.bin[b].push_back(id);
      last = b;
    }
  }
}
