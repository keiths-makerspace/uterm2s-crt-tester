// =============================================================================
//  Application state machine
// =============================================================================
//
//  Safety model
//  ------------
//  * Power-on / reset always starts in CGA 200-line (15.7 kHz) nominal timing.
//  * Modes with a higher line rate (EGA 350, MDA) are never entered in one step:
//      1. select the mode (MODE button / F2 / "mode ega")   -> "armed"
//      2. press OK within ARM_SECONDS                        -> switch
//      3. press OK again within CONFIRM_SECONDS              -> keep
//    If step 3 does not happen the board reverts to CGA nominal by itself.
//  * SAFE button, ESC, the DFLT key and the "safe" command revert at any time.
//  * Fine adjustment is limited to ADJ_HFREQ_LIMIT_PCT around the nominal line
//    rate of the mode in use, so it can never walk from 15.7 kHz to 21.8 kHz.
//
#include <Preferences.h>
#include <esp_system.h>

#include "config.h"
#include "app.h"
#include "video.h"
#include "patterns.h"
#include "panel.h"
#include "beeper.h"
#include "inputs.h"

namespace app {

// ------------------------------------------------------------------ state
enum AdjParam : uint8_t { ADJ_OFF = 0, ADJ_HFREQ, ADJ_VLINES, ADJ_HPOS, ADJ_VPOS, ADJ_COUNT };
static const char * ADJ_NAMES[ADJ_COUNT] = { "off", "H freq", "V lines", "H pos", "V pos" };
static const float  HFREQ_STEPS[]       = { 1.0f, 10.0f, 100.0f };
static const int    POS_STEPS[]         = { 1, 4, 8 };

static ModeId   s_mode       = MODE_CGA200;
static Adjust   s_adj;
static int      s_pattern    = 0;
static uint8_t  s_adjParam   = ADJ_OFF;
static uint8_t  s_stepIdx    = 1;
static int      s_armed      = -1;          // ModeId waiting for OK, or -1
static uint32_t s_armUntil   = 0;
static uint32_t s_keepUntil  = 0;           // 0 = nothing to confirm
static int      s_lastCountdown = -1;
static uint8_t  s_overlayMode = 0;          // 0 auto, 1 on, 2 off
static uint32_t s_overlayUntil = 0;
static bool     s_overlayShown = false;
static bool     s_autoCycle  = false;
static uint32_t s_nextCycle  = 0;
static bool     s_applyPending = false;
static uint32_t s_applyAt    = 0;
static char     s_msg[22]    = "";
static uint32_t s_msgUntil   = 0;
static bool     s_oledDirty  = true;
static Preferences s_prefs;

// survives a software reset (used if the frame buffer could not be allocated)
struct RtcState {
  uint32_t magic;
  uint8_t  mode;
  int      pattern;
  double   hfreq;
  int      vlines, hpos, vpos;
};
static RTC_NOINIT_ATTR RtcState s_rtc;
static constexpr uint32_t RTC_MAGIC = 0xC6A350E1;
static bool s_noRestart = false;            // set after one recovery restart


// ------------------------------------------------------------------ helpers
static inline uint32_t now() { return millis(); }
static inline bool expired(uint32_t t) { return (int32_t) (now() - t) >= 0; }

static void message(const char * m)
{
  strlcpy(s_msg, m, sizeof(s_msg));
  s_msgUntil = now() + 2500;
  s_oledDirty = true;
}

static void broadcast(const char * fmt, ...)
{
  char buf[160];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  Serial.println(buf);
#if ENABLE_RS232_CONSOLE
  Serial2.println(buf);
#endif
}

static bool unsafeMode(ModeId m) { return MODES[m].needsConfirm; }

static int  fontW() { return MODES[s_mode].font->width; }
static int  fontH() { return MODES[s_mode].font->height; }


// ------------------------------------------------------------------ drawing
static void textAt(int x, int y, const char * s, int fg = 15, int bg = 0)
{
  auto & cv = video::canvas();
  cv.selectFont(MODES[s_mode].font);
  cv.setGlyphOptions(fabgl::GlyphOptions().FillBackground(true));
  cv.setPenColor(video::slot(fg));
  cv.setBrushColor(video::slot(bg));
  cv.drawText(x, y, s);
}


static void drawBox(int cols, int rows, int x, int y, const char * const lines[])
{
  auto & cv = video::canvas();
  int fw = fontW(), fh = fontH();
  int w = cols * fw + 8, h = rows * fh + 6;
  cv.setBrushColor(video::slot(0));
  cv.fillRectangle(x, y, x + w - 1, y + h - 1);
  cv.setPenColor(video::slot(15));
  cv.drawRectangle(x, y, x + w - 1, y + h - 1);
  for (int r = 0; r < rows; ++r)
    textAt(x + 4, y + 3 + r * fh, lines[r]);
}


static void drawOverlay()
{
  char l1[64], l2[64];
  auto const & t = video::currentTimings();
  snprintf(l1, sizeof(l1), "%-6s H %8.1f Hz %c  V %6.2f Hz %c  %s",
           MODES[s_mode].shortName, video::actualHFreq(), t.HSyncLogic,
           video::actualVFreq(), t.VSyncLogic, s_adj.isNominal() ? "NOMINAL" : "ADJUSTED");
  if (s_adjParam != ADJ_OFF)
    snprintf(l2, sizeof(l2), "%02d/%02d %-17s ADJ %s", s_pattern + 1, patterns::count(s_mode),
             patterns::name(s_mode, s_pattern), ADJ_NAMES[s_adjParam]);
  else
    snprintf(l2, sizeof(l2), "%02d/%02d %-17s%s", s_pattern + 1, patterns::count(s_mode),
             patterns::name(s_mode, s_pattern), s_autoCycle ? " AUTO" : "");
  const char * lines[2] = { l1, l2 };
  int cols = 50;
  int w    = cols * fontW() + 8;
  int x    = (video::width() - w) / 2;
  int y    = video::height() - (2 * fontH() + 6) - 4;
  drawBox(cols, 2, x, y, lines);
  s_overlayShown = true;
}


static void drawPrompt()
{
  char l1[48], l2[48], l3[48];
  if (s_keepUntil) {
    int secs = (int) ((s_keepUntil - now() + 999) / 1000);
    auto const & t = video::currentTimings();
    snprintf(l1, sizeof(l1), "%s  %dx%d  %.2f kHz", MODES[s_mode].shortName,
             t.HVisibleArea, t.VVisibleArea, video::actualHFreq() / 1000.0);
    snprintf(l2, sizeof(l2), "Press OK / ENTER to keep this mode");
    snprintf(l3, sizeof(l3), "Reverting to CGA in %2d s", secs);
  } else if (s_armed >= 0) {
    snprintf(l1, sizeof(l1), "Switch to %s (%.2f kHz)?", MODES[s_armed].shortName,
             nominalHFreq((ModeId) s_armed) / 1000.0);
    snprintf(l2, sizeof(l2), "Only with a monitor rated for it!");
    snprintf(l3, sizeof(l3), "Press OK / ENTER to switch");
  } else {
    return;
  }
  const char * lines[3] = { l1, l2, l3 };
  int cols = 36;
  int w    = cols * fontW() + 8;
  int h    = 3 * fontH() + 6;
  drawBox(cols, 3, (video::width() - w) / 2, (video::height() - h) / 2, lines);
}


static bool overlayWanted()
{
  if (s_overlayMode == 1) return true;
  if (s_overlayMode == 2) return false;
  return !expired(s_overlayUntil);
}


static void redraw()
{
  patterns::draw(s_pattern);
  s_overlayShown = false;
  if (overlayWanted())
    drawOverlay();
  drawPrompt();
  s_oledDirty = true;
}


static void touchOverlay()
{
  s_overlayUntil = now() + OVERLAY_AUTO_MS;
}


// ------------------------------------------------------------------ OLED
static void updateOled()
{
  if (!panel::hasOled())
    return;
  char b[32];
  auto const & t = video::currentTimings();

  panel::oledLine(0, MODES[s_mode].name, true);

  snprintf(b, sizeof(b), "H %9.3f kHz %c", video::actualHFreq() / 1000.0, t.HSyncLogic);
  panel::oledLine(1, b);
  snprintf(b, sizeof(b), "V %9.3f Hz  %c", video::actualVFreq(), t.VSyncLogic);
  panel::oledLine(2, b);

  snprintf(b, sizeof(b), "%02d %s", s_pattern + 1, patterns::name(s_mode, s_pattern));
  panel::oledLine(3, b);

  if (s_adjParam == ADJ_HFREQ)
    snprintf(b, sizeof(b), "ADJ H freq  %gHz", (double) HFREQ_STEPS[s_stepIdx]);
  else if (s_adjParam == ADJ_HPOS)
    snprintf(b, sizeof(b), "ADJ H pos   %dpx", POS_STEPS[s_stepIdx]);
  else if (s_adjParam != ADJ_OFF)
    snprintf(b, sizeof(b), "ADJ %s", ADJ_NAMES[s_adjParam]);
  else
    snprintf(b, sizeof(b), "OVL %-4s AUTO %s", s_overlayMode == 0 ? "auto" : s_overlayMode == 1 ? "on" : "off",
             s_autoCycle ? "on" : "off");
  panel::oledLine(4, b, s_adjParam != ADJ_OFF);

  if (s_adj.isNominal()) {
    panel::oledLine(5, "timing: NOMINAL");
  } else {
    double dh = (s_adj.hfreq ? s_adj.hfreq : nominalHFreq(s_mode)) - nominalHFreq(s_mode);
    snprintf(b, sizeof(b), "dH%+.0f dV%+d P%+d,%+d", dh, s_adj.vlines, s_adj.hpos, s_adj.vpos);
    panel::oledLine(5, b);
  }

  if (s_keepUntil) {
    snprintf(b, sizeof(b), "KEEP? press OK  %2ds", (int) ((s_keepUntil - now() + 999) / 1000));
    panel::oledLine(6, b, true);
  } else if (s_armed >= 0) {
    snprintf(b, sizeof(b), "OK = go %s", MODES[s_armed].shortName);
    panel::oledLine(6, b, true);
  } else if (!expired(s_msgUntil)) {
    panel::oledLine(6, s_msg);
  } else {
    panel::oledLine(6, "");
  }

  panel::oledLine(7, s_adjParam != ADJ_OFF ? "<-  ->  OK=step ADJ" : "MODE <- -> OK ADJ OVL");
  panel::oledFlush();
}


// ------------------------------------------------------------------ mode control
static void rtcRestart(ModeId m, Adjust const & a)
{
  s_rtc.magic   = RTC_MAGIC;
  s_rtc.mode    = m;
  s_rtc.pattern = s_pattern;
  s_rtc.hfreq   = a.hfreq;
  s_rtc.vlines  = a.vlines;
  s_rtc.hpos    = a.hpos;
  s_rtc.vpos    = a.vpos;
  broadcast("Frame buffer allocation failed, restarting into %s", MODES[m].shortName);
  delay(50);
  ESP.restart();
}


static void applyNow()
{
  s_applyPending = false;
  if (!video::apply(s_mode, s_adj)) {
    // A fresh heap fixes fragmentation; only try that once per boot, and
    // never for the boot mode itself.
    if (s_noRestart || s_mode == MODE_CGA200)
      broadcast("WARNING: frame buffer smaller than the visible area");
    else
      rtcRestart(s_mode, s_adj);
  }
  redraw();
}


static void setMode(ModeId m, Adjust const & a, bool needKeep)
{
  s_mode = m;
  s_adj  = a;
  clampAdjust(m, s_adj);
  s_adjParam = ADJ_OFF;
  if (s_pattern >= patterns::count(m))
    s_pattern = 0;
  s_keepUntil = needKeep ? now() + CONFIRM_SECONDS * 1000UL : 0;
  s_lastCountdown = -1;
  touchOverlay();
  applyNow();
  broadcast("Mode %s  H %.1f Hz  V %.2f Hz%s", MODES[m].shortName, video::actualHFreq(),
            video::actualVFreq(), needKeep ? "  (press OK to keep)" : "");
}


static void goSafe(const char * reason)
{
  bool wasSafe = s_mode == MODE_CGA200 && s_adj.isNominal() && !s_keepUntil;
  s_armed = -1;
  setMode(MODE_CGA200, Adjust(), false);
  message(reason);
  if (!wasSafe) {
    beeper::revert();
    broadcast("SAFE: back to CGA nominal (%s)", reason);
  }
}


void armMode(ModeId m)
{
  if (m >= MODE_COUNT || !MODES[m].enabled) {
    message("mode disabled");
    broadcast("Mode %s is disabled in config.h", m < MODE_COUNT ? MODES[m].shortName : "?");
    return;
  }
  if (!unsafeMode(m)) {
    s_armed = -1;
    setMode(m, Adjust(), false);
    return;
  }
  if (m == s_mode)
    return;
  s_armed    = m;
  s_armUntil = now() + ARM_SECONDS * 1000UL;
  beeper::attention();
  broadcast("%s armed: press OK (or type 'ok') within %d s to switch", MODES[m].shortName, ARM_SECONDS);
  redraw();
}


static void nextMode()
{
  // cycle through enabled modes, starting after the current (or armed) one
  int from = s_armed >= 0 ? s_armed : s_mode;
  for (int i = 1; i <= MODE_COUNT; ++i) {
    int m = (from + i) % MODE_COUNT;
    if (!MODES[m].enabled)
      continue;
    if (m == s_mode) {        // came full circle: disarm
      s_armed = -1;
      redraw();
      return;
    }
    armMode((ModeId) m);
    return;
  }
}


// ------------------------------------------------------------------ adjust
static void scheduleApply()
{
  s_applyPending = true;
  s_applyAt      = now() + 150;      // let a held button settle first
  touchOverlay();
  s_oledDirty = true;
}


static bool adjustBlocked()
{
  if (s_keepUntil) {
    message("confirm mode first");
    return true;
  }
  return false;
}


static void adjustBy(int dir)
{
  if (adjustBlocked())
    return;
  double hn = nominalHFreq(s_mode);
  switch (s_adjParam) {
    case ADJ_HFREQ: {
      double h = (s_adj.hfreq ? s_adj.hfreq : hn) + dir * HFREQ_STEPS[s_stepIdx];
      s_adj.hfreq = fabs(h - hn) < 0.0005 ? 0 : h;
      break;
    }
    case ADJ_VLINES: s_adj.vlines += dir;                       break;
    case ADJ_HPOS:   s_adj.hpos   += dir * POS_STEPS[s_stepIdx]; break;
    case ADJ_VPOS:   s_adj.vpos   += dir;                       break;
    default: return;
  }
  Adjust before = s_adj;
  clampAdjust(s_mode, s_adj);
  if (before.hfreq != s_adj.hfreq || before.vlines != s_adj.vlines ||
      before.hpos != s_adj.hpos || before.vpos != s_adj.vpos)
    message("limit reached");
  scheduleApply();
}


void setHFreq(double hz)   { if (adjustBlocked()) return; s_adj.hfreq = hz; clampAdjust(s_mode, s_adj); scheduleApply(); }
void nudgeHFreq(double d)  { if (adjustBlocked()) return; s_adj.hfreq = (s_adj.hfreq ? s_adj.hfreq : nominalHFreq(s_mode)) + d; clampAdjust(s_mode, s_adj); scheduleApply(); }
void setVLines(int n)      { if (adjustBlocked()) return; s_adj.vlines = n; clampAdjust(s_mode, s_adj); scheduleApply(); }
void setHPos(int px)       { if (adjustBlocked()) return; s_adj.hpos = px;  clampAdjust(s_mode, s_adj); scheduleApply(); }
void setVPos(int n)        { if (adjustBlocked()) return; s_adj.vpos = n;   clampAdjust(s_mode, s_adj); scheduleApply(); }


// ------------------------------------------------------------------ profiles
static void key(char * out, const char * k) { snprintf(out, 12, "m%d_%s", (int) s_mode, k); }

static void saveProfile()
{
  char k[12];
  key(k, "hf"); s_prefs.putInt(k, (int) lround(s_adj.hfreq * 100.0));
  key(k, "vl"); s_prefs.putInt(k, s_adj.vlines);
  key(k, "hp"); s_prefs.putInt(k, s_adj.hpos);
  key(k, "vp"); s_prefs.putInt(k, s_adj.vpos);
  key(k, "ok"); s_prefs.putBool(k, true);
  message("profile saved");
  broadcast("Saved %s profile", MODES[s_mode].shortName);
  beeper::click();
}


static void recallProfile()
{
  if (adjustBlocked())
    return;
  char k[12];
  key(k, "ok");
  if (!s_prefs.getBool(k, false)) {
    message("no saved profile");
    return;
  }
  key(k, "hf"); s_adj.hfreq  = s_prefs.getInt(k, 0) / 100.0;
  key(k, "vl"); s_adj.vlines = s_prefs.getInt(k, 0);
  key(k, "hp"); s_adj.hpos   = s_prefs.getInt(k, 0);
  key(k, "vp"); s_adj.vpos   = s_prefs.getInt(k, 0);
  clampAdjust(s_mode, s_adj);
  message("profile loaded");
  broadcast("Loaded %s profile", MODES[s_mode].shortName);
  scheduleApply();
}


void clearProfile()
{
  char k[12];
  for (const char * n : { "hf", "vl", "hp", "vp", "ok" }) {
    key(k, n);
    s_prefs.remove(k);
  }
  message("profile cleared");
}


// ------------------------------------------------------------------ patterns
void selectPattern(int index)
{
  int n = patterns::count(s_mode);
  s_pattern = ((index % n) + n) % n;
  touchOverlay();
  redraw();
}


static void stepPattern(int dir)
{
  selectPattern(s_pattern + dir);
  if (s_autoCycle)
    s_nextCycle = now() + AUTO_CYCLE_MS;
}


void setOverlay(int m)
{
  s_overlayMode = m % 3;
  touchOverlay();
  redraw();
}


void setAutoCycle(bool on)
{
  s_autoCycle = on;
  s_nextCycle = now() + AUTO_CYCLE_MS;
  message(on ? "auto-cycle on" : "auto-cycle off");
}


// ------------------------------------------------------------------ commands
void command(Cmd c)
{
  // keys that stay active while a mode change waits for confirmation
  switch (c) {
    case Cmd::Safe:
      goSafe("SAFE pressed");
      return;
    case Cmd::DfltShort:
      if (s_mode != MODE_CGA200 || !s_adj.isNominal() || s_keepUntil || s_armed >= 0)
        goSafe("DFLT key");
      else
        stepPattern(+1);
      return;
    case Cmd::DfltLong:
      setAutoCycle(!s_autoCycle);
      return;
    case Cmd::Ok:
      if (s_keepUntil) {
        s_keepUntil = 0;
        message("mode kept");
        beeper::click();
        broadcast("%s kept", MODES[s_mode].shortName);
        redraw();
      } else if (s_armed >= 0) {
        ModeId m = (ModeId) s_armed;
        s_armed = -1;
        setMode(m, Adjust(), true);
        beeper::attention();
      } else if (s_adjParam != ADJ_OFF) {
        s_stepIdx = (s_stepIdx + 1) % 3;
        s_oledDirty = true;
      }
      return;
    default:
      break;
  }

  if (s_keepUntil && c != Cmd::ModeCGA && c != Cmd::ModeNext) {
    message("press OK or SAFE");
    return;
  }

  switch (c) {
    case Cmd::ModeNext:    nextMode();                 break;
    case Cmd::ModeCGA:     s_armed = -1; setMode(MODE_CGA200, Adjust(), false); break;
    case Cmd::ArmEGA:      armMode(MODE_EGA350);       break;
    case Cmd::ArmMDA:      armMode(MODE_MDA350);       break;

    case Cmd::PatPrev:
      if (s_adjParam != ADJ_OFF) adjustBy(-1); else stepPattern(-1);
      break;
    case Cmd::PatNext:
      if (s_adjParam != ADJ_OFF) adjustBy(+1); else stepPattern(+1);
      break;
    case Cmd::AdjInc:
      if (s_adjParam != ADJ_OFF) adjustBy(+1); else stepPattern(+1);
      break;
    case Cmd::AdjDec:
      if (s_adjParam != ADJ_OFF) adjustBy(-1); else stepPattern(-1);
      break;

    case Cmd::AdjParam:
      s_adjParam = (s_adjParam + 1) % ADJ_COUNT;
      touchOverlay();
      if (overlayWanted()) drawOverlay();
      s_oledDirty = true;
      break;
    case Cmd::AdjExit:
      s_adjParam = ADJ_OFF;
      s_oledDirty = true;
      break;
    case Cmd::AdjStep:
      s_stepIdx = (s_stepIdx + 1) % 3;
      s_oledDirty = true;
      break;

    case Cmd::Overlay:     setOverlay(s_overlayMode + 1); break;
    case Cmd::ResetTiming:
      s_adj = Adjust();
      message("timing reset");
      scheduleApply();
      break;
    case Cmd::Save:        saveProfile();              break;
    case Cmd::Recall:      recallProfile();            break;
    case Cmd::AutoToggle:  setAutoCycle(!s_autoCycle); break;
    default: break;
  }
}


// ------------------------------------------------------------------ lifecycle
void begin()
{
  s_prefs.begin("crttester", false);

  ModeId bootMode = MODE_CGA200;
  Adjust bootAdj;
  bool   resumed  = false;

  if (esp_reset_reason() == ESP_RST_SW && s_rtc.magic == RTC_MAGIC && s_rtc.mode < MODE_COUNT) {
    bootMode       = (ModeId) s_rtc.mode;
    bootAdj.hfreq  = s_rtc.hfreq;
    bootAdj.vlines = s_rtc.vlines;
    bootAdj.hpos   = s_rtc.hpos;
    bootAdj.vpos   = s_rtc.vpos;
    s_pattern      = s_rtc.pattern;
    resumed        = true;
    s_noRestart    = true;
  }
  s_rtc.magic = 0;

  setMode(bootMode, bootAdj, resumed && unsafeMode(bootMode));

#if AUTO_CYCLE_IF_NO_INPUT
  if (!panel::hasButtons() && !inputs::hasKeyboard())
    setAutoCycle(true);
#endif
  s_msgUntil = 0;
}


void update()
{
  // armed mode times out
  if (s_armed >= 0 && expired(s_armUntil)) {
    s_armed = -1;
    message("switch cancelled");
    redraw();
  }

  // unconfirmed mode reverts
  if (s_keepUntil) {
    if (expired(s_keepUntil)) {
      s_keepUntil = 0;
      goSafe("not confirmed");
    } else {
      int secs = (int) ((s_keepUntil - now() + 999) / 1000);
      if (secs != s_lastCountdown) {
        s_lastCountdown = secs;
        drawPrompt();
        s_oledDirty = true;
        if (secs <= 3)
          beeper::warn();
      }
    }
  }

  // deferred timing change from the adjust controls
  if (s_applyPending && expired(s_applyAt))
    applyNow();

  // overlay auto-hide
  if (s_overlayShown && !overlayWanted()) {
    redraw();
  }

  // pattern auto-cycle
  if (s_autoCycle && s_armed < 0 && !s_keepUntil && expired(s_nextCycle)) {
    s_nextCycle = now() + AUTO_CYCLE_MS;
    selectPattern(s_pattern + 1);
  }

  // OLED: message expiry and redraws
  static uint32_t lastOled = 0;
  if (s_oledDirty || (now() - lastOled > 500)) {
    s_oledDirty = false;
    lastOled = now();
    updateOled();
  }
}


// ------------------------------------------------------------------ console info
ModeId mode()     { return s_mode; }
bool adjusting()  { return s_adjParam != ADJ_OFF; }


void printStatus(Print & out)
{
  auto const & t = video::currentTimings();
  out.printf("Mode     : %s (%s)%s\r\n", MODES[s_mode].name, MODES[s_mode].shortName,
             s_keepUntil ? "  ** waiting for OK **" : "");
  out.printf("H freq   : %.3f Hz actual (%.3f requested, %.3f nominal)  HSYNC %c\r\n",
             video::actualHFreq(), video::requestedHFreq(), nominalHFreq(s_mode), t.HSyncLogic);
  out.printf("V freq   : %.3f Hz  VSYNC %c\r\n", video::actualVFreq(), t.VSyncLogic);
  out.printf("Adjust   : hfreq=%s vlines=%+d hpos=%+d vpos=%+d\r\n",
             s_adj.hfreq ? String(s_adj.hfreq, 3).c_str() : "nominal", s_adj.vlines, s_adj.hpos, s_adj.vpos);
  out.printf("Pattern  : %d/%d %s\r\n", s_pattern + 1, patterns::count(s_mode), patterns::name(s_mode, s_pattern));
  out.printf("Overlay  : %s   Auto-cycle: %s\r\n",
             s_overlayMode == 0 ? "auto" : s_overlayMode == 1 ? "on" : "off", s_autoCycle ? "on" : "off");
  out.printf("Panel    : OLED %s, buttons %s, keyboard %s\r\n",
             panel::hasOled() ? "yes" : "no",
             panel::hasButtons() ? String("0x" + String(panel::buttonAddress(), HEX)).c_str() : "no",
             inputs::hasKeyboard() ? "yes" : "no");
}


void printTimings(Print & out)
{
  auto const & t = video::currentTimings();
  int ht = htotal(t), vt = vtotal(t);
  out.printf("Modeline : \"%s\" %.6f  %d %d %d %d  %d %d %d %d  %cHSync %cVSync\r\n",
             t.label, t.frequency / 1e6,
             t.HVisibleArea, t.HVisibleArea + t.HFrontPorch, t.HVisibleArea + t.HFrontPorch + t.HSyncPulse, ht,
             t.VVisibleArea, t.VVisibleArea + t.VFrontPorch, t.VVisibleArea + t.VFrontPorch + t.VSyncPulse, vt,
             t.HSyncLogic, t.VSyncLogic);
  double pc = video::actualPixelClockHz();
  out.printf("Dot clock: %d Hz requested, %.1f Hz from APLL (%+.1f ppm)\r\n",
             t.frequency, pc, (pc - t.frequency) / t.frequency * 1e6);
  out.printf("Line     : %d dots = %.3f us, sync %.3f us, back porch %.3f us\r\n",
             ht, ht / pc * 1e6, t.HSyncPulse / pc * 1e6, t.HBackPorch / pc * 1e6);
  out.printf("Frame    : %d lines = %.3f ms, sync %d lines\r\n",
             vt, vt * ht / pc * 1e3, t.VSyncPulse);
  out.println("Note     : frequencies assume an exact 40 MHz crystal; confirm on a scope.");
}


void printPatterns(Print & out)
{
  for (int i = 0; i < patterns::count(s_mode); ++i)
    out.printf("  %2d  %s%s\r\n", i + 1, patterns::name(s_mode, i), i == s_pattern ? "  <" : "");
}


void prepareReboot()
{
  s_rtc.magic = 0;
}

}  // namespace app
