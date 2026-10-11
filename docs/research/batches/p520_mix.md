Batch p520_mix report

Per-TU counts (python tools/progress.py <tu>):
  C_vt_003ABF94: before 20/30 (pack), after 20/31   (new function counted, NONMATCHING; no regression)
  C_vt_003AB540: before 2/5 (pack), after 2/6      (C1970 and Release still MATCH)
  world_008:     before 0/6 (pack), after 0/7      (all NONMATCHING as before)
(One progress run of ABF94 hit a transient `racers.h(51) 'lap' redefinition` error from another agent's header edit; the re-run was clean.)

va | size | status | attempts | note
0x000932B0 | 0x595 | NONMATCHING | 3 | Func_932B0: full 17-case switch written (structure, callees, case order follow the game); 311 diff lines: game this=EDI frame 8, ours EBX frame 0x10; callee stand-ins in new harness/frontend/online/C_vt_003ABF94.p520.cpp not yet game-shaped (CBuddyList IsJoinable/GetPresence this lands on stack/EDX not ECX, SetPrompt prompt in EAX not ESI)
0x000C1BD0 | 0x28d | NONMATCHING | 3 | Func_C1BD0 now real source (returns bool, was void/stand-in); calls, constants, stores agree; register homes differ: game ESI=g_feTextureId, EBX=zero constant, row loop is a countdown with 3 walked pointers + counter at [esp+0xC]; ours indexes (133 diff lines)
0x0019BF30 | 0x2bd | NONMATCHING | 5 | StepLane: whole body matches in structure/ops; only register assignment differs (game this in EBX, maxParam in EAX, XMM spill into the dead lane arg slot; ours this EDX, maxParam EBX, push ecx spill)

Files changed
  src/world/world_008.cpp (StepLane added)
  harness/world/world_008.drv.cpp (removed the StepLane stand-in)
  src/frontend/widgets/C_vt_003AB540.cpp (SLogCell, AddChildInline, Func_C1BD0; includes screenmgr.h, fecommon.h)
  include/frontend/C_vt_003AB540.h (Func_C1BD0 now returns bool; Func_C1970 caller unchanged, still MATCH)
  harness/frontend/widgets/C_vt_003AB540.drv.cpp (removed the C1BD0 stand-in; added g_feFade, DrawFeCellFitB/FeDrawCellText callback stubs)
  src/frontend/online/C_vt_003ABF94.cpp (Func_932B0 added after PollBrowseInput; local CBuddyList method declaration; includes gamemodes/modetext.h)
  harness/frontend/online/C_vt_003ABF94.drv.cpp (removed the Func_932B0 stand-in)
  harness/frontend/online/C_vt_003ABF94.p520.cpp (NEW stand-ins: CLobbyClient::QueryOnline, CBuddyClient SendAction/Decline/Ignore/Block/Accept, CBuddyList GetPresence/IsJoinable, C_vt_003AB5A0::SetPrompt, FormatWithText)
  No existing declaration signature changed except C_vt_003AB540::Func_C1BD0 void -> bool (no other users).

New matching rules / findings
  - CBuddyList (cg1/peerjoin.h) cannot be included together with cg1/buddyclient.h (BuddyApiFind return type clash, BuddyIsJoinable linkage): declare the two methods in a local `class CBuddyList` (src and harness).
  - The game's 0x932B0 calls Play() twice (enabled / not enabled) with the flag argument 1 / 0: write two calls (if/else), not one call with the flag.
  - The 0x1C1530 CFeNode::AddChild body is inlined into C1BD0; a file-static __forceinline copy reproduces the shape (stores parent, then pos, size, colour).
  - StepLane's natural convention (no CONV_STACK macros) already is this+lane on the stack, ret 8.

Split corrections
  - 0x932B0 real extent is 0x932B0-0x93845 (0x595 bytes, jump table at 0x93848-0x9388B); the task's 0x24F and the start list's 0x93500 start are both inside it. 0x93500 is not a function start: add 0x93500 to config/not_functions.txt (it is mid-instruction of the `call 0x1be710` sequence at 0x934F3-0x93515).
  - 0xC1BD0 ends 0xC1E5D (int3 padding after `ret 4`); 0x19BF30 ends 0x19C1ED. Previous functions in the TUs (0xC1970, 0x19B890, 0x931B0) do not overlap them (0xC1970 tail-jumps/falls to C1BD0; checked).

Merge items for header owners
  - include/frontend/C_vt_003AB540.h: Func_C1BD0 is `bool` (returns true).
  - Func_932B0 callee conventions (for stand-in owners): QueryOnline this=ECX 3 stack ret 0xC; SendAction/Decline/Ignore/Block this=EAX done=ECX user=EDX name on stack ret 4; Accept this=ESI name=EBX 2 stack ret 8; GetPresence/IsJoinable name=EAX this=ECX out on stack ret 4; SetPrompt this on stack prompt=ESI ret 0x10.

Proposed config/symbols.csv rows (addresses only if not already present)
0x000932B0,COnlineScreen3ABF94::Func_932B0,function,thiscall-eax,medium,p520_mix,browse list accept action; 17-case switch; real extent 0x932B0-0x93845 jump table 0x93848
0x00093848,g_ABF94_AcceptJumpTable,data,,high,p520_mix,17 dwords jump table of Func_932B0
0x000C1BD0,C_vt_003AB540::Func_C1BD0,function,thiscall-eax,medium,p520_mix,log widget set-up; returns true; inlines CFeNode::AddChild
0x0019BF30,CTrafficJunction::StepLane,function,stdcall,medium,p520_mix,queue the next car at the lane line; this and lane on the stack ret 8

Context pack gaps
  - World_008 pack showed no CTrafficCar field names for +0x41/+0x45/+0x49 (path/ahead/m_49): had to read trafficlight.h.
  - The ctxpack for 0x932B0 listed only the first 40 instructions and the callee list without the jump-table targets/case values; the table had to be read with xbedata.
  - tools/variants.py takes the src path relative to src/ without .cpp (world/world_008), the pack never says so.
  - The pack's g_netSession note did not say act.cpp already keeps it as raw storage (CLobbyClient is polymorphic): the lobby call is a direct (devirtualised) call on g_netSession.m_lobby.
