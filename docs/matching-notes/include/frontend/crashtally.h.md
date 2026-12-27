# Matching notes: include/frontend/crashtally.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`int  AddPoints(int mode, int idx);`
0xB6E70 (idx=EAX, this=ECX, mode=EDX; mode declared first, esc101)

0xB5D80 (widgets/crashtallysprites): starts a tally row of type `type` on w. Game: type=EAX, arg=ECX, w=EDX, extra
on the stack (ret 4); one call site (0x73042 in C_vt_003AC0A4, edx = &g_widgetMgr.m_w6468).
Declared (type, w, arg, extra): LTCG gives the two copied register parameters ECX/EDX in reverse
declaration order, so this order gives the game's arg=ECX, w=EDX (esc255; was declared twice with
two different orders, an unresolved symbol in the final link).
