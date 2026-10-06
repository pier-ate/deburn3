p383_fron report

va | size | status | attempts | note
0x000ECB60 | 0x2ff | not-attempted | 0 | C_vt_003AB4A8::Func_ECB60: large float/aligned-frame function (and esp,-16, XMM4-7 hoists, 4 aligned callees); out of tool budget
0x0007DBD0 | 0x29d (batch said 0x304) | NONMATCHING | 7 | FeProfileMenuKey(key=EAX, screen=ECX). Tables, blocks, registers match; only state 5 differs: game does `jmp 0x7dc09` into the state-0/key-0x31 block, ours has a 0x20-byte inline copy, so later jcc offsets shift. goto forms make the compiler move the shared block to the end and hoist state=2.
0x0008D020 | 0x30b | MATCH | 1 | C_vt_003ABF1C::Func_8D020 (sibling of 0x79590 in C_vt_003AC0F8.cpp; Func_141400 inlined by hand, IsTrackOpen inlined by hand)
0x000EA640 | 0x310 | NONMATCHING | 8 | C_vt_003AB520::Release. All matches except the last inlined FeFree (root node unlink): game loads list->heap into ECX then EDX, ours EDX then ECX; `pop edi` after the first two zero stores.

Counts: 1 matched / 3 attempted / 4 assigned. No regressions (progress.py: widgets_007 2/9 unchanged, screens_017 4/5 (+1 NONMATCHING), C_vt_003ABF1C 3/6 (was 2)).

New matching rules
- Virtual slot called directly (C_vt_003AB520::Release 0xEA640): keep this=ECX by instantiating the class once in the driver (`C_vt_003AB520 g_w520Keep;`) and calling `x->C_vt_003AB520::Release()`; without the instance LTCG gives this=ESI.
- Recursive helper inlined exactly one level (CFeNode::FreeChildren into 0xEA640): driver copy of the real body marked `inline` + PIN_METHOD to keep the COMDAT for the recursive call. The src definition stays plain.
- Two-level switch with a dword jump table: shared-label arms give a byte-index table; write 0x32 and 0x36..0x39 as separate identical arms (compiler still merges code) to get the dword table (0x7DBD0).
- `cmp ecx,0x10` + `mov edi,0x10` at entry with later `state = 0x10` stores = constant register; no named variable needed.

Split corrections
- 0x7DBD0 size is 0x29d (ends 0x7DE6D), not 0x304 (batch list).

Merge items for header owners (all additions)
- include/frontend/screens_017.h: added FeProfileMenuKey(int key, C_vt_003ABEF4 *screen) (0x7DBD0, key=EAX, screen=ECX) and FeProfileMenuSetup(int mode, C_vt_003ABEF4 *screen) (0x7D8B0, mode=EDI, screen=ESI, not decompiled; stand-in in harness/frontend/screens/screens_017.drv.cpp).
- src/frontend/widgets/widgets_007.cpp now defines C_vt_003AB520::Release: harness stand-ins `C_vt_003AB520::Release() {}` elsewhere that link widgets_007.cpp as a callee will clash (widgets_007 drv stub removed).
- src/frontend/screens/screens_017.cpp declares extern g_saveSpaceNeeded/g_saveSpaceFree/ShowPrompt6Off locally (no header decl exists).
- C_vt_003ABF1C.cpp: static const tables kStateMode0..3 stand for .rdata 0x392808/0x392814/0x39281C/0x392824 (lengths 3,2,2,1 guessed from neighbours); real .rdata ordering not checked.

Proposed config/symbols.csv rows (only if absent)
0x0007DBD0,FeProfileMenuKey,func,eax=key ecx=screen,likely,src/frontend/screens/screens_017.cpp,p383_fron NONMATCHING state-5 jmp-into-block
0x0007D8B0,FeProfileMenuSetup,func,edi=mode esi=screen,likely,,p383_fron callee of 0x7DBD0 (switch on mode 0..15; clobbers ebp); not decompiled
0x0008D020,C_vt_003ABF1C::Func_8D020,func,this on stack ret 4,confirmed,src/frontend/screens/C_vt_003ABF1C.cpp,p383_fron MATCH
0x000EA640,C_vt_003AB520::Release,func,thiscall slot 1,likely,src/frontend/widgets/widgets_007.cpp,p383_fron NONMATCHING last inline FeFree

Context pack gaps
- 0x7DBD0's callee 0x7D8B0 (esi/edi) had no stand-in recipe or decl: had to infer its shape and write a stand-in.
- 0xEA640 pack did not say the CFeNode::FreeChildren call is the real body inlined one level (only "stand-in exists").
- 0x7DBD0 pack listed 0x304 bytes but the function is 0x29d.
- Pack did not flag that a sibling (0x79590 in C_vt_003AC0F8.cpp) is almost identical to 0x8D020; found only by grepping.
