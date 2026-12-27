# Matching notes: src/cg1/string/utf8checked.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

string/utf8checked: the game's source file of row 527 of config/xcu/header_profiles.csv, so far only its header constants and one more, with their start-up
functions (0x2CBEB0 on). Its functions still stand in unicode.cpp, and so do its tables and strings (q25x; config/xcu/row_functions.csv).

`#include "core/consts/objectaxes.h"`
(q38x: the file has a third set of axes, 0x00417D60)

(q27x) The place values of an id's twelve characters (CgsIDFromString 0x1AEAA0, base 40) and the kinds of a tuning file's entries; nothing reads them.
