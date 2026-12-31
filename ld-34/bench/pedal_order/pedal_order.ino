// LD-34 pedal order finder: press the 32 pedals from lowest to highest, get the note table.
//
// Wiring: the breadboard guide (breadboard-guide.html), same as the final pin map:
//   pedal rows (connector 1051 positions 1-8) -> T0..T7 = Teensy 0..7   (read, pull-ups)
//   pedal columns (positions 16-19)           -> C1..C4 = Teensy 36, 39, 40, 41 (driven LOW)
// The manuals can stay plugged in: only the pedal columns are driven here.
//
// BUILD: arduino-cli compile --fqbn teensy:avr:teensy41:usb=serial bench/pedal_order
// Serial monitor at any baud. Press each pedal once, lowest C first, one at a time.
// After pedal 32 the sketch prints PED_KEY[4][8]: paste it into breadboard_midi.
//
// COMMANDS (send + Enter):  u = undo last pedal   r = start again   p = print table now
//                           ? = help

#include <Arduino.h>

const uint8_t T_PIN[8] = {0, 1, 2, 3, 4, 5, 6, 7};
const uint8_t PED_PIN[4] = {36, 39, 40, 41};
const uint8_t NPED = 32;
const uint8_t NONE = 255;
const uint32_t DEB_MS = 10;

const char* NAMES[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

uint8_t key[4][8];          // pedal index 0..31 for each column/row pair, NONE = not yet pressed
uint8_t order[NPED][2];     // column,row of pedal n, for undo
uint8_t count = 0;
bool down[4][8];
uint32_t changed[4][8];

void pedalName(uint8_t n) { Serial.printf("%s%d", NAMES[n % 12], n / 12 + 2); }   // pedal 0 = C2 (note 36) ... 31 = G4, as in matrix_test

void reset() {
  memset(key, NONE, sizeof key);
  count = 0;
  Serial.println("\nPedal order: press the LOWEST pedal (C) first, then each pedal up to the top G, one at a time.");
  Serial.print("Next: pedal 1 ("); pedalName(0); Serial.println(")");
}

void printTable() {
  Serial.println("\n// Pedal order from bench/pedal_order. PED_KEY[column][row] = pedal 0..31 (0 = low C), 255 = not found.");
  Serial.println("const uint8_t PED_KEY[4][8] = {");
  for (uint8_t c = 0; c < 4; c++) {
    Serial.print("  {");
    for (uint8_t r = 0; r < 8; r++) Serial.printf("%3d%s", key[c][r], r < 7 ? ", " : "");
    Serial.printf("}%s   // C%d (Teensy %d), rows T0..T7\n", c < 3 ? "," : " ", c + 1, PED_PIN[c]);
  }
  Serial.println("};");
  if (count < NPED) Serial.printf("// Only %d of 32 pedals done so far.\n", count);
}

void pressed(uint8_t c, uint8_t r) {
  if (key[c][r] != NONE) {
    Serial.printf("  (already pedal %d: ", key[c][r] + 1); pedalName(key[c][r]);
    Serial.println(", ignored)");
    return;
  }
  if (count >= NPED) { Serial.println("  all 32 done; r to start again"); return; }
  key[c][r] = count; order[count][0] = c; order[count][1] = r;
  Serial.printf("Pedal %2d ", count + 1); pedalName(count);
  Serial.printf("  = column C%d (Teensy %d), row T%d (Teensy %d)\n", c + 1, PED_PIN[c], r, T_PIN[r]);
  count++;
  if (count == NPED) { Serial.println("\nAll 32 pedals found."); printTable(); }
  else { Serial.print("Next: pedal "); Serial.print(count + 1); Serial.print(" ("); pedalName(count); Serial.println(")"); }
}

void scan() {
  for (uint8_t c = 0; c < 4; c++) {
    pinMode(PED_PIN[c], OUTPUT);
    digitalWrite(PED_PIN[c], LOW);
    delayMicroseconds(10);
    for (uint8_t r = 0; r < 8; r++) {
      bool raw = !digitalRead(T_PIN[r]);
      if (raw != down[c][r] && millis() - changed[c][r] > DEB_MS) {
        down[c][r] = raw; changed[c][r] = millis();
        if (raw) pressed(c, r);
      }
    }
    pinMode(PED_PIN[c], INPUT_PULLUP);
    delayMicroseconds(10);
  }
}

void setup() {
  for (uint8_t c = 0; c < 4; c++) pinMode(PED_PIN[c], INPUT_PULLUP);
  for (uint8_t r = 0; r < 8; r++) pinMode(T_PIN[r], INPUT_PULLUP);
  Serial.begin(115200);
  while (!Serial && millis() < 4000) {}
  reset();
}

void loop() {
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == 'u' && count) {
      count--; key[order[count][0]][order[count][1]] = NONE;
      Serial.print("Undone. Next: pedal "); Serial.print(count + 1); Serial.print(" ("); pedalName(count); Serial.println(")");
    } else if (ch == 'r') reset();
    else if (ch == 'p') printTable();
    else if (ch == '?') Serial.println("u = undo last   r = start again   p = print table");
  }
  scan();
  delay(1);
}
