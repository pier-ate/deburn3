# Matching notes: src/track/roaddebugconst.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

track/roaddebugconst: the game's source file of row 86 of config/xcu/header_profiles.csv, so far only its header constants with their start-up functions
(0x263360 on) and its own constants (q37x). Its function 0x43EC0 still stands in roaddebug.cpp (q25x; config/xcu/row_functions.csv, evidence medium).

`extern const float g_k387C04 = 0.06f;`
0x00387C04 (q37x: the copy all code reads; from audio/sfxplayer.cpp)

(q37x) The file's own constants behind the headers, in the game's order (0x387C84). No reader is known; the names only number them.
