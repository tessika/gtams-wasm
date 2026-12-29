// facade_tris: triangle counts of the facade library (src/gtams/facades.inc) per type and LOD, and
// a frame check of gtamsFacadePlots (right-handed, inside the wall span, widths in range).
// Build and run (from the repo root; the prelude is the same one run.sh writes):
//   H=$TMPDIR/gtams_facades; mkdir -p $H
//   L=$(grep -n '#include "gtams/query.inc"' src/gtams.cpp | cut -d: -f1)
//   { head -n $L src/gtams.cpp; echo "#endif"; } > $H/harness_prelude.inc
//   clang++ -std=c++17 -O2 -w -Isrc -I$H tools/harness/facade_tris.cpp -o $H/facade_tris \
//     -framework Cocoa -framework OpenGL -framework AudioToolbox -framework CoreText -framework CoreGraphics -framework CoreFoundation
//   $H/facade_tris
#include "harness_prelude.inc"
// Minimal Kit stand-in: the mesh builder and the frame, the library included verbatim.
struct Kit {
  Mesh mesh;
  MB mb() { return MB(&mesh); }
  MB facade(vec3 o, vec3 r, vec3 n) {
    MB m = mb();
    m.X.m[0] = r.x, m.X.m[1] = r.y, m.X.m[2] = r.z;
    m.X.m[4] = 0, m.X.m[5] = 1, m.X.m[6] = 0;
    m.X.m[8] = n.x, m.X.m[9] = n.y, m.X.m[10] = n.z;
    m.X.m[12] = o.x, m.X.m[13] = o.y, m.X.m[14] = o.z;
    return m;
  }
  static vec2 gtamsFrontRight(vec2 inward) { return {-inward.y, inward.x}; }
#include "gtams/facades.inc"
};
int main() {
  static const char *GN[] = {"spout", "step", "neck", "bell", "raised cornice", "cornice", "plain"};
  static const char *GR[] = {"stoop", "plain/shop", "warehouse"};
  Kit k;
  auto count = [&](const Kit::GtamsFacadeStyle &st, float w, float h, bool fine) {
    k.mesh.clear();
    MB m = k.mb();
    k.gtamsCanalHouse(m, w, h, st, 1234, fine);
    return (int)k.mesh.i.size() / 3;
  };
  printf("%-34s %6s %6s\n", "facade (w x wallH)", "near", "far");
  for (int g = 0; g < Kit::GG_N; g++)
    for (int gr = 0; gr < Kit::GGR_N; gr++) {
      Kit::GtamsFacadeStyle st;
      st.gable = g;
      st.ground = gr;
      st.bays = 3;
      st.shutter = gr == Kit::GGR_WAREHOUSE ? 0x8a1f1a : 0;
      char b[64];
      snprintf(b, sizeof b, "3-bay %s, %s (6.2 x 13)", GN[g], GR[gr]);
      printf("%-34s %6d %6d\n", b, count(st, 6.2f, 13, true), count(st, 6.2f, 13, false));
    }
  for (int kind = 1; kind < Kit::GFK_N; kind++) {
    Kit::GtamsFacadeStyle st;
    st.kind = kind;
    float w = kind == Kit::GFK_CORNER ? 4.6f : 9.f;
    if (kind == Kit::GFK_STUCCO19) st.wallMat = M_PLAIN, st.gable = Kit::GG_CORNICE, st.ground = Kit::GGR_PLAIN, st.floorH = 3.5f;
    if (kind == Kit::GFK_BRICK20) st.ground = Kit::GGR_PLAIN;
    if (kind == Kit::GFK_CORNER) st.gable = Kit::GG_SPOUT, st.ground = Kit::GGR_PLAIN, st.quoins = 2;
    static const char *KN[] = {"", "19th-c stucco block", "early-20th-c brick block", "narrow corner house"};
    char b[64];
    snprintf(b, sizeof b, "%s (%.1f x 15)", KN[kind], w);
    printf("%-34s %6d %6d\n", b, count(st, w, 15, true), count(st, w, 15, false));
  }
  // district picks: average over 200 seeds, 6.5 m x 13 m
  static const char *DN[] = {"mixed", "grachten", "wallen", "damrak", "jordaan", "nieuwmarkt", "begijnhof", "shopstreet"};
  for (int d = 0; d < Kit::GFD_N; d++) {
    long n = 0, f = 0;
    int mx = 0;
    for (unsigned s = 0; s < 200; s++) {
      Kit::GtamsFacadeStyle st = k.gtamsCanalStyle(s * 7919u + 3, d);
      int a = count(st, 6.5f, 13, true);
      n += a, mx = std::max(mx, a), f += count(st, 6.5f, 13, false);
    }
    printf("district %-11s avg near %4ld (max %4d) avg far %3ld\n", DN[d], n / 200, mx, f / 200);
  }
  // plots: every frame right-handed, widths in 4..9, plots tile the wall exactly
  int bad = 0, plots = 0;
  for (unsigned s = 0; s < 4000; s++) {
    Rng r(s);
    vec2 a{r.r(-500, 500), r.r(-500, 500)};
    float ang = r.r(0, TAU), L = r.r(2, 80);
    vec2 c = a + vec2{cosf(ang), sinf(ang)} * L, t = (c - a) * (1 / L), in{-t.y, t.x};
    if (r.chance(.5f)) in = in * -1.f;
    Kit::GtamsFacadePlot p[64];
    int n = k.gtamsFacadePlots(a, c, in, s, p, 64);
    float sum = 0;
    for (int i = 0; i < n; i++) {
      plots++;
      vec3 x = cross(p[i].r, vec3{0, 1, 0});
      bool mir = fabsf(x.x - p[i].n.x) > 1e-4f || fabsf(x.z - p[i].n.z) > 1e-4f;
      bool wid = n > 1 && (p[i].w < 4 - 1e-3f || p[i].w > 9 + 1e-3f);
      bool out = dot(p[i].n, vec3{-in.x, 0, -in.y}) < .999f;
      if (mir || wid || out) bad++;
      sum += p[i].w;
    }
    if (n && fabsf(sum - L) > 1e-2f) bad++;
  }
  printf("plots: %d frames checked, %d bad (mirrored, out of 4..9 m, wrong normal or not tiling the wall)\n", plots, bad);
  return bad ? 1 : 0;
}
