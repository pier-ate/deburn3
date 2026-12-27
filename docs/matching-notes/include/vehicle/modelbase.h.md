# Matching notes: include/vehicle/modelbase.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The common bases of the model/driver vtable family (0x3B11A0 CB3PlayerCar, 0x3B11C8 C_vt_003B11C8, 0x3B1204 CB3AICar; esc56).
Slots 0 to 2 (0x18D0E0, 0x18D790, 0x18DD20, the shared reset) are overridden in every class of the family and called
qualified, and the base is never instantiated, so its vtable is discarded and their addresses appear nowhere in the
XBE. Being virtual, they keep thiscall (R1: this=ECX, as in the game); declared as plain members they would get a custom convention.
q30x: slots 3, 5 and 6 are inherited by 0x3B11C8 and 0x3B1204 (the same addresses in both tables), slots 8 and 9 by 0x3B1204 and 0x3B11A0.
