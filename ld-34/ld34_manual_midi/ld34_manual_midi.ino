/*
  ld34_manual_midi.ino  -  LD-34 Hauptwerk project, Teensy 4.1
  ------------------------------------------------------------------
  Scans one 61-key Fatar manual and sends USB MIDI note on/off.

  Arduino IDE + Teensyduino:  Board: Teensy 4.1,  USB Type: Serial + MIDI.
  Shows up as a MIDI device named "LD-34 Manual" (see name.c).

  WIRING: same as fatar_discovery.ino / ld34_manual_map.md.
    Each group of 8 keys has two drive lines: BR (first contact) and MK
    (bottom contact). We drive one line LOW at a time and read the 8 sense
    lines of that half of the keyboard with pull-ups. A closed contact pulls
    its sense line LOW through the key's diode.

  NOTE LOGIC (per key)
    TRIGGER_AT_MK = true  : note on when the bottom contact (MK) closes,
                            note off when the first contact (BR) opens.
                            Velocity from the BR -> MK travel time.
    TRIGGER_AT_MK = false : note on when BR closes, off when BR opens
                            (higher, more organ-like trigger point).

  SERIAL (any baud):  d = toggle printing of note events   h = help
*/

#include <Arduino.h>

// ---------------- settings ----------------
const uint8_t MIDI_CHANNEL  = 1;
const uint8_t LOWEST_NOTE   = 36;     // key 1 = C2 (MIDI 36) for a C-C 61-key manual
const bool    TRIGGER_AT_MK = true;
const uint8_t FIXED_VELOCITY = 100;   // used when TRIGGER_AT_MK is false
const uint8_t DEBOUNCE_SCANS = 2;     // a contact must read the same this many scans
const uint32_t SETTLE_US    = 8;      // wait after driving a line before reading

// ---------------- wiring (from ld34_manual_map.md) ----------------
const uint8_t NKEYS = 61;
const uint8_t NGROUPS = 8;

const uint8_t BR_PIN[NGROUPS] = { 38, 14, 18, 22, 12,  8, 4, 0 };
const uint8_t MK_PIN[NGROUPS] = { 36, 40, 16, 20, 25, 10, 6, 2 };

// Sense pins by key position 0..7; groups 0-3 use the low set, 4-7 the high set.
const uint8_t SENSE_LO[8] = { 37, 39, 41, 15, 17, 19, 21, 23 };
const uint8_t SENSE_HI[8] = { 26, 24, 11,  9,  7,  5,  3,  1 };

// ---------------- state ----------------
enum KeyState : uint8_t { UP, HALF, DOWN };   // HALF = BR closed, waiting for MK

struct Contact { bool stable; bool raw; uint8_t count; };

Contact  br[NKEYS], mk[NKEYS];
KeyState state[NKEYS];
uint32_t brTime[NKEYS];
bool     debugPrint = true;

// ---------------- helpers ----------------
inline const uint8_t *senseFor(uint8_t g) { return g < 4 ? SENSE_LO : SENSE_HI; }

void idleAll() {
  for (uint8_t g = 0; g < NGROUPS; g++) {
    pinMode(BR_PIN[g], INPUT_PULLUP);
    pinMode(MK_PIN[g], INPUT_PULLUP);
  }
  for (uint8_t i = 0; i < 8; i++) {
    pinMode(SENSE_LO[i], INPUT_PULLUP);
    pinMode(SENSE_HI[i], INPUT_PULLUP);
  }
}

// Drive one line LOW, return a bitmask of the 8 sense lines that read LOW.
uint8_t readLine(uint8_t drivePin, const uint8_t *sense) {
  pinMode(drivePin, OUTPUT);
  digitalWriteFast(drivePin, LOW);
  delayMicroseconds(SETTLE_US);
  uint8_t m = 0;
  for (uint8_t i = 0; i < 8; i++)
    if (!digitalReadFast(sense[i])) m |= 1 << i;
  pinMode(drivePin, INPUT_PULLUP);   // release; pull-up brings it back high
  return m;
}

// Returns true if the debounced value changed.
bool debounce(Contact &c, bool now) {
  if (now == c.stable) { c.count = 0; c.raw = now; return false; }
  if (now != c.raw) { c.raw = now; c.count = 1; return false; }
  if (++c.count >= DEBOUNCE_SCANS) { c.stable = now; c.count = 0; return true; }
  return false;
}

uint8_t velocityFrom(uint32_t us) {
  // ~2 ms (fast) -> 127, ~80 ms (slow) -> 20, linear in between
  const uint32_t FAST = 2000, SLOW = 80000;
  if (us <= FAST) return 127;
  if (us >= SLOW) return 20;
  return 127 - (uint8_t)((us - FAST) * 107 / (SLOW - FAST));
}

void noteOn(uint8_t k, uint8_t vel) {
  usbMIDI.sendNoteOn(LOWEST_NOTE + k, vel, MIDI_CHANNEL);
  if (debugPrint) Serial.printf("ON  key %2d  note %3d  vel %3d\n", k + 1, LOWEST_NOTE + k, vel);
}

void noteOff(uint8_t k) {
  usbMIDI.sendNoteOff(LOWEST_NOTE + k, 0, MIDI_CHANNEL);
  if (debugPrint) Serial.printf("OFF key %2d  note %3d\n", k + 1, LOWEST_NOTE + k);
}

void updateKey(uint8_t k, bool brChanged, bool mkChanged) {
  bool b = br[k].stable, m = mk[k].stable;

  if (!TRIGGER_AT_MK) {
    if (brChanged) { if (b) noteOn(k, FIXED_VELOCITY); else noteOff(k); }
    return;
  }

  switch (state[k]) {
    case UP:
      if (b) { state[k] = HALF; brTime[k] = micros(); }
      if (b && m) { noteOn(k, 127); state[k] = DOWN; }       // both in one scan: fastest
      break;
    case HALF:
      if (!b) state[k] = UP;                                  // came back up, no note
      else if (m) { noteOn(k, velocityFrom(micros() - brTime[k])); state[k] = DOWN; }
      break;
    case DOWN:
      if (!b) { noteOff(k); state[k] = UP; }                  // off when BR opens
      break;
  }
  (void)mkChanged;
}

void scan() {
  bool any = false;
  for (uint8_t g = 0; g < NGROUPS; g++) {
    const uint8_t *sense = senseFor(g);
    uint8_t brMask = readLine(BR_PIN[g], sense);
    uint8_t mkMask = readLine(MK_PIN[g], sense);
    for (uint8_t p = 0; p < 8; p++) {
      uint8_t k = g * 8 + p;
      if (k >= NKEYS) break;
      bool bc = debounce(br[k], brMask >> p & 1);
      bool mc = debounce(mk[k], mkMask >> p & 1);
      if (bc || mc) { updateKey(k, bc, mc); any = true; }
    }
  }
  if (any) usbMIDI.send_now();
}

void printHelp() {
  Serial.println("\nLD-34 manual -> USB MIDI");
  Serial.printf("Channel %d, key 1 = note %d, trigger at %s\n",
                MIDI_CHANNEL, LOWEST_NOTE, TRIGGER_AT_MK ? "MK (bottom), off at BR" : "BR (first contact)");
  Serial.println("Commands: d = toggle note printing   h = help");
}

// ---------------- main ----------------
void setup() {
  Serial.begin(115200);
  idleAll();
  for (uint8_t k = 0; k < NKEYS; k++) { br[k] = {false, false, 0}; mk[k] = {false, false, 0}; state[k] = UP; }
  delay(300);
  printHelp();
}

void loop() {
  scan();
  while (usbMIDI.read()) { }          // drain incoming MIDI
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'd' || c == 'D') { debugPrint = !debugPrint; Serial.printf("Note printing %s\n", debugPrint ? "on" : "off"); }
    if (c == 'h' || c == 'H') printHelp();
  }
}
