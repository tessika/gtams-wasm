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
  std::set<const GtamsBridge *> dry;  // bridges over dry ground: laid flat
  int mOff[128] {}, wOff[128] {}, brOff[128] {}, waOff[128] {};  // one per GTAMS_UNITS slot (room to grow)
  GtamsBBox gel {}, klv {}, square {}, waag {};
};
static GtamsBoxIndex gi;
// ---- Unit registry -------------------------------------------------------------------------
// Every baked area, in its box-index slot order. EVERY per-unit loop in the engine iterates this
// table: adding an area is one line here (plus its data/kit includes), not sixty hand-edited
// call sites (that is how the box-index offsets and a C06->C10 water slot fall-through slipped
// in). Tables an area does not have are nullptr / 0. fronts: storefront passes run on it
// (C06, the Centraal shell, has none).
struct GtamsUnit {
  const char *tag;
  int slot;
  const GtamsMass *masses;
  int massN;
  const GtamsWay *ways;
  int wayN;
  const GtamsBridge *bridges;
  int bridgeN;
  const GtamsWater *waters;
  int waterN;
  bool fronts;           // storefront passes (gtamsShops / branded fronts) run on its masses
  float shopStreetReach; // gtamsShops: a front's kerb point must be this close to a carriageway
  int shopCap;           // gtamsShops: at most this many fronts per tile from this area onward
};
static const GtamsUnit GTAMS_UNITS[] = {
    {"GTAMS", 0, GTAMS_MASSES, GTAMS_MASSES_N, GTAMS_WAYS, GTAMS_WAYS_N, GTAMS_BRIDGES, GTAMS_BRIDGES_N, GTAMS_WATERS, GTAMS_WATERS_N, true, 24.f, 1 << 30},
    {"C01", 1, C01_MASSES, C01_MASSES_N, C01_WAYS, C01_WAYS_N, C01_BRIDGES, C01_BRIDGES_N, C01_WATERS, C01_WATERS_N, true, 24.f, 1 << 30},
    {"C02", 2, C02_MASSES, C02_MASSES_N, C02_WAYS, C02_WAYS_N, C02_BRIDGES, C02_BRIDGES_N, C02_WATERS, C02_WATERS_N, true, 24.f, 1 << 30},
    {"C03", 3, C03_MASSES, C03_MASSES_N, C03_WAYS, C03_WAYS_N, C03_BRIDGES, C03_BRIDGES_N, C03_WATERS, C03_WATERS_N, true, 24.f, 1 << 30},
    {"C05", 4, C05_MASSES, C05_MASSES_N, C05_WAYS, C05_WAYS_N, nullptr, 0, C05_WATERS, C05_WATERS_N, true, 24.f, 1 << 30},
    {"C06", 5, C06_MASSES, C06_MASSES_N, nullptr, 0, nullptr, 0, nullptr, 0, false, 24.f, 1 << 30},
    {"C04", 6, C04_MASSES, C04_MASSES_N, C04_WAYS, C04_WAYS_N, C04_BRIDGES, C04_BRIDGES_N, C04_WATERS, C04_WATERS_N, true, 24.f, 1 << 30},
    {"C08", 7, C08_MASSES, C08_MASSES_N, C08_WAYS, C08_WAYS_N, C08_BRIDGES, C08_BRIDGES_N, C08_WATERS, C08_WATERS_N, true, 24.f, 1 << 30},
    {"C09", 8, C09_MASSES, C09_MASSES_N, C09_WAYS, C09_WAYS_N, C09_BRIDGES, C09_BRIDGES_N, C09_WATERS, C09_WATERS_N, true, 24.f, 1 << 30},
    {"C10", 9, C10_MASSES, C10_MASSES_N, C10_WAYS, C10_WAYS_N, C10_BRIDGES, C10_BRIDGES_N, C10_WATERS, C10_WATERS_N, true, 11.f, 10},  // C10 bakes its own fronts tighter: 10 per tile, kerb within 11 m
    {"C11", 10, C11_MASSES, C11_MASSES_N, C11_WAYS, C11_WAYS_N, C11_BRIDGES, C11_BRIDGES_N, C11_WATERS, C11_WATERS_N, true, 24.f, 1 << 30},
    {"C12", 11, C12_MASSES, C12_MASSES_N, C12_WAYS, C12_WAYS_N, C12_BRIDGES, C12_BRIDGES_N, C12_WATERS, C12_WATERS_N, true, 24.f, 1 << 30},
    // slot 12 is unused
    {"C30", 13, C30_MASSES, C30_MASSES_N, C30_WAYS, C30_WAYS_N, C30_BRIDGES, C30_BRIDGES_N, C30_WATERS, C30_WATERS_N, true, 24.f, 1 << 30},
    {"C15", 14, C15_MASSES, C15_MASSES_N, C15_WAYS, C15_WAYS_N, C15_BRIDGES, C15_BRIDGES_N, C15_WATERS, C15_WATERS_N, true, 24.f, 1 << 30},
    {"C31", 15, C31_MASSES, C31_MASSES_N, C31_WAYS, C31_WAYS_N, C31_BRIDGES, C31_BRIDGES_N, C31_WATERS, C31_WATERS_N, true, 24.f, 1 << 30},
    {"C13", 16, C13_MASSES, C13_MASSES_N, C13_WAYS, C13_WAYS_N, C13_BRIDGES, C13_BRIDGES_N, C13_WATERS, C13_WATERS_N, true, 24.f, 1 << 30},
    {"C32", 17, C32_MASSES, C32_MASSES_N, C32_WAYS, C32_WAYS_N, C32_BRIDGES, C32_BRIDGES_N, C32_WATERS, C32_WATERS_N, true, 24.f, 1 << 30},
    {"C33", 18, C33_MASSES, C33_MASSES_N, C33_WAYS, C33_WAYS_N, C33_BRIDGES, C33_BRIDGES_N, C33_WATERS, C33_WATERS_N, true, 24.f, 1 << 30},
    {"C16", 19, C16_MASSES, C16_MASSES_N, C16_WAYS, C16_WAYS_N, C16_BRIDGES, C16_BRIDGES_N, C16_WATERS, C16_WATERS_N, true, 24.f, 1 << 30},
    {"C14", 20, C14_MASSES, C14_MASSES_N, C14_WAYS, C14_WAYS_N, C14_BRIDGES, C14_BRIDGES_N, C14_WATERS, C14_WATERS_N, true, 24.f, 1 << 30},
    {"C17", 21, C17_MASSES, C17_MASSES_N, C17_WAYS, C17_WAYS_N, C17_BRIDGES, C17_BRIDGES_N, C17_WATERS, C17_WATERS_N, true, 24.f, 1 << 30},
    {"C19", 22, C19_MASSES, C19_MASSES_N, C19_WAYS, C19_WAYS_N, C19_BRIDGES, C19_BRIDGES_N, C19_WATERS, C19_WATERS_N, true, 24.f, 1 << 30},
    {"C18", 23, C18_MASSES, C18_MASSES_N, C18_WAYS, C18_WAYS_N, C18_BRIDGES, C18_BRIDGES_N, C18_WATERS, C18_WATERS_N, true, 24.f, 1 << 30},
    {"C21", 24, C21_MASSES, C21_MASSES_N, C21_WAYS, C21_WAYS_N, C21_BRIDGES, C21_BRIDGES_N, C21_WATERS, C21_WATERS_N, true, 24.f, 1 << 30},
    {"C20", 25, C20_MASSES, C20_MASSES_N, C20_WAYS, C20_WAYS_N, C20_BRIDGES, C20_BRIDGES_N, C20_WATERS, C20_WATERS_N, true, 24.f, 1 << 30},
    {"C22", 26, C22_MASSES, C22_MASSES_N, C22_WAYS, C22_WAYS_N, C22_BRIDGES, C22_BRIDGES_N, C22_WATERS, C22_WATERS_N, true, 24.f, 1 << 30},
    {"C28", 27, C28_MASSES, C28_MASSES_N, C28_WAYS, C28_WAYS_N, C28_BRIDGES, C28_BRIDGES_N, C28_WATERS, C28_WATERS_N, true, 24.f, 1 << 30},
    {"C23", 28, C23_MASSES, C23_MASSES_N, C23_WAYS, C23_WAYS_N, C23_BRIDGES, C23_BRIDGES_N, C23_WATERS, C23_WATERS_N, true, 24.f, 1 << 30},
    {"C24", 29, C24_MASSES, C24_MASSES_N, C24_WAYS, C24_WAYS_N, C24_BRIDGES, C24_BRIDGES_N, C24_WATERS, C24_WATERS_N, true, 24.f, 1 << 30},
    {"C25", 30, C25_MASSES, C25_MASSES_N, C25_WAYS, C25_WAYS_N, C25_BRIDGES, C25_BRIDGES_N, C25_WATERS, C25_WATERS_N, true, 24.f, 1 << 30},
    {"C26", 31, C26_MASSES, C26_MASSES_N, C26_WAYS, C26_WAYS_N, C26_BRIDGES, C26_BRIDGES_N, C26_WATERS, C26_WATERS_N, true, 24.f, 1 << 30},
    {"C27", 32, C27_MASSES, C27_MASSES_N, C27_WAYS, C27_WAYS_N, C27_BRIDGES, C27_BRIDGES_N, C27_WATERS, C27_WATERS_N, true, 24.f, 1 << 30},
    {"HAND", 33, HAND_MASSES, HAND_MASSES_N, nullptr, 0, nullptr, 0, nullptr, 0, true, 24.f, 1 << 30},  // placed by hand (hand_data.inc)
    {"YARD", 41, nullptr, 0, YARD_WAYS, YARD_WAYS_N, nullptr, 0, nullptr, 0, false, 24.f, 0},  // service roads of the Food Center (yard.inc draws them)
    {"HARB", 40, nullptr, 0, nullptr, 0, nullptr, 0, HARB_WATERS, HARB_WATERS_N, false, 24.f, 0},  // the harbour basins round Centraal
    {"FILL", 39, FILL_MASSES, FILL_MASSES_N, nullptr, 0, nullptr, 0, nullptr, 0, true, 24.f, 1 << 30},  // fell between two strips (find_missing_buildings.py); 37 and 38: city/west
    {"C35", 34, C35_MASSES, C35_MASSES_N, C35_WAYS, C35_WAYS_N, C35_BRIDGES, C35_BRIDGES_N, C35_WATERS, C35_WATERS_N, true, 24.f, 1 << 30},
    {"C34", 35, C34_MASSES, C34_MASSES_N, C34_WAYS, C34_WAYS_N, C34_BRIDGES, C34_BRIDGES_N, C34_WATERS, C34_WATERS_N, true, 24.f, 1 << 30},
    {"C36", 36, C36_MASSES, C36_MASSES_N, C36_WAYS, C36_WAYS_N, C36_BRIDGES, C36_BRIDGES_N, C36_WATERS, C36_WATERS_N, true, 24.f, 1 << 30},
    {"RING", 38, RING_MASSES, RING_MASSES_N, nullptr, 0, nullptr, 0, nullptr, 0, true, 24.f, 1 << 30},  // the A10 (ring.inc)
    {"DYKE", 44, DYKE_SOLIDS, DYKE_SOLIDS_N, nullptr, 0, nullptr, 0, nullptr, 0, true, 24.f, 1 << 30},  // the ring railway (dyke.inc)
    {"C40", 37, C40_MASSES, C40_MASSES_N, C40_WAYS, C40_WAYS_N, C40_BRIDGES, C40_BRIDGES_N, C40_WATERS, C40_WATERS_N, true, 24.f, 1 << 30},
    {"C41", 42, C41_MASSES, C41_MASSES_N, C41_WAYS, C41_WAYS_N, C41_BRIDGES, C41_BRIDGES_N, C41_WATERS, C41_WATERS_N, true, 24.f, 1 << 30},
    {"C42", 43, C42_MASSES, C42_MASSES_N, C42_WAYS, C42_WAYS_N, C42_BRIDGES, C42_BRIDGES_N, C42_WATERS, C42_WATERS_N, true, 24.f, 1 << 30},
    {"C43", 45, C43_MASSES, C43_MASSES_N, C43_WAYS, C43_WAYS_N, C43_BRIDGES, C43_BRIDGES_N, C43_WATERS, C43_WATERS_N, true, 24.f, 1 << 30},
    {"C37", 46, C37_MASSES, C37_MASSES_N, C37_WAYS, C37_WAYS_N, C37_BRIDGES, C37_BRIDGES_N, C37_WATERS, C37_WATERS_N, true, 24.f, 1 << 30},
    {"C44", 47, C44_MASSES, C44_MASSES_N, C44_WAYS, C44_WAYS_N, C44_BRIDGES, C44_BRIDGES_N, C44_WATERS, C44_WATERS_N, true, 24.f, 1 << 30},
    {"C45", 48, C45_MASSES, C45_MASSES_N, C45_WAYS, C45_WAYS_N, C45_BRIDGES, C45_BRIDGES_N, C45_WATERS, C45_WATERS_N, true, 24.f, 1 << 30},
    {"C46", 49, C46_MASSES, C46_MASSES_N, C46_WAYS, C46_WAYS_N, C46_BRIDGES, C46_BRIDGES_N, C46_WATERS, C46_WATERS_N, true, 24.f, 1 << 30},
    {"C47", 50, C47_MASSES, C47_MASSES_N, C47_WAYS, C47_WAYS_N, C47_BRIDGES, C47_BRIDGES_N, C47_WATERS, C47_WATERS_N, true, 24.f, 1 << 30},
    {"C48", 51, C48_MASSES, C48_MASSES_N, C48_WAYS, C48_WAYS_N, C48_BRIDGES, C48_BRIDGES_N, C48_WATERS, C48_WATERS_N, true, 24.f, 1 << 30},
    {"C49", 52, C49_MASSES, C49_MASSES_N, C49_WAYS, C49_WAYS_N, C49_BRIDGES, C49_BRIDGES_N, C49_WATERS, C49_WATERS_N, true, 24.f, 1 << 30},
    {"C50", 53, C50_MASSES, C50_MASSES_N, C50_WAYS, C50_WAYS_N, C50_BRIDGES, C50_BRIDGES_N, C50_WATERS, C50_WATERS_N, true, 24.f, 1 << 30},
    {"C51", 54, C51_MASSES, C51_MASSES_N, C51_WAYS, C51_WAYS_N, C51_BRIDGES, C51_BRIDGES_N, C51_WATERS, C51_WATERS_N, true, 24.f, 1 << 30},
    {"C54", 55, C54_MASSES, C54_MASSES_N, C54_WAYS, C54_WAYS_N, C54_BRIDGES, C54_BRIDGES_N, C54_WATERS, C54_WATERS_N, true, 24.f, 1 << 30},
    {"C55", 56, C55_MASSES, C55_MASSES_N, C55_WAYS, C55_WAYS_N, C55_BRIDGES, C55_BRIDGES_N, C55_WATERS, C55_WATERS_N, true, 24.f, 1 << 30},
    {"C56", 57, C56_MASSES, C56_MASSES_N, C56_WAYS, C56_WAYS_N, C56_BRIDGES, C56_BRIDGES_N, C56_WATERS, C56_WATERS_N, true, 24.f, 1 << 30},
    {"C57", 58, C57_MASSES, C57_MASSES_N, C57_WAYS, C57_WAYS_N, C57_BRIDGES, C57_BRIDGES_N, C57_WATERS, C57_WATERS_N, true, 24.f, 1 << 30},
    {"C58", 59, C58_MASSES, C58_MASSES_N, C58_WAYS, C58_WAYS_N, C58_BRIDGES, C58_BRIDGES_N, C58_WATERS, C58_WATERS_N, true, 24.f, 1 << 30},
    {"C59", 60, C59_MASSES, C59_MASSES_N, C59_WAYS, C59_WAYS_N, C59_BRIDGES, C59_BRIDGES_N, C59_WATERS, C59_WATERS_N, true, 24.f, 1 << 30},
    {"C60", 61, C60_MASSES, C60_MASSES_N, C60_WAYS, C60_WAYS_N, C60_BRIDGES, C60_BRIDGES_N, C60_WATERS, C60_WATERS_N, true, 24.f, 1 << 30},
    {"C61", 62, C61_MASSES, C61_MASSES_N, C61_WAYS, C61_WAYS_N, C61_BRIDGES, C61_BRIDGES_N, C61_WATERS, C61_WATERS_N, true, 24.f, 1 << 30},
    {"C62", 63, C62_MASSES, C62_MASSES_N, C62_WAYS, C62_WAYS_N, C62_BRIDGES, C62_BRIDGES_N, C62_WATERS, C62_WATERS_N, true, 24.f, 1 << 30},
    {"C63", 64, C63_MASSES, C63_MASSES_N, C63_WAYS, C63_WAYS_N, C63_BRIDGES, C63_BRIDGES_N, C63_WATERS, C63_WATERS_N, true, 24.f, 1 << 30},
    {"C64", 65, C64_MASSES, C64_MASSES_N, C64_WAYS, C64_WAYS_N, C64_BRIDGES, C64_BRIDGES_N, C64_WATERS, C64_WATERS_N, true, 24.f, 1 << 30},
    {"C65", 66, C65_MASSES, C65_MASSES_N, C65_WAYS, C65_WAYS_N, C65_BRIDGES, C65_BRIDGES_N, C65_WATERS, C65_WATERS_N, true, 24.f, 1 << 30},
    {"C66", 67, C66_MASSES, C66_MASSES_N, C66_WAYS, C66_WAYS_N, C66_BRIDGES, C66_BRIDGES_N, C66_WATERS, C66_WATERS_N, true, 24.f, 1 << 30},
    {"C67", 68, C67_MASSES, C67_MASSES_N, C67_WAYS, C67_WAYS_N, C67_BRIDGES, C67_BRIDGES_N, C67_WATERS, C67_WATERS_N, true, 24.f, 1 << 30},
    {"C29", 69, C29_MASSES, C29_MASSES_N, C29_WAYS, C29_WAYS_N, C29_BRIDGES, C29_BRIDGES_N, C29_WATERS, C29_WATERS_N, true, 24.f, 1 << 30},
};
static const int GTAMS_UNIT_N = (int)(sizeof GTAMS_UNITS / sizeof GTAMS_UNITS[0]);
static bool giReady = false;
static inline bool gtamsBoxHit(const GtamsBBox &b, float x, float z) {
  // Before the index exists (or on a build without it) nothing is skipped, so queries stay exact.
  return !giReady || (x >= b.x0 && x <= b.x1 && z >= b.z0 && z <= b.z1);
}
// Which boxes of a kind reach into each 16 m cell, as (unit index << 16 | index), in registry order. A
// point query walks its own cell's list with the same box test as the full scan, so it gives the same
// answer (tools/harness/query_audit proves it) without looking at the whole city. Built with the index.
struct GtamsCells {
  static constexpr float C = 16;
  std::vector<std::vector<int>> cell;
  int nx = 0, nz = 0;
  void open() {
    nx = (int)((MAP_X1 - MAP_X0 + 160) / C) + 1, nz = (int)((MAP_Z1 - MAP_Z0 + 160) / C) + 1;
    cell.assign(nx * nz, {});
  }
  void add(const GtamsBBox &b, int id) {
    const int i0 = std::max(0, (int)floorf((b.x0 - MAP_X0 + 80) / C)), i1 = std::min(nx - 1, (int)floorf((b.x1 - MAP_X0 + 80) / C));
    const int j0 = std::max(0, (int)floorf((b.z0 - MAP_Z0 + 80) / C)), j1 = std::min(nz - 1, (int)floorf((b.z1 - MAP_Z0 + 80) / C));
    for (int j = j0; j <= j1; j++)
      for (int i = i0; i <= i1; i++) cell[j * nx + i].push_back(id);
  }
  const std::vector<int> *at(float x, float z) const {  // null: no index yet or off the grid, scan everything
    if (!giReady || cell.empty()) return nullptr;
    const int i = (int)floorf((x - MAP_X0 + 80) / C), j = (int)floorf((z - MAP_Z0 + 80) / C);
    return i < 0 || j < 0 || i >= nx || j >= nz ? nullptr : &cell[j * nx + i];
  }
};
static GtamsCells gcMass, gcWater, gcBridge, gcStreet;  // gcStreet: carriageways and wide shopping streets
static GtamsCells gcWay2;                               // every footway-kind way: gtamsWayWidthAt / gtamsNarrowNear ask per furniture candidate
static std::vector<GtamsBBox> gGreenBox;                // bounding box per green, once: gtamsGreens tests it before the polygon test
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
static bool gtamsInWaterPoly(float x, float z);
static bool gtamsBridgeWet(const GtamsBridge &b) {
  for (int k = 0; k + 1 < b.n; k++) {
    const vec2 d = b.p[k + 1] - b.p[k];
    const float L = len(d);
    if (L < .01f) continue;
    const vec2 t = d * (1.f / L), nrm{-t.y, t.x};
    const float side = b.width * .5f + 2.5f;
    for (float s = 0; s <= L; s += .5f)
      for (float o = -1; o <= 1; o += .25f) {
        const vec2 q = b.p[k] + t * s + nrm * (o * side);
        if (gtamsInWaterPoly(q.x, q.y)) return true;
      }
  }
  return false;
}
static void gtamsBuildIndex() {
  if (giReady) return;
  giReady = true;
  // Each unit's offset is the table size *before* that unit's entries go in, taken inside the
  // loop that pushes them (hoisting it out once left every offset at 0). Entries an area lacks
  // still get a slot-consistent offset; nullptr entries push an empty box so indices never shift.
  for (const GtamsUnit &u : GTAMS_UNITS) {
    gi.mOff[u.slot] = (int)gi.massIn.size();
    for (int i = 0; i < u.massN; i++) {
      gi.massIn.push_back(gtamsPolyBox(u.masses[i].p, u.masses[i].n, .02f));
      // The padded twin answers "is this point near the polygon" for the camera clearance and the
      // bike parking, both of which only ever ask within a few metres of a footprint.
      gi.mass.push_back(gtamsPolyBox(u.masses[i].p, u.masses[i].n, 5.f));
    }
  }
  for (const GtamsUnit &u : GTAMS_UNITS) {
    gi.wOff[u.slot] = (int)gi.way.size();
    for (int i = 0; i < u.wayN; i++) {
      const GtamsWay &w = u.ways[i];
      // A way box has to cover every segment's offset centreline plus the reach of the questions
      // asked of ways: corridor 10 m, street name 14 m, parked rows and racks a few metres.
      // tools/harness/run.sh proves indexed == exact for every query inside this reach.
      float pad = GTAMS_WAY_PAD + w.width * .5f + fabsf(w.offset);
      gi.way.push_back(gtamsPolyBox(w.p, w.n, pad));
    }
  }
  for (const GtamsUnit &u : GTAMS_UNITS) {
    gi.brOff[u.slot] = (int)gi.bridge.size();
    for (int i = 0; i < u.bridgeN; i++) {
      const GtamsBridge &b = u.bridges[i];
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
  for (const GtamsUnit &u : GTAMS_UNITS) {
    gi.waOff[u.slot] = (int)gi.water.size();
    for (int i = 0; i < u.waterN; i++)
      gi.water.push_back(u.waters[i].p ? gtamsPolyBox(u.waters[i].p, u.waters[i].n, 8.f) : GtamsBBox{0, 0, 0, 0});
  }
  for (GtamsCells *c : {&gcMass, &gcWater, &gcBridge, &gcStreet, &gcWay2}) c->open();
  for (int u = 0; u < GTAMS_UNIT_N; u++) {
    const GtamsUnit &U = GTAMS_UNITS[u];
    for (int i = 0; i < U.massN; i++) gcMass.add(gi.massIn[gi.mOff[U.slot] + i], u << 16 | i);
    for (int i = 0; i < U.waterN; i++) gcWater.add(gi.water[gi.waOff[U.slot] + i], u << 16 | i);
    for (int i = 0; i < U.bridgeN; i++) gcBridge.add(gi.bridge[gi.brOff[U.slot] + i], u << 16 | i);
    for (int i = 0; i < U.wayN; i++) {
      const int k = U.ways[i].kind;
      if (k == 0 || k == 3 || k == 4 || (k == 2 && U.ways[i].width >= 3.2f)) gcStreet.add(gi.way[gi.wOff[U.slot] + i], u << 16 | i);
      if (k == 2) gcWay2.add(gi.way[gi.wOff[U.slot] + i], u << 16 | i);
    }
  }
  // A bridge with no water under or beside its deck (its water is not built yet, or it spans a railway or a road) lies
  // flat, as plain street: a hump there stood on flat ground and people went through it (issue 16).
  for (const GtamsUnit &u : GTAMS_UNITS)
    for (int i = 0; i < u.bridgeN; i++)
      if (u.bridges[i].p && !gtamsBridgeWet(u.bridges[i])) gi.dry.insert(&u.bridges[i]);
  // One bounding box per green: gtamsGreens rejects on it before the polygon-vs-tile test
  // (341 greens are tested by every tile in the city).
  gGreenBox.clear();
  for (int i = 0; i < GREENS_N; i++) gGreenBox.push_back(gtamsPolyBox(GREENS[i].p, GREENS[i].n, 0));
}
static bool gtamsBridgeDry(const GtamsBridge &b) { return gi.dry.count(&b) > 0; }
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
  if (gtamsBridgeDry(b)) return .026f;  // under every street ribbon: it only paves what they leave open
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
      if (!gtamsBoxHit(gi.bridge[off + i], x, z) || gtamsBridgeDry(b)) continue;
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
  if (const std::vector<int> *c = gcBridge.at(x, z))
    for (int e : *c) scan(GTAMS_UNITS[e >> 16].bridges + (e & 0xffff), 1, gi.brOff[GTAMS_UNITS[e >> 16].slot] + (e & 0xffff));
  else
    for (const GtamsUnit &u : GTAMS_UNITS) scan(u.bridges, u.bridgeN, gi.brOff[u.slot]);
  if (hit && yOut) *yOut = y;
  return hit;
}
static bool gtamsInWaterPoly(float x, float z) {
  if (gtamsBoxHit(gi.gel, x, z) && gtamsPointIn(x, z, GTAMS_GELDERSEKADE, GTAMS_GELDERSEKADE_N)) return true;
  if (gtamsBoxHit(gi.klv, x, z) && gtamsPointIn(x, z, GTAMS_KLOVENIERSBURGWAL, GTAMS_KLOVENIERSBURGWAL_N)) return true;
  if (const std::vector<int> *c = gcWater.at(x, z)) {
    for (int e : *c) {
      const GtamsUnit &u = GTAMS_UNITS[e >> 16];
      const GtamsWater &w = u.waters[e & 0xffff];
      if (w.p && gtamsBoxHit(gi.water[gi.waOff[u.slot] + (e & 0xffff)], x, z) && gtamsPointIn(x, z, w.p, w.n)) return true;
    }
    return false;
  }
  for (int i = 0; i < GTAMS_WATERS_N; i++)
    if (gtamsBoxHit(gi.water[gi.waOff[0] + i], x, z) && gtamsPointIn(x, z, GTAMS_WATERS[i].p, GTAMS_WATERS[i].n)) return true;
  for (const GtamsUnit &u : GTAMS_UNITS) {
    if (u.slot == 0 || !u.waters) continue;  // the base waters are scanned above
    for (int i = 0; i < u.waterN; i++)
      if (u.waters[i].p && gtamsBoxHit(gi.water[gi.waOff[u.slot] + i], x, z) && gtamsPointIn(x, z, u.waters[i].p, u.waters[i].n)) return true;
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
// The Jordaan inside its canals (Prinsengracht, Brouwersgracht, Lijnbaansgracht, Looiersgracht): small shops, awnings, flags
// and benches at the doors, grey-brown clinkers, no parked rows in the side streets (issue #18).
static bool gtamsJordaan(float x, float z) {
  static const vec2 p[] = {{-1195, -1165}, {-985, -1010}, {-900, -830}, {-945, -690}, {-1015, -560}, {-1055, -430}, {-1110, -360},
                           {-1165, -150}, {-1212, 0},     {-1225, 185}, {-1400, 260}, {-1590, 130}, {-1535, -300}, {-1448, -545}, {-1350, -795}, {-1262, -1020}};
  if (x < -1590 || x > -900 || z < -1165 || z > 260) return false;
  bool in = false;
  const int n = (int)(sizeof p / sizeof p[0]);
  for (int i = 0, j = n - 1; i < n; j = i++)
    if ((p[i].y > z) != (p[j].y > z) && x < (p[j].x - p[i].x) * (z - p[i].y) / (p[j].y - p[i].y) + p[i].x) in = !in;
  return in;
}
// Its side streets: everything but the canals and the wide shopping streets.
static bool gtamsJordaanLane(const GtamsWay &w) {
  return w.n > 0 && gtamsJordaan(w.p[0].x, w.p[0].y) && gtamsJordaan(w.p[w.n - 1].x, w.p[w.n - 1].y) && w.width < 6.5f && !(w.name && (strstr(w.name, "gracht") || strstr(w.name, "markt")));
}
// The Albert Cuypstraat between the Ferdinand Bolstraat and the Van Woustraat: the market street, no parked cars.
static bool gtamsCuypWay(const GtamsWay &w) { return w.kind == 0 && w.n > 1 && w.name && w.p[0].x > -690 && w.p[w.n - 1].x > -600 && !strcmp(w.name, "Albert Cuypstraat"); }
static bool gtamsParkableQuay(const GtamsWay &w) { return (w.kind == 0 || w.kind == 4) && w.width >= 4.35f && !gtamsJordaanLane(w) && !gtamsCuypWay(w); }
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
  for (int i = 0; i < GTAMS_WATERS_N; i++) edge(GTAMS_WATERS[i].p, GTAMS_WATERS[i].n, gi.water[gi.waOff[0] + i]);
  for (const GtamsUnit &u : GTAMS_UNITS) {
    if (u.slot == 0 || !u.waters) continue;  // the base waters are walked above
    for (int i = 0; i < u.waterN; i++)
      if (u.waters[i].p) edge(u.waters[i].p, u.waters[i].n, gi.water[gi.waOff[u.slot] + i]);
  }
  return best;
}
static bool gtamsOnSquare(float x, float z) {
  return gtamsBoxHit(gi.square, x, z) && gtamsPointIn(x, z, GTAMS_SQUARE, GTAMS_SQUARE_N);
}
// C-07a: the Dam Square ring lives in dam_data.inc, hand-authored because GTAMS_SQUARE is the
// Nieuwmarkt. Thirteen corners, so no box-index entry; bustle asks per walk link, not per frame.
// Streets of homes, where only the real shops have a front and cars line both kerbs.
static bool gtamsHomeStreet(const GtamsWay &w) { return w.name && !strcmp(w.name, "Gillis van Ledenberchstraat"); }
// Does the wall at `mid`, with the building behind it at `inward`, stand on such a street?
static bool gtamsOnHomeStreet(vec2 mid, vec2 inward) {
  static const std::vector<const GtamsWay *> home = [] {
    std::vector<const GtamsWay *> o;
    for (const GtamsUnit &u : GTAMS_UNITS)
      for (int i = 0; i < u.wayN; i++)
        if (gtamsParkableQuay(u.ways[i]) && gtamsHomeStreet(u.ways[i])) o.push_back(&u.ways[i]);
    return o;
  }();
  for (const GtamsWay *w : home)
    for (int k = 0; k + 1 < w->n; k++) {
      float t = 0;
      const vec2 d = w->p[k + 1] - w->p[k];
      if (gtamsSegDist(mid.x, mid.y, w->p[k], w->p[k + 1], t) < 16.f && fabsf(dot(d, inward)) < .5f * len(d)) return true;
    }
  return false;
}
// The Red Light District: within `w` metres of the Oudezijds Achterburgwal from its head down to the Damstraat, of the
// Oude Kerk, or of the lanes between them. The Nieuwmarkt square and its own streets stay out of it.
static const vec2 GTAMS_REDLIGHT[] = {{-12, -176}, {-46, -122}, {-84, -74}, {-118, -30}, {-152, 24}, {-196, 62}};
static const int GTAMS_REDLIGHT_N = 6;
static bool gtamsRedLight(float x, float z, float grow = 0) {
  if (x * x + (z - 20) * (z - 20) < 80.f * 80.f) return false;
  float t = 0;
  for (int i = 0; i + 1 < GTAMS_REDLIGHT_N; i++)
    if (gtamsSegDist(x, z, GTAMS_REDLIGHT[i], GTAMS_REDLIGHT[i + 1], t) < 34.f + grow) return true;
  return gtamsSegDist(x, z, {-146, -185}, {-219, -133}, t) < 42.f + grow || gtamsSegDist(x, z, {-146, -185}, {-84, -74}, t) < 26.f + grow;
}
static bool gtamsOnDam(float x, float z) {
  return x > -556.f && x < -398.9f && z > -112.f && z < 37.5f && gtamsPointIn(x, z, DAM_SQUARE, DAM_SQUARE_N);
}
// Width of the closest way of the given kind under or next to a point. 0 when no way is near.
// Furniture uses this to stay out of narrow alleys: a 1.9 m fietsnietje does not fit a 2.3 m steeg.
// Kind 2 (the only kind anyone asks about) goes through the gcWay2 cell grid: one 16 m cell of
// candidates instead of every way of every unit, the same order, the same answers.
static float gtamsWayWidthAt(float x, float z, int kind) {
  float best = 0, bestD = 3.f;
  auto test = [&](const GtamsWay &w, int boxI) {
    if (!gtamsBoxHit(gi.way[boxI], x, z)) return;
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
  };
  if (kind == 2)
    if (const std::vector<int> *c = gcWay2.at(x, z)) {
      for (int id : *c) {
        const int u = id >> 16, i = id & 0xffff;
        test(GTAMS_UNITS[u].ways[i], gi.wOff[GTAMS_UNITS[u].slot] + i);
      }
      return best;
    }
  for (const GtamsUnit &u : GTAMS_UNITS)
    for (int i = 0; i < u.wayN; i++) {
      if (u.ways[i].kind != kind) continue;
      test(u.ways[i], gi.wOff[u.slot] + i);
    }
  return best;
}
// A fietsnietje box reaches ~1 m in any direction. True when a NARROW way (under 3.2 m — a
// steeg or alley) runs within reach of this point, so a rack here would block the alley mouth.
// Same cell grid as gtamsWayWidthAt, same order, same answers.
static bool gtamsNarrowNear(float x, float z) {
  auto narrow = [&](const GtamsWay &w) {
    for (int k = 0; k + 1 < w.n; k++) {
      float t = 0;
      vec2 nn{-((w.p[k + 1].y - w.p[k].y)), (w.p[k + 1].x - w.p[k].x)};
      float L = len(nn);
      if (L < 1e-3f) continue;
      nn = nn * (1.f / L) * w.offset;
      if (gtamsSegDist(x, z, w.p[k] + nn, w.p[k + 1] + nn, t) < w.width * .5f + 1.05f) return true;
    }
    return false;
  };
  if (const std::vector<int> *c = gcWay2.at(x, z)) {
    for (int id : *c) {
      const int u = id >> 16, i = id & 0xffff;
      const GtamsWay &w = GTAMS_UNITS[u].ways[i];
      if (w.kind != 2 || w.width >= 3.2f) continue;
      if (!gtamsBoxHit(gi.way[gi.wOff[GTAMS_UNITS[u].slot] + i], x, z)) continue;
      if (narrow(w)) return true;
    }
    return false;
  }
  for (const GtamsUnit &u : GTAMS_UNITS)
    for (int i = 0; i < u.wayN; i++) {
      const GtamsWay &w = u.ways[i];
      if (w.kind != 2 || w.width >= 3.2f) continue;
      if (!gtamsBoxHit(gi.way[gi.wOff[u.slot] + i], x, z)) continue;
      if (narrow(w)) return true;
    }
  return false;
}
static const float GTAMS_CANAL_BED = -3.2f;
static bool gtamsCarriage(int kind) { return kind == 0 || kind == 3 || kind == 4 || kind == 5; }
static bool gtamsInsideMass(float x, float z);
// The travel ways (kinds 0, 1, 3, 4, 5) whose box-index box reaches into each 16 m cell, in registry
// then way order, built once. A query walks its cell's list with the same box test, so it answers
// exactly what the whole-city scan answered (the profile had gtamsOnTravel at a quarter of the
// frame: every call box-tested every way of every unit). Outside the grid, or before the box index
// exists, callers fall back to the full scan. Entries pack (unit index << 16) | way index.
static const std::vector<int> *gtamsTravelCell(float x, float z) {
  static std::vector<std::vector<int>> cell;
  static const float C = 16.f, X0 = MAP_X0 - 80, Z0 = MAP_Z0 - 80;
  static const int NX = (int)((MAP_X1 - MAP_X0 + 160) / C) + 1, NZ = (int)((MAP_Z1 - MAP_Z0 + 160) / C) + 1;
  if (!giReady) return nullptr;
  if (cell.empty()) {
    cell.assign(NX * NZ, {});
    for (int u = 0; u < GTAMS_UNIT_N; u++) {
      const GtamsUnit &U = GTAMS_UNITS[u];
      for (int i = 0; i < U.wayN; i++) {
        const int kd = U.ways[i].kind;
        if (kd != 0 && kd != 1 && kd != 3 && kd != 4 && kd != 5) continue;
        const GtamsBBox &b = gi.way[gi.wOff[U.slot] + i];
        const int i0 = std::max(0, (int)floorf((b.x0 - X0) / C)), i1 = std::min(NX - 1, (int)floorf((b.x1 - X0) / C));
        const int j0 = std::max(0, (int)floorf((b.z0 - Z0) / C)), j1 = std::min(NZ - 1, (int)floorf((b.z1 - Z0) / C));
        for (int jj = j0; jj <= j1; jj++)
          for (int ii = i0; ii <= i1; ii++) cell[jj * NX + ii].push_back(u << 16 | i);
      }
    }
  }
  const int ci = (int)floorf((x - X0) / C), cj = (int)floorf((z - Z0) / C);
  if (ci < 0 || cj < 0 || ci >= NX || cj >= NZ) return nullptr;
  return &cell[cj * NX + ci];
}
// What the streets are paved with. Red is for cycle paths only (user, 2026-12-31: red pavements read as bike lanes):
// pavements are grey slabs, brick streets brown.
static const unsigned GTAMS_KLINKER = 0x64544a;
#define GTAMS_PAVEMENT S(0x857f75, M_STONE, .88f)
// On a cycle path, half a step in from its edge.
static bool gtamsOnBikePath(float x, float z) {
  const std::vector<int> *c = gtamsTravelCell(x, z);
  if (!c) return false;
  for (int e : *c) {
    const GtamsUnit &u = GTAMS_UNITS[e >> 16];
    const int i = e & 0xffff;
    const GtamsWay &w = u.ways[i];
    if (w.kind != 1 || !gtamsBoxHit(gi.way[gi.wOff[u.slot] + i], x, z)) continue;
    for (int k = 0; k + 1 < w.n; k++) {
      const vec2 a = w.p[k], d = w.p[k + 1] - a;
      const float L = len(d);
      float t = 0;
      if (L < 1e-3f) continue;
      const vec2 o = vec2{-d.y / L, d.x / L} * w.offset;
      if (gtamsSegDist(x, z, a + o, a + d + o, t) < w.width * .5f - .15f) return true;
    }
  }
  return false;
}
// Carriageways and bike paths stay clear. Fixed furniture is pushed onto the side.
static bool gtamsOnTravel(float x, float z, float margin) {
  auto hit = [&](const GtamsWay *ways, int n, int off) {
    for (int i = 0; i < n; i++) {
      const GtamsWay &w = ways[i];
      if (w.kind != 0 && w.kind != 1 && w.kind != 3 && w.kind != 4 && w.kind != 5) continue;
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
  if (const std::vector<int> *c = gtamsTravelCell(x, z)) {
    for (int e : *c) {
      const GtamsUnit &u = GTAMS_UNITS[e >> 16];
      const int i = e & 0xffff;
      if (hit(u.ways + i, 1, gi.wOff[u.slot] + i)) return true;
    }
    return false;
  }
  for (const GtamsUnit &u : GTAMS_UNITS)
    if (hit(u.ways, u.wayN, gi.wOff[u.slot])) return true;
  return false;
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
      if (w.kind != 0 && w.kind != 1 && w.kind != 3 && w.kind != 4 && w.kind != 5) continue;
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
  if (const std::vector<int> *c = gtamsTravelCell(*x, *z)) {
    for (int e : *c) {
      const GtamsUnit &u = GTAMS_UNITS[e >> 16];
      const int i = e & 0xffff;
      scan(u.ways + i, 1, gi.wOff[u.slot] + i);
    }
  } else
    for (const GtamsUnit &u : GTAMS_UNITS) scan(u.ways, u.wayN, gi.wOff[u.slot]);
  if (!found) return false;
  *x = bx;
  *z = bz;
  return true;
}
// Inside a carriageway's paved width (less `inset`)? Pavement and bike ribbons lie outside their own
// street's carriageway by construction, so a ribbon point this returns true for lies on ANOTHER
// street's road: a junction crossing that the ribbon must not paint over (gtamsRibbonSeg).
template <bool CYCLE>  // the carriageways, or the cycle paths
static bool gtamsInRibbons(float x, float z, float inset) {
  // A grid of 8 m cells holding the carriageway segments that reach into each, built once.
  struct Seg {
    vec2 a, b;
    float r;
  };
  static std::vector<Seg> segs;
  static std::vector<std::vector<int>> cell;
  static const float C = 8.f, X0 = MAP_X0 - 60, Z0 = MAP_Z0 - 60;
  static const int NX = (int)((MAP_X1 - MAP_X0 + 120) / C) + 1, NZ = (int)((MAP_Z1 - MAP_Z0 + 120) / C) + 1;
  static bool built = false;
  if (!built) {
    built = true;
    cell.assign(NX * NZ, {});
    for (const GtamsUnit &u : GTAMS_UNITS)
      for (int i = 0; i < u.wayN; i++) {
        const GtamsWay &w = u.ways[i];
        if (CYCLE ? w.kind != 1 : !gtamsCarriage(w.kind) || fabsf(w.offset) > .01f) continue;
        for (int k = 0; k + 1 < w.n; k++) {
          const vec2 d = w.p[k + 1] - w.p[k];
          const vec2 off = CYCLE ? vec2{-d.y, d.x} * (w.offset / std::max(len(d), 1e-3f)) : vec2{0, 0};
          const Seg sg{w.p[k] + off, w.p[k + 1] + off, w.width * .5f};
          const int id = (int)segs.size();
          segs.push_back(sg);
          const int i0 = (int)floorf((std::min(sg.a.x, sg.b.x) - sg.r - X0) / C), i1 = (int)floorf((std::max(sg.a.x, sg.b.x) + sg.r - X0) / C);
          const int j0 = (int)floorf((std::min(sg.a.y, sg.b.y) - sg.r - Z0) / C), j1 = (int)floorf((std::max(sg.a.y, sg.b.y) + sg.r - Z0) / C);
          for (int jj = std::max(0, j0); jj <= std::min(NZ - 1, j1); jj++)
            for (int ii = std::max(0, i0); ii <= std::min(NX - 1, i1); ii++) cell[jj * NX + ii].push_back(id);
        }
      }
  }
  const int ci = (int)floorf((x - X0) / C), cj = (int)floorf((z - Z0) / C);
  if (ci < 0 || cj < 0 || ci >= NX || cj >= NZ) return false;
  for (int id : cell[cj * NX + ci]) {
    const Seg &sg = segs[id];
    const float r = sg.r - inset;
    float t = 0;
    if (r > 0 && gtamsSegDist(x, z, sg.a, sg.b, t) < r) return true;
  }
  return false;
}
static bool gtamsInCarriage(float x, float z, float inset = .3f) { return gtamsInRibbons<false>(x, z, inset); }
static bool gtamsInCyclePath(float x, float z, float inset = .03f) { return gtamsInRibbons<true>(x, z, inset); }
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
  if (const std::vector<int> *c = gcStreet.at(x, z))
    for (int e : *c) scan(GTAMS_UNITS[e >> 16].ways + (e & 0xffff), 1, gi.wOff[GTAMS_UNITS[e >> 16].slot] + (e & 0xffff));
  else
    for (const GtamsUnit &u : GTAMS_UNITS) scan(u.ways, u.wayN, gi.wOff[u.slot]);
  return best;
}
static bool gtamsInBloom(float x, float z);
static bool gtamsInCuyp(float x, float z);
static bool gtamsInsideMass(float x, float z) {
  if (gtamsInBloom(x, z) || gtamsInCuyp(x, z)) return true;
  auto scan = [&](const GtamsMass *ms, int n, int off) {
    for (int i = 0; i < n; i++)
      if (gtamsBoxHit(gi.massIn[off + i], x, z) && gtamsPointIn(x, z, ms[i].p, ms[i].n)) return true;
    return false;
  };
  if (const std::vector<int> *c = gcMass.at(x, z)) {
    for (int e : *c) {
      const GtamsUnit &u = GTAMS_UNITS[e >> 16];
      if (scan(u.masses + (e & 0xffff), 1, gi.mOff[u.slot] + (e & 0xffff))) return true;
    }
    return false;
  }
  for (const GtamsUnit &u : GTAMS_UNITS)
    if (scan(u.masses, u.massN, gi.mOff[u.slot])) return true;
  return false;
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
  if (const std::vector<int> *c = gcStreet.at(x, z))
    for (int e : *c) scan(GTAMS_UNITS[e >> 16].ways + (e & 0xffff), 1, gi.wOff[GTAMS_UNITS[e >> 16].slot] + (e & 0xffff));
  else
    for (const GtamsUnit &u : GTAMS_UNITS) scan(u.ways, u.wayN, gi.wOff[u.slot]);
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
  for (const GtamsUnit &u : GTAMS_UNITS) scan(u.ways, u.wayN);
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
  for (const GtamsUnit &u : GTAMS_UNITS)
    if (!scan(u.masses, u.massN, gi.mOff[u.slot])) return false;
  return true;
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
  for (const GtamsUnit &u : GTAMS_UNITS)
    for (int i = 0; i < u.massN; i++) consider(u.masses[i]);
  if (!found) return false;
  *ox = hit.x;
  *oz = hit.y;
  *yaw = atan2f(along.y, along.x);
  return true;
}
static const char *gtamsStreetName(float x, float z) {
  const char *best = "";
  float bestD = 14.f;
  auto scan = [&](const GtamsWay *ways, int n, int off) {
    for (int i = 0; i < n; i++) {
      const GtamsWay &w = ways[i];
      if (!gtamsCarriage(w.kind) || !w.name || !w.name[0]) continue;
      if (!gtamsBoxHit(gi.way[off + i], x, z)) continue;  // reach is 14 m, inside the box pad (18 m + width): same answers
      for (int k = 0; k + 1 < w.n; k++) {
        float t = 0, d = gtamsSegDist(x, z, w.p[k], w.p[k + 1], t);
        if (d < bestD) {
          bestD = d;
          best = w.name;
        }
      }
    }
  };
  for (const GtamsUnit &u : GTAMS_UNITS) scan(u.ways, u.wayN, gi.wOff[u.slot]);
  return best;
}

// Coffeeshops drawn at their exact place with their own front (coffee_corners.inc). a..b: the wall, from its left end seen
// from the street; the front starts s metres along it and is w wide; out: how far it stands off the wall line; h: height of
// the house drawn with it on a wall too short for the house fronts (0: none); brick: the building's real brick colour.
struct GtamsCorner {
  const char *shop;
  vec2 a, b;
  float s, w, out, h;
  unsigned brick;
  int kind;
};
static const GtamsCorner GTAMS_CORNERS[] = {
    {"risky-business", {-3062.741f, -920.505f}, {-3071.519f, -911.175f}, 1.05f, 3.5f, .08f, 0, 0x7e3f30, 0},
    {"sensemillia", {-1978.893f, -267.986f}, {-1980.278f, -264.596f}, 0, 3.66f, .1f, 16.8f, 0x7a3428, 1},
    {"sensemillia", {-1980.278f, -264.596f}, {-1975.688f, -260.721f}, 0, 6.0f, .24f, 16.8f, 0x7a3428, 2},
    {"sensemillia", {-1975.688f, -260.721f}, {-1969.882f, -258.639f}, 0, 6.17f, .1f, 16.8f, 0x7a3428, 3},  // 3: the house only
};
static bool gtamsCornerShop(const char *id) {
  for (const GtamsCorner &q : GTAMS_CORNERS)
    if (!strcmp(q.shop, id)) return true;
  return false;
}

// ---- The city's own outline: the one source for the map's ground, its default zoom and the soft wall ----
// It reads whatever GTAMS_UNITS and the greens hold, so a new strip, ours or contributed, shows up on the
// maps by itself; nothing about the maps is ever typed in for a strip. Gate: tools/harness/edge.cpp.
static constexpr float LAND_Z1 = MAP_Z1 > GREENS_Z1 ? MAP_Z1 : GREENS_Z1;  // tiles and ground reach this far south
// A broken or far-off point in a baked file must not stretch or blank the map for everybody: it is left out here, and the gate reports it.
static bool gtamsSanePoint(vec2 p) {
  return p.x > MAP_X0 - 1500 && p.x < MAP_X1 + 1500 && p.y > MAP_Z0 - 1500 && p.y < LAND_Z1 + 1500;  // false for NaN as well
}
template <class F> static void gtamsCityLines(F line) {  // line(a, b) for every edge of every building, street, water and lawn
  auto run = [&](const vec2 *p, int n, bool ring) {
    for (int k = 0; p && k + (ring ? 0 : 1) < n; k++) {
      const vec2 a = p[k], b = p[(k + 1) % n];
      if (gtamsSanePoint(a) && gtamsSanePoint(b)) line(a, b);
    }
  };
  for (const GtamsUnit &u : GTAMS_UNITS) {
    for (int i = 0; i < u.massN; i++) run(u.masses[i].p, u.masses[i].n, true);
    for (int i = 0; i < u.wayN; i++) run(u.ways[i].p, u.ways[i].n, false);
    for (int i = 0; i < u.waterN; i++) run(u.waters[i].p, u.waters[i].n, true);
  }
  for (int i = 0; i < GREENS_N; i++) run(GREENS[i].p, GREENS[i].n, true);
}
// Extent of everything built, computed once. The city map fits and clamps to this, not to MAP_* (the playable bounds).
struct GtamsExtent {
  float x0, x1, z0, z1;
};
static const GtamsExtent &gtamsBuiltExtent() {
  static const GtamsExtent e = [] {
    GtamsExtent r{MAP_X0, MAP_X1, MAP_Z0, MAP_Z1};
    gtamsCityLines([&](vec2 a, vec2 b) {
      r.x0 = fminf(r.x0, fminf(a.x, b.x)), r.x1 = fmaxf(r.x1, fmaxf(a.x, b.x));
      r.z0 = fminf(r.z0, fminf(a.y, b.y)), r.z1 = fmaxf(r.z1, fmaxf(a.y, b.y));
    });
    return r;
  }();
  return e;
}
// Where the big map may draw the city on a W x H canvas: the legend is at the right, the title above, the keys below.
struct GtamsMapFrame {
  float x, y, w, h;
  float fit(const GtamsExtent &e) const { return std::min(h / (e.z1 - e.z0 + 60), w / (e.x1 - e.x0 + 60)); }  // pixels a metre
  vec2 look(const GtamsExtent &e, float k, float W, float H) const {  // the map point for the middle of the canvas, so that e is centred in the frame
    return {(e.x0 + e.x1) * .5f + (W * .5f - x - w * .5f) / k, (e.z0 + e.z1) * .5f + (H * .5f - y - h * .5f) / k};
  }
};
static GtamsMapFrame gtamsMapFrame(float W, float H) { return {16, 108, W - 32 - (W > H * 1.2f ? 216.f : 0.f), H - 178}; }
// The whole future map (GTAMS_ZONES, zones_data.inc) around the built city: the big map can zoom
// out to it, with the zones that are not built yet under fog.
static const GtamsExtent &gtamsZonesExtent() {
  static const GtamsExtent e = [] {
    GtamsExtent r = gtamsBuiltExtent();
    for (int i = 0; i < GTAMS_ZONES_N; i++) {
      const GtamsZone &z = GTAMS_ZONES[i];
      r.x0 = fminf(r.x0, z.x0), r.x1 = fmaxf(r.x1, z.x1), r.z0 = fminf(r.z0, z.z0), r.z1 = fmaxf(r.z1, z.z1);
    }
    return r;
  }();
  return e;
}
// ---- Big parks (the Vondelpark, the Westerpark, the Oosterpark...) ----
// A grass green over 20 000 m2 counts as a park: it is dressed tile by tile with trees, benches
// and kiosks (greens_kit.inc) and is busy with walkers and cyclists by day (bustle).
static float gtamsRingArea(const vec2 *p, int n) {
  float a = 0;
  for (int i = 0; i < n; i++) a += p[i].x * p[(i + 1) % n].y - p[(i + 1) % n].x * p[i].y;
  return fabsf(a) * .5f;
}
struct GtamsPark {
  int i;
  float x0, x1, z0, z1;
};
static const std::vector<GtamsPark> &gtamsBigParks() {
  static std::vector<GtamsPark> v;
  static bool built = false;
  if (!built) {
    built = true;
    for (int i = 0; i < GREENS_N; i++) {
      const GtamsMass &g = GREENS[i];
      if (g.stage != 0 || gtamsRingArea(g.p, g.n) <= 20000.f) continue;
      GtamsPark k{i, 1e9f, -1e9f, 1e9f, -1e9f};
      for (int e = 0; e < g.n; e++) k.x0 = fminf(k.x0, g.p[e].x), k.x1 = fmaxf(k.x1, g.p[e].x), k.z0 = fminf(k.z0, g.p[e].y), k.z1 = fmaxf(k.z1, g.p[e].y);
      v.push_back(k);
    }
  }
  return v;
}
static bool gtamsInPark(float x, float z) {
  for (const GtamsPark &k : gtamsBigParks())
    if (x >= k.x0 && x <= k.x1 && z >= k.z0 && z <= k.z1 && gtamsPointIn(x, z, GREENS[k.i].p, GREENS[k.i].n)) return true;
  return false;
}
// ---- Nieuw-West (user, 2027-01-01): the quiet residential west — Bos en Lommer and De Baarsjes,
// Geuzenveld, Slotermeer, Slotervaart and Osdorp. Traffic and walkers are toned down there, above
// all on the small residential streets; the main streets keep their flow and nothing east changes.
static bool gtamsInNieuwWest(float x, float z) {
  static const char *NW[] = {"Z-BL", "Z-GV", "Z-SV", "Z-OD"};
  for (int i = 0; i < GTAMS_ZONES_N; i++) {
    const GtamsZone &zn = GTAMS_ZONES[i];
    bool nw = false;
    for (const char *id : NW)
      if (!strcmp(zn.id, id)) nw = true;
    if (nw && x >= zn.x0 && x <= zn.x1 && z >= zn.z0 && z <= zn.z1) return true;
  }
  return false;
}
// ---- Where a bridge deck carries a railing ----
// e: a point on the deck's railing line, out: the way off the deck. Only where stepping over it means
// open water within 1.8 m (OSM often cuts the water back from a bridge), and never on or across
// another deck: a lane deck lying on a street bridge fenced its middle (Sint Antoniesluis).
static bool gtamsBridgeRail(const GtamsBridge &self, vec2 e, vec2 out) {
  auto deck = [&](vec2 p, bool twins) {
    for (const GtamsUnit &u : GTAMS_UNITS)
      for (int i = 0; i < u.bridgeN; i++) {
        const GtamsBridge &b = u.bridges[i];
        if (&b == &self || !b.p || !gtamsBoxHit(gi.bridge[gi.brOff[u.slot] + i], p.x, p.y)) continue;
        for (int k = 0; k + 1 < b.n; k++) {
          float t = 0;
          const float d = gtamsSegDist(p.x, p.y, b.p[k], b.p[k + 1], t);
          if (d < b.width * .5f - .02f) return true;
          if (twins && &b < &self && t > 0 && t < 1 && fabsf(d - b.width * .5f - .08f) < .3f) return true;  // the same bridge baked twice: one railing
        }
      }
    return false;
  };
  if (deck(e, true)) return false;
  for (float k : {.05f, .6f, 1.2f, 1.8f}) {
    const vec2 p = e + out * k;
    if (k > .1f && deck(p, false)) return false;
    if (gtamsInWaterPoly(p.x, p.y)) return true;
  }
  return false;
}
// The square and bridges between Centraal and the head of the Damrak: always a stream of people and bikes.
static bool gtamsStationMouth(float x, float z) { return x > -230 && x < -20 && z > -605 && z < -425; }
// The post-war garden city west of the ring railway: its own house fronts and roofs (west.inc), hardly any shops.
static bool gtamsGardenCity(float x, float z) { return x < -3942.f && z < 1200.f; }
// The Plein '40-'45 shopping square (user 2027-01-02): a busy market square and shopping centre in the
// post-war west. Its ring of blocks wears shopfronts on every wall that looks onto the open square,
// whether or not a carriageway or a trade board stands there; the crowd there is a market's crowd.
static bool gtamsPlein4045Ring(float x, float z) { return x > -5480.f && x < -5200.f && z > -910.f && z < -600.f; }
// The Winkelcentrum Plein '40-'45 masses (user 2027-01-02): the indoor centre's block and its
// anchor row at Plein '40-'45 12-13. Picked by position and height, not by index: four masses of
// 12-16 m in the box south of the square. They wear a retail outside (west.inc gtamsPleinMall),
// never the garden-city fronts.
static bool gtamsPleinMallMass(float x, float z) { return x > -5370.f && x < -5260.f && z > -930.f && z < -760.f; }
// Whether a wall at `out` (2.2 m off the wall's mid) looks onto the square's open ground: nothing
// solid between it and the square's heart. A back wall to another block is not a shop front.
static bool gtamsFacesPlein4045(vec2 mid, vec2 out) {
  if (!gtamsPlein4045Ring(mid.x, mid.y)) return false;
  const vec2 c{-5345.f, -760.f}, d = c - out;
  const float L = len(d);
  if (L < 8.f) return true;
  const vec2 u = d * (1.f / L);
  for (float r = 4.f; r < L - 5.f; r += 5.f)
    if (gtamsInsideMass(out.x + u.x * r, out.y + u.y * r)) return false;
  return true;
}
// The Bloemenmarkt: a closed row of glasshouses on pontoons in the Singel, from the Koningsplein to the Muntplein. One bay is one
// gable: a its west end on the edge of the quay, t the way east, L its width, D how far it comes onto the quay. The row counts as
// built (gtamsInsideMass), so trees, lamps, bikes and stands keep clear of it. Drawn in bloemenmarkt.inc.
struct GtamsBloomBay {
  vec2 a, t;
  float L, D;
  int shop, k;  // k: 0 the west gable of its shop, 1 the east one
  vec2 n() const { return {-t.y, t.x}; }  // from the water to the street
  vec2 at(float x, float z) const { return a + t * x + n() * z; }
};
static const float GTAMS_BLOOM_BACK = 5.f, GTAMS_BLOOM_SHOW = 1.1f;  // out over the water; the flowers in front
static const std::vector<GtamsBloomBay> &gtamsBloomBays() {
  static const std::vector<GtamsBloomBay> out = [] {
    std::vector<GtamsBloomBay> v;
    static const vec2 W[] = {{-735.7f, 623.52f}, {-705.5f, 642.39f}, {-666.82f, 653.3f}, {-614.27f, 664.82f}, {-589.28f, 668.99f}, {-543.6f, 671.95f}, {-491.01f, 672.13f}};
    const int N = (int)(sizeof W / sizeof W[0]);
    // the edge of the quay, s metres along the walk; r its distance from the walk's middle
    auto edge = [&](float s, vec2 &e, vec2 &c) {
      for (int i = 0; i + 1 < N; i++) {
        const vec2 d = W[i + 1] - W[i];
        const float L = len(d);
        if (s > L && i + 2 < N) {
          s -= L;
          continue;
        }
        if (s > L) return false;
        const vec2 t = d * (1.f / L), n{t.y, -t.x};
        c = W[i] + t * s;
        for (float r = 5; r < 11; r += .1f)
          if (gtamsInWaterPoly(c.x + n.x * r, c.y + n.y * r)) {
            e = c + n * r;
            return !gtamsOnBridge(e.x, e.y);
          }
        return false;
      }
      return false;
    };
    const float bay = 7.2f;  // two gables to a shop: fifteen or so, as many as there are
    int shop = 0;
    for (float s = 10; s < 238;) {
      vec2 p[3], c[3];
      bool ok = true;
      for (int k = 0; k < 3; k++) ok = ok && edge(s + bay * k, p[k], c[k]);
      if (!ok) {
        s += 1;
        continue;
      }
      for (int k = 0; k < 2; k++) {
        const vec2 d = p[k + 1] - p[k];
        GtamsBloomBay b{p[k], d * (1.f / len(d)), len(d), 0, shop, k};
        b.D = clampf(std::min(dot(c[k] - p[k], b.n()), dot(c[k + 1] - p[k], b.n())) - 4.5f, 2.2f, 4.8f);
        v.push_back(b);
      }
      if (v.size() > 1) v[v.size() - 2].D = v.back().D = std::min(v[v.size() - 2].D, v.back().D);
      s += bay * 2 + (++shop % 5 ? 0.f : 2.2f);  // now and then a view of the water
    }
    return v;
  }();
  return out;
}
// The Albert Cuyp market: a row of stalls on both sides of the street, 20 m from wall to wall: the carriage and its pavements
// stay free, and behind the stalls there is room to walk along the shops. The cross streets stay open.
struct GtamsStall {
  vec2 c;
  float yaw;  // local z looks at the street
  int kind;
};
static bool gtamsNearCuyp(float x, float z, float grow = 0) { return x > -612 - grow && x < 70 + grow && fabsf(z - 1824 + (x + 270) * .37f) < 34 + grow; }
static const std::vector<GtamsStall> &gtamsCuypStalls() {
  static const std::vector<GtamsStall> out = [] {
    std::vector<GtamsStall> v;
    for (const GtamsUnit &u : GTAMS_UNITS)
      for (int i = 0; i < u.wayN; i++) {
        const GtamsWay &w = u.ways[i];
        if (!gtamsCuypWay(w)) continue;
        float next = 3;
        for (int k = 0; k + 1 < w.n; k++) {
          const vec2 d = w.p[k + 1] - w.p[k];
          const float L = len(d);
          if (L < .01f) continue;
          const vec2 t = d * (1.f / L), n{-t.y, t.x};
          for (; next < L; next += 4.7f) {
            const vec2 m = w.p[k] + t * next;
            if (!gtamsNearCuyp(m.x, m.y)) continue;
            for (float s : {-1.f, 1.f}) {
              const vec2 c = m + n * (s * 6.4f);
              bool ok = true;
              for (float a : {-2.1f, 0.f, 2.1f}) ok = ok && !gtamsInCarriage(c.x + t.x * a, c.y + t.y * a, -3.f);
              if (ok) v.push_back({c, atan2f(t.y, t.x) + (s > 0 ? PI : 0), (int)v.size() * 5 + (int)v.size() / 7});
            }
          }
          next -= L;
        }
      }
    return v;
  }();
  return out;
}
static bool gtamsInCuyp(float x, float z) {
  if (!gtamsNearCuyp(x, z)) return false;
  for (const GtamsStall &b : gtamsCuypStalls()) {
    const vec2 q = vec2{x, z} - b.c, t{cosf(b.yaw), sinf(b.yaw)};
    if (fabsf(dot(q, t)) < 2.1f && fabsf(dot(q, vec2{-t.y, t.x})) < 1.2f) return true;
  }
  return false;
}
static bool gtamsNearBloom(float x, float z, float grow = 0) { return x > -745 - grow && x < -485 + grow && z > 612 - grow && z < 682 + grow; }
static bool gtamsInBloom(float x, float z) {
  if (!gtamsNearBloom(x, z)) return false;
  for (const GtamsBloomBay &b : gtamsBloomBays()) {
    const vec2 q = vec2{x, z} - b.a;
    const float u = dot(q, b.t), w = dot(q, b.n());
    if (u >= 0 && u <= b.L && w >= -GTAMS_BLOOM_BACK && w <= b.D + GTAMS_BLOOM_SHOW) return true;
  }
  return false;
}
