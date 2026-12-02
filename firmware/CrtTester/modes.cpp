// =============================================================================
//  Video mode table
// =============================================================================
//
//  FabGL constraints that shape these numbers:
//   * the total line length (in pixels) must be a multiple of 4 (32-bit DMA);
//   * horizontal front and back porch are each kept >= 8 pixels;
//   * vertical front and back porch are each kept >= 1 line.
//  docs/TIMINGS.md explains where each value comes from.
//
#include "modes.h"

using fabgl::VGATimings;
using fabgl::VGAScanStart;

const ModeDef MODES[MODE_COUNT] = {

  // ---- CGA 640x200 (also EGA 200-line) ---------------------------------------
  //  14.31818 MHz dot clock, 912 dots/line, 262 lines/frame
  //  H = 15,699.8 Hz   V = 59.923 Hz   HSYNC +, VSYNC +
  //  640 visible | 80 front | 80 sync | 112 back      (IBM CGA 80-column timing)
  //  200 visible | 24 front |  3 sync |  35 back
  {
    "CGA / EGA 200-line", "CGA200",
    { "CGA 640x200", 14318180,
      640, 80, 80, 112,
      200, 24, 3, 35,
      '+', '+', 1, 0, VGAScanStart::VisibleArea },
    &fabgl::FONT_8x8, false, ColorKind::CGA16, true
  },

  // ---- EGA 640x350 -------------------------------------------------------------
  //  16.257 MHz dot clock, 744 dots/line, 366 lines/frame
  //  H = 21,850.8 Hz   V = 59.702 Hz   HSYNC +, VSYNC -  (negative VSYNC tells a
  //  5154-type monitor to use its 350-line raster)
  //  640 visible | 16 front | 80 sync | 8 back
  //  350 visible |  3 front |  4 sync | 9 back
  {
    "EGA 350-line", "EGA350",
    { "EGA 640x350", 16257000,
      640, 16, 80, 8,
      350, 3, 4, 9,
      '+', '-', 1, 0, VGAScanStart::VisibleArea },
    &fabgl::FONT_8x14, true, ColorKind::EGA64, true
  },

  // ---- MDA 720x350 ---------------------------------------------------------------
  //  Real MDA: 16.257 MHz, 882 dots/line -> 18,432 Hz. 882 is not a multiple of 4,
  //  so this uses 884 dots at 16.2939 MHz, which gives the same 18,432 Hz line rate.
  //  H = 18,432.0 Hz   V = 49.816 Hz   HSYNC +, VSYNC -
  //  720 visible | 18 front | 135 sync | 11 back
  //  350 visible |  1 front |  16 sync |  3 back
  {
    "MDA 350-line mono", "MDA350",
    { "MDA 720x350", 16293863,
      720, 18, 135, 11,
      350, 1, 16, 3,
      '+', '-', 1, 0, VGAScanStart::VisibleArea },
    &fabgl::FONT_8x14, true, ColorKind::MONO, (bool) ENABLE_MDA_MODE
  },
};


const uint8_t EGA_DEFAULT_PALETTE[16] = {
  0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x14, 0x07,
  0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F,
};


double nominalHFreq(ModeId m)
{
  auto const & t = MODES[m].timings;
  return (double) t.frequency / htotal(t);
}


static constexpr int HPORCH_MIN = 8;
static constexpr int VPORCH_MIN = 1;


void adjustLimits(ModeId m, double * hMin, double * hMax, int * vlMin, int * vlMax,
                  int * hpMin, int * hpMax, int * vpMin, int * vpMax)
{
  auto const & t = MODES[m].timings;
  double hn = nominalHFreq(m);
  *hMin  = hn * (100 - ADJ_HFREQ_LIMIT_PCT) / 100.0;
  *hMax  = hn * (100 + ADJ_HFREQ_LIMIT_PCT) / 100.0;
  // extra lines are added to the vertical back porch
  *vlMin = tmax(-ADJ_VLINES_LIMIT, VPORCH_MIN - t.VBackPorch);
  *vlMax = ADJ_VLINES_LIMIT;
  // horizontal shift trades front porch against back porch
  *hpMin = HPORCH_MIN - t.HBackPorch;
  *hpMax = t.HFrontPorch - HPORCH_MIN;
  // vertical shift trades front porch against back porch (back porch includes vlines)
  *vpMin = VPORCH_MIN - t.VBackPorch;
  *vpMax = t.VFrontPorch - VPORCH_MIN;
}


void clampAdjust(ModeId m, Adjust & a)
{
  double hMin, hMax;
  int vlMin, vlMax, hpMin, hpMax, vpMin, vpMax;
  adjustLimits(m, &hMin, &hMax, &vlMin, &vlMax, &hpMin, &hpMax, &vpMin, &vpMax);
  if (a.hfreq != 0)
    a.hfreq = tclamp(a.hfreq, hMin, hMax);
  a.vlines = tclamp(a.vlines, vlMin, vlMax);
  a.hpos   = tclamp(a.hpos, hpMin, hpMax);
  // the vertical shift may not eat the back porch that vlines needs
  vpMin    = tmax(vpMin, VPORCH_MIN - (MODES[m].timings.VBackPorch + a.vlines));
  a.vpos   = tclamp(a.vpos, vpMin, vpMax);
}


VGATimings buildTimings(ModeId m, Adjust const & aIn)
{
  Adjust a = aIn;
  clampAdjust(m, a);

  VGATimings t = MODES[m].timings;

  t.HFrontPorch -= a.hpos;
  t.HBackPorch  += a.hpos;

  t.VBackPorch  += a.vlines;
  t.VFrontPorch -= a.vpos;
  t.VBackPorch  += a.vpos;

  if (a.hfreq != 0)
    t.frequency = (int) lround(a.hfreq * htotal(t));

  return t;
}


double actualPixelClock(int requestedHz)
{
  fabgl::APLLParams p = { 0, 0, 0, 0 };
  uint8_t a = 1, b = 0;
  double outFreq = 0, error = 0;
  fabgl::APLLCalcParams(requestedHz, &p, &a, &b, &outFreq, &error);
  return outFreq;
}


// ------------------------------------------------------------------- palette

Raw222 cgaSlot(int idx)
{
  // IRGB -> R1 G1 B1 on the primary lines, I on the green secondary (pin 6)
  Raw222 r;
  r.r = (idx & 4) ? 2 : 0;
  r.g = ((idx & 2) ? 2 : 0) | ((idx & 8) ? 1 : 0);
  r.b = (idx & 1) ? 2 : 0;
  return r;
}


Raw222 egaColor(uint8_t e)
{
  // EGA 6-bit colour: bit0 B, bit1 G, bit2 R, bit3 b, bit4 g, bit5 r
  Raw222 r;
  r.r = (((e >> 2) & 1) << 1) | ((e >> 5) & 1);
  r.g = (((e >> 1) & 1) << 1) | ((e >> 4) & 1);
  r.b = (((e >> 0) & 1) << 1) | ((e >> 3) & 1);
  return r;
}


Raw222 monoSlot(int idx)
{
  // video on pin 7 (blue secondary), intensity on pin 6 (green secondary)
  Raw222 r;
  r.r = 0;
  r.g = (idx & 8) ? 1 : 0;
  r.b = (idx & 7) ? 1 : 0;
  return r;
}
