// LD-34 bench test: 74HC165 chain for pistons, stops and toe studs -> serial log + USB MIDI.
//
// WIRING (same pins as the final build, board C):
//   Teensy 13 -> SH/LD (pin 1) of every chip        LOAD
//   Teensy 37 -> CLK (pin 2) of every chip           CLK
//   Teensy 38 <- QH (pin 9) of U1                    DATA
//   U2 QH (9) -> U1 DS (10), U3 QH -> U2 DS, ...; DS (10) of the LAST chip -> GND
//   Each chip: VCC (16) -> 3.3V, GND (8) -> GND, CLK INH (15) -> GND, 100 nF VCC-GND at the chip
//   Each input A..H (pins 11,12,13,14,3,4,5,6) -> 10 k to 3.3V, and to a switch whose other
//   side goes to GND. Open = 1, closed = 0.
//   3.3 V ONLY, from the Teensy's 3.3V pin. Never 5 V.
//
// Input numbering: U1-A = 0 ... U1-H = 7, U2-A = 8 ... (shown as "U2-C (10)").
// MIDI: input n -> note 36+n on channel 5 (on = closed).
//
// BUILD: arduino-cli compile --fqbn teensy:avr:teensy41:usb=serialmidi bench/shiftreg_test
//
// AT START-UP (all switches open): the sketch counts the chips (each reads 0xFF; past the
// end of the chain the grounded DS reads 0x00). Then every switch change is printed.
//
// COMMANDS (send + Enter):
//   i = raw input bits per chip      l = list every input closed since reset (for counting
//   r = reset the list                     pistons/stops: press each one once, then 'l')
//   c = re-count chips (all open!)   n<num> = force chip count   k<ms> = debounce (default 5)
//   u<us> = clock half-period (default 2)   m = MIDI on/off   ? = help

#include <Arduino.h>

constexpr uint8_t LOAD = 13, CLK = 37, DATA = 38;
constexpr uint8_t MAXCHIPS = 8;
constexpr uint8_t MAXIN = MAXCHIPS * 8;

uint8_t chips = 4;
uint32_t halfUs = 2, debMs = 5;
bool midiOn = true;
bool state[MAXIN], everClosed[MAXIN];
uint8_t cnt[MAXIN];
uint32_t errors = 0;

const char LETTER[] = "ABCDEFGH";

// Reads n chips into raw[] (bit = input index; 1 = open). Returns bytes per chip in b[].
void readChain(uint8_t n, uint8_t* b) {
  digitalWriteFast(LOAD, LOW);
  delayMicroseconds(halfUs);
  digitalWriteFast(LOAD, HIGH);
  delayMicroseconds(halfUs);
  for (uint8_t c = 0; c < n; c++) {
    uint8_t v = 0;
    for (uint8_t k = 0; k < 8; k++) {        // QH first = input H
      if (digitalReadFast(DATA)) v |= 1 << (7 - k);
      digitalWriteFast(CLK, HIGH);
      delayMicroseconds(halfUs);
      digitalWriteFast(CLK, LOW);
      delayMicroseconds(halfUs);
    }
    b[c] = v;                                // bit 0 = A ... bit 7 = H
  }
}

void name(uint8_t in, char* out) { snprintf(out, 12, "U%d-%c (%d)", in / 8 + 1, LETTER[in % 8], in); }

void countChips() {
  uint8_t b[MAXCHIPS + 1];
  readChain(MAXCHIPS + 1, b);
  uint8_t n = 0;
  while (n <= MAXCHIPS && b[n] != 0x00) n++;
  Serial.print("Chain bytes:");
  for (uint8_t i = 0; i <= MAXCHIPS; i++) Serial.printf(" %02X", b[i]);
  Serial.println();
  if (n == 0) Serial.println("No chips found: DATA reads 0. Check 3.3V/GND to U1, LOAD, CLK, DATA wires.");
  else if (n > MAXCHIPS) { Serial.println("Never reached a 00 byte: is DS of the LAST chip tied to GND?"); n = MAXCHIPS; }
  else Serial.printf("%d chip(s) found = %d inputs.\n", n, n * 8);
  for (uint8_t c = 0; c < n; c++) if (b[c] != 0xFF) {
    Serial.printf("  U%d is not all-open (%02X): a switch is closed, or an input has no pull-up.\n", c + 1, b[c]);
  }
  chips = n ? n : 1;
  // Read twice more and compare: a mismatch with nothing moving means clock trouble.
  uint8_t x[MAXCHIPS], y[MAXCHIPS];
  int bad = 0;
  for (int i = 0; i < 200; i++) { readChain(chips, x); readChain(chips, y); if (memcmp(x, y, chips)) bad++; }
  Serial.printf("Stability: %d of 200 read pairs differed%s\n", bad,
                bad ? " <- double clocking or loose wire: try u5, a 100 ohm resistor in CLK" : " (good)");
  for (uint8_t i = 0; i < MAXIN; i++) { state[i] = false; cnt[i] = 0; }
}

void printRaw() {
  uint8_t b[MAXCHIPS];
  readChain(chips, b);
  for (uint8_t c = 0; c < chips; c++) {
    Serial.printf("U%d  A B C D E F G H\n    ", c + 1);
    for (uint8_t k = 0; k < 8; k++) Serial.print(b[c] & (1 << k) ? "- " : "X ");
    Serial.println();
  }
  Serial.println("(X = closed)");
}

void listEver() {
  int n = 0;
  char nm[12];
  Serial.print("Closed since reset:");
  for (uint8_t i = 0; i < chips * 8; i++) if (everClosed[i]) { name(i, nm); Serial.printf("  %s", nm); n++; }
  Serial.printf("\n= %d different inputs.\n", n);
}

void handle(String l) {
  l.trim();
  if (!l.length()) return;
  long v = l.substring(1).toInt();
  switch (l[0]) {
    case 'i': printRaw(); break;
    case 'l': listEver(); break;
    case 'r': memset(everClosed, 0, sizeof everClosed); Serial.println("list cleared"); break;
    case 'c': countChips(); break;
    case 'n': if (v >= 1 && v <= MAXCHIPS) chips = v; Serial.printf("chips = %d\n", chips); break;
    case 'k': if (v >= 1 && v <= 50) debMs = v; Serial.printf("debounce %lu ms\n", debMs); break;
    case 'u': if (v >= 1 && v <= 100) halfUs = v; Serial.printf("clock half-period %lu us\n", halfUs); break;
    case 'm': midiOn = !midiOn; Serial.printf("MIDI %s\n", midiOn ? "on" : "off"); break;
    default: Serial.println("i=raw l=list closed r=reset list c=count chips n<num> k<ms> u<us> m=midi");
  }
}

void setup() {
  pinMode(LOAD, OUTPUT); digitalWriteFast(LOAD, HIGH);
  pinMode(CLK, OUTPUT);  digitalWriteFast(CLK, LOW);
  pinMode(DATA, INPUT_PULLDOWN);             // a missing chain reads 0, not noise
  Serial.begin(115200);
  while (!Serial && millis() < 4000) {}
  Serial.println("\nLD-34 shift-register test. All switches OPEN for the chip count...");
  delay(500);
  countChips();
  Serial.println("Press switches. MIDI: input n -> note 36+n, channel 5.");
}

void loop() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') { handle(line); line = ""; } else line += c;
  }
  while (usbMIDI.read()) {}
  static uint32_t next = 0;
  if ((int32_t)(micros() - next) < 0) return;
  next = micros() + 1000;
  uint8_t b[MAXCHIPS];
  readChain(chips, b);
  char nm[12];
  for (uint8_t i = 0; i < chips * 8; i++) {
    bool closed = !(b[i / 8] & (1 << (i % 8)));
    if (closed != state[i]) {
      if (++cnt[i] >= debMs) {
        state[i] = closed; cnt[i] = 0;
        if (closed) everClosed[i] = true;
        name(i, nm);
        Serial.printf("%s %s\n", nm, closed ? "CLOSED" : "open");
        if (midiOn) closed ? usbMIDI.sendNoteOn(36 + i, 100, 5) : usbMIDI.sendNoteOff(36 + i, 0, 5);
      }
    } else cnt[i] = 0;
  }
}
