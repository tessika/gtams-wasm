// C-07a hand-authored data: the Dam Square plaza outline and its rim lamp table.
// GTAMS_SQUARE in a01_data.inc is the Nieuwmarkt; Dam Square way 94756489 was deliberately
// left unbuilt by C-01..C-05 (see DEV-C02.md). The ring is the OSM way projected to local
// metres, simplified, and clipped at the playable west edge MAP_X0 = -560: the real palace
// frontage and the Bloemenmarkt boats on the Singel sit further west, later work units.
// Winding is counter-clockwise in x-east / z-south, matching GTAMS_SQUARE.
static const vec2 DAM_SQUARE[] = {
    {-556.0f, -109.0f}, {-549.3f, -111.9f}, {-544.3f, -110.3f}, {-551.3f, -95.1f}, {-535.7f, -87.9f},
    {-498.5f, -65.6f}, {-483.5f, -83.1f}, {-398.9f, -14.7f}, {-420.0f, 13.1f}, {-432.0f, 37.5f},
    {-490.3f, 17.6f}, {-519.3f, 10.0f}, {-556.0f, 7.7f},
};
static const int DAM_SQUARE_N = 13;

// Ear-clip triangulation of the ring above, generated with tools/bake_gtams_a01.py's earclip
// (the same routine that cuts GTAMS_SQUARE_TRI), so the plaza cap draws like the Nieuwmarkt's.
static const int DAM_SQUARE_TRI[][3] = {
    {0, 1, 2},
    {0, 2, 3},
    {12, 0, 3},
    {12, 3, 4},
    {12, 4, 5},
    {12, 5, 6},
    {12, 6, 7},
    {12, 7, 8},
    {8, 9, 10},
    {8, 10, 11},
    {8, 11, 12},
};
static const int DAM_SQUARE_TRI_N = 11;

// Rim lamp posts walked ~19 m along the ring and stepped 3 m inside, pre-checked inside the
// polygon when authored. The kit pass still gates every one through the dry-pavement and
// clearance tests, so a later street bake may silently drop any that ends up in a wall.
static const vec2 DAM_LAMPS[] = {
    {-551.5f, -107.7f}, {-547.7f, -108.2f}, {-550.5f, -104.0f}, {-544.8f, -88.8f}, {-527.9f, -79.8f},
    {-509.3f, -68.6f}, {-488.7f, -72.4f}, {-476.9f, -73.9f}, {-460.0f, -60.2f}, {-443.1f, -46.6f},
    {-426.2f, -32.9f}, {-409.2f, -19.2f}, {-411.8f, -2.6f}, {-428.7f, 24.0f}, {-440.7f, 31.3f},
    {-460.2f, 24.7f}, {-479.6f, 18.1f}, {-504.0f, 10.9f}, {-537.5f, 5.9f}, {-553.0f, -2.0f},
    {-553.0f, -21.5f}, {-553.0f, -40.9f}, {-553.0f, -60.4f}, {-553.0f, -79.8f}, {-553.0f, -99.3f},
};
static const int DAM_LAMPS_N = 25;