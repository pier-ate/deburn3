// Score gates (config/tu_split.csv tu 500, 0x19A9E0-0x19AAC0). See include/score/scoregate.h.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/oldnames.h"
#include "score/scoregate.h"

// FUNCTION: 0x0019a9e0
// True when this frame's movement reached the gate's sphere while heading against its direction.
// A racer that hasn't moved only needs to be inside the sphere.
bool CrossedGate(const CScoreGateRef *ref, const CMoveSegment *seg)
{
    CVec4 to;
    to.v = seg->to.v;
    const CScoreGate *gate = ref->gate;
    CVec4 d;
    if (LengthSq(Vec4Sub(to, seg->from)) < kVec4ZeroLenSq) {
        d = Vec4Sub(gate->pos, to);
        if (LengthSq(d) > gate->pos.w * gate->pos.w)
            return false;
    } else {
        if (!SegmentHitsSphere(seg, &gate->pos))
            return false;
        d = Vec4Sub(gate->pos, to);
    }
    if (d.Dot(gate->dir) < 0.0f)
        return true;
    return false;
}
