// CQuatPos::ToMatrix (0x13E50 of app/mathcopies, core/matrix.h) for harnesses whose targets call it: use this instead of
// #include "../../src/app/mathcopies.cpp" (that file holds only this plain function, HEADER_INLINE markers and
// ResetCpuMonitors, which only the CB3Game constructor calls).
// esc515/esc517: in the game 0x13E50 calls the COMDAT copy 0x13D10 (CQuat::ToMatrix), and its callers re-read memory
// after the call (Retarget 0x15BEF0 re-reads m_68 it stored before the call). Linking src/app/mathcopies.cpp let LTCG see
// that ToMatrix writes only its return slot, so callers forwarded stores across it. The quat product through a
// noinline helper with an asm marker keeps the call memory-opaque. Include once per harness link.
#ifndef HARNESS_COMMON_QUATPOS_OPAQUE_H
#define HARNESS_COMMON_QUATPOS_OPAQUE_H
#include "core/defs.h"
#include "core/maths.h"
#include "core/vec4.h"
#include "core/matrix.h"
#include "common/pin.h"

static __declspec(noinline) CMatrix QuatMatrixOpaque(const CQuat *q)
{
    ASM_OPAQUE();
    return q->ToMatrix();
}

CMatrix CQuatPos::ToMatrix() const
{
    CMatrix m;
    m = QuatMatrixOpaque(&rot);
    m.row[3].v = pos.v;
    return m;
}
#endif
