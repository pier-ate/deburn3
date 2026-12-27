# Matching notes: include/gamemodes/statustable_aae48.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The derived status table g_statusTable (0x3F9CC0, vtable 0x3AAE48; src/gamemodes/C_vt_003AAE48.cpp).
Included by the .cpp files that take a buffer from the table or read its mode, not by other headers (p534b: classes with
virtual functions stay out of widely-included headers). game/gameobj.cpp calls V00 (0x22F60) and Update (0x23800) directly.

`extern C_vt_003AAE48 g_statusTable;`
0x003F9CC0 (p8x: one object for its 44 parts; defined in core/objdata.cpp)
