# Matching notes: include/frontend/screenmgr.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`bool Func_82FC0(bool x);`
0x82FC0 (this EAX, x on the stack, ret 4; p36_fe; returns true: mov al,1 at 0x83258, esc531)

`#ifdef SCREENMGR_REAL_SCREENS`
(p5x) frontend/screenmgr.cpp only: the online screens' real classes, so that the vtables name their functions

0x722C0 (the pause/results menu) is C_vt_003AC054::Open above; the OpenPauseMenu free-function
view was removed in esc54 (its only caller, C_vt_003AC124, calls the member).
