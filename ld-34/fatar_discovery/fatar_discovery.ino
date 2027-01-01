/*
  fatar_discovery.ino  -  LD-34 Hauptwerk project, Teensy 4.1
  ------------------------------------------------------------------
  Works out the wiring of a key matrix with an unknown pinout:
  one Fatar manual (two 16-pin MicroMatch plugs) or the 12-wire pedalboard.

  SAFE WITH AN UNKNOWN PINOUT: every pin is an input with a pull-up, and only
  one pin at a time is driven LOW. Nothing is ever driven HIGH. Connect ONLY
  the keyboard's passive contact wires - no power, no ground, no other boards.

  WIRING (edge pins only, one plug per long edge, USB end first; pin 13 skipped
  because of the onboard LED, 3.3V and GND pads skipped)
    Plug J1, ribbon conductors 1-13 -> Teensy 0-12, 14-16 -> Teensy 24, 25, 26
    Plug J2, ribbon conductors 1-10 -> Teensy 23-14, 11-16 -> Teensy 41-36
    Conductor 1 = red stripe on the ribbon = triangle mark on the MicroMatch.
    Which plug is J1 or J2 does not matter; the report names wires as J1-n / J2-n.
    Pedalboard: put its 12 wires on the J1-1 .. J1-12 slots (Teensy 0-11) in any
    order, and write down which colour went to which slot.

  USE
    Arduino IDE + Teensyduino, Board: Teensy 4.1, USB Type: Serial.
    Open the Serial Monitor (115200). Keep every key up while it takes a baseline.
    Then press keys ONE AT A TIME, SLOWLY, from the lowest note upward, releasing
    each fully before the next. Press every key, then type  r  for the report.

    Serial commands:  r = report   b = new baseline   c = clear key log
                      m = raw matrix dump   h = help
*/

#include <Arduino.h>
#include <string.h>

const uint8_t NPROBE = 32;
const uint8_t PROBE[NPROBE] = {
  0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 24, 25, 26,          // J1-1 .. J1-16
  23, 22, 21, 20, 19, 18, 17, 16, 15, 14, 41, 40, 39, 38, 37, 36  // J2-1 .. J2-16
};

const uint8_t  SETTLE_US   = 10;   // time for a line to settle after driving / releasing
const uint8_t  DEBOUNCE_MS = 5;
const uint8_t  MAX_PAIRS   = 16;
const uint16_t MAX_KEYS    = 128;

// A "pair" is one closed contact: (net driven LOW, net that followed it LOW).
// Current flows sense -> diode -> drive, so drive = diode cathode side.
typedef uint16_t Pair;
static inline Pair    mkPair(uint8_t d, uint8_t s) { return (uint16_t)d << 8 | s; }
static inline uint8_t pDrive(Pair p) { return p >> 8; }
static inline uint8_t pSense(Pair p) { return p & 0xFF; }

uint32_t baseM[NPROBE];   // what conducts with every key up
uint32_t rawM[NPROBE];
uint8_t  par[NPROBE];     // union-find: probes wired together form one net
uint8_t  netOf[NPROBE];

struct KeyLog { Pair c[2]; uint8_t n; bool multi; bool together; };
KeyLog keys[MAX_KEYS];
int keyCount = 0;
int curKey = -1;

Pair deb[MAX_PAIRS];  uint8_t debN = 0;
Pair last[MAX_PAIRS]; uint8_t lastN = 0;
uint32_t lastChange = 0;

// ---------- helpers ----------
void releaseAll() {
  for (uint8_t i = 0; i < NPROBE; i++) pinMode(PROBE[i], INPUT_PULLUP);
}

uint8_t findRoot(uint8_t x) {
  while (par[x] != x) { par[x] = par[par[x]]; x = par[x]; }
  return x;
}

void printProbe(uint8_t i) {
  Serial.print(i < 16 ? "J1-" : "J2-");
  Serial.print(i % 16 + 1);
  Serial.print("=p");
  Serial.print(PROBE[i]);
}

void printNet(uint8_t root) {
  bool first = true;
  for (uint8_t i = 0; i < NPROBE; i++) {
    if (netOf[i] != root) continue;
    if (!first) Serial.print('+');
    first = false;
    printProbe(i);
  }
}

void printPair(Pair p) {
  Serial.print("drive ");
  printNet(pDrive(p));
  Serial.print("  ->  sense ");
  printNet(pSense(p));
}

bool inList(Pair p, const Pair *list, uint8_t n) {
  for (uint8_t i = 0; i < n; i++) if (list[i] == p) return true;
  return false;
}

bool sameList(const Pair *a, uint8_t an, const Pair *b, uint8_t bn) {
  if (an != bn) return false;
  for (uint8_t i = 0; i < an; i++) if (a[i] != b[i]) return false;
  return true;
}

// ---------- scanning ----------
void scan(uint32_t *m) {
  for (uint8_t d = 0; d < NPROBE; d++) {
    pinMode(PROBE[d], OUTPUT);
    digitalWrite(PROBE[d], LOW);
    delayMicroseconds(SETTLE_US);
    uint32_t r = 0;
    for (uint8_t s = 0; s < NPROBE; s++) {
      if (s != d && digitalRead(PROBE[s]) == LOW) r |= 1UL << s;
    }
    pinMode(PROBE[d], INPUT_PULLUP);
    delayMicroseconds(SETTLE_US);
    m[d] = r;
  }
}

// Contacts closed now that were open at baseline, expressed as net pairs, sorted.
uint8_t getPairs(const uint32_t *m, Pair *out) {
  uint8_t n = 0;
  for (uint8_t d = 0; d < NPROBE; d++) {
    uint32_t diff = m[d] & ~baseM[d];
    while (diff) {
      uint8_t s = __builtin_ctz(diff);
      diff &= diff - 1;
      uint8_t nd = netOf[d], ns = netOf[s];
      if (nd == ns) continue;
      Pair p = mkPair(nd, ns);
      if (!inList(p, out, n) && n < MAX_PAIRS) out[n++] = p;
    }
  }
  for (uint8_t i = 1; i < n; i++) {              // insertion sort
    Pair v = out[i]; int8_t j = i - 1;
    while (j >= 0 && out[j] > v) { out[j + 1] = out[j]; j--; }
    out[j + 1] = v;
  }
  return n;
}

// ---------- baseline ----------
void clearKeys() {
  keyCount = 0; curKey = -1; debN = 0; lastN = 0;
}

void takeBaseline() {
  Serial.println();
  Serial.println("Keep every key and pedal UP. Baseline in 3 seconds...");
  delay(3000);

  memset(baseM, 0, sizeof baseM);
  uint32_t m[NPROBE];
  for (uint8_t k = 0; k < 5; k++) {
    scan(m);
    for (uint8_t d = 0; d < NPROBE; d++) baseM[d] |= m[d];
    delay(2);
  }

  // Probes that conduct both ways are the same wire (e.g. T0-T7 on both plugs).
  for (uint8_t i = 0; i < NPROBE; i++) par[i] = i;
  for (uint8_t d = 0; d < NPROBE; d++)
    for (uint8_t s = 0; s < NPROBE; s++)
      if ((baseM[d] >> s & 1) && (baseM[s] >> d & 1)) par[findRoot(d)] = findRoot(s);
  for (uint8_t i = 0; i < NPROBE; i++) netOf[i] = findRoot(i);

  Serial.println("Baseline taken.");
  bool any = false;
  for (uint8_t r = 0; r < NPROBE; r++) {
    uint8_t count = 0;
    for (uint8_t i = 0; i < NPROBE; i++) if (netOf[i] == r) count++;
    if (count > 1) {
      if (!any) Serial.println("Wires joined at rest (same line on both plugs):");
      any = true;
      Serial.print("  ");
      printNet(r);
      Serial.println();
    }
  }

  // One-way conduction at rest = a contact that is closed with the key up.
  Pair stuck[MAX_PAIRS]; uint8_t sn = 0;
  for (uint8_t d = 0; d < NPROBE; d++)
    for (uint8_t s = 0; s < NPROBE; s++)
      if ((baseM[d] >> s & 1) && !(baseM[s] >> d & 1) && netOf[d] != netOf[s]) {
        Pair p = mkPair(netOf[d], netOf[s]);
        if (!inList(p, stuck, sn) && sn < MAX_PAIRS) stuck[sn++] = p;
      }
  for (uint8_t i = 0; i < sn; i++) {
    Serial.print("WARNING closed at rest (ignored from now on): ");
    printPair(stuck[i]);
    Serial.println();
  }
  if (sn) Serial.println("  A pedal reed reading closed at rest needs its magnet adjusted.");

  clearKeys();
  Serial.println("Ready. Press keys one at a time, slowly, lowest first. Type r for the report.");
}

// ---------- events ----------
void onChange(const Pair *prev, uint8_t pn, const Pair *now, uint8_t nn) {
  if (pn == 0 && nn > 0) {
    if (keyCount < (int)MAX_KEYS) {
      curKey = keyCount++;
      keys[curKey].n = 0; keys[curKey].multi = false; keys[curKey].together = false;
      Serial.print("\nKey "); Serial.print(curKey + 1); Serial.println(" down");
    } else {
      curKey = -1;
      Serial.println("Key log full - type c to clear.");
    }
  }

  uint8_t added = 0;
  for (uint8_t i = 0; i < nn; i++) {
    if (inList(now[i], prev, pn)) continue;
    Serial.print("  CLOSE  "); printPair(now[i]); Serial.println();
    if (curKey >= 0) {
      KeyLog &k = keys[curKey];
      if (!inList(now[i], k.c, k.n)) {
        if (k.n < 2) { k.c[k.n++] = now[i]; added++; }
        else k.multi = true;
      }
    }
  }
  if (added > 1 && curKey >= 0) keys[curKey].together = true;

  for (uint8_t i = 0; i < pn; i++) {
    if (inList(prev[i], now, nn)) continue;
    Serial.print("  OPEN   "); printPair(prev[i]); Serial.println();
  }

  if (nn == 0 && curKey >= 0) {
    KeyLog &k = keys[curKey];
    Serial.print("Key "); Serial.print(curKey + 1); Serial.print(" up: ");
    Serial.print(k.n); Serial.print(" contact(s)");
    if (k.multi) Serial.print("  - MORE THAN ONE KEY? this entry will be ignored");
    if (k.together) Serial.print("  - both contacts closed together, press slower");
    Serial.println();
    curKey = -1;
  }
}

// ---------- report ----------
void printSlot(const char *name, int idx, int16_t net) {
  Serial.print("  "); Serial.print(name); Serial.print(idx); Serial.print(" = ");
  if (net < 0) Serial.print("(not seen)"); else printNet((uint8_t)net);
  Serial.println();
}

void report() {
  Serial.println("\n================ REPORT ================");
  Serial.print(keyCount); Serial.println(" key presses logged (in the order pressed).");

  for (int i = 0; i < keyCount; i++) {
    KeyLog &k = keys[i];
    Serial.print("Key "); if (i + 1 < 10) Serial.print(' '); Serial.print(i + 1); Serial.print(": ");
    if (k.multi) { Serial.println("MULTIPLE KEYS - ignored"); continue; }
    for (uint8_t j = 0; j < k.n; j++) {
      if (j) Serial.print("   |   ");
      Serial.print(j == 0 ? "1st " : "2nd ");
      printPair(k.c[j]);
    }
    if (k.together) Serial.print("   (closed together - 1st/2nd order unknown)");
    Serial.println();
  }

  int16_t T[8], BR[8], MK[8];
  for (uint8_t i = 0; i < 8; i++) { T[i] = BR[i] = MK[i] = -1; }
  int two = 0, one = 0, drvVotes = 0, snsVotes = 0, mismatch = 0;
  bool used[NPROBE] = { false };

  for (int i = 0; i < keyCount; i++) {
    KeyLog &k = keys[i];
    if (k.multi) continue;
    for (uint8_t j = 0; j < k.n; j++) { used[pDrive(k.c[j])] = true; used[pSense(k.c[j])] = true; }
    if (k.n == 1) { one++; continue; }
    if (k.n != 2) continue;
    two++;
    Pair a = k.c[0], b = k.c[1];
    uint8_t strobe, gBR, gMK;
    if (pDrive(a) == pDrive(b))      { strobe = pDrive(a); gBR = pSense(a); gMK = pSense(b); drvVotes++; }
    else if (pSense(a) == pSense(b)) { strobe = pSense(a); gBR = pDrive(a); gMK = pDrive(b); snsVotes++; }
    else {
      Serial.print("Key "); Serial.print(i + 1); Serial.println(": its two contacts share no wire - check it.");
      continue;
    }
    uint8_t t = i % 8, g = i / 8;
    if (g >= 8) continue;
    if (T[t] < 0) T[t] = strobe;   else if (T[t] != strobe) mismatch++;
    if (BR[g] < 0) BR[g] = gBR;    else if (BR[g] != gBR) mismatch++;
    if (MK[g] < 0) MK[g] = gMK;    else if (MK[g] != gMK) mismatch++;
  }

  Serial.println("\n--- What it means ---");
  if (two > 0) {
    Serial.print(two); Serial.println(" keys with two contacts (Fatar-style).");
    if (drvVotes >= snsVotes)
      Serial.println("Strobe lines are the diode CATHODES: drive strobes LOW, read groups with pull-ups. Matches the plan.");
    else
      Serial.println("Strobe lines are the diode ANODES (reversed): the groups must be driven and the strobes read. Tell Claude.");
    Serial.println("Assuming key n uses strobe T(n mod 8) and group n div 8:");
    for (uint8_t i = 0; i < 8; i++) printSlot("T", i, T[i]);
    for (uint8_t i = 0; i < 8; i++) printSlot("BR", i, BR[i]);
    for (uint8_t i = 0; i < 8; i++) printSlot("MK", i, MK[i]);
    if (mismatch)
      Serial.println("Some keys broke the mod-8 pattern. The per-key list above is the real map - send it to Claude.");
    else
      Serial.println("Every key fitted the pattern.");
  }
  if (one > 0) {
    Serial.print(one); Serial.println(" keys with one contact (pedalboard-style).");
    bool dSeen[NPROBE] = { false }, sSeen[NPROBE] = { false };
    uint8_t dN = 0, sN = 0;
    for (int i = 0; i < keyCount; i++) {
      KeyLog &k = keys[i];
      if (k.multi || k.n != 1) continue;
      uint8_t d = pDrive(k.c[0]), s = pSense(k.c[0]);
      if (!dSeen[d]) { dSeen[d] = true; dN++; }
      if (!sSeen[s]) { sSeen[s] = true; sN++; }
    }
    Serial.print("Diode cathode side (driven) has "); Serial.print(dN); Serial.println(" wires:");
    for (uint8_t r = 0; r < NPROBE; r++) if (dSeen[r]) { Serial.print("  "); printNet(r); Serial.println(); }
    Serial.print("Diode anode side (sensed) has "); Serial.print(sN); Serial.println(" wires:");
    for (uint8_t r = 0; r < NPROBE; r++) if (sSeen[r]) { Serial.print("  "); printNet(r); Serial.println(); }
    if (dN == 8 && sN == 4)
      Serial.println("8 driven x 4 sensed: the rows can join the shared strobe bus. Matches the plan.");
    else if (dN == 4 && sN == 8)
      Serial.println("4 driven x 8 sensed: reversed from the plan - tell Claude (use the extra-165 fallback).");
  }

  Serial.print("\nWires never used by any key: ");
  bool any = false;
  for (uint8_t i = 0; i < NPROBE; i++) {
    if (used[netOf[i]]) continue;
    if (any) Serial.print(", ");
    any = true;
    printProbe(i);
  }
  Serial.println(any ? "" : "none");
  Serial.println("========================================");
  Serial.println("Copy everything from REPORT down and paste it to Claude.");
}

void dumpMatrix() {
  scan(rawM);
  Serial.println("\nRaw matrix (driven wire: wires that went LOW)");
  for (uint8_t d = 0; d < NPROBE; d++) {
    if (!rawM[d]) continue;
    printProbe(d); Serial.print(": ");
    for (uint8_t s = 0; s < NPROBE; s++)
      if (rawM[d] >> s & 1) { printProbe(s); Serial.print(' '); }
    Serial.println();
  }
}

void printHelp() {
  Serial.println("\nLD-34 matrix discovery - Teensy 4.1");
  Serial.println("Commands: r = report   b = new baseline   c = clear key log   m = raw matrix   h = help");
}

void handleSerial() {
  while (Serial.available()) {
    char ch = Serial.read();
    switch (ch) {
      case 'r': case 'R': report(); break;
      case 'b': case 'B': takeBaseline(); break;
      case 'c': case 'C': clearKeys(); Serial.println("Key log cleared. Start again from the lowest key."); break;
      case 'm': case 'M': dumpMatrix(); break;
      case 'h': case 'H': printHelp(); break;
      default: break;
    }
  }
}

// ---------- main ----------
void setup() {
  Serial.begin(115200);
  releaseAll();
  while (!Serial && millis() < 5000) { }
  printHelp();
  takeBaseline();
}

void loop() {
  handleSerial();
  scan(rawM);
  Pair cur[MAX_PAIRS];
  uint8_t n = getPairs(rawM, cur);

  if (!sameList(cur, n, last, lastN)) {
    memcpy(last, cur, sizeof(Pair) * n);
    lastN = n;
    lastChange = millis();
    return;
  }
  if (millis() - lastChange < DEBOUNCE_MS) return;
  if (sameList(cur, n, deb, debN)) return;

  onChange(deb, debN, cur, n);
  memcpy(deb, cur, sizeof(Pair) * n);
  debN = n;
}
