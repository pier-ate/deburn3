// Out-of-line copies of core maths header inlines, 0x13B80-0x13EB0 (config/tu_split.csv tu 3).
//
// Not a translation unit: like 0x114E0-0x11FA8 (src/core/vec4.cpp), these are the copies that
// LTCG placed at the head of the first module (link order) with a call site that didn't inline
// them, in header definition order (maths.h, vec4.h, matrix.h). The functions are defined in
// include/core; this file only records the addresses with HEADER_INLINE markers.
// 0x13B20 (a 31-dword fill with -1, called once from the CRaceObj constructor at 0x15BDF) heads
// the same run but isn't a maths helper; it is not decompiled yet.
#include "core/defs.h"
#include "core/maths.h"
#include "core/vec4.h"
#include "core/matrix.h"

// FUNCTION: 0x00013b80 ?Clamp@@YAHHHH@Z
HEADER_INLINE(int Clamp(int x, int lo, int hi))

// FUNCTION: 0x00013bd0 ??YCVec4@@
HEADER_INLINE(CVec4 CVec4::operator+=(const CVec4 &o))

// FUNCTION: 0x00013c10 ?Length@CVec4@@
HEADER_INLINE(float CVec4::Length() const)

// FUNCTION: 0x00013c60 ?Dot@CVec4@@
HEADER_INLINE(float CVec4::Dot(const CVec4 &o) const)

// FUNCTION: 0x00013ca0 ?TransformPoint@@
HEADER_INLINE(CVec4 TransformPoint(const CMatrix &m, const CVec4 &p))

// FUNCTION: 0x00013d10 ?ToMatrix@CQuat@@  (NONMATCHING: frame, products and stores match; register allocation differs: the game re-reads s.z/s.y from memory for the w products. Product order tried in 15 variants)
HEADER_INLINE(CMatrix CQuat::ToMatrix() const)

// FUNCTION: 0x00013e50 ?ToMatrix@CQuatPos@@
// Matches since the quaternion product is the member CQuat::ToMatrix (slot pointer set up first).
// A plain (not inline) function of this module: no game call site inlines it (see core/matrix.h).
CMatrix CQuatPos::ToMatrix() const
{
    CMatrix m;
    m = rot.ToMatrix();
    m.row[3].v = pos.v;
    return m;
}
