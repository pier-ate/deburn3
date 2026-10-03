Batch p3_fe report
==================

va | size | status | attempts | note
0x000ADEE0 | 0x21 | MATCH | 1 | COnlineScreen3AC0F0::ResumeFromState3 (this=EAX; state 3 -> 1, g_widgetMgr.m_w0F40.Func_CDDD0(false,1)); added ONL_CDDD0 + a call to the C_vt_003AC0F0 driver
0x000E4BA0 | 0x23 | MATCH | 1 | FeTextIdForType(int): switch 6,5,4 + default (case order = block order)
0x000E3B30 | 0x33 | MATCH | 1 | CFeFrontEnd::AddMoney (this=EDI = &g_feFade, pool pointer at +0x19F8; twin of CFeStringPool::AddTime)
0x000E3AF0 | 0x35 | MATCH | 1 | CFeFrontEnd::AddTime (same shape as CFeStringPool::AddTime 0x64180)
0x000E5390 | 0x41 | MATCH | 3 | C_vt_003AB500::Func_E5390 (reset + E4BD0 call); the E4BD0 stand-in needed shaping (see rules)
0x000E8B70 | 0x4e | NONMATCHING | 8 | SetItemsOfType; body equivalent, registers match; differs in the 4-byte pad (push ecx/pop ecx) and the stand-in for 0xE8A70 (this=EBX) takes this on the stack once the driver has aligned frames
0x000E7E40 | 0x53 | MATCH | 1 | C_vt_003AB500::SetCameraTarget (CVec4 copy-construct from g_feCameraTarget, .w = g_fe_557A60, assign to m_12c->colour); this on the stack
0x000E83C0 | 0x59 | MATCH | 4 | CentreItemY; needs a driver with aligned caller frames (see rules) and the six sprite pointers walked as `spr = *++next` from &item->m_0C
0x000E6C40 | 0x6b | NONMATCHING | 8 | Func_E6C40; the switch(type){9:0;10,11:4;default:2} matches; the callee stand-ins (E3F20 this=EDI/idx=EDX, E41A0 this=EDX/idx=ECX/scale=XMM2, E4340 this=EDX/idx=ECX/spr=EBX/scale=XMM2) can't be shaped to the original registers (spr stays on the stack / lands in ESI), and the pad differs
0x000E51F0 | 0x38 (batch says 0x74: includes the jump and byte tables) | MATCH | 2 | FeTextIdForFlag; needs an explicit `case 1: return 0x360;` plus a trailing `return 0x360;` (not `default:`)
0x000E5B10 | 0x79 | NONMATCHING | 1 | Func_E5B10; as E6C40 (same callee stand-ins)
0x000E9D20 | 0x7d | MATCH | 1 | C_vt_003AB520::Init (this=EAX): Register(2) then 15 zero stores; NOT a C_vt_003AB500 function (see split corrections)

Totals: 9 MATCH, 3 NONMATCHING, 12 assigned / 12 attempted.
progress.py after: frontend/widgets/C_vt_003AB500.cpp 8/11 matched (progress counts the 11 annotated functions; the harness run shows all 9 targets incl. 0xE9D20 as MATCH), frontend/online/C_vt_003AC0F0.cpp 3/7 (was 2/6). frontend/online total unchanged otherwise.

New matching rules
------------------
- A table-driven switch whose first case label is skipped by the compiler (case 1 -> the default value) keeps the `dec eax; cmp eax,0x1f` form only if written `case 1: return D;` explicitly AND a separate trailing `return D;` after the switch (not `default:`, not `case 1: default:`).
- `switch (type) { case 9: a=0; break; case 10: case 11: a=4; break; default: a=2; }` reproduces `cmp 9; je; jle; cmp 0xb; jg`; an if/else chain `type<10 || type>11` does not fold the already-excluded 9.
- Stand-in with a third float in XMM2 (E41A0/E4340 scale): load two volatile floats into locals first (they take XMM0/XMM1), then use `(scale - a) * b` so scale is a destination register; `a * scale + b` makes it a memory operand and it goes on the stack. The __stdcall/__fastcall keywords force floats onto the stack; use a member function instead.
- Member stand-in with this=EDX and first arg=ECX: first thing call a volatile `void (__fastcall *)(int,int)` with (index, (int)this) (after using both for locals computed before the call): the sink pins ECX/EDX.
- Unused float params are dropped and the survivors renumber (XMM0), so dead params cannot land a float in XMM2.
- Alignment frames: CentreItemY (0xE83C0) shows `push ebp; mov ebp,esp; sub esp,8` with NO `and esp,-8` only when the driver's callers hold named aligned locals (two CallerA/CallerB helpers with FE_ALIGNED_FRAME() plus a HarnessEntry with one). Otherwise LTCG adds `and esp,0xfffffff8`.
- `CVec2 p = spr->pos; p.y = ...; spr->pos = p;` (CVec2 is align(8)) is the right shape for the game's `mov [ebp-4],edi; movss [ebp-4],xmm3` copy; a plain {float x,y} local gets an esp-based frame instead.
- Walking an item's sprite pointers (m_00 then m_0C..m_20 as one array) as `spr = *++next` with next = &item->m_0C gives `add ecx,0xc ... mov eax,[ecx+4]; add ecx,4`.
- A callee-saved param (spr=EBX) refuses to arrive in a register in a stand-in once two more locals compete for ESI/EDI (it is copied from the stack, or takes ESI directly when alone). Not solved; same for this=EBX with an aligned-frame driver.

Split corrections
-----------------
- 0xE9D20-0xE9DA0 (C_vt_003AB520::Init: Register(2) + clears) is the Init of the widget at g_widgetMgr+0x5B58 (C_vt_003AB520), called from the CWidgetMgr set-up at 0x6072C with EAX = g_widgetMgr+0x5B58. It belongs with 0xE9DA0 (C_vt_003AB520::Setup, tu_split row 323 widgets_007, m:3ab520): widgets_007 should start at 0xE9D20 and row 322 (C_vt_003AB500) end at 0xE9D20. Per the task it was put in C_vt_003AB500.cpp as a C_vt_003AB520 member.
- 0xE51F0: the function is 0x38 bytes; the batch's 0x74 includes its jump table (0xE5228-0xE5244) and byte table (0xE5244-0xE5264) plus padding.
- 0xE3AF0 and 0xE3B30 are not C_vt_003AB500 methods: they are the front-end string pool's AddTime/AddMoney compiled with this = 0x557880 (g_feFade; the pool pointer at +0x19F8 = g_feStrings + 0x1800). 0x64180 is the same code with this = &g_feStrings.

Merge items for header owners
-----------------------------
- include/frontend/widgetmgr.h: the stub class C_vt_003AB500 (m_data[0x1fc]) was REPLACED by `#include "frontend/C_vt_003AB500.h"` (new header; sizeof static_assert 0x208 kept in it). This changes an existing declaration: owner please keep it.
- include/frontend/widgetmgr.h: C_vt_003AB520 gets `void Init();  // 0xE9D20 (this=EAX)` (added declaration).
- include/frontend/C_vt_003AB500.h (new): CFeFrontEnd {AddTime, AddMoney, m_next at +0x19F8} (to be unified with the CFrontEnd class named at include/frontend/screenmgr.h:1166 and CFeStringPool), CFeRowItem (0x24 stride), the C_vt_003AB500 methods and fields, FeTextIdForType / FeTextIdForFlag, `extern float g_fe_57198C, g_fe_571A54`.
- include/frontend/online/screens_C_vt_003AC0F0.h: added `void ResumeFromState3();  // 0xADEE0 (this EAX)` to COnlineScreen3AC0F0 (matched).
- 0x57198C and 0x571A54 are floats (E4BD0 reads its stack arg with addss), not ints.

Proposed config/symbols.csv rows
--------------------------------
0x000ADEE0,COnlineScreen3AC0F0::ResumeFromState3,func,"this=eax",matched,frontend/online/C_vt_003AC0F0,"state 3 -> 1; m_w0F40.Func_CDDD0(false,1)"
0x000E3AF0,CFeFrontEnd::AddTime,func,"this=edi seconds=xmm0",matched,frontend/widgets/C_vt_003AB500,"string pool at g_feFade+0x19F8; twin of CFeStringPool::AddTime 0x64180"
0x000E3B30,CFeFrontEnd::AddMoney,func,"this=edi value=edx",matched,frontend/widgets/C_vt_003AB500,"FormatMoney into the string pool"
0x000E4BA0,FeTextIdForType,func,"type=eax",matched,frontend/widgets/C_vt_003AB500,"4->0x9CB 5->0x9C9 6->0x9CA else 0x9CC"
0x000E51F0,FeTextIdForFlag,func,"flag=eax",matched,frontend/widgets/C_vt_003AB500,"jump-table switch on a bit flag 2/4/8/0x10/0x20"
0x000E5390,C_vt_003AB500::Func_E5390,func,"this=eax",matched,frontend/widgets/C_vt_003AB500,"reset state; calls E4A30 E5270 E4BD0"
0x000E8B70,C_vt_003AB500::SetItemsOfType,func,"this=edi ret 0xC",nonmatching,frontend/widgets/C_vt_003AB500,"calls item E8A70 for every item of the type"
0x000E7E40,C_vt_003AB500::SetCameraTarget,func,"this on the stack ret 4",matched,frontend/widgets/C_vt_003AB500,"m_12c->colour = g_feCameraTarget with w=g_fe_557A60"
0x000E83C0,C_vt_003AB500::CentreItemY,func,"this=ecx index=eax y=xmm0",matched,frontend/widgets/C_vt_003AB500,"sets pos.y of an item's six sprites"
0x000E6C40,C_vt_003AB500::Func_E6C40,func,"this=ecx type=eax index=esi spr=ebx ret 4",nonmatching,frontend/widgets/C_vt_003AB500,"sets an item's type/text/sprite"
0x000E5B10,C_vt_003AB500::Func_E5B10,func,"this=ecx a=eax index=esi ret 0xC",nonmatching,frontend/widgets/C_vt_003AB500,"like E6C40 with two sprites"
0x000E9D20,C_vt_003AB520::Init,func,"this=eax",matched,frontend/widgets/C_vt_003AB500,"Register(2) + clears; widget at g_widgetMgr+0x5B58; belongs to the AB520 TU"
0x000E3F20,C_vt_003AB500::SetRowType,func,"this=edi index=edx ret 8",unknown,frontend/widgets/C_vt_003AB500,"not decompiled (stand-in only)"
0x000E41A0,C_vt_003AB500::SetRowText,func,"this=edx index=ecx scale=xmm2 ret 0xC",unknown,frontend/widgets/C_vt_003AB500,"not decompiled (stand-in only)"
0x000E4340,C_vt_003AB500::SetRowSprite,func,"this=edx index=ecx spr=ebx scale=xmm2 ret 8",unknown,frontend/widgets/C_vt_003AB500,"not decompiled (stand-in only)"
0x000E4A30,C_vt_003AB500::Func_E4A30,func,"this=esi",unknown,frontend/widgets/C_vt_003AB500,"not decompiled"
0x000E5270,C_vt_003AB500::Func_E5270,func,"this=eax",unknown,frontend/widgets/C_vt_003AB500,"not decompiled"
0x000E4BD0,C_vt_003AB500::Func_E4BD0,func,"end=eax begin=edx x=xmm0 spacing=xmm1 this+z on the stack ret 8",unknown,frontend/widgets/C_vt_003AB500,"lays items out between begin and end"
0x000E8A70,CFeRowItem::Func_E8A70,func,"this=ebx value+flag on the stack ret 8",unknown,frontend/widgets/C_vt_003AB500,"aligned (and esp,-16) frame; not decompiled"

Context pack corrections / gaps
-------------------------------
- Callees E41A0/E4340 read xmm2 (the scale float) later in the body; the pack's convention line shows no xmm input. The caller set-up (xorps/movss xmm2 before the call) was needed to see it.
- Pack leaves 0x57198C / 0x571A54 untyped; they are floats.
- The pack does not say 0xE9D20's object is a C_vt_003AB520 (caller 0x6072C passes g_widgetMgr+0x5B58) nor that 0xE3AF0/0xE3B30 are CFeStringPool-style functions on the g_feFade base.
- "ret 0xC + ECX/EDX: a free function fits __fastcall" is misleading when a float arrives in XMM2: __fastcall forces floats to the stack; a member stand-in with the pinned-sink trick is the working form.

Files touched
-------------
src/frontend/widgets/C_vt_003AB500.cpp (new), include/frontend/C_vt_003AB500.h (new), harness/frontend/widgets/C_vt_003AB500.drv.cpp (new), harness/frontend/widgets/C_vt_003AB500.stubs.cpp (new), include/frontend/widgetmgr.h (class replaced by include; AB520::Init added), src/frontend/online/C_vt_003AC0F0.cpp, include/frontend/online/screens_C_vt_003AC0F0.h, harness/frontend/online/C_vt_003AC0F0.drv.cpp.
