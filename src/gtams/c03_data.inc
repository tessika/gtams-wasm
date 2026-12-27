// C-03: Damrak north toward Centraal. Placeholder, not yet baked.
//
// The engine already reads C03_* across gtams.cpp, kit.inc, and chart.inc, so this file has to
// exist for the build to link. It emits an empty strip: no ways, no masses, no waters, no bridges.
// Run tools/bake_gtams_c03.py to replace it with the real OSM skeleton. Do not edit by hand.

static const float C03_X0 = -470.0f, C03_X1 = 60.0f;
static const float C03_Z0 = -800.0f, C03_Z1 = -230.0f;

static const int C03_WAYS_N = 0;
static const GtamsWay *const C03_WAYS = nullptr;

static const int C03_MASSES_N = 0;
static const GtamsMass *const C03_MASSES = nullptr;

static const int C03_WATERS_N = 0;
static const GtamsWater *const C03_WATERS = nullptr;

static const int C03_BRIDGES_N = 0;
static const GtamsBridge *const C03_BRIDGES = nullptr;