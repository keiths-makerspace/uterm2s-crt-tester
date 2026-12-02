// =============================================================================
//  Inputs: PCF8574 button panel, on-board DFLT key, PS/2 keyboard
// =============================================================================
#include "fabgl.h"
#include "config.h"
#include "inputs.h"
#include "panel.h"
#include "app.h"

namespace inputs {

static fabgl::PS2Controller s_ps2;
static bool s_keyboard = false;

// Button behaviour ----------------------------------------------------------
//   onPress  : fired when the button goes down (and on auto-repeat if enabled)
//   onShort  : fired on release if the press was shorter than LONG_MS
//   onLong   : fired once when held for LONG_MS
static constexpr uint32_t SAMPLE_MS  = 10;
static constexpr uint8_t  DEBOUNCE   = 3;      // samples
static constexpr uint32_t LONG_MS    = 800;
static constexpr uint32_t REPEAT_DLY = 450;
static constexpr uint32_t REPEAT_MS  = 120;

struct ButtonDef {
  int8_t bit;          // PCF8574 bit, or -1 for the DFLT key
  Cmd    onPress;
  Cmd    onShort;
  Cmd    onLong;
  bool   repeat;
};

static const ButtonDef BUTTONS[] = {
  { BTN_BIT_MODE, Cmd::ModeNext, Cmd::None,      Cmd::None,        false },
  { BTN_BIT_PREV, Cmd::PatPrev,  Cmd::None,      Cmd::None,        true  },
  { BTN_BIT_NEXT, Cmd::PatNext,  Cmd::None,      Cmd::None,        true  },
  { BTN_BIT_OK,   Cmd::Ok,       Cmd::None,      Cmd::None,        false },
  { BTN_BIT_ADJ,  Cmd::None,     Cmd::AdjParam,  Cmd::AdjExit,     false },
  { BTN_BIT_OVL,  Cmd::None,     Cmd::Overlay,   Cmd::ResetTiming, false },
  { BTN_BIT_SAVE, Cmd::None,     Cmd::Save,      Cmd::Recall,      false },
  { BTN_BIT_SAFE, Cmd::Safe,     Cmd::None,      Cmd::None,        false },
  { -1,           Cmd::None,     Cmd::DfltShort, Cmd::DfltLong,    false },
};
static constexpr int NBUTTONS = sizeof(BUTTONS) / sizeof(BUTTONS[0]);

struct ButtonState {
  bool     down = false;     // debounced state
  uint8_t  cnt  = 0;         // consecutive samples disagreeing with `down`
  uint32_t downAt = 0;
  uint32_t nextRepeat = 0;
  bool     longFired = false;
};
static ButtonState s_state[NBUTTONS];
static uint32_t    s_nextSample = 0;


void begin()
{
  pinMode(PIN_DFLT_KEY, DFLT_ACTIVE_LEVEL == HIGH ? INPUT_PULLDOWN : INPUT_PULLUP);

#if USE_PS2_KEYBOARD
  // keyboard port only: the mouse port's GPIOs are the I2C bus
  s_ps2.begin(fabgl::PS2Preset::KeyboardPort0, fabgl::KbdMode::CreateVirtualKeysQueue);
  s_keyboard = s_ps2.keyboard() && s_ps2.keyboard()->isKeyboardAvailable();
#endif
}


bool hasKeyboard() { return s_keyboard; }


static void sampleButtons(uint32_t now)
{
  uint8_t pressed = 0;
  bool pcfOk = panel::readButtons(&pressed);
  bool dflt  = digitalRead(PIN_DFLT_KEY) == DFLT_ACTIVE_LEVEL;

  for (int i = 0; i < NBUTTONS; ++i) {
    auto const & d = BUTTONS[i];
    auto & s = s_state[i];
    bool raw;
    if (d.bit < 0)
      raw = dflt;
    else if (pcfOk)
      raw = (pressed >> d.bit) & 1;
    else
      raw = false;

    if (raw != s.down) {
      if (++s.cnt < DEBOUNCE)
        continue;
      s.cnt  = 0;
      s.down = raw;
      if (raw) {
        s.downAt     = now;
        s.nextRepeat = now + REPEAT_DLY;
        s.longFired  = false;
        if (d.onPress != Cmd::None)
          app::command(d.onPress);
      } else {
        if (!s.longFired && d.onShort != Cmd::None)
          app::command(d.onShort);
      }
    } else {
      s.cnt = 0;
      if (s.down) {
        if (d.onLong != Cmd::None && !s.longFired && now - s.downAt >= LONG_MS) {
          s.longFired = true;
          app::command(d.onLong);
        }
        if (d.repeat && (int32_t) (now - s.nextRepeat) >= 0) {
          s.nextRepeat = now + REPEAT_MS;
          app::command(d.onPress);
        }
      }
    }
  }
}


static void pollKeyboard()
{
#if USE_PS2_KEYBOARD
  auto kb = s_ps2.keyboard();
  if (!kb)
    return;
  if (!s_keyboard && kb->isKeyboardAvailable())
    s_keyboard = true;
  while (kb->virtualKeyAvailable()) {
    bool down = false;
    auto vk = kb->getNextVirtualKey(&down, 0);
    if (!down)
      continue;
    Cmd c = Cmd::None;
    switch (vk) {
      case fabgl::VK_F1:        c = Cmd::ModeCGA;     break;
      case fabgl::VK_F2:        c = Cmd::ArmEGA;      break;
      case fabgl::VK_F3:        c = Cmd::ArmMDA;      break;
      case fabgl::VK_m:
      case fabgl::VK_M:         c = Cmd::ModeNext;    break;
      case fabgl::VK_RETURN:
      case fabgl::VK_KP_ENTER:  c = Cmd::Ok;          break;
      case fabgl::VK_LEFT:
      case fabgl::VK_KP_LEFT:
      case fabgl::VK_PAGEUP:
      case fabgl::VK_BACKSPACE: c = Cmd::PatPrev;     break;
      case fabgl::VK_RIGHT:
      case fabgl::VK_KP_RIGHT:
      case fabgl::VK_PAGEDOWN:
      case fabgl::VK_SPACE:     c = Cmd::PatNext;     break;
      case fabgl::VK_UP:
      case fabgl::VK_KP_UP:     c = Cmd::AdjInc;      break;
      case fabgl::VK_DOWN:
      case fabgl::VK_KP_DOWN:   c = Cmd::AdjDec;      break;
      case fabgl::VK_a:
      case fabgl::VK_A:         c = Cmd::AdjParam;    break;
      case fabgl::VK_x:
      case fabgl::VK_X:         c = Cmd::AdjExit;     break;
      case fabgl::VK_t:
      case fabgl::VK_T:         c = Cmd::AdjStep;     break;
      case fabgl::VK_o:
      case fabgl::VK_O:         c = Cmd::Overlay;     break;
      case fabgl::VK_r:
      case fabgl::VK_R:         c = Cmd::ResetTiming; break;
      case fabgl::VK_s:
      case fabgl::VK_S:         c = Cmd::Save;        break;
      case fabgl::VK_l:
      case fabgl::VK_L:         c = Cmd::Recall;      break;
      case fabgl::VK_c:
      case fabgl::VK_C:         c = Cmd::AutoToggle;  break;
      case fabgl::VK_ESCAPE:    c = Cmd::Safe;        break;
      default: break;
    }
    if (c != Cmd::None)
      app::command(c);
  }
#endif
}


void update()
{
  uint32_t now = millis();
  if ((int32_t) (now - s_nextSample) >= 0) {
    s_nextSample = now + SAMPLE_MS;
    sampleButtons(now);
  }
  pollKeyboard();
}

}  // namespace inputs
