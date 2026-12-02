# uTerm2-S CRT Tester

A stand-alone **CGA / EGA monitor test generator** built from a
[uTerm2-S](https://hackaday.io/project/181583) terminal board. The ESP32 and
[FabGL](https://github.com/fdivitto/FabGL) already generate the video; this
project replaces the VGA resistor DAC with a 5 V TTL buffer and a DE-9, and
reprograms the timing to the real IBM standards.

* **Boots in CGA 200-line** (15.70 kHz) every time. EGA 350-line (21.85 kHz) needs
  an explicit select → OK → OK, and **reverts by itself** if you don't confirm.
* **20 test patterns:** colour bars, single-line signal check, crosshatch, dot
  grid, circles, border/overscan, focus text, bandwidth stripes, regulation
  window, solid fields, and all 64 EGA colours.
* **Runs without a keyboard:** an optional OLED and 8 buttons on the PS/2 mouse
  port, a serial console on both serial ports, and the on-board DFLT key as a
  panic button.
* **Fine timing adjustment** for hold-range and centering tests: H frequency in
  1 / 10 / 100 Hz steps within ±5 %, lines per frame, picture position, and
  per-mode profiles in flash.
* **Real frequencies:** the overlay, OLED and console show the frequency the
  ESP32 APLL actually produces, so you can compare against a scope.
* Optional **MDA / Hercules** 18.43 kHz mode, off by default.

```
uterm2s-crt-tester/
├── firmware/
│   ├── platformio.ini
│   ├── CrtTester/            Arduino sketch folder (also the PlatformIO src_dir)
│   │   ├── CrtTester.ino     setup()/loop()
│   │   ├── config.h          pins, I2C/OLED options, limits, feature switches
│   │   ├── modes.*           timing table, adjust math, palettes
│   │   ├── video.*           FabGL VGA16Controller driven as a TTL generator
│   │   ├── patterns.*        test patterns
│   │   ├── app.*             state machine: arm / confirm / revert, adjust, overlay, OLED
│   │   ├── panel.*           SSD1306/SH1106 text driver + PCF8574 over fabgl::I2C
│   │   ├── inputs.*          buttons, DFLT key, PS/2 keyboard
│   │   ├── console.*         serial commands
│   │   └── beeper.*          speaker beeps
│   └── host-tests/           desktop checks of timings, adjust limits, palette bits
├── hardware/
│   ├── schematics/           01 video adapter, 02 control panel, 03 uTerm2-S changes (SVG)
│   ├── tools/gen_schematics.py
│   ├── video-adapter.md      BOM, netlist, DE-9 pinouts
│   ├── control-panel.md      BOM, netlist
│   └── bom.csv
└── docs/
    ├── MODIFICATION.md       step-by-step board conversion and verification
    ├── USAGE.md              controls, patterns, test procedure, console
    └── TIMINGS.md            timing derivation, FabGL constraints, scope checks
```

## Safety: read this first

All three IBM monitor families (MDA, CGA and EGA) use the same DE-9 connector,
and a monitor fed the wrong line rate can be damaged.

| Monitor | Safe line rates | Notes |
|---|---|---|
| IBM 5153 / CGA clones | 15.7 kHz only | Fine at boot. **Never** confirm EGA 350 or MDA with one connected. |
| IBM 5154 / EGA | 15.7 and 21.8 kHz | Selects its raster from VSYNC polarity. |
| IBM 5151 / MDA, Hercules | 18.4 kHz only | **The boot mode (15.7 kHz) can harm it.** MDA is off by default; see docs/MODIFICATION.md. |
| Any VGA monitor | – | Do not connect. 15.7 kHz is out of range for nearly all of them. |

The firmware's protections are the CGA boot default, arm → OK → keep with
auto-revert, the SAFE / ESC / DFLT / `safe` panic paths, and adjustment limits
of ±5 % of the current mode. None of these can tell which monitor is plugged in.

## Quick start

1. **Flash it** before changing any hardware (see *Building* below).
2. **Verify** on the programming port and a scope: `status`, then 15.70 kHz on
   WROOM pin 37.
3. **Convert the board**, following [docs/MODIFICATION.md](docs/MODIFICATION.md).
4. **Test monitors**, following [docs/USAGE.md](docs/USAGE.md).

## Building

Tested with **FabGL 1.0.9** on **arduino-esp32 2.0.11**. FabGL 1.0.9 does not
build on the 3.x cores.

### PlatformIO

```sh
cd firmware
pio run -t upload        # flashes through the PRG-USB1 (J2) adapter
pio device monitor       # 115200 baud console
```

`platformio.ini` pins `espressif32@6.4.0` (arduino-esp32 2.0.11) and FabGL 1.0.9.

### Arduino IDE

1. Boards Manager: **esp32 by Espressif, version 2.0.11**. Other 2.0.x versions
   will probably work but are untested; 3.x will not.
2. Library Manager: **FabGL 1.0.9**.
3. Open `firmware/CrtTester/CrtTester.ino`. Board: *ESP32 Dev Module*. Upload
   speed 921600.

Build size is about 456 KB of flash and 27 KB of static RAM. The frame buffer
(up to about 126 KB) is allocated at run time.

### Configuration

Everything you are likely to change is in `firmware/CrtTester/config.h`:
OLED type and orientation, I2C speed, button bit order, confirm and arm
times, adjust limits, beeps, auto-cycle, and the MDA mode switch.

## How it works, briefly

FabGL's `VGA16Controller` streams one byte per pixel through the ESP32's I2S
peripheral. The byte holds six colour bits (normally fed to a resistor DAC)
plus HSYNC and VSYNC. With the DAC removed, those six bits *are* the TTL colour
lines (R G B r g b), so each of the 16 palette slots is loaded with the exact
line states for a CGA, EGA or MDA colour. The timing table replaces VGA
modelines with the IBM ones, clocked from the APLL. The details are in
[docs/TIMINGS.md](docs/TIMINGS.md).

## Status

The firmware compiles cleanly (warnings on) against FabGL 1.0.9 and
arduino-esp32 2.0.11. The timings were computed from the IBM CRTC
programming and FabGL's own clock maths. They are not yet confirmed on real
hardware, which is why step 8 of the modification guide is a scope check
before any monitor is connected.

## Credits and license

* uTerm2-S hardware by **Just4Fun** ([hackaday.io/project/181583](https://hackaday.io/project/181583)).
* FabGL by **Fabrizio Di Vittorio** ([fabglib.org](http://www.fabglib.org)).

This firmware links FabGL, which is GPL-3.0, so this project is released under
the **GNU General Public License v3.0**. See [LICENSE](LICENSE).
