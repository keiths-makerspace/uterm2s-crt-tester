// =============================================================================
//  Video output
// =============================================================================
//
//  How colours work here
//  ---------------------
//  VGA16Controller shows 16 palette slots, each mapped to the six colour bits
//  (R1 R0 G1 G0 B1 B0) that FabGL normally feeds into a resistor DAC. With the
//  DAC removed those bits ARE the TTL colour lines, so each slot is programmed
//  with the exact line states we want (see modes.cpp, cgaSlot()/egaColor()).
//
//  Canvas drawing takes RGB888 colours and maps them to a slot through a lookup
//  table that FabGL builds from its *default* palette when setResolution() runs.
//  The 16 default colours (fabgl::Color 0..15) map exactly onto slots 0..15, so
//  drawing with fabgl::Color(n) always selects slot n, whatever we later load
//  into that slot. setPaletteItem() does not rebuild the table, which is what
//  makes this work.
//
#include "video.h"

namespace video {

static fabgl::VGA16Controller s_vga;
static fabgl::Canvas *        s_canvas = nullptr;
static ModeId                 s_mode   = MODE_CGA200;
static fabgl::VGATimings      s_timings;


void begin()
{
  s_vga.begin(PIN_RED_1, PIN_RED_0, PIN_GREEN_1, PIN_GREEN_0,
              PIN_BLUE_1, PIN_BLUE_0, PIN_HSYNC, PIN_VSYNC);
  s_canvas = new fabgl::Canvas(&s_vga);
}


static void writeSlot(int slot, Raw222 v)
{
  // RGB888 -> RGB222 inside FabGL is "value >> 6"; 0/85/170/255 -> 0/1/2/3
  s_vga.setPaletteItem(slot, fabgl::RGB888(v.r * 85, v.g * 85, v.b * 85));
}


void applyBasePalette()
{
  for (int i = 0; i < 16; ++i) {
    switch (MODES[s_mode].colors) {
      case ColorKind::CGA16: writeSlot(i, cgaSlot(i));                     break;
      case ColorKind::EGA64: writeSlot(i, egaColor(EGA_DEFAULT_PALETTE[i])); break;
      case ColorKind::MONO:  writeSlot(i, monoSlot(i));                    break;
    }
  }
}


void setSlot(int slot, Raw222 v)
{
  writeSlot(slot & 15, v);
}


bool apply(ModeId mode, Adjust const & adj)
{
  if (s_canvas)
    s_canvas->waitCompletion(false);

  s_mode    = mode;
  s_timings = buildTimings(mode, adj);

  s_vga.setResolution(s_timings);

  // setResolution() resets the palette to FabGL defaults; load ours.
  applyBasePalette();

  // VGA16Controller rounds the frame buffer down to a multiple of 16 pixels
  // and 4 lines (350 -> 348: the last two lines of the raster stay black).
  // Anything smaller than that means the allocation failed.
  bool ok = s_vga.getViewPortWidth()  == (s_timings.HVisibleArea & ~15) &&
            s_vga.getViewPortHeight() == (s_timings.VVisibleArea & ~3);

  if (s_canvas) {
    s_canvas->reset();
    s_canvas->setBrushColor(slot(0));
    s_canvas->clear();
    s_canvas->waitCompletion(false);
  }
  return ok;
}


ModeId currentMode()                         { return s_mode; }
fabgl::VGATimings const & currentTimings()  { return s_timings; }
fabgl::Canvas & canvas()                    { return *s_canvas; }
int width()                                 { return s_vga.getViewPortWidth(); }
int height()                                { return s_vga.getViewPortHeight(); }

double requestedHFreq()     { return (double) s_timings.frequency / htotal(s_timings); }
double actualPixelClockHz() { return actualPixelClock(s_timings.frequency); }
double actualHFreq()        { return actualPixelClockHz() / htotal(s_timings); }
double actualVFreq()        { return actualHFreq() / vtotal(s_timings); }

void flush()
{
  if (s_canvas)
    s_canvas->waitCompletion(false);
}

}  // namespace video
