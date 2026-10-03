p18_fe report (Sonnet)

RESULTS (11 assigned: 10 MATCH, 1 NONMATCHING)
va         | size | status       | attempts | note
0x00067420 | 0x71 | MATCH        | 3  | C_vt_003AC148::OnMessage (vtable slot 0). Cases written NOTIFY, UPDATE, ENTER (block layout order); inner switch cases 1 then 0. msg==5 tail-calls virtual slot 1 (msg constant-propagated).
0x00067670 | 0x7d | MATCH        | 5  | C_vt_003AC148::Slot1 (vtable slot 1; the pack's 0xe3 size includes the jump table at 0x676F0 and byte table 0x67708). switch(b): 1, 6, 3 (falls into 0x4A), 0x4A (falls into 0x4B), 0x4B. this in ESI, Activate's this in EBX.
0x00064500 | 0x79 | MATCH        | 3  | FlowPickNext: the if / else-if chain matches; a nested "if(!d0){...}" plus trailing SetState lays the 100-block before the 260-block.
0x00064920 | 0xba | MATCH        | 1  | FlowRequestState(CFlowCtx2D*), ctx in EAX, byte at +0x2D.
0x00072F50 | 0x82 | MATCH        | 5  | C_vt_003AC0A4::Slot2 (virtual). x / (0.25f / rate) must be ONE expression inside the loop: a named loop-invariant `step` makes VC turn the division into a reciprocal multiply.
0x00072FE0 | 0x71 | MATCH        | 6  | C_vt_003AC0A4::Func_72FE0 (this ESI, returns bool). Needed the new alignment model (see rules).
0x00073950 | 0x89 | MATCH        | 1  | C_vt_003AC0A4::Func_73950 (this EAX). The pack's 0xa0 includes the jump table (0x739DC); case 3 = default (falls to the tail), case 4 = return.
0x000739F0 | 0xf0 | NONMATCHING  | 10 | C_vt_003AC0A4::Func_739F0(bool) (this EAX, flag DL). Body matches except the 8/9/0xA selection: the game keeps V in ECX (mov ecx,0xa / mov ecx,8 + jg / mov ecx,9) and borrows ESI only for the index store; we keep V in ESI (or use setle). Tried: if/else-if/else, nested ternary, default-first (v=9 / v=8 / v=0xA), default 8 with !(a>b), a<b, a<=b, several orderings. (Exceeded the budget of 8 by 2.)
0x00081090 | 0xae | MATCH        | 4  | C_vt_003AC03C::Show(int) (was CExtrasMode::Show; returns true). this and mode on the stack (CONV_STACK_THIS/CONV_STACK).
0x000812a0 | 0x72 | MATCH        | 2  | C_vt_003AC03C::Func_812A0(int mode) (this ECX, mode EAX). Cases must be written 2, 1, 0.
0x00081320 | 0x89 | MATCH        | 4  | C_vt_003AC03C::Func_81320(int index) (this EAX, index ESI). The flag must be `unsigned char` (a bool adds setne); the two D6320 calls differ in the LAST parameter (0 vs 1).

Counts: matched 10 / attempted 11 / assigned 11. progress.py with TU filters: C_vt_003AC148 2/2, flow_003 2/2, C_vt_003AC0A4 3/4, C_vt_003AC03C 3/3; neighbours C_vt_003AC138 1/4 (unchanged: its 3 NONMATCHING were annotated before) and C_vt_003ABEEC 1/1.

NEW MATCHING RULES
- VC turns `x / step` into `x * (1/step)` when `step` is a named loop-invariant local (even under /fp:precise); writing the divisor inline, `x / (0.25f / rate)`, inside the loop keeps the divss (Slot2 0x72F50).
- The alignment pad (`push ecx`/`pop ecx` in a caller, tools/alignscan.py mode=ALIGNED) is reproduced with harness/common/align.h: ALIGN_NEED() (emits no code) in each stand-in whose original callee holds an aligned object or has an EBP frame, plus ALIGN_PROVIDER() at the top of HarnessEntry (0x72FE0, 0x81090, 0x812A0, 0x81320). The old w4a_align.h W4A_NEEDS_ALIGNED() (calls a leaf) re-homed the stand-in's register params to the stack (0xB5D80's EDX param) and moved ResetTally's EAX to ECX; avoid it for stand-ins with 3 register params.
- A stand-in whose original reads two registers must use them in separate statements: `g_sink[a] = index + mode` gave mode=EAX; `g_sink[a] = index; g_sink[b] = mode;` gives index=EAX, mode=ECX (0xD6160/0xD61E0).
- A virtual stand-in that the game calls directly (devirtualised) keeps this=ECX only if the driver holds a live instance of the class (`C_vt_003AB488 g_dummyTally;`), otherwise it becomes custom-convention (this=EAX). Use `this` before the first call too (a use after a call puts this on the stack, ret 4).
- A stand-in whose this must be ECX and not EAX: `g_sink[n] <<= (int)this;` (shift count pins ECX).
- If/else arms that push a common prefix get that prefix hoisted before the test. The original's `push 0 / push esi / push 0` vs `push 1 / push esi / push 0` means the arms differ in the FIRST-pushed (= LAST declared) parameter.
- Stand-in with this=EBX: two longer-lived locals (x, y) used across two g_clob() calls (copy of flow_018.state.cpp CScreenView0D78::Show). this=EDI for ApplySound: a local `x` used 5 times pushes this out of ESI.
- Case-block layout: write case labels in the order the blocks appear (0x67420 NOTIFY, UPDATE, ENTER; 0x812A0 2, 1, 0).

SPLIT CORRECTIONS
- 0x67670 is 0x7d bytes of code (the batch's 0xe3 includes the jump table dwords at 0x676F0..0x67707 and the byte index table 0x67708..0x67752).
- 0x73950 is 0x89 bytes (batch said 0xa0): 0x739DC.. is its 5-entry jump table; 0x739F0 starts the next function.
- 0x674A0 (about 0x160 bytes, in C_vt_003AC148, not in this batch) is a helper called with this=EAX, code=ECX from 0x67420; it is not a vtable slot.
- Harness symbol matching uses a substring of the function name: a function whose name is a prefix of another (FlowPickState / FlowPickState2) makes the first TARGET compare against the wrong symbol; use non-prefix names.

MERGE ITEMS (header additions)
- include/frontend/menuflow.h: class C_vt_003AC148 gained `virtual void Slot1(int msg, int a, int b, int c);   // 0x67670` (vtable slot 1). Its sub-state int at +0x58 and the SGameOptions copy at +0x18 are reached by casts; name them (m_subState, SGameOptions m_options) when the m_data[0x48] pad is restructured.
- include/frontend/screenmgr.h: C_vt_003ABEEC::Activate(bool a, bool instant) // 0x85F70 (this=EBX, ret 8); C_vt_003AC0A4::{Func_72FE0, Func_73950, Func_739F0}; C_vt_003AC03C::{Show(int) returning bool, Func_812A0(int), Func_81320(int)}. CExtrasMode::Show (flowscreens.h, declared void) is the same function as C_vt_003AC03C::Show: callers in src/frontend/flow/C_vt_003AC138.cpp (ExtrasMode().Show(n)) should switch to g_screenMgr.m_s1090.Show(n); then CExtrasMode can go.
- include/frontend/C_vt_003AB4C0.h: Func_CA700(int pos, bool last) // 0xCA700 (this on stack, ret 0xC); Func_C9F50() // 0xC9F50 (this=ECX).
- include/frontend/C_vt_003AB4E0.h: Func_BD180(int a, int sel, int mode, int c) // 0xBD180 (this=EBX, a=EAX, ret 0xC). Note g_feLobby (0x5560F0) is the same address as g_widgetMgr.m_w61C0 (g_widgetMgr+0x61C0): CFeLobby and C_vt_003AB4E0 describe one object.
- include/frontend/widgetmgr.h: C_vt_003AB570::Func_D6320(int a, int index, int c, int mode) // 0xD6320 (this=EAX, 3 stack args, mode=EBX, ret 0xC).
- loadscreen.h / CFrontEndRequest: bytes at +0xD0 (0x463D48) and +0xD3 (0x463D4B) are used by src/frontend/flow/flow_003.cpp through local externs g_fe_463D48 / g_fe_463D4B; give them members. screens_026.h already has g_fe_463D4D/4E/4F/51.
- CRaceState (racers.h): byte +0x1A09 (set to 1 by 0x67670 case 6) and ints +0x1794 and +0x3F94 (racerPool[0]/[1] +0x1748) are accessed via casts. CSoundMgr (soundmgr.h): byte +0x6B4D (inside m_pad63A8) cleared by 0x67670 case 6.
- C_vt_003AC0A4 (screenmgr.h): m_data[0x178] holds kind[29] at +4, arg[29] at +0x78, value[29] at +0xEC, pos[2] at +0x160, limit[2] at +0x168, count (u8) +0x174, next (u8) +0x175, splitScreen (bool) +0x178; src has an overlay struct CRowQueue to replace with real members. C_vt_003AB488 floats at +0xD4/+0xD8 (tally time and duration, written by 0xB5D80) are read via casts.
- C_vt_003AC03C: the int at +4 is the mode (m_mode), read via a cast.
- Not-yet-decompiled externs declared inside the src files: FlowOptionsResult(self=EAX, code=ECX) = 0x674A0 (C_vt_003AC148.cpp); TallyStartRow(type=EAX, arg=ECX, tally=EDX, extra on the stack, __stdcall ret 4) = 0xB5D80 (C_vt_003AC0A4.cpp); ModeTextOn(index=EAX, mode=ECX) = 0xD6160 and ModeTextOff(index, mode, widget; __stdcall ret 4) = 0xD61E0 (C_vt_003AC03C.cpp). A full link needs these decompiled first.
- New driver/stand-in files: harness/frontend/flow/{flow_003,C_vt_003AC148}.drv.cpp, harness/frontend/flow/{flow_003,C_vt_003AC148}.state.cpp (include flow_013.state.cpp), harness/frontend/screens/{C_vt_003AC0A4,C_vt_003AC03C}.drv.cpp. harness/frontend/screens/C_vt_003AC0A4.drv.cpp uses common/align.h. src: flow_003.cpp, C_vt_003AC148.cpp, C_vt_003AC0A4.cpp, C_vt_003AC03C.cpp.

PROPOSED symbols.csv ROWS
0x00064500,FlowPickNext,func,cdecl,matched,frontend/flow/flow_003,picks the next menu-flow state from the request flags (g_frontEndRequest+0xD0 etc.)
0x00064920,FlowRequestState,func,eax=ctx,matched,frontend/flow/flow_003,ctx+0x2D flag; same selection plus the 0xE0/0x928 states
0x00067420,C_vt_003AC148::OnMessage,func,thiscall ret 0x10,matched,frontend/flow/C_vt_003AC148,vtable slot 0 (+0x58 sub-state)
0x00067670,C_vt_003AC148::Slot1,func,thiscall ret 0x10,matched,frontend/flow/C_vt_003AC148,vtable slot 1; switch on b (1/3/6/0x4A/0x4B) options dialog result
0x000674A0,FlowOptionsResult,func,self=eax code=ecx,unverified,frontend/flow/C_vt_003AC148,not decompiled; about 0x160 bytes; called from 0x67420 with b
0x00072F50,C_vt_003AC0A4::Slot2,func,thiscall,matched,frontend/screens/C_vt_003AC0A4,vtable slot 2: advances the two playout positions and calls C_vt_003AB4C0::Func_CA700
0x00072FE0,C_vt_003AC0A4::Func_72FE0,func,this=esi ret=al,matched,frontend/screens/C_vt_003AC0A4,steps the tally rows; true when finished
0x00073950,C_vt_003AC0A4::Func_73950,func,this=eax,matched,frontend/screens/C_vt_003AC0A4,queues the result row by g_raceState+0x1794
0x000739F0,C_vt_003AC0A4::Func_739F0,func,this=eax flag=dl,nonmatching,frontend/screens/C_vt_003AC0A4,queues result rows (0xE/0xF/0x10 then 0x12 with 8/9/0xA)
0x00081090,C_vt_003AC03C::Show,func,this+mode stack ret 8,matched,frontend/screens/C_vt_003AC03C,was CExtrasMode::Show; returns true
0x000812A0,C_vt_003AC03C::Func_812A0,func,this=ecx mode=eax,matched,frontend/screens/C_vt_003AC03C,stores mode (+4) and sets the title text from textbank 1751..1753
0x00081320,C_vt_003AC03C::Func_81320,func,this=eax index=esi,matched,frontend/screens/C_vt_003AC03C,shows the lobby list entry text (width 80.0f)
0x000B5D80,TallyStartRow,func,type=eax arg=ecx tally=edx extra stack ret 4,unverified,frontend/widgets/widgets_002,starts a tally row of C_vt_003AB488 (writes +0xD4 time and +0xD8 duration)
0x000BD180,C_vt_003AB4E0::Func_BD180,func,this=ebx a=eax 3 stack ret 0xC,unverified,frontend/widgets/C_vt_003AB4E0,lobby widget (re)start; stores mode at +0x234
0x000C9F50,C_vt_003AB4C0::Func_C9F50,func,this=ecx,unverified,frontend/widgets/C_vt_003AB4C0,EBP frame with and esp
0x000CA700,C_vt_003AB4C0::Func_CA700,func,this stack ret 0xC,unverified,frontend/widgets/C_vt_003AB4C0,(pos,last) called per playout half from C_vt_003AC0A4::Slot2
0x000D6160,ModeTextOn,func,index=eax mode=ecx ret=eax,unverified,frontend/widgets/C_vt_003AB570,returns the text-bank string for the entry in mode 0..3
0x000D61E0,ModeTextOff,func,index=eax mode=ecx widget stack ret 4,unverified,frontend/widgets/C_vt_003AB570,as 0xD6160 for the other state
0x000D6320,C_vt_003AB570::Func_D6320,func,this=eax 3 stack mode=ebx ret 0xC,unverified,frontend/widgets/C_vt_003AB570,EBP frame with and esp -16

CONTEXT PACK ISSUES (for tools/ctxpack.py)
- The size printed for 0x67670 and 0x73950 in the batch header includes trailing jump-table data (the per-function note said so, the header did not).
- The pack said "slot 1 of C_vt_003AC148" for 0x67670, but the class declares only OnMessage; the second virtual had to be added (header addition).
- 0xB5D80 was printed as `?` with regs[eax ecx edx] and no roles; I read the disassembly to find that EDX is the widget pointer and ECX/EAX the first two args.
- No hint that a register-returned value (0xD6160/0xD61E0 return EAX) feeds the next call's stack argument (0xCAD00 text); I decoded it by hand.
- Alignment status per function and per call (tools/alignscan.py mode/pad and `:A` calls) is not in the pack; it decides which stand-ins need ALIGN_NEED().
- 0x674A0 was listed as "regs[eax ecx]" without saying EAX is this and ECX the third message argument.
- The stand-in greps point at drivers in other TUs that use the older w4a_align.h or screen_standins.h models; nothing says which alignment model is current (common/align.h).
