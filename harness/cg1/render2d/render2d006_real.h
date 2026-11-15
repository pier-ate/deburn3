// Shared harness extra (esc675): the REAL src/cg1/render2d/render2d_006.cpp, for the 2D batch draws
// Draw2DRects 0x1C7430, Draw2DFlatRects 0x1C75C0, Draw2DTexturedStrip 0x1C7710, Draw2DColouredVerts, Flush2D
// 0x1C69C0, Set2DMode 0x1C82E0 ..., so their callers see the callees the whole-program link gives them.
// The old per-driver stand-ins stored their pointer arguments into a global (`g_esc2 = (void *)corners;`): the
// callers' CVec2/CVec4 locals escaped, which blocked load hoisting across their stores and changed the XMM
// schedule before the first call (esc672 rule 7; 0x1C5500: 104 in the harness, 21 in ltcgfull and with this header).
// Include it from an extra case file `harness/<dir>/<tu>.r2d6.cpp`, which must carry
//   // HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
// (harness.py reads HARNESS-LINK lines from the case files only), and remove the driver's own definitions of the
// functions above (LNK2005 names them). The functions of render2d_006.cpp nothing references are dropped by the
// link; its RW / D3D callees and private globals stay unresolved (opaque calls, LNK2001 warnings under /FORCE).
#ifndef HARNESS_CG1_RENDER2D006_REAL_H
#define HARNESS_CG1_RENDER2D006_REAL_H

#include "../../../src/cg1/render2d/render2d_006.cpp"

#endif
