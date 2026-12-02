// =============================================================================
//  uTerm2-S CRT Tester  -  build-time configuration
// =============================================================================
//
//  Pin numbers are ESP32 GPIOs. They match the stock uTerm2-S (A100121-R060921),
//  which uses FabGL's default VGA-board assignment unchanged. The physical
//  ESP32-WROOM-32 module pin for each GPIO is given so you can verify with a
//  continuity meter before cutting anything (see docs/MODIFICATION.md).
//
#pragma once

#include <Arduino.h>

#define FW_NAME     "uTerm2-S CRT Tester"
#define FW_VERSION  "1.0.0"

// ---------------------------------------------------------------- video bits
//                                    WROOM pin   EGA DE-9 pin   CGA DE-9 pin
#define PIN_RED_1     GPIO_NUM_22  //    36        3  R (primary)     3  R
#define PIN_RED_0     GPIO_NUM_21  //    33        2  r (secondary)   2  GND *
#define PIN_GREEN_1   GPIO_NUM_19  //    31        4  G               4  G
#define PIN_GREEN_0   GPIO_NUM_18  //    30        6  g / intensity   6  I
#define PIN_BLUE_1    GPIO_NUM_5   //    29        5  B               5  B
#define PIN_BLUE_0    GPIO_NUM_4   //    26        7  b               7  (nc)
#define PIN_HSYNC     GPIO_NUM_23  //    37        8  HSYNC           8  HSYNC
#define PIN_VSYNC     GPIO_NUM_15  //    23        9  VSYNC           9  VSYNC
//  * pin 2 is selected by the CGA/EGA jumper on the adapter board.

// ---------------------------------------------------------------- PS/2 keyboard
//  Keyboard stays on its normal port (KB CLK = GPIO33, KB DAT = GPIO32).
#define USE_PS2_KEYBOARD   1

// ---------------------------------------------------------------- I2C panel
//  The PS/2 MOUSE port (J4) is re-used as an I2C bus for the OLED + buttons.
//  Mouse DATA (mini-DIN pin 1) = GPIO27 -> SDA
//  Mouse CLK  (mini-DIN pin 5) = GPIO26 -> SCL
#define PIN_I2C_SDA   GPIO_NUM_27  //  WROOM pin 12
#define PIN_I2C_SCL   GPIO_NUM_26  //  WROOM pin 11
#define I2C_HZ        100000       //  raise to 400000 if your wiring is short and clean

//  OLED: 128x64, SSD1306 or SH1106 (most 1.3" modules are SH1106).
#define OLED_ADDR      0x3C
#define OLED_SH1106    0           //  1 = SH1106 (1.3"), 0 = SSD1306 (0.96")
#define OLED_FLIP      0           //  1 = rotate 180 degrees

//  PCF8574 / PCF8574A button expander. Address is auto-detected
//  (0x20-0x27 for PCF8574, 0x38-0x3F for PCF8574A).
//  Bit assignment (button pressed = bit low):
#define BTN_BIT_MODE   0
#define BTN_BIT_PREV   1
#define BTN_BIT_NEXT   2
#define BTN_BIT_OK     3
#define BTN_BIT_ADJ    4
#define BTN_BIT_OVL    5
#define BTN_BIT_SAVE   6
#define BTN_BIT_SAFE   7

// ---------------------------------------------------------------- on-board key
//  The DFLT key (SW1) is wired to GPIO12, active HIGH. GPIO12 is a boot
//  strapping pin: do NOT hold DFLT while pressing RST or powering up.
#define PIN_DFLT_KEY      GPIO_NUM_12  //  WROOM pin 14
#define DFLT_ACTIVE_LEVEL HIGH

// ---------------------------------------------------------------- speaker
//  Beeps go to the on-board speaker amplifier (J9) on GPIO25.
#define PIN_SPEAKER   25
#define ENABLE_BEEP   1

// ---------------------------------------------------------------- serial
//  Console is available on BOTH the programming header (UART0) and the
//  RS232 DB9 (UART2 through the MAX232, GPIO34 RX / GPIO2 TX).
#define CONSOLE_BAUD      115200
#define PIN_RS232_RX      34
#define PIN_RS232_TX      2
#define ENABLE_RS232_CONSOLE 1

// ---------------------------------------------------------------- behaviour
//  Seconds the operator has to press OK after switching to a mode that needs
//  confirmation (EGA 350-line, MDA). On timeout the board drops back to CGA.
#define CONFIRM_SECONDS    10

//  Seconds an "armed" (selected but not yet switched) mode stays armed.
#define ARM_SECONDS        8

//  Fine-adjust limits, relative to the mode's nominal timing.
#define ADJ_HFREQ_LIMIT_PCT    5      //  +/- percent of nominal horizontal frequency
#define ADJ_VLINES_LIMIT       16     //  +/- lines added to / removed from the frame

//  How long the on-screen status box stays up after a change (overlay "auto").
#define OVERLAY_AUTO_MS    4000

//  Pattern auto-cycle period.
#define AUTO_CYCLE_MS      5000

//  Start auto-cycling patterns when neither a keyboard nor a button panel is
//  found at boot (stand-alone "burn-in" use).
#define AUTO_CYCLE_IF_NO_INPUT 1

//  Monochrome (MDA / Hercules-text) 18.43 kHz mode. Off by default: only
//  enable it once your adapter wiring is checked, and remember that the board
//  always boots at 15.7 kHz, which is unsafe for a 5151-type monitor.
#define ENABLE_MDA_MODE    0
