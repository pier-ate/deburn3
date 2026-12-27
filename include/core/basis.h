// Rotation matrices from two directions: LookBasis (src/frontend/widgets/carstats.cpp) and MakeBasis
// (src/traffic/C_vt_003B1188.cpp).
//
// Always call them through LookBasisCall and MakeBasisCall below, never directly: one direct call anywhere in the program
// changes how the result is passed for all callers. The wrappers must be really inlined, so not under `#pragma inline_depth(0)`.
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
