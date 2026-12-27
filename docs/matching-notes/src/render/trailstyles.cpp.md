# Matching notes: src/render/trailstyles.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

render/trailstyles: the game's source file of row 69 of config/xcu/header_profiles.csv: its header constants, the two behind them and the table of the
light trails, with their start-up functions (0x261100 on). Its functions 0x35230-0x36080 still stand in streaks.cpp
(q25x; config/xcu/row_functions.csv).

Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file (q37x).

`extern const float kTrailValues[5] = { 0.53125f, 16777215.0f, 0.9f, 0.87f, 1.25f };`
0x00386D78 the file's literal constants (q27x: five single ones; nothing reads them)
