// =============================================================================
//  Test patterns
// =============================================================================
//
//  All drawing uses palette slots (see video.cpp). Slot meanings in every mode:
//    0 black, 7 normal white / MDA normal video, 8 dark grey / MDA intensity
//    only, 15 bright white / MDA bright video. Colour modes follow the CGA
//    order for slots 0..15. Some patterns temporarily reload slots 1..14.
//
#include <ctype.h>
#include <string.h>

#include "patterns.h"
#include "video.h"

using video::slot;

namespace patterns {

// ------------------------------------------------------------- draw context
static int    W, H;          // visible area in pixels
static int    FW, FH;        // font cell size
static ModeId M;
static bool   MONO, EGA;
static int    FG;            // "white" for lines: bright on colour, normal on mono

static fabgl::Canvas & cv() { return video::canvas(); }

static void clearTo(int s)
{
  cv().setBrushColor(slot(s));
  cv().clear();
}

static void box(int x1, int y1, int x2, int y2, int s)
{
  cv().setBrushColor(slot(s));
  cv().fillRectangle(x1, y1, x2, y2);
}

static void line(int x1, int y1, int x2, int y2, int s)
{
  cv().setPenColor(slot(s));
  cv().drawLine(x1, y1, x2, y2);
}

static void frame(int x1, int y1, int x2, int y2, int s)
{
  cv().setPenColor(slot(s));
  cv().drawRectangle(x1, y1, x2, y2);
}

static void text(int x, int y, const char * s, int fg = 15, int bg = 0)
{
  cv().selectFont(MODES[M].font);
  cv().setGlyphOptions(fabgl::GlyphOptions().FillBackground(true));
  cv().setPenColor(slot(fg));
  cv().setBrushColor(slot(bg));
  cv().drawText(x, y, s);
}

static void textCentered(int cx, int y, const char * s, int fg = 15, int bg = 0)
{
  text(cx - (int) strlen(s) * FW / 2, y, s, fg, bg);
}

// Horizontal pixels that look as long as `lines` scan lines on a 4:3 tube.
static int squareWidth(int lines)
{
  return lines * 3 * W / (4 * H);
}


// ------------------------------------------------------------------ patterns

static const char * CGA_NAMES[16] = {
  "BLK", "BLU", "GRN", "CYN", "RED", "MAG", "BRN", "LGY",
  "DGY", "LBL", "LGN", "LCY", "LRD", "LMG", "YEL", "WHT",
};

static void colorBars(int)
{
  clearTo(0);
  if (MONO) {
    static const int   s[4]  = { 0, 8, 7, 15 };
    static const char * n[4] = { "OFF", "INTENSITY", "NORMAL", "BRIGHT" };
    int bw   = W / 4;
    int barH = H - 3 * FH;
    for (int i = 0; i < 4; ++i) {
      int x1 = i * bw, x2 = (i == 3) ? W - 1 : x1 + bw - 1;
      box(x1, 0, x2, barH - 1, s[i]);
      frame(x1, 0, x2, barH - 1, 7);
      textCentered((x1 + x2) / 2, barH + FH, n[i], 15, 0);
    }
    return;
  }
  int bw   = W / 16;
  int barH = H - 3 * FH - 2;
  char buf[8];
  for (int i = 0; i < 16; ++i) {
    int x1 = i * bw, x2 = x1 + bw - 1;
    box(x1, 0, x2, barH - 1, i);
    snprintf(buf, sizeof(buf), "%X", i);
    textCentered((x1 + x2) / 2 + 1, barH + 1, buf);
    textCentered((x1 + x2) / 2 + 1, barH + 1 + FH, CGA_NAMES[i]);
    if (EGA) {
      snprintf(buf, sizeof(buf), "%02X", EGA_DEFAULT_PALETTE[i]);
      textCentered((x1 + x2) / 2 + 1, barH + 1 + 2 * FH, buf, 7);
    }
  }
}


static void signalLines(int)
{
  struct Bar { int slot; const char * label; uint8_t ega; };
  static const Bar cga[] = { {4, "R p3", 0}, {2, "G p4", 0}, {1, "B p5", 0}, {8, "I p6", 0}, {15, "ALL", 0} };
  static const Bar ega[] = { {1, "R p3", 0x04}, {2, "G p4", 0x02}, {3, "B p5", 0x01},
                             {4, "r p2", 0x20}, {5, "g p6", 0x10}, {6, "b p7", 0x08}, {15, "ALL", 0x3F} };
  static const Bar mono[] = { {7, "VIDEO p7", 0}, {8, "INTENS p6", 0}, {15, "BOTH", 0} };

  const Bar * bars;
  int n;
  if (MONO)     { bars = mono; n = 3; }
  else if (EGA) { bars = ega;  n = 7; }
  else          { bars = cga;  n = 5; }

  clearTo(0);
  if (EGA)
    for (int i = 0; i < n - 1; ++i)
      video::setSlot(bars[i].slot, egaColor(bars[i].ega));

  int bw   = W / n;
  int barH = H - 2 * FH;
  for (int i = 0; i < n; ++i) {
    int x1 = i * bw, x2 = (i == n - 1) ? W - 1 : x1 + bw - 1;
    box(x1, 0, x2 - 2, barH - 1, bars[i].slot);
    textCentered((x1 + x2) / 2, barH + FH / 2, bars[i].label);
  }
}


static void gridLines(int cols, int rows, int s)
{
  for (int i = 0; i <= cols; ++i) {
    int x = i * (W - 1) / cols;
    line(x, 0, x, H - 1, s);
  }
  for (int j = 0; j <= rows; ++j) {
    int y = j * (H - 1) / rows;
    line(0, y, W - 1, y, s);
  }
}


static void crosshatch(int)
{
  clearTo(0);
  gridLines(16, 12, FG);
  // centre marker
  int cx = W / 2, cy = H / 2;
  line(cx - 1, 0, cx - 1, H - 1, FG);
  line(cx + 1, 0, cx + 1, H - 1, FG);
  int r = H / 24;
  cv().setPenColor(slot(FG));
  cv().drawEllipse(cx, cy, squareWidth(2 * r), 2 * r);
}


static void dotGrid(int)
{
  clearTo(0);
  int dh = (H >= 300) ? 1 : 0;
  for (int i = 0; i <= 16; ++i)
    for (int j = 0; j <= 12; ++j) {
      int x = i * (W - 2) / 16;
      int y = j * (H - 1 - dh) / 12;
      box(x, y, x + 1, y + dh, FG);
    }
}


static void circles(int)
{
  clearTo(0);
  gridLines(16, 12, MONO ? 7 : 8);
  int d  = H * 9 / 10;
  int cx = W / 2, cy = H / 2;
  cv().setPenColor(slot(15));
  cv().drawEllipse(cx, cy, squareWidth(d), d);
  cv().drawEllipse(cx, cy, squareWidth(d / 2), d / 2);
  int sd = H / 4;
  int sw = squareWidth(sd);
  int m  = 4;
  cv().drawEllipse(m + sw / 2,         m + sd / 2,         sw, sd);
  cv().drawEllipse(W - 1 - m - sw / 2, m + sd / 2,         sw, sd);
  cv().drawEllipse(m + sw / 2,         H - 1 - m - sd / 2, sw, sd);
  cv().drawEllipse(W - 1 - m - sw / 2, H - 1 - m - sd / 2, sw, sd);
  line(cx, cy - d / 2, cx, cy + d / 2, 15);
  line(cx - squareWidth(d) / 2, cy, cx + squareWidth(d) / 2, cy, 15);
}


static void border(int)
{
  clearTo(0);
  frame(0, 0, W - 1, H - 1, 15);
  int t  = (H >= 300) ? 6 : 3;
  for (int x = 0; x < W; x += 8) {
    int len = (x % 40 == 0) ? 2 * t : t;
    line(x, 0, x, len, 15);
    line(x, H - 1 - len, x, H - 1, 15);
  }
  int vstep = (H >= 300) ? 14 : 8;
  for (int y = 0; y < H; y += vstep) {
    int len = (y % (vstep * 5) == 0) ? 16 : 8;
    line(0, y, len, y, 15);
    line(W - 1 - len, y, W - 1, y, 15);
  }
  int cx = W / 2, cy = H / 2;
  line(cx - 20, cy, cx + 20, cy, 15);
  line(cx, cy - 10, cx, cy + 10, 15);
  textCentered(cx, 2 * t + 4, "TOP");
  textCentered(cx, H - 1 - 2 * t - 4 - FH, "BOTTOM");
  text(24, cy - FH / 2, "LEFT");
  text(W - 24 - 5 * FW, cy - FH / 2, "RIGHT");
  char buf[24];
  snprintf(buf, sizeof(buf), "%d x %d", W, H);
  textCentered(cx, cy + FH, buf);
}


static void focusText(int)
{
  clearTo(0);
  int cols = W / FW, rows = H / FH;
  char buf[128];
  cols = tmin(cols, (int) sizeof(buf) - 1);
  memset(buf, 'H', cols);
  buf[cols] = 0;
  for (int r = 0; r < rows; ++r)
    text(0, r * FH, buf, FG, 0);
}


static void bandwidth(int)
{
  clearTo(0);
  int top = H * 2 / 3;
  int bh  = top / 4;
  char lbl[8];
  for (int k = 0; k < 4; ++k) {
    int on = 1 << k;
    int y1 = k * bh, y2 = y1 + bh - 2;
    for (int x = 6 * FW; x < W; x += 2 * on)
      box(x, y1, tmin(x + on - 1, W - 1), y2, FG);
    snprintf(lbl, sizeof(lbl), "%dpx", on);
    text(0, y1 + (bh - FH) / 2, lbl);
  }
  // bottom third: alternating scan lines (1 on / 1 off) and (2 on / 2 off)
  for (int y = top; y < H; ++y) {
    if (((y - top) & 1) == 0)
      line(0, y, W / 2 - 4, y, FG);
    if ((((y - top) >> 1) & 1) == 0)
      line(W / 2 + 4, y, W - 1, y, FG);
  }
}


static void window(int)
{
  clearTo(0);
  box(W / 3, H / 3, W * 2 / 3 - 1, H * 2 / 3 - 1, 15);
}


static void solidSlot(int s)
{
  clearTo(s);
}


static void solidPrimary(int which)
{
  // 0 red, 1 green, 2 blue: pure guns, so the field shows purity errors.
  Raw222 v = { 0, 0, 0 };
  uint8_t full = EGA ? 3 : 2;    // CGA: primary line only (no intensity)
  if (which == 0) v.r = full;
  if (which == 1) v.g = full;
  if (which == 2) v.b = full;
  video::setSlot(1, v);
  clearTo(1);
}


static void egaPage(int page)
{
  // 62 colors besides black and white, 14 per page; slots 0/15 stay black/white
  clearTo(0);
  char buf[64];
  snprintf(buf, sizeof(buf), "EGA 64 COLORS  page %d/5   bits: r g b R G B", page + 1);
  text(0, 0, buf);
  int first = 1 + page * 14;
  int n     = tmin(14, 62 - (first - 1));
  int cw    = W / 7;
  int top   = 2 * FH;
  int ch    = (H - top) / 2;
  int sh    = ch - 2 * FH - 6;
  for (int i = 0; i < n; ++i) {
    uint8_t e = first + i;
    video::setSlot(1 + i, egaColor(e));
    int col = i % 7, row = i / 7;
    int x1 = col * cw + 4, x2 = x1 + cw - 9;
    int y1 = top + row * ch, y2 = y1 + sh - 1;
    box(x1, y1, x2, y2, 1 + i);
    frame(x1, y1, x2, y2, 8);
    snprintf(buf, sizeof(buf), "%02Xh", e);
    textCentered((x1 + x2) / 2, y2 + 2, buf);
    char bits[7];
    for (int b = 0; b < 6; ++b)
      bits[b] = (e & (0x20 >> b)) ? '1' : '0';
    bits[6] = 0;
    textCentered((x1 + x2) / 2, y2 + 2 + FH, bits, 7);
  }
}


// ---------------------------------------------------------------- the table

enum : uint8_t {
  M_CGA = 1 << MODE_CGA200,
  M_EGA = 1 << MODE_EGA350,
  M_MDA = 1 << MODE_MDA350,
  M_COL = M_CGA | M_EGA,
  M_ALL = M_CGA | M_EGA | M_MDA,
};

struct Pattern {
  const char * name;
  void (*fn)(int);
  int          arg;
  uint8_t      modes;
};

static const Pattern PATTERNS[] = {
  { "COLOR BARS",        colorBars,    0,  M_ALL },
  { "SIGNAL LINES",      signalLines,  0,  M_ALL },
  { "CROSSHATCH",        crosshatch,   0,  M_ALL },
  { "DOT GRID",          dotGrid,      0,  M_ALL },
  { "CIRCLES",           circles,      0,  M_ALL },
  { "BORDER/OVERSCAN",   border,       0,  M_ALL },
  { "FOCUS TEXT",        focusText,    0,  M_ALL },
  { "BANDWIDTH",         bandwidth,    0,  M_ALL },
  { "WINDOW (REGUL.)",   window,       0,  M_ALL },
  { "SOLID WHITE",       solidSlot,    15, M_ALL },
  { "SOLID RED",         solidPrimary, 0,  M_COL },
  { "SOLID GREEN",       solidPrimary, 1,  M_COL },
  { "SOLID BLUE",        solidPrimary, 2,  M_COL },
  { "SOLID NORMAL",      solidSlot,    7,  M_MDA },
  { "SOLID BLACK",       solidSlot,    0,  M_ALL },
  { "EGA COLORS 1/5",    egaPage,      0,  M_EGA },
  { "EGA COLORS 2/5",    egaPage,      1,  M_EGA },
  { "EGA COLORS 3/5",    egaPage,      2,  M_EGA },
  { "EGA COLORS 4/5",    egaPage,      3,  M_EGA },
  { "EGA COLORS 5/5",    egaPage,      4,  M_EGA },
};
static constexpr int PATTERN_COUNT = sizeof(PATTERNS) / sizeof(PATTERNS[0]);


static const Pattern * nth(ModeId mode, int index)
{
  uint8_t bit = 1 << mode;
  for (int i = 0; i < PATTERN_COUNT; ++i)
    if (PATTERNS[i].modes & bit)
      if (index-- == 0)
        return &PATTERNS[i];
  return nullptr;
}


int count(ModeId mode)
{
  int n = 0;
  for (int i = 0; i < PATTERN_COUNT; ++i)
    if (PATTERNS[i].modes & (1 << mode))
      ++n;
  return n;
}


const char * name(ModeId mode, int index)
{
  auto p = nth(mode, index);
  return p ? p->name : "?";
}


int find(ModeId mode, const char * prefix)
{
  int n = count(mode);
  size_t len = strlen(prefix);
  for (int i = 0; i < n; ++i) {
    const char * nm = name(mode, i);
    if (strncasecmp(nm, prefix, len) == 0)
      return i;
  }
  return -1;
}


void draw(int index)
{
  M    = video::currentMode();
  W    = video::width();
  H    = video::height();
  FW   = MODES[M].font->width;
  FH   = MODES[M].font->height;
  MONO = MODES[M].colors == ColorKind::MONO;
  EGA  = MODES[M].colors == ColorKind::EGA64;
  FG   = MONO ? 7 : 15;

  video::applyBasePalette();
  auto p = nth(M, index);
  if (p)
    p->fn(p->arg);
}

}  // namespace patterns
