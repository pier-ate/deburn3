Report p367_fron (4 functions assigned, 4 attempted, 1 MATCH)

va         | size  | status      | attempts | note
0x000AFCD0 | 0x24d | MATCH       | 1 | COnlineScreen3ABE14::State0 (pack said 0x260; disassembly ends 0xAFF1D). Table cases written in block order 1,0,2,3. Driver stand-in for State0 removed; Func_D0120 stand-in added in C_vt_003ABE14.state1.cpp.
0x000EFC60 | 0x264 | NONMATCHING | 4 | C_vt_003AB4C8::Func_EFC60(int item, float x) (new, name placeholder). Structure/branches/calls/conventions match; x lands in XMM3 (game XMM5): game hoists 1.0,5.0,12,21,0.5 into XMM0,6,2,3,4 before the first SetImage and keeps them; frame 0x28 vs 0x20. Tried: all CVec2 before Allocs, both positions first, named 0.5.
0x000CF820 | 0x26b | NONMATCHING | 6 | FeDrawArrowCell (new, draw callback, 5 stack args, 3rd unused; draws a cell then a 3-point arrow strip via Draw2DStrip). Branches/calls match; frame 0x94 vs 0x74 (game shares temporaries slots), product operand order, FeDrawScaledText callee has text in EDX (its own NONMATCHING). Tried: tint in block, pts init list, unnamed scaled/base, tint inline.
0x000EF170 | 0x2d4 | NONMATCHING | 2 | C_vt_003AB4C8::Func_EF170. Two inlined CFeNode::AddChild copies differ at the null-block branch (game: jne alloc; xor eax,eax; jmp stores); everything after is shifted. Game returns bool (mov al,1) but header declares void with 10 ignoring callers + 6 stand-ins; not changed.
TU progress (progress.py): C_vt_003ABE14 7/11 -> 8/12; C_vt_003AB5A8 12/22 -> 12/23; C_vt_003AB4C8 7/7 -> 7/9. No regressions.

New rules / observations
- Table switch (State0): cases are laid out in the order the blocks appear in the binary (1,0,2,3), not numeric order; case 0 stores m_state before the call, the back arm after.
- 0xEF170 inline allocator: g_feTextureId is really a CFeNode* (root); [root+0x40]=pool, [+0x44]=first child, parent at node+0x48. It is the inlined CFeNode::AddChild (0x1C1530). Header says `int g_feTextureId` (fecommon.h:43).
- 0xEFC60: both arrow sprites use g_feIconUVs[19]/[20] (0x5577E0/0x5577F0 +8), texture is a global at 0x4646C8 (NOT g_carSlots.m_image: that is +0x700).
- 0xCF820 arrow: triangle (x-+4,y),(x+-4,y-8),(x+-4,y+8) by flag +0x3A, colour = Vec4Min(cell+0x20 * xf+0x30, 1).

Split corrections
- none. 0xAFCD0 ends at 0xAFF1D (jump table at 0xAFF20), the pack's 0x260 includes the table.

Merge items (include/)
- include/frontend/C_vt_003AB4C8.h: added `void Func_EFC60(int item, float x);` (before Items()).
- include/frontend/C_vt_003AB5A8.h: added struct CFeArrowCell and `void FeDrawArrowCell(const CVec2 *pos, const CVec2 *size, int unused, const struct CFeIconXform *xf, const CFeArrowCell *cell);` (before class C_vt_003AB5A8).
- Func_EF170 should become `bool` (game does mov al,1) when its 6 harness stand-ins are updated (harness/frontend/online/C_vt_003ABE84.drv.cpp, screens/C_vt_003ABF1C.drv.cpp, C_vt_003AC0F8.drv.cpp, p23_standins.h, screens_013.drv.cpp, screens_024.drv.cpp).
- fecommon.h g_feTextureId should be a CFeNode* (or at least documented).
- Driver edits: harness/frontend/widgets/C_vt_003AB4C8.drv.cpp now includes widget_standins.h (FE_WIDGETMGR/FE_FEFREE/FE_ALLOC) and defines g_feTextureId, g_feHeapLayers, g_feTextHeap, g_fe_5720F0, g_fe_572044, g_feColourSelected, g_feIconUVs, g_feTexture4646C8, Func_D4700, Draw2DSprite+SetImage stand-ins. harness/frontend/widgets/C_vt_003AB5A8.drv.cpp: DrawFeIconAnchored and Draw2DStrip stand-ins, g_fe_4A33A0, PIN_FUNC(FeDrawArrowCell).

Proposed symbols.csv rows
0x000EFC60,C_vt_003AB4C8::Func_EFC60,function,thiscall-ltcg,medium,p367_fron,selector arrows of an item (this=EAX; item stack; x=XMM5; ret 4)
0x000CF820,FeDrawArrowCell,function,cdecl,medium,p367_fron,draw callback: cell then 3-point arrow via Draw2DStrip; no direct callers
0x004646C8,g_feTexture4646C8,data,,medium,p367_fron,CTexture* used by the arrow sprites of C_vt_003AB4C8
0x004A33A0,g_fe_4A33A0,data,,medium,p367_fron,CVec4 marker colour compared by FeDrawArrowCell (text cell)
0x005720F0,g_fe_5720F0,data,,low,p367_fron,float scale passed to SetItem by Func_EF170
0x00572044,g_fe_572044,data,,low,p367_fron,dword (float bits) label anchor x passed to Func_EF450 by Func_EF170

Context pack gaps
- Pack said 0x4646C8 = g_carSlots+0x6B0 (wrong; g_carSlots.m_image is +0x700, so it is a separate global).
- Pack listed g_feTextureId as int; it is used as a CFeNode* (inlined AddChild).
- Pack did not list the existing helpers FeAddChildInline/FeResetRect/FeSetPos/FeSetSize (static copies in C_vt_003AB490.cpp/498/4A0) or widget_standins.h macros (FE_WIDGETMGR/FE_FEFREE/FE_ALLOC) for the 4C8 driver; found by grep.
- tryfn prints a function's diff BEFORE its "0x... name: differs" line; easy to mis-attribute.
