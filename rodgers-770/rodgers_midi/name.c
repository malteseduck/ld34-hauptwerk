// Names the Teensy's USB MIDI device "Rodgers 770" (shown in Hauptwerk's MIDI port list).
// Keep this file in the same folder as rodgers_midi.ino.
#include "usb_names.h"

#define MIDI_NAME     {'R','o','d','g','e','r','s',' ','7','7','0'}
#define MIDI_NAME_LEN 11

struct usb_string_descriptor_struct usb_string_product_name = {
  2 + MIDI_NAME_LEN * 2,
  3,
  MIDI_NAME
};
