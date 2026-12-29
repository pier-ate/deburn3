// Small maths functions of the headers in include/core that the game also has as functions of their own (0x13B80-0x13EB0).
// A HEADER_INLINE line only names the address; the code is in the header. src/core/vec4.cpp has more of them. ResetCpuMonitors has
// nothing to do with maths; it only lies in front of them in the game (0x13B20).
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
// Sets 30 of the first 31 numbers of g_cpuMonitors (0x420BE0) to -1, "none"; index 2 is left alone. They are probably the ids of
// a developers' performance display: of them all only [14] is read again (g_raceUpdateMessageMonitorId, net/networkplayer.cpp).
// Called once, by CB3Game::Init (0x15BDF), which then sets the first eleven to 0.
void ResetCpuMonitors(int *p)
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
HEADER_INLINE(CMatrix CQuat::ToMatrix() const)

// FUNCTION: 0x00013e50 ?ToMatrix@CQuatPos@@
// The matrix of a rotation and a position. Must not be inline.
// ONLY-MATCHING: the reference local must stay; the callers 0x42BC0, 0x156D50, 0x156F20 and 0x15BEF0 depend on it.
CMatrix CQuatPos::ToMatrix() const
{
    CMatrix m;
    const CVec4 &translation = pos;
    m = rot.ToMatrix();
    m.row[3].v = translation.v;
    return m;
}
