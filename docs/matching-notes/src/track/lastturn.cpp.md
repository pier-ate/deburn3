# Matching notes: src/track/lastturn.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

track/lastturn: the game's source file of row 56 of config/xcu/header_profiles.csv. Part of tournament.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x0002DD30 CLapCounter::IsOnLastLap

---- track_003.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x0002dd30
In the g_special mode (0x4D4798, see raceobj.h) the race lasts half the laps.
