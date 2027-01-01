#pragma once
#include <cstring>
extern unsigned char g_eeprom[4096];
struct EEPROMMock {
  template <class T> void put(int a, const T& v) { memcpy(g_eeprom + a, &v, sizeof v); }
  template <class T> void get(int a, T& v) { memcpy(&v, g_eeprom + a, sizeof v); }
};
static EEPROMMock EEPROM;
