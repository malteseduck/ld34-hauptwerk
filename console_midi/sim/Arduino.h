// Just enough of Arduino/Teensy to run console_midi.ino on a PC. See sim.cpp.
#pragma once
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <string>
#include <vector>
#include <algorithm>
using std::min; using std::max; using std::abs;
#define constrain(x, a, b) ((x) < (a) ? (a) : ((x) > (b) ? (b) : (x)))
enum { LOW = 0, HIGH = 1 };
enum { INPUT, OUTPUT, INPUT_PULLUP, INPUT_PULLDOWN };
#define IOMUXC_PAD_DSE(n) (n)
#define IOMUXC_PAD_SPEED(n) (n)
uint32_t* portControlRegister(uint8_t);
void pinMode(uint8_t, int);
void digitalWrite(uint8_t, int);
int digitalRead(uint8_t);
inline void digitalWriteFast(uint8_t p, int v) { digitalWrite(p, v); }
inline int digitalReadFast(uint8_t p) { return digitalRead(p); }
int analogRead(uint8_t);
inline void analogReadResolution(int) {}
inline void analogReadAveraging(int) {}
extern uint32_t g_us;
inline uint32_t micros() { return g_us += 1; }
inline uint32_t millis() { return g_us / 1000; }
inline void delayMicroseconds(uint32_t u) { g_us += u; }
inline void delay(uint32_t m) { g_us += m * 1000; }
struct SerialMock {
  std::string in;
  void begin(long) {}
  operator bool() const { return true; }
  int available() { return (int)in.size(); }
  int read() { int c = in[0]; in.erase(0, 1); return c; }
  void println(const char* s = "") { if (getenv("SIMLOG")) puts(s); }
  void printf(const char* f, ...) { if (!getenv("SIMLOG")) return; va_list a; va_start(a, f); vprintf(f, a); va_end(a); }
};
extern SerialMock Serial;
struct Msg { int type, a, b, ch; };   // type 1 = on, 0 = off, 2 = CC
struct MidiMock {
  std::vector<Msg> log;
  void sendNoteOn(int n, int v, int c) { log.push_back({1, n, v, c}); }
  void sendNoteOff(int n, int v, int c) { log.push_back({0, n, v, c}); }
  void sendControlChange(int n, int v, int c) { log.push_back({2, n, v, c}); }
  bool read() { return false; }
  void send_now() {}
};
extern MidiMock usbMIDI;
