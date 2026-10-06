Batch p382_fron report

va | size | status | attempts | note
0x000BDA90 | 0x2f2 | MATCH | 2 | C_vt_003AB4E0::Release (virtual slot 1). CFeTexDict::Free out of line for +0x20C, FreeInline (layer+3 for +0x220..0x22C, layer+2 for +0x210/0x218/0x21C), node (+0x214) FreeChildren + inline unlink from node->parent->kids. Match needed `list` declared BEFORE `block` in the node unlink (ecx = parent+0x40 first).
0x00083500 | 0x2d5 | NONMATCHING | 6 | C_vt_003ABED4::Activate. Body complete (this=EBX target). The inlined CMusicPlayer::SetMode(3) (the known SetMode allocation failure, same as Slot1 0x848A0) pushes `this` to the stack ([ebp+8]) and frame is `and esp,-8` (game -16). Without SetMode, this arrives in EBX. Return type changed void->bool (al=1).
0x000B2520 | 0x2f2 | NONMATCHING | 5 | COnlineScreenSelection::Func_B2520. Structure/calls right; frame 0x20 vs 0x18 and EBX/EBP swapped (const 0 vs counter). Permuter candidate. Return type void->bool.
0x00084260 | 0x308 | not-attempted | 0 | C_vt_003ABED4::Slot0: out of tool budget (inlined 4-pad "any pressed" polling loops via CInput::GetPads, sfx cues at tail).

New matching rules
- Inline unlink of a node from its parent's child list: declare `CFeBlockList *list = &node->parent->kids;` before `CFeBlock *block = (CFeBlock*)node - 1;` (orders the loads, 0xBDA90).
- A `for (i = 0; i < 100; i++)` copy loop was unrolled x4+; a do/while keeps it rolled like the game (0xB2520 vehicle list).
- A dead `x >= 0 ? a + x : b` (loop var never negative) is kept by VC7.1 (no range analysis): write it as the game does.

Split corrections: none.

Merge items (header edits, additions only)
- include/frontend/screenmgr.h: C_vt_003ABED4::Activate void -> bool; m_04 pad split to add `int m_938` (pad now [0x938-0x04]).
- include/game/savegame.h: SGameOptions pad32 split, added `bool m_3A` (+0x3A, custom-soundtrack flag; size check intact).
- include/frontend/flow_p15.h: COnlineScreenSelection::Func_B2520 void -> bool.
- Stand-ins updated for the type changes: harness/frontend/flow/C_vt_003AC184.drv.cpp (Activate returns bool), harness/frontend/flow/C_vt_003AC108.drv.cpp (Func_B2520 returns bool). progress.py: C_vt_003AC108 10/10, C_vt_003AC184 1/1 unchanged.
- New harness: harness/frontend/widgets/C_vt_003AB4E0.release.cpp (FreeChildren stand-in); drv edits in C_vt_003AB4E0 (removed Release stub), C_vt_003ABED4 (Activate/FadeTo/layout stand-ins, g_soundtrackModeTextIds), C_vt_003ABE84 (HarnessEntry3, widget stand-ins via ONL_WIDGETS, g_vehicleIds/g_trackVariants).
- Func_837F0 (layout, this=ESI, 2663 bytes) declared as free function `void Func_837F0(C_vt_003ABED4*)` in src/frontend/screens/C_vt_003ABED4.cpp; not decompiled.

Proposed symbols.csv rows
0x00391850,g_soundtrackModeTextIds,data,,medium,p382_fron,2 text ids indexed by soundtrack mode (Activate 0x83500)
0x000837F0,C_vt_003ABED4_Layout,function,custom:this=esi,medium,p382_fron,layout of the soundtrack screen (0x837F0-0x84260) not decompiled

Context pack gaps
- Pack output truncated at the first Read (880 lines, 38k tokens): needs a smaller default or an index.
- Pack did not mention that C_vt_003AC184.drv.cpp / C_vt_003AC108.drv.cpp define stand-ins for Activate / Func_B2520 (found by grep after changing the return types).
- Pack lists CFeTexDict::Free as needing a stand-in but widget_standins.h already defines it for the widgets TU (duplicate -> LNK2005).
- g_sfxAltMixer and the 0x391850 table had no harness definitions in the ABED4 drv; the const table needs an `extern` declaration in the driver to get external linkage.
