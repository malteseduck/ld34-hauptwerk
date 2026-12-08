// LD-34 Fatar keyboard matrix discovery — Teensy 4.1
//
// WIRING: both 16-pin plugs of ONE manual, one plug per long edge of the Teensy,
// in physical order along the edge (USB end first). Nothing else connected.
// Never power the keyboard.
//
//   Plug A (USB-end edge with GND, 0, 1 ...):
//     A1..A13 -> Teensy 0..12, skip the 3.3V pad, A14..A16 -> Teensy 24, 25, 26
//   Plug B (opposite edge with Vin, GND, 3.3V, 23 ...):
//     B1..B10 -> Teensy 23..14, skip 13 (LED pin) and GND, B11..B16 -> Teensy 41..36
//
// Output names every pin as plug pin + Teensy pin, e.g. "A5(4)" or "B11(41)".
//
// METHOD: every pin is INPUT_PULLUP. One pin at a time is driven LOW; any other pin
// that follows it LOW is connected to it through a closed contact (and diode, if any).
// Safe with an unknown pinout: only one pin is ever an output, and it only sinks to GND.
//
// USE: open the serial monitor (any baud), leave all keys UP until baseline is printed.
//   Then press keys ONE AT A TIME, bottom to top, SLOWLY: press to the first resistance
//   (BR closes), continue to the bottom (MK closes), hold ~0.3 s, release fully.
//   Each key prints its strobe / BR / MK pins.
//
// COMMANDS (send + Enter): p = print map   u = undo last key   r = reset keys
//   b = re-baseline (keys up!)   n<num> = lowest MIDI note (default 36), e.g. n36

#include <Arduino.h>

constexpr uint8_t N = 32;
// Index 0..15 = plug A pins 1..16, index 16..31 = plug B pins 1..16.
const uint8_t PINS[N] = {
  0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 24, 25, 26,       // plug A
  23, 22, 21, 20, 19, 18, 17, 16, 15, 14, 41, 40, 39, 38, 37, 36  // plug B
};
static char LBL[N][10];             // "A5(4)"

constexpr uint8_t CONFIRM = 4;      // scans an edge must persist
constexpr uint8_t RELEASE_SCANS = 40;
constexpr int MAX_KEYS = 128;

static bool dirE[N][N];             // dirE[d][s]: driving d LOW pulls s LOW (indices)
static bool baseE[N][N];            // undirected edges present with keys up
static uint8_t stable[N][N];
static uint32_t firstSeen[N][N];
static bool seenDir[N][N];
static uint32_t scanNo = 0;

struct Key { int8_t strobe, br, mk; uint8_t dir; };
static Key keys[MAX_KEYS];
static int nKeys = 0;
static int baseNote = 36;

static int8_t ea[4], eb[4];         // in-progress key edges
static uint32_t et[4];
static uint8_t nE = 0;
static uint8_t idle = 0;

static inline bool und(uint8_t a, uint8_t b) { return dirE[a][b] || dirE[b][a]; }

void scan() {
  for (uint8_t i = 0; i < N; i++) pinMode(PINS[i], INPUT_PULLUP);
  delayMicroseconds(50);
  for (uint8_t d = 0; d < N; d++) {
    pinMode(PINS[d], OUTPUT);
    digitalWrite(PINS[d], LOW);
    delayMicroseconds(20);
    for (uint8_t s = 0; s < N; s++) dirE[d][s] = (s != d) && (digitalRead(PINS[s]) == LOW);
    pinMode(PINS[d], INPUT_PULLUP);
    delayMicroseconds(20);
  }
  scanNo++;
}

void baseline() {
  Serial.println("Baseline: keep all keys UP...");
  for (uint8_t a = 0; a < N; a++) for (uint8_t b = 0; b < N; b++) baseE[a][b] = true;
  for (int n = 0; n < 30; n++) {
    scan();
    for (uint8_t a = 0; a < N; a++)
      for (uint8_t b = 0; b < N; b++)
        if (!und(a, b)) baseE[a][b] = false;
  }
  int links = 0;
  for (uint8_t a = 0; a < N; a++)
    for (uint8_t b = a + 1; b < N; b++)
      if (baseE[a][b]) {
        Serial.printf("  always-connected: %s <-> %s (ignored)\n", LBL[a], LBL[b]);
        links++;
      }
  if (!links) Serial.println("  no permanent links (good).");
  Serial.println("Ready. Press keys bottom to top, one at a time.");
}

void resetKey() {
  nE = 0; idle = 0;
  memset(seenDir, 0, sizeof(seenDir));
}

void addEdge(uint8_t a, uint8_t b) {
  for (uint8_t i = 0; i < nE && i < 4; i++)
    if (ea[i] == a && eb[i] == b) return;     // re-closed contact
  if (nE < 4) { ea[nE] = a; eb[nE] = b; et[nE] = firstSeen[a][b]; }
  nE++;
}

void finalizeKey() {
  if (nE != 2) {
    if (nE == 1) Serial.println("  ! only ONE contact seen - press slower/deeper, redo this key");
    else Serial.printf("  ! %d contacts seen (two keys at once or ghosting) - redo this key\n", nE);
    resetKey(); return;
  }
  if (et[1] < et[0]) {
    int8_t t = ea[0]; ea[0] = ea[1]; ea[1] = t;
    t = eb[0]; eb[0] = eb[1]; eb[1] = t;
    uint32_t tt = et[0]; et[0] = et[1]; et[1] = tt;
  }
  int8_t s = -1, br = -1, mk = -1;
  if (ea[0] == ea[1]) { s = ea[0]; br = eb[0]; mk = eb[1]; }
  else if (ea[0] == eb[1]) { s = ea[0]; br = eb[0]; mk = ea[1]; }
  else if (eb[0] == ea[1]) { s = eb[0]; br = ea[0]; mk = eb[1]; }
  else if (eb[0] == eb[1]) { s = eb[0]; br = ea[0]; mk = ea[1]; }
  if (s < 0) {
    Serial.println("  ! the two contacts share no pin - redo this key");
    resetKey(); return;
  }
  uint8_t dir = (seenDir[s][br] ? 1 : 0) | (seenDir[br][s] ? 2 : 0);
  bool ambiguous = (et[0] == et[1]);
  for (int k = 0; k < nKeys; k++)
    if (keys[k].strobe == s && keys[k].br == br && keys[k].mk == mk)
      Serial.printf("  ! same pins as key #%d - did you press the same key twice?\n", k + 1);
  if (nKeys < MAX_KEYS) keys[nKeys++] = {s, br, mk, dir};
  Serial.printf("Key #%d (note %d): strobe %s | BR %s | MK %s | %s%s\n",
                nKeys, baseNote + nKeys - 1, LBL[s], LBL[br], LBL[mk],
                dir == 1 ? "diode strobe->sense" : dir == 2 ? "diode sense->strobe" : "no diode/both ways",
                ambiguous ? " | ! BR/MK order unclear (pressed too fast)" : "");
  resetKey();
}

static void listPins(uint32_t m) {
  for (int i = 0; i < N; i++) if (m & (1UL << i)) Serial.printf(" %s", LBL[i]);
}

void printMap() {
  Serial.printf("\n=== MAP (%d keys, lowest note %d) ===\n", nKeys, baseNote);
  Serial.println("KEY NOTE GRP  T    STROBE        BR        MK");
  uint32_t used = 0;
  for (int k = 0; k < nKeys; k++) {
    Serial.printf("%3d %4d %3d %2d %9s %9s %9s\n", k + 1, baseNote + k, k / 8, k % 8,
                  LBL[keys[k].strobe], LBL[keys[k].br], LBL[keys[k].mk]);
    used |= (1UL << keys[k].strobe) | (1UL << keys[k].br) | (1UL << keys[k].mk);
  }
  Serial.println("\nStrobe lines (T0..T7):");
  for (int t = 0; t < 8; t++) {
    uint32_t m = 0;
    for (int k = t; k < nKeys; k += 8) m |= 1UL << keys[k].strobe;
    Serial.printf("  T%d:", t); listPins(m);
    if (__builtin_popcount(m) > 1) Serial.print("   (several pins: separate strobes per plug, or a key was missed)");
    Serial.println();
  }
  Serial.println("Group lines:");
  for (int g = 0; g * 8 < nKeys; g++) {
    uint32_t b = 0, m = 0;
    for (int k = g * 8; k < nKeys && k < g * 8 + 8; k++) { b |= 1UL << keys[k].br; m |= 1UL << keys[k].mk; }
    Serial.printf("  group %d: BR", g); listPins(b);
    Serial.print("   MK"); listPins(m);
    if (__builtin_popcount(b) > 1 || __builtin_popcount(m) > 1)
      Serial.print("   ! inconsistent - a key was missed/duplicated/out of order");
    Serial.println();
  }
  Serial.print("Unused:");
  listPins(~used);
  Serial.println("\n(labels are plug pin, with Teensy pin in brackets)\n");
}

void handleLine(String l) {
  l.trim();
  if (!l.length()) return;
  switch (l[0]) {
    case 'p': printMap(); break;
    case 'u': if (nKeys) { nKeys--; Serial.printf("Removed key; now %d keys\n", nKeys); } break;
    case 'r': nKeys = 0; resetKey(); Serial.println("Keys cleared."); break;
    case 'b': baseline(); break;
    case 'n': baseNote = l.substring(1).toInt(); Serial.printf("Lowest note = %d\n", baseNote); break;
    default: Serial.println("p=print u=undo r=reset b=baseline n<num>=lowest note");
  }
}

void setup() {
  for (uint8_t i = 0; i < N; i++)
    snprintf(LBL[i], sizeof(LBL[i]), "%c%d(%d)", i < 16 ? 'A' : 'B', i % 16 + 1, PINS[i]);
  Serial.begin(115200);
  while (!Serial && millis() < 5000) {}
  Serial.println("\nLD-34 Fatar discovery. Keys UP; baseline in 3 s.");
  delay(3000);
  baseline();
}

void loop() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') { handleLine(line); line = ""; }
    else line += c;
  }
  if (nKeys >= MAX_KEYS) return;

  scan();
  bool any = false;
  for (uint8_t a = 0; a < N; a++)
    for (uint8_t b = a + 1; b < N; b++) {
      bool on = und(a, b) && !baseE[a][b];
      if (!on) { stable[a][b] = 0; continue; }
      if (stable[a][b] == 0) firstSeen[a][b] = scanNo;
      if (stable[a][b] < 255) stable[a][b]++;
      if (stable[a][b] >= CONFIRM) {
        any = true;
        seenDir[a][b] |= dirE[a][b];
        seenDir[b][a] |= dirE[b][a];
        if (stable[a][b] == CONFIRM) addEdge(a, b);
      }
    }
  if (any) idle = 0;
  else if (nE > 0 && ++idle >= RELEASE_SCANS) finalizeKey();
}
