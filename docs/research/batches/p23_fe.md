Batch p23_fe report (Sonnet). 10 functions assigned, 10 attempted, 6 MATCH, 4 NONMATCHING.

va | size | status | attempts | note
0x00076430 | 0xce | MATCH | 5 | Func_76430(screen, mode) __stdcall free fn (this/mode on the stack, ret 8). switch needs explicit case 0,1,2 + default (see rules). src/frontend/screens/C_vt_003ABF4C.cpp
0x00076500 | 0xd5 | MATCH | 1 | C_vt_003ABF4C::Slot0 (virtual)
0x00089950 | 0xc3 | MATCH | 4 (+10 source variants that changed nothing) | ChoiceViewShow(self=ESI, mode on stack) __stdcall. Matched only after the driver got SS_R7B (stand-ins count as NEED/aligned callees, R7b); the tail variants (m_68 store from ebp vs 0) were irrelevant. src/frontend/screens/screens_027.cpp
0x00089DC0 | 0x114 | NONMATCHING | 7 | C_vt_003ABE0C::Func_89DC0(bool flag) (this on stack, flag=AL, ret 4, returns true). Frame (and esp,-16 via a dead CVec4), call order and store order all match; only the screen pointer's register differs (ours EDI, game ESI reloaded after the 0xD4700 call) and the scratch regs that follow. tried: dead CVec4, escaped globals (store order), member vs __stdcall free fn, layer local late, flag-first, no alias local
0x00089EE0 | 0xf3 | MATCH | 1 (with SS_R7B in the driver) | C_vt_003ABE0C::Slot0 (virtual)
0x000816D0 | 0xf4 (really 0xe0, ends 0x817AF; jump table 0x817B0-0x817C3 follows) | MATCH | 1 | Func_816D0(page=ESI): five cases, each its own Setup call with its own int id local
0x000AB750 | 0xf8 | NONMATCHING | 5 | C_vt_003AC0B8::Func_AB750 (this=EBX). Identical body; the game pushes EBP lazily after the switch and pops it right after cmp esi,ebp, ours pushes it with ESI/EDI at entry. tried: switch vs if-chain, old read per case, now read inside the branch
0x00081550 | 0x175 | MATCH | 2 | C_vt_003ABE9C::Slot0 (virtual): the up and down branches share one tail only when written as if / else-if with the accept test in the final else + return
0x000813B0 | 0x19d | NONMATCHING | 5 | ExtrasListOpen(CExtrasList*) __stdcall (declared void CExtrasList::Close() in flowscreens.h; the game returns true). Same instructions; address LEAs for list/items scheduled earlier and in swapped registers, last item's two flag stores after the pushes. tried: list/items locals at the top or mid-way, list stores late
0x000AB320 | 0x1f1 | MATCH | 3 | C_vt_003AC0B8::Func_AB320(const SLobbyFilter*) (this on stack, filter on stack, ret 8, returns true); needed SS_R7B + ALIGN_PROVIDER + kind store of body[0] through a SMenuBody *body local and the filter re-read through view->m_filter

Progress after (python tools/progress.py <TU>): C_vt_003ABF4C 2/2, screens_027 2/3, C_vt_003ABE9C 2/3, C_vt_003AC0B8 1/2.
Regression check on TUs whose headers I touched: see the last section.

== New matching rules ==
- A 3-way switch(mode) whose original compares "sub eax,0; je; dec eax; je; dec eax; jne default" with the case-0 and default blocks shared: write explicit case 0 / case 1 / case 2 plus a separate default with the same body as case 0 (0x76430). "case 0: default:" merged, or cases 2,1,0, gives a different block layout.
- Two branches that tail-share a store+call (dec/inc edx then one "mov [pos],dx; mov [cursor],esi; call") match only as: if (up && c) a--; else if (down && c2) a++; else { <other test+action>; return; } <shared tail> (0x81550). Separate else-if blocks each with their own call do not merge.
- Functions whose original has "and esp,-16": a dead CVec4 local gives the frame; the callee stand-ins need SS_R7B (ALIGN_NEED via SS_NEED()) for frame and push-ecx parity (0x89950 only matched with SS_R7B; 0x89EE0 too).
- Globals LTCG sinks past heap-layer stores (g_feCurrentScreen, g_feFlag_55927F, g_feScreenPhase, g_feScreenTimer, g_feFlag_55927D) must be address-taken in the driver when the original keeps their stores in source order between widget stores (0x89DC0).
- Args that are .data constant tables passed by address (C_vt_003AB5B0::Setup's five float tables) are separate externs; in the harness define them as plain non-const arrays plus an escape array.
- Callee with this on the stack and count=EAX, colours=EDX: declare (colours, count, ...) so the call site sets EAX before EDX (R9: later-declared set first, register args included); the stand-in uses count first and colours through the pinned __fastcall sink.
- "mov byte [ecx+0xd],dl" for one member of a repeated field group = that group is written through a SMenuBody *body local that is also the call argument; the other groups use direct view->m_body[i] stores.
- A late "push ebp" after a switch with the pop right after the last use (0xAB750) is NOT reproduced by plain source variants: unsolved (candidate for the permuter).
- SetItem's "on" parameter is a full int in the game (callers push the dword they read): needs an int overload; *(bool *)&int does not work (see ABF1C's NONMATCHING note too).
- Re-read a stored member instead of the parameter after a call when the original reloads it from the object (view->m_filter->a, not filter->a): the parameter stays on the stack, the member load is [ebp+0x50].

== Split corrections ==
- 0x816D0: batch size 0xf4 is wrong; the function is 0xe0 bytes (0x816D0-0x817AF). 0x817B0-0x817C3 is its jump table (5 dwords), 0x817C4-0x817CF padding.
- 0x89C70 (0x14e bytes, in the screens_027 TU) is reached by a call (0x89A07) and by jmps from 0x89B34 / 0x89B48 (inside 0x89A20): 0x89A20 and 0x89C70 look like entry points of one shared body; the harness may start a false function at 0x89A20.

== Merge items for header owners ==
- include/frontend/p23_fe.h: NEW file (mine): views CChoiceViewFull, CScreenView0C, CExtrasListView, CScreenView0B8, SLobbyFilter, ISessionText, P23Raw<T>, the 12 table externs, decls Func_76430, ChoiceViewShow, Func_89C70, ExtrasListOpen, Func_816D0. Fold the views into the screen classes.
- include/frontend/screenmgr.h: added "bool Func_89DC0(bool flag);" to C_vt_003ABE0C, "bool Func_AB320(const struct SLobbyFilter *)" and "void Func_AB750();" to C_vt_003AC0B8.
- include/frontend/C_vt_003AB500.h: added "void Func_E78B0(int mode);" (0xE78B0, this=ECX, mode=EAX).
- include/frontend/C_vt_003AB5B0.h: added "bool Setup(const float *colours, int count, const int *ids, const float *a..e)" (0xCB470, this on stack, count=EAX, colours=EDX, ret 0x1C).
- include/frontend/C_vt_003AB598.h: added "void Func_D5DD0();" (this=EBX).
- include/frontend/C_vt_003AB4C8.h: added overload "void SetItem(int item, int on, float scale)". MERGE: the real parameter is an int; replace the bool one.
- flowscreens.h: CChoiceView::Show (0x89950) and CExtrasList::Close (0x813B0) return true in the game but are declared void. I defined free functions (ChoiceViewShow, ExtrasListOpen) instead; callers in src/frontend/flow/C_vt_003AC1F4.cpp and C_vt_003AC138.cpp still reference the undefined void members until the headers are fixed (make them bool and move the bodies).
- C_vt_003AC150.h: ScreenRefresh(bool, C_vt_003ABE0C*) is 0x89DC0 and returns true (declared void); replace by C_vt_003ABE0C::Func_89DC0.
- COnlinePlayerInput (screens_C_vt_003ABF34.h): fields +0x28 (up), +0x34 (down), +0x40 (accept), +0x58 (back) are shorts read by 0x81550 (P23Raw<short>); name them.
- Layouts seen: C_vt_003ABE9C is 0x38 with m_cursor +4, m_08 +8 (-1 after open), CFeListPos +0xC, five CMenuItem +0x10; CChoiceView (C_vt_003ABF7C) has ints at +0x64 (mode) and +0x68; C_vt_003ABE0C has const unsigned short *m_04 (+4) and bool m_08 (+8); C_vt_003AC0B8 is {m_04 third row's index (0..10), m_08, m_0c row values, SMenuHeader +0x10 (count = selected row), SMenuBody[3] +0x14, SLobbyFilter* +0x50}.
- harness: new harness/frontend/screens/p23_standins.h (P23_* switches), harness/frontend/online/C_vt_003AC0B8.input.cpp (copy of the .input.cpp pattern). screen_standins.h and fe_standins.h untouched.

== Proposed config/symbols.csv rows ==
0x00076430,Func_76430,func,stdcall this-on-stack(screen) mode-on-stack ret 8 returns true,matched,frontend/screens/C_vt_003ABF4C,opens the C_vt_003ABF4C screen for mode 0..2
0x00076500,C_vt_003ABF4C::Slot0,func,thiscall virtual,matched,frontend/screens/C_vt_003ABF4C,
0x00089950,ChoiceViewShow,func,this=esi mode-on-stack ret 4 returns true,matched,frontend/screens/screens_027,CChoiceView::Show
0x00089DC0,C_vt_003ABE0C::Func_89DC0,func,this-on-stack flag=al ret 4 returns true,nonmatching,frontend/screens/screens_027,ScreenRefresh; screen register differs
0x00089EE0,C_vt_003ABE0C::Slot0,func,thiscall virtual,matched,frontend/screens/screens_027,
0x000816D0,Func_816D0,func,page=esi,matched,frontend/screens/C_vt_003ABE9C,rebuilds the extras icon row (0..4)
0x00081550,C_vt_003ABE9C::Slot0,func,thiscall virtual,matched,frontend/screens/C_vt_003ABE9C,
0x000813B0,ExtrasListOpen,func,this-on-stack ret 4 returns true,nonmatching,frontend/screens/C_vt_003ABE9C,CExtrasList::Close in flowscreens.h; scheduling differs
0x000AB750,C_vt_003AC0B8::Func_AB750,func,this=ebx,nonmatching,frontend/online/C_vt_003AC0B8,ebp push placement differs
0x000AB320,C_vt_003AC0B8::Func_AB320,func,this-on-stack filter-on-stack ret 8 returns true,matched,frontend/online/C_vt_003AC0B8,
0x00089C70,Func_89C70,func,this=eax,unverified,frontend/screens/screens_027,choice screen layout; shared body with 0x89A20 (not decompiled)
0x000E78B0,C_vt_003AB500::Func_E78B0,func,this=ecx mode=eax,unverified,frontend/widgets/C_vt_003AB500,not decompiled
0x000CB470,C_vt_003AB5B0::Setup,func,this-on-stack count=eax colours=edx ret 0x1c,unverified,frontend/widgets/C_vt_003AB5B0,icon row set-up (not decompiled)
0x000D5DD0,C_vt_003AB598::Func_D5DD0,func,this=ebx,unverified,frontend/widgets/C_vt_003AB598,not decompiled
0x000EF600,C_vt_003AB4C8::SetItem,func,this-on-stack item/on-on-stack scale=xmm5 ret 0xc,unverified,frontend/widgets/C_vt_003AB4C8,on is a full int
0x003942A4,g_fe_RowChoices0,data,int[6],unverified,frontend/online/C_vt_003AC0B8,text ids of row 0 (.rdata)
0x003942BC,g_fe_RowChoices1,data,int[4],unverified,frontend/online/C_vt_003AC0B8,text ids of row 1 (.rdata)
0x003942CC,g_fe_RowChoices2,data,int[11],unverified,frontend/online/C_vt_003AC0B8,text ids of row 2 (.rdata)
0x003942F8,g_fe_RowValues2,data,int[11],unverified,frontend/online/C_vt_003AC0B8,values of row 2 {0..7 9 10 11} (.rdata)
0x00404670,g_fe_404670,data,float[],unverified,frontend/screens/screens_027,icon table passed to C_vt_003AB5B0::Setup (also 0x404678/0x404680/0x4046A0/0x404690; 0x4A2E10 zero table)
0x00403D70,g_fe_403D70,data,float[],unverified,frontend/screens/C_vt_003ABE9C,icon table passed to C_vt_003AB5B0::Setup (also 0x403D78/0x403D80/0x403DA0/0x403D90; 0x4A2D20 zero table)

== Context-pack gaps (for tools/ctxpack.py) ==
- 0x89950 (this=ESI + one stack arg, ret 4): the pack says only "callee-pop: member or __stdcall"; it should say a free __stdcall with a register param first is fine.
- No alignment info for 0x89950 / 0x89EE0 although both only matched under SS_R7B stand-ins; run alignscan for every function that calls an ebp8-frame callee.
- Existing declarations CChoiceView::Show / CExtrasList::Close / ScreenRefresh are void while the original returns true (mov al,1); ctxpack should flag "mov al,1 before ret + void decl".
- Static .data tables passed as push-immediate args (0x404670 etc.) show as "?" globals; push of a .data immediate into a call should be labelled as the address of a table argument of that callee.
- 0xAB750's only caller is 0xAB73A inside 0xAB520 (not a virtual); the pack said "none direct" although convprobe --callers finds it.
- 0x816D0 size in the batch (0xf4) included the jump table.
- .rdata dword tables read by the batch (0x3942A4 etc., indexed loads like cmp [ecx*4+0x3942F8]) were listed as "?" without their extent; a dword-run dump would have saved the lookups.

== Regression check (progress.py after my header additions) ==
C_vt_003AB4C8 4/5, C_vt_003ABF1C 0/2 (both functions already annotated NONMATCHING), C_vt_003AC0D0 1/2, C_vt_003AB5B0 1/1, C_vt_003AB598 1/1, C_vt_003AC03C 3/3, screens_026 11/11, C_vt_003ABF5C 1/1: all still compile, no matching function lost.
