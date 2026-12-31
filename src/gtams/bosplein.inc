// Bos en Lommerplein, the inner quarter: the plint of shops that encloses the market square
// (ARCAM, Vera Yanovshtchinksy 2004: "Een plint van winkels omsluit het plein"), drawn on the
// faces that look into the square. The square is a plaza with no carriageway within shop reach,
// so retail anchors alone would hang their fronts on the outer faces; here the plinth is drawn
// at its real place, with the brands of the square's shop list (bosenlommerplein.com).
#ifndef GTAMS_BOSPLEIN_INC
#define GTAMS_BOSPLEIN_INC

void gtamsBosPleinShops(float x0, float x1, float z0, float z1, bool fine) {
  struct Row {
    vec2 a, b;      // along the inner wall, any order: n is flipped to face the square
    vec2 toSquare;  // from the wall into the square
    const char *brands[10];
    int nb;
  };
  static const Row rows[] = {
      // west wing, east face (the sound wall against the A10 carries offices and shops above)
      {{-3728.5f, -604.f}, {-3733.f, -668.f}, {1, 0}, {"Coffee Company", "Holland & Barrett", "Droppie",
                                                        "La Chica", "Manzaram Mode", "Petit Kaddour",
                                                        "Hair & Beauty Sen", "Natura Beauty Clinic"}, 8},
      // north wing, south face (housing above the shops)
      {{-3720.f, -675.f}, {-3662.f, -693.f}, {0.3f, 1}, {"HEMA", "FEBO", "Xenos", "Kruidvat",
                                                         "Basic-Fit", "TrainMore"}, 6},
      // east row, west face
      {{-3640.f, -700.f}, {-3652.f, -640.f}, {-1, 0}, {"Albert Heijn", "Vomar", "KFC",
                                                       "ADL Markt", "Mimoza Smashburgers", "De Valentino's"}, 6},
  };
  for (const Row &q : rows) {
    if (!(q.a.x >= x0 && q.a.x < x1 && q.a.y >= z0 && q.a.y < z1)) continue;
    vec2 r = q.b - q.a;
    const float L = len(r);
    r = r * (1.f / L);
    vec2 n{-r.y, r.x};
    if (n.x * q.toSquare.x + n.y * q.toSquare.y < 0) {
      n = n * -1.f;
      r = r * -1.f;
    }
    MB m = facade({q.a.x, 0, q.a.y}, {r.x, 0, r.y}, {n.x, 0, n.y});
    const float uw = 5.1f;
    for (int u = 0, i = 0; u + uw <= L + 1.f; u += uw, i++) {
      const int k = i < q.nb ? gtamsRetailFascia(q.brands[i]) : -1;
      const int fas = k >= 0 ? k : (gtamsTradeBoard(q.a + r * (u + uw * .5f), 4000 + i) >= 0
                                        ? gtamsTradeBoard(q.a + r * (u + uw * .5f), 4000 + i)
                                        : (int)((i * 7 + 3) % 16));
      shopLite(m, u + .12f, uw - .5f, 4.9f, fas, 0xb8a890, 7100 + i * 13);
    }
    (void)fine;  // the plinth is drawn at both distances, as the block fronts are
  }
}

#endif