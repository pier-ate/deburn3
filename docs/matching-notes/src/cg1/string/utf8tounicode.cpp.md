# Matching notes: src/cg1/string/utf8tounicode.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

string/utf8tounicode: the game's source file of row 526 of config/xcu/header_profiles.csv, so far only its header constants with their start-up functions
(0x2CBE50 on). Its function 0x1B2C60 still stands in unicode.cpp (q25x; config/xcu/row_functions.csv, evidence low).

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
(q31x) Which of the cg1 files between world/entitymgr and cg1/render2d/batch2d has these is not known. g_minusSign (0x3F7B0C) stands
between the third and the fourth in the game; it is in core/pooldata.cpp because its value must stay hidden.

`int g_3F7B10 = -1;`
0x003F7B10 (q27x: nothing reads it)
