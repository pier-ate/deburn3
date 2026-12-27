# Matching notes: src/frontend/widgets/resultheading.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`CVec2 *sz = &n->size;`
esc613: esc612's size pointer keeps the pos zeros first

## 0x000C4170 C_vt_003AB4B0::Func_C4170

FUNCTION: 0x000c4170 ?Func_C4170@C_vt_003AB4B0@@QAE_NXZ
esc613 MATCH (24 -> 0): the size pair through `CVec2 *sz = &n->size` in both FeAddChildInline and FeResetRect
(esc612's lever). History: (NONMATCHING only the inlined AddChild's and FeResetRect's 8 node stores come out size/colour first then pos [game: pos first, ascending]; reading g_feRootNode before m_time = 0 fixed the load order; tried: store order in the helpers [no effect at all], m_time after the reset [worse], FeSetPos helper with a named CVec2 [neutral], CVec2 assignment for pos; suspect: scheduler tie on the zero xmm1 shared with m_time, the sibling 0xD3AF0 gets pos first with a fresh xorps; best score 24)
Set-up (this=ESI): the root node, then the two captions of the pending front-end request laid
out with SetPromptText on their own sprites.

## 0x000C4450 C_vt_003AB4B0::Animate

FUNCTION: 0x000c4450 ?Animate@C_vt_003AB4B0@@QAEXH@Z (esc38: the XMM homes followed from two lerps: `k * 0.2f + scale` / `* -0.2f + 1.2f` gave VC the `1.2 - x*0.2` fold and an extra live register; LerpF (core/maths.h) with colour.w stored after it and g_fe_5704D4 read directly)
Per-frame animation (`dt` is a float passed as its bits): the root fades in and pops (scale 1.2 ->
1), then the second sprite fades in; jumps to the end while the row widget is skipping.

## 0x000C45D0 C_vt_003AB4B0::Release

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`CVec4F g_fe_4A32C0(0.0f, 0.0f, 0.0f, 0.0f);`
0x004A32C0 (q33x: a constructor with zeros: LTCG's block 0x4A1F70)
