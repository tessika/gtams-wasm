// ---- Landmark registry: which baked masses draw their own model (see landmarks.inc) ----
// Global scope, after query.inc: the shop passes and the harness ask gtamsLandmarkOf too.
#include <unordered_map>

enum GtamsLandmarkStyle { LM_PALACE, LM_CENTRAAL, LM_SHED, LM_RETIRED, LM_CHURCH, LM_THEATRE, LM_AMERICAN, LM_RIJKS, LM_BEURS, LM_BIJENKORF, LM_INDUSTRIA, LM_BEURSPLEIN5, LM_HIRSCH, LM_PARADISO, LM_NOORDER, LM_MAGNA, LM_TUSSAUDS, LM_ANNEXE, LM_RING, LM_MARKTHAL, LM_ADAM, LM_EYE, LM_KOLENKIT, LM_BOOMKERK, LM_JERUZALEM, LM_JOSEPH, LM_MOZAIEK, LM_GAK, LM_MERCATOR, LM_MOSKEE, LM_SIERAAD, LM_WESTEREIND, LM_CATHARINA, LM_ROE, LM_CONCERTGEBOUW, LM_WESTERKERK };  // retired: a superseded mass, drawn by nothing
struct GtamsLandmark {
  const char *name;
  const char *unit;  // the unit whose mass it claims (GTAMS_UNITS tag), nullptr: any
  float x, z;        // a point inside the footprint it claims
  float minArea;  // m², so a small building that happens to hold the point is never claimed
  int style;
};
static const GtamsLandmark *gtamsLandmarks(int &n) {
  static const GtamsLandmark L[] = {
      {"Paleis op de Dam", "C11", -612.f, -40.f, 3000.f, LM_PALACE},
      {"Nieuwe Kerk", "C11", -586.f, -126.f, 2500.f, LM_CHURCH},
      {"Beurs van Berlage", "GTAMS", -290.f, -255.f, 5000.f, LM_BEURS},
      {"De Bijenkorf", "C02", -416.f, -104.f, 3000.f, LM_BIJENKORF},
      {"Industria", "C02", -411.f, -37.f, 400.f, LM_INDUSTRIA},  // the tall corner block with the turret on the Dam
      {"Beursplein 5", "C01", -395.f, -224.f, 120.f, LM_BEURSPLEIN5},  // the stock exchange (1913) across the square
      {"Stadsschouwburg", "C30", -1253.3f, 931.9f, 2500.f, LM_THEATRE},
      {"American Hotel", "C30", -1306.3f, 995.f, 1200.f, LM_AMERICAN},
      {"Hirsch building", "C30", -1212.f, 1025.f, 1500.f, LM_HIRSCH},  // the Apple Store on the corner
      {"Paradiso", "C30", -1122.f, 1178.f, 500.f, LM_PARADISO},
      {"Concertgebouw", "C60", -1464.8f, 1847.9f, 3000.f, LM_CONCERTGEBOUW},
      {"Westerkerk", "C17", -1096.f, -205.f, 1500.f, LM_WESTERKERK},  // the OSM way 99205257, baked as C17_MASS_2
      {"Rijksmuseum west", "C31", -1043.f, 1415.f, 3000.f, LM_RIJKS},  // the building is two halves either side of its passage
      {"Rijksmuseum east", "C31", -1000.f, 1415.f, 3000.f, LM_RIJKS},
      {"Rijksmuseum passage west", "C31", -1033.f, 1414.7f, 150.f, LM_RETIRED},  // its piers and glass: drawn with the east half
      {"Rijksmuseum passage east", "C31", -1025.6f, 1420.4f, 150.f, LM_RETIRED},
      {"Noorderkerk", "C16", -946.6f, -769.f, 800.f, LM_NOORDER},
      {"Noorderkerk annexe", "C16", -926.f, -775.f, 20.f, LM_ANNEXE},
      {"Magna Plaza", "C11", -705.f, -10.f, 2000.f, LM_MAGNA},
      {"Madame Tussauds and P&C", "C09", -533.f, 18.f, 800.f, LM_TUSSAUDS},
      {"Amsterdam Centraal", "C06", 0.f, -630.f, 15000.f, LM_CENTRAAL},
      {"Centraal train shed", "C06", 61.f, -738.f, 15000.f, LM_SHED},
      // C-03 baked the station and its sheds as one 40 m stone monolith; C-06 re-baked them as the
      // building and the shed, but the monolith kept drawing around them. Retired here.
      {"C-03 station monolith", "C03", 0.f, -630.f, 40000.f, LM_RETIRED},
      // C-06's placeholder tower block (60 m) inside the station footprint: the towers are modelled.
      {"C-06 placeholder tower", "C06", -6.8f, -614.4f, 10.f, LM_RETIRED},
      // Food stands that OSM has as little buildings: the stand itself is drawn there (gtamsStandList).
      {"Stubbe Haring", "C04", -416.2f, -703.9f, 5.f, LM_RETIRED},
      {"Haringkar de Gigant", "C17", -1120.f, -162.2f, 5.f, LM_RETIRED},
      {"Haring & Zo", "C11", -674.4f, 5.9f, 5.f, LM_RETIRED},
      {"Bloemenmarkt west", "C12", -550.7f, 663.1f, 50.f, LM_RETIRED},  // bloemenmarkt.inc draws the whole row
      {"Bloemenmarkt east", "C12", -536.2f, 663.3f, 50.f, LM_RETIRED},
      {"Haringhandel Jonk", "C12", -651.5f, 432.4f, 5.f, LM_RETIRED},
      {"Centrale Markthal", "FILL", -2354.f, -670.f, 5000.f, LM_MARKTHAL},
      {"De Kolenkit", "C40", -3924.f, -555.5f, 300.f, LM_KOLENKIT},
      {"De Boomkerk", "C37", -3370.f, -1170.f, 900.f, LM_BOOMKERK},
      {"Jeruzalemkerk", "FILL", -3296.f, 142.5f, 300.f, LM_JERUZALEM},
      {"Sint-Josephkerk", "C45", -3743.f, -53.5f, 900.f, LM_JOSEPH},
      {"Podium Moza\xc3\xaf" "ek", "C35", -3132.4f, -817.7f, 600.f, LM_MOZAIEK},
      {"GAK building", "C40", -3799.6f, -410.f, 2000.f, LM_GAK},
      {"Mercatorplein north tower", "C48", -3342.f, 250.f, 60.f, LM_MERCATOR},
      {"Mercatorplein south tower", "C48", -3371.f, 428.f, 60.f, LM_MERCATOR},
      {"Westermoskee", "C46", -2705.f, 725.f, 600.f, LM_MOSKEE},
      {"Het Sieraad", "C47", -2735.f, 780.f, 800.f, LM_SIERAAD},
      {"Westereindflat", "C54", -4245.4f, -1260.f, 500.f, LM_WESTEREIND},
      {"Sint-Catharinakerk (Mor Sharbil)", "C55", -4950.f, -1163.f, 600.f, LM_CATHARINA},
      {"De 1200 Roe", "C56", -5803.f, -1278.3f, 40.f, LM_ROE},
      {"A'DAM Toren", "C41", 120.f, -1236.f, 1000.f, LM_ADAM},
      {"EYE Filmmuseum", "C41", 40.f, -1280.f, 3000.f, LM_EYE},
      {"EYE terrace", "C41", 73.6f, -1258.1f, 50.f, LM_RETIRED},  // drawn with EYE
      {"A10", "RING", 0, 0, 0, LM_RING},  // every slab of the unit (below)
  };
  n = (int)(sizeof L / sizeof L[0]);
  return L;
}
static float gtamsLmArea(const vec2 *p, int n) {
  float a = 0;
  for (int k = 0; k < n; k++) a += p[k].x * p[(k + 1) % n].y - p[(k + 1) % n].x * p[k].y;
  return fabsf(a) * .5f;
}
// The landmark this mass is (or -1); drawer: whether this copy draws it.
static int gtamsLandmarkOf(const GtamsMass &b, bool *drawer = nullptr) {
  static std::unordered_map<const GtamsMass *, int> claim;
  static bool built = false;
  if (!built) {
    built = true;
    int n;
    const GtamsLandmark *L = gtamsLandmarks(n);
    std::vector<bool> taken(n, false);
    int boat = 0, ring = 0;
    while (L[ring].style != LM_RING) ring++;
    while (L[boat].style != LM_RETIRED) boat++;
    for (const GtamsUnit &u : GTAMS_UNITS)
      for (int i = 0; i < u.massN; i++) {
        const GtamsMass &m = u.masses[i];
        if (!strcmp(u.tag, "RING") || !strcmp(u.tag, "DYKE")) {
          claim[&m] = ring * 2 + 1;
          continue;
        }
        // OSM's houseboats came through as 15 m blocks standing in the canal: houseboats.inc draws the real ones.
        if (m.h > 14.8f && m.h < 15.f && gtamsLmArea(m.p, m.n) < 420.f && gtamsInWaterPoly(m.cx, m.cz)) {
          claim[&m] = boat * 2 + 1;
          continue;
        }
        for (int l = 0; l < n; l++)
          if ((!L[l].unit || !strcmp(L[l].unit, u.tag)) && gtamsPointIn(L[l].x, L[l].z, m.p, m.n) && gtamsLmArea(m.p, m.n) >= L[l].minArea) {
            claim[&m] = l * 2 + (taken[l] ? 0 : 1);
            taken[l] = true;
            break;
          }
      }
  }
  auto it = claim.find(&b);
  if (it == claim.end()) return -1;
  if (drawer) *drawer = it->second & 1;
  return it->second >> 1;
}

// The footprint's oriented box: u the long axis, v the short one; hu, hv half extents.
struct GtamsLmBox {
  vec2 c, u, v;
  float hu, hv;
};
static GtamsLmBox gtamsLmBoxOf(const GtamsMass &b) {
  // The smallest rectangle around the footprint whose sides follow one of its own edges. (A
  // principal-axis fit drifted on near-square footprints with jogs: the palace roof and pediments
  // came out rotated against the walls.) u is the long side.
  GtamsLmBox best{};
  float bestA = 1e30f;
  for (int e = 0; e < b.n; e++) {
    vec2 d = b.p[(e + 1) % b.n] - b.p[e];
    const float L = len(d);
    if (L < 2.f) continue;
    const vec2 u = d * (1.f / L), v{-u.y, u.x};
    float u0 = 1e9f, u1 = -1e9f, v0 = 1e9f, v1 = -1e9f;
    for (int k = 0; k < b.n; k++) {
      u0 = std::min(u0, dot(b.p[k], u)), u1 = std::max(u1, dot(b.p[k], u));
      v0 = std::min(v0, dot(b.p[k], v)), v1 = std::max(v1, dot(b.p[k], v));
    }
    const float A = (u1 - u0) * (v1 - v0);
    if (A < bestA - 1e-3f) {
      bestA = A;
      best.c = u * ((u0 + u1) * .5f) + v * ((v0 + v1) * .5f);
      best.u = u, best.v = v, best.hu = (u1 - u0) * .5f, best.hv = (v1 - v0) * .5f;
    }
  }
  if (best.hu < best.hv) {  // u along the long side
    std::swap(best.hu, best.hv);
    const vec2 t = best.u;
    best.u = best.v;
    best.v = t * -1.f;
  }
  return best;
}

// The pavement before Paradiso, where the queue stands (paradiso.inc): how far p has to move away from the wall to be `reach` clear
// of it, 0 elsewhere. No containers there, and parked cars stand outside the rope.
static float gtamsClubFront(vec2 p, float reach) {
  const vec2 d{-.791f, -.612f}, q = p - vec2{-1107.4f, 1167.5f};
  const float x = dot(q, d), z = dot(q, vec2{.612f, -.791f});
  return x > -8 && x < 16 && z > -.5f && z < reach ? reach - z : 0;
}
