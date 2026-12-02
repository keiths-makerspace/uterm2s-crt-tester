# Using the tester

## Power-up

The board always starts in **CGA 200-line, nominal timing** (15.70 kHz,
59.92 Hz, both syncs positive), on the COLOR BARS pattern. That is safe for
CGA monitors and for EGA monitors in their 200-line mode. It is **not** safe for
an MDA / Hercules monochrome monitor such as the IBM 5151, so never power the
tester up with one of those connected (see the safety notes in the README).

The status box at the bottom of the screen shows the mode, the real line and
frame rates with sync polarities, the pattern, and whether the timing has been
adjusted. In "auto" mode it disappears 4 seconds after the last change, so
purity and convergence checks are not spoiled.

## Changing mode safely

A higher line rate is never entered in one step:

1. **Select:** press MODE (or F2 on the keyboard, or type `mode ega`). The
   target is *armed*; nothing changes yet. The screen and OLED show
   `Switch to EGA350 (21.85 kHz)?`.
2. **Switch:** press OK within 8 seconds. The output changes to EGA 350.
3. **Keep:** press OK again within 10 seconds. If you don't, because the monitor
   lost sync, made a noise, or you just walked away, the board **reverts to CGA
   nominal by itself**, with a long low beep. The last 3 seconds tick audibly.

**SAFE** (red button), **ESC**, the on-board **DFLT** key and the `safe`
command return to CGA nominal at any time, without asking.

Pressing MODE again while a mode is armed moves to the next mode, or cancels
when the cycle comes back around. Going *down* to CGA never needs confirming.

## Controls

| Action | Panel button | PS/2 keyboard | Serial console |
|---|---|---|---|
| Next / previous pattern | NEXT / PREV | → / ← , Space, PgDn / PgUp | `pat next`, `pat prev`, `pat 5`, `pat cross` |
| Select next mode (arms EGA / MDA) | MODE | M | – |
| CGA now | – | F1 | `mode cga` |
| Arm EGA 350 / MDA | MODE | F2 / F3 | `mode ega`, `mode mda` |
| Switch to armed mode / keep new mode | OK | Enter | `ok` |
| Back to CGA nominal | SAFE, or DFLT key | Esc | `safe` |
| Adjust: choose parameter | ADJ (cycles) | A | – |
| Adjust: change value | NEXT / PREV | ↑ / ↓ | `hfreq`, `vlines`, `hpos`, `vpos` |
| Adjust: change step size | OK (while adjusting) | T | – |
| Leave adjust | hold ADJ | X | – |
| Reset all adjustments | hold OVL | R | `reset` |
| Overlay auto / on / off | OVL | O | `overlay auto\|on\|off` |
| Save / recall profile | SAVE / hold SAVE | S / L | `save`, `recall`, `clear` |
| Pattern auto-cycle | hold DFLT key | C | `auto on\|off` |

**DFLT key on its own:** if the board is in anything other than CGA nominal,
a short press is SAFE. Otherwise it steps to the next pattern, and a long
press toggles auto-cycle. Don't hold DFLT while pressing RST or applying
power. GPIO12 is a boot-strapping pin, and the ESP32 may fail to start.

**No panel and no keyboard:** the board auto-cycles the patterns every 5 seconds.

## The OLED

```
 EGA 350-line            <- mode (inverted)
 H    21.851 kHz +       <- real line rate, HSYNC polarity
 V    59.702 Hz  -       <- real frame rate, VSYNC polarity
 03 CROSSHATCH           <- pattern
 ADJ H freq  10Hz        <- adjust parameter and step (or overlay/auto state)
 timing: NOMINAL         <- or the offsets, e.g. dH+40 dV+0 P+0,+0
 KEEP? press OK   7s     <- prompts, countdown, messages
 MODE <- -> OK ADJ OVL   <- key hints
```

## Patterns

| Pattern | Modes | What it is for |
|---|---|---|
| COLOR BARS | all | All 16 palette colours with CGA names (EGA adds the 6-bit value). On a 5153, colour 6 must be **brown**, not dark yellow. On MDA: off / intensity-only / normal / bright. |
| SIGNAL LINES | all | One bar per TTL line, labelled with its DE-9 pin. A dead bar is a dead line: cable, connector, buffer, or monitor input. CGA: R G B I. EGA: R G B r g b. MDA: video, intensity. |
| CROSSHATCH | all | 16 x 12 grid of 1-pixel lines, plus a centre marker. Convergence (white lines with no colour fringes), geometry, linearity. |
| DOT GRID | all | The grid intersections only. Static convergence and focus. |
| CIRCLES | all | A large circle, a half-size circle and four corner circles, all corrected for the 4:3 tube. Linearity and aspect. |
| BORDER/OVERSCAN | all | 1-pixel frame on the very edge of the active area, with tick marks every 8 pixels. Centering and overscan. |
| FOCUS TEXT | all | A full screen of `H` characters in the mode's native font. Focus in the centre and in the corners. |
| BANDWIDTH | all | Vertical stripes 1, 2, 4 and 8 pixels wide, plus alternating scan lines. Video bandwidth, smearing, ringing, interlace or line pairing. |
| WINDOW (REGUL.) | all | White box in the centre third. Flip between this and SOLID WHITE: the picture size should not change. Breathing means weak HV regulation. |
| SOLID WHITE / BLACK | all | Full fields. White: brightness uniformity. Black: raster visibility, brightness and G2 setting. |
| SOLID RED / GREEN / BLUE | CGA, EGA | One gun only, so purity errors show as discoloured patches. Degauss first. |
| SOLID NORMAL | MDA | Normal-intensity field. |
| EGA COLORS 1/5 ... 5/5 | EGA | All 64 EGA colours across 5 pages, labelled with the hex value and the `rgbRGB` bits. |

## A test session

1. **CGA timing first** (it is the boot mode). Run SIGNAL LINES and confirm each
   line, then COLOR BARS. A 5153 should show brown at colour 6; many clones show
   dark yellow, which is normal for them.
2. **Purity:** SOLID RED, GREEN, BLUE after degaussing.
3. **Convergence and focus:** CROSSHATCH, DOT GRID, FOCUS TEXT.
4. **Geometry:** CIRCLES and BORDER.
5. **Regulation:** WINDOW ↔ SOLID WHITE.
6. **Hold range:** ADJ until the OLED shows `ADJ H freq`, OK until the step is
   100 Hz, then step down with PREV until the picture tears. Note the frequency,
   go back up, and repeat in the other direction. A healthy 5153 holds a few
   hundred Hz either side of 15.70 kHz. A narrow or off-centre range points to
   drifting oscillator components. Do the same for `V lines`.
7. **EGA monitors:** arm EGA 350 and confirm. A 5154 should switch raster height
   by itself. Then run SIGNAL LINES (now six lines) and the five EGA COLORS pages.
   Hold-range test as above.

Hold reset (OVL long press) or press SAFE to return to nominal at any point.

## Profiles

SAVE stores the current adjustments for the current mode in flash. Hold SAVE to
recall them, or type `clear` to delete. Profiles are **never** loaded
automatically; the board always boots nominal. They are for odd clone monitors
that need a slightly off-standard timing.

## Serial console

115200 8N1 on the programming header (J2 PRG-USB1) **and** on the RS232 DB-9.
It is useful when the monitor won't sync and you can't see anything.

```
help                     list commands
status                   mode, real/requested/nominal frequencies, adjustments
timings                  full modeline, APLL dot clock, line and frame periods
mode cga|ega|mda         cga switches now; ega/mda are armed, then 'ok'
ok                       switch to armed mode / keep the new mode
safe                     CGA nominal now
pat list                 list patterns for this mode
pat <n> | next | prev | <name prefix>
hfreq 15750 | +25 | -10 | nominal
vlines -2                lines added to the frame (vertical rate)
hpos 8   vpos -3         picture position
reset | save | recall | clear
overlay auto|on|off      on-screen status box
auto on|off              pattern auto-cycle
i2c                      scan the panel bus
reboot                   restart (CGA nominal)
```

Example:

```
> mode ega
EGA350 armed: press OK (or type 'ok') within 8 s to switch
> ok
Mode EGA350  H 21850.8 Hz  V 59.70 Hz  (press OK to keep)
> ok
EGA350 kept
> timings
Modeline : "EGA 640x350" 16.257000  640 656 736 744  350 353 357 366  +HSync -VSync
...
```
