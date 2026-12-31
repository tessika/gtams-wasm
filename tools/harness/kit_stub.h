// Minimal Kit stand-in for the harness: the real storefront placement code from kit.inc is
// #included inside it verbatim; only drawing is stubbed. facade() checks every frame it is given:
// right-handed (r x up == n, else lettering mirrors) and facing open street (else the board sits
// inside a building). Hotel brands map to stub fascias >= gtamsFasciaHotel so the hotel path runs.
static int gRetailTally[6];
enum { US_HOTEL = 1 };

struct Fa { const char *name; };
struct HFront { char kind; int seed; vec3 o, r, n; float w; bool inward; bool mirrored = false; };
static std::vector<HFront> gFronts;
static int gMirrored = 0, gInward = 0;
struct Kit {
  struct Lot { unsigned wall, trim; int style; Mat mat; float G, F, H; int seed, floors, use; bool corner, main; };
  static float gtamsArea(const vec2 *p, int n) {
    float a = 0;
    for (int i = 0; i < n; i++) a += p[i].x * p[(i + 1) % n].y - p[(i + 1) % n].x * p[i].y;
    return a * .5f;
  }
  static constexpr int GTAMS_INN0 = 6;
  static inline int gtamsFasciaHotel = 100;
  int gtamsFasciaBase = -1;
  static unsigned gfHash(unsigned a, unsigned b) { unsigned h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u + (a << 6) + (a >> 2)); h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; return h; }  // facades.inc
  static inline int gtamsFasciaTrade = 200;  // trade boards are drawing only
  std::vector<vec2> gtamsShopMids;  // filled by gtamsShops (house_fronts.inc reads it)
  static const std::vector<Fa> &fascias() { static std::vector<Fa> f(40, Fa{""}); return f; }
  static int gtamsRetailFascia(const char *b) {
    static const char *H[] = {"HOTEL VICTORIA", "BARBIZON PALACE", "ART'OTEL", "HOTEL THE EXCHANGE", "KRASNAPOLSKY", "HOTEL TWENTY SEVEN", "HOTEL DE L'EUROPE", "THE GRAND", "AMRATH HOTEL", "DE ROODE LEEUW", "SWISSOTEL", "INK HOTEL", "RADISSON BLU", "W AMSTERDAM", "RENAISSANCE", "KIMPTON DE WITT", "IBIS STYLES", "INNTEL HOTELS", "TIVOLI DOELEN", "HOTEL DES ARTS", "MAX BROWN HOTEL", "IBIS", "AMERICAN HOTEL", "ROSEWOOD", "HOTEL 717", "DIKKER & THIJS", "AMBASSADE HOTEL", "WALDORF ASTORIA", "HOTEL SCHILLER", "HOTEL CARANSA", "HOTEL ATLANTA", "EDEN HOTEL", "HOTEL AMSTELZICHT", "BANKS MANSION", "SEVEN BRIDGES", "HERMITAGE HOTEL", "NH FLOWER MARKET", "COLLEGE HOTEL", "SIR ALBERT", "CONSCIOUS MUSEUM", "CONSCIOUS VONDEL", "THE TIRE STATION", "VONDEL PARK PLAZA", "AVANI MUSEUM", "PESTANA RIVERSIDE", "HOTEL ATLANTIS", "DE PIJP BOUTIQUE", "BICYCLE HOTEL", "EASYHOTEL", "ALFRED HOTEL", "HOTEL OKURA", "HILTON", "APOLLO HOTEL", "GARDEN HOTEL", "THE DELPHI", "HOTEL BEETHOVEN", "SAVOY HOTEL", "HOTEL FLIPPER"};  // keep in step with HOTEL_NAMES in fascias()
    for (int i = 0; i < (int)(sizeof H / sizeof H[0]); i++) if (!strcmp(b, H[i])) return 100 + i;
    return 0;
  }
  static inline int gtamsCoffeeOf[GTAMS_SHOPS_N] = {};  // every real coffeeshop has a board here
#include "coffee.inc"
  vec3 o, r, n;
  bool mir = false;
  MB facade(vec3 o_, vec3 r_, vec3 n_) {
    o = o_; r = r_; n = n_;
    vec3 c = cross(r, vec3{0, 1, 0});
    mir = fabsf(c.x - n.x) > 1e-3f || fabsf(c.z - n.z) > 1e-3f;
    gMirrored += mir;
    return MB(nullptr);
  }
  // the board's centre, 2 m toward the street, must be open ground
  bool in(float w) const { vec3 c = o + r * (w * .5f) + n * 2.f; bool b = gtamsInsideMass(c.x, c.z); if (b) fprintf(stderr, "inward front at (%.1f,%.1f) street-side (%.1f,%.1f)\n", o.x, o.z, c.x, c.z); return b; }
  void shopLite(MB &, int, float w, float, int, unsigned, int seed) { bool b = in(w); gInward += b; gFronts.push_back({seed >= 9100 && seed < 9100 + GTAMS_RETAIL_N ? 'R' : 'S', seed, o, r, n, w, b, mir}); }
  void hotelDoor(MB &, float, float w, const Lot &l, int) { bool b = in(w); gInward += b; gFronts.push_back({'H', l.seed, o, r, n, w, b, mir}); }
#include "shops.inc"
#include "retail_fronts.inc"
};
