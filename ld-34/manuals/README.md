# Allen LD-34 manuals

The PDFs in this folder are kept on this PC only (git-ignored): they are Allen's copyrighted owner's manuals. Download them again from these links:

- LD-34 owner's manual (revised 04/2012): https://www.churchofjesuschrist.org/bc/content/shared/english/pdf/callings/music/organ-manuals/OrganManual_Allen_Model_LD34_eng.pdf
- LD-34b (GeniSys) owner's manual: https://churchofjesuschrist.org/bc/content/shared/english/pdf/callings/music/organ-manuals/OrganManual_Allen_Model_LD34b_eng.pdf

No service manual or wiring diagram is public: Allen gives service documents to its own technicians (https://www.allenorgan.com/customer-support.html). Searched 2027-01-01.

## What the owner's manual says about electrics and lights

Read 2027-01-01 from the LD-34 manual's text (summary, not quoted):

- Mains: 110–120 V, 50/60 Hz AC, from a grounded outlet (safety section). Nothing about the internal supply, fuses, lamps or bulbs.
- Lights it names, all switched by the organ's own electronics:
  - crescendo bar graph: green, yellow and red lights that show the crescendo shoe position;
  - two red Tutti lights on the bar graph;
  - a red light when the transposer is out of 0;
  - lit stop indicators (the Self Check function lights each stop in turn).
- No mention of lighted pistons, a music desk lamp or a pedal light.

Reading: these indicators are probably LEDs driven by the logic boards, not lamps on a shared supply wire. A plain supply cannot make them show anything useful; the Teensy (or the old driver boards) would have to switch them. Unproven until the boards are looked at.
