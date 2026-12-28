# Matching notes: src/app/onlinestage.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003A9E5C: the game's source file of row 14 of config/xcu/header_profiles.csv. Part of oneplayerstage.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

`#include "net/sessionhost.h"`
IsSessionHost (esc41)

## 0x0001AD00 CB3OnlineStage::Render

FUNCTION: 0x0001ad00
(esc101: matches with SetupBoostFx declared (view, racer, fx), the sv66_09 fix: all 4 game call sites set up
EAX=racer before EBX=view, i.e. view is declared first.)
