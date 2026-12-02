// =============================================================================
//  Control panel on the I2C bus (PS/2 mouse port): OLED + PCF8574 buttons
// =============================================================================
#pragma once

#include <Arduino.h>

namespace panel {

  // Starts the I2C bus and probes for the OLED and the button expander.
  void begin();

  bool hasOled();
  bool hasButtons();
  uint8_t buttonAddress();

  // ---- OLED: 21 x 8 characters (6x8 font) -----------------------------------
  void oledClear();
  void oledLine(int row, const char * text, bool inverse = false);   // pads to 21 chars
  void oledFlush();                       // sends only rows that changed

  // ---- buttons ----------------------------------------------------------------
  // Raw state, bit set = pressed (already inverted from the PCF8574 levels).
  // Returns false if the read failed.
  bool readButtons(uint8_t * pressedMask);

  // Prints every responding address to `out`.
  void scan(Print & out);

}
