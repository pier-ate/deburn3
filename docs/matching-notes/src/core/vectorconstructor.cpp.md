# Matching notes: src/core/vectorconstructor.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

core/vectorconstructor: the game's source file of row 0 of config/xcu/header_profiles.csv. Part of loadqueue.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

No header that brings D3D8.h (q37x): the game has its tables (D3DDIRTYFROMTEXTURESTATE 0x3A8088 ..) behind the named constants, so they are a later file's.
Those of the first file on the link line would stand in front of the constants.

## 0x00011000 VectorConstructorIterator

FUNCTION: 0x00011000 VectorConstructorIterator (MATCH w58a: the loop advances the `first` parameter itself; a copy `char *p = first` loads first before the js and shifts the saved-register order, score 16)
The compiler's `vector constructor iterator` (??_H@YGXPAXIHP6EPAX0@Z@Z): runs the element constructor over `count`
elements of `size` bytes. In the game it is a COMDAT kept from the first object in link order (callers in game and
non-/GL code), so it keeps the standard stdcall convention (four pushes, ret 0x10); tools/finallink.py generates
the original for the whole-program link, this body only documents it and scores against the bytes.
