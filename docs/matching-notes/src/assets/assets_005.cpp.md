# Matching notes: src/assets/assets_005.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00156F20 DrawMeshNormals

FUNCTION: 0x00156f20 (h3s MATCH 29 -> 0: CText3D::Draw's CONV_STACK(view) made `view` escape (29 -> 12 without it),
and the zero is written per triangle, inside the loop (12 -> 0). History: f9c 29 (unchanged): in the game `line` shares the upper half of the ToMatrix
return slot (-0xD0..-0x90, line at -0xB0) and view sits below at -0x110; ours has the shared slot lowest and
view above it, so by w6a the shared slot outranks view only in ours. No change (29): line stores through a
CVec4 pointer / `.v`, line at function scope, &view through a pointer local, the text's `this` as &line, a
named camPos copy or pointer of view.row[3], the copy chained into the Vec4Sub argument; worse: a `const
CMatrix &` to the result with `view = vt` (80) or row-by-row copies (80), d read from the reference (80-99),
CLine3D aggregate init (141). esc674 64 -> 29: the harness links the real CLine3D::Draw / CText3D::Draw (assets_005.line3d.cpp); left: the ToMatrix return slot at -0x110 (game -0xD0, view at -0x110: the two are swapped) and row 3 of the result loaded first; against the real callees, all 29: view / line / d declaration orders, a block around the call; worse: copy-init 70, a named `CMatrix m` 80, forceinline helpers 63-135; history: esc517 77 -> 64: the harness's ToMatrix is harness/common/quatpos_opaque.h (memory-opaque, as the game's 0x13E50); esc353: harness CLine3D::Draw stand-in fixed to this=EDI (was ESI; 78 -> 77); tried: a forceinline ViewMatrixOf(out, cam) helper (99), `const CMatrix &vt = ToMatrix(); CMatrix view = vt` (95: slots right, but a rep movsd copy), the same with `view = vt` (78: reads through the slot, not [eax]). esc120: the inlined asm transform block and the frame now match; left: the camera pointer is loaded from our g_cameraHolder (harness 0x10003010) not the game's g_graphicsManager.m_currentView 0x4D6520 (+0x68 camera), so the load's register and its place differ, and the ToMatrix return slot sits at -0x110 vs the game's -0xD0; tried: view declared first; g_cameraHolder->camera hoisted to the top (cam_first, 88 -> 78); g_graphicsManager.m_currentView via a cast (needs the global defined in the driver, not done); suspect: harness global identity plus the slot layout of the hidden return slot; best score 78; f38r, all 29: the line ends through a `SetLineEnds(CLine3D &, const CVec4 &, const CVec4 &)` setter (also with the text's this as &line), through a `CVec4 *` to line.a, camPos / meshPos references; worse: `zero` at function scope 55, a two-pass loop copy 141. The only non-slot rows at the top are the result's row 3 load (`movaps xmm1,[eax+0x30]`: game right after the row 0 load, ours after the row 2 store) and the `model` load behind it)
Draws each triangle's normal from its centre (with the triangle number when `labels` is set),
when the camera is within 50 units.
