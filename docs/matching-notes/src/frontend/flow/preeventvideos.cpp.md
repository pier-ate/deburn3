# Matching notes: src/frontend/flow/preeventvideos.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003AC120: the game's source file of row 168 of config/xcu/header_profiles.csv. Part of twoplayer.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x0006BC40 C_vt_003AC120::OnMessage

FUNCTION: 0x0006bc40 ?OnMessage@C_vt_003AC120@@
Matching (h19c): the tallies are read through an inline getter with a switch and a result local (all nine load through
registers and add in source order; a plain indexed getter gives 96), one `n +=` per tally; the "first time" value sits
in a bool local, stored after the seen flag (the other order leaves `sete dl`). Arms in the game's order 0, 3, 5, 2 with
Start() called in case 3 and case 5; language cases in jump-table order.
State at g_menuFlow+0x4B8, entered when an event starts: the first time a kind of event is played
(the profile counters are all 0) it shows a hint message (0x86F70) and waits for it; otherwise, and
when the message is closed, it starts the event (CEventRequest::Start).
