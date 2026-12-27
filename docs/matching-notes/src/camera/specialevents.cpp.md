# Matching notes: src/camera/specialevents.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

camera/specialevents. Part of tracklookup.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

The file's own constants, in the game's order (row 419 of config/xcu/header_profiles.csv; q7x): the ten special events, their two texts

## 0x00158610 IsSpecialEvent

FUNCTION: 0x00158610
The index is stepped through a reference: LTCG then does not treat the call as pure, and the caller 0xDF960 keeps no
register over it, as in the game (i2w: 0xDF960 99 -> 8 with this body).
