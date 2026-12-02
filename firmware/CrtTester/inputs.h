// =============================================================================
//  Inputs: PCF8574 button panel, on-board DFLT key, PS/2 keyboard
// =============================================================================
#pragma once

namespace inputs {
  void begin();
  void update();               // call from loop(); sends Cmd values to app::command()
  bool hasKeyboard();
}
