// Stand-ins for the callees of Func_125E20 (0x125E20): CMatrix::Rotation 0x11900, CMatrix::operator* 0x116E0 and
// TransformPoint 0x13CA0 as the real out-of-line bodies, TorqueAt 0x106590 and VelocityAt 0x1066A0
// as the real bodies, and the globals Func_125E20 reads.
#include "common/pin.h"
#include "core/conv.h"
#include "vehicle/playercar.h"
#pragma inline_depth(0)
#include "../../src/core/vec4.cpp"
#include "../../src/app/app_001.cpp"
#pragma inline_depth()
#include "vehicle/carentity.h"

// 0x106590 TorqueAt: this in EAX; return slot, point and force on the stack (ret 0xC); the real body.
extern inline __declspec(noinline) void CCarEntity::TorqueAt(CVec4 &out, const CVec4 &point, const CVec4 &force) const   // f1d: COMDAT as in vehicle_002.cpp
{
    out = Vec4Cross(Vec4Sub(point, GetPosition()), force);
}

float g_frameTime = 0.016f;             // 0x0060EA1C
float g_crashWheelLever = 0.1f;         // 0x003EBF84
float g_crashPartBounce = 0.7f;         // 0x003EBF6C
float g_crashPartDrag = 3.0f;           // 0x003EBF70
float g_crashPartVelDamp = 40.0f;       // 0x003EBF74
float g_crashPartSpinKeep = 0.98f;      // 0x003EBF78
float g_crashPartSwing = 0.05f;         // 0x003EBF7C
float g_crashPartKnockOff = 300.0f;     // 0x003EBF80

// 0x1066A0: this=ECX, return slot=EAX, p on the stack, ret 4; the real body (src/vehicle/C_vt_003B1108.cpp).
// h3d: a stand-in with CONV_STACK(p) made the caller's point escape (as in traffic_001.tow.cpp, 0x120F30).
extern inline __declspec(noinline) CVec4 CPlayerCar::VelocityAt(const CVec4 *p) const
{
    CVec4 pos = m_matrix->row[3];
    CVec4 out;
    CVec4 tmp0;
    tmp0 = Vec4Cross(m_D0, Vec4Sub(*p, pos));
    out.v = _mm_add_ps(tmp0.v, *(const __m128 *)&m_B0);
    return out;
}
