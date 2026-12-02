# Video adapter (Sheet 1)

Replaces the uTerm2-S VGA resistor DAC with a 5 V TTL buffer and an IBM-pinout
DE-9 female connector. Schematic: [`schematics/01-video-adapter.svg`](schematics/01-video-adapter.svg).

The adapter is small enough for a 5 x 7 cm perfboard or stripboard. Mount the
DE-9 on the enclosure and keep the ribbon from the uTerm2-S under about 15 cm.

## Bill of materials

| Ref      | Qty | Part                                   | Notes |
|----------|-----|----------------------------------------|-------|
| U1       | 1   | 74HCT244 (DIP-20) + socket             | 74ACT244 also works. **Not** 74HC244 or 74LS244 (see below). |
| R1-R8    | 8   | 47 Ω 1/4 W                             | 33-68 Ω is fine. |
| RN1      | 1   | 10 kΩ x 8 bussed SIP-9, or 8 x 10 kΩ   | Pull-downs on the buffer inputs. |
| C1       | 1   | 100 nF ceramic                         | At U1 pins 20/10. |
| C2       | 1   | 10 µF electrolytic or ceramic          | Bulk, near CN1 power pins. |
| CN1      | 1   | 1x10 pin header + 10-way ribbon        | From the uTerm2-S tap header H1. |
| CN2      | 1   | DE-9 female, panel mount               | To the monitor. |
| JP1      | 1   | 1x3 pin header + shunt                 | Pin 2 function: EGA `r` or ground. |

**Why HCT:** the ESP32 drives 3.3 V. A 74HC part on 5 V needs about 3.5 V for a
guaranteed logic 1, so it may or may not work. HCT/ACT inputs switch at TTL levels
(2.0 V) while the outputs swing a full 5 V. 74LS244 would also read 3.3 V
correctly, but its high level is only about 3.4 V into a load. Some monitors are
fine with that, and some are not.

## Netlist

| CN1 pin | Signal     | ESP32 GPIO | WROOM-32 pin | U1 in | U1 out | Series R | CN2 (DE-9) pin |
|---------|------------|------------|--------------|-------|--------|----------|----------------|
| 1       | R1 red     | 22         | 36           | 2  (1A1) | 18 (1Y1) | R1 | 3  R |
| 2       | R0 red-2   | 21         | 33           | 4  (1A2) | 16 (1Y2) | R2 | JP1-1 → JP1-2 → 2  r |
| 3       | G1 green   | 19         | 31           | 6  (1A3) | 14 (1Y3) | R3 | 4  G |
| 4       | G0 green-2 | 18         | 30           | 8  (1A4) | 12 (1Y4) | R4 | 6  g / I |
| 5       | B1 blue    | 5          | 29           | 11 (2A1) | 9  (2Y1) | R5 | 5  B |
| 6       | B0 blue-2  | 4          | 26           | 13 (2A2) | 7  (2Y2) | R6 | 7  b / mono video |
| 7       | HSYNC      | 23         | 37           | 15 (2A3) | 5  (2Y3) | R7 | 8  HSYNC |
| 8       | VSYNC      | 15         | 23           | 17 (2A4) | 3  (2Y4) | R8 | 9  VSYNC |
| 9       | +5V        | –          | –            | 20 (VCC) |   |    | – |
| 10      | GND        | –          | –            | 10, 1, 19 (GND, 1OE, 2OE) | | | 1 GND, JP1-3 |

RN1: one 10 kΩ from each U1 input (pins 2, 4, 6, 8, 11, 13, 15, 17) to GND.

## Connector pinouts at CN2

| Pin | EGA (5154)            | CGA (5153)  | MDA / Hercules (5151) |
|-----|-----------------------|-------------|-----------------------|
| 1   | GND                   | GND         | GND                   |
| 2   | r (secondary red)     | GND         | GND                   |
| 3   | R                     | R           | n/c                   |
| 4   | G                     | G           | n/c                   |
| 5   | B                     | B           | n/c                   |
| 6   | g (secondary green)   | I intensity | I intensity           |
| 7   | b (secondary blue)    | reserved    | video                 |
| 8   | HSYNC (+)             | HSYNC (+)   | HSYNC (+)             |
| 9   | VSYNC (− in 350-line, + in 200-line) | VSYNC (+) | VSYNC (−)  |

Pin 6 serves as both EGA's secondary green and CGA's intensity line. That is
how IBM arranged it, so an EGA monitor in 200-line mode reads pin 6 as
intensity. The only conflict is pin 2, and JP1 handles it:

* **JP1 2-3 (CGA / MDA):** pin 2 is grounded and the R0 output is left open.
* **JP1 1-2 (EGA):** pin 2 carries secondary red.

The firmware never drives R0 in the 200-line or MDA modes. So if JP1 is left
in the EGA position with a CGA monitor attached, R0 sits low against the
monitor's grounded pin 2 and nothing happens; pin 1 still provides ground.
The one bad case is running EGA 350 into a CGA monitor with JP1 in the EGA
position: R0 would then drive the monitor's ground through 47 Ω, which
overloads that buffer output. That case is already wrong for the monitor
(21.85 kHz into a 15.7 kHz set), and the arm, confirm and auto-revert steps
exist to prevent it.
