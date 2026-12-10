/*
  ==========================================================================
  rodgers_tester.ino
  Bench tester for Rodgers keyboard boards that use CD4021 shift registers
  ==========================================================================

  WHAT IT DOES
    Reads up to four chains of CD4021 shift registers and prints, in the
    Serial Monitor, how long each chain is and every key you press. It also
    records a "key walk" (press every key once, lowest first) and prints the
    key map that rodgers_midi.ino needs.

  HOW TO LOAD IT
    Arduino IDE with Teensy support installed.
      Tools > Board ............ Teensy 4.1
      Tools > USB Type ......... Serial
    Upload, then open Tools > Serial Monitor (any baud rate).

  WIRING (the build guide, "Build the tester", has the full layout)
    Teensy pin 2 ... CLOCK  -> CD4021 pin 10 on every chip
    Teensy pin 3 ... LOAD   -> CD4021 pin 9 (P/S) on every chip
    Teensy pin 4 ... DATA of the keyboard under test (Q8, pin 3, of its last chip)
    Teensy pin 7 ... DATA of the self-test chip on the breadboard
    Pins 5 and 6 are read too, so more keyboards can be plugged in later.
    The keyboard board is powered from the Teensy's 3.3V and GND pins.
    NEVER connect the organ's own power supply: the Teensy is 3.3 V only.

  COMMANDS (type a letter in the Serial Monitor and press Enter)
    i   survey: chain length, idle level and stuck bits of every chain
    d   dump: print every bit of every chain as it reads right now
    w   walk: start, press every key once (lowest first), send w again
    h   help

  HOW THE BITS ARE NUMBERED
    Bit 0 is input P8 of the chip whose Q8 reaches the ribbon ("chip 1").
    Bits 1..7 are its P7..P1. Bit 8 is P8 of the next chip up the chain,
    and so on. The tester prints both: "bit 17 (chip 3 input P7)".
*/

#include <Arduino.h>


// ==========================================================================
// SETTINGS
// ==========================================================================

const int  PIN_CLOCK = 2;
const int  PIN_LOAD  = 3;
const int  DATA_PINS[] = { 4, 5, 6, 7 };     // one per chain

const bool LOAD_ACTIVE_HIGH = true;    // CD4021: true.  74HC165: false.
const int  HALF_CLOCK_US    = 5;       // half a clock period: 5 us = 100 kHz
const int  MAX_BITS         = 128;     // bits read per chain (16 chips)
const int  DEBOUNCE_SCANS   = 3;       // a bit must read the same this many scans


// ==========================================================================
// STATE
// ==========================================================================

const int NUM_CHAINS = sizeof(DATA_PINS) / sizeof(DATA_PINS[0]);

uint8_t rawBits[NUM_CHAINS][MAX_BITS];     // this scan, as read
uint8_t stableBits[NUM_CHAINS][MAX_BITS];  // after debouncing
uint8_t changeCount[NUM_CHAINS][MAX_BITS]; // scans in a row that differed
uint8_t idleBits[NUM_CHAINS][MAX_BITS];    // what each bit read at the last survey
int     chainLength[NUM_CHAINS];           // bits in each chain; 0 = nothing found

// Key walk
bool    walking   = false;
int     walkChain = -1;          // the chain of the first key pressed
int16_t walkMap[MAX_BITS];       // walkMap[key] = bit, lowest key first
int     walkCount = 0;


// ==========================================================================
// READING THE SHIFT REGISTERS
// ==========================================================================

// Reads MAX_BITS bits from every chain into out[chain][bit].
// All chains share CLOCK and LOAD, so they are read at the same time.
void readChains(uint8_t out[][MAX_BITS]) {
  // A LOAD pulse copies every key contact into its chip at once.
  digitalWriteFast(PIN_LOAD, LOAD_ACTIVE_HIGH ? HIGH : LOW);
  delayMicroseconds(HALF_CLOCK_US);
  digitalWriteFast(PIN_LOAD, LOAD_ACTIVE_HIGH ? LOW : HIGH);
  delayMicroseconds(HALF_CLOCK_US);

  for (int bit = 0; bit < MAX_BITS; bit++) {
    // The current bit is already on DATA; read it, then clock in the next one.
    for (int c = 0; c < NUM_CHAINS; c++) {
      out[c][bit] = digitalReadFast(DATA_PINS[c]);
    }
    digitalWriteFast(PIN_CLOCK, HIGH);
    delayMicroseconds(HALF_CLOCK_US);
    digitalWriteFast(PIN_CLOCK, LOW);
    delayMicroseconds(HALF_CLOCK_US);
  }
}

// Prints "bit  17 (chip 3 input P7)".
void printBit(int bit) {
  Serial.printf("bit %3d (chip %d input P%d)", bit, bit / 8 + 1, 8 - (bit % 8));
}


// ==========================================================================
// SURVEY  (command i)
// ==========================================================================

// Reads every chain twice with nothing pressed and reports, per chain:
//   - noise   (the two reads differ: a loose wire)
//   - length  (where the bits stop changing: the end of the chain)
//   - whether keys idle HIGH or LOW, and any bit already active
// The bits it reads become the "idle" pattern that key presses are compared to.
void survey() {
  static uint8_t firstRead[NUM_CHAINS][MAX_BITS];
  readChains(firstRead);
  delay(5);
  readChains(rawBits);

  Serial.println();
  Serial.println(F("=== SURVEY (release every key and stop first) ==="));

  for (int c = 0; c < NUM_CHAINS; c++) {
    Serial.printf("pin %d: ", DATA_PINS[c]);
    chainLength[c] = 0;

    bool noisy = memcmp(firstRead[c], rawBits[c], MAX_BITS) != 0;

    // After the last chip, the chain shifts in its serial input (usually tied
    // low), so the bits end in a run of one value. Find where that run starts.
    uint8_t tailValue = rawBits[c][MAX_BITS - 1];
    int lastDifferent = MAX_BITS - 1;
    while (lastDifferent >= 0 && rawBits[c][lastDifferent] == tailValue) lastDifferent--;

    if (noisy) {
      Serial.println(F("bits change between two reads with nothing pressed. "
                       "Check the GND, 3.3V, LOAD and CLOCK wires."));
    } else if (lastDifferent < 0 && tailValue == 0) {
      Serial.println(F("every bit reads 0. Nothing connected, the board is not powered, "
                       "or the keys idle low (then hold the TOP key and send i again)."));
    } else if (lastDifferent < 0) {
      Serial.println(F("every bit reads 1. The chain is longer than 128 bits, "
                       "or its serial input is tied high."));
    } else {
      chainLength[c] = (lastDifferent + 1 + 7) / 8 * 8;   // round up to whole chips
      reportChain(c, tailValue);
    }

    memcpy(idleBits[c],   rawBits[c], MAX_BITS);
    memcpy(stableBits[c], rawBits[c], MAX_BITS);
    memset(changeCount[c], 0, MAX_BITS);
  }
  Serial.println(F("Press keys now. Every change is printed. Send h for help."));
}

// Second half of the survey for a chain that was found.
void reportChain(int c, uint8_t tailValue) {
  int len = chainLength[c];
  int ones = 0;
  for (int bit = 0; bit < len; bit++) ones += rawBits[c][bit];
  bool idleHigh = ones * 2 >= len;     // most keys are up, so the majority is "idle"

  Serial.printf("%d bits = %d chips. Keys idle %s, so a pressed key reads %d "
                "(activeLow = %s). After the chain the bits read %d.\n",
                len, len / 8, idleHigh ? "HIGH" : "LOW", idleHigh ? 0 : 1,
                idleHigh ? "true" : "false", tailValue);

  for (int bit = 0; bit < len; bit++) {
    if (rawBits[c][bit] != (idleHigh ? 1 : 0)) {
      Serial.print(F("        already active: "));
      printBit(bit);
      Serial.println(F("  (held key, latched stop or stuck contact)"));
    }
  }
}


// ==========================================================================
// DUMP  (command d)
// ==========================================================================

void dump() {
  readChains(rawBits);
  Serial.println();
  for (int c = 0; c < NUM_CHAINS; c++) {
    int count = chainLength[c] ? chainLength[c] : 32;
    Serial.printf("pin %d:", DATA_PINS[c]);
    for (int bit = 0; bit < count; bit++) {
      if (bit % 8 == 0) Serial.print(' ');   // a space between chips
      Serial.print(rawBits[c][bit]);
    }
    Serial.println(chainLength[c] ? "" : "   (first 32 bits; no chain found)");
  }
}


// ==========================================================================
// KEY WALK  (command w)
// ==========================================================================

void walkStart() {
  walking = true;
  walkChain = -1;
  walkCount = 0;
  Serial.println();
  Serial.println(F("=== WALK === Press every key once, LOWEST key first, one at a time."));
  Serial.println(F("Send w again after the top key."));
}

// Called for every press during a walk: records the bit of each new key.
void walkRecord(int c, int bit) {
  if (walkChain < 0) walkChain = c;        // the first key decides the chain
  if (c != walkChain) {
    Serial.println(F("   (other chain: ignored during the walk)"));
    return;
  }
  for (int k = 0; k < walkCount; k++) {
    if (walkMap[k] == bit) {
      Serial.println(F("   (already recorded)"));
      return;
    }
  }
  if (walkCount < MAX_BITS) {
    walkMap[walkCount++] = bit;
    Serial.printf("   key %d -> bit %d\n", walkCount, bit);
  }
}

// Ends the walk and prints the map in the form rodgers_midi.ino uses.
void walkEnd() {
  walking = false;
  Serial.println();
  if (walkChain < 0 || walkCount == 0) {
    Serial.println(F("No keys recorded."));
    return;
  }
  int pin = DATA_PINS[walkChain];
  Serial.printf("=== MAP: %d keys on pin %d ===\n", walkCount, pin);

  // Are the keys in a simple order (each key one bit up, or one bit down)?
  int  step = walkCount > 1 ? walkMap[1] - walkMap[0] : 1;
  bool inOrder = (step == 1 || step == -1);
  for (int k = 1; k < walkCount && inOrder; k++) {
    if (walkMap[k] - walkMap[k - 1] != step) inOrder = false;
  }

  if (inOrder) {
    Serial.printf("The keys are in order: firstBit = %d, step = %d.\n", walkMap[0], step);
    Serial.printf("In rodgers_midi.ino, give this division:  keys %d, firstBit %d, step %d, map nullptr\n",
                  walkCount, walkMap[0], step);
  } else {
    Serial.println(F("The keys are not in a simple order. Paste this array into rodgers_midi.ino"));
    Serial.println(F("and put its name in the division's map field:"));
  }
  Serial.printf("const int16_t MAP_PIN%d[%d] = {", pin, walkCount);
  for (int k = 0; k < walkCount; k++) {
    if (k % 16 == 0) Serial.print("\n  ");
    Serial.print(walkMap[k]);
    if (k < walkCount - 1) Serial.print(", ");
  }
  Serial.println("\n};");
}


// ==========================================================================
// KEY EVENTS
// ==========================================================================

// Called once per debounced change. active = the bit differs from its idle level.
void onChange(int c, int bit, bool active) {
  Serial.printf("pin %d  ", DATA_PINS[c]);
  printBit(bit);
  Serial.println(active ? "  PRESSED" : "  released");
  if (walking && active) walkRecord(c, bit);
}

// Compares this scan with the debounced state and reports changes that last
// DEBOUNCE_SCANS scans in a row (contact bounce lasts a millisecond or two).
void checkForChanges() {
  for (int c = 0; c < NUM_CHAINS; c++) {
    for (int bit = 0; bit < chainLength[c]; bit++) {
      if (rawBits[c][bit] == stableBits[c][bit]) {
        changeCount[c][bit] = 0;
        continue;
      }
      if (++changeCount[c][bit] < DEBOUNCE_SCANS) continue;
      stableBits[c][bit]  = rawBits[c][bit];
      changeCount[c][bit] = 0;
      onChange(c, bit, stableBits[c][bit] != idleBits[c][bit]);
    }
  }
}


// ==========================================================================
// SERIAL COMMANDS
// ==========================================================================

void printHelp() {
  Serial.println();
  Serial.println(F("i = survey   d = dump bits   w = start/finish a key walk   h = help"));
  Serial.printf("CLOCK pin %d, LOAD pin %d (%s), DATA pins", PIN_CLOCK, PIN_LOAD,
                LOAD_ACTIVE_HIGH ? "active high, CD4021" : "active low, 74HC165");
  for (int c = 0; c < NUM_CHAINS; c++) Serial.printf(" %d", DATA_PINS[c]);
  Serial.println();
}

void handleSerial() {
  while (Serial.available()) {
    switch (Serial.read()) {
      case 'i': survey(); break;
      case 'd': dump(); break;
      case 'w': walking ? walkEnd() : walkStart(); break;
      case 'h':
      case '?': printHelp(); break;
      default:  break;          // ignore Enter and anything else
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

  // Pull-downs: a DATA pin with nothing plugged in reads 0 instead of noise.
  for (int c = 0; c < NUM_CHAINS; c++) pinMode(DATA_PINS[c], INPUT_PULLDOWN);

  Serial.begin(115200);
  while (!Serial && millis() < 4000) {}     // wait up to 4 s for the Serial Monitor

  Serial.println(F("rodgers_tester ready."));
  printHelp();
  survey();
}

void loop() {
  handleSerial();
  readChains(rawBits);
  checkForChanges();
  delay(1);
}
