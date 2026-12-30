// Buildings placed by hand where the bakers cannot help. One unit (GTAMS_UNITS "HAND"); masses only.
// Dirk, Tweede Hugo de Grootstraat 43: the shop floor across the whole front, filling the recesses between the flats above.
static const vec2 HAND_MASS_0[] = {
    {-2017.040f, -254.880f},
    {-2017.250f, -254.340f},
    {-2013.740f, -252.780f},
    {-2011.180f, -250.680f},
    {-2011.800f, -246.580f},
    {-2007.990f, -245.070f},
    {-2004.840f, -249.000f},
    {-2001.590f, -248.510f},
    {-1994.470f, -245.350f},
    {-1994.250f, -245.880f},
};
static const int HAND_MASS_0_N = 10;
static const int HAND_MASS_0_TRI[][3] = {{9, 7, 8}, {0, 7, 9}, {0, 6, 7}, {6, 4, 5}, {6, 3, 4}, {6, 2, 3}, {0, 2, 6}, {2, 0, 1}};
static const int HAND_MASS_0_TRI_N = 8;
static const GtamsMass HAND_MASSES[] = {
    {HAND_MASS_0, HAND_MASS_0_N, HAND_MASS_0_TRI, HAND_MASS_0_TRI_N, 4.60f, -2008.248f, -249.190f, 67},
};
static const int HAND_MASSES_N = 1;
