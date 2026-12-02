// =============================================================================
//  Non-blocking beeps (LEDC square wave into the uTerm2-S speaker amplifier)
// =============================================================================
#include "config.h"
#include "beeper.h"

namespace beeper {

static constexpr int CH = 0;

struct Tone { uint16_t hz, ms; };
static Tone     s_q[6];
static int      s_head = 0, s_count = 0;
static uint32_t s_until = 0;
static bool     s_playing = false;


void begin()
{
#if ENABLE_BEEP
  ledcSetup(CH, 1000, 8);
  ledcAttachPin(PIN_SPEAKER, CH);
  ledcWriteTone(CH, 0);
#endif
}


void tone(uint16_t hz, uint16_t ms)
{
#if ENABLE_BEEP
  if (s_count < 6) {
    s_q[(s_head + s_count) % 6] = { hz, ms };
    ++s_count;
  }
#endif
}


void update()
{
#if ENABLE_BEEP
  uint32_t now = millis();
  if (s_playing && (int32_t) (now - s_until) < 0)
    return;
  if (s_count == 0) {
    if (s_playing) {
      ledcWriteTone(CH, 0);
      s_playing = false;
    }
    return;
  }
  Tone t = s_q[s_head];
  s_head = (s_head + 1) % 6;
  --s_count;
  ledcWriteTone(CH, t.hz);     // hz 0 = silence (used for gaps)
  s_until   = now + t.ms;
  s_playing = true;
#endif
}


void click()     { tone(2400, 15); }
void attention() { tone(880, 80); tone(0, 40); tone(1320, 120); }
void warn()      { tone(1760, 60); }
void revert()    { tone(440, 350); }

}  // namespace beeper
