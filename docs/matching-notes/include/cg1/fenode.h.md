# Matching notes: include/cg1/fenode.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x001C4510 (icon=EAX, xf=ECX, pos and anchor on the stack): see render2d_005.cpp.
esc661: declared (xf, icon, ..): both game sites load icon (EAX) before xf (ECX) (R9: right to left).

The cell draw callbacks of render2d_005.cpp (cdecl; the screens store their addresses in cell
tables). One name and signature for every user, so the final link resolves them (esc53).
