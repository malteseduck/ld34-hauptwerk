/*
  rodgers_tester.ino  -  Rodgers 770 conversion, Teensy 4.1
  ------------------------------------------------------------------
  Bench tester for keyboard boards built from CD4021 shift registers
  (8 key contacts per chip, chips chained, one data wire out).

  Arduino IDE + Teensyduino:  Board: Teensy 4.1,  USB Type: Serial.
  Open the Serial Monitor (any baud). Type a letter and press Enter.

  WIRING (see the build guide, "Build the tester"):
    Teensy pin 2  -> CLOCK   (CD4021 pin 10 on every chip)
    Teensy pin 3  -> LOAD    (CD4021 pin 9, P/S, on every chip)
    Teensy pin 4  -> DATA of the keyboard under test (Q8 of its last chip)
    Teensy pin 7  -> DATA of the self-test chip on the breadboard
    Pins 5 and 6 are read too, so a second and third keyboard can be
    plugged in later without changing anything.
    3.3V and GND power the keyboard board. NEVER connect the organ's own
    supply to anything: the Teensy is 3.3 V only.

  COMMANDS
    i  survey: how many bits each chain has, idle level, stuck bits
    d  dump the bits of every chain as they read right now
    w  walk: press every key once, lowest first, then send w again;
       prints the key map for rodgers_midi.ino
    h  help

  Everything else is automatic: every press and release is printed as
  "pin 4  bit 17 (chip 3 input P7)  PRESSED".
*/

#include <Arduino.h>

// ---------------- settings ----------------
const int  PIN_CLK  = 2;
const int  PIN_LOAD = 3;
const int  DATA_PINS[] = { 4, 5, 6, 7 };
const int  NCH = sizeof(DATA_PINS) / sizeof(DATA_PINS[0]);
const int  MAXBITS = 128;            // bits read per chain (16 chips)
const bool LOAD_ACTIVE_HIGH = true;  // CD4021: true.  74HC165: false.
const int  HALF_US = 5;              // half a clock period, microseconds
const int  DEBOUNCE_SCANS = 3;       // a bit must read the same this many scans

// ---------------- state ----------------
uint8_t raw[NCH][MAXBITS];     // this scan
uint8_t state[NCH][MAXBITS];   // debounced
uint8_t cnt[NCH][MAXBITS];
uint8_t idle[NCH][MAXBITS];    // level of each bit at the last survey
int     len[NCH];              // bits in each chain, 0 = nothing seen

bool    walking = false;
int     walkCh = -1;
int16_t walkMap[MAXBITS];
int     walkN = 0;

// ---------------- shift register ----------------
void scanInto(uint8_t out[][MAXBITS]) {
  // CD4021: P/S high copies the 8 contacts into each chip, low lets it shift.
  digitalWriteFast(PIN_LOAD, LOAD_ACTIVE_HIGH ? HIGH : LOW);
  delayMicroseconds(HALF_US);
  digitalWriteFast(PIN_LOAD, LOAD_ACTIVE_HIGH ? LOW : HIGH);
  delayMicroseconds(HALF_US);
  for (int b = 0; b < MAXBITS; b++) {
    // The first bit (last chip's P8) is on DATA before any clock.
    for (int c = 0; c < NCH; c++) out[c][b] = digitalReadFast(DATA_PINS[c]);
    digitalWriteFast(PIN_CLK, HIGH);
    delayMicroseconds(HALF_US);
    digitalWriteFast(PIN_CLK, LOW);
    delayMicroseconds(HALF_US);
  }
}

// bit 0 is P8 of the chip nearest the ribbon; bit 7 is its P1; bit 8 is P8 of the next chip
void describeBit(int b) {
  Serial.printf("bit %3d (chip %d input P%d)", b, b / 8 + 1, 8 - (b % 8));
}

// ---------------- survey ----------------
void survey() {
  static uint8_t first[NCH][MAXBITS];
  scanInto(first);
  delay(5);
  scanInto(raw);
  Serial.println();
  Serial.println(F("=== SURVEY (release every key and stop first) ==="));
  for (int c = 0; c < NCH; c++) {
    int pin = DATA_PINS[c];
    bool noisy = memcmp(first[c], raw[c], MAXBITS) != 0;
    uint8_t tail = raw[c][MAXBITS - 1];
    int end = MAXBITS - 1;
    while (end >= 0 && raw[c][end] == tail) end--;
    Serial.printf("pin %d: ", pin);
    if (noisy) {
      Serial.println(F("bits change between two reads with nothing pressed. Check GND, 3.3V and the LOAD and CLOCK wires."));
      len[c] = 0;
    } else if (end < 0) {
      Serial.printf("every bit reads %d. ", tail);
      if (tail == 0) Serial.println(F("Nothing connected, or the board is not powered, or the keys idle low (then hold the TOP key and send i again)."));
      else Serial.println(F("Board idles high but no end of chain was found: the chain is longer than 128 bits or its serial input is tied high."));
      len[c] = 0;
    } else {
      len[c] = ((end + 1) + 7) / 8 * 8;
      int ones = 0;
      for (int b = 0; b < len[c]; b++) ones += raw[c][b];
      bool idleHigh = ones * 2 >= len[c];
      Serial.printf("%d bits = %d chips. Keys idle %s, so a pressed key reads %d (activeLow = %s). After the chain the bits read %d.\n",
                    len[c], len[c] / 8, idleHigh ? "HIGH" : "LOW", idleHigh ? 0 : 1,
                    idleHigh ? "true" : "false", tail);
      for (int b = 0; b < len[c]; b++)
        if (raw[c][b] != (idleHigh ? 1 : 0)) {
          Serial.print(F("        already active: "));
          describeBit(b);
          Serial.println(F("  (held key, latched stop or stuck contact)"));
        }
    }
    memcpy(idle[c], raw[c], MAXBITS);
    memcpy(state[c], raw[c], MAXBITS);
    memset(cnt[c], 0, MAXBITS);
  }
  Serial.println(F("Press keys now. Every change is printed. Send h for help."));
}

void dump() {
  scanInto(raw);
  Serial.println();
  for (int c = 0; c < NCH; c++) {
    int n = len[c] ? len[c] : 32;
    Serial.printf("pin %d:", DATA_PINS[c]);
    for (int b = 0; b < n; b++) {
      if (b % 8 == 0) Serial.print(' ');
      Serial.print(raw[c][b]);
    }
    Serial.println(len[c] ? "" : "   (first 32 bits; no chain found)");
  }
}

// ---------------- walk ----------------
void walkStart() {
  walking = true; walkCh = -1; walkN = 0;
  Serial.println();
  Serial.println(F("=== WALK === Press every key once, LOWEST key first, one at a time."));
  Serial.println(F("Send w again after the top key."));
}

void walkEnd() {
  walking = false;
  Serial.println();
  if (walkCh < 0 || walkN == 0) { Serial.println(F("No keys recorded.")); return; }
  int pin = DATA_PINS[walkCh];
  Serial.printf("=== MAP: %d keys on pin %d ===\n", walkN, pin);
  bool linear = walkN > 1;
  int step = walkN > 1 ? walkMap[1] - walkMap[0] : 1;
  if (step != 1 && step != -1) linear = false;
  for (int k = 1; k < walkN && linear; k++) if (walkMap[k] - walkMap[k - 1] != step) linear = false;
  if (linear) {
    Serial.printf("The keys are in order: firstBit = %d, step = %d.\n", walkMap[0], step);
    Serial.printf("In rodgers_midi.ino set this division's line to:  ..., %d keys, ..., %d, %d, nullptr},\n",
                  walkN, walkMap[0], step);
  } else {
    Serial.println(F("The keys are not in a simple order. Paste this array into rodgers_midi.ino"));
    Serial.println(F("and put its name in the division's last field:"));
  }
  Serial.printf("const int16_t MAP_PIN%d[%d] = {", pin, walkN);
  for (int k = 0; k < walkN; k++) {
    if (k % 16 == 0) Serial.print("\n  ");
    Serial.print(walkMap[k]);
    if (k < walkN - 1) Serial.print(", ");
  }
  Serial.println("\n};");
}

void onChange(int c, int b, bool active) {
  Serial.printf("pin %d  ", DATA_PINS[c]);
  describeBit(b);
  Serial.println(active ? "  PRESSED" : "  released");
  if (!walking || !active) return;
  if (walkCh < 0) walkCh = c;
  if (c != walkCh) { Serial.println(F("   (other chain: ignored during the walk)")); return; }
  for (int k = 0; k < walkN; k++) if (walkMap[k] == b) { Serial.println(F("   (already recorded)")); return; }
  if (walkN < MAXBITS) {
    walkMap[walkN++] = b;
    Serial.printf("   key %d -> bit %d\n", walkN, b);
  }
}

void help() {
  Serial.println();
  Serial.println(F("i = survey   d = dump bits   w = start/finish a key walk   h = help"));
  Serial.printf("CLOCK pin %d, LOAD pin %d (%s), DATA pins", PIN_CLK, PIN_LOAD, LOAD_ACTIVE_HIGH ? "active high, CD4021" : "active low, 74HC165");
  for (int c = 0; c < NCH; c++) Serial.printf(" %d", DATA_PINS[c]);
  Serial.println();
}

// ---------------- main ----------------
void setup() {
  pinMode(PIN_CLK, OUTPUT);
  pinMode(PIN_LOAD, OUTPUT);
  digitalWriteFast(PIN_CLK, LOW);
  digitalWriteFast(PIN_LOAD, LOAD_ACTIVE_HIGH ? LOW : HIGH);
  for (int c = 0; c < NCH; c++) pinMode(DATA_PINS[c], INPUT_PULLDOWN);  // an empty input reads 0
  Serial.begin(115200);
  while (!Serial && millis() < 4000) {}
  Serial.println(F("rodgers_tester ready."));
  help();
  survey();
}

void loop() {
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == 'i') survey();
    else if (ch == 'd') dump();
    else if (ch == 'w') { if (walking) walkEnd(); else walkStart(); }
    else if (ch == 'h' || ch == '?') help();
  }

  scanInto(raw);
  for (int c = 0; c < NCH; c++) {
    if (!len[c]) continue;
    for (int b = 0; b < len[c]; b++) {
      if (raw[c][b] == state[c][b]) { cnt[c][b] = 0; continue; }
      if (++cnt[c][b] < DEBOUNCE_SCANS) continue;
      state[c][b] = raw[c][b];
      cnt[c][b] = 0;
      onChange(c, b, state[c][b] != idle[c][b]);
    }
  }
  delay(1);
}
