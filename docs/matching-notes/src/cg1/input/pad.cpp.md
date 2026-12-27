# Matching notes: src/cg1/input/pad.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The file's own constants, in the game's order (row 539 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
(q37x) From here to the powers of ten they are not this file's by their use: the first number is read by intersection.cpp's triangle tests, the tables by
unicode.cpp. The original's file may have been one of several of them (config/xcu/row_functions.csv gives row 539 the pad's functions, "low").

`extern const float kPowersOfTen[10] = { 1.0f, 10.0f, 100.0f, 1e3f, 1e4f, 1e5f, 1e6f, 1e7f, 1e8f, 1e9f };`
0x003A6988 (q27x: nothing reads it)

`extern const char *const g_dvdRoot = "D:\\";`
0x003A69B0 (q37x) nothing reads it

(q37x) Init reads these numbers by name, so every other function of the program reads them here, as in the game. They must have internal linkage:
the same reads of an `extern const float` move loads in about twenty functions of other files (p576, q28x).
