// Shared harness extra (esc677): the REAL src/cg1/render2d/render2d_005.cpp, for CFeSpriteDef::SetupTextBox
// 0x1C2790 (this=ESI, height=XMM6, ret 0x1C; writes XMM0-5 only), FeWrapLine 0x1C1060 and the other sprite
// set-ups of that TU, so their callers see the callees the whole-program link gives them (esc675 rule 1).
// The per-driver SetupTextBox stand-ins end in an opaque call, which clobbers every XMM register: a caller
// that keeps a float zero in XMM7 across the call (C_vt_003AB498::Setup 0xD0150, game `xorps xmm7,xmm7` once)
// had to rebuild it (ours XMM1, frame 8 bigger).
// Include it from an extra case file `harness/<dir>/<tu>.r2d5.cpp` carrying
//   // HARNESS-LINK: /FORCE:UNRESOLVED
// and remove the driver's own definitions of the functions this TU defines (LNK2005 names them).
#ifndef HARNESS_CG1_RENDER2D005_REAL_H
#define HARNESS_CG1_RENDER2D005_REAL_H

#include "../../../src/cg1/render2d/render2d_005.cpp"

#endif
