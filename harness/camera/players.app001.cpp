// CQuatPos::ToMatrix (0x13E50) of app_001 (core/matrix.h), body copied from src/app/app_001.cpp.
// esc515: in the game it calls the COMDAT copy of CQuat::ToMatrix (0x13D10), which LTCG treats as opaque, so its
// callers reload memory after the call (Retarget 0x15BEF0 re-reads m_68 after storing it). The real body here let
// LTCG see that it writes only the return slot, and Retarget forwarded the stored slot across the call. The quat
// product as a noinline helper with an asm marker restores the opaque call.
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
