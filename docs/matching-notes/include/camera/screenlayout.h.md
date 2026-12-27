# Matching notes: include/camera/screenlayout.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Two definitions of the point lookup (RULES R6e): GetLayoutPoint above is the header inline
expanded in place (0xE1AF0); GetLayoutPointAt is the plain function at 0x001587E0
(screenlayout.cpp), called by 0xE0080 (keeps XMM1/XMM7 across it) and 0xE1F10 (esc40/esc41).
It does not read `vehicle` (h15w: 0xE0080 stores the flag's address for it).

Plain twin of GetLayoutBoxPos below, the out-of-line calls at 0x158840 (i6w: 0xDB4E0 keeps XMM1 / XMM2 across
them, so the callee is no COMDAT copy; layout=ECX, return slot=EAX, index on the stack). Defined in screenlayout.cpp.
