/*
  name.c - part of rodgers_midi (keep it in the same folder as rodgers_midi.ino)

  Gives the Teensy's USB MIDI device the name "Rodgers 770", which is what
  Hauptwerk shows in its list of MIDI ports. To change the name, edit the
  letters in MIDI_NAME and set MIDI_NAME_LEN to the number of letters.
*/

#include "usb_names.h"

#define MIDI_NAME     {'R','o','d','g','e','r','s',' ','7','7','0'}
#define MIDI_NAME_LEN 11

struct usb_string_descriptor_struct usb_string_product_name = {
  2 + MIDI_NAME_LEN * 2,
  3,
  MIDI_NAME
};
