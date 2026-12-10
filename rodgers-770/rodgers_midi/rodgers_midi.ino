/*
  ==========================================================================
  rodgers_midi.ino
  USB-MIDI encoder for a Rodgers console with CD4021 keyboard boards
  ==========================================================================

  WHAT IT DOES
    The keyboards (and pedal) of the console are read by chains of CD4021
    shift registers on their original key-contact boards. One Teensy reads
    every chain at once, about once a millisecond, and sends a MIDI note on
    or note off over USB whenever a key goes down or up. Optional: two
    expression shoes (potentiometers) sent as MIDI controllers.

  HOW TO LOAD IT
    Keep name.c in the same folder as this file (the folder must be named
    rodgers_midi). Arduino IDE with Teensy support installed:
      Tools > Board ............ Teensy 4.1
      Tools > USB Type ......... Serial + MIDI
    After upload the Teensy shows up as a MIDI device named "Rodgers 770".

  WIRING (the build guide, "Build the encoder board", has the full layout)
    Teensy pin 2 ... CLOCK, through a 220 ohm resistor, to every keyboard
    Teensy pin 3 ... LOAD,  through a 220 ohm resistor, to every keyboard
    Teensy pin 4 ... DATA from the Great
    Teensy pin 5 ... DATA from the Swell
    Teensy pin 6 ... DATA from the Pedal
    Teensy pin 7 ... DATA from a spare chain (stops, pistons), if any
    Teensy A0 / A1 . expression shoe wipers (pins 14 and 15)

  SETTING IT UP (once, with rodgers_tester.ino)
    1. Run the tester's survey (i) with each keyboard plugged in. For each
       DATA pin it prints the chain length and activeLow. Put them in
       CHAINS and DIVISIONS below.
    2. Run the tester's walk (w) on each keyboard. It prints firstBit and
       step, or a map array. Put them in that keyboard's DIVISIONS line.

  SERIAL MONITOR (optional, any baud)
    d   print every note and controller as it is sent (on/off)
    h   help: shows the settings in use
*/

#include <Arduino.h>


// ==========================================================================
// SETTINGS: SHIFT-REGISTER WIRING
// ==========================================================================

const int  PIN_CLOCK = 2;
const int  PIN_LOAD  = 3;
const bool LOAD_ACTIVE_HIGH = true;   // CD4021: true.  74HC165: false.
const int  HALF_CLOCK_US    = 5;      // half a clock period: 5 us = 100 kHz, safe on long ribbons

// One line per DATA wire: the Teensy pin, and how many bits to read
// (8 per chip; 0 = not connected, not read). The tester's survey gives the bits.
struct Chain {
  int pin;
  int bits;
};

Chain CHAINS[] = {
  //  pin  bits
  {   4,   64 },   // chain 0: Great  (8 chips)
  {   5,   64 },   // chain 1: Swell  (8 chips)
  {   6,   32 },   // chain 2: Pedal  (4 chips: check with the tester)
  {   7,    0 },   // chain 3: spare, for stops or pistons
};


// ==========================================================================
// SETTINGS: DIVISIONS (keyboards, pedal, stops)
// ==========================================================================

// Which bit belongs to which key. For key k (k = 0 is the lowest key):
//   if map is nullptr:  bit = firstBit + k * step      (step is +1 or -1)
//   otherwise:          bit = map[k]
// activeLow = true when the tester's survey says "Keys idle HIGH".
struct Division {
  const char    *name;
  int            chain;       // which line of CHAINS
  uint8_t        channel;     // MIDI channel, 1-16
  uint8_t        firstNote;   // MIDI note of the lowest key (36 = C2)
  int            keys;        // number of keys
  bool           activeLow;
  int            firstBit;
  int            step;
  const int16_t *map;
};

// When the walk says the keys are not in order, paste its array here and put
// its name in the map field, for example:
//   const int16_t MAP_PIN4[61] = { 63, 62, 61, ... };

Division DIVISIONS[] = {
  //  name      chain  channel  firstNote  keys  activeLow  firstBit  step  map
  { "Great",    0,     1,       36,        61,   true,      0,        1,    nullptr },
  { "Swell",    1,     2,       36,        61,   true,      0,        1,    nullptr },
  { "Pedal",    2,     3,       36,        32,   true,      0,        1,    nullptr },
  // Stops and pistons, if they arrive on a CD4021 chain on pin 7
  // (also set CHAINS line 3 to the number of bits):
  // { "Stops",  3,     4,        0,        32,   true,      0,        1,    nullptr },
};

const uint8_t NOTE_VELOCITY  = 100;
const int     DEBOUNCE_SCANS = 3;     // a key must read the same 3 scans (about 3 ms)


// ==========================================================================
// SETTINGS: EXPRESSION SHOES
// ==========================================================================

// Set EXPRESSION_COUNT to 1 or 2 once the shoes are wired as potentiometers
// (wiper to A0 / A1, ends to 3.3V and GND). Each shoe sends a MIDI controller.
const int     EXPRESSION_COUNT   = 0;
const int     EXPRESSION_PIN[2]  = { A0, A1 };
const uint8_t EXPRESSION_CC[2]   = { 7, 11 };          // controller numbers
const bool    EXPRESSION_FLIP[2] = { false, false };   // true if it reads 127 at the heel
const uint8_t EXPRESSION_CHANNEL = 5;


// ==========================================================================
// STATE
// ==========================================================================

const int NUM_CHAINS    = sizeof(CHAINS) / sizeof(CHAINS[0]);
const int NUM_DIVISIONS = sizeof(DIVISIONS) / sizeof(DIVISIONS[0]);
const int MAX_BITS = 128;       // longest chain supported (16 chips)
const int MAX_KEYS = 128;       // most keys in one division

uint8_t chainBits[NUM_CHAINS][MAX_BITS];      // the last scan, as read
bool    keyDown[NUM_DIVISIONS][MAX_KEYS];     // debounced: is the key down?
uint8_t changeCount[NUM_DIVISIONS][MAX_KEYS]; // scans in a row that disagreed
int     bitsToRead = 0;                       // the longest chain

float   expressionSmooth[2] = { 0, 0 };
int     expressionSent[2]   = { -1, -1 };     // last value sent; -1 = none yet

bool    printEvents = false;


// ==========================================================================
// READING THE SHIFT REGISTERS
// ==========================================================================

// Reads every chain into chainBits[chain][bit]. All chains share CLOCK and
// LOAD, so one pass reads them all; it takes about 0.65 ms for 64 bits.
void readChains() {
  // A LOAD pulse copies every key contact into its chip at once.
  digitalWriteFast(PIN_LOAD, LOAD_ACTIVE_HIGH ? HIGH : LOW);
  delayMicroseconds(HALF_CLOCK_US);
  digitalWriteFast(PIN_LOAD, LOAD_ACTIVE_HIGH ? LOW : HIGH);
  delayMicroseconds(HALF_CLOCK_US);

  for (int bit = 0; bit < bitsToRead; bit++) {
    // The current bit is already on DATA; read it, then clock in the next one.
    for (int c = 0; c < NUM_CHAINS; c++) {
      if (bit < CHAINS[c].bits) chainBits[c][bit] = digitalReadFast(CHAINS[c].pin);
    }
    digitalWriteFast(PIN_CLOCK, HIGH);
    delayMicroseconds(HALF_CLOCK_US);
    digitalWriteFast(PIN_CLOCK, LOW);
    delayMicroseconds(HALF_CLOCK_US);
  }
}


// ==========================================================================
// KEYS -> MIDI NOTES
// ==========================================================================

// The chain bit that holds key k of a division.
int bitForKey(const Division &d, int k) {
  return d.map ? d.map[k] : d.firstBit + k * d.step;
}

// Sends a note on or off for every key whose state has changed and stayed
// changed for DEBOUNCE_SCANS scans in a row.
void sendKeyChanges() {
  bool sentSomething = false;

  for (int i = 0; i < NUM_DIVISIONS; i++) {
    const Division &d = DIVISIONS[i];
    const Chain &chain = CHAINS[d.chain];

    for (int k = 0; k < d.keys && k < MAX_KEYS; k++) {
      int bit = bitForKey(d, k);
      if (bit < 0 || bit >= chain.bits) continue;        // key not on this chain

      uint8_t level = chainBits[d.chain][bit];
      bool down = d.activeLow ? (level == 0) : (level == 1);

      if (down == keyDown[i][k]) {                         // no change
        changeCount[i][k] = 0;
        continue;
      }
      if (++changeCount[i][k] < DEBOUNCE_SCANS) continue;  // not settled yet

      changeCount[i][k] = 0;
      keyDown[i][k] = down;
      uint8_t note = d.firstNote + k;
      if (down) usbMIDI.sendNoteOn(note, NOTE_VELOCITY, d.channel);
      else      usbMIDI.sendNoteOff(note, 0, d.channel);
      sentSomething = true;

      if (printEvents) {
        Serial.printf("%s key %d (note %d, bit %d) %s\n",
                      d.name, k + 1, note, bit, down ? "on" : "off");
      }
    }
  }
  if (sentSomething) usbMIDI.send_now();   // don't wait for the USB buffer to fill
}


// ==========================================================================
// EXPRESSION SHOES -> MIDI CONTROLLERS
// ==========================================================================

// Smooths each pot reading and sends a controller when it moves by 2 or more
// (or reaches either end), so a resting shoe sends nothing.
void sendExpressionChanges() {
  for (int e = 0; e < EXPRESSION_COUNT; e++) {
    expressionSmooth[e] += (analogRead(EXPRESSION_PIN[e]) - expressionSmooth[e]) * 0.2f;

    int value = (int)expressionSmooth[e] >> 3;      // 10-bit reading -> 0..127
    if (EXPRESSION_FLIP[e]) value = 127 - value;

    bool first   = expressionSent[e] < 0;
    bool moved   = abs(value - expressionSent[e]) >= 2;
    bool hitEnd  = value != expressionSent[e] && (value == 0 || value == 127);
    if (!(first || moved || hitEnd)) continue;

    expressionSent[e] = value;
    usbMIDI.sendControlChange(EXPRESSION_CC[e], value, EXPRESSION_CHANNEL);
    usbMIDI.send_now();
    if (printEvents) Serial.printf("expression %d: CC %d = %d\n", e + 1, EXPRESSION_CC[e], value);
  }
}


// ==========================================================================
// SERIAL COMMANDS
// ==========================================================================

void printHelp() {
  Serial.println(F("rodgers_midi: d = print events on/off, h = help"));
  for (int i = 0; i < NUM_DIVISIONS; i++) {
    const Division &d = DIVISIONS[i];
    Serial.printf("  %-6s DATA pin %d, MIDI channel %d, notes %d-%d\n",
                  d.name, CHAINS[d.chain].pin, d.channel, d.firstNote, d.firstNote + d.keys - 1);
  }
}

void handleSerial() {
  while (Serial.available()) {
    switch (Serial.read()) {
      case 'd':
        printEvents = !printEvents;
        Serial.println(printEvents ? "printing events" : "quiet");
        break;
      case 'h':
      case '?':
        printHelp();
        break;
      default:
        break;            // ignore Enter and anything else
    }
  }
}


// ==========================================================================
// SETUP AND LOOP
// ==========================================================================

void setup() {
  pinMode(PIN_CLOCK, OUTPUT);
  pinMode(PIN_LOAD, OUTPUT);
  digitalWriteFast(PIN_CLOCK, LOW);
  digitalWriteFast(PIN_LOAD, LOAD_ACTIVE_HIGH ? LOW : HIGH);

  for (int c = 0; c < NUM_CHAINS; c++) {
    pinMode(CHAINS[c].pin, INPUT_PULLDOWN);      // an unplugged chain reads 0
    if (CHAINS[c].bits > MAX_BITS) CHAINS[c].bits = MAX_BITS;
    if (CHAINS[c].bits > bitsToRead) bitsToRead = CHAINS[c].bits;
  }

  analogReadResolution(10);
  analogReadAveraging(8);
  for (int e = 0; e < EXPRESSION_COUNT; e++) expressionSmooth[e] = analogRead(EXPRESSION_PIN[e]);

  Serial.begin(115200);
}

void loop() {
  static elapsedMicros sinceScan;

  while (usbMIDI.read()) {}      // incoming MIDI is not used; read it so it doesn't pile up
  handleSerial();

  if (sinceScan < 1000) return;  // scan once a millisecond
  sinceScan = 0;

  readChains();
  sendKeyChanges();
  sendExpressionChanges();
}
