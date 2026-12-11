// Names the Teensy's USB MIDI device "LD-34 Console" (shown in GrandOrgue's MIDI device list).
#include "usb_names.h"

#define MIDI_NAME     {'L','D','-','3','4',' ','C','o','n','s','o','l','e'}
#define MIDI_NAME_LEN 13

struct usb_string_descriptor_struct usb_string_product_name = {
  2 + MIDI_NAME_LEN * 2,
  3,
  MIDI_NAME
};
