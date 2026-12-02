// Host-side tests for modes.cpp - run with ./run.sh
#include "modes.h"
#include <assert.h>
#include <stdlib.h>
static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); ++fails; } } while (0)
int main() {
  for (int m = 0; m < MODE_COUNT; ++m) {
    auto const & t = MODES[m].timings;
    CHECK(htotal(t) % 4 == 0);
    CHECK(t.HFrontPorch >= 8 && t.HBackPorch >= 8 && t.VFrontPorch >= 1 && t.VBackPorch >= 1);
    double pc = actualPixelClock(t.frequency);
    printf("%-7s nominal H %.3f  APLL dot %.1f (%+.2f ppm) -> H %.3f V %.4f\n", MODES[m].shortName,
      nominalHFreq((ModeId)m), pc, (pc - t.frequency)/t.frequency*1e6, pc/htotal(t), pc/htotal(t)/vtotal(t));
    // random adjust fuzz: every built timing must satisfy FabGL constraints and keep totals
    srand(m + 1);
    for (int k = 0; k < 20000; ++k) {
      Adjust a;
      a.hfreq  = (rand() % 3 == 0) ? 0 : nominalHFreq((ModeId)m) * (0.8 + 0.4 * rand() / RAND_MAX);
      a.vlines = rand() % 80 - 40; a.hpos = rand() % 300 - 150; a.vpos = rand() % 120 - 60;
      auto b = buildTimings((ModeId)m, a);
      CHECK(htotal(b) == htotal(t));
      CHECK(b.HFrontPorch >= 8 && b.HBackPorch >= 8);
      CHECK(b.VFrontPorch >= 1 && b.VBackPorch >= 1);
      double h = (double)b.frequency / htotal(b);
      double hn = nominalHFreq((ModeId)m);
      CHECK(h >= hn * 0.95 - 0.01 && h <= hn * 1.05 + 0.01);
      CHECK(abs(vtotal(b) - vtotal(t)) <= ADJ_VLINES_LIMIT);
      if (fails > 5) return 1;
    }
    // APLL step size near nominal (resolution of the 1 Hz adjust)
    double p0 = actualPixelClock(t.frequency), step = 0;
    for (int d = 1; d < 2000; ++d) { double p = actualPixelClock(t.frequency + d); if (p != p0) { step = p - p0; break; } }
    printf("        APLL dot-clock step ~%.1f Hz = %.4f Hz of line rate\n", step, step / htotal(t));
  }
  // palette bit mapping
  for (int i = 0; i < 16; ++i) {
    Raw222 c = cgaSlot(i);
    CHECK(((c.r >> 1) & 1) == ((i >> 2) & 1));      // R1 = red
    CHECK(((c.g >> 1) & 1) == ((i >> 1) & 1));      // G1 = green
    CHECK(((c.b >> 1) & 1) == (i & 1));             // B1 = blue
    CHECK((c.g & 1) == ((i >> 3) & 1));             // G0 = intensity (pin 6)
    CHECK((c.r & 1) == 0 && (c.b & 1) == 0);        // r, b never driven in CGA
    Raw222 mo = monoSlot(i);
    CHECK(mo.r == 0 && (mo.g >> 1) == 0 && (mo.b >> 1) == 0);   // only pin 6/7 lines
  }
  for (int e = 0; e < 64; ++e) {
    Raw222 c = egaColor(e);
    int back = ((c.b >> 1) & 1) | (((c.g >> 1) & 1) << 1) | (((c.r >> 1) & 1) << 2) | ((c.b & 1) << 3) | ((c.g & 1) << 4) | ((c.r & 1) << 5);
    CHECK(back == e);
    // RGB888 round trip as done in video.cpp: v*85 >> 6 == v
    CHECK(((c.r * 85) >> 6) == c.r && ((c.g * 85) >> 6) == c.g && ((c.b * 85) >> 6) == c.b);
  }
  printf(fails ? "%d FAILURES\n" : "all checks passed\n", fails);
  return fails != 0;
}
