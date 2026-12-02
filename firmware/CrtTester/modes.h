// =============================================================================
//  Video mode table and palette definitions
// =============================================================================
#pragma once

#include "fabgl.h"
#include "config.h"

using fabgl::tmax;
using fabgl::tmin;
using fabgl::tclamp;

enum ModeId : uint8_t {
  MODE_CGA200 = 0,   // 640x200, 15.70 kHz, +H +V   (CGA, and EGA 200-line)
  MODE_EGA350,       // 640x350, 21.85 kHz, +H -V   (EGA high resolution)
  MODE_MDA350,       // 720x350, 18.43 kHz, +H -V   (MDA / Hercules text)
  MODE_COUNT
};

enum class ColorKind : uint8_t {
  CGA16,   // RGBI: R, G, B, I(on pin 6)
  EGA64,   // RrGgBb: six TTL lines, 64 colours, 16 at a time
  MONO,    // video (pin 7) + intensity (pin 6)
};

struct ModeDef {
  const char *          name;          // long name, e.g. "CGA / EGA 200-line"
  const char *          shortName;     // e.g. "CGA200"
  fabgl::VGATimings     timings;       // nominal timing (verified on a scope)
  const fabgl::FontInfo * font;        // font used for on-screen text
  bool                  needsConfirm;  // arm + OK + keep-confirm required
  ColorKind             colors;
  bool                  enabled;
};

extern const ModeDef MODES[MODE_COUNT];

// Fine adjustments applied on top of a mode's nominal timing.
struct Adjust {
  double hfreq   = 0;   // target horizontal frequency in Hz (0 = nominal)
  int    vlines  = 0;   // lines added to the frame (changes vertical rate)
  int    hpos    = 0;   // picture shift in pixels, + = right
  int    vpos    = 0;   // picture shift in lines,  + = down

  bool isNominal() const { return hfreq == 0 && vlines == 0 && hpos == 0 && vpos == 0; }
};

// Timing helpers ------------------------------------------------------------
inline int htotal(fabgl::VGATimings const & t) { return t.HVisibleArea + t.HFrontPorch + t.HSyncPulse + t.HBackPorch; }
inline int vtotal(fabgl::VGATimings const & t) { return t.VVisibleArea + t.VFrontPorch + t.VSyncPulse + t.VBackPorch; }
double nominalHFreq(ModeId m);

// Valid ranges for each adjustment (computed from the nominal porches).
void adjustLimits(ModeId m, double * hMin, double * hMax, int * vlMin, int * vlMax,
                  int * hpMin, int * hpMax, int * vpMin, int * vpMax);
void clampAdjust(ModeId m, Adjust & a);

// Builds the timing that will actually be programmed.
fabgl::VGATimings buildTimings(ModeId m, Adjust const & a);

// Pixel clock the ESP32 APLL really produces for a requested frequency.
double actualPixelClock(int requestedHz);

// Palette ---------------------------------------------------------------------
// Each of the 16 palette slots drives the six colour lines directly. A slot
// value is given as three 2-bit numbers: bit 1 = primary line (R/G/B),
// bit 0 = secondary line (r/g/b). In CGA mode the "g" line is the I pin.
struct Raw222 { uint8_t r, g, b; };

Raw222 cgaSlot(int idx);          // IRGB colour idx (CGA order, 0..15)
Raw222 egaColor(uint8_t e);       // EGA 6-bit colour (00rgbRGB)
Raw222 monoSlot(int idx);         // 0 = off, 1..7 video, 8 = intensity only, 9..15 video+intensity
extern const uint8_t EGA_DEFAULT_PALETTE[16];
