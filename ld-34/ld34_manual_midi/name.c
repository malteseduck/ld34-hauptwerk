// Names the Teensy's USB MIDI device "LD-34 Manual" (shown in GrandOrgue's MIDI device list).
#include "usb_names.h"

#define MIDI_NAME     {'L','D','-','3','4',' ','M','a','n','u','a','l'}
#define MIDI_NAME_LEN 12

struct usb_string_descriptor_struct usb_string_product_name = {
  2 + MIDI_NAME_LEN * 2,
  3,
  MIDI_NAME
};
