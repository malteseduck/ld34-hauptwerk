// LD-34 breadboard firmware: Great, Swell and pedalboard -> USB MIDI, for the temporary
// breadboard hookup (breadboard-guide.html). Same scan as bench/matrix_test, plus the
// pedal order table from bench/pedal_order, and the USB MIDI name "LD-34 Console" (name.c).
//
// Pin map (final, same as the real build):
//   T0..T7 (both plugs of every manual + pedal rows) -> Teensy 0..7    (read, pull-ups)
//   Man I  (Great) BR0..BR7 -> 8, 9, 10, 11, 12, 17, 18, 19            (driven LOW in turn)
//   Man II (Swell) BR0..BR7 -> 20..27
//   Pedal columns C1..C4    -> 36, 39, 40, 41
// MIDI: Great ch 1, Swell ch 2, (Man III ch 3, not wired), Pedal ch 4. Manuals and pedals
// start at note 36. Velocity 100.
//
// BUILD:  arduino-cli compile --fqbn teensy:avr:teensy41:usb=serialmidi breadboard_midi
//
// Serial commands as in matrix_test (h held, s stats, v verbose, m MIDI on/off, ? help).
// Verbose starts OFF here; send v to see each key in words.

#include <Arduino.h>

const uint8_t T_PIN[8] = {0, 1, 2, 3, 4, 5, 6, 7};
const uint8_t BR_PIN[3][8] = {{8, 9, 10, 11, 12, 17, 18, 19},
                              {20, 21, 22, 23, 24, 25, 26, 27},
                              {28, 29, 30, 31, 32, 33, 34, 35}};
const uint8_t PED_PIN[4] = {36, 39, 40, 41};

// Pedal order: PED_KEY[column][row] = pedal 0..31 (0 = low C), from bench/pedal_order,
// run on the breadboard hookup 2026-12-10. Every column holds 8 pedals in a row, with
// the rows reversed: pedal = column*8 + (7 - T). 255 would mean unknown (raw position).
const uint8_t PED_KEY[4][8] = {
  {  7,   6,   5,   4,   3,   2,   1,   0},   // C1 (Teensy 36), rows T0..T7: C2..G2
  { 15,  14,  13,  12,  11,  10,   9,   8},   // C2 (Teensy 39): G#2..D#3
  { 23,  22,  21,  20,  19,  18,  17,  16},   // C3 (Teensy 40): E3..B3
  { 31,  30,  29,  28,  27,  26,  25,  24}    // C4 (Teensy 41): C4..G4
};
const char* DIV[4] = {"Great  ", "Swell  ", "Man III", "Pedal  "};

constexpr uint8_t NDRV = 28;                 // 24 BR lines + 4 pedal columns
struct Drv { uint8_t pin, div, grp; };
Drv drv[NDRV];

constexpr uint8_t KEYS = 64;
bool state[4][KEYS];
uint8_t cnt[4][KEYS];
uint32_t tOn[4][KEYS];
uint16_t nPress[4][KEYS], nShort[4][KEYS];

uint32_t settleUs = 10, debMs = 5;
int baseNote = 36;
bool verbose = false, midiOn = true;
uint32_t scanUs = 0, scanUsMax = 0, scans = 0;
int held = 0, heldMax = 0;
constexpr uint32_t SHORT_MS = 40;          // a press shorter than this counts as "short"

int noteOf(uint8_t div, uint8_t key) {
  if (div < 3) return baseNote + key;
  uint8_t p = PED_KEY[key / 8][key % 8];
  return 36 + (p < 32 ? p : key);
}

const char* noteName(int n) {
  static const char* NM[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  static char b[16];
  snprintf(b, sizeof b, "%s%d", NM[n % 12], n / 12 - 1);
  return b;
}

void event(uint8_t div, uint8_t key, bool on, uint8_t drivePin, uint8_t readPin) {
  int note = noteOf(div, key);
  uint32_t now = millis();
  if (on) {
    tOn[div][key] = now; nPress[div][key]++;
    held++; if (held > heldMax) heldMax = held;
    if (midiOn) usbMIDI.sendNoteOn(note, 100, div + 1);
    if (verbose) Serial.printf("%s %-4s (%3d) ON   group %d T%d  [drive %d, read %d]  held %d\n",
                               DIV[div], noteName(note), note, key / 8, key % 8, drivePin, readPin, held);
  } else {
    held--;
    uint32_t dur = now - tOn[div][key];
    if (midiOn) usbMIDI.sendNoteOff(note, 0, div + 1);
    if (dur < SHORT_MS) nShort[div][key]++;
    if (verbose) Serial.printf("%s %-4s (%3d) off  %lu ms%s\n", DIV[div], noteName(note), note,
                               dur, dur < SHORT_MS ? "  <- short: bounce or a very quick tap?" : "");
  }
}

void scan() {
  uint32_t t0 = micros();
  for (uint8_t i = 0; i < NDRV; i++) {
    const Drv& d = drv[i];
    pinMode(d.pin, OUTPUT);
    digitalWrite(d.pin, LOW);
    delayMicroseconds(settleUs);
    uint8_t bits = 0;
    for (uint8_t t = 0; t < 8; t++) if (!digitalRead(T_PIN[t])) bits |= 1 << t;
    pinMode(d.pin, INPUT_PULLUP);
    for (uint8_t t = 0; t < 8; t++) {
      uint8_t key = d.grp * 8 + t;
      if (d.div < 3 && key > 60) continue;   // 61-note manual
      bool raw = bits & (1 << t);
      if (raw != state[d.div][key]) {
        if (++cnt[d.div][key] >= debMs) {
          state[d.div][key] = raw; cnt[d.div][key] = 0;
          event(d.div, key, raw, d.pin, T_PIN[t]);
        }
      } else cnt[d.div][key] = 0;
    }
  }
  delayMicroseconds(settleUs);               // let the last line recover before next scan
  scanUs = micros() - t0;
  if (scanUs > scanUsMax) scanUsMax = scanUs;
  scans++;
}

void listHeld() {
  Serial.printf("Held (%d):", held);
  for (uint8_t dv = 0; dv < 4; dv++) for (uint8_t k = 0; k < KEYS; k++)
    if (state[dv][k]) Serial.printf("  %s%s", dv < 3 ? (dv == 0 ? "I:" : dv == 1 ? "II:" : "III:") : "Ped:", noteName(noteOf(dv, k)));
  Serial.println();
}

void stats() {
  Serial.printf("\nScan: %lu us now, %lu us max, %lu scans. Settle %lu us, debounce %lu ms.\n",
                scanUs, scanUsMax, scans, settleUs, debMs);
  Serial.printf("Most keys held at once: %d\n", heldMax);
  for (uint8_t dv = 0; dv < 4; dv++) {
    uint32_t p = 0, sh = 0, keys = 0;
    for (uint8_t k = 0; k < KEYS; k++) { p += nPress[dv][k]; sh += nShort[dv][k]; if (nPress[dv][k]) keys++; }
    if (!p) continue;
    Serial.printf("%s: %lu presses on %lu different keys, %lu short\n", DIV[dv], p, keys, sh);
    for (uint8_t k = 0; k < KEYS; k++) if (nShort[dv][k])
      Serial.printf("    %-4s short %d of %d\n", noteName(noteOf(dv, k)), nShort[dv][k], nPress[dv][k]);
  }
  Serial.println("Keys never pressed are fine if you have not played them; a key that never");
  Serial.println("appears when pressed means a missing BR or T wire (see drive/read pins).\n");
}

void handle(String l) {
  l.trim();
  if (!l.length()) return;
  long v = l.substring(1).toInt();
  switch (l[0]) {
    case 'h': listHeld(); break;
    case 's': stats(); break;
    case 'v': verbose = !verbose; Serial.printf("verbose %s\n", verbose ? "on" : "off"); break;
    case 'm': midiOn = !midiOn; Serial.printf("MIDI %s\n", midiOn ? "on" : "off"); break;
    case 'r': memset(nPress, 0, sizeof nPress); memset(nShort, 0, sizeof nShort); scanUsMax = 0; heldMax = held; scans = 0;
      Serial.println("stats reset"); break;
    case 'd': if (v >= 1 && v <= 500) settleUs = v; Serial.printf("settle %lu us\n", settleUs); break;
    case 'k': if (v >= 1 && v <= 50) debMs = v; Serial.printf("debounce %lu ms\n", debMs); break;
    case 'n': if (v >= 0 && v <= 67) baseNote = v; Serial.printf("lowest manual note %d (%s)\n", baseNote, noteName(baseNote)); break;
    default: Serial.println("h=held s=stats v=verbose m=midi r=reset d<us>=settle k<ms>=debounce n<note>=lowest note");
  }
}

void setup() {
  uint8_t n = 0;
  for (uint8_t m = 0; m < 3; m++) for (uint8_t g = 0; g < 8; g++) drv[n++] = {BR_PIN[m][g], m, g};
  for (uint8_t c = 0; c < 4; c++) drv[n++] = {PED_PIN[c], 3, c};
  for (uint8_t i = 0; i < NDRV; i++) pinMode(drv[i].pin, INPUT_PULLUP);
  for (uint8_t t = 0; t < 8; t++) pinMode(T_PIN[t], INPUT_PULLUP);
  Serial.begin(115200);
  while (!Serial && millis() < 4000) {}
  Serial.println("\nLD-34 breadboard firmware. MIDI: Great ch 1, Swell ch 2, Pedal ch 4. v = show keys.");
  // Anything down at start-up is either a held key or a wiring fault.
  bool quiet = verbose; verbose = false; midiOn = false;
  for (int i = 0; i < 50; i++) { scan(); delay(1); }
  verbose = quiet; midiOn = true;
  if (held) {
    Serial.printf("WARNING: %d keys read DOWN with nothing pressed:\n  ", held);
    listHeld();
    Serial.println("  Many keys at once usually means T and BR are swapped on a plug (pin 1 the wrong way round).");
  } else Serial.println("No keys down at start-up (good). Play.");
}

void loop() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') { handle(line); line = ""; } else line += c;
  }
  while (usbMIDI.read()) {}
  static uint32_t next = 0;                  // one scan per millisecond, so debounce counts = ms
  if ((int32_t)(micros() - next) < 0) return;
  next = micros() + 1000;
  scan();
}
