# Matching notes: src/frontend/screens/C_vt_003ABFB4.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

---- screens_020.cpp until q2x (tools/filemerge.py) ----

## 0x00080730 OpenDetail

m8w (as C_vt_003AC044.cpp, esc694): g_feLobby 0x5560F0 IS g_widgetMgr.m_w61C0. Show uses both views, and two extern
names are two objects in the whole-program link, so the lobby view goes through the widget manager here.

## 0x00080BB0 C_vt_003ABFB4::Slot1

esc66 (esc44 wrapper): called straight from Show's aligned body, Func_BD5E0 0xBD5E0's callee
CIdList::CountOfClass 0x1574A0 lost EBX in the final link (tools/ebxhunt.py).

## 0x00080BD0 CExtrasCredits::Show

FUNCTION: 0x00080BD0 ?Show@CExtrasCredits@@
m8w 16 -> MATCH: a BLOCK_BORDER BEHIND the two mode stores (alone 8): the stores sank because the block ran on to the
next call; with the layer read behind the current-screen store (0x89DC0's order) and `hi` in equal arms: 0.
History before the match (m2c 16 unchanged: the 0x55927F and phase
stores volatile with m_active or m_0B volatile 6, only `shl ecx,4` then stands one row off; not kept. i1d first harness build 159 -> 16: SetCurrentScreen,
operator= out of line, the page base and the car set-up as inlined helpers. Left: the clears of 0x55927F and the phase
store stand among the widget's stores in ours, in front of them in the game. k2s 16 kept, about 60 forms: every order
of SetCurrentScreen's stores, AssignRef on any of them or on the widget's, an inlined open helper: all 16; the shared
OpenBackground (backgroundopen.h) 52, the layer read later or once 39-84. k4s, not kept: the 0x55927F, phase and
m_active stores all volatile 6 (then only `shl ecx,4` stands one row late), any two of them 8, one 16)
The credits screen of the extras menu (g_screenMgr+0x1078, 0x55A408): becomes the current screen, shows
the title and lobby widgets and fills in the selected lobby slot's car.
