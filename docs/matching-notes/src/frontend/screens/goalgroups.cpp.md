# Matching notes: src/frontend/screens/goalgroups.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003AC004: the game's source file of row 226 of config/xcu/header_profiles.csv. Part of driverdetails.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x000826F0 C_vt_003AC004::Slot0

FUNCTION: 0x000826f0 ?Slot0@C_vt_003AC004@@UAEXXZ
(esc242: matches with decompdecomp's body.)
Goal group chooser's per-frame input (only while the front end is in phase 5): up/down
changes the group, accept/back leaves the screen, back in phase 1 returns to phase 0.
