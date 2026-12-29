#include <queue>
#include <unordered_map>
// ---- Navigation: the GPS line and where career stops may go ----
//
// The traffic lane graph (RoadMap, roads.inc) is built for AI driving: it joins ways only where
// their END points meet and takes one-way directions from the OSM drawing order, so most pairs of
// streets have no route between them. The player's GPS needs the opposite: every street that
// visibly meets another is joined, and directions do not matter (the player chooses how to drive).
//
// So this is a separate, undirected graph over the baked way centrelines (GTAMS_UNITS), split
// wherever two ways cross or one ends against another. Two flavours:
//   GTAMS_NAV_CAR   carriageways only (what a car can reach)
//   GTAMS_NAV_FOOT  every centreline: streets, shop streets, footways, cycle paths, steps
// Each keeps only its largest connected component as "reachable", so a stop snapped onto it
// can always be routed to from the rest of the city.
//
// Used by: the chart's route line (gtams.cpp Chart::routing) and the careers' stop placement
// (careers.inc). Built lazily on first use.

enum { GTAMS_NAV_CAR = 0, GTAMS_NAV_FOOT = 1 };

struct GtamsNav {
  std::vector<vec2> p;                                // junctions and bends
  std::vector<std::vector<std::pair<int, float>>> adj;  // neighbour, length
  std::vector<std::pair<int, int>> edge;              // for snapping
  std::vector<int> comp;
  int main = -1;
  static constexpr float B = 24.f;
  int nx = 0, nz = 0;
  float x0 = 0, z0 = 0;
  std::vector<std::vector<int>> bin;  // edges per cell
  bool built = false;

  int cell(float x, float z) const {
    int i = (int)floorf((x - x0) / B), j = (int)floorf((z - z0) / B);
    return i < 0 || j < 0 || i >= nx || j >= nz ? -1 : j * nx + i;
  }
};
static GtamsNav gtamsNavG[2];

static void gtamsNavBuild(int mode) {
  GtamsNav &N = gtamsNavG[mode];
  if (N.built) return;
  N.built = true;
  struct Line {
    std::vector<vec2> v;
  };
  std::vector<Line> L;
  float mnx = 1e9f, mnz = 1e9f, mxx = -1e9f, mxz = -1e9f;
  for (const GtamsUnit &u : GTAMS_UNITS)
    for (int i = 0; i < u.wayN; i++) {
      const GtamsWay &w = u.ways[i];
      if (fabsf(w.offset) > .01f || w.n < 2) continue;  // centrelines only; offset ribbons are sidewalks and bike lanes beside a street
      // A car fits down a carriageway and the wide shop streets (as gtamsSnapToStreet); the narrow
      // footways, steps and cycle paths are for feet and two wheels.
      if (mode == GTAMS_NAV_CAR && !gtamsCarriage(w.kind) && !(w.kind == 2 && w.width >= 3.2f)) continue;
      Line l;
      for (int k = 0; k < w.n; k++) {
        l.v.push_back(w.p[k]);
        mnx = std::min(mnx, w.p[k].x), mxx = std::max(mxx, w.p[k].x);
        mnz = std::min(mnz, w.p[k].y), mxz = std::max(mxz, w.p[k].y);
      }
      L.push_back(std::move(l));
    }
  if (L.empty()) return;
  N.x0 = mnx - N.B, N.z0 = mnz - N.B;
  N.nx = (int)((mxx - N.x0) / N.B) + 2, N.nz = (int)((mxz - N.z0) / N.B) + 2;

  // Nodes: vertices closer than 1.5 m are one junction.
  std::unordered_map<int64_t, std::vector<int>> grid;
  auto key = [](int i, int j) { return (int64_t)i * 1000003 + j; };
  auto node = [&](vec2 q) {
    const int i = (int)floorf(q.x / 1.5f), j = (int)floorf(q.y / 1.5f);
    for (int dj = -1; dj <= 1; dj++)
      for (int di = -1; di <= 1; di++) {
        auto it = grid.find(key(i + di, j + dj));
        if (it == grid.end()) continue;
        for (int n : it->second)
          if (len(N.p[n] - q) < 1.5f) return n;
      }
    N.p.push_back(q);
    grid[key(i, j)].push_back((int)N.p.size() - 1);
    return (int)N.p.size() - 1;
  };
  // Every segment, with the points along it where the path may turn off.
  struct Seg {
    vec2 a, b;
    int line;
    std::vector<std::pair<float, int>> at;  // t along the segment, node
  };
  std::vector<Seg> S;
  for (int li = 0; li < (int)L.size(); li++) {
    const auto &v = L[li].v;
    for (size_t k = 0; k + 1 < v.size(); k++) {
      if (len(v[k + 1] - v[k]) < 1e-3f) continue;
      Seg s{v[k], v[k + 1], li, {}};
      s.at.push_back({0.f, node(v[k])});
      s.at.push_back({1.f, node(v[k + 1])});
      S.push_back(std::move(s));
    }
  }
  std::vector<std::vector<int>> sbin(N.nx * N.nz);
  for (int si = 0; si < (int)S.size(); si++) {
    const Seg &s = S[si];
    int i0 = (int)floorf((std::min(s.a.x, s.b.x) - 6 - N.x0) / N.B), i1 = (int)floorf((std::max(s.a.x, s.b.x) + 6 - N.x0) / N.B);
    int j0 = (int)floorf((std::min(s.a.y, s.b.y) - 6 - N.z0) / N.B), j1 = (int)floorf((std::max(s.a.y, s.b.y) + 6 - N.z0) / N.B);
    for (int j = std::max(0, j0); j <= std::min(N.nz - 1, j1); j++)
      for (int i = std::max(0, i0); i <= std::min(N.nx - 1, i1); i++) sbin[j * N.nx + i].push_back(si);
  }
  // Crossings: two ways that cross mid-segment meet there.
  for (auto &cellSegs : sbin)
    for (size_t x = 0; x < cellSegs.size(); x++)
      for (size_t y = x + 1; y < cellSegs.size(); y++) {
        Seg &A = S[cellSegs[x]], &Bs = S[cellSegs[y]];
        if (A.line == Bs.line) continue;
        vec2 r = A.b - A.a, s = Bs.b - Bs.a, qp = Bs.a - A.a;
        float den = r.x * s.y - r.y * s.x;
        if (fabsf(den) < 1e-6f) continue;
        float t = (qp.x * s.y - qp.y * s.x) / den, u = (qp.x * r.y - qp.y * r.x) / den;
        if (t <= .001f || t >= .999f || u <= .001f || u >= .999f) continue;
        const int n = node(A.a + r * t);
        bool dup = false;
        for (auto &e : A.at) dup |= e.second == n;
        if (dup) continue;  // the same crossing found from another shared cell
        A.at.push_back({t, n});
        Bs.at.push_back({u, n});
      }
  // T-junctions: a way that ends within 5 m of another's side joins it there.
  for (int li = 0; li < (int)L.size(); li++)
    for (int end = 0; end < 2; end++) {
      const vec2 e = end ? L[li].v.back() : L[li].v.front();
      const int en = node(e);
      int c = N.cell(e.x, e.y);
      if (c < 0) continue;
      int best = -1;
      float bd = 5.f, bt = 0;
      for (int si : sbin[c]) {
        const Seg &s = S[si];
        if (s.line == li) continue;
        vec2 d = s.b - s.a;
        float t = sat(dot(e - s.a, d) / std::max(1e-6f, dot(d, d)));
        float dist = len(s.a + d * t - e);
        if (dist < bd) bd = dist, best = si, bt = t;
      }
      if (best < 0) continue;
      bool dup = false;
      for (auto &a : S[best].at) dup |= a.second == en;
      if (!dup) S[best].at.push_back({bt, en});
    }
  // Edges along every segment through its stops in order.
  N.adj.assign(N.p.size(), {});
  for (Seg &s : S) {
    std::sort(s.at.begin(), s.at.end());
    for (size_t k = 0; k + 1 < s.at.size(); k++) {
      int a = s.at[k].second, b = s.at[k + 1].second;
      if (a == b) continue;
      float d = len(N.p[a] - N.p[b]);
      N.adj[a].push_back({b, d});
      N.adj[b].push_back({a, d});
      N.edge.push_back({a, b});
    }
  }
  // Components: only the largest counts as reachable.
  N.comp.assign(N.p.size(), -1);
  std::vector<int> size;
  for (int s0 = 0; s0 < (int)N.p.size(); s0++) {
    if (N.comp[s0] >= 0) continue;
    const int c = (int)size.size();
    size.push_back(0);
    std::vector<int> st{s0};
    N.comp[s0] = c;
    while (!st.empty()) {
      int n = st.back();
      st.pop_back();
      size[c]++;
      for (auto &e : N.adj[n])
        if (N.comp[e.first] < 0) N.comp[e.first] = c, st.push_back(e.first);
    }
  }
  N.main = (int)(std::max_element(size.begin(), size.end()) - size.begin());
  N.bin.assign(N.nx * N.nz, {});
  for (int ei = 0; ei < (int)N.edge.size(); ei++) {
    vec2 a = N.p[N.edge[ei].first], b = N.p[N.edge[ei].second];
    if (N.comp[N.edge[ei].first] != N.main) continue;
    float L2 = len(b - a);
    for (float s = 0; s <= L2 + N.B * .5f; s += N.B * .5f) {
      vec2 q = a + (b - a) * sat(s / std::max(1e-3f, L2));
      int c = N.cell(q.x, q.y);
      if (c >= 0 && (N.bin[c].empty() || N.bin[c].back() != ei)) N.bin[c].push_back(ei);
    }
  }
}

// The nearest reachable point on the graph within maxD of (x, z). edgeOut: the edge it lies on.
static bool gtamsNavSnap(int mode, float x, float z, float maxD, vec2 &out, int *edgeOut = nullptr) {
  gtamsNavBuild(mode);
  const GtamsNav &N = gtamsNavG[mode];
  if (N.edge.empty()) return false;
  float bd = maxD;
  int be = -1;
  const int r = (int)ceilf(maxD / N.B);
  const int ci = (int)floorf((x - N.x0) / N.B), cj = (int)floorf((z - N.z0) / N.B);
  for (int j = cj - r; j <= cj + r; j++)
    for (int i = ci - r; i <= ci + r; i++) {
      if (i < 0 || j < 0 || i >= N.nx || j >= N.nz) continue;
      for (int ei : N.bin[j * N.nx + i]) {
        vec2 a = N.p[N.edge[ei].first], b = N.p[N.edge[ei].second], d = b - a;
        float t = sat(dot(vec2{x, z} - a, d) / std::max(1e-6f, dot(d, d)));
        vec2 q = a + d * t;
        float dist = len(q - vec2{x, z});
        if (dist < bd) bd = dist, be = ei, out = q;
      }
    }
  if (edgeOut) *edgeOut = be;
  return be >= 0;
}

// The way from a to b along the graph, ends included (y = 0). Empty when either end is far
// from any reachable street.
static std::vector<vec3> gtamsNavRoute(int mode, vec3 a, vec3 b) {
  std::vector<vec3> out;
  vec2 qa, qb;
  int ea = -1, eb = -1;
  if (!gtamsNavSnap(mode, a.x, a.z, 160, qa, &ea) || !gtamsNavSnap(mode, b.x, b.z, 160, qb, &eb)) return out;
  const GtamsNav &N = gtamsNavG[mode];
  out.push_back({a.x, 0, a.z});
  out.push_back({qa.x, 0, qa.y});
  if (ea != eb) {
    const int n = (int)N.p.size();
    std::vector<float> g(n, 1e30f);
    std::vector<int> from(n, -1);
    typedef std::pair<float, int> Q;
    std::priority_queue<Q, std::vector<Q>, std::greater<Q>> h;
    auto h0 = [&](int k) { return len(N.p[k] - qb); };
    for (int k : {N.edge[ea].first, N.edge[ea].second}) {
      g[k] = len(N.p[k] - qa);
      h.push({g[k] + h0(k), k});
    }
    const int t0 = N.edge[eb].first, t1 = N.edge[eb].second;
    int hit = -1;
    while (!h.empty()) {
      auto [f, k] = h.top();
      h.pop();
      if (f - h0(k) > g[k] + 1e-3f) continue;
      if (k == t0 || k == t1) {
        hit = k;
        break;
      }
      for (auto &e : N.adj[k]) {
        float c = g[k] + e.second;
        if (c < g[e.first]) {
          g[e.first] = c;
          from[e.first] = k;
          h.push({c + h0(e.first), e.first});
        }
      }
    }
    if (hit < 0) return {};
    std::vector<int> path;
    for (int k = hit; k >= 0; k = from[k]) path.push_back(k);
    std::reverse(path.begin(), path.end());
    for (int k : path) out.push_back({N.p[k].x, 0, N.p[k].y});
  }
  out.push_back({qb.x, 0, qb.y});
  out.push_back({b.x, 0, b.z});
  return out;
}

// A stop the player can reach: snapped onto the reachable graph within maxD of (x, z), on dry
// ground (not a bridge deck, not inside a building). y = 1, a probe height for onLand.
static bool gtamsNavStop(int mode, float x, float z, float maxD, vec3 &out) {
  vec2 q;
  if (!gtamsNavSnap(mode, x, z, maxD, q)) return false;
  if (gtamsInWaterPoly(q.x, q.y) || gtamsInsideMass(q.x, q.y)) return false;
  out = {q.x, 1.f, q.y};
  return true;
}
