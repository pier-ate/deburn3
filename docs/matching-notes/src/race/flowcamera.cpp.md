# Matching notes: src/race/flowcamera.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

race/flowcamera. Part of playerflow.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x00167040 CFlowCamera::Update

Stores through a char pointer: the game reloads the index after them (a plain `= true`
store is known not to alias *track and scores 40; esc245).
