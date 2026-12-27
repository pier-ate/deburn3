# Matching notes: src/frontend/screens/C_vt_003AC0B0.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003AC0B0: the game's source file of row 216 of config/xcu/header_profiles.csv. Part of screens_017.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x0007DEE0 FeProfileNameEntered

FUNCTION: 0x0007dee0 (harness MATCH since p386; old note: the original pushes ebx right after the first compare (before the jne); ours pushes it only around the Func_D0890 call; everything else matches; tried: nested ifs, early returns, box reference local, ebx stand-in shapes)

## 0x0007E0D0 FeDeleteScreenStart

Loads profile slot `slot` and shows the "profile loaded" box (state 4 -> 6).

## 0x0007E230 C_vt_003AC0B0::Slot0

(q38x) As in C_vt_003AC0E8.cpp: nothing reads them.
