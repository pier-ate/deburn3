// Harness stand-in for CVec4::NormaliseLength (0x2C0D0), shared by the side files of its callers'
// TUs (esc175). this=EAX, length in XMM0.
//
// 0x2C0D0 behaves as the out-of-line COMDAT copy of a header inline: none of its 54 call sites keeps
// any XMM register live across the call (build/agent_esc175/livexmm.py; a plain LTCG callee such as
// 0x194380 has callers keeping XMM4/XMM5 across), although the body only writes XMM0-3, ECX and EDX.
// So, as with Lerp 0x340E0 (esc172) and the esc174 stand-ins, the copy here is a COMDAT
// (`inline __declspec(noinline)`) with the original's body (src/gamemodes/normaliselength.cpp), which
// gives the callers the full clobber set and LTCG's register convention. HarnessEmitNormaliseLength
// has external linkage so the front end emits the COMDAT in this module.
#ifndef HARNESS_NORMALISELENGTH_H
#define HARNESS_NORMALISELENGTH_H

#include "core/vec4.h"

// esc229: the COMDAT body now lives in include/core/vec4.h itself (src and harness alike).

float HarnessEmitNormaliseLength(CVec4 &v) { return v.NormaliseLength(); }

#endif
