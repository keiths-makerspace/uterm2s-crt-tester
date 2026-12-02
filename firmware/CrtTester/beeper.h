// =============================================================================
//  Non-blocking beeps on the on-board speaker amplifier
// =============================================================================
#pragma once

#include <Arduino.h>

namespace beeper {
  void begin();
  void update();                          // call from loop()
  void tone(uint16_t hz, uint16_t ms);    // queued; up to 6 tones
  void click();                           // short key click
  void attention();                       // two rising tones
  void warn();                            // countdown tick
  void revert();                          // long low tone
}
