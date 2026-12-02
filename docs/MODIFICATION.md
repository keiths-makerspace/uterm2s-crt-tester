# Modifying a uTerm2-S

This turns a stock uTerm2-S (board A100121-R060921) into a CGA / EGA monitor
tester. The ESP32 already makes all the timing. The work is to replace the VGA
resistor DAC with a TTL buffer and a DE-9, then optionally add the OLED and
button panel on the PS/2 mouse port.

Allow an evening. Every step is through-hole.

```
 ESP32 GPIOs ──x── VGA resistor DAC ── J1 VGA          (stock)
      │
      └── tap header H1 ── ribbon ── CN1 [ 74HCT244 + 47R ] CN2 DE-9 ── monitor
                                                          (Sheet 1)
 PS/2 MOUSE J4 ── mini-DIN cable ── [ 3.3 V LDO, OLED, PCF8574, 8 buttons ]
                                                          (Sheet 2)
```

## What you need

* The parts in [`hardware/bom.csv`](../hardware/bom.csv).
* A USB-serial adapter for the PRG-USB1 (J2) header. A CP2102 type that can run
  at 921600 baud is ideal, and it is the same adapter used to flash the stock
  firmware.
* A multimeter with continuity, and an oscilloscope or frequency counter for
  verification.
* Desoldering braid or a pump, if you choose Option A.

## Pin map (stock uTerm2-S)

The uTerm2-S runs FabGL's stock AnsiTerminal sketch with FabGL's default
VGA-board pins, so the assignments below are FabGL's. The module pin numbers
let you check continuity on your board before cutting anything.

| Function | GPIO | ESP32-WROOM-32 pin | Used by the tester as |
|---|---|---|---|
| Red, bit 1 (MSB) | 22 | 36 | R (DE-9 pin 3) |
| Red, bit 0 | 21 | 33 | r (DE-9 pin 2, EGA) |
| Green, bit 1 | 19 | 31 | G (pin 4) |
| Green, bit 0 | 18 | 30 | g / I (pin 6) |
| Blue, bit 1 | 5 | 29 | B (pin 5) |
| Blue, bit 0 | 4 | 26 | b / mono video (pin 7) |
| HSYNC | 23 | 37 | pin 8 |
| VSYNC | 15 | 23 | pin 9 |
| PS/2 keyboard CLK / DATA | 33 / 32 | 9 / 8 | keyboard (unchanged) |
| PS/2 mouse CLK / DATA | 26 / 27 | 11 / 12 | I2C SCL / SDA for the panel |
| DFLT key SW1 (active high) | 12 | 14 | SAFE / next pattern |
| Speaker amplifier | 25 | 10 | beeps |
| RS232 RX / TX (MAX232) | 34 / 2 | 6 / 24 | serial console |
| RS232 RTS / CTS | 13 / 35 | 16 / 7 | not used |

WROOM-32 numbering: pin 1 is the GND at the antenna end of the left-hand row,
counting down to pin 14. Pin 15 is the first GND on the bottom edge, and pins
15-24 run along the bottom. Pins 25-38 go up the right-hand side, ending at the
GND next to the antenna (pin 38). Check this against the Espressif datasheet
if you have any doubt.

---

## Step 1 - Flash the tester before you change anything

This proves the firmware and the pin map on *your* board while it is still
stock.

1. Build and flash the firmware. See the README; PlatformIO or the Arduino IDE
   both work.
2. Open a terminal at 115200 baud on the programming adapter. You should see
   `uTerm2-S CRT Tester 1.0.0 - type 'help'`. Type `status`.
3. Put the scope on **WROOM pin 37** (GPIO23, HSYNC). Expect a 3.3 V pulse train
   at **15.70 kHz**, positive-going, about 5.6 µs wide. On **pin 23** (GPIO15,
   VSYNC) expect **59.92 Hz**.
4. Do not connect any monitor yet, VGA or otherwise.

If these are right, the pin map is confirmed.

## Step 2 - Find the DAC and sync resistors

Power off. With the meter on continuity, start at each WROOM pin from the table
and find the resistor(s) between it and the VGA connector J1. J1 pins 1, 2
and 3 are R, G and B; 13 is HSYNC and 14 is VSYNC.

Write the designators down:

| Signal | WROOM pin | Resistor(s) to J1 | ESP32-side lead |
|---|---|---|---|
| R1 | 36 | | |
| R0 | 33 | | |
| G1 | 31 | | |
| G0 | 30 | | |
| B1 | 29 | | |
| B0 | 26 | | |
| HSYNC | 37 | | (may be a direct trace) |
| VSYNC | 23 | | (may be a direct trace) |

Each colour channel has two resistors meeting at one J1 pin: the larger value
on bit 0 and roughly half that on bit 1. The **ESP32-side lead** is the end
that beeps to the module pin.

## Step 3 - Choose how to take the signals off the board

### Option A - clean, recommended for a dedicated tester

1. Desolder the six colour resistors. If HSYNC and VSYNC have series resistors,
   desolder those too.
2. In each resistor's **ESP32-side** hole, solder one wire of a 10-way ribbon,
   or fit a 1x10 header (H1) on a scrap of perfboard glued near the resistors.
   Follow the CN1 order: 1 R1, 2 R0, 3 G1, 4 G0, 5 B1, 6 B0, 7 HSYNC, 8 VSYNC,
   9 +5V, 10 GND.
3. J1 (VGA) is now unconnected. Leave it, or remove it and put the DE-9 in the
   enclosure opening.

### Option B - reversible tap

1. Leave every resistor in place.
2. Solder the eight tap wires to the **ESP32-side** leads of those resistors,
   on the solder side.
3. To get the VGA terminal back, reflash the stock AnsiTerminal sketch.

With Option B, the DAC resistors stay connected between pairs of GPIOs through
J1. With no VGA monitor plugged in, that is a load of about 1-2 kΩ, which the
ESP32 drives easily and which does not affect the TTL levels.

> **Never connect a VGA monitor while the tester firmware runs.** 15.7 kHz is
> outside nearly every VGA monitor's range, and an old fixed-frequency monitor
> can be damaged by it.

## Step 4 - +5V and GND for the adapter

The adapter needs 5 V at under 20 mA plus the cable load. Take it from the
uTerm2-S's own 5 V rail. Measure first: power on, find a pin that reads
5.0 V to GND, and power off again. Good candidates:

* the output pin of the on-board 5 V regulator;
* **pin 4 of a PS/2 jack** (the keyboard jack J5 is easiest from underneath);
  pin 3 is GND.

Do **not** use the 9 V DC input. Run +5V and GND to H1 pins 9 and 10.

## Step 5 - Build the adapter

Follow [`hardware/video-adapter.md`](../hardware/video-adapter.md) and
[Sheet 1](../hardware/schematics/01-video-adapter.svg). Before you insert U1:

* Check 5 V between socket pins 20 and 10.
* Check that pins 1 and 19 (output enables) are grounded.
* Check continuity from each CN1 pin to the matching U1 input, and from each
  U1 output through its 47 Ω resistor to the right DE-9 pin.
* Set **JP1 to 2-3 (CGA)**.

Insert U1, connect the ribbon, and power on with **no monitor connected**.

## Step 6 - Check the PS/2 mouse port for I2C (panel only)

The panel uses J4's DATA (pin 1, GPIO27) and CLK (pin 5, GPIO26) lines as an
I2C bus. FabGL boards normally connect them through small series resistors,
which is fine for I2C. To check yours:

1. Power off. Measure resistance from J4 pin 1 to WROOM pin 12, and from J4
   pin 5 to WROOM pin 11. Expect a few tens to a few hundred ohms.
2. Measure from J4 pins 1 and 5 to GND. Expect high resistance, kilohms or
   more. A low value (about 1-3 kΩ) means a divider to ground.
3. Power on with the tester firmware and the panel **unplugged**. Measure J4
   pins 1 and 5 to GND. Anything from 0 V (no pull-ups) up to 3.3-5 V (pull-ups
   on the board) is normal.
4. Plug the panel in. Type `i2c` on the console. Expect `0x3C` and `0x20` (or
   `0x38`). The SDA and SCL idle level should now be at least about 2.5 V.

If step 4 fails and step 2 showed a divider, wire the panel's SDA and SCL
directly to WROOM pins 12 and 11 through 100 Ω resistors instead of through J4.

## Step 7 - Build the panel (optional)

Follow [`hardware/control-panel.md`](../hardware/control-panel.md) and
[Sheet 2](../hardware/schematics/02-control-panel.svg). If your OLED is a 1.3"
SH1106, set `OLED_SH1106 1` in `config.h`; otherwise the text is shifted
2 pixels with garbage at the edge.

## Step 8 - Verify on a scope before connecting a monitor

All measurements at the DE-9, monitor disconnected:

| Check | Expect |
|---|---|
| Pin 8 (HSYNC) | 15.700 kHz, positive, about 5 V high, about 5.6 µs wide |
| Pin 9 (VSYNC) | 59.92 Hz, positive |
| Pins 3, 4, 5, 6 with COLOR BARS | 5 V TTL activity |
| Pins 2 and 7 in CGA mode | always low (pin 2 is ground with JP1 in 2-3) |
| `pat signal` (SIGNAL LINES) | pins 3, 4, 5, 6 each show one pulse per line at a different position |

Then test the EGA mode, still with no monitor connected:

1. Type `mode ega`, then `ok`, then `ok` again within 10 s. (Or arm with
   MODE, then OK, OK.)
2. Pin 8 should read **21.85 kHz** positive, and pin 9 **59.70 Hz** with
   **negative** polarity (idle high, pulsing low).
3. Wait without pressing OK on another attempt and confirm it reverts to
   15.70 kHz by itself after 10 s.

Type `timings` and compare its modeline, dot clock and periods with your
measurements. They should agree to within the crystal tolerance (about ±10 ppm).

## Step 9 - First monitor

1. Connect a **CGA** monitor (or an EGA monitor; it will run in 200-line mode)
   with the tester off. Power the tester, then the monitor.
2. Go through SIGNAL LINES and COLOR BARS.
3. For EGA: set JP1 to **1-2**, arm and confirm EGA 350.

Label the DE-9: **"CGA / EGA TTL - NOT VGA - NOT MDA"**.

---

## Optional: MDA / Hercules monitors

The firmware has an 18.43 kHz monochrome mode, compiled out by default
(`ENABLE_MDA_MODE` in `config.h`). It uses the same DE-9: video on pin 7,
intensity on pin 6, ground on pins 1 and 2 (JP1 at 2-3).

> **The danger:** the board always boots at 15.7 kHz, and an IBM 5151 can be
> damaged by a 15.7 kHz signal. If you enable MDA, connect the monitor only
> after switching to MDA and confirming it, and always power the tester up
> *before* plugging the monitor in. A second, separately labelled DE-9 for
> mono only is a good idea.

## Undoing it

Option B: reflash AnsiTerminal and unplug the ribbon. Option A: refit the
resistors from your step 2 table, then reflash AnsiTerminal.
