// GTAMS map queries. Included from gridlock.cpp after the baked A-01 and baseline data.
static bool gtamsPointIn(float x, float z, const vec2 *p, int n) {
  bool in = false;
  for (int i = 0, j = n - 1; i < n; j = i++) {
    const vec2 &a = p[i], &b = p[j];
    if (((a.y > z) != (b.y > z)) && (x < (b.x - a.x) * (z - a.y) / (b.y - a.y + 1e-8f) + a.x)) in = !in;
  }
  return in;
}
static float gtamsSegDist(float x, float z, vec2 a, vec2 b, float &t) {
  vec2 d = b - a, p{x - a.x, z - a.y};
  float L2 = d.x * d.x + d.y * d.y;
  t = L2 > 1e-6f ? sat((p.x * d.x + p.y * d.y) / L2) : 0;
  vec2 q = a + d * t;
  return len(vec2{x, z} - q);
}
// Spatial pre-filter. Every query below used to walk the whole baked tables — nineteen hundred
// building polygons, twelve hundred way segments — for every candidate point a scattering loop
// proposed, which is what made an Amsterdam tile cost 25 ms to assemble while an NYC block cost
// none of this. Boxes are computed once at static init and let a query skip any entry that cannot
// hold an answer. The padding keeps every threshold used below exact (street names 14 m, corridor
// reach 10 m, canal bank 8 m, camera radius 1.15 m): an entry is skipped only when no answer could
// hide inside it, so results do not change, they just stop being re-proven thousands of times.
// Way boxes reach GTAMS_WAY_PAD past each ribbon edge. Any "nearest way" question asked beyond
// that (gtamsStreetCorridor gives up at 26 m, gtamsShops reads gtamsStreetDist out to 24 m) is
// answered only by ways whose box covers the point, and the whole city's storefronts were tuned
// against exactly that. Do not change the pad to chase a wider gate: it re-shapes every block
// front on the map, Nieuwmarkt included (measured: tools/harness/diff.sh). See DEV.md "Box index".
static const float GTAMS_WAY_PAD = 18.f;
struct GtamsBBox {
  float x0, x1, z0, z1;
};
struct GtamsBoxIndex {
  std::vector<GtamsBBox> mass, massIn, way, water, bridge;
  int mOff[10] {}, wOff[10] {}, brOff[10] {}, waOff[10] {};
  GtamsBBox gel {}, klv {}, square {}, waag {};
};
static GtamsBoxIndex gi;
static bool giReady = false;
static inline bool gtamsBoxHit(const GtamsBBox &b, float x, float z) {
  // Before the index exists (or on a build without it) nothing is skipped, so queries stay exact.
  return !giReady || (x >= b.x0 && x <= b.x1 && z >= b.z0 && z <= b.z1);
}
static GtamsBBox gtamsPolyBox(const vec2 *p, int n, float pad) {
  float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
  for (int i = 0; i < n; i++) {
    x0 = fmin(x0, p[i].x);
    x1 = fmax(x1, p[i].x);
    z0 = fmin(z0, p[i].y);
    z1 = fmax(z1, p[i].y);
  }
  return {x0 - pad, x1 + pad, z0 - pad, z1 + pad};
}
// One pass over the baked tables. Masses are boxes around their footprint (point-in tests only ever
// ask "is this point inside"); ways and bridges are boxes around every offset segment inflated by the
// widest threshold any caller uses (offset + half width + search reach), so a box miss is a proof no
// answer exists. Waters carry their own pads. Called once at boot from World::init.
static void gtamsBuildIndex() {
  if (giReady) return;
  giReady = true;
  const GtamsMass *ms[10] = {GTAMS_MASSES, C01_MASSES, C02_MASSES, C03_MASSES, C05_MASSES, C06_MASSES, C04_MASSES, C08_MASSES, C09_MASSES, C10_MASSES};
  const int mn[10] = {GTAMS_MASSES_N, C01_MASSES_N, C02_MASSES_N, C03_MASSES_N, C05_MASSES_N, C06_MASSES_N, C04_MASSES_N, C08_MASSES_N, C09_MASSES_N, C10_MASSES_N};
  const GtamsWay *ws[10] = {GTAMS_WAYS, C01_WAYS, C02_WAYS, C03_WAYS, C05_WAYS, nullptr, C04_WAYS, C08_WAYS, C09_WAYS, C10_WAYS};
  const int wn[10] = {GTAMS_WAYS_N, C01_WAYS_N, C02_WAYS_N, C03_WAYS_N, C05_WAYS_N, 0, C04_WAYS_N, C08_WAYS_N, C09_WAYS_N, C10_WAYS_N};
  const GtamsBridge *bs[10] = {GTAMS_BRIDGES, C01_BRIDGES, C02_BRIDGES, C03_BRIDGES, nullptr, nullptr, C04_BRIDGES, C08_BRIDGES, C09_BRIDGES, C10_BRIDGES};
  const int bn[10] = {GTAMS_BRIDGES_N, C01_BRIDGES_N, C02_BRIDGES_N, C03_BRIDGES_N, 0, 0, C04_BRIDGES_N, C08_BRIDGES_N, C09_BRIDGES_N, C10_BRIDGES_N};
  // Each unit's offset is the size of the table *before* that unit's entries go in. Setting all ten
  // up front (as this used to) left every offset at 0, so C01..C10 were box-tested against the base
  // unit's boxes at the same index: queries silently skipped real ways and masses everywhere outside
  // the Nieuwmarkt (station-front hotels, half of Damrak/Kalverstraat lost their shopfronts).
  for (int u = 0; u < 10; u++) {
    gi.mOff[u] = (int)gi.massIn.size();
    for (int i = 0; i < mn[u]; i++) {
      gi.massIn.push_back(gtamsPolyBox(ms[u][i].p, ms[u][i].n, .02f));
      // The padded twin answers "is this point near the polygon" for the camera clearance and the
      // bike parking, both of which only ever ask within a few metres of a footprint.
      gi.mass.push_back(gtamsPolyBox(ms[u][i].p, ms[u][i].n, 5.f));
    }
  }
  for (int u = 0; u < 10; u++) {
    gi.wOff[u] = (int)gi.way.size();
    for (int i = 0; i < wn[u]; i++) {
      const GtamsWay &w = ws[u][i];
      // A way box has to cover every segment's offset centreline plus the reach of the questions
      // asked of ways: corridor 10 m, street name 14 m, parked rows and racks a few metres.
      // tools/harness/run.sh proves indexed == exact for every query inside this reach.
      float pad = GTAMS_WAY_PAD + w.width * .5f + fabsf(w.offset);
      gi.way.push_back(gtamsPolyBox(w.p, w.n, pad));
    }
  }
  for (int u = 0; u < 10; u++) {
    gi.brOff[u] = (int)gi.bridge.size();
    if (!bs[u]) continue;
    for (int i = 0; i < bn[u]; i++) {
      const GtamsBridge &b = bs[u][i];
      if (b.n < 2 || !b.p) {
        gi.bridge.push_back({0, 0, 0, 0});
        continue;
      }
      gi.bridge.push_back(gtamsPolyBox(b.p, b.n, b.width * .5f + .5f));
    }
  }
  gi.gel = gtamsPolyBox(GTAMS_GELDERSEKADE, GTAMS_GELDERSEKADE_N, 8.f);
  gi.klv = gtamsPolyBox(GTAMS_KLOVENIERSBURGWAL, GTAMS_KLOVENIERSBURGWAL_N, 8.f);
  gi.square = gtamsPolyBox(GTAMS_SQUARE, GTAMS_SQUARE_N, .02f);
  gi.waag = gtamsPolyBox(GTAMS_WAAG, GTAMS_WAAG_N, 1.3f);
  gi.waOff[0] = (int)gi.water.size();
  for (int i = 0; i < GTAMS_WATERS_N; i++) gi.water.push_back(gtamsPolyBox(GTAMS_WATERS[i].p, GTAMS_WATERS[i].n, 8.f));
  for (int u = 1; u < 10; u++) {
    gi.waOff[u] = (int)gi.water.size();
    const GtamsWater *wa = u == 1 ? C01_WATERS : u == 2 ? C02_WATERS : u == 3 ? C03_WATERS : u == 4 ? C05_WATERS : u == 6 ? C04_WATERS : u == 7 ? C08_WATERS : u == 8 ? C09_WATERS : C10_WATERS;
    const int wmn = u == 1 ? C01_WATERS_N : u == 2 ? C02_WATERS_N : u == 3 ? C03_WATERS_N : u == 4 ? C05_WATERS_N : u == 6 ? C04_WATERS_N : u == 7 ? C08_WATERS_N : u == 8 ? C09_WATERS_N : C10_WATERS_N;
    for (int i = 0; i < wmn; i++)
      if (wa[i].p) gi.water.push_back(gtamsPolyBox(wa[i].p, wa[i].n, 8.f));
  }
}
static float gtamsBridgeSpan(const GtamsBridge &b) {
  float L = 0;
  for (int k = 0; k + 1 < b.n; k++) L += len(b.p[k + 1] - b.p[k]);
  return std::max(L, 1.f);
}
static float gtamsBridgeU(const GtamsBridge &b, int k, float t) {
  float along = 0;
  for (int i = 0; i < k; i++) along += len(b.p[i + 1] - b.p[i]);
  along += t * len(b.p[k + 1] - b.p[k]);
  return sat(along / gtamsBridgeSpan(b));
}
// Deck meets the quay at the ends and rises to the published clearance plus a thin deck.
static float gtamsBridgeDeckY(const GtamsBridge &b, float u) {
  float crown = WATER_Y + b.clear + GTAMS_BRIDGE_DECK;
  float end = .08f;
  return end + (std::max(crown, end) - end) * sinf(sat(u) * PI);
}
// Soffit springs from just above the water and reaches the published clearance at the crown.
static float gtamsBridgeSoffitY(const GtamsBridge &b, float u) {
  float crown = WATER_Y + b.clear;
  float spring = std::min(crown - .28f, WATER_Y + .42f);
  return spring + (crown - spring) * sinf(sat(u) * PI);
}
static bool gtamsOnBridge(float x, float z, float *yOut = nullptr) {
  float best = 1e9f, y = 0;
  bool hit = false;
  auto scan = [&](const GtamsBridge *bridges, int n, int off) {
    for (int i = 0; i < n; i++) {
      const GtamsBridge &b = bridges[i];
      if (b.n < 2 || !b.p) continue;
      if (!gtamsBoxHit(gi.bridge[off + i], x, z)) continue;
      for (int k = 0; k + 1 < b.n; k++) {
        float t = 0, d = gtamsSegDist(x, z, b.p[k], b.p[k + 1], t);
        if (d < b.width * .5f + .35f && d < best) {
          best = d;
          y = gtamsBridgeDeckY(b, gtamsBridgeU(b, k, t));
          hit = true;
        }
      }
    }
  };
  scan(GTAMS_BRIDGES, GTAMS_BRIDGES_N, gi.brOff[0]);
  scan(C01_BRIDGES, C01_BRIDGES_N, gi.brOff[1]);
  scan(C02_BRIDGES, C02_BRIDGES_N, gi.brOff[2]);
  scan(C03_BRIDGES, C03_BRIDGES_N, gi.brOff[3]);
  scan(C04_BRIDGES, C04_BRIDGES_N, gi.brOff[6]);
  scan(C08_BRIDGES, C08_BRIDGES_N, gi.brOff[7]);
  scan(C09_BRIDGES, C09_BRIDGES_N, gi.brOff[8]);
  scan(C10_BRIDGES, C10_BRIDGES_N, gi.brOff[9]);
  if (hit && yOut) *yOut = y;
  return hit;
}
static bool gtamsInWaterPoly(float x, float z) {
  if (gtamsBoxHit(gi.gel, x, z) && gtamsPointIn(x, z, GTAMS_GELDERSEKADE, GTAMS_GELDERSEKADE_N)) return true;
  if (gtamsBoxHit(gi.klv, x, z) && gtamsPointIn(x, z, GTAMS_KLOVENIERSBURGWAL, GTAMS_KLOVENIERSBURGWAL_N)) return true;
  for (int i = 0; i < GTAMS_WATERS_N; i++)
    if (gtamsBoxHit(gi.water[i], x, z) && gtamsPointIn(x, z, GTAMS_WATERS[i].p, GTAMS_WATERS[i].n)) return true;
  for (int u = 1; u < 10; u++) {
    const GtamsWater *wa = u == 1 ? C01_WATERS : u == 2 ? C02_WATERS : u == 3 ? C03_WATERS : u == 4 ? C05_WATERS : u == 6 ? C04_WATERS : u == 7 ? C08_WATERS : u == 8 ? C09_WATERS : C10_WATERS;
    const int wmn = u == 1 ? C01_WATERS_N : u == 2 ? C02_WATERS_N : u == 3 ? C03_WATERS_N : u == 4 ? C05_WATERS_N : u == 6 ? C04_WATERS_N : u == 7 ? C08_WATERS_N : u == 8 ? C09_WATERS_N : C10_WATERS_N;
    for (int i = 0; i < wmn; i++)
      if (wa[i].p && gtamsBoxHit(gi.water[gi.waOff[u] + i], x, z) && gtamsPointIn(x, z, wa[i].p, wa[i].n)) return true;
  }
  return false;
}
static bool gtamsInWater(float x, float z) {
  return !gtamsOnBridge(x, z) && gtamsInWaterPoly(x, z);
}
// +1 when the canal lies on the left normal of travel, -1 when it lies on the right.
static float gtamsCanalSide(vec2 mid, vec2 n) {
  float dL = 40.f, dR = 40.f;
  for (int i = 1; i <= 10; i++) {
    float s = 1.1f * (float)i;
    if (dL > 20.f && gtamsInWaterPoly(mid.x + n.x * s, mid.y + n.y * s)) dL = s;
    if (dR > 20.f && gtamsInWaterPoly(mid.x - n.x * s, mid.y - n.y * s)) dR = s;
  }
  if (dL + .4f < dR) return 1.f;
  if (dR + .4f < dL) return -1.f;
  return -1.f;
}
// Widest parked body allowed on a quiet quay. Narrow streets take compact cars only.
static float gtamsQuayCarHalf(float width) { return width < 5.1f ? .84f : .97f; }
// Centre offset that tucks the parked body just inside the kerb.
static float gtamsKerbPark(float width, float carHalf) {
  float half = width * .5f;
  return std::max(carHalf + .28f, half - carHalf - .12f);
}
// A parked body needs 1.94 m of width plus the kerb gap. Below that the street is scooter alley: no parked cars at all.
static bool gtamsParkableQuay(const GtamsWay &w) { return (w.kind == 0 || w.kind == 4) && w.width >= 4.35f; }
// Cars only park where the kerb row still leaves a car-width lane beside it. corW is the real
// corridor across the street (edge to edge, façades and canal walls included), not the baked
// ribbon width. The parked body reaches corW/2 - (kerb - carHalf) past the centre, so the lane
// left for moving traffic is corW - that reach. Below a car's width the row does not go down.
static bool gtamsKerbRowFits(float corW, float carHalf) {
  if (corW < 4.35f) return false;
  float kerb = std::max(carHalf + .28f, corW * .5f - carHalf - .12f);
  float reach = std::max(0.f, kerb - carHalf);  // how far the body reaches past the centre
  return corW - reach >= 2.7f;
}
static bool gtamsNarrowQuay(const GtamsWay &w) { return (w.kind == 0 || w.kind == 4) && w.width < 6.4f; }
static float gtamsOpenLane(const GtamsWay &w);
static float gtamsWaterGap(float x, float z) {
  float best = 1e9f;
  auto edge = [&](const vec2 *p, int n, const GtamsBBox &box) {
    if (!gtamsBoxHit(box, x, z)) return;
    for (int i = 0; i < n; i++) {
      float t = 0, d = gtamsSegDist(x, z, p[i], p[(i + 1) % n], t);
      if (d < best) best = d;
    }
  };
  edge(GTAMS_GELDERSEKADE, GTAMS_GELDERSEKADE_N, gi.gel);
  edge(GTAMS_KLOVENIERSBURGWAL, GTAMS_KLOVENIERSBURGWAL_N, gi.klv);
  for (int i = 0; i < GTAMS_WATERS_N; i++) edge(GTAMS_WATERS[i].p, GTAMS_WATERS[i].n, gi.water[i]);
  for (int u = 1; u < 10; u++) {
    const GtamsWater *wa = u == 1 ? C01_WATERS : u == 2 ? C02_WATERS : u == 3 ? C03_WATERS : u == 4 ? C05_WATERS : u == 6 ? C04_WATERS : u == 7 ? C08_WATERS : u == 8 ? C09_WATERS : C10_WATERS;
    const int wmn = u == 1 ? C01_WATERS_N : u == 2 ? C02_WATERS_N : u == 3 ? C03_WATERS_N : u == 4 ? C05_WATERS_N : u == 6 ? C04_WATERS_N : u == 7 ? C08_WATERS_N : u == 8 ? C09_WATERS_N : C10_WATERS_N;
    for (int i = 0; i < wmn; i++)
      if (wa[i].p) edge(wa[i].p, wa[i].n, gi.water[gi.waOff[u] + i]);
  }
  return best;
}
static bool gtamsOnSquare(float x, float z) {
  return gtamsBoxHit(gi.square, x, z) && gtamsPointIn(x, z, GTAMS_SQUARE, GTAMS_SQUARE_N);
}
// C-07a: the Dam Square ring lives in dam_data.inc, hand-authored because GTAMS_SQUARE is the
// Nieuwmarkt. Thirteen corners, so no box-index entry; bustle asks per walk link, not per frame.
static bool gtamsOnDam(float x, float z) {
  return x > -556.f && x < -398.9f && z > -112.f && z < 37.5f && gtamsPointIn(x, z, DAM_SQUARE, DAM_SQUARE_N);
}
// Width of the closest way of the given kind under or next to a point. 0 when no way is near.
// Furniture uses this to stay out of narrow alleys: a 1.9 m fietsnietje does not fit a 2.3 m steeg.
static float gtamsWayWidthAt(float x, float z, int kind) {
  float best = 0, bestD = 3.f;
  auto scan = [&](const GtamsWay *ways, int n, int off) {
    for (int i = 0; i < n; i++) {
      const GtamsWay &w = ways[i];
      if (w.kind != kind) continue;
      if (!gtamsBoxHit(gi.way[off + i], x, z)) continue;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d), t = 0;
        if (L < 1e-3f) continue;
        vec2 nn{-d.y / L, d.x / L};
        float dist = gtamsSegDist(x, z, a + nn * w.offset, b + nn * w.offset, t);
        if (dist < bestD) {
          bestD = dist;
          best = w.width;
        }
      }
    }
  };
  scan(GTAMS_WAYS, GTAMS_WAYS_N, gi.wOff[0]);
  scan(C01_WAYS, C01_WAYS_N, gi.wOff[1]);
  scan(C02_WAYS, C02_WAYS_N, gi.wOff[2]);
  scan(C03_WAYS, C03_WAYS_N, gi.wOff[3]);
  scan(C05_WAYS, C05_WAYS_N, gi.wOff[4]);
  scan(C04_WAYS, C04_WAYS_N, gi.wOff[6]);
  scan(C08_WAYS, C08_WAYS_N, gi.wOff[7]);
  scan(C09_WAYS, C09_WAYS_N, gi.wOff[8]);
  scan(C10_WAYS, C10_WAYS_N, gi.wOff[9]);
  return best;
}
// A fietsnietje box reaches ~1 m in any direction. True when a NARROW way (under 3.2 m — a
// steeg or alley) runs within reach of this point, so a rack here would block the alley mouth.
static bool gtamsNarrowNear(float x, float z) {
  auto scan = [&](const GtamsWay *ways, int n, int off) {
    for (int i = 0; i < n; i++) {
      const GtamsWay &w = ways[i];
      if (w.kind != 2 || w.width >= 3.2f) continue;
      if (!gtamsBoxHit(gi.way[off + i], x, z)) continue;
      for (int k = 0; k + 1 < w.n; k++) {
        float t = 0;
        vec2 nn{-((w.p[k + 1].y - w.p[k].y)), (w.p[k + 1].x - w.p[k].x)};
        float L = len(nn);
        if (L < 1e-3f) continue;
        nn = nn * (1.f / L) * w.offset;
        if (gtamsSegDist(x, z, w.p[k] + nn, w.p[k + 1] + nn, t) < w.width * .5f + 1.05f) return true;
      }
    }
    return false;
  };
  return scan(GTAMS_WAYS, GTAMS_WAYS_N, gi.wOff[0]) || scan(C01_WAYS, C01_WAYS_N, gi.wOff[1]) ||
         scan(C02_WAYS, C02_WAYS_N, gi.wOff[2]) || scan(C03_WAYS, C03_WAYS_N, gi.wOff[3]) || scan(C05_WAYS, C05_WAYS_N, gi.wOff[4]) ||
         scan(C04_WAYS, C04_WAYS_N, gi.wOff[6]) ||
         scan(C08_WAYS, C08_WAYS_N, gi.wOff[7]) ||
         scan(C09_WAYS, C09_WAYS_N, gi.wOff[8]) ||
         scan(C10_WAYS, C10_WAYS_N, gi.wOff[9]);
}
static const float GTAMS_CANAL_BED = -3.2f;
static bool gtamsCarriage(int kind) { return kind == 0 || kind == 3 || kind == 4; }
static bool gtamsInsideMass(float x, float z);
// Carriageways and bike paths stay clear. Fixed furniture is pushed onto the side.
static bool gtamsOnTravel(float x, float z, float margin) {
  auto hit = [&](const GtamsWay *ways, int n, int off) {
    for (int i = 0; i < n; i++) {
      const GtamsWay &w = ways[i];
      if (w.kind != 0 && w.kind != 1 && w.kind != 3 && w.kind != 4) continue;
      if (!gtamsBoxHit(gi.way[off + i], x, z)) continue;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d), t = 0;
        if (L < 1e-3f) continue;
        vec2 nn{-d.y / L, d.x / L};
        if (gtamsSegDist(x, z, a + nn * w.offset, b + nn * w.offset, t) < w.width * .5f + margin) return true;
      }
    }
    return false;
  };
  // Every unit's carriageways count as travel ways, not just base and C-01: a lamp pushed
  // off a Nieuwmarkt lane must also stay off a Jordaan steeg mouth. Box-index guarded, so the
  // extra units cost one box test each on a miss.
  return hit(GTAMS_WAYS, GTAMS_WAYS_N, gi.wOff[0]) || hit(C01_WAYS, C01_WAYS_N, gi.wOff[1]) ||
         hit(C02_WAYS, C02_WAYS_N, gi.wOff[2]) || hit(C03_WAYS, C03_WAYS_N, gi.wOff[3]) ||
         hit(C05_WAYS, C05_WAYS_N, gi.wOff[4]) || hit(C04_WAYS, C04_WAYS_N, gi.wOff[6]) ||
         hit(C08_WAYS, C08_WAYS_N, gi.wOff[7]) ||
         hit(C09_WAYS, C09_WAYS_N, gi.wOff[8]) ||
         hit(C10_WAYS, C10_WAYS_N, gi.wOff[9]);
}
static bool gtamsAside(float *x, float *z, float margin) {
  auto open = [&](float px, float pz) {
    return !gtamsOnTravel(px, pz, margin) && !gtamsInWater(px, pz) && !gtamsOnBridge(px, pz) && !gtamsInsideMass(px, pz);
  };
  if (open(*x, *z)) return true;
  float best = 1e9f, bx = *x, bz = *z;
  bool found = false;
  auto scan = [&](const GtamsWay *ways, int n, int off) {
    for (int i = 0; i < n; i++) {
      const GtamsWay &w = ways[i];
      if (w.kind != 0 && w.kind != 1 && w.kind != 3 && w.kind != 4) continue;
      if (!gtamsBoxHit(gi.way[off + i], *x, *z)) continue;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d), t = 0;
        if (L < 1e-3f) continue;
        vec2 nn{-d.y / L, d.x / L};
        vec2 aa = a + nn * w.offset, bb = b + nn * w.offset;
        float dist = gtamsSegDist(*x, *z, aa, bb, t);
        if (dist > w.width * .5f + margin + 2.4f) continue;
        vec2 hit = aa + (bb - aa) * t;
        for (int s = -1; s <= 1; s += 2) {
          for (int step = 1; step <= 12; step++) {
            float push = w.width * .5f + margin + .18f + (float)(step - 1) * .28f;
            vec2 q = hit + nn * (s * push);
            if (!open(q.x, q.y)) continue;
            float move = len(q - vec2{*x, *z});
            if (move < best) {
              best = move;
              bx = q.x;
              bz = q.y;
              found = true;
            }
            break;
          }
        }
      }
    }
  };
  scan(GTAMS_WAYS, GTAMS_WAYS_N, gi.wOff[0]);
  scan(C01_WAYS, C01_WAYS_N, gi.wOff[1]);
  scan(C02_WAYS, C02_WAYS_N, gi.wOff[2]);
  scan(C03_WAYS, C03_WAYS_N, gi.wOff[3]);
  scan(C05_WAYS, C05_WAYS_N, gi.wOff[4]);
  scan(C04_WAYS, C04_WAYS_N, gi.wOff[6]);
  scan(C08_WAYS, C08_WAYS_N, gi.wOff[7]);
  scan(C09_WAYS, C09_WAYS_N, gi.wOff[8]);
  scan(C10_WAYS, C10_WAYS_N, gi.wOff[9]);
  if (!found) return false;
  *x = bx;
  *z = bz;
  return true;
}
static float gtamsStreetDist(float x, float z) {
  float best = 1e9f;
  auto scan = [&](const GtamsWay *ways, int n, int off) {
    for (int i = 0; i < n; i++) {
      const GtamsWay &w = ways[i];
      if (!gtamsCarriage(w.kind)) continue;
      if (!gtamsBoxHit(gi.way[off + i], x, z)) continue;
      for (int k = 0; k + 1 < w.n; k++) {
        float t = 0, d = gtamsSegDist(x, z, w.p[k], w.p[k + 1], t);
        if (d < best) best = d;
      }
    }
  };
  scan(GTAMS_WAYS, GTAMS_WAYS_N, gi.wOff[0]);
  scan(C01_WAYS, C01_WAYS_N, gi.wOff[1]);
  scan(C02_WAYS, C02_WAYS_N, gi.wOff[2]);
  scan(C03_WAYS, C03_WAYS_N, gi.wOff[3]);
  scan(C05_WAYS, C05_WAYS_N, gi.wOff[4]);
  scan(C04_WAYS, C04_WAYS_N, gi.wOff[6]);
  scan(C08_WAYS, C08_WAYS_N, gi.wOff[7]);
  scan(C09_WAYS, C09_WAYS_N, gi.wOff[8]);
  scan(C10_WAYS, C10_WAYS_N, gi.wOff[9]);
  return best;
}
static bool gtamsInsideMass(float x, float z) {
  auto scan = [&](const GtamsMass *ms, int n, int off) {
    for (int i = 0; i < n; i++)
      if (gtamsBoxHit(gi.massIn[off + i], x, z) && gtamsPointIn(x, z, ms[i].p, ms[i].n)) return true;
    return false;
  };
  return scan(GTAMS_MASSES, GTAMS_MASSES_N, gi.mOff[0]) || scan(C01_MASSES, C01_MASSES_N, gi.mOff[1]) ||
         scan(C02_MASSES, C02_MASSES_N, gi.mOff[2]) || scan(C03_MASSES, C03_MASSES_N, gi.mOff[3]) ||
         scan(C05_MASSES, C05_MASSES_N, gi.mOff[4]) || scan(C06_MASSES, C06_MASSES_N, gi.mOff[5]) ||
         scan(C04_MASSES, C04_MASSES_N, gi.mOff[6]) ||
         scan(C08_MASSES, C08_MASSES_N, gi.mOff[7]) ||
         scan(C09_MASSES, C09_MASSES_N, gi.mOff[8]) ||
         scan(C10_MASSES, C10_MASSES_N, gi.mOff[9]);
}
// The real paved corridor across a street at (x, z), measured perpendicular to the nearest
// street ribbon and stopped by a façade or a canal wall. This is the space a storefront module or
// a vehicle actually has. Narrow alleys return a small number so nothing bulky is ever placed there.
// Pedestrian shopping streets count too: Nieuwendijk and the Rokin promenade are kind-2 ribbons
// wide enough to walk a storefront on; the narrow side-pavement ribbons (2.0-2.5 m) stay out.
static float gtamsStreetCorridor(float x, float z, float reach = 10.f) {
  float best = 0, bestD = 1e9f;
  vec2 dir{0, 1};
  auto scan = [&](const GtamsWay *ways, int n, int off) {
    for (int i = 0; i < n; i++) {
      const GtamsWay &w = ways[i];
      const bool shopStreet = w.kind == 2 && w.width >= 3.2f;
      if (!gtamsCarriage(w.kind) && !shopStreet) continue;
      if (!gtamsBoxHit(gi.way[off + i], x, z)) continue;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1], d = b - a;
        float L = len(d);
        if (L < 1e-3f) continue;
        float t = 0, dist = gtamsSegDist(x, z, a, b, t);
        if (dist < bestD) {
          bestD = dist;
          dir = vec2{-d.y / L, d.x / L};
          best = w.width;
        }
      }
    }
  };
  scan(GTAMS_WAYS, GTAMS_WAYS_N, gi.wOff[0]);
  scan(C01_WAYS, C01_WAYS_N, gi.wOff[1]);
  scan(C02_WAYS, C02_WAYS_N, gi.wOff[2]);
  scan(C03_WAYS, C03_WAYS_N, gi.wOff[3]);
  scan(C05_WAYS, C05_WAYS_N, gi.wOff[4]);
  scan(C04_WAYS, C04_WAYS_N, gi.wOff[6]);
  scan(C08_WAYS, C08_WAYS_N, gi.wOff[7]);
  scan(C09_WAYS, C09_WAYS_N, gi.wOff[8]);
  scan(C10_WAYS, C10_WAYS_N, gi.wOff[9]);
  if (bestD > 26.f) return 0;  // wide streets (Damrak) set walls ~20 m from the ribbon; the corridor still measures across them
  // Widen the baked ribbon by the real gap to the façades, the way gtamsCorridor does.
  float extra = 0;
  for (float s = .4f; s <= reach; s += .4f) {
    if (gtamsInsideMass(x + dir.x * s, z + dir.y * s)) break;
    if (gtamsInWaterPoly(x + dir.x * s, z + dir.y * s) && !gtamsOnBridge(x + dir.x * s, z + dir.y * s)) break;
    extra = s;
  }
  for (float s = .4f; s <= reach; s += .4f) {
    if (gtamsInsideMass(x - dir.x * s, z - dir.y * s)) break;
    if (gtamsInWaterPoly(x - dir.x * s, z - dir.y * s) && !gtamsOnBridge(x - dir.x * s, z - dir.y * s)) break;
    extra += s;
  }
  return best + extra;
}
// Snap a point onto the nearest real street: the closest point on any named carriageway or
// pedestrian shopping-street segment within reach. Dev warps and dropped pins use this so a
// transport never lands in a block interior, a yard or a canal — always on a street.
static vec2 gtamsSnapToStreet(float x, float z, float reach = 40.f) {
  float bestD = reach;
  vec2 best{std::isnan(x) ? 0 : x, std::isnan(z) ? 0 : z};
  auto scan = [&](const GtamsWay *ways, int n) {
    for (int i = 0; i < n; i++) {
      const GtamsWay &w = ways[i];
      const bool shopStreet = w.kind == 2 && w.width >= 3.2f;
      if (!gtamsCarriage(w.kind) && !shopStreet) continue;
      for (int k = 0; k + 1 < w.n; k++) {
        vec2 a = w.p[k], b = w.p[k + 1];
        vec2 d = b - a;
        float L2 = d.x * d.x + d.y * d.y;
        if (L2 < 1e-6f) continue;
        float t = ((x - a.x) * d.x + (z - a.y) * d.y) / L2;
        t = t < 0 ? 0 : (t > 1 ? 1 : t);
        vec2 q{a.x + d.x * t, a.y + d.y * t};
        float dist = len(q - vec2{x, z});
        if (dist < bestD) {
          bestD = dist;
          best = q;
        }
      }
    }
  };
  scan(GTAMS_WAYS, GTAMS_WAYS_N);
  scan(C01_WAYS, C01_WAYS_N);
  scan(C02_WAYS, C02_WAYS_N);
  scan(C03_WAYS, C03_WAYS_N);
  scan(C05_WAYS, C05_WAYS_N);
  scan(C04_WAYS, C04_WAYS_N);
  scan(C08_WAYS, C08_WAYS_N);
  scan(C09_WAYS, C09_WAYS_N);
  scan(C10_WAYS, C10_WAYS_N);
  return best;
}
// Real corridor across a street at (x, z): the span from one edge to the other, measured
// perpendicular to the given heading and stopped by a façade, a canal wall, or the reach limit.
// This is what a parked kerb row actually has to fit beside, not the baked ribbon width.
static float gtamsCorridor(float x, float z, float nx, float nz, float reach = 9.f) {
  auto ray = [&](float sx, float sz) {
    for (float s = .3f; s <= reach; s += .3f) {
      float px = x + sx * s, pz = z + sz * s;
      if (gtamsInsideMass(px, pz)) return s;
      if (gtamsInWaterPoly(px, pz) && !gtamsOnBridge(px, pz)) return s;
    }
    return reach;
  };
  return ray(nx, nz) + ray(-nx, -nz);
}
// Lane offset for traffic on a quiet quay. When the kerb row still leaves a car-width lane,
// traffic uses the open lane beside it. Otherwise both directions share the carriageway.
static float gtamsOpenLane(const GtamsWay &w) {
  if (gtamsNarrowQuay(w) && w.n >= 2) {
    vec2 a = w.p[0], b = w.p[w.n - 1];
    for (int k = 0; k + 1 < w.n; k++) {
      if (len(w.p[k + 1] - w.p[k]) < 4.f) continue;
      a = w.p[k];
      b = w.p[k + 1];
      break;
    }
    vec2 d = b - a;
    float L = len(d);
    vec2 t = L > 1e-4f ? d * (1.f / L) : vec2{1, 0};
    vec2 n{-t.y, t.x};
    vec2 mid = (a + b) * .5f;
    float park = gtamsCanalSide(mid, n);
    // Measure the real corridor and only keep the kerb row when a car still fits beside it.
    if (gtamsKerbRowFits(gtamsCorridor(mid.x, mid.y, n.x, n.y), .97f))
      return -park * (gtamsQuayCarHalf(w.width) + .08f);
  }
  // No kerb row: both directions share the carriageway, one lane each side of the centre.
  return w.width < 5.4f ? 1.15f : 1.65f;
}
// Dry pavement, kept back from the quay lip. Bridges stay walkable.
static bool gtamsWalkDry(float x, float z) {
  if (gtamsInsideMass(x, z)) return false;
  if (gtamsOnBridge(x, z)) return true;
  return !gtamsInWaterPoly(x, z) && gtamsWaterGap(x, z) > .72f;
}
// Local width of the water, the shortest bank-to-bank span through this point.
static float gtamsCanalSpan(float x, float z) {
  if (!gtamsInWaterPoly(x, z)) return 0;
  static float cx = 1e9f, cz = 1e9f, cached = 0;
  if (fabsf(x - cx) < .45f && fabsf(z - cz) < .45f) return cached;
  float best = 1e9f;
  for (int i = 0; i < 8; i++) {
    float a = i * PI / 8, dx = cosf(a), dz = sinf(a);
    auto walk = [&](float sx, float sz) {
      for (float s = .4f; s <= 44.f; s += .4f)
        if (!gtamsInWaterPoly(x + sx * s, z + sz * s)) return s;
      return 44.f;
    };
    best = std::min(best, walk(dx, dz) + walk(-dx, -dz));
  }
  cx = x;
  cz = z;
  cached = best;
  return best;
}
// City canals stay climbable. Wide water, and quays too tall to haul, do not.
static bool gtamsCanalClimbable(float x, float z) {
  if (!gtamsInWaterPoly(x, z) || gtamsOnBridge(x, z)) return true;
  if (0.f - WATER_Y > 2.95f) return false;
  return gtamsCanalSpan(x, z) <= 38.f;
}
static float gtamsRingDist(float x, float z, const vec2 *p, int n) {
  if (gtamsPointIn(x, z, p, n)) return 0;
  float best = 1e9f;
  for (int i = 0; i < n; i++) {
    float t = 0, d = gtamsSegDist(x, z, p[i], p[(i + 1) % n], t);
    if (d < best) best = d;
  }
  return best;
}
// Title camera stays this far from every solid wall, including De Waag.
static bool gtamsCamOpen(float x, float z, float rad = 1.15f) {
  if (gtamsInWater(x, z)) return false;
  if (gtamsRingDist(x, z, GTAMS_WAAG, GTAMS_WAAG_N) < rad) return false;
  auto scan = [&](const GtamsMass *ms, int n, int off) {
    for (int i = 0; i < n; i++) {
      // The padded box covers the polygon plus rad, so a miss proves the ring distance cannot beat rad.
      if (!gtamsBoxHit(gi.mass[off + i], x, z)) continue;
      if (gtamsRingDist(x, z, ms[i].p, ms[i].n) < rad) return false;
    }
    return true;
  };
  return scan(GTAMS_MASSES, GTAMS_MASSES_N, gi.mOff[0]) && scan(C01_MASSES, C01_MASSES_N, gi.mOff[1]) &&
         scan(C02_MASSES, C02_MASSES_N, gi.mOff[2]) && scan(C03_MASSES, C03_MASSES_N, gi.mOff[3]) &&
         scan(C05_MASSES, C05_MASSES_N, gi.mOff[4]) && scan(C06_MASSES, C06_MASSES_N, gi.mOff[5]) &&
         scan(C04_MASSES, C04_MASSES_N, gi.mOff[6]) &&
         scan(C08_MASSES, C08_MASSES_N, gi.mOff[7]) &&
         scan(C09_MASSES, C09_MASSES_N, gi.mOff[8]) &&
         scan(C10_MASSES, C10_MASSES_N, gi.mOff[9]);
}
// Stand a bike side-on to the nearest façade. Door gaps stay empty. Returns false when no wall is close enough.
static bool gtamsFacadePark(float x, float z, float *ox, float *oz, float *yaw) {
  float best = 4.2f;
  vec2 hit{}, along{};
  bool found = false;
  auto consider = [&](const GtamsMass &b) {
    if (fabsf(b.cx - x) > 16.f || fabsf(b.cz - z) > 16.f) return;
    for (int e = 0; e < b.n; e++) {
      float t = 0, d = gtamsSegDist(x, z, b.p[e], b.p[(e + 1) % b.n], t);
      if (d >= best) continue;
      vec2 a = b.p[e], c = b.p[(e + 1) % b.n], edge = c - a;
      float span = len(edge);
      if (span < 2.4f) continue;
      float u = t * span;
      float door = fmodf(u, 4.6f);
      if (u < 1.1f || span - u < 1.1f || door < 1.25f) continue;
      vec2 q = a + edge * t;
      vec2 n = q - vec2{x, z};
      float L = len(n);
      if (L < 1e-3f) n = vec2{x, z} - vec2{b.cx, b.cz};
      L = len(n);
      if (L < 1e-3f) continue;
      n = n * (1.f / L);
      vec2 stand = q - n * .62f;
      if (gtamsInsideMass(stand.x, stand.y) || gtamsInWater(stand.x, stand.y) || gtamsOnBridge(stand.x, stand.y)) continue;
      if (gtamsStreetDist(stand.x, stand.y) < 2.2f) continue;
      best = d;
      hit = stand;
      along = edge * (1.f / span);
      found = true;
    }
  };
  for (int i = 0; i < GTAMS_MASSES_N; i++) consider(GTAMS_MASSES[i]);
  for (int i = 0; i < C01_MASSES_N; i++) consider(C01_MASSES[i]);
  for (int i = 0; i < C02_MASSES_N; i++) consider(C02_MASSES[i]);
  for (int i = 0; i < C03_MASSES_N; i++) consider(C03_MASSES[i]);
  for (int i = 0; i < C05_MASSES_N; i++) consider(C05_MASSES[i]);
  for (int i = 0; i < C06_MASSES_N; i++) consider(C06_MASSES[i]);
  for (int i = 0; i < C04_MASSES_N; i++) consider(C04_MASSES[i]);
  for (int i = 0; i < C08_MASSES_N; i++) consider(C08_MASSES[i]);
  for (int i = 0; i < C09_MASSES_N; i++) consider(C09_MASSES[i]);
  for (int i = 0; i < C10_MASSES_N; i++) consider(C10_MASSES[i]);
  if (!found) return false;
  *ox = hit.x;
  *oz = hit.y;
  *yaw = atan2f(along.y, along.x);
  return true;
}
static const char *gtamsStreetName(float x, float z) {
  const char *best = "";
  float bestD = 14.f;
  auto scan = [&](const GtamsWay *ways, int n) {
    for (int i = 0; i < n; i++) {
      const GtamsWay &w = ways[i];
      if (!gtamsCarriage(w.kind) || !w.name || !w.name[0]) continue;
      for (int k = 0; k + 1 < w.n; k++) {
        float t = 0, d = gtamsSegDist(x, z, w.p[k], w.p[k + 1], t);
        if (d < bestD) {
          bestD = d;
          best = w.name;
        }
      }
    }
  };
  scan(GTAMS_WAYS, GTAMS_WAYS_N);
  scan(C01_WAYS, C01_WAYS_N);
  scan(C02_WAYS, C02_WAYS_N);
  scan(C03_WAYS, C03_WAYS_N);
  scan(C05_WAYS, C05_WAYS_N);
  scan(C04_WAYS, C04_WAYS_N);
  scan(C08_WAYS, C08_WAYS_N);
  scan(C09_WAYS, C09_WAYS_N);
  scan(C10_WAYS, C10_WAYS_N);
  return best;
}

// Extent of everything built (all units' masses, ways and waters), computed once. The city map
// fits and clamps to this, not to MAP_* (the playable bounds): baked strips reach past them
// (base streets to x 466 / z 565, C03 to z -882), and the map must show the whole city as it grows.
struct GtamsExtent {
  float x0, x1, z0, z1;
};
static const GtamsExtent &gtamsBuiltExtent() {
  static const GtamsExtent e = [] {
    GtamsExtent r{MAP_X0, MAP_X1, MAP_Z0, MAP_Z1};
    auto grow = [&](const vec2 *p, int n) {
      for (int k = 0; p && k < n; k++) {
        r.x0 = fminf(r.x0, p[k].x);
        r.x1 = fmaxf(r.x1, p[k].x);
        r.z0 = fminf(r.z0, p[k].y);
        r.z1 = fmaxf(r.z1, p[k].y);
      }
    };
#define GTAMS_EXT_M(U) for (int i = 0; i < U##_MASSES_N; i++) grow(U##_MASSES[i].p, U##_MASSES[i].n);
#define GTAMS_EXT_W(U) for (int i = 0; i < U##_WAYS_N; i++) grow(U##_WAYS[i].p, U##_WAYS[i].n);
#define GTAMS_EXT_A(U) for (int i = 0; i < U##_WATERS_N; i++) grow(U##_WATERS[i].p, U##_WATERS[i].n);
    GTAMS_EXT_M(GTAMS) GTAMS_EXT_M(C01) GTAMS_EXT_M(C02) GTAMS_EXT_M(C03) GTAMS_EXT_M(C05) GTAMS_EXT_M(C06)
    GTAMS_EXT_M(C04) GTAMS_EXT_M(C08) GTAMS_EXT_M(C09) GTAMS_EXT_M(C10)
    GTAMS_EXT_W(GTAMS) GTAMS_EXT_W(C01) GTAMS_EXT_W(C02) GTAMS_EXT_W(C03) GTAMS_EXT_W(C05)
    GTAMS_EXT_W(C04) GTAMS_EXT_W(C08) GTAMS_EXT_W(C09) GTAMS_EXT_W(C10)
    GTAMS_EXT_A(GTAMS) GTAMS_EXT_A(C01) GTAMS_EXT_A(C02) GTAMS_EXT_A(C03) GTAMS_EXT_A(C05)
    GTAMS_EXT_A(C04) GTAMS_EXT_A(C08) GTAMS_EXT_A(C09) GTAMS_EXT_A(C10)
#undef GTAMS_EXT_M
#undef GTAMS_EXT_W
#undef GTAMS_EXT_A
    return r;
  }();
  return e;
}
