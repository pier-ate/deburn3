// A camera that follows a path (config/tu_split.csv, 0x159750-0x159C00, vtable 0x3A93BC). Only slot 4
// is decompiled so far. Placeholder names.
#include "camera/C_vt_003A93BC.h"
#include <xmmintrin.h>
#include "core/conv.h"

extern int g_replayCameraBase;          // 0x0047A134
#include "core/maths.h"
struct CFlowPathV; struct CFlowRecordV;    // race_001.cpp's views of the path and the record
void __fastcall FlowProjectCars(int unused, CFlowPathV *path, CFlowRecordV *rec, float *lo, float *hi);   // 0x165140 (race_001.cpp)

// A replay-camera record: key points (x, y, z + a flag word at +0x10, stride 0x20) at +0x994, or a
// plain list of CVec4 points at +0x10 with the count at +0.
struct SReplayCamKey
{
    float x, y, z;
    float w;
    unsigned int flags;
    char pad[0x20 - 0x14];
};
struct SReplayCamData
{
    int   count;
    char  pad04[0xC];
    CVec4 pts[1];
};

// FUNCTION: 0x00159750 (NONMATCHING esc232: LookBasisCall (slot in EBX) 229 -> 215)
// Differs: this lands in EDI (game ESI) and the zero in ESI (game EDI), frame 0xB4 vs the game's 0xF4,
// the game's AddPoint arg in EDX (stand-in gives ECX). Tried: hoisted vs per-arm g_replayCameraBase
// load, CVec4 temp + copy for the key point (matches the game's x/y/z stack shuffle), pointer walk vs
// index, `int i = 0` shared with m_964, AddPoint stand-in shapes. Logic follows the disassembly.
bool C_vt_003A93BC::V02(CCamOut *out)
{
    ((CVec4 *)&m_pad0C[4])->v = _mm_setzero_ps();
    m_path->m_964 = 0;
    m_path->m_960 = 0.0f;
    if (m_fixed) {
        SReplayCamKey *k = (SReplayCamKey *)(g_replayCameraBase + 0x994);
        while ((k->flags & 0x80000000) == 0x80000000) {
            CVec4 t;
            t.x = k->x;
            t.y = k->y;
            t.z = k->z;
            CVec4 p = t;
            AddPoint(m_path, &p);
            k++;
        }
    } else {
        SReplayCamData *base = (SReplayCamData *)g_replayCameraBase;
        for (int i = 0; i < base->count; i++)
            AddPoint(m_path, &base->pts[i]);
    }
    m_path->BuildTangents();
    float limit;
    if (m_fixed) {
        m_speed = 25.0f;
        m_t = 0.0f;
        limit = 1.0f;
    } else {
        FlowProjectCars(0, (CFlowPathV *)m_path, (CFlowRecordV *)m_scan, (float *)&m_pad3C[0], (float *)&m_pad3C[4]);
        float *lo = (float *)&m_pad3C[0];
        float *hi = (float *)&m_pad3C[4];
        *lo -= 40.0f;
        m_speed = g_camScanSpeedMid;
        m_t = *lo / m_path->m_960;
        m_limit = (*hi + 16.0f) / m_path->m_960;
        m_t = MaxF(0.0f, m_t);
        limit = MinF(1.0f, m_limit);
    }
    m_limit = limit;
    m_reached = false;
    CVec4 pos = m_path->PosAt(m_t);
    Target() = m_path->PosAt(m_t + 40.0f / m_path->m_960);
    Target().y -= 4.0f;
    CVec4 dir = Vec4Sub(Target(), pos);
    dir.Normalise();
    CMatrix basis = LookBasisCall(dir, g_camUp);
    basis.row[3] = pos;
    CMatrix m = basis;
    GetQuatOf(out->quat, m);
    out->pos.v = m.row[3].v;
    out->m_10 = 60.0f;
    return true;
}

// The game calls CMatrix::GetQuat out of line.
#pragma inline_depth(0)

// FUNCTION: 0x00159a80
// Advances the camera along its path at a speed eased towards a target chosen by how many flow
// entries lie ahead, then aims the camera at a point a little further along the path.
void C_vt_003A93BC::Update(CCamOut *out, float dt)
{
    CONV_STACK_ASM(out);
    CCamPathObj *pathObj = m_path;
    float pathPos = pathObj->m_960 * m_t;
    if (!m_fixed) {
        float targetSpeed;
        int entryCount = FlowScanEntries(m_scan, pathPos, 40.0f);
        if (entryCount == 0) {
            targetSpeed = g_camScanSpeed0;
        } else {
            if (7 < entryCount) {
                targetSpeed = g_camScanSpeedHigh;
            } else {
                targetSpeed = g_camScanSpeedMid;
            }
        }
        m_speed += (targetSpeed - m_speed) * 0.05f;
    }
    m_t += (m_speed * dt) / m_path->m_960;
    float lookAheadT = 40.0f / m_path->m_960;
    if (m_limit < lookAheadT + m_t) {
        m_reached = true;
    }
    if (1.0f > lookAheadT + m_t) {
        CMatrix camMatrix;
        camMatrix.row[3].v = m_path->PosAt(m_t).v;
        ((CVec4 *)m_targetRaw)->v = m_path->PosAt(m_t + lookAheadT).v;
        ((CVec4 *)m_targetRaw)->y -= 4.0f;
        const CMatrix *lookMatrix = &CamLookAt(&camMatrix, (CVec4 *)m_targetRaw, &g_camUp);
        camMatrix.row[0].v = lookMatrix->row[0].v;
        camMatrix.row[1].v = lookMatrix->row[1].v;
        camMatrix.row[2].v = lookMatrix->row[2].v;
        camMatrix.row[3].v = lookMatrix->row[3].v;
        CVec4 *outQuat = &out->quat;
        GetQuatOf(*outQuat, camMatrix);
        outQuat[1].v = camMatrix.row[3].v;
    }
}
#pragma inline_depth()
