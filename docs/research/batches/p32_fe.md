Batch p32_fe report
va | size | status | attempts | note
0x00076010 | 0xfd | MATCH | 3 | C_vt_003ABE6C::Activate (this=ESI, returns bool). Needs ALIGN_PROVIDER() in HarnessEntry (Activate is aligned-entry with a deleted 8-aligned object: sub esp,0x18) and CONV_ALIGN_NEED() is NOT wanted in src (it gives and esp,-8).
0x00085170 | 0x136 | NONMATCHING | 6 | C_vt_003AC0C8::Activate. Frame matches (CONV_ALIGN_NEED + Open stand-in with ALIGN_NEED + SS_R7B). Left: game returns bool (mov al,1; header declares void -> merge item); Setup pointer LEAs are late with list=ECX/items=EAX, ours early and swapped.
0x00076110 | 0x15f | NONMATCHING | 7 | C_vt_003ABE6C::Func_76110 (this=EAX). Only frame differs (game: push ebp/and esp,-16/sub esp,8; ours AE pad push ecx).
0x000852B0 | 0x182 | MATCH | 2 | C_vt_003AC0C8::Slot0 (m_count read as unsigned short: cast (unsigned short)m_count; header says short).
0x00076270 | 0x1c0 | MATCH | 4 | C_vt_003ABE6C::Slot0. Needs volatile CModeIface *mode local (dead store to the push-ecx slot), time compares written as !(t >= m08) and (t > m04), switch(phase){case 2: case 5:}.
Counts: 3 matched / 5 attempted / 5 assigned.

New rules
- A dead store of a loaded pointer into the entry `push ecx` slot ([esp+0xc] after two pushes) = a `T *volatile` local that is never read (0x76270 mode).
- comiss orientation: `if (!(a >= b)) return;` gives `movss x0,[a]; comiss x0,x1; jb`; `if (a > b)` positive-form gives `comiss xmm0,xmm1; jbe`; the other orientations produce movaps+comiss mem.
- sub eax,2; je; sub eax,3; jne = switch with case 2: case 5:.
- Aligned-entry (AE) function with an 8-aligned deleted object = `sub esp,N` frame without `and`: reproduce by ALIGN_PROVIDER() in HarnessEntry + CONV_ALIGN_NEED() absent... (0x76010: callee stand-ins SetText/Refresh/D4700 with SS_R7B). Slot0 virtual called via ALIGN_UNTRUSTED_CALL.
- Func_76110 (and esp,-16; sub esp,8 while called from an aligned caller) NOT reproduced; dead CVec4 gets deleted in AE mode.

Split corrections: none.

Merge items
- include/frontend/screenmgr.h: added to class C_vt_003ABE6C: `bool Activate();` (0x76010) and `void Func_76110();` (0x76110).
- include/frontend/C_vt_003AB4B0.h: added `void Func_C4170();` (0xC4170, this=ESI).
- include/frontend/screenmgr.h C_vt_003AC0C8::Activate (0x85170) must return bool (mov al,1) and m_count should be unsigned short (movzx at 0x852f2).
- 0xC8F10 is a stdcall (C_vt_003AB490*, int style) set-up; declared locally in src/frontend/screens/C_vt_003ABE6C.cpp as Func_C8F10 (should move to widgetmgr.h).
- g_session+0x1B8 is a CModeIface (modec.h) in the 0x76010/0x76270 uses.

Proposed symbols.csv rows
0x00076010,C_vt_003ABE6C::Activate,func,thiscall-esi,medium,p32_fe,this=ESI returns bool; caller 0x6731E/0x6AB1F
0x00076110,C_vt_003ABE6C::Func_76110,func,thiscall-eax,medium,p32_fe,arms leave timer + opens widgets
0x00076270,C_vt_003ABE6C::Slot0,func,thiscall,medium,p32_fe,virtual slot 0
0x000852B0,C_vt_003AC0C8::Slot0,func,thiscall,medium,p32_fe,virtual slot 0
0x000C8F10,Func_C8F10,func,stdcall,low,p32_fe,(C_vt_003AB490*,style) ret 8
0x000C4170,C_vt_003AB4B0::Func_C4170,func,thiscall-esi,low,p32_fe,set-up this=ESI

Context pack gaps
- Pack didn't mention CModeIface (modec.h) for the vcall slot 37 at g_session+0x1B8; nor that CInput::GetPads/MenuAccept real bodies are linkable via harness/<tu>.input.cpp (including src/game/game_001/002 + app_006 + g_timeNow).
- netsession_min.h's g_netSession needs raw storage + alternatename (CLobbyClient vtable) in drivers.
- Alignment text for 0x76010 omitted that Activate is AE (sub esp,0x18) vs 76270 not AE; had to infer.
