Batch p369_fron report

va | size | status | attempts | note
0x000A9A90 | 0x278 | not-attempted | 0 | callback with 15 stack dwords in C_vt_003ABE74 (no src/driver yet); out of tool budget after a source-file loss recovery (see below)
0x00082010 | 0x27c | NONMATCHING | 1 | C_vt_003ABEB4::Func_82010. Same instruction sequence/callees; ours bases the per-row cell stores on the text field (+0x28, lea eax,[esi+0x4c8]) instead of the cell start (+0x4a0), and hoists the float constants in another order. Permuter candidate. Struct view SGoalScreenView in screens_021.cpp (offsets verified by size check 0x72C).
0x000B3E70 | 0x283 | NONMATCHING | 3 | COnlineScreen3ABE34::Func_B3E70. Body/order follow the disassembly; game homes this=ESI, WStrFormat arg4=EBX (xor ebx,ebx, 5 stack args), 0x58 locals; ours this=EBX, 6 pushes, 0x50 locals (WStrFormat real body or stand-in). Callee-saved homes differ everywhere.
0x000A9590 | 0x343 | not-attempted | 0 | COnlineScreen3ABE74::Activate (this on the stack, ret 0xC); no budget left

Counts: matched 0 / attempted 2 / assigned 4. TU C_vt_003ABE34 is now 5/13 matched (no regression), screens_021 5/7.

INCIDENT (read this): while inserting B3E70 into src/frontend/online/C_vt_003ABE34.cpp I clobbered the file with a bad
python splice (index() found an earlier '// 0xB4100' comment). I rebuilt it from build/permuter/.../0xb4350/w_base
(copy of the TU from Oct 6 04:01, 9 functions) + the OnlineEnterWait text I had on screen + a rewritten Func_B3C40
(re-matched, MATCH, 3 builds). Restored functions: B2FB0, B3C40, B4350, B44D0, ShowBackPrompt, PollExitPrompt, B3340,
EnterWait, ReadPadChar, PollUserState, Activate, Slot0. Statuses after the rebuild are the same as the pack
(5 MATCH: B2FB0, B3C40, B44D0, ShowBackPrompt, ReadPadChar). The permuter copy contained "0x...u i64" (space) artefacts in
two sfx Play constants; fixed to ui64. Comments of the restored NONMATCHING functions are the originals (copied from
the permuter base and from the pack). Please diff the file in git against HEAD to confirm nothing else drifted
(function bodies for B4350/B44D0/ShowBackPrompt/PollExitPrompt/B3340/PollUserState/Activate/Slot0 come from the
permuter base, which could be older than HEAD by minutes-hours; the harness statuses are unchanged).

New matching rules
- Two identical inline copies of a "back sound" block in a switch (0xB3C40): the first arm must be written with the
  opposite branch polarity (`if (!enabled) PlayB else PlayA`) or the compiler merges the whole block into the later copy
  (jmp); the later copy keeps `if (enabled) A else B`. Identical copies = one jmp.
- A struct view over a class region holding a CVec4 (movaps) must store the colour as float[4] and assign through
  `*(CVec4 *)p = g;`, else the view's alignment padding shifts offsets; CVec2 members are 8-aligned (round the size up).

Split corrections: none.

Merge items (headers)
- include/frontend/online/screens_C_vt_003ABE34.h: replaced `char m_pad384[0x390-0x384]` by `char m_passcode[8]; int m_38c;` (same size, CheckSize kept).

Harness changes
- harness/frontend/online/C_vt_003ABE34.drv.cpp: removed the Func_B3E70 stand-in; added g_fe_4A30F0, C_vt_003AB4D8::Init stand-in (this=EDI, ALIGN_NEED), include common/align.h.
- new harness/frontend/online/C_vt_003ABE34.wstring.cpp (real WStrFormat body, copy of the ABE04 one); ONL_WSTRFORMAT no longer defined in this driver.
- harness/frontend/screens/screens_021.drv.cpp: removed the Func_82010 stand-in; added Func_ECB60, g_feColourSelected, g_fe_56BD78, g_fontSmall, DrawFeCellFitB/FeDrawCellText stand-ins.

Proposed symbols.csv rows
0x00405E90,s_errPos,data,-,medium,p369_fron,CVec2(0,168) Func_B3E70 text box position (pivot 0x405E98, size 0x405EA0, anchor 0x405EA8)
0x004A30F0,g_fe_4A30F0,data,-,medium,p369_fron,CVec2 (0,0) pivot used by Func_B3E70 SetupPanelEx
0x0056BD78,g_fe_56BD78,data,-,medium,p369_fron,float text scale of the goal list cells (Func_82010)
0x001C3750,DrawFeCellFitB,func,-,high,p369_fron,cell draw callback stored in the goal list hook table
0x001C4750,FeDrawCellText,func,-,high,p369_fron,cell measure/draw callback stored in the goal list hook table

Pack gaps
- Pack lists B3E70's WStrFormat as a plain callee; the real convention (arg4 in EBX) makes our driver's choice decide everything: the pack should say whether to use the real body or the stand-in.
- Pack never showed the source of already-matching functions in the TU; a splice mistake would be unrecoverable without permuter copies. tools should keep a backup of src files per run.
- 0xA9A90's pack shows only 15 stack slots and no callers (virtual/callback): the pack should name the vtable/callback table that references it (0xA99F0 is the address-taken neighbour).
