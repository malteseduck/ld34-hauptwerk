// Runs console_midi.ino against a model of the boards and checks the MIDI that comes out.
// From the repo root (Linux, macOS or WSL):
//   g++ -std=c++17 -Wall -Iconsole_midi/sim console_midi/sim/sim.cpp -o /tmp/ld34sim && /tmp/ld34sim
// SIMLOG=1 also prints the firmware's serial output. This checks the logic only: not the
// timing, the wiring or the real chips.
#include <set>
#include "Arduino.h"
#include "../console_midi.ino"

uint32_t g_us = 0;
unsigned char g_eeprom[4096];
SerialMock Serial;
MidiMock usbMIDI;

static int mode_[64], out_[64];
static std::set<std::pair<int, int>> contacts;   // (drive pin, T index) closed
static bool sw_[64];                             // shift-register inputs closed
static int chips = SR_CHIPS, bitPos = 0, adc[64];
static bool latched[64];

uint32_t* portControlRegister(uint8_t) { static uint32_t r; return &r; }
void pinMode(uint8_t p, int m) { mode_[p] = m; }
void digitalWrite(uint8_t p, int v) {
  if (p == SR_LOAD && !v) { memcpy(latched, sw_, sizeof latched); bitPos = 0; }
  if (p == SR_CLK && v && !out_[p]) bitPos++;
  out_[p] = v;
}
int digitalRead(uint8_t p) {
  if (p == SR_DATA) {
    int c = bitPos / 8, k = 7 - bitPos % 8;      // H first
    return c < chips ? !latched[c * 8 + k] : 0;
  }
  if (p < 8) for (auto& x : contacts)
    if (x.second == p && mode_[x.first] == OUTPUT && !out_[x.first]) return LOW;
  return mode_[p] == INPUT_PULLDOWN ? LOW : HIGH;
}
int analogRead(uint8_t p) { return adc[p]; }

static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)

static void run(int ms) { for (int i = 0; i < ms; i++) { g_us += 1000; loop(); } }
static void cmd(const char* s) { Serial.in += s; Serial.in += '\n'; run(2); }
static std::vector<Msg> take() { auto v = usbMIDI.log; usbMIDI.log.clear(); return v; }
static void expectOne(int type, int a, int ch, const char* what) {
  auto v = take();
  CHECK(v.size() == 1 && v[0].type == type && v[0].a == a && v[0].ch == ch,
        "%s: wanted type %d note %d ch %d, got %zu msgs (first %d %d ch %d)", what, type, a, ch, v.size(),
        v.empty() ? -1 : v[0].type, v.empty() ? -1 : v[0].a, v.empty() ? -1 : v[0].ch);
}
static void tap(int drive, int t, int note, int ch, const char* what) {
  contacts.insert({drive, t}); run(20); expectOne(1, note, ch, what);
  contacts.erase({drive, t});  run(20); expectOne(0, note, ch, what);
}

int main() {
  // start-up with a key, a piston and nothing else held: no MIDI
  contacts.insert({BR_PIN[0][0], 0}); sw_[3] = true;
  setup(); run(30);
  CHECK(take().empty(), "held controls at start-up must send nothing");
  contacts.clear(); sw_[3] = false; run(20); take();

  for (int m = 0; m < 3; m++) for (int k = 0; k < 61; k++) tap(BR_PIN[m][k / 8], k % 8, 36 + k, m + 1, "manual key");
  contacts.insert({BR_PIN[0][7], 5}); run(20);
  CHECK(take().empty(), "positions above key 61 are ignored");
  contacts.clear(); run(20); take();

  for (int c = 0; c < 4; c++) for (int t = 0; t < 8; t++)
    tap(PED_PIN[c], t, 36 + c * 8 + 7 - t, 4, "pedal, built-in order");

  for (int i = 0; i < 48; i++) {
    sw_[i] = true;  run(20); expectOne(1, 36 + i, 5, "piston on");
    sw_[i] = false; run(20); expectOne(0, 36 + i, 5, "piston off");
  }

  contacts.insert({BR_PIN[1][0], 0}); run(3); contacts.clear(); run(20);
  CHECK(take().empty(), "a 3 ms glitch is debounced away");

  chips = 0; run(30); CHECK(take().empty(), "no chips fitted: no notes");
  chips = 2; run(30); CHECK(take().empty(), "two chips fitted: no phantom notes");
  sw_[9] = true; run(20); expectOne(1, 45, 5, "two chips fitted, U2-B");
  sw_[9] = false; run(20); take(); chips = SR_CHIPS; run(20); take();

  // shoes: off until calibrated; one runs forwards, one backwards, one unwired
  adc[14] = 100; adc[15] = 900; adc[16] = 500; run(200);
  CHECK(take().empty(), "uncalibrated shoes send nothing");
  cmd("c"); adc[14] = 800; adc[15] = 200; adc[16] = 520; run(300); cmd("c");
  CHECK(cfg.shoe[0].on && cfg.shoe[1].on && !cfg.shoe[2].on, "only shoes that moved switch on");
  run(100);
  auto at = [&](int cc) { int v = -1; for (auto& x : usbMIDI.log) if (x.type == 2 && x.a == cc && x.ch == 6) v = x.b; return v; };
  CHECK(at(1) == 127 && at(2) == 127, "toe = 127 either way round (got %d %d)", at(1), at(2));
  CHECK(at(3) == -1, "unmoved shoe stays silent");
  take(); adc[14] = 100; adc[15] = 900; run(200);
  CHECK(at(1) == 0 && at(2) == 0, "heel = 0 (got %d %d)", at(1), at(2));
  take(); adc[14] = 450; run(200); CHECK(at(1) >= 61 && at(1) <= 66, "half way is about 64 (got %d)", at(1));
  take(); adc[14] = 452; run(200); CHECK(take().empty(), "2 ADC steps of jitter send nothing");
  cmd("a"); run(10); CHECK(at(1) >= 0 && at(2) == 0, "'a' resends"); take();

  // learn a reversed pedal order, then check it survives a restart
  cmd("p");
  for (int i = 0; i < 32; i++) {
    int raw = 31 - i;
    contacts.insert({PED_PIN[raw / 8], raw % 8}); run(20);
    contacts.clear(); run(20);
  }
  take(); CHECK(!learning, "learning ends after 32");
  tap(PED_PIN[3], 7, 36, 4, "learnt lowest pedal");
  memset(&cfg, 0, sizeof cfg); load();
  CHECK(cfg.ped[31] == 0 && cfg.ped[0] == 31 && cfg.shoe[0].on, "settings survive a restart");
  cmd("p"); contacts.insert({PED_PIN[0], 0}); run(20); contacts.clear(); run(20); cmd("p"); take();
  CHECK(cfg.ped[0] == 31, "cancelled learning keeps the saved order");
  cmd("p"); contacts.insert({PED_PIN[1], 1}); run(20); contacts.clear(); run(20); cmd("x3"); cmd("p"); take();
  load(); CHECK(cfg.ped[9] == 22 && cfg.ped[0] == 31, "a save during learning keeps the pedal order");
  g_eeprom[6] ^= 0xFF; load();
  CHECK(!memcmp(cfg.ped, PED_DEFAULT, 32) && !cfg.shoe[0].on, "damaged settings fall back to built-in");

  shortTest(); run(10);
  CHECK(take().empty(), "short test sends no MIDI");
  tap(BR_PIN[0][0], 0, 36, 1, "keys still work after the short test");

  printf("%d checks, %d failed\n", checks, fails);
  return fails != 0;
}
