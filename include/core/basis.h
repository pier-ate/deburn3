// Orthonormal-basis helpers that return a CMatrix through a hidden slot passed in EBX.
//
// LookBasis (0x000BFB50, src/frontend/widgets/carstats.cpp) and MakeBasis (0x00121C00,
// src/traffic/C_vt_003B1188.cpp) take their two vectors in EAX/ECX and the hidden return slot directly
// in EBX. LTCG only keeps the slot in EBX when no pre-inlining direct caller holds an aligned object, and the
// CMatrix result temporary of `m = LookBasis(..)` / `CMatrix m = LookBasis(..)` is one (esc232; same mechanism
// as the esc43/esc44 EBX re-homing). So every caller goes through the forwarding __forceinline wrappers below:
// `return f(..)` passes the caller's slot straight through and holds no object of its own. A direct call
// anywhere in the program (final link) or the harness pushes the slot for all callers. The wrappers must be
// really inlined: not at a call site under `#pragma inline_depth(0)`.
#ifndef CORE_BASIS_H
#define CORE_BASIS_H

#include "core/matrix.h"

// 0x000BFB50 (dir=EAX, up=ECX, slot=EBX): row 2 = dir, row 0 = normalise(up x dir), row 1 = dir x row 0.
CMatrix LookBasis(const CVec4 &dir, const CVec4 &up);
// 0x00121C00 (a=EAX, b=ECX, slot=EBX): right/up/forward basis from two vectors.
CMatrix MakeBasis(const CVec4 &a, const CVec4 &b);

static __forceinline CMatrix LookBasisCall(const CVec4 &dir, const CVec4 &up)
{
    return LookBasis(dir, up);
}

static __forceinline CMatrix MakeBasisCall(const CVec4 &a, const CVec4 &b)
{
    return MakeBasis(a, b);
}

#endif
