// =============================================================================
//  Application state machine
// =============================================================================
#pragma once

#include <Arduino.h>
#include "modes.h"

enum class Cmd : uint8_t {
  None,
  ModeNext,      // cycle modes (unsafe modes are only armed)
  ModeCGA,       // go to CGA 200-line immediately
  ArmEGA,        // select EGA 350-line, wait for OK
  ArmMDA,        // select MDA, wait for OK
  Ok,            // switch to armed mode / keep new mode / cycle adjust step
  PatPrev,       // previous pattern (or adjust - while adjusting)
  PatNext,       // next pattern     (or adjust + while adjusting)
  AdjParam,      // cycle adjust parameter: H freq -> V lines -> H pos -> V pos -> off
  AdjExit,       // leave adjust mode
  AdjInc,        // adjust +   (pattern next when not adjusting)
  AdjDec,        // adjust -   (pattern prev when not adjusting)
  AdjStep,       // cycle adjust step size
  Overlay,       // on-screen status: auto -> on -> off
  ResetTiming,   // drop all adjustments, back to nominal
  Save,          // save adjustments as this mode's profile
  Recall,        // load this mode's saved profile
  Safe,          // panic: CGA 200-line nominal, now
  AutoToggle,    // pattern auto-cycle on/off
  DfltShort,     // on-board DFLT key, short press
  DfltLong,      // on-board DFLT key, long press
};

namespace app {

  void begin();
  void update();                // call from loop()
  void command(Cmd c);

  // used by the serial console
  void armMode(ModeId m);
  void selectPattern(int index);
  void setHFreq(double hz);     // 0 = nominal
  void nudgeHFreq(double dHz);
  void setVLines(int lines);
  void setHPos(int px);
  void setVPos(int lines);
  void setOverlay(int mode);    // 0 auto, 1 on, 2 off
  void setAutoCycle(bool on);
  void clearProfile();
  void printStatus(Print & out);
  void printTimings(Print & out);
  void printPatterns(Print & out);
  void prepareReboot();

  ModeId mode();
  bool   adjusting();

}
