// Car entity rigid-body accumulators (provisional; config/tu_split.csv tu 369, 0x1064B0-0x106600).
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
#include "core/consts/oldnames.h"
#include "core/defs.h"
#include "vehicle/carentity.h"

// The file's own constants, in the game's order (row 364 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krSteerLeft        = -1.0f;
const float krSteerRight       = 1.0f;
const float krSnapshotTime     = 2.5f;
const float krSnapshotDistance = 15.0f;
const float krSnapshotBlend    = 0.7f;
const float krSnapshotLead     = -0.5f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants364(float r) { return r * krSteerLeft + r * krSteerRight + r * krSnapshotTime + r * krSnapshotDistance + r * krSnapshotBlend + r * krSnapshotLead; }

// FUNCTION: 0x001064b0 ?ApplyImpulse@CCarEntity@@
HEADER_INLINE(void CCarEntity::ApplyImpulse(const CVec4 &impulse, const CVec4 &point))

// FUNCTION: 0x00106500
// this in EAX, force in ECX, point on the stack (ret 4).
// esc519: `extern inline` (esc514/esc516): callers spill XMM values across it (spillscan 4 of 10, 0 kept).
extern inline void CCarEntity::ApplyForce(const CVec4 &force, const CVec4 &point)
{
    m_force = Vec4Add(m_force, force);
    CVec4 t = Vec4Cross(Vec4Sub(point, GetPosition()), force);
    m_torque = Vec4Add(m_torque, t);
}

// FUNCTION: 0x00106590
// this in EAX; return slot, point and force on the stack (ret 0xC).
// esc519: `extern inline` like ApplyForce (0x125E20 spills XMM values across it).
// noinline: ApplyImpulse 0x1064B0 calls it out of line (plain `extern inline` expanded it there).
extern inline __declspec(noinline) void CCarEntity::TorqueAt(CVec4 &out, const CVec4 &point, const CVec4 &force) const
{
    out = Vec4Cross(Vec4Sub(point, GetPosition()), force);
}
