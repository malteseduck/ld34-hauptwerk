// LD-34 bench test: key matrix scan with the FINAL pin map -> serial log + USB MIDI.
//
// Wire the breadboard exactly as board A/B will be (build guide, rev C pin map):
//   T0..T7 (both plugs of every manual, joined) -> Teensy 0..7       (read, pull-ups)
//   Man I   BR0..BR7 -> 8, 9, 10, 11, 12, 17, 18, 19                 (driven LOW in turn)
//   Man II  BR0..BR7 -> 20..27
//   Man III BR0..BR7 -> 28..35
//   Pedal columns C1..C4 -> 36, 39, 40, 41 (only if the pedalboard is a diode matrix
//                          with ANODES on its 8 row wires; rows then join T0..T7)
// From the discovery map (both plugs alike): plug pin 16,14,12,10,8,6,4,2 = T0..T7;
//   bass plug J1 pin 13,9,5,1 = BR0..BR3; treble plug J2 pin 13,9,5,1 = BR4..BR7.
//   MK pins (15, 11, 7, 3) stay unconnected. Divisions you have not wired just stay silent.
//
// Diodes have their anodes on the T lines, so: drive one BR (or pedal column) LOW, all
// others INPUT_PULLUP, read T0..T7: LOW = key down. Note = base + group*8 + T.
//
// BUILD with USB type "Serial + MIDI":
//   arduino-cli compile --fqbn teensy:avr:teensy41:usb=serialmidi bench/matrix_test
// MIDI: Man I/II/III = ch 1/2/3, Pedal = ch 4. Hauptwerk (or any MIDI monitor) sees
// "Teensy MIDI"; the serial monitor shows the same events in words.
//
// TESTS TO DO: every key once bottom to top (all 61 notes in order, nothing extra);
// fat chords and clusters with both hands (no extra notes = no ghosting); fast repeated
// notes and glissandi (no lost or doubled notes); 'h' while holding a chord; 's' stats.
//
// COMMANDS (send + Enter):
//   h = list held keys      s = stats (scan time, presses, short presses per key)
//   v = verbose on/off      m = MIDI on/off       r = reset stats
//   d<us> = settle time after each drive (default 10)   k<ms> = debounce (default 5)
//   n<note> = lowest manual note (default 36)            ? = help

#include <Arduino.h>

const uint8_t T_PIN[8] = {0, 1, 2, 3, 4, 5, 6, 7};
const uint8_t BR_PIN[3][8] = {{8, 9, 10, 11, 12, 17, 18, 19},
                              {20, 21, 22, 23, 24, 25, 26, 27},
                              {28, 29, 30, 31, 32, 33, 34, 35}};
const uint8_t PED_PIN[4] = {36, 39, 40, 41};
const char* DIV[4] = {"Man I  ", "Man II ", "Man III", "Pedal  "};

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
bool verbose = true, midiOn = true;
uint32_t scanUs = 0, scanUsMax = 0, scans = 0;
int held = 0, heldMax = 0;
constexpr uint32_t SHORT_MS = 40;          // a press shorter than this counts as "short"

int noteOf(uint8_t div, uint8_t key) { return div < 3 ? baseNote + key : 36 + key; }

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
  Serial.println("\nLD-34 matrix test (final pin map). MIDI ch 1-3 manuals, ch 4 pedal.");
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
