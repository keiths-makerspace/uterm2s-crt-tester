// =============================================================================
//  Video output: FabGL VGA16Controller driven at CGA / EGA / MDA timings
// =============================================================================
#pragma once

#include "fabgl.h"
#include "modes.h"

namespace video {

  void begin();

  // Programs mode + adjustment. Returns false if the frame buffer could not be
  // allocated (the caller then restarts the ESP32 into the requested mode).
  bool apply(ModeId mode, Adjust const & adj);

  ModeId currentMode();
  fabgl::VGATimings const & currentTimings();

  fabgl::Canvas & canvas();
  int width();
  int height();

  // Palette: restore the mode's default 16 slots, or override a single slot.
  void applyBasePalette();
  void setSlot(int slot, Raw222 v);

  // Requested (programmed) and real (APLL-quantised) frequencies.
  double requestedHFreq();
  double actualHFreq();
  double actualVFreq();
  double actualPixelClockHz();

  // Wait until all queued drawing primitives have been executed.
  void flush();

  // "fabgl::Color(n)" draws with palette slot n once the base palette is set.
  inline fabgl::Color slot(int n) { return (fabgl::Color) (n & 15); }

}
