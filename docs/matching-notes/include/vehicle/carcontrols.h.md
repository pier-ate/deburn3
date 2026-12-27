# Matching notes: include/vehicle/carcontrols.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x0018FEF0 (in=EAX, c=ECX): a free function with the packet first (esc102: both game call sites set up
the controls in ECX before the packet in EAX; a CCarControls member set `this` up last).
