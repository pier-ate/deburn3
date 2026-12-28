// Score gates: the points of the track that a racer has to cross. See include/score/scoregate.h.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "score/scoregate.h"

// FUNCTION: 0x0019a9e0
// True when this frame's movement touched the gate's sphere (or, for a racer that hasn't moved, is inside it) and ended on
// the far side of the gate, the one its direction points to.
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
