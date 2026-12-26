// Out-of-line copies of core maths header inlines, 0x13B80-0x13EB0 (config/tu_split.csv tu 3).
//
// Not a translation unit: like 0x114E0-0x11FA8 (src/core/vec4.cpp), these are the copies that
// LTCG placed at the head of the first module (link order) with a call site that didn't inline
// them, in header definition order (maths.h, vec4.h, matrix.h). The functions are defined in
// include/core; this file only records the addresses with HEADER_INLINE markers.
// 0x13B20 (a 31-dword fill with -1, called once from the CB3Game constructor at 0x15BDF) heads
// the same run but isn't a maths helper.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/defs.h"
#include "core/maths.h"
#include "core/vec4.h"
#include "core/matrix.h"

// FUNCTION: 0x00013b20
// Sets 30 of the first 31 dwords of a block to -1 (index 2 is left alone); called once, from the
// CB3Game constructor (0x15BDF). Block type unknown: placeholder name.
void FillInvalidIds(int *p)
{
    p[0] = -1;
    p[1] = -1;
    p[3] = -1;
    p[4] = -1;
    p[5] = -1;
    p[6] = -1;
    p[7] = -1;
    p[8] = -1;
    p[9] = -1;
    p[10] = -1;
    p[11] = -1;
    p[12] = -1;
    p[13] = -1;
    p[14] = -1;
    p[15] = -1;
    p[16] = -1;
    p[17] = -1;
    p[18] = -1;
    p[19] = -1;
    p[20] = -1;
    p[21] = -1;
    p[22] = -1;
    p[23] = -1;
    p[24] = -1;
    p[25] = -1;
    p[26] = -1;
    p[27] = -1;
    p[28] = -1;
    p[29] = -1;
    p[30] = -1;
}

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

// FUNCTION: 0x00013d10 ?ToMatrix@CQuat@@
// (k2v 76 -> MATCH: the nine products named first, by-value accessors. Earlier notes: h10c: 100 -> 76, h9c's climbed order now in core/matrix.h: no
// other function of the 20 TUs that use it changes; 1,650 more climbed orders stop at 76. h9c: 1,100 climbed orders of the inline in core/matrix.h reach 86 from 100, not kept (shared header): frame, products and stores match; register allocation differs: the game re-reads s.z/s.y from memory for the w products. Product order tried in 15 variants)
HEADER_INLINE(CMatrix CQuat::ToMatrix() const)

// FUNCTION: 0x00013e50 ?ToMatrix@CQuatPos@@
// Matches since the quaternion product is the member CQuat::ToMatrix (slot pointer set up first).
// A plain (not inline) function of this module: no game call site inlines it (see core/matrix.h).
// h5f: the reference local makes the call memory-opaque to its callers in the whole-program link, as in the game
// (0x42BC0, 0x156D50, 0x156F20, 0x15BEF0); with `pos.v` read through `this` LTCG sees that only the result is written.
CMatrix CQuatPos::ToMatrix() const
{
    CMatrix m;
    const CVec4 &translation = pos;
    m = rot.ToMatrix();
    m.row[3].v = translation.v;
    return m;
}
