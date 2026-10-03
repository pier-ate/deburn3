// A camera rig object (config/tu_split.csv, 0x159C00-0x15B670, vtable 0x3A93D0).
// Not decompiled: 0x159C90, 0x15A790, 0x15A970 and the rest. Placeholder names.
#include "camera/C_vt_003A93D0.h"
#include "core/conv.h"
#include "core/maths.h"

extern void __stdcall NormaliseLook(CMatrix *m);    // 0x40AE0 (render/water.cpp)

// FUNCTION: 0x00159c10
float __stdcall SlopeAngle(float rise, float run)
{
    float deg = AtanDeg(rise / run);
    return ClampF(deg, g_camSlopeMin, g_camSlopeMax);
}

// The game calls TransformPoint and GetQuat out of line.
#pragma inline_depth(0)
// FUNCTION: 0x0015a710  (NONMATCHING: body and call order match; differs in the 0x159C90 stand-in convention (the game passes the direction in ECX and the angle in XMM1, ours EAX/XMM0) and in the scheduling of the matrix copy; tried: operator= vs row copies, 6 stand-in shapes for 0x159C90)
void CCamRig::UpdateLookPoint()
{
    CMatrix look;
    for (int i = 0; i < 4; i++)
        look.row[i].v = m_look.row[i].v;
    NormaliseLook(&look);
    Solve(&m_90, m_b0, &m_mat.row[3], m_b4);
    m_a0.v = TransformPoint(look, m_mat.row[3]).v;
}

// FUNCTION: 0x0015b100  (NONMATCHING: aligned frame reproduced with a dead CVec4 local, but the game keeps out/this+0x40/out+0x20 in EBX/ESI/EDI across the GetQuat call and re-uses them for the pos copy; ours re-derives them from this/out (ESI/EDI swapped); tried: aligned stand-ins for 0x15A790/0x15A970 with this in EDI, CONV_STACK on the arg, inline_depth(0) for GetQuat)
void CCamRig::Export(CCamOut *out)
{
    CONV_STACK(out);
    CVec4 aligned;                      // reproduces the aligned frame
    (void)aligned;
    if (m_mode == 0 || m_mode == 1)
        Refresh();
    Prepare(out->m_40->m_74);
    out->m_10 = m_b8;
    m_mat.GetQuat(out->quat);
    out->pos.v = m_mat.row[3].v;
}
#pragma inline_depth()
