/*
  rodgers_midi.ino  -  Rodgers 770 conversion, Teensy 4.1
  ------------------------------------------------------------------
  USB-MIDI encoder for a console whose keyboards, pedal (and possibly
  stops) are read by chains of CD4021 shift registers on the original
  key-contact boards. One Teensy reads every chain at once and sends
  note on/off over USB. No MIDI shield, no MIDI-to-USB adapter.

  Arduino IDE + Teensyduino:  Board: Teensy 4.1,  USB Type: Serial + MIDI.
  Shows up as a MIDI device named "Rodgers 770" (see name.c, keep it in
  the same folder as this file).

  WIRING (see the build guide, "Build the encoder board"):
    pin 2 CLOCK (through 220 ohm) and pin 3 LOAD (through 220 ohm) go to
    every keyboard. DATA: Great pin 4, Swell pin 5, Pedal pin 6, spare
    chain (stops, pistons) pin 7. Expression wipers: A0 (pin 14), A1 (pin 15).

  SET UP (once, with rodgers_tester.ino):
    1. Run the tester's survey (i) with each keyboard plugged in: it prints
       the chain length and activeLow for each DATA pin. Put them below.
    2. Run its walk (w) on each keyboard: it prints firstBit and step, or a
       map array. Put them in that division's line below.

  SERIAL (any baud, Serial Monitor):  d = toggle printing of events, h = help
*/

#include <Arduino.h>

// ---------------- shift-register wiring ----------------
const int  PIN_CLK  = 2;
const int  PIN_LOAD = 3;
const bool LOAD_ACTIVE_HIGH = true;   // CD4021: true.  74HC165: false.
const int  HALF_US = 5;               // half a clock period; 5 us = 100 kHz, safe on long ribbons

// One entry per DATA wire: Teensy pin, and how many bits to read (8 per chip, 0 = unused).
struct Chain { int pin; int bits; };
Chain CHAINS[] = {
  { 4, 64 },   // chain 0: Great  (8 chips)
  { 5, 64 },   // chain 1: Swell  (8 chips)
  { 6, 32 },   // chain 2: Pedal  (4 chips)  <- set from the tester's survey
  { 7,  0 },   // chain 3: spare (stops / pistons), 0 = not read
};
const int NCHAIN = sizeof(CHAINS) / sizeof(CHAINS[0]);
const int MAXBITS = 128;

// ---------------- divisions ----------------
// Key k of a division (k = 0 for the lowest key) is bit  firstBit + k * step
// of its chain, or  map[k]  when map is not nullptr.
// activeLow = true when the tester's survey says "Keys idle HIGH".
struct Division {
  const char    *name;
  int            chain;      // index into CHAINS
  uint8_t        channel;    // MIDI channel 1-16
  uint8_t        firstNote;  // MIDI note of the lowest key (36 = C2)
  int            keys;
  bool           activeLow;
  int            firstBit;
  int            step;       // +1 or -1
  const int16_t *map;
};

// Paste map arrays from the tester's walk here when the keys are not in order, e.g.
// const int16_t MAP_PIN4[61] = { 63, 62, ... };

Division DIVS[] = {
  // name     chain ch  note keys activeLow firstBit step map
  { "Great",  0,    1,  36,  61,  true,     0,       1,   nullptr },
  { "Swell",  1,    2,  36,  61,  true,     0,       1,   nullptr },
  { "Pedal",  2,    3,  36,  32,  true,     0,       1,   nullptr },
  // Stops and pistons, if they arrive on a CD4021 chain on pin 7 (set CHAINS[3].bits too):
  // { "Stops", 3,    4,   0,  32,  true,     0,       1,   nullptr },
};
const int NDIV = sizeof(DIVS) / sizeof(DIVS[0]);
const int MAXKEYS = 128;
const uint8_t VELOCITY = 100;
const int DEBOUNCE_SCANS = 3;         // about 3 ms

// ---------------- expression shoes ----------------
const int     EXPR_USED = 0;          // set to 1 or 2 once the shoes are wired as potentiometers
const int     EXPR_PIN[2]    = { A0, A1 };
const uint8_t EXPR_CC[2]     = { 7, 11 };    // CC 7 and CC 11; learn them in Hauptwerk
const bool    EXPR_INVERT[2] = { false, false };  // true if the shoe reads 127 at the heel
const uint8_t EXPR_CHANNEL   = 5;

// ---------------- state ----------------
uint8_t bits[NCHAIN][MAXBITS];
bool    down[NDIV][MAXKEYS];
uint8_t cnt[NDIV][MAXKEYS];
int     exprLast[2] = { -1, -1 };
float   exprSmooth[2] = { 0, 0 };
bool    debugPrint = false;
int     maxBits = 0;

void scan() {
  digitalWriteFast(PIN_LOAD, LOAD_ACTIVE_HIGH ? HIGH : LOW);
  delayMicroseconds(HALF_US);
  digitalWriteFast(PIN_LOAD, LOAD_ACTIVE_HIGH ? LOW : HIGH);
  delayMicroseconds(HALF_US);
  for (int b = 0; b < maxBits; b++) {
    for (int c = 0; c < NCHAIN; c++)
      if (b < CHAINS[c].bits) bits[c][b] = digitalReadFast(CHAINS[c].pin);
    digitalWriteFast(PIN_CLK, HIGH);
    delayMicroseconds(HALF_US);
    digitalWriteFast(PIN_CLK, LOW);
    delayMicroseconds(HALF_US);
  }
}

int bitFor(const Division &d, int k) {
  return d.map ? d.map[k] : d.firstBit + k * d.step;
}

void checkKeys() {
  bool sent = false;
  for (int i = 0; i < NDIV; i++) {
    const Division &d = DIVS[i];
    const Chain &ch = CHAINS[d.chain];
    for (int k = 0; k < d.keys && k < MAXKEYS; k++) {
      int b = bitFor(d, k);
      if (b < 0 || b >= ch.bits) continue;
      bool now = d.activeLow ? bits[d.chain][b] == 0 : bits[d.chain][b] == 1;
      if (now == down[i][k]) { cnt[i][k] = 0; continue; }
      if (++cnt[i][k] < DEBOUNCE_SCANS) continue;
      cnt[i][k] = 0;
      down[i][k] = now;
      uint8_t note = d.firstNote + k;
      if (now) usbMIDI.sendNoteOn(note, VELOCITY, d.channel);
      else     usbMIDI.sendNoteOff(note, 0, d.channel);
      sent = true;
      if (debugPrint) Serial.printf("%s key %d (note %d, bit %d) %s\n", d.name, k + 1, note, b, now ? "on" : "off");
    }
  }
  if (sent) usbMIDI.send_now();
}

void checkExpression() {
  for (int e = 0; e < EXPR_USED; e++) {
    exprSmooth[e] += (analogRead(EXPR_PIN[e]) - exprSmooth[e]) * 0.2f;
    int v = (int)exprSmooth[e] >> 3;             // 10-bit reading -> 0..127
    if (EXPR_INVERT[e]) v = 127 - v;
    if (exprLast[e] < 0 || abs(v - exprLast[e]) >= 2 || (v != exprLast[e] && (v == 0 || v == 127))) {
      exprLast[e] = v;
      usbMIDI.sendControlChange(EXPR_CC[e], v, EXPR_CHANNEL);
      usbMIDI.send_now();
      if (debugPrint) Serial.printf("expression %d: CC %d = %d\n", e + 1, EXPR_CC[e], v);
    }
  }
}

void help() {
  Serial.println(F("rodgers_midi: d = print events on/off, h = help"));
  for (int i = 0; i < NDIV; i++)
    Serial.printf("  %-6s pin %d, MIDI ch %d, notes %d-%d\n", DIVS[i].name, CHAINS[DIVS[i].chain].pin,
                  DIVS[i].channel, DIVS[i].firstNote, DIVS[i].firstNote + DIVS[i].keys - 1);
}

void setup() {
  pinMode(PIN_CLK, OUTPUT);
  pinMode(PIN_LOAD, OUTPUT);
  digitalWriteFast(PIN_CLK, LOW);
  digitalWriteFast(PIN_LOAD, LOAD_ACTIVE_HIGH ? LOW : HIGH);
  for (int c = 0; c < NCHAIN; c++) {
    pinMode(CHAINS[c].pin, INPUT_PULLDOWN);
    if (CHAINS[c].bits > MAXBITS) CHAINS[c].bits = MAXBITS;
    if (CHAINS[c].bits > maxBits) maxBits = CHAINS[c].bits;
  }
  analogReadResolution(10);
  analogReadAveraging(8);
  for (int e = 0; e < EXPR_USED; e++) exprSmooth[e] = analogRead(EXPR_PIN[e]);
  Serial.begin(115200);
}

void loop() {
  static elapsedMicros since;
  while (usbMIDI.read()) {}           // ignore incoming MIDI
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'd') { debugPrint = !debugPrint; Serial.println(debugPrint ? "printing events" : "quiet"); }
    else if (c == 'h' || c == '?') help();
  }
  if (since < 1000) return;           // scan once a millisecond
  since = 0;
  scan();
  checkKeys();
  checkExpression();
}
