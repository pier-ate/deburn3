// Stand-ins for the callees of Func_125E20 (0x125E20): CMatrix::Rotation 0x11900, CMatrix::operator* 0x116E0 and
// TransformPoint 0x13CA0 as the real out-of-line bodies, TorqueAt 0x106590 as the real body, VelocityAt 0x1066A0
// as a stand-in with the original's convention (this=ECX, slot=EAX, p on the stack), and the two globals it reads.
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

static CVec4 g_velAtSrc;
extern inline __declspec(noinline) CVec4 CPlayerCar::VelocityAt(const CVec4 *p) const
{
    CONV_STACK(p);
    CVec4 out;
    out.v = _mm_add_ps(_mm_mul_ps(p->v, g_velAtSrc.v), *(const __m128 *)((const char *)this + 0xB0));
    return out;
}
