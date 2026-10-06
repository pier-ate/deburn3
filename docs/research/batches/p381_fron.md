p381_fron report
================
va       | size  | status         | attempts | note
0x97B40  | 0x2e9 | NONMATCHING    | 6        | COnlineScreen3ABE04::PollList. Every instruction matches except callee-saved push placement: game pushes ESI at entry (array at esp+0x10), ours shrink-wraps the ESI push before MenuAccept (known "Lazy saves" item). Tried: || form, goto-update, else-if chain, mode-first load. Permuter candidate.
0x6C410  | 0x27e | NONMATCHING    | 5        | C_vt_003AC1D4::OnMessage (pack said 0x2ec; the disassembly ends at 0x6c68e, jump tables follow). Instruction stream equal; layout differs: game keeps one FlowStepD copy inline after the m_18 chain of result 3 (result 0 jumps to it), ours puts the shared tail after the 0x3E arm; also `mov [463AFC],reg` before `mov ecx,esi` in the first FlowStepC arm. 7/8 in TU (no regression).
0x977D0  | 0x317 | not-attempted  | 0        | Activate; needs ~10 callee stand-ins (aligned-callee set, SetupTextBox xmm6, Alloc ...) and an aligned provider; ran out of tool budget. Signature facts: persona=EAX (it is a char*), this=stack+4, mode=stack+8, ret 8.
0xAF090  | 0x2ea | not-attempted  | 0        | COnlineScreen3AC094 setup (`and esp,-16`, esi=this, movaps g_feColourSelected, DrawFeCellFitB/FeDrawCellText callbacks); not started.

New matching rules / observations
- 0x6C410: `case`-per-result message handler with a byte-index jump table: case labels 0,3,0x19,0x1a,0x1b,0x3e. Bodies are laid out in source order (0x1b StoreName block BEFORE 0x1a HideKeyboard), so write 0x1b first; `case 0x19: break;` keeps its own table slot (dead arm). Same CONV_ALIGN_NEED() needed as sibling 0x69E40. `g_fe_463C3C = 0` must be stored inside each branch of the picked-vehicle if/else (hoisting it after changes instruction order).
- A constant `2` used for msg-2, ==2 compares and stores gets EDI at entry in 0x6C410 without any special handling.
- CNetComms::SetVoicePort stand-in: this=EAX, port=ECX needs `this` used first then port (declaration order).

Split corrections
- 0x6C410 size is 0x27e (ends 0x6c68e); jump tables 0x6c690 (7 dwords), 0x6c6ac (0x3f bytes), 0x6c6ec (4 dwords) follow.
- 0x6C700 is NameEntryActivate (__stdcall, src/frontend/screens/screens_013.cpp), not an unknown function.

Merge items
- None to existing headers. flow_018.cpp now declares locally (externs): g_fe_463B14, g_fe_463B18, g_fe_463B2C[], g_fe_55C468, g_fe_55BDA0[5], NameEntryActivate; g_fe_463B2C is an array here (as in flow_014) but a plain int in C_vt_003AC1F0.cpp: header owner should unify.
- src/frontend/online/C_vt_003ABE04.cpp: added `extern CFeHelpText g_fe_46889C;` and static table s_reasonIds[8][2] (0x3EB018 data; owner of that .data TU should define it).
- Harness: C_vt_003ABE04.drv.cpp now defines g_fe_46889C and stand-ins C_vt_003AB4C0::SetHelp/Release/Slot0 (aligned-callee variants live in C_vt_003AC0C0 / ABE4C drivers; this one is unaligned because PollList is not an aligned frame). flow_018.drv.cpp gained stand-ins (GetPickedVehicle, GetEventTrack, SetVoicePort, NameEntryActivate, StoreName, HideKeyboard, CInput::ReleasePlayer this=EDI player=BL) and HarnessEntry got a 5th param `int c`.

Proposed symbols.csv rows (only new addresses)
0x00097B40,COnlineScreen3ABE04::PollList,function,thiscall-stack,medium,p381_fron,this on stack ret 4; reasons list nav/accept/back
0x0006C410,C_vt_003AC1D4::OnMessage,function,thiscall,medium,p381_fron,state 0x100 message handler; jump table 0x6C690/0x6C6AC
0x003EB018,s_reasonIds,data,,medium,p381_fron,8 pairs {?,help text id} for the report-reason list
0x0006C700,NameEntryActivate,function,stdcall,high,p381_fron,screens_013.cpp (already decompiled; pack listed it as unknown)

Context pack issues
- 0x6C410 size in the batch list (0x2ec) includes the jump tables; the pack caught it ("note") but the harness extent should stop at 0x6c68e.
- Pack did not say that Activate's persona (EAX) is really a char*, nor that 0x6C700 = NameEntryActivate.
- The ctxpack Read was truncated at 25k tokens per call (950 lines); needs 3 Reads.
