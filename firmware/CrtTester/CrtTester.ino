// =============================================================================
//  uTerm2-S CRT Tester
//  CGA / EGA (and optional MDA) monitor test generator for the uTerm2-S board
// =============================================================================
//
//  Hardware : uTerm2-S (ESP32-WROOM-32) with the VGA DAC replaced by a 5 V TTL
//             buffer and DE-9 connector - see docs/MODIFICATION.md
//  Library  : FabGL 1.0.9          Core : arduino-esp32 2.0.x (tested 2.0.11)
//  License  : GPL-3.0 (same as FabGL)
//
//  The code lives in the .cpp files next to this one; this file only wires
//  the modules together so the sketch builds the same in the Arduino IDE and
//  in PlatformIO.
//
#include "fabgl.h"

#include "config.h"
#include "video.h"
#include "panel.h"
#include "inputs.h"
#include "beeper.h"
#include "console.h"
#include "app.h"


void setup()
{
  Serial.begin(CONSOLE_BAUD);

  // FabGL examples do this: drawing tasks can starve the idle task briefly
  disableCore0WDT();
  delay(100);
  disableCore1WDT();

  video::begin();     // pins first, so the monitor sees valid CGA timing ASAP
  panel::begin();     // I2C OLED + buttons (optional)
  inputs::begin();    // DFLT key + PS/2 keyboard (optional)
  beeper::begin();
  console::begin();
  app::begin();       // always CGA 200-line nominal after power-up
}


void loop()
{
  inputs::update();
  console::update();
  app::update();
  beeper::update();
  delay(1);
}
