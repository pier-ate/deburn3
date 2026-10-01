// Car entity rigid-body accumulators (provisional; config/tu_split.csv tu 369, 0x1064B0-0x106600).
#include "core/defs.h"
#include "vehicle/carentity.h"

// FUNCTION: 0x001064b0 ?ApplyImpulse@CCarEntity@@
HEADER_INLINE(void CCarEntity::ApplyImpulse(const CVec4 &impulse, const CVec4 &point))

// FUNCTION: 0x00106500
// this in EAX, force in ECX, point on the stack (ret 4).
void CCarEntity::ApplyForce(const CVec4 &force, const CVec4 &point)
{
    m_force = Vec4Add(m_force, force);
    CVec4 t = Vec4Cross(Vec4Sub(point, GetPosition()), force);
    m_torque = Vec4Add(m_torque, t);
}

// FUNCTION: 0x00106590
// this in EAX; return slot, point and force on the stack (ret 0xC).
void CCarEntity::TorqueAt(CVec4 &out, const CVec4 &point, const CVec4 &force) const
{
    out = Vec4Cross(Vec4Sub(point, GetPosition()), force);
}
