p456_mix report

va | size | status | attempts | note
0x000DA910 | 0x344 | NONMATCHING | 3 | Func_DA910 real source in src/frontend/widgets/C_vt_003AB4D0.cpp (harness stand-in removed). Frame, convention, switches, jump table and stores have the game's shape; differs only in XMM allocation (game: 0=XMM5, 1.0=XMM3, t=XMM2 hoisted at entry, 0.5/-0.5=XMM1/XMM4, col=XMM6; ours 0=XMM6, t=XMM5, 1.0=XMM4, alpha test reads t from memory). Permuter candidate.
0x001C0BD0 | 0x37E | NONMATCHING | 6 | UiItemDrawLeaf real source in src/cg1/render2d/render2d_004.cpp (stand-in removed). and-esp,-16 frame (CONV_ALIGN16_OBJ), convention (item=EAX, view=ECX, tex=EDI, state/sub/thickness on the stack), branches and draw calls agree; differs in scheduling of the scale product (game loads V*S products first and keeps sc in memory) and BuildUiStrip's thickness is XMM4 (callee NONMATCHING; game XMM3). DrawUiItem 0x1C07F0 still MATCH.
0x00093500 | 0x16 (task says 0x38C) | not-attempted | 0 | false start inside 0x932B0 (0x932B0-0x93845); disassembly is mid-instruction (the tail of a call to EnterBrowse 0x95430). No separate function; no code written.

Harness results: C_vt_003AB4D0 TU 11/33 (was 11/32, no regression); render2d_004 TU 2/8 (unchanged, DrawUiItem and UiListExtent MATCH).

New matching rules
- A float parameter of a custom-convention callee that the game reads from the stack (UiItemDrawLeaf's thickness, loaded into XMM3 for BuildUiStrip) needs CONV_STACK(d); without it LTCG passed it in XMM4 and the recursive caller DrawUiItem (0x1C07F0) lost its MATCH (it loaded the float before the pushes).
- `and esp,-16` with only CVec2 locals: CONV_ALIGN16_OBJ() in the body gave the game's frame (0xB8) for UiItemDrawLeaf.
- For two-operand products the written operand order is not what decides the first load (extentX*scaleX vs scaleX*extentX gave the same code); don't spend retries on it.

Split corrections
- 0x93500 is not a function start (inside 0x932B0..0x93845); drop it from the batch lists.

Files changed
- include/cg1/uilist.h: SUiItemList::m_08 int -> float (thickness); SUiState gained m_originX/Y, m_extentX/Y (replaced m_pad[0x10], m_10 still at +0x10); SUiView gained m_scaleX/Y, m_08 is now CTexture*, added m_speed (+0x10); DrawUiItem(..., CTexture *a, void *sub, float c, float d); UiItemDrawLeaf(item, view, CTexture *a, state, sub, float d).
- include/cg1/twod.h: added Draw2DStrip declaration (identical to the local ones in C_vt_003AB490.cpp / C_vt_003AB5A8.cpp).
- src/cg1/render2d/render2d_004.cpp: includes cg1/twod.h; DrawUiItem signature; UiItemDrawLeaf.
- harness/cg1/render2d/render2d_004.drv.cpp: includes cg1/twod.h; removed UiItemDrawLeaf stand-in; added g_2dTexture, g_2dBatchCount, g_2dBoundTexture, Flush2D, D3DDevice_SetPalette, Set2DStateA, Draw2DTexturedStrip, Draw2DStrip stand-ins; HarnessEntry call updated.
- src/frontend/widgets/C_vt_003AB4D0.cpp: Func_DA910 (+ extern g_fe408128/g_fe40812C).
- harness/frontend/widgets/C_vt_003AB4D0.drv.cpp: removed Func_DA910 stand-in; defined g_fe408128/g_fe40812C.

Merge items
- uilist.h edits above (only SUiItemList/SUiState/SUiView field and prototype changes; the only users are render2d_004 and C_vt_003AB4D0).

Proposed symbols.csv rows
0x00408128,g_fe408128,data,none,medium,p456_mix,40.0f numerator of the picker entry sprite width (divided by widget+0x10)
0x0040812C,g_fe40812C,data,none,medium,p456_mix,40.0f numerator of the picker entry sprite height (divided by widget+0x14)

Context pack gaps
- Pack listed 0x93500 with size 0x38C although the extent line said it is inside 0x932B0.
- Pack gave UiItemDrawLeaf's parameter types from the old placeholder declaration (d int, a int); the real ones are float thickness and a texture pointer.
- tryfn prints every function's diff of the TU; the target's diff precedes its own header line (build/agent_p456_mix/extract.sh pulls one out).
