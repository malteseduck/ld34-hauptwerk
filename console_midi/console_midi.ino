// LD-34 console firmware (DRAFT): three manuals, pedalboard, pistons and toe studs,
// expression shoes -> USB MIDI. Teensy 4.1, for the soldered boards in build-guide.html.
//
// BUILD:  arduino-cli compile --fqbn teensy:avr:teensy41:usb=serialmidi console_midi
// CHECK ON A PC (no Teensy):  see console_midi/sim/sim.cpp
//
// MIDI:  Great ch 1, Swell ch 2, Man III ch 3, Pedal ch 4 (all from note 36),
//        pistons and toe studs ch 5 (note 36 + input number),
//        expression CC 1, 2, 3 on ch 6.
//
// SERIAL COMMANDS (type, then Enter):
//   h = what is held now          v = print every event on/off     m = MIDI on/off
//   i = settings and inputs       b = short test (keys, pedals, pistons UP)
//   c = calibrate shoes: put every shoe at HEEL, send c, rock each to TOE, send c again
//   x1 / x2 / x3 = switch a shoe off               a = resend the shoe positions
//   p = learn the pedal order: send p, press all 32 from low C to top G (p again cancels)
//   z = forget the saved calibration and pedal order          ? = help

#include <Arduino.h>
#include <EEPROM.h>

// ============================== PIN MAP (edit here) ==============================
// BENCH  = ran on the breadboard with this pin (breadboard_midi, 2026-12-10)
// DESIGN = chosen in build-guide.html, never run on hardware
// GUESS  = assumption about the console that nobody has measured
//
// Signal                         Teensy pin(s)                               Status
const uint8_t T_PIN[8]        = {0, 1, 2, 3, 4, 5, 6, 7};                 // BENCH  T0..T7 + pedal rows
const uint8_t BR_PIN[3][8]    = {{8, 9, 10, 11, 12, 17, 18, 19},           // BENCH  Man I   (Great)
                                 {20, 21, 22, 23, 24, 25, 26, 27},         // BENCH  Man II  (Swell)
                                 {28, 29, 30, 31, 32, 33, 34, 35}};        // DESIGN Man III (no keyboard yet)
const uint8_t PED_PIN[4]      = {36, 39, 40, 41};                          // BENCH  pedal columns C1..C4
const uint8_t SR_LOAD         = 13;                                        // DESIGN 74HC165 pin 1
const uint8_t SR_CLK          = 37;                                        // DESIGN 74HC165 pin 2
const uint8_t SR_DATA         = 38;                                        // DESIGN U1 pin 9
const uint8_t EXP_PIN[3]      = {14, 15, 16};                              // DESIGN shoe wipers A0..A2
const uint8_t EXP_CC[3]       = {1, 2, 3};                                 // DESIGN
const uint8_t SR_CHIPS        = 6;                                         // DESIGN 48 inputs for 44

// Which chip pair serves which switches. Only used for printing: every input sends its
// own note (36 + input), and Hauptwerk learns which button it is.
const char* CHIP_USE[SR_CHIPS] = {"Swell pistons", "Swell pistons", "Great pistons",   // GUESS until
                                  "Great pistons", "toe studs", "toe studs"};         // board C is wired

// Pedal order, indexed [column][row] = pedal 0..31 (0 = low C). BENCH on the breadboard;
// GUESS for the soldered boards (the four column wires' order was not recorded). 'p' relearns.
const uint8_t PED_DEFAULT[32] = { 7,  6,  5,  4,  3,  2,  1,  0,
                                 15, 14, 13, 12, 11, 10,  9,  8,
                                 23, 22, 21, 20, 19, 18, 17, 16,
                                 31, 30, 29, 28, 27, 26, 25, 24};

// Expression shoes start switched OFF, so an unwired pin cannot send noise. 'c' switches
// on each shoe that moves. (GUESS: shoes are pots; their plugs have not been metered.)
// ==================================================================================

constexpr uint8_t BASE_NOTE = 36, VELOCITY = 100;
constexpr uint8_t CH_PEDAL = 4, CH_STOPS = 5, CH_EXPR = 6;
constexpr uint8_t DEBOUNCE_MS = 5;
constexpr uint32_t SETTLE_US = 10;       // raise if pedals ghost over the long cable
constexpr uint32_t SR_HALF_US = 2;
constexpr int EXP_MIN_SPAN = 100;        // smallest ADC travel that counts as a moved shoe
constexpr uint8_t NSR = SR_CHIPS * 8;
constexpr uint8_t PEDAL = 3;             // division number of the pedalboard

// ---------- saved settings ----------
struct Shoe { uint16_t heel, toe; uint8_t on; };
struct Saved { uint32_t magic; uint8_t ped[32]; Shoe shoe[3]; uint16_t sum; };
constexpr uint32_t MAGIC = 0x4C443341;   // "LD3A"
Saved cfg;

uint16_t checksum(const Saved& s) {
  const uint8_t* p = (const uint8_t*)&s;
  uint16_t a = 0;
  for (size_t i = 0; i < offsetof(Saved, sum); i++) a = a * 31 + p[i];
  return a;
}
void defaults() {
  memset(&cfg, 0, sizeof cfg);
  cfg.magic = MAGIC;
  memcpy(cfg.ped, PED_DEFAULT, 32);
  for (int i = 0; i < 3; i++) cfg.shoe[i] = {0, 1023, 0};
}
void save() { cfg.sum = checksum(cfg); EEPROM.put(0, cfg); }
void load() {
  EEPROM.get(0, cfg);
  if (cfg.magic != MAGIC || cfg.sum != checksum(cfg)) defaults();
}

// ---------- state ----------
bool state[4][64];                       // debounced, true = down
uint8_t cnt[4][64];
bool srState[NSR];
uint8_t srCnt[NSR];
bool verbose = false, midiOn = true, sent = false;
bool learning = false;
uint8_t learnN = 0, learnPed[32];
bool learnSeen[32];                     // the saved order stays whole until all 32 are in
float smooth[3];
int lastVal[3] = {-1, -1, -1}, lastRaw[3];
bool calibrating = false;
int calHeel[3], calLo[3], calHi[3];

const char* divName(uint8_t d) {
  static const char* N[4] = {"Great", "Swell", "Man III", "Pedal"};
  return N[d];
}

void noteMsg(uint8_t note, bool on, uint8_t ch) {
  if (!midiOn) return;
  if (on) usbMIDI.sendNoteOn(note, VELOCITY, ch);
  else usbMIDI.sendNoteOff(note, 0, ch);
  sent = true;
}

// ---------- manuals and pedals ----------
void learnPress(uint8_t raw) {
  if (learnSeen[raw]) return;                      // already pressed in this run
  learnSeen[raw] = true;
  learnPed[raw] = learnN++;
  Serial.printf("pedal %d of 32 learnt\n", learnN);
  if (learnN == 32) {
    memcpy(cfg.ped, learnPed, 32);
    learning = false;
    save();
    Serial.println("Pedal order saved.");
  }
}

void keyEvent(uint8_t div, uint8_t key, bool on) {
  if (div == PEDAL && learning) { if (on) learnPress(key); return; }
  uint8_t note = BASE_NOTE + (div == PEDAL ? cfg.ped[key] : key);
  noteMsg(note, on, div == PEDAL ? CH_PEDAL : div + 1);
  if (verbose) Serial.printf("%s %d %s (group %d T%d)\n", divName(div), note, on ? "on" : "off", key / 8, key % 8);
}

// Drive one BR or pedal column line LOW and read T0..T7 (diode anodes are on the T lines).
void scanLine(uint8_t pin, uint8_t div, uint8_t grp) {
  pinMode(pin, OUTPUT);
  digitalWrite(pin, LOW);
  delayMicroseconds(SETTLE_US);
  uint8_t bits = 0;
  for (uint8_t t = 0; t < 8; t++) if (!digitalRead(T_PIN[t])) bits |= 1 << t;
  pinMode(pin, INPUT_PULLUP);
  for (uint8_t t = 0; t < 8; t++) {
    uint8_t key = grp * 8 + t;
    if (div != PEDAL && key > 60) continue;        // 61-note manuals
    bool raw = bits & (1 << t);
    if (raw == state[div][key]) cnt[div][key] = 0;
    else if (++cnt[div][key] >= DEBOUNCE_MS) {
      state[div][key] = raw; cnt[div][key] = 0;
      keyEvent(div, key, raw);
    }
  }
}

void scanKeys() {
  for (uint8_t m = 0; m < 3; m++) for (uint8_t g = 0; g < 8; g++) scanLine(BR_PIN[m][g], m, g);
  for (uint8_t c = 0; c < 4; c++) scanLine(PED_PIN[c], PEDAL, c);
  delayMicroseconds(SETTLE_US);                    // let the last line recover
}

// ---------- pistons and toe studs ----------
// b[c] bit 0 = input A ... bit 7 = H of chip c; 1 = open (10 k pull-up), 0 = closed.
void readChain(uint8_t* b) {
  digitalWriteFast(SR_LOAD, LOW);
  delayMicroseconds(SR_HALF_US);
  digitalWriteFast(SR_LOAD, HIGH);
  delayMicroseconds(SR_HALF_US);
  for (uint8_t c = 0; c < SR_CHIPS; c++) {
    uint8_t v = 0;
    for (uint8_t k = 0; k < 8; k++) {              // QH comes out first
      if (digitalReadFast(SR_DATA)) v |= 1 << (7 - k);
      digitalWriteFast(SR_CLK, HIGH);
      delayMicroseconds(SR_HALF_US);
      digitalWriteFast(SR_CLK, LOW);
      delayMicroseconds(SR_HALF_US);
    }
    b[c] = v;
  }
}

void scanStops() {
  uint8_t b[SR_CHIPS];
  readChain(b);
  for (uint8_t i = 0; i < NSR; i++) {
    // A chip reading all eight closed is a chip that is not there (DATA is pulled down).
    bool closed = b[i / 8] != 0x00 && !(b[i / 8] & (1 << (i % 8)));
    if (closed == srState[i]) srCnt[i] = 0;
    else if (++srCnt[i] >= DEBOUNCE_MS) {
      srState[i] = closed; srCnt[i] = 0;
      noteMsg(BASE_NOTE + i, closed, CH_STOPS);
      if (verbose) Serial.printf("U%d-%c (%s) note %d %s\n", i / 8 + 1, 'A' + i % 8, CHIP_USE[i / 8],
                                 BASE_NOTE + i, closed ? "on" : "off");
    }
  }
}

// ---------- expression shoes ----------
int shoeValue(const Shoe& s, int raw) {
  long span = (long)s.toe - s.heel;                // negative if the pot runs backwards
  if (!span) return 0;
  long pos = ((long)raw - s.heel) * 1000 / span;   // 0 = heel, 1000 = toe
  pos = constrain((pos - 20) * 1000 / 960, 0, 1000);  // 2 % dead zone at each end
  return pos * 127 / 1000;
}

void scanShoes() {
  for (uint8_t i = 0; i < 3; i++) {
    smooth[i] += (analogRead(EXP_PIN[i]) - smooth[i]) * 0.2f;
    int raw = (int)(smooth[i] + 0.5f);
    if (calibrating) { calLo[i] = min(calLo[i], raw); calHi[i] = max(calHi[i], raw); continue; }
    if (!cfg.shoe[i].on) continue;
    int v = shoeValue(cfg.shoe[i], raw);
    if (v == lastVal[i]) continue;
    // ignore jitter of under 4 ADC steps, but always let the ends through
    if (lastVal[i] >= 0 && abs(raw - lastRaw[i]) < 4 && v != 0 && v != 127) continue;
    lastVal[i] = v; lastRaw[i] = raw;
    if (midiOn) { usbMIDI.sendControlChange(EXP_CC[i], v, CH_EXPR); sent = true; }
    if (verbose) Serial.printf("shoe %d CC %d = %d\n", i + 1, EXP_CC[i], v);
  }
}

void calibrate() {
  if (!calibrating) {
    for (uint8_t i = 0; i < 3; i++) calHeel[i] = calLo[i] = calHi[i] = (int)(smooth[i] + 0.5f);
    calibrating = true;
    Serial.println("Calibrating. Rock each shoe fully to TOE (and back if you like), then send c.");
    return;
  }
  calibrating = false;
  for (uint8_t i = 0; i < 3; i++) {
    int up = calHi[i] - calHeel[i], down = calHeel[i] - calLo[i];
    int far = up >= down ? calHi[i] : calLo[i];
    if (max(up, down) < EXP_MIN_SPAN) {
      Serial.printf("shoe %d did not move: left as it was (%s)\n", i + 1, cfg.shoe[i].on ? "on" : "off");
      continue;
    }
    cfg.shoe[i] = {(uint16_t)calHeel[i], (uint16_t)far, 1};
    lastVal[i] = -1;
    Serial.printf("shoe %d on: heel %d, toe %d\n", i + 1, calHeel[i], far);
  }
  save();
}

// ---------- short test (from breadboard_midi) ----------
// Matrix and spare pins only: not the shift-register or shoe pins. Everything released.
bool shortSkip(uint8_t p) {
  return p == SR_LOAD || p == SR_CLK || p == SR_DATA || p == EXP_PIN[0] || p == EXP_PIN[1] || p == EXP_PIN[2];
}
void shortTest() {
  constexpr uint8_t NP = 42;
  bool bad[NP] = {false};
  static bool low[NP][NP];
  int found = 0;
  memset(low, 0, sizeof low);
  Serial.println("Short test: keep keys and pedals UP...");
  for (uint8_t p = 0; p < NP; p++) if (!shortSkip(p)) pinMode(p, INPUT_PULLUP);
  delay(5);
  for (uint8_t p = 0; p < NP; p++) if (!shortSkip(p) && !digitalRead(p)) {
    bad[p] = true; found++; Serial.printf("  SHORT: pin %d to GND\n", p);
  }
  for (uint8_t p = 0; p < NP; p++) if (!shortSkip(p)) pinMode(p, INPUT_PULLDOWN);
  delay(5);
  for (uint8_t p = 0; p < NP; p++) if (!shortSkip(p) && !bad[p] && digitalRead(p)) {
    bad[p] = true; found++; Serial.printf("  SHORT: pin %d to 3V3\n", p);
  }
  for (uint8_t p = 0; p < NP; p++) if (!shortSkip(p)) pinMode(p, INPUT_PULLUP);
  delay(5);
  for (uint8_t a = 0; a < NP; a++) {
    if (shortSkip(a) || bad[a]) continue;
    pinMode(a, OUTPUT); digitalWrite(a, LOW);
    delay(1);
    for (uint8_t q = 0; q < NP; q++) if (q != a && !shortSkip(q) && !bad[q]) low[a][q] = !digitalRead(q);
    pinMode(a, INPUT_PULLUP);
    delay(1);
  }
  for (uint8_t a = 0; a < NP; a++) for (uint8_t q = a + 1; q < NP; q++) {
    if (!low[a][q] && !low[q][a]) continue;
    found++;
    Serial.printf("  %s: pin %d to pin %d\n", low[a][q] && low[q][a] ? "SHORT" : "ONE-WAY (held key?)", a, q);
  }
  Serial.printf("Short test: %d problem(s).\n", found);
}

// ---------- serial ----------
void listHeld() {
  int n = 0;
  for (uint8_t d = 0; d < 4; d++) for (uint8_t k = 0; k < 64; k++) if (state[d][k]) {
    Serial.printf("  %s note %d (group %d T%d)\n", divName(d), BASE_NOTE + (d == PEDAL ? cfg.ped[k] : k), k / 8, k % 8);
    n++;
  }
  for (uint8_t i = 0; i < NSR; i++) if (srState[i]) {
    Serial.printf("  U%d-%c (%s) note %d\n", i / 8 + 1, 'A' + i % 8, CHIP_USE[i / 8], BASE_NOTE + i);
    n++;
  }
  Serial.printf("%d held.\n", n);
}

void info() {
  uint8_t b[SR_CHIPS];
  readChain(b);
  for (uint8_t c = 0; c < SR_CHIPS; c++)
    Serial.printf("U%d %02X %s%s\n", c + 1, b[c], CHIP_USE[c], b[c] ? "" : "  (no chip?)");
  for (uint8_t i = 0; i < 3; i++)
    Serial.printf("shoe %d %s: raw %d, heel %d, toe %d, CC %d\n", i + 1, cfg.shoe[i].on ? "on" : "off",
                  (int)(smooth[i] + 0.5f), cfg.shoe[i].heel, cfg.shoe[i].toe, EXP_CC[i]);
  Serial.printf("pedal order: %s\n", memcmp(cfg.ped, PED_DEFAULT, 32) ? "learnt" : "built in");
}

void handle(const char* l) {
  switch (l[0]) {
    case 0: break;
    case 'h': listHeld(); break;
    case 'v': verbose = !verbose; Serial.printf("verbose %s\n", verbose ? "on" : "off"); break;
    case 'm': midiOn = !midiOn; Serial.printf("MIDI %s\n", midiOn ? "on" : "off"); break;
    case 'i': info(); break;
    case 'b': shortTest(); break;
    case 'c': calibrate(); break;
    case 'a': for (uint8_t i = 0; i < 3; i++) lastVal[i] = -1; break;
    case 'x': {
      int n = l[1] - '1';
      if (n >= 0 && n < 3) { cfg.shoe[n].on = 0; save(); Serial.printf("shoe %d off\n", n + 1); }
      break;
    }
    case 'p':
      if (learning) { learning = false; Serial.println("Cancelled."); break; }
      learning = true; learnN = 0;
      memset(learnSeen, 0, sizeof learnSeen);
      Serial.println("Press all 32 pedals from low C to top G, one at a time.");
      break;
    case 'z': defaults(); save(); learning = calibrating = false; Serial.println("Back to built-in settings."); break;
    default: Serial.println("h=held v=verbose m=midi i=info b=short test c=calibrate x1..x3=shoe off a=resend p=pedal order z=reset");
  }
}

void readSerial() {
  static char line[16];
  static uint8_t n = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') { line[n] = 0; n = 0; handle(line); }
    else if (n < sizeof line - 1) line[n++] = c;
  }
}

// ---------- main ----------
void setup() {
  for (uint8_t m = 0; m < 3; m++) for (uint8_t g = 0; g < 8; g++) pinMode(BR_PIN[m][g], INPUT_PULLUP);
  for (uint8_t c = 0; c < 4; c++) pinMode(PED_PIN[c], INPUT_PULLUP);
  for (uint8_t t = 0; t < 8; t++) pinMode(T_PIN[t], INPUT_PULLUP);
  pinMode(SR_LOAD, OUTPUT); digitalWriteFast(SR_LOAD, HIGH);
  pinMode(SR_CLK, OUTPUT);  digitalWriteFast(SR_CLK, LOW);
  pinMode(SR_DATA, INPUT_PULLDOWN);
  // Weak, slow edges on the two clocked wires, so a longish run does not double-clock.
  *(portControlRegister(SR_LOAD)) = IOMUXC_PAD_DSE(3) | IOMUXC_PAD_SPEED(0);
  *(portControlRegister(SR_CLK))  = IOMUXC_PAD_DSE(3) | IOMUXC_PAD_SPEED(0);
  analogReadResolution(10);
  analogReadAveraging(16);
  load();
  Serial.begin(115200);
  while (!Serial && millis() < 1500) {}
  Serial.println("\nLD-34 console firmware. ? = help, v = show events.");
  for (uint8_t i = 0; i < 3; i++) smooth[i] = analogRead(EXP_PIN[i]);
  // Anything down now is a held control or a wiring fault: note it, send nothing.
  midiOn = false;
  for (int i = 0; i < 2 * DEBOUNCE_MS; i++) { scanKeys(); scanStops(); delay(1); }
  midiOn = true;
  listHeld();
}

void loop() {
  readSerial();
  while (usbMIDI.read()) {}
  static uint32_t nextScan = 0, nextShoe = 0;
  if ((int32_t)(micros() - nextScan) >= 0) {       // one scan per ms, so debounce counts are ms
    nextScan = micros() + 1000;
    scanKeys();
    scanStops();
  }
  if ((int32_t)(millis() - nextShoe) >= 0) {
    nextShoe = millis() + 5;
    scanShoes();
  }
  if (sent) { usbMIDI.send_now(); sent = false; }
}
