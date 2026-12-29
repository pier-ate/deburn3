# Matching notes: include/audio/sound3d.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x0010DD20 (src/vehicle/crashdirector.cpp; this=EBX, zeroA=EAX, slot=ECX, table and zeroB on the stack, ret 8).
esc685: the stack params are declared first and the register params last, the EAX one last (esc224);
declared (zeroA, slot, table, zeroB) the body took slot in EAX and zeroA in ECX.
