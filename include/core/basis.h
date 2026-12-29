// Rotation matrices from two directions: LookBasis (src/frontend/widgets/carstats.cpp) and MakeBasis
// (src/traffic/carbody.cpp).
//
// Always call them through LookBasisCall and MakeBasisCall below, never directly: one direct call anywhere in the program
// changes how the result is passed for all callers. The wrappers must be really inlined, so not under `#pragma inline_depth(0)`.
#ifndef CORE_BASIS_H
#define CORE_BASIS_H

#include "core/matrix.h"

// 0x000BFB50 (dir=EAX, up=ECX, slot=EBX): row 2 = dir (of length 1, and not along `up`), row 0 = normalise(up x dir),
// row 1 = dir x row 0.
CMatrix LookBasis(const CVec4 &dir, const CVec4 &up);
// 0x00121C00 (a=EAX, b=ECX, slot=EBX): row 0 = a (of length 1), row 2 = normalise(a x b), row 1 = row 2 x a: b
// made square to a.
// Both leave row 3, the place, unset.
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
