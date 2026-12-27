# Matching notes: src/frontend/screens/screens_009.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00076740 C_vt_003ABE1C::Slot0

---- cheats.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x00076740 ?Slot0@C_vt_003ABE1C@@UAEXXZ
(from the Ghidra pseudo-C (mvploop10); the shape of C_vt_003ABE2C::Slot1 0x7A1C0 without its pad-20 exit)
Slot 0, the per-frame update: re-enables the multi-pad items when the pad count changes, then in phase 5
handles accept (leave forward with m_cursor = the item; `enabled` is really a disabled flag), back and
up/down.
