# Matching notes: src/app/setstate.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

app/setstate. Part of feloadtask.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

`#include "frontend/widgetmgr.h"`
g_widgetMgr.m_w60C0.m_slotB (the lobby cursor; esc71)

## 0x000146E0 CStateMachine::SetState

(q33x) The unit axes of core/vec4.h, from core/vecdata.cpp: the first constant vectors of the program lie among this file's data (row 6).
A CVec4 with four numbers is start-up code for our compiler, a CVec4F is not (core/vec4init.h); the header's names are aliases.

(dp1) The axes are no objects of their own: 0x3F8110-0x3F813F are the first vectors of this row, kXAxis, kYAxis and kZAxis of worldaxes.h. Other files
read this file's copy, as they would through an inline function of a header whose first copy LTCG keeps; such a function is not written, so the three get
external linkage here (in front of the include) and the names of core/vec4.h are tied to them.

`CVec4F g_unread3F8200(0.5f, 0.5f, 0.5f, 1.0f);`
0x003F8200 (q38x: a middle grey; nothing reads it)

`CVec4F g_vecOriginData(0.0f, 0.0f, 0.0f, 0.0f);`
0x004A1F70 (q35x: from net/networkplayer.cpp; row 6 like the axes, in the block of the zero vectors)

(q35x) CVec4 is a struct: U in the names. From q33x until now the three aliases had V (class) and tied nothing, so in the linked program every reader of
an axis (all identity matrices) read the first bytes of the image instead. tools/objextent.py lists such names as UNDEF.
