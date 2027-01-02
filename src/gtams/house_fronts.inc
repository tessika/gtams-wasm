// ---- House fronts on the centre's walls (user-approved 2026-12-30) ----
// Dresses the street- and canal-facing walls of the centre's masses with the facade library
// (facades.inc, ASSETS.md §10): a row of canal houses per wall, the style picked by district.
// Walls with a shopfront, branded front or coffeeshop get the houses with a plain ground floor
// behind the shop; a hotel gets one style along its whole front. Leaves alone: landmarks; the
// Nieuwmarkt base unit outside De Wallen (the reference area, by agreement) and the station unit; tall institutional
// blocks and sheds. The mass's own window overlay stays behind the fronts (they stand 0.06 m out).
// Drawn by the tile that owns the mass, like its shopfronts; near and far versions.

std::vector<vec2> gtamsShopMids;  // midpoints of the walls gtamsShops gave a front this tile

// Whether a wall looks onto the service roads of the Food Center.
static bool gtamsFoodCenter(vec2 p) {
  if (p.x > -2100 || p.x < -2580 || p.y > -380 || p.y < -800) return false;
  for (int i = 0; i < YARD_WAYS_N; i++)
    for (int k = 0; k + 1 < YARD_WAYS[i].n; k++) {
      float u = 0;
      if (gtamsSegDist(p.x, p.y, YARD_WAYS[i].p[k], YARD_WAYS[i].p[k + 1], u) < 14.f) return true;
    }
  return false;
}
// The district style for a wall facing the street point `out`.
int gtamsHouseDistrict(vec2 out) const {
  if (out.x < -2325.f && out.y < 1200.f) return GFD_BELT20;
  if (out.x < -700.f) return GFD_JORDAAN;
  for (float r : {6.f, 12.f, 18.f})
    for (int i = 0; i < 8; i++) {
      const float a = i * TAU / 8;
      if (gtamsInWaterPoly(out.x + cosf(a) * r, out.y + sinf(a) * r)) return GFD_GRACHTEN;  // a quay
    }
  if (gtamsCorridorDense(out.x, out.y)) return GFD_DAMRAK;
  if (gtamsStreetCorridor(out.x, out.y) >= 6.2f) return GFD_SHOPSTREET;
  return GFD_WALLEN;  // the narrow streets and stegen: older, plainer gables
}
// Whether people see this wall from a street: a carriageway within 16 m, or anywhere to walk (pavements, pedestrian
// streets, squares) within 20 m with no building between. The Damrak and the Dam are far wider than 16 m.
static bool gtamsFacesStreet(vec2 mid, vec2 inward) {
  const vec2 o = mid - inward * 2.2f;
  if (gtamsStreetDist(o.x, o.y) <= 16.f || gtamsWayWidthAt(o.x, o.y, 2) >= 3.2f) return true;
  for (float r = 2.2f; r <= 20.f; r += 3.f) {
    const vec2 p = mid - inward * r;
    if (gtamsInsideMass(p.x, p.y)) return false;
    if (gtamsOnTravel(p.x, p.y, .3f)) return true;
  }
  return false;
}
void gtamsHouseFronts(float x0, float x1, float z0, float z1, bool fine) {
  int houses = 0;
  const int cap = fine ? 60 : 160;  // ~400 triangles a house near: keep a dense tile within budget
  for (const GtamsUnit &u : GTAMS_UNITS) {
    if (!strcmp(u.tag, "C06")) continue;
    const bool base = !strcmp(u.tag, "GTAMS");  // the Nieuwmarkt unit: only its part of De Wallen
    for (int i = 0; i < u.massN && houses < cap; i++) {
      const GtamsMass &b = u.masses[i];
      if (!(b.cx >= x0 && b.cx < x1 && b.cz >= z0 && b.cz < z1)) continue;  // the owner tile dresses it
      if (b.h < 7.f || b.h > 34.f || gtamsLandmarkOf(b) >= 0 || (base && !gtamsRedLight(b.cx, b.cz))) continue;
      if (gtamsPleinMallMass(b.cx, b.cz)) continue;  // the shopping centre wears its retail outside (west.inc)
      const bool garden = gtamsGardenCity(b.cx, b.cz);  // the post-war west has its own fronts and roofs (west.inc)
      if (garden && b.h < 16.f) gtamsGardenRoof(b);
      const bool ccw = gtamsArea(b.p, b.n) >= 0;
      unsigned brick = 0;  // a corner coffeeshop's building wears its real brick
      for (const GtamsCorner &q : GTAMS_CORNERS)
        for (int e = 0; e < b.n; e++)
          if (len(b.p[e] - q.a) < .1f && len(b.p[(e + 1) % b.n] - q.a) > .1f)
            for (int f = 0; f < b.n; f++)
              if (len(b.p[f] - q.b) < .1f) brick = q.brick;
      for (int e = 0; e < b.n && houses < cap; e++) {
        vec2 a = b.p[e], c = b.p[(e + 1) % b.n], d = c - a;
        const float w = len(d);
        if (w < 4.f) continue;
        vec2 t = d * (1.f / w), inward{-t.y, t.x};
        if (!ccw) inward = inward * -1.f;
        const vec2 mid = (a + c) * .5f, out = mid - inward * 2.2f;
        if (gtamsInsideMass(out.x, out.y) || gtamsInWater(out.x, out.y)) continue;  // a party wall, or straight onto water
        if (gtamsFoodCenter(out)) continue;  // the wholesale halls: plain sheds
        const bool hotel = gtamsHotelOwnsWall(b, mid, inward);  // one building: every plot in one style
        if (!hotel && !garden && !gtamsFacesStreet(mid, inward)) continue;  // a back yard, not a street
        // A wall with a shopfront keeps it: the houses above, with a plain (shop-ready) ground
        // floor behind the shop joinery (ASSETS.md 10.2, GGR_PLAIN).
        bool shop = false;
        for (const vec2 &q : gtamsShopMids) shop |= len(q - mid) < 3.5f;
        const vec2 r = gtamsFrontRight(inward);
        shop = shop || gtamsRetailOwnsWall(mid.x, mid.y) || gtamsBrandSpanHits(mid - r * (w * .5f), r, inward, w);
        GtamsFacadePlot pl[24];
        const int n = gtamsFacadePlots(a, c, inward, b.seed * 31u + (unsigned)e, pl, 24);
        const int district = gtamsHouseDistrict(out);
        for (int k = 0; k < n && houses < cap; k++, houses++) {
          MB m = gtamsFacadeFrame(pl[k]);
          if (garden) {
            gtamsGardenFront(m, pl[k].w, b.h, gfHash((unsigned)(int)floorf(b.cx / 120), (unsigned)(int)floorf(b.cz / 120)), pl[k].seed, shop && !hotel, fine);
            continue;
          }
          GtamsFacadeStyle st = gtamsCanalStyle(hotel ? b.seed * 7u : pl[k].seed, district);
          if (district == GFD_BELT20) {  // built a street at a time: one brick, one storey height for some 90 m, doors that differ
            const unsigned door = st.door, ground = st.ground;
            st = gtamsCanalStyle(gfHash((unsigned)(int)floorf(b.cx / 90), (unsigned)(int)floorf(b.cz / 90)), district);
            st.door = door, st.ground = (uint8_t)ground;
          }
          if (hotel && st.kind == GFK_CANAL) st.gable = GG_CORNICE;
          if (shop || (hotel && st.ground == GGR_WAREHOUSE)) st.ground = GGR_PLAIN;
          if (brick) {
            st.wall = brick, st.wallMat = M_BRICK;
            if (st.kind == GFK_STUCCO19) st.kind = GFK_BRICK20;
            for (const GtamsCorner &q : GTAMS_CORNERS) {  // the shop's stretch of the wall: no front door behind it
              const vec2 g = (q.b - q.a) * (1.f / len(q.b - q.a)), s = q.a + g * (q.s + q.w * .5f);
              const float along = (s.x - pl[k].o.x) * pl[k].r.x + (s.y - pl[k].o.z) * pl[k].r.z;
              if (fabsf((s.x - pl[k].o.x) * pl[k].n.x + (s.y - pl[k].o.z) * pl[k].n.z) < .3f && along > -q.w * .5f && along < pl[k].w + q.w * .5f) st.ground = GGR_PLAIN;
            }
          }
          gtamsCanalHouse(m, pl[k].w, b.h, st, pl[k].seed, fine);
        }
      }
    }
  }
}
