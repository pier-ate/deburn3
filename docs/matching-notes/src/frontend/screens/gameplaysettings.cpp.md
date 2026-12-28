# Matching notes: src/frontend/screens/gameplaysettings.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00084E20 C_vt_003AC04C::Func_84E20

FUNCTION: 0x00084e20
Activation (this in EAX): lays out the two menus and sets the first two items from the options.
esc78: the cursor pair is written through a CFeListPos pointer; `v->m_list.pos/count` let the scheduler
put the +6 store (the constant 2 already in EDX) first.

## 0x00084F90 C_vt_003AC04C::Slot0

FUNCTION: 0x00084f90
(esc599 26 -> MATCH: the accept arm writes g_feFade.m_result before g_feFade.m_pad, BeginScreenExit's order;
esc259 140 -> 26: ddc's body, nested ifs per pad test, the back-sound body written out in the back arm)
Idle input: up/down move the cursor, left/right flip the option under it, accept and back leave.

esc599: 557A68 before 557A6C in source (BeginScreenExit's order); the scheduler still
stores 557A6C first, but the m_b38 value now takes ECX like the game (A3 mov [abs],eax
was one byte short)

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
