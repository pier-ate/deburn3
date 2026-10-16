// Score gates: positions the scoring code checks a racer's movement against (score.cpp
// handlers 0x194490/0x194550/0x1945A0, through the per-racer score object's +0x290/+0x294/+0x2E4).
// Names are placeholders.
#ifndef SCORE_SCOREGATE_H
#define SCORE_SCOREGATE_H

#include "core/vec4.h"

// A sphere with a facing direction: pos.w is the radius.
struct CScoreGate
{
    CVec4 pos;                          // +0x00 centre, w = radius
    CVec4 dir;                          // +0x10 the side the racer must come from
};

// 8-byte entries (arrays indexed `lea eax,[eax+edi*8]` in 0x1945A0).
struct CScoreGateRef
{
    const CScoreGate *gate;             // +0x00
    int               data;             // +0x04
};

// The movement over the last frame (score object +0x2A0; `from` is set to `to` each frame).
struct CMoveSegment
{
    CVec4 from;                         // +0x00
    CVec4 to;                           // +0x10

    // 0x162350 (src/camera/cameratuning.cpp): per-axis 1 / (to - from), FLT_MAX for a near-zero extent.
    // this=ECX, hidden return in EAX. A member (esc102): every game call site sets up the return slot
    // before `this` (a member's slot follows `this`; a free function's comes first and is set up last).
    CVec4 RecipExtent() const;
};

// 0x1B0500 (cg1 maths, math_001): 0 = misses, 1 = crosses, 2 = both ends inside the sphere
// (sphere in EAX, segment in ECX). Declared segment-first: with the sphere first, the harness
// stand-in's allocation gives the sphere ECX.
int SegmentHitsSphere(const CMoveSegment *seg, const CVec4 *sphere);

// 0x19A9E0 (score_008): ref in EAX, seg in ECX, ret AL.
bool CrossedGate(const CScoreGateRef *ref, const CMoveSegment *seg);

#endif
