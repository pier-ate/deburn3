# Matching notes: src/frontend/screens/C_vt_003AC09C.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003AC09C: the game's source file of row 218 of config/xcu/header_profiles.csv. Part of screens_019.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x0007EC80 C_vt_003AC09C::Slot0

FUNCTION: 0x0007ec80 ?Slot0@C_vt_003AC09C@@UAEXXZ
The game merges the left/right cue tails at the FIRST copy (the CE140 arm jumps back): one if / else if
chain with no `return` in the arms (esc108 rule; esc109).
The page menu of the name-entry keyboard (screen phase 5): the d-pad moves the page cursor,
accept selects, the page buttons switch pages and back leaves the screen.
