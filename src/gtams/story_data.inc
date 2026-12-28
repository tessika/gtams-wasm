// GTAMS story tables. Included after `struct Def`. Add a chapter by appending a job
// and the stops it uses. Keep the padded rows so the engine job arrays stay the same length.
// One hardcoded tutorial: ROADIE RUN. After it the endless roadie loop takes over
// (story.inc) — GTAMS_JOB_N stays 1 so nothing else can slip between player and the city.
static const int GTAMS_JOB_N = 1;
static const vec3 GTAMS_PICKUP{-6.f, 1.f, 22.f};

struct GtamsStop {
  const char *shop;
  vec3 at;
};
// Delivery points sit on the street side of real Nieuwmarkt-area coffeeshops.
// Coordinates snapped to the accurate OSM positions in shops.inc (baked from the real addresses),
// then nudged a few metres out to the kerb: the exact door coordinates fall inside the baked
// building masses, and a beacon inside a mass resolves its ground to the rooftop and vanishes.
// OSM nodes: Rock-it 251171043, Green Place 4135965001, Solo 2725748640, Goa 2724826982.
static const GtamsStop GTAMS_RUN0[] = {
    {"ROCK-IT", {-38.1f, 1.f, -7.6f}},
    {"GREEN PLACE", {-67.6f, 1.f, 71.5f}},
    {"SOLO", {159.1f, 1.f, 94.3f}},
};
static const int GTAMS_RUN0_N = 3;
static const GtamsStop GTAMS_RUN1[] = {
    {"GOA", {-129.0f, 1.f, 161.9f}},
    {"ROCK-IT", {-38.1f, 1.f, -7.6f}},
    {"GREEN PLACE", {-67.6f, 1.f, 71.5f}},
};
static const int GTAMS_RUN1_N = 3;

// Job rows. Unused slots stay closed because open() stops at GTAMS_JOB_N.
#define GTAMS_JOB_ROWS                                                                 \
  {"ROADIE RUN", C_MINA, GTAMS_PICKUP, -PI / 2, {-1, -1, -1}, 350, true, nullptr},       \
  {"SECOND DROP", C_MINA, GTAMS_RUN1[0].at, PI, {0, -1, -1}, 550, true,                 \
   "Second run. Same packs, further shops. Keep moving and do not get stopped."},       \
  {"", C_MINA, {0, 1, 28}, 0, {1, -1, -1}, 0, true, nullptr},                           \
  {"", C_MINA, {0, 1, 28}, 0, {1, -1, -1}, 0, true, nullptr},                           \
  {"", C_MINA, {0, 1, 28}, 0, {1, -1, -1}, 0, true, nullptr},                           \
  {"", C_MINA, {0, 1, 28}, 0, {1, -1, -1}, 0, true, nullptr},                           \
  {"", C_MINA, {0, 1, 28}, 0, {1, -1, -1}, 0, true, nullptr},                           \
  {"", C_MINA, {0, 1, 28}, 0, {1, -1, -1}, 0, true, nullptr},                           \
  {"", C_MINA, {0, 1, 28}, 0, {1, -1, -1}, 0, true, nullptr},                           \
  {"", C_MINA, {0, 1, 28}, 0, {1, -1, -1}, 0, true, nullptr},                           \
  {"", C_MINA, {0, 1, 28}, 0, {1, -1, -1}, 0, true, nullptr},                           \
  {"", C_MINA, {0, 1, 28}, 0, {1, -1, -1}, 0, true, nullptr}
