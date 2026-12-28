// CCarEntity: adds a force or an impulse at a point of the car to its sums for the frame (0x1064B0-0x106600).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/defs.h"
#include "vehicle/carentity.h"

// The file's own constants, in the original's order.
const float krSteerLeft        = -1.0f;
const float krSteerRight       = 1.0f;
const float krSnapshotTime     = 2.5f;
const float krSnapshotDistance = 15.0f;
const float krSnapshotBlend    = 0.7f;
const float krSnapshotLead     = -0.5f;

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants364(float r) { return r * krSteerLeft + r * krSteerRight + r * krSnapshotTime + r * krSnapshotDistance + r * krSnapshotBlend + r * krSnapshotLead; }

// FUNCTION: 0x001064b0 ?ApplyForce@CCarEntity@@
HEADER_INLINE(void CCarEntity::ApplyForce(const CVec4 &force, const CVec4 &point))

// FUNCTION: 0x00106500
// Must be `extern inline`, or its callers change.
extern inline void CCarEntity::ApplyImpulse(const CVec4 &impulse, const CVec4 &point)
{
    m_impulse = Vec4Add(m_impulse, impulse);
    CVec4 t = Vec4Cross(Vec4Sub(point, GetPosition()), impulse);
    m_angImpulse = Vec4Add(m_angImpulse, t);
}

// FUNCTION: 0x00106590
// Must be `extern inline` like ApplyImpulse (for 0x125E20), and noinline because ApplyForce (0x1064B0) must call it.
extern inline __declspec(noinline) void CCarEntity::TorqueAt(CVec4 &out, const CVec4 &point, const CVec4 &force) const
{
    out = Vec4Cross(Vec4Sub(point, GetPosition()), force);
}
