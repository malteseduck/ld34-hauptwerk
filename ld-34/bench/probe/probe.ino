// LD-34 bench test: contact probe for the pedalboard and the piston harness.
//
// Finds out how an unknown harness is wired: which wire pairs close when you press a
// pedal or piston, and whether there is a diode (and which way it points).
//
// WIRING: each harness wire to one Teensy pin, in the order W1..W24 below. Use as many
// as the harness has; leave the rest unconnected. Nothing else: no power, no ground.
//   W1..W13  -> Teensy 0..12
//   W14..W24 -> Teensy 14..24        (13 is skipped: its LED would upset the reading)
//
// METHOD: as in discovery: all pins INPUT_PULLUP, one pin at a time driven LOW, any pin
// that follows it LOW is joined to it through a closed contact.
//   "driving Wd pulls Ws low, not the other way" = diode with ANODE on Ws, cathode on Wd.
//
// USE: open the serial monitor; keep everything released until "Ready".
//   Press one pedal / piston at a time. Each closure prints its wire pair and diode.
// COMMANDS (send + Enter):
//   p = summary (partners per wire, diode sides, verdict for the pedal matrix)
//   r = forget everything seen   b = re-baseline (all released!)   ? = help
//
// PEDALBOARD VERDICT: the encoder shares the pedal ROW wires with the manuals' T lines
// (Teensy 0-7, read with pull-ups) and drives the pedal COLUMNS (36, 39, 40, 41) LOW.
// That works only if every pedal diode has its ANODE on the row wire.

#include <Arduino.h>

const uint8_t PINS[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12,
                        14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24};
constexpr uint8_t N = sizeof(PINS);
constexpr uint8_t CONFIRM = 4;              // scans a closure must persist

static bool dirE[N][N];                     // dirE[d][s]: driving d LOW pulls s LOW
static bool base[N][N];                     // closed with nothing pressed
static uint8_t stable[N][N];
static bool reported[N][N];
static uint8_t seen[N][N];                  // bit0: d->s seen, bit1: s->d seen (a<b)
static uint16_t presses[N][N];

static inline bool any(uint8_t a, uint8_t b) { return dirE[a][b] || dirE[b][a]; }

void scan() {
  for (uint8_t i = 0; i < N; i++) pinMode(PINS[i], INPUT_PULLUP);
  delayMicroseconds(50);
  for (uint8_t d = 0; d < N; d++) {
    pinMode(PINS[d], OUTPUT);
    digitalWrite(PINS[d], LOW);
    delayMicroseconds(20);
    for (uint8_t s = 0; s < N; s++) dirE[d][s] = (s != d) && digitalRead(PINS[s]) == LOW;
    pinMode(PINS[d], INPUT_PULLUP);
    delayMicroseconds(20);
  }
}

void baseline() {
  Serial.println("Baseline: keep everything released...");
  for (uint8_t a = 0; a < N; a++) for (uint8_t b = 0; b < N; b++) base[a][b] = true;
  for (int n = 0; n < 30; n++) {
    scan();
    for (uint8_t a = 0; a < N; a++) for (uint8_t b = 0; b < N; b++) if (!any(a, b)) base[a][b] = false;
  }
  int links = 0;
  for (uint8_t a = 0; a < N; a++) for (uint8_t b = a + 1; b < N; b++)
    if (base[a][b]) { Serial.printf("  always joined: W%d(%d) <-> W%d(%d) (ignored)\n", a + 1, PINS[a], b + 1, PINS[b]); links++; }
  if (!links) Serial.println("  no permanent links.");
  memset(stable, 0, sizeof(stable));
  memset(reported, 0, sizeof(reported));
  Serial.println("Ready. Press one pedal or piston at a time.");
}

const char* diodeText(uint8_t a, uint8_t b, uint8_t s) {
  // s bit0: driving a pulls b (anode on b); bit1: driving b pulls a (anode on a)
  static char buf[48];
  if (s == 3) return "plain switch (no diode)";
  if (s == 1) snprintf(buf, sizeof buf, "diode, ANODE on W%d", b + 1);
  else if (s == 2) snprintf(buf, sizeof buf, "diode, ANODE on W%d", a + 1);
  else return "?";
  return buf;
}

void summary() {
  Serial.println("\n=== SUMMARY ===");
  int pairs = 0;
  Serial.println("Pairs seen (presses):");
  for (uint8_t a = 0; a < N; a++) for (uint8_t b = a + 1; b < N; b++) if (seen[a][b]) {
    Serial.printf("  W%-2d(%2d) - W%-2d(%2d)  x%-3d %s\n", a + 1, PINS[a], b + 1, PINS[b], presses[a][b], diodeText(a, b, seen[a][b]));
    pairs++;
  }
  if (!pairs) { Serial.println("  none yet.\n"); return; }
  Serial.println("Per wire: partners, and how often it was the anode / cathode / plain:");
  int anodeWires = 0, cathWires = 0, mixed = 0, plain = 0;
  for (uint8_t w = 0; w < N; w++) {
    int partners = 0, an = 0, ca = 0, pl = 0;
    for (uint8_t o = 0; o < N; o++) {
      uint8_t a = min(w, o), b = max(w, o);
      if (w == o || !seen[a][b]) continue;
      partners++;
      uint8_t s = seen[a][b];
      bool wIsAnode = (w == b) ? (s == 1) : (s == 2);
      bool wIsCath = (w == b) ? (s == 2) : (s == 1);
      if (s == 3) pl++; else if (wIsAnode) an++; else if (wIsCath) ca++;
    }
    if (!partners) continue;
    Serial.printf("  W%-2d(%2d): %2d partners  anode %2d  cathode %2d  plain %2d\n", w + 1, PINS[w], partners, an, ca, pl);
    if (pl) plain++;
    else if (an && !ca) anodeWires++;
    else if (ca && !an) cathWires++;
    else mixed++;
  }
  Serial.println("Verdict:");
  if (plain) Serial.println("  Plain switches (no diodes). Pedals: wire to the 74HC165 chain, common to GND.\n"
                            "  Pistons: the wire with the most partners is the common.");
  else if (mixed) Serial.println("  Mixed diode directions on some wires: check those pedals again (or a wire is miswired).");
  else Serial.printf("  Diode matrix: %d anode-side wires, %d cathode-side wires.\n"
                     "  The encoder needs the ROW wires (to Teensy 0-7) on the ANODE side.\n"
                     "  If the anode side has 8 wires and the cathode side 4: wire as drawn (rows R1-R8 = anode wires).\n"
                     "  If the anode side has 4 wires: the diodes point the wrong way for the shared T lines.\n", anodeWires, cathWires);
  Serial.println();
}

void handle(String l) {
  l.trim();
  if (!l.length()) return;
  switch (l[0]) {
    case 'p': summary(); break;
    case 'r': memset(seen, 0, sizeof seen); memset(presses, 0, sizeof presses); Serial.println("Cleared."); break;
    case 'b': baseline(); break;
    default: Serial.println("p=summary  r=clear  b=baseline (all released)");
  }
}

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 5000) {}
  Serial.println("\nLD-34 contact probe. Wires W1..W13 = Teensy 0..12, W14..W24 = Teensy 14..24.");
  delay(1000);
  baseline();
}

void loop() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') { handle(line); line = ""; } else line += c;
  }
  scan();
  for (uint8_t a = 0; a < N; a++) for (uint8_t b = a + 1; b < N; b++) {
    bool on = any(a, b) && !base[a][b];
    if (!on) {
      if (reported[a][b]) { Serial.printf("  open   W%d - W%d\n", a + 1, b + 1); reported[a][b] = false; }
      stable[a][b] = 0;
      continue;
    }
    if (stable[a][b] < 255) stable[a][b]++;
    uint8_t s = (dirE[a][b] ? 1 : 0) | (dirE[b][a] ? 2 : 0);
    if (stable[a][b] == CONFIRM) {
      reported[a][b] = true;
      seen[a][b] |= s;
      presses[a][b]++;
      Serial.printf("CLOSED W%d(%d) - W%d(%d): %s\n", a + 1, PINS[a], b + 1, PINS[b], diodeText(a, b, s));
    } else if (stable[a][b] > CONFIRM) seen[a][b] |= s;
  }
  delay(2);
}
