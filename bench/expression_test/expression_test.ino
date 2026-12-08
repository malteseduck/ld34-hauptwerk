// LD-34 bench test: expression shoes (pots) -> serial bars + USB MIDI CC.
//
// WIRING, per shoe (E1, E2, E3):
//   outer lug -> Teensy 3.3V      middle lug (wiper) -> Teensy 14 / 15 / 16 (A0 / A1 / A2)
//   other outer lug -> GND        100 nF from the wiper pin to GND, close to the Teensy
//   3.3 V ONLY. Never 5 V on the pots: the analog pins are not 5 V tolerant.
//   A shoe that reads 127 at the heel: swap its 3.3V and GND wires.
//
// Output every 200 ms per shoe: smoothed raw value (0-1023), lowest/highest seen,
// noise (peak-to-peak of the last 0.25 s with the shoe still), MIDI value and a bar.
// MIDI: E1/E2/E3 -> CC 1/2/3 on channel 6, sent only when the value changes.
//
// BUILD: arduino-cli compile --fqbn teensy:avr:teensy41:usb=serialmidi bench/expression_test
//
// TESTS: rock each shoe slowly heel to toe several times: lo should get near 0 and hi near
// 1023 (if not, the shoe uses only part of the pot's track: the firmware will calibrate);
// value should move smoothly with no jumps (worn track); with the shoe still, noise
// should stay under about 8 and the MIDI value should not flicker.
//
// COMMANDS: c = reset lowest/highest   q = quiet (print only on change)   m = MIDI on/off

#include <Arduino.h>

const uint8_t PIN[3] = {14, 15, 16};
constexpr uint8_t WIN = 50;                  // 50 samples x 5 ms = 0.25 s noise window

float smooth[3];
int lo[3], hi[3], last[3] = {-1, -1, -1}, lastRaw[3];
bool pending = false;
int win[3][WIN];
uint8_t wi = 0;
bool quiet = false, midiOn = true;

void resetCal() { for (int i = 0; i < 3; i++) { lo[i] = 1023; hi[i] = 0; } Serial.println("lowest/highest reset"); }

int toMidi(int i, int raw) {
  int a = lo[i], b = hi[i];
  if (b - a < 100) { a = 0; b = 1023; }      // not rocked yet: use the full range
  int v = (long)(raw - a) * 127 / (b - a);
  return constrain(v, 0, 127);
}

void setup() {
  analogReadResolution(10);
  analogReadAveraging(16);
  Serial.begin(115200);
  while (!Serial && millis() < 4000) {}
  Serial.println("\nLD-34 expression test. E1/E2/E3 = pins 14/15/16 (A0-A2) -> CC 1/2/3, ch 6.");
  Serial.println("An unconnected input wanders around at random: ignore it.");
  for (int i = 0; i < 3; i++) { smooth[i] = analogRead(PIN[i]); for (int k = 0; k < WIN; k++) win[i][k] = smooth[i]; }
  resetCal();
}

void loop() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      line.trim();
      if (line == "c") resetCal();
      else if (line == "q") { quiet = !quiet; Serial.printf("quiet %s\n", quiet ? "on" : "off"); }
      else if (line == "m") { midiOn = !midiOn; Serial.printf("MIDI %s\n", midiOn ? "on" : "off"); }
      else if (line.length()) Serial.println("c=reset lo/hi  q=quiet  m=midi");
      line = "";
    } else line += c;
  }
  while (usbMIDI.read()) {}

  static uint32_t nextS = 0, nextP = 0;
  uint32_t now = millis();
  if ((int32_t)(now - nextS) < 0) return;
  nextS = now + 5;

  int val[3];
  for (int i = 0; i < 3; i++) {
    int r = analogRead(PIN[i]);
    smooth[i] += (r - smooth[i]) * 0.2f;
    int s = (int)(smooth[i] + 0.5f);
    win[i][wi] = r;
    lo[i] = min(lo[i], s); hi[i] = max(hi[i], s);
    val[i] = toMidi(i, s);
    // hysteresis: send only after the raw value has moved 4 steps since the last send
    if (val[i] != last[i] && (last[i] < 0 || abs(s - lastRaw[i]) >= 4)) {
      last[i] = val[i]; lastRaw[i] = s; pending = true;
      if (midiOn) usbMIDI.sendControlChange(i + 1, val[i], 6);
    }
  }
  wi = (wi + 1) % WIN;

  if ((int32_t)(now - nextP) < 0) return;    // print at most every 200 ms
  if (quiet && !pending) return;
  pending = false;
  nextP = now + 200;
  for (int i = 0; i < 3; i++) {
    int mn = 1023, mx = 0;
    for (int k = 0; k < WIN; k++) { mn = min(mn, win[i][k]); mx = max(mx, win[i][k]); }
    char bar[33];
    int n = last[i] * 32 / 127;
    for (int k = 0; k < 32; k++) bar[k] = k < n ? '#' : '.';
    bar[32] = 0;
    Serial.printf("E%d %4d lo %4d hi %4d noise %3d -> %3d %s   ", i + 1, (int)(smooth[i] + 0.5f), lo[i], hi[i], mx - mn, last[i], bar);
  }
  Serial.println();
}
