Batch p395_fron report

va | size | status | attempts | note
0x0007FC60 | 0x30C (pack said 0x37c; disassembly ends 0x7ff6c) | NONMATCHING | 5 | NameEntryKey(int key, SNameEntryFlow *s): frame, both jump tables (dword, one label per key via duplicated bodies), all arms match; only state 4 differs (game jumps back into the state-0 key 0x31 block, ours repeats it; goto moved that block after the others)
0x000E6320 | 0x38A | NONMATCHING | 4 | Func_E6320: prologue, inline AddChild, Alloc, SetPromptText call match; XMM numbering/schedule of the sprite maths differs (same family as SetRowType 0xE3F20) and frame is 0x10 bigger
0x000D6980 | 0x392 | NONMATCHING | 6 | FeSlotSlideFrom: convention, layout, SetupText call match; XMM numbering (1.0 / alpha / dir) and temporary spills of q = ref->pos + size * *p differ
0x000DD250 | 0x3D9 | NONMATCHING | 6 | C_vt_003AB4D0::Rebuild: frame, first loop, dead switch, slots match; second loop entry guard folded by us (game re-reads count from memory)

Counts: 0 matched / 4 attempted / 4 assigned. Progress filters: screens_019 13/16, C_vt_003AB500 22/54, C_vt_003AB4D0 10/29 (no regressions).

New matching rules
- A jump-table switch with several keys sharing one body: write every label with its own duplicated body to get the game's dword table; grouped labels give a byte-index two-level table (0x7FC60, same as 0x7E660 note).
- Driver alignment: a target called through its own ALIGN_UNTRUSTED_CALL helper got `and esp,-8` + push ecx where the game has a plain frame; putting the call in the same helper as the already-matching sibling (CallKeys) gave the plain `sub esp,8` frame. Try moving the call between helpers before touching stand-ins (0x7FC60).
- Rebuild 0xDD250: `and esp,-16` frame is reproduced by a dead `CVec4` local; a shared loop index declared first and `unsigned sel = m_sel` (movzx + dword spill) fix the stack-slot order.
- Fixed-constant-count loops: after `Count() = 12` our compiler folds the loop guard; the game keeps `cmp word [this+0x252],0` (unsolved; byte stores worse).

Split corrections: none. 0x7FC60 length is 0x30C (ends 0x7FF6C where the jump table starts), not 0x37C.

Merge items (header owners)
- none in include/. Stand-in/harness edits: harness/frontend/screens/screens_019.drv.cpp (SwitchSaveFlow stand-in, NameEntryKey call added to CallKeys); harness/frontend/widgets/C_vt_003AB500.stubs.cpp (Func_E6320 stand-in replaced by FormatInt stand-in); harness/frontend/widgets/C_vt_003AB4D0.drv.cpp (removed Rebuild and FeSlotSlideFrom stand-ins, FE_SETUPTEXT, g_feColourSelected, g_fe_5715F8/5716D8/5717A8/571570 defined+escaped).
- src changes: FeSlotSlideFrom prototype flag int -> bool (same file, callers pass literals); src/frontend/widgets/C_vt_003AB500.cpp now includes score/scoremessage.h (FormatInt); screens_019.cpp includes game/locks.h.

Proposed symbols.csv rows
0x0007FC60,NameEntryKey,function,custom(eax=key;ecx=flow),medium,p395_fron,key handler of the name-entry save flow at 0x55AB74 (state at +8)
0x000E6320,C_vt_003AB500::Func_E6320,function,thiscall-custom(eax=this;edx=index;ret 0xC),medium,p395_fron,adds a tally row (bar + count text)
0x000D6980,FeSlotSlideFrom,function,custom(ecx=pos;edi=slot;xmm0=u;ret 4),medium,p395_fron,slides the picker text sprites in
0x000DD250,C_vt_003AB4D0::Rebuild,function,thiscall-stack(ret 4),medium,p395_fron,rebuilds the entry sprite blocks
0x005715F8,g_fe_5715F8,data,float,low,p395_fron,dynamic-initialised scale used by FeSlotSlideFrom (alpha ramp)
0x005716D8,g_fe_5716D8,data,float,low,p395_fron,dynamic-initialised scale used by FeSlotSlideFrom (unit ramp)
0x005717A8,g_fe_5717A8,data,float,low,p395_fron,text offset for FeSlotSlideFrom (flag 0)
0x00571570,g_fe_571570,data,float,low,p395_fron,text offset for FeSlotSlideFrom (flag 1)

Pack gaps
- ctxpack gave no struct for the slide slot (stride 0x40: four sprite pointers at +0, signed char dir at +0x22); CPickSlot in include/frontend/C_vt_003AB4D0.h is wrong (reverse bool at +0xC overlaps a sprite pointer): added file-local SSlideSlot.
- Pack listed 0x7FC60 as 0x37c bytes; true end 0x7FF6C.
- Pack did not mention that the TU drivers already had stand-ins for three of the four targets (Func_E6320, FeSlotSlideFrom, Rebuild) that had to be removed.
