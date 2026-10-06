p358_fron report

va | size | status | attempts | note
0x000C3E90 | 0x230 | NONMATCHING | 8 | Func_C3E90. Font arm, icon arm, counter tail and prologue match; only the prompt arm (kinds 8/9, SetPromptText) schedules differently (game loads height, g_textBank, strings before the 0.5 constant and pushes colour+pivot together). Arm order (id != 0xF90 first, icon arm last) and local order (size, pivot, pos; tex local first) were needed.
0x0007E660 | 0x1E5 (batch said 0x23C: the table follows at 0x7E848) | NONMATCHING | 4 | SaveMenuKey(s=ESI, key=ECX). Everything matches except one instruction order in the state-2 arm (`push 0,0,text; mov ebx; xor cl,cl; push 0` in game). Needs the six identical 0x2E.. labels written separately (dword table) and a switch (not if) for 0x30/0x32.
0x0007F9D0 | 0x248 (batch said 0x288) | NONMATCHING | 3 | ShowSaveMessage(s=ESI, kind=EDI). Only case 5: game pushes the hint widget address from ECX (kept across Release), ours the immediate (+4 bytes). All other blocks and the 16-entry dword table match.
0x000A05B0 | 0x23D | NONMATCHING | 4 | COnlineScreen3ABF34::UpdateNATData (this on the stack, ret 4). Structure and calls agree; registers differ (game: this=EBP, count=EBX/EDI, imm 3; ours hoists 3 into ESI).

Counts: 4 attempted, 0 MATCH, 4 NONMATCHING (all written, compiling).
Per-TU harness: screens_019 13/15 (the 13 previous matches kept, ConfirmNameEntry 0x7FFE0 now reports MATCH); C_vt_003ABF34 24/34 (no regression); C_vt_003AB518 3/8.

REGRESSION TO NOTE: C_vt_003AB518 FeCentreNodes 0x40C0 matched before; with the real Func_C3E90 body in the TU (CVec2 locals) the harness gives 0xC3D00 an aligned frame and FeCentreNodes loses the game's `and esp,-8` (ours entry-aligned, `sub esp,8`). Not a source change to FeCentreNodes; needs alignment-provider work in harness/frontend/widgets/C_vt_003AB518.drv.cpp (or the final link will show it). Also removed the old Func_C3E90 stand-in from that driver (now the real body).

New matching rules
- Dword jump table for the inner switch needs each identical case body written as its own label (even if the compiler then merges the blocks); grouped labels give a byte-index table (0x7E660).
- A two-label `sub eax,0x30; je; sub eax,2; jne` compare = `switch (k) { case 0x30: case 0x32: }`, not `if (k==0x30||k==0x32)` (0x7E660).
- `goto` into a shared case tail threads the tails and makes it worse (0x7F9D0 case 5/9).
- Text-bank string pointer locals (`strings`/`tb`) change which register the height float-bits take; the natural inline `g_textBank->strings[id]` in the argument gave the closest prompt arm (0xC3E90).
- Player vtable slot called with its arg left on the stack: `Func_1BC900(rec, 3)` where `push 3; call [vt+8]; push eax; call` = the slot takes only this (ret 0) and the 3 is the lobby call's second argument; use a __fastcall function-pointer typedef for the vcall (__thiscall pointer typedefs are rejected: C4234).

Split corrections
- 0x7E660 function ends at 0x7E845 (size 0x1E5, then the jump tables 0x7E848/0x7E868); 0x7F9D0 ends at 0x7FC18 (0x248), table 0x7FC18-0x7FC58. The batch sizes included the tables.

Merge items for header owners
- include/frontend/online/screens_C_vt_003ABF34.h: added `void UpdateNATData();` to COnlineScreen3ABF34 (0xA05B0).
- harness/frontend/widgets/widget_standins.h: g_2dTextDraw[] stand-in array grew to 3 entries (index 2 is used by 0xC3E90).
- New files: harness/frontend/widgets/C_vt_003AB518.prompt.cpp (SetPromptText stand-in copy).
- Untyped externs added locally in src: g_c518Colours (0x3963B4, int per kind, g_feFade colour index), g_fe_46465C (0x46465C, CTexture*), g_saveSpaceNeeded/g_saveSpaceFree (screens_019.cpp).

Proposed config/symbols.csv rows
0x0007E660,SaveMenuKey,func,esi=screen ecx=key,likely,p358_fron,save-delete prompt key handler (switch on state then key)
0x0007F9D0,ShowSaveMessage,func,esi=flow edi=kind,likely,p358_fron,message box + hint for save-flow kind 0..15
0x000C3E90,C_vt_003AB518::Func_C3E90,func,this=ebx style=eax id on stack ret 4,likely,p358_fron,text/prompt/icon sprite for the next table entry
0x003963B4,g_c518Colours,data,,likely,p358_fron,int per kind: g_feFade colour index used by 0xC3E90
0x0046465C,g_fe_46465C,data,,likely,p358_fron,CTexture* of the banner icon (g_carSlots+0x644)

Pack gaps (for ctxpack)
- 0x7E660/0x7F9D0 batch sizes include the trailing jump tables; the pack's disassembly stops correctly but did not say which arg is what (esi = screen/flow object, ecx/edi = key/kind): had to read callers.
- Pack did not give the jump-table contents; used xbedata --as ptr.
- Pack did not warn that a stand-in (C3E90) removal changes alignment of a matched sibling (FeCentreNodes).
- 0x1BC900's pack signature (stack[+4,+8,+c] ret 8) hides that one of the two stack args was pushed by an earlier vcall site.
