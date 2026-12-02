# Control panel (Sheet 2)

An optional 128x64 OLED and eight buttons on an I2C bus. They plug into the
uTerm2-S **PS/2 MOUSE** jack (J4), so the uTerm2-S itself needs no changes for
the panel. Schematic: [`schematics/02-control-panel.svg`](schematics/02-control-panel.svg).

The tester runs without the panel. If neither a panel nor a keyboard is found
at boot, it auto-cycles the patterns, and the DFLT key steps through them.

## Bill of materials

| Ref     | Qty | Part                                          | Notes |
|---------|-----|-----------------------------------------------|-------|
| P1      | 1   | Mini-DIN 6 male plug + 4-core cable, or a cut PS/2 extension cable | |
| U1      | 1   | 3.3 V LDO: MCP1700-3302E (TO-92) or AP2112K-3.3 | Any 3.3 V regulator rated 100 mA or more. |
| C1, C2  | 2   | 1 µF ceramic                                  | LDO input/output. |
| R1, R2  | 2   | 4.7 kΩ                                        | I2C pull-ups to 3.3 V. Omit if the OLED module has them. |
| DS1     | 1   | 128x64 I2C OLED, SSD1306 (0.96") or SH1106 (1.3") | Set `OLED_SH1106` in `config.h` for SH1106. |
| U2      | 1   | PCF8574 or PCF8574A (DIP-16), or a PCF8574 module | Address auto-detected. |
| SW1-SW8 | 8   | 6 mm tactile switches; use a red cap for SAFE | |

## Netlist

| P1 (mini-DIN) pin | uTerm2-S signal | Panel net |
|-------------------|-----------------|-----------|
| 1 | Mouse DATA (GPIO27) | SDA → DS1 SDA, U2 pin 15, R1 |
| 3 | GND                 | GND |
| 4 | +5V                 | U1 IN |
| 5 | Mouse CLK (GPIO26)  | SCL → DS1 SCL, U2 pin 14, R2 |
| 2, 6 | n/c | |

| U2 pin | Net | Button |
|--------|-----|--------|
| 1, 2, 3 (A0-A2) | GND | |
| 8 (VSS) | GND | |
| 16 (VDD) | +3V3 | |
| 4 (P0) | SW1 to GND | **MODE**: select next mode (EGA/MDA only armed) |
| 5 (P1) | SW2 to GND | **PREV**: previous pattern / adjust − |
| 6 (P2) | SW3 to GND | **NEXT**: next pattern / adjust + |
| 7 (P3) | SW4 to GND | **OK**: switch to armed mode, keep it, or change the adjust step |
| 9 (P4) | SW5 to GND | **ADJ**: cycle adjust parameter (hold: leave adjust) |
| 10 (P5) | SW6 to GND | **OVL**: overlay auto/on/off (hold: reset timing) |
| 11 (P6) | SW7 to GND | **SAVE**: save profile (hold: recall profile) |
| 12 (P7) | SW8 to GND | **SAFE**: back to CGA nominal immediately |
| 13 (INT) | n/c | |

The PCF8574 pins have weak internal pull-ups, so the buttons need no resistors.

## Before you rely on the mouse port

Check how the uTerm2-S wires J4 to GPIO26/27. Step 6 of
[`docs/MODIFICATION.md`](../docs/MODIFICATION.md) has the procedure. FabGL
boards connect PS/2 lines through small series resistors, and that is fine for
I2C. If your board uses a divider that keeps SDA and SCL from rising above
about 2.3 V, wire the panel straight to the WROOM pins instead:

| Panel | WROOM-32 pin | GPIO |
|-------|--------------|------|
| SDA   | 12           | 27   |
| SCL   | 11           | 26   |

Add a 100 Ω series resistor in each line if you do.

## Build tips

* The panel and its cable are low-speed. 100 kHz I2C works over a metre of PS/2
  extension cable. Raise `I2C_HZ` to 400000 only for short leads.
* The firmware reads the buttons every 10 ms with 30 ms debouncing. A long
  press is 0.8 s, and PREV/NEXT auto-repeat when held.
* Type `i2c` on the serial console to list what the ESP32 can see. Expect
  `0x3C` (OLED) and `0x20` or `0x38` (PCF8574 / PCF8574A).
