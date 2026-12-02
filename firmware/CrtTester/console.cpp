// =============================================================================
//  Serial console
// =============================================================================
//
//  Line-based commands at 115200 8N1 on the programming header (UART0) and on
//  the RS232 connector (UART2). Useful when the monitor does not sync and you
//  cannot see anything on it. Type "help".
//
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "console.h"
#include "app.h"
#include "panel.h"
#include "patterns.h"

#define STR_(x) #x
#define STR(x)  STR_(x)

namespace console {

struct Port {
  Stream * s;
  char     buf[80];
  int      len;
};

static Port s_ports[2];
static int  s_portCount = 0;


static void help(Print & o)
{
  o.println(F(FW_NAME " " FW_VERSION " - commands"));
  o.println(F("  status                 show mode, frequencies, adjustments"));
  o.println(F("  timings                show the programmed modeline and APLL clock"));
  o.println(F("  mode cga|ega|mda       cga switches now; ega/mda are armed, then 'ok'"));
  o.println(F("  ok                     switch to armed mode / keep the new mode"));
  o.println(F("  safe                   back to CGA nominal immediately"));
  o.println(F("  pat <n>|next|prev|list|<name>   select a test pattern"));
  o.println(F("  hfreq <Hz>|+<d>|-<d>|nominal    horizontal frequency (limited to +/-" STR(ADJ_HFREQ_LIMIT_PCT) "%)"));
  o.println(F("  vlines <n>             add/remove lines per frame (vertical rate)"));
  o.println(F("  hpos <px>  vpos <n>    picture position"));
  o.println(F("  reset                  drop all adjustments"));
  o.println(F("  save | recall | clear  per-mode profile in flash"));
  o.println(F("  overlay auto|on|off    on-screen status box"));
  o.println(F("  auto on|off            pattern auto-cycle"));
  o.println(F("  i2c                    scan the panel I2C bus"));
  o.println(F("  reboot"));
}


static bool isNumber(const char * s)
{
  if (*s == '+' || *s == '-') ++s;
  if (!*s) return false;
  for (; *s; ++s)
    if (!isdigit((unsigned char) *s) && *s != '.')
      return false;
  return true;
}


static void execute(char * line, Print & o)
{
  char * cmd = strtok(line, " \t");
  if (!cmd)
    return;
  char * arg = strtok(nullptr, " \t");
  for (char * p = cmd; *p; ++p) *p = tolower(*p);

  if (!strcmp(cmd, "help") || !strcmp(cmd, "?")) {
    help(o);
  } else if (!strcmp(cmd, "status")) {
    app::printStatus(o);
  } else if (!strcmp(cmd, "timings")) {
    app::printTimings(o);
  } else if (!strcmp(cmd, "mode")) {
    if (!arg)                         o.println("mode cga|ega|mda");
    else if (!strcasecmp(arg, "cga")) app::command(Cmd::ModeCGA);
    else if (!strcasecmp(arg, "ega")) app::armMode(MODE_EGA350);
    else if (!strcasecmp(arg, "mda")) app::armMode(MODE_MDA350);
    else                              o.println("unknown mode");
  } else if (!strcmp(cmd, "ok") || !strcmp(cmd, "keep")) {
    app::command(Cmd::Ok);
  } else if (!strcmp(cmd, "safe")) {
    app::command(Cmd::Safe);
  } else if (!strcmp(cmd, "pat") || !strcmp(cmd, "pattern")) {
    if (!arg || !strcasecmp(arg, "list")) {
      app::printPatterns(o);
    } else if (!strcasecmp(arg, "next")) {
      app::command(Cmd::PatNext);
    } else if (!strcasecmp(arg, "prev")) {
      app::command(Cmd::PatPrev);
    } else if (isNumber(arg)) {
      app::selectPattern(atoi(arg) - 1);
    } else {
      // allow multi-word names: join the rest of the line
      char name[40];
      strlcpy(name, arg, sizeof(name));
      for (char * w; (w = strtok(nullptr, " \t")); ) {
        strlcat(name, " ", sizeof(name));
        strlcat(name, w, sizeof(name));
      }
      int i = patterns::find(app::mode(), name);
      if (i < 0) o.println("no such pattern (try 'pat list')");
      else       app::selectPattern(i);
    }
  } else if (!strcmp(cmd, "hfreq")) {
    if (!arg)                              o.println("hfreq <Hz>|+<d>|-<d>|nominal");
    else if (!strcasecmp(arg, "nominal"))  app::setHFreq(0);
    else if (arg[0] == '+' || arg[0] == '-') app::nudgeHFreq(atof(arg));
    else                                   app::setHFreq(atof(arg));
    app::printStatus(o);
  } else if (!strcmp(cmd, "vlines") && arg) {
    app::setVLines(atoi(arg));
  } else if (!strcmp(cmd, "hpos") && arg) {
    app::setHPos(atoi(arg));
  } else if (!strcmp(cmd, "vpos") && arg) {
    app::setVPos(atoi(arg));
  } else if (!strcmp(cmd, "reset")) {
    app::command(Cmd::ResetTiming);
  } else if (!strcmp(cmd, "save")) {
    app::command(Cmd::Save);
  } else if (!strcmp(cmd, "recall") || !strcmp(cmd, "load")) {
    app::command(Cmd::Recall);
  } else if (!strcmp(cmd, "clear")) {
    app::clearProfile();
  } else if (!strcmp(cmd, "overlay") && arg) {
    app::setOverlay(!strcasecmp(arg, "on") ? 1 : !strcasecmp(arg, "off") ? 2 : 0);
  } else if (!strcmp(cmd, "auto") && arg) {
    app::setAutoCycle(!strcasecmp(arg, "on"));
  } else if (!strcmp(cmd, "i2c")) {
    panel::scan(o);
  } else if (!strcmp(cmd, "reboot")) {
    app::prepareReboot();
    o.println("rebooting (CGA nominal)");
    delay(50);
    ESP.restart();
  } else {
    o.println("unknown command - type 'help'");
  }
}


void begin()
{
  s_ports[s_portCount++] = { &Serial, {0}, 0 };
#if ENABLE_RS232_CONSOLE
  Serial2.begin(CONSOLE_BAUD, SERIAL_8N1, PIN_RS232_RX, PIN_RS232_TX);
  s_ports[s_portCount++] = { &Serial2, {0}, 0 };
#endif
  for (int i = 0; i < s_portCount; ++i) {
    s_ports[i].s->println();
    s_ports[i].s->println(F(FW_NAME " " FW_VERSION "  - type 'help'"));
  }
}


void update()
{
  for (int i = 0; i < s_portCount; ++i) {
    Port & p = s_ports[i];
    while (p.s->available()) {
      char c = p.s->read();
      if (c == '\r' || c == '\n') {
        if (p.len) {
          p.buf[p.len] = 0;
          p.s->println();
          execute(p.buf, *p.s);
          p.len = 0;
        }
        p.s->print("> ");
      } else if ((c == 8 || c == 127) && p.len) {
        --p.len;
        p.s->print("\b \b");
      } else if (isprint((unsigned char) c) && p.len < (int) sizeof(p.buf) - 1) {
        p.buf[p.len++] = c;
        p.s->write(c);          // echo
      }
    }
  }
}

}  // namespace console
