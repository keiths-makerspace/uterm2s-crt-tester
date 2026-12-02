#!/usr/bin/env python3
"""
Generates the SVG schematics in hardware/schematics/.

    python3 hardware/tools/gen_schematics.py

The drawings are produced from this script so the netlists in
hardware/*.md and the pictures cannot drift apart: edit the tables below,
re-run, commit both.
"""
import os

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "schematics")

INK = "#1b1b1b"
NET = "#0b5394"
PWR = "#b45f06"
GND_C = "#38761d"
NOTE = "#666666"
WARN = "#cc0000"


class Sheet:
    def __init__(self, w, h, title, subtitle=""):
        self.w, self.h = w, h
        self.items = []
        self.title, self.subtitle = title, subtitle

    def add(self, s):
        self.items.append(s)

    # -- primitives ---------------------------------------------------------
    def line(self, x1, y1, x2, y2, c=NET, w=1.6, dash=None):
        d = f' stroke-dasharray="{dash}"' if dash else ""
        self.add(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{c}" stroke-width="{w}"{d}/>')

    def wire(self, pts, c=NET, w=1.6):
        p = " ".join(f"{x},{y}" for x, y in pts)
        self.add(f'<polyline points="{p}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linejoin="round"/>')

    def rect(self, x, y, w, h, c=INK, fill="none", sw=1.8, rx=0, dash=None):
        d = f' stroke-dasharray="{dash}"' if dash else ""
        self.add(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}" stroke="{c}" stroke-width="{sw}"{d}/>')

    def text(self, x, y, s, size=13, c=INK, anchor="start", weight="normal", family="monospace"):
        s = s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")
        self.add(f'<text x="{x}" y="{y}" font-family="{family}" font-size="{size}" fill="{c}" '
                 f'text-anchor="{anchor}" font-weight="{weight}">{s}</text>')

    def dot(self, x, y, c=NET):
        self.add(f'<circle cx="{x}" cy="{y}" r="3.2" fill="{c}"/>')

    def pin_circle(self, x, y):
        self.add(f'<circle cx="{x}" cy="{y}" r="3.5" fill="white" stroke="{INK}" stroke-width="1.4"/>')

    # -- symbols -----------------------------------------------------------
    def resistor_h(self, x, y, label, value, length=60):
        """Horizontal resistor between (x,y) and (x+length,y)."""
        body = 30
        a = x + (length - body) / 2
        self.line(x, y, a, y)
        self.rect(a, y - 6, body, 12, sw=1.5, fill="white")
        self.line(a + body, y, x + length, y)
        self.text(x + length / 2, y - 10, label, 11, anchor="middle")
        self.text(x + length / 2, y + 20, value, 11, NOTE, anchor="middle")

    def resistor_v(self, x, y, label, value, length=50, lab_right=True):
        body = 26
        a = y + (length - body) / 2
        self.line(x, y, x, a)
        self.rect(x - 6, a, 12, body, sw=1.5, fill="white")
        self.line(x, a + body, x, y + length)
        dx = 10 if lab_right else -10
        anc = "start" if lab_right else "end"
        self.text(x + dx, a + 10, label, 10, anchor=anc)
        self.text(x + dx, a + 22, value, 10, NOTE, anchor=anc)

    def cap_v(self, x, y, label, value, length=50):
        mid = y + length / 2
        self.line(x, y, x, mid - 4, PWR)
        self.line(x - 12, mid - 4, x + 12, mid - 4, INK, 2.2)
        self.line(x - 12, mid + 4, x + 12, mid + 4, INK, 2.2)
        self.line(x, mid + 4, x, y + length, GND_C)
        self.text(x + 16, mid - 2, label, 10)
        self.text(x + 16, mid + 10, value, 10, NOTE)

    def gnd(self, x, y):
        self.line(x, y, x, y + 8, GND_C)
        self.line(x - 10, y + 8, x + 10, y + 8, GND_C, 2)
        self.line(x - 6, y + 12, x + 6, y + 12, GND_C, 2)
        self.line(x - 2, y + 16, x + 2, y + 16, GND_C, 2)

    def vcc(self, x, y, label="+5V"):
        self.line(x, y, x, y - 10, PWR)
        self.line(x - 9, y - 10, x + 9, y - 10, PWR, 2)
        self.text(x, y - 15, label, 11, PWR, anchor="middle", weight="bold")

    def button(self, x, y, label):
        """Push button between (x,y) and (x,y+40), vertical."""
        self.line(x, y, x, y + 12)
        self.line(x, y + 28, x, y + 40, GND_C)
        self.pin_circle(x, y + 12)
        self.pin_circle(x, y + 28)
        self.line(x - 9, y + 8, x - 9, y + 32, INK, 1.6)
        self.line(x - 9, y + 20, x - 16, y + 20, INK, 1.6)
        self.text(x + 8, y + 24, label, 10)

    # -- output ------------------------------------------------------------
    def save(self, name):
        head = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{self.w}" height="{self.h}" '
                f'viewBox="0 0 {self.w} {self.h}">\n'
                f'<rect width="{self.w}" height="{self.h}" fill="white"/>\n')
        tb = []
        tb.append(f'<rect x="10" y="10" width="{self.w-20}" height="{self.h-20}" fill="none" stroke="{INK}" stroke-width="1"/>')
        tb.append(f'<text x="24" y="40" font-family="sans-serif" font-size="20" font-weight="bold" fill="{INK}">{self.title}</text>')
        if self.subtitle:
            tb.append(f'<text x="24" y="62" font-family="sans-serif" font-size="13" fill="{NOTE}">{self.subtitle}</text>')
        tb.append(f'<text x="{self.w-24}" y="{self.h-20}" font-family="sans-serif" font-size="11" fill="{NOTE}" '
                  f'text-anchor="end">uTerm2-S CRT Tester - hardware rev 1.0 - generated by gen_schematics.py</text>')
        body = "\n".join(self.items)
        svg = head + "\n".join(tb) + "\n" + body + "\n</svg>\n"
        os.makedirs(OUT, exist_ok=True)
        path = os.path.normpath(os.path.join(OUT, name))
        with open(path, "w", newline="\n") as f:
            f.write(svg)
        return path


# =============================================================================
#  Sheet 1 - TTL video adapter
# =============================================================================
#  (header pin, signal, ESP32 GPIO, WROOM pin, 244 input, pin, 244 output, pin, R, DE-9 pin)
#  Header order = 244 gate order, so the input side has no crossings.
VIDEO = [
    (1, "R1  red",          "GPIO22", 36, "1A1", 2,  "1Y1", 18, "R1", 3),
    (2, "R0  red-2",        "GPIO21", 33, "1A2", 4,  "1Y2", 16, "R2", 2),   # via JP1
    (3, "G1  green",        "GPIO19", 31, "1A3", 6,  "1Y3", 14, "R3", 4),
    (4, "G0  green-2 / I",  "GPIO18", 30, "1A4", 8,  "1Y4", 12, "R4", 6),
    (5, "B1  blue",         "GPIO5",  29, "2A1", 11, "2Y1", 9,  "R5", 5),
    (6, "B0  blue-2",       "GPIO4",  26, "2A2", 13, "2Y2", 7,  "R6", 7),
    (7, "HSYNC",            "GPIO23", 37, "2A3", 15, "2Y3", 5,  "R7", 8),
    (8, "VSYNC",            "GPIO15", 23, "2A4", 17, "2Y4", 3,  "R8", 9),
]
DE9_NAMES = {1: "GND", 2: "r (EGA) / GND (CGA,MDA)", 3: "R", 4: "G", 5: "B",
             6: "g / I / mono int.", 7: "b / mono video", 8: "HSYNC", 9: "VSYNC"}


def sheet_video():
    s = Sheet(1500, 960, "Sheet 1 - TTL video adapter (CGA / EGA / MDA)",
              "Replaces the VGA resistor DAC. 3.3 V ESP32 outputs -> 74HCT244 at 5 V -> 47R series -> DE-9 female")

    ROW0, ROWH = 200, 55
    row_y = [ROW0 + i * ROWH for i in range(8)]

    # ---- CN1 input header -------------------------------------------------------
    jx = 60
    s.rect(jx, ROW0 - 30, 170, 10 * ROWH, fill="#f6f6f6")
    s.text(jx + 85, ROW0 - 64, "CN1  1x10 header", 13, anchor="middle", weight="bold")
    s.text(jx + 85, ROW0 - 48, "from uTerm2-S (ESP32 side)", 11, NOTE, anchor="middle")
    for i, r in enumerate(VIDEO):
        y = row_y[i]
        s.pin_circle(jx + 170, y)
        s.text(jx + 10, y - 3, f"{r[0]:>2} {r[1]}", 11)
        s.text(jx + 10, y + 12, f"   {r[2]} (WROOM {r[3]})", 10, NOTE)
    y9, y10 = ROW0 + 8 * ROWH, ROW0 + 9 * ROWH - 15
    s.pin_circle(jx + 170, y9); s.text(jx + 10, y9 + 4, " 9 +5V", 11, PWR, weight="bold")
    s.pin_circle(jx + 170, y10); s.text(jx + 10, y10 + 4, "10 GND", 11, GND_C, weight="bold")
    s.wire([(jx + 170, y9), (jx + 210, y9), (jx + 210, y9 - 14)], PWR); s.vcc(jx + 210, y9 - 14)
    s.wire([(jx + 170, y10), (jx + 250, y10), (jx + 250, y10 - 4)], GND_C); s.gnd(jx + 250, y10 - 4)

    # ---- U1 ----------------------------------------------------------------------
    ux, uw = 600, 200
    uy, uh = ROW0 - 40, 8 * ROWH + 50
    s.rect(ux, uy, uw, uh, fill="#fffbe6")
    s.text(ux + 70, uy - 26, "U1  74HCT244", 14, anchor="middle", weight="bold")
    s.text(ux + 70, uy - 10, "HCT: accepts 3.3 V logic", 10, NOTE, anchor="middle")
    vx = ux + uw - 40
    s.wire([(vx, uy), (vx, uy - 30)], PWR); s.vcc(vx, uy - 30)
    s.text(vx - 6, uy + 14, "VCC 20", 10, NOTE, anchor="end")
    s.text(ux + 8, uy + uh - 26, "1OE 1   2OE 19", 10)
    s.text(ux + uw - 8, uy + uh - 10, "GND 10", 10, anchor="end")
    s.wire([(ux + 30, uy + uh), (ux + 30, uy + uh + 20)], GND_C); s.gnd(ux + 30, uy + uh + 20)
    s.wire([(ux + uw - 30, uy + uh), (ux + uw - 30, uy + uh + 20)], GND_C); s.gnd(ux + uw - 30, uy + uh + 20)

    # ---- DE-9 and JP1 ------------------------------------------------------------
    de_x, de_top = 1180, ROW0 - 50
    de_y = {p: de_top + 30 + (p - 1) * 52 for p in range(1, 10)}
    s.rect(de_x, de_top, 200, 9 * 52 + 12, fill="#eef4fb")
    s.text(de_x + 100, de_top - 30, "CN2  DE-9 FEMALE", 13, anchor="middle", weight="bold")
    s.text(de_x + 100, de_top - 14, "to monitor (IBM pinout)", 11, NOTE, anchor="middle")
    for p in range(1, 10):
        s.pin_circle(de_x, de_y[p])
        s.text(de_x + 12, de_y[p] + 4, f"{p}  {DE9_NAMES[p]}", 11)
    s.wire([(de_x, de_y[1]), (de_x - 24, de_y[1]), (de_x - 24, de_y[1] + 4)], GND_C)
    s.gnd(de_x - 24, de_y[1] + 4)

    jpx = 1130
    jp = [de_y[2] - 24, de_y[2], de_y[2] + 24]
    s.rect(jpx - 9, jp[0] - 12, 18, 72, sw=1.4, fill="#fafafa")
    for k, yy in enumerate(jp):
        s.pin_circle(jpx, yy)
        s.text(jpx + 13, yy + 4, str(k + 1), 10, NOTE)
    s.text(jpx, jp[0] - 18, "JP1", 12, anchor="middle", weight="bold")
    s.line(jpx, jp[1], de_x, de_y[2])
    s.wire([(jpx, jp[2]), (jpx - 22, jp[2]), (jpx - 22, jp[2] + 2)], GND_C)
    s.gnd(jpx - 22, jp[2] + 2)

    # ---- per-signal path ---------------------------------------------------------
    rn_x, r_x = 430, 860
    vcols = {3: 1010, 2: 1030, 4: 1050, 6: 1070, 5: 1090, 7: 1100, 8: 1110, 9: 1120}
    for i, r in enumerate(VIDEO):
        hp, sig, gpio, wp, ain, apin, yout, ypin, rref, dpin = r
        y = row_y[i]
        s.line(jx + 170, y, ux, y)
        # pull-down to GND
        s.dot(rn_x, y)
        s.line(rn_x, y, rn_x, y + 8)
        s.rect(rn_x - 4, y + 8, 8, 16, sw=1.2, fill="white")
        s.line(rn_x, y + 24, rn_x, y + 30, GND_C)
        s.line(rn_x - 6, y + 30, rn_x + 6, y + 30, GND_C, 1.8)
        # 244 pin labels
        s.text(ux + 8, y + 4, ain, 11)
        s.text(ux - 6, y - 4, str(apin), 10, NOTE, anchor="end")
        s.text(ux + uw - 8, y + 4, yout, 11, anchor="end")
        s.text(ux + uw + 6, y - 4, str(ypin), 10, NOTE)
        # output -> series R -> DE-9
        s.line(ux + uw, y, r_x, y)
        s.resistor_h(r_x, y, rref, "47R", 80)
        xv = vcols[dpin]
        if dpin == 2:
            s.wire([(r_x + 80, y), (xv, y), (xv, jp[0]), (jpx, jp[0])])
        else:
            s.wire([(r_x + 80, y), (xv, y), (xv, de_y[dpin]), (de_x, de_y[dpin])])

    s.text(250, 745, "RN1: 8 x 10k to GND (or a 9-pin 10k SIP).", 11, NOTE)
    s.text(250, 760, "Holds the lines low while the ESP32 boots.", 11, NOTE)

    # ---- jumper legend, decoupling ----------------------------------------------
    s.text(de_x - 10, de_top + 9 * 52 + 50, "JP1 1-2 = EGA      (pin 2 = secondary red)", 12, WARN, weight="bold")
    s.text(de_x - 10, de_top + 9 * 52 + 68, "JP1 2-3 = CGA, MDA (pin 2 = ground)", 12, WARN, weight="bold")
    s.text(de_x - 10, de_top + 9 * 52 + 86, "Ship it set to 2-3.", 11, NOTE)

    cx = 880
    for k, (lab, val) in enumerate([("C1", "100nF, at U1"), ("C2", "10uF")]):
        x = cx + k * 130
        s.vcc(x, 715)
        s.cap_v(x, 715, lab, val, 56)
        s.gnd(x, 771)

    notes = [
        "Notes",
        "1. The CN1 order is arbitrary; keep the signal names, not the numbers, if you wire it differently (see hardware/video-adapter.md).",
        "2. Tap the ESP32 side of the uTerm2-S VGA resistors (or the module pins). Never connect CN1 to the VGA-connector side.",
        "3. 47R series resistors damp ringing on the cable and limit current into a shorted pin. 33R to 68R is fine.",
        "4. Use 74HCT244 (or 74ACT244). A plain 74HC244 at 5 V does not reliably read 3.3 V as a logic 1.",
        "5. +5V comes from the uTerm2-S regulator (see docs/MODIFICATION.md). The adapter draws well under 20 mA plus the cable load.",
    ]
    for i, n in enumerate(notes):
        s.text(30, 830 + i * 18, n, 12 if i == 0 else 11, INK if i == 0 else NOTE,
               weight="bold" if i == 0 else "normal", family="sans-serif")
    return s.save("01-video-adapter.svg")


# =============================================================================
#  Sheet 2 - control panel on the PS/2 mouse port
# =============================================================================
BUTTONS = [("P0", 4, "MODE"), ("P1", 5, "PREV"), ("P2", 6, "NEXT"), ("P3", 7, "OK"),
           ("P4", 9, "ADJ"), ("P5", 10, "OVL"), ("P6", 11, "SAVE"), ("P7", 12, "SAFE")]


def sheet_panel():
    s = Sheet(1500, 900, "Sheet 2 - Control panel (OLED + 8 buttons) on the PS/2 MOUSE port",
              "I2C at 3.3 V: SDA = mouse DATA (GPIO27), SCL = mouse CLK (GPIO26). Powered from the jack's +5V via a 3.3 V LDO.")

    # mini-DIN plug
    px, py = 60, 160
    s.rect(px, py, 230, 230, fill="#eef4fb")
    s.text(px + 115, py - 30, "P1  mini-DIN 6 MALE", 13, anchor="middle", weight="bold")
    s.text(px + 115, py - 14, "plugs into uTerm2-S J4 (PS/2 MOUSE)", 11, NOTE, anchor="middle")
    pins = [(1, "DATA -> SDA  (GPIO27)"), (3, "GND"), (4, "+5V"), (5, "CLK  -> SCL  (GPIO26)"), (2, "n/c"), (6, "n/c")]
    pin_y = {}
    for i, (p, n) in enumerate(pins):
        y = py + 30 + i * 34
        pin_y[p] = y
        s.pin_circle(px + 230, y)
        s.text(px + 12, y + 4, f"{p}  {n}", 11)

    # LDO
    lx, ly = 420, 250
    s.rect(lx, ly, 120, 70, fill="#fffbe6")
    s.text(lx + 60, ly - 10, "U1  3.3 V LDO", 12, anchor="middle", weight="bold")
    s.text(lx + 60, ly + 82 + 4, "MCP1700-3302 / AP2112K-3.3", 10, NOTE, anchor="middle")
    s.text(lx + 8, ly + 30, "IN", 11)
    s.text(lx + 112, ly + 30, "OUT", 11, anchor="end")
    s.text(lx + 60, ly + 62, "GND", 11, anchor="middle")
    s.wire([(px + 230, pin_y[4]), (360, pin_y[4]), (360, ly + 26), (lx, ly + 26)], PWR)
    s.wire([(lx + 60, ly + 70), (lx + 60, ly + 100)], GND_C)
    s.gnd(lx + 60, ly + 100)
    s.wire([(px + 230, pin_y[3]), (330, pin_y[3]), (330, pin_y[3] + 20)], GND_C)
    s.gnd(330, pin_y[3] + 20)
    # input cap
    s.dot(380, ly + 26, PWR)
    s.cap_v(380, ly + 26, "C1", "1uF", 60)
    s.gnd(380, ly + 86)

    # 3V3 rail
    rail_y = 140
    s.wire([(lx + 120, ly + 26), (600, ly + 26), (600, rail_y), (1020, rail_y)], PWR)
    s.text(610, rail_y - 8, "+3V3", 12, PWR, weight="bold")
    s.dot(600, ly + 26, PWR)
    s.cap_v(620, ly + 26, "C2", "1uF", 60)
    s.wire([(600, ly + 26), (620, ly + 26)], PWR)
    s.gnd(620, ly + 86)

    # I2C bus lines
    sda_y, scl_y = 470, 510
    s.wire([(px + 230, pin_y[1]), (310, pin_y[1]), (310, sda_y), (1420, sda_y)])
    s.wire([(px + 230, pin_y[5]), (300, pin_y[5]), (300, scl_y), (1420, scl_y)])
    s.text(1425, sda_y + 4, "SDA", 12, NET, weight="bold")
    s.text(1425, scl_y + 4, "SCL", 12, NET, weight="bold")

    # pull-ups
    for i, (yy, nm) in enumerate([(sda_y, "R1"), (scl_y, "R2")]):
        x = 700 + i * 50
        s.dot(x, rail_y, PWR)
        s.resistor_v(x, rail_y, nm, "4k7", yy - rail_y)
        s.dot(x, yy)
    s.text(690, 420, "R1, R2: omit if the OLED", 10, NOTE, anchor="end")
    s.text(690, 432, "module has pull-ups", 10, NOTE, anchor="end")

    # OLED module
    ox, oy = 840, 210
    s.rect(ox, oy, 180, 150, fill="#f3f3f3", rx=6)
    s.text(ox + 90, oy - 10, "DS1  OLED 128x64 I2C", 12, anchor="middle", weight="bold")
    s.text(ox + 90, oy + 70, "SSD1306 0.96\"", 11, NOTE, anchor="middle")
    s.text(ox + 90, oy + 86, "or SH1106 1.3\"", 11, NOTE, anchor="middle")
    s.text(ox + 90, oy + 102, "addr 0x3C", 11, NOTE, anchor="middle")
    for i, n in enumerate(["GND", "VCC", "SCL", "SDA"]):
        x = ox + 30 + i * 40
        s.pin_circle(x, oy + 150)
        s.text(x, oy + 140, n, 10, anchor="middle")
    s.wire([(ox + 30, oy + 150), (ox + 30, oy + 162), (ox + 10, oy + 162)], GND_C)
    s.gnd(ox + 10, oy + 162)
    s.wire([(ox + 70, oy + 150), (ox + 70, oy + 195), (800, oy + 195), (800, rail_y)], PWR)
    s.dot(800, rail_y, PWR)
    s.wire([(ox + 110, oy + 150), (ox + 110, scl_y)])
    s.dot(ox + 110, scl_y)
    s.wire([(ox + 150, oy + 150), (ox + 150, sda_y)])
    s.dot(ox + 150, sda_y)

    # PCF8574
    ux, uy = 1110, 560
    s.rect(ux, uy, 200, 290, fill="#fffbe6")
    s.text(ux + 100, uy - 12, "U2  PCF8574 (or PCF8574A)", 12, anchor="middle", weight="bold")
    left = [("SDA", 15), ("SCL", 14), ("A0", 1), ("A1", 2), ("A2", 3), ("VDD", 16), ("VSS", 8), ("INT", 13)]
    for i, (n, p) in enumerate(left):
        y = uy + 26 + i * 32
        s.text(ux + 8, y + 4, n, 11)
        s.text(ux - 6, y - 4, str(p), 10, NOTE, anchor="end")
        if n == "SDA":
            s.wire([(1080, sda_y), (1080, y), (ux, y)]); s.dot(1080, sda_y)
        elif n == "SCL":
            s.wire([(1060, scl_y), (1060, y), (ux, y)]); s.dot(1060, scl_y)
        elif n in ("A0", "A1", "A2", "VSS"):
            s.wire([(ux, y), (1040, y)], GND_C)
        elif n == "VDD":
            s.wire([(ux, y), (1020, y), (1020, rail_y)], PWR); s.dot(1020, rail_y, PWR)
        elif n == "INT":
            s.line(ux, y, ux - 20, y, NOTE, dash="3,3")
            s.text(ux - 24, y + 4, "n/c", 10, NOTE, anchor="end")
    s.wire([(1040, uy + 26 + 2 * 32), (1040, uy + 26 + 6 * 32 + 26)], GND_C)
    s.gnd(1040, uy + 26 + 6 * 32 + 26)
    s.text(1000, uy + 300, "A2..A0 = 000: PCF8574 0x20, PCF8574A 0x38 (auto-detected)", 10, NOTE, anchor="middle")

    # expander output pin numbers
    for i, (p, pin, name) in enumerate(BUTTONS):
        y = uy + 26 + i * 32
        s.text(ux + 192, y + 4, f"{p}", 11, anchor="end")
        s.text(ux + 206, y - 4, str(pin), 10, NOTE)
    # buttons in a row, each labelled with the expander pin it connects to
    bx0, by = 420, 640
    s.text(bx0 - 10, by - 30, "SW1-SW8  momentary, to GND (PCF8574 inputs have weak pull-ups)", 11, NOTE)
    for i, (p, pin, name) in enumerate(BUTTONS):
        x = bx0 + i * 75
        s.button(x, by, f"SW{i+1}")
        s.text(x - 4, by + 80, name, 11, WARN if name == "SAFE" else INK, anchor="middle", weight="bold")
        s.text(x - 4, by - 6, p, 10, NET, anchor="middle")
        s.gnd(x, by + 40)
    s.text(bx0 + 260, by + 100, "Each switch connects the PCF8574 pin named above it (P0..P7) to GND.", 11, NOTE, anchor="middle")
    s.text(bx0 + 260, by + 116, "Make SAFE a red button - it always returns to CGA 15.7 kHz.", 11, WARN, anchor="middle")

    # P-pin net labels at the expander
    for i, (p, pin, name) in enumerate(BUTTONS):
        y = uy + 26 + i * 32
        s.line(ux + 200, y, ux + 240, y)
        s.text(ux + 246, y + 4, f"{p} / {name}", 11, NET)

    notes = [
        "Notes",
        "1. Check the uTerm2-S PS/2 MOUSE circuit first (docs/MODIFICATION.md, step 6): the I2C lines must not be pulled toward 5 V.",
        "2. Keep the cable short (under 30 cm). Start at 100 kHz (I2C_HZ in config.h).",
        "3. Off-the-shelf modules work: a 'PCF8574 IO expansion board' plus a 4-pin I2C OLED, wired to a mini-DIN plug.",
        "4. Everything here is optional: the tester also runs from a PS/2 keyboard, the serial console, or the DFLT key alone.",
    ]
    for i, n in enumerate(notes):
        s.text(30, 790 + i * 18, n, 12 if i == 0 else 11, INK if i == 0 else NOTE,
               weight="bold" if i == 0 else "normal", family="sans-serif")
    return s.save("02-control-panel.svg")


# =============================================================================
#  Sheet 3 - what changes on the uTerm2-S
# =============================================================================
def sheet_changes():
    s = Sheet(1500, 860, "Sheet 3 - Changes to the uTerm2-S board",
              "Functional view. Reference designators of the DAC resistors are not shown because they differ between board revisions - find them by continuity.")

    # BEFORE
    s.text(60, 110, "BEFORE  (stock: 6-bit resistor DAC to VGA)", 15, INK, weight="bold", family="sans-serif")
    ex, ey = 80, 140
    s.rect(ex, ey, 170, 330, fill="#f6f6f6")
    s.text(ex + 85, ey + 20, "ESP32-WROOM-32", 12, anchor="middle", weight="bold")
    sig = ["GPIO22 R1", "GPIO21 R0", "GPIO19 G1", "GPIO18 G0", "GPIO5  B1", "GPIO4  B0", "GPIO23 HS", "GPIO15 VS"]
    for i, n in enumerate(sig):
        y = ey + 50 + i * 34
        s.text(ex + 8, y + 4, n, 11)
        s.line(ex + 170, y, ex + 230, y)
        s.rect(ex + 230, y - 6, 34, 12, sw=1.4, fill="white")
        s.line(ex + 264, y, ex + 320, y)
    s.text(ex + 247, ey + 34, "DAC / series R", 10, NOTE, anchor="middle")
    s.rect(ex + 320, ey + 40, 110, 280, fill="#eef4fb")
    s.text(ex + 375, ey + 30, "J1 VGA DE-15", 11, anchor="middle", weight="bold")
    s.text(ex + 375, ey + 180, "analog RGB", 11, NOTE, anchor="middle")
    s.text(ex + 375, ey + 196, "0-0.7 V", 11, NOTE, anchor="middle")

    # AFTER
    s.text(780, 110, "AFTER  (tester: TTL adapter + I2C panel)", 15, INK, weight="bold", family="sans-serif")
    ax, ay = 800, 140
    s.rect(ax, ay, 170, 330, fill="#f6f6f6")
    s.text(ax + 85, ay + 20, "ESP32-WROOM-32", 12, anchor="middle", weight="bold")
    for i, n in enumerate(sig):
        y = ay + 50 + i * 34
        s.text(ax + 8, y + 4, n, 11)
        s.line(ax + 170, y, ax + 210, y)
        s.dot(ax + 200, y)
        # removed resistor drawn as dashed box with X
        s.rect(ax + 230, y - 6, 34, 12, c=WARN, sw=1.2, dash="3,2")
        s.line(ax + 230, y - 6, ax + 264, y + 6, WARN, 1.2)
        s.line(ax + 230, y + 6, ax + 264, y - 6, WARN, 1.2)
        s.wire([(ax + 200, y), (ax + 200, y + 12), (ax + 300, y + 12)])
    s.text(ax + 247, ay + 22, "removed (option A)", 10, WARN, anchor="middle")
    s.rect(ax + 300, ay + 40, 120, 290, fill="#fffbe6")
    s.text(ax + 360, ay + 30, "tap header H1", 11, anchor="middle", weight="bold")
    s.text(ax + 360, ay + 175, "8 signals", 11, NOTE, anchor="middle")
    s.text(ax + 360, ay + 191, "+5V, GND", 11, NOTE, anchor="middle")
    s.wire([(ax + 420, ay + 180), (ax + 500, ay + 180)], INK, 3)
    s.rect(ax + 500, ay + 130, 150, 100, fill="#eef4fb")
    s.text(ax + 575, ay + 165, "Sheet 1", 12, anchor="middle", weight="bold")
    s.text(ax + 575, ay + 183, "TTL adapter CN1", 11, anchor="middle")
    s.text(ax + 575, ay + 199, "-> CN2 DE-9", 11, anchor="middle")

    # panel connection
    s.text(ax, ay + 380, "PS/2 MOUSE jack J4 (unchanged)  ->  Sheet 2 control panel (I2C on GPIO26/27)", 12, INK)
    s.text(ax, ay + 398, "PS/2 KEYBOARD jack J5 (unchanged) ->  optional keyboard control", 12, INK)
    s.text(ax, ay + 416, "DFLT key SW1 (GPIO12, unchanged)  ->  SAFE / next pattern", 12, INK)
    s.text(ax, ay + 434, "Speaker J9 (GPIO25, unchanged)    ->  confirm / revert beeps", 12, INK)

    lines = [
        "Option A - clean (recommended for a dedicated tester)",
        "  Desolder the 6 colour DAC resistors and any HSYNC/VSYNC series resistors between the ESP32 and J1 (VGA).",
        "  Fit wires or a 10-way header into the ESP32-side holes, add +5V and GND, run a short ribbon to the adapter.",
        "  J1 is left unconnected (or removed). The board can no longer drive a VGA monitor.",
        "",
        "Option B - reversible tap (keeps the VGA terminal option)",
        "  Leave the resistors in place and solder the 8 tap wires to the ESP32-side leads of those resistors.",
        "  Reflashing the stock AnsiTerminal sketch restores the VGA terminal. NEVER plug a VGA monitor in while the",
        "  tester firmware runs: 15.7 kHz is outside the range of most VGA monitors and can harm fixed-frequency ones.",
    ]
    for i, n in enumerate(lines):
        bold = n.startswith("Option")
        s.text(60, 640 + i * 19, n, 12, INK if bold else NOTE, weight="bold" if bold else "normal", family="sans-serif")
    return s.save("03-uterm2s-changes.svg")


if __name__ == "__main__":
    for f in (sheet_video, sheet_panel, sheet_changes):
        print("wrote", f())
