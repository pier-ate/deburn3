# Matching notes: src/render/inchinmetres.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

render/inchinmetres: the game's source file of row 91 of config/xcu/header_profiles.csv, so far only its header constants with their start-up functions
(0x263A20 on). Its function 0x458C0 still stands in blursetup.cpp, its own constant is not here yet (q25x; config/xcu/row_functions.csv,
evidence medium).

`extern const float g_k387EF8 = 0.0254f;`
0x00387EF8 (q37x: an inch in metres; the copy all code reads, scrapes.cpp too)
