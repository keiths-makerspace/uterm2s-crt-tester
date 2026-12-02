// =============================================================================
//  Control panel: SSD1306 / SH1106 OLED and PCF8574 buttons over fabgl::I2C
// =============================================================================
//
//  A small text-only OLED driver is used instead of FabGL's SSD1306Controller so
//  that it can run next to the VGA controller without a second frame-buffer
//  task. fabgl::I2C transfers are limited to 128 bytes, so each 128-column page
//  is sent in two 64-byte halves.
//
#include <string.h>

#include "fabgl.h"
#include "config.h"
#include "panel.h"

namespace panel {

static fabgl::I2C s_i2c;
static bool       s_busOk   = false;
static bool       s_oled    = false;
static uint8_t    s_pcfAddr = 0;

static constexpr int COLS = 21;
static constexpr int ROWS = 8;
static char  s_text[ROWS][COLS + 1];
static bool  s_inv[ROWS];
static bool  s_dirty[ROWS];


static bool i2cWrite(uint8_t addr, uint8_t * data, int len)
{
  return s_i2c.write(addr, data, len, I2C_HZ, 20);
}


static bool oledCmd(uint8_t c)
{
  uint8_t b[2] = { 0x00, c };
  return i2cWrite(OLED_ADDR, b, 2);
}


static bool oledInit()
{
  static const uint8_t init[] = {
    0xAE,                    // display off
    0xD5, 0x80,              // clock divide
    0xA8, 0x3F,              // multiplex 64
    0xD3, 0x00,              // display offset
    0x40,                    // start line 0
    0x8D, 0x14,              // charge pump on (SSD1306; ignored by SH1106)
    0x20, 0x02,              // page addressing mode
#if OLED_FLIP
    0xA0, 0xC0,              // no segment remap, COM scan normal (rotated)
#else
    0xA1, 0xC8,              // segment remap, COM scan reversed
#endif
    0xDA, 0x12,              // COM pins
    0x81, 0x8F,              // contrast
    0xD9, 0xF1,              // pre-charge
    0xDB, 0x40,              // VCOM detect
    0xA4,                    // resume from RAM
    0xA6,                    // normal (not inverted)
    0xAF,                    // display on
  };
  for (uint8_t c : init)
    if (!oledCmd(c))
      return false;
  return true;
}


void begin()
{
  s_busOk = s_i2c.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  if (!s_busOk)
    return;

  // OLED: a write of one command byte is acknowledged if the display is there
  s_oled = oledCmd(0xAE) && oledInit();

  // PCF8574 (0x20..0x27) or PCF8574A (0x38..0x3F): write 0xFF = all inputs
  for (uint8_t base : { (uint8_t) 0x20, (uint8_t) 0x38 }) {
    for (uint8_t a = base; a < base + 8 && !s_pcfAddr; ++a) {
      uint8_t ff = 0xFF;
      if (i2cWrite(a, &ff, 1))
        s_pcfAddr = a;
    }
  }

  oledClear();
  oledFlush();
}


bool hasOled()          { return s_oled; }
bool hasButtons()       { return s_pcfAddr != 0; }
uint8_t buttonAddress() { return s_pcfAddr; }


void oledClear()
{
  for (int r = 0; r < ROWS; ++r) {
    memset(s_text[r], ' ', COLS);
    s_text[r][COLS] = 0;
    s_inv[r]   = false;
    s_dirty[r] = true;
  }
}


void oledLine(int row, const char * text, bool inverse)
{
  if (row < 0 || row >= ROWS)
    return;
  char buf[COLS + 1];
  int n = 0;
  for (; n < COLS && text[n]; ++n)
    buf[n] = text[n];
  for (; n < COLS; ++n)
    buf[n] = ' ';
  buf[COLS] = 0;
  if (memcmp(buf, s_text[row], COLS) != 0 || s_inv[row] != inverse) {
    memcpy(s_text[row], buf, COLS + 1);
    s_inv[row]   = inverse;
    s_dirty[row] = true;
  }
}


static void renderRow(int row, uint8_t * out128)
{
  // FabGL FONT_6x8: 8 bytes per glyph, one byte per scan row, MSB = left pixel
  const fabgl::FontInfo * f = &fabgl::FONT_6x8;
  memset(out128, 0, 128);
  for (int c = 0; c < COLS; ++c) {
    const uint8_t * g = f->data + (uint8_t) s_text[row][c] * f->height;
    for (int cx = 0; cx < 6; ++cx) {
      uint8_t colByte = 0;
      for (int y = 0; y < 8; ++y)
        if (g[y] & (0x80 >> cx))
          colByte |= 1 << y;
      out128[c * 6 + cx + 1] = colByte;          // 1-pixel left margin
    }
  }
  if (s_inv[row])
    for (int i = 0; i < 128; ++i)
      out128[i] = ~out128[i];
}


void oledFlush()
{
  if (!s_oled)
    return;
  const int colOffset = OLED_SH1106 ? 2 : 0;
  uint8_t pix[128];
  uint8_t pkt[65];
  for (int row = 0; row < ROWS; ++row) {
    if (!s_dirty[row])
      continue;
    renderRow(row, pix);
    for (int half = 0; half < 2; ++half) {
      int col = colOffset + half * 64;
      oledCmd(0xB0 | row);
      oledCmd(0x00 | (col & 0x0F));
      oledCmd(0x10 | (col >> 4));
      pkt[0] = 0x40;
      memcpy(pkt + 1, pix + half * 64, 64);
      i2cWrite(OLED_ADDR, pkt, 65);
    }
    s_dirty[row] = false;
  }
}


bool readButtons(uint8_t * pressedMask)
{
  if (!s_pcfAddr)
    return false;
  uint8_t v = 0xFF;
  if (s_i2c.read(s_pcfAddr, &v, 1, I2C_HZ, 20) != 1)
    return false;
  *pressedMask = ~v;
  return true;
}


void scan(Print & out)
{
  if (!s_busOk) {
    out.println("I2C bus not started");
    return;
  }
  out.print("I2C devices:");
  int found = 0;
  for (uint8_t a = 0x08; a < 0x78; ++a) {
    // Only the panel's own parts are expected on this bus. 0xFF puts a PCF8574
    // in all-inputs state; the OLED is probed with its NOP command (0xE3).
    uint8_t ff = 0xFF;
    if (a == OLED_ADDR ? oledCmd(0xE3) : i2cWrite(a, &ff, 1)) {
      out.printf(" 0x%02X", a);
      ++found;
    }
  }
  out.println(found ? "" : " none");
}

}  // namespace panel
