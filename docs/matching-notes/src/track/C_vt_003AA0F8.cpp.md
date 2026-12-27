# Matching notes: src/track/C_vt_003AA0F8.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Link-only escape (p572/p587), no image bytes. The request escapes by itself since it is one object (o4x), but without this
name every symbol number behind it moves by one and 0xB4B10 and 0xF31E0 lose their load order in the whole-program link.

q28x: slots 0 and 2 are both this and nothing else, so the linker keeps one body (the table has 0x2D7B0 twice).
