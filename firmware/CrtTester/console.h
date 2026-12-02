// =============================================================================
//  Serial console (programming header UART0 and RS232 DB9 UART2)
// =============================================================================
#pragma once

namespace console {
  void begin();
  void update();      // call from loop()
}
