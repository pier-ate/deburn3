// A camera behaviour that follows a placement (config/tu_split.csv, 0x15DA10-0x15DC60, vtable
// 0x3A9384). Placeholder names.
#include "camera/C_vt_003A9384.h"
#include "audio/sound3d.h"
#include <xmmintrin.h>
#include "core/conv.h"


// The pose matrix the placement selects: the placement's own, offset by the car's translation (kind 1),
// or composed with the car's pose (kind 2). CMatrix::operator* and GetQuat are called out of line
// (the program ran out of inlining budget; harness: HARNESS-LINK /d2:-inlT).

// FUNCTION: 0x0015da10  (NONMATCHING: frame 0x148, calls and case order match; game evaluates GetMatrix() before loading car->m_204 for operator* (mov eax,[esi+8]; mov edi,[edi+0x204]; push after the call), ours pushes m_204 first; kind-1 add is addps xmm0,xmm1 into the shared tail store (ours xmm1); tried: fov split into two statements (48->46), pm local copy before operator* (46->43), depth(0), raw intrinsics, prod local, kind-first (helped), +=, raw _mm_add_ps, swapped Vec4Add)
bool C_vt_003A9384::Fill(CCamOut *out)
{
    unsigned kind = m_place->m_flags & 0xF;
    CCamCar *car = (CCamCar *)g_slotCars[m_place->m_player].car;
    CMatrix m;
    switch (kind) {
    case 2: {
        CMatrix pm = m_place->GetMatrix();
        CMatrix prod = pm * *car->m_204;
        m = prod;
        break;
    }
    case 1:
        m = m_place->GetMatrix();
        m.row[3] = Vec4Add(car->m_204->row[3], m.row[3]);
        break;
    case 0:
        m = m_place->GetMatrix();
        break;
    }
    float fov = (float)m_place->m_fovByte * 120.0f;
    fov *= (1.0f / 255.0f);
    out->m_10 = fov;
    GetQuatOf(out->quat, m);
    out->pos = m.row[3];
    return true;
}

static inline CMatrix MulMatrix(const CMatrix &a, const CMatrix &b)
{
    return a * b;
}

// FUNCTION: 0x0015db50  (NONMATCHING: only kind-1 addps xmm1,xmm0 vs game addps xmm0,xmm1, so the row-3 store is not tail-merged with kind 2; tried: MulMatrix helper taking both by const& (31->10, kept), fov in two statements (kept), Vec4Add(m,car) / += / raw _mm_add_ps (30), AddOffset matrix helper (110); suspect: kind 1 also goes through an inline helper with ref params; best score 10)
void C_vt_003A9384::FillPose(CCamOut *out, int unused)
{
    unsigned kind = m_place->m_flags & 0xF;
    CCamCar *car = (CCamCar *)g_slotCars[m_place->m_player].car;
    CMatrix m;
    switch (kind) {
    case 2: {
        CMatrix *cm = car->m_204;
        m = MulMatrix(m_place->GetMatrix(), *cm);
        break;
    }
    case 1:
        m = m_place->GetMatrix();
        m.row[3] = Vec4Add(car->m_204->row[3], m.row[3]);
        break;
    case 0:
        return;
    }
    float fov = (float)m_place->m_fovByte * 120.0f;
    fov *= (1.0f / 255.0f);
    out->m_10 = fov;
    CVec4 *q = &out->quat;
    GetQuatOf(*q, m);
    q[1] = m.row[3];
}
