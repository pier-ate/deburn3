// Score gates: the places on the track that a racer has to pass, in order, for a lap to count: the start line, the gates between
// and the one that ends the lap (CheckNextGate, CheckLapGate in score/score.cpp).
#ifndef SCORE_SCOREGATE_H
#define SCORE_SCOREGATE_H

#include "core/vec4.h"

// A sphere with a facing direction: pos.w is the radius.
struct CScoreGate
{
    CVec4 pos;                          // +0x00 centre, w = radius
    CVec4 dir;                          // +0x10 the way a racer goes through: it must end up on the side this points to
};

// How a racer's progress (CRaceProgress::startGate, lapGate, gates) names a gate. It is the start of the gate's marker in
// g_eventMarkers (world/eventmarkers.h): `gates` points at the CSplitMarkers, 8 bytes each, the other two at a CLineMarker.
struct CScoreGateRef
{
    const CScoreGate *gate;             // +0x00
    int               data;             // +0x04 the marker's texture; not used for the gates
};

// A straight line between two points. A racer's is its movement over the last frame (CRaceProgress::Movement(), score object +0x2A0);
// the camera and collision code use the same type for their rays.
struct CMoveSegment
{
    CVec4 from;                         // +0x00
    CVec4 to;                           // +0x10

    // 0x162350 (src/camera/cameratuning.cpp): per-axis 1 / (to - from), FLT_MAX for a near-zero extent.
    // Must be a member (its callers show it).
    CVec4 RecipExtent() const;
};

// 0x1B0500 (cg1 maths, math/intersection): returns SPHERETEST_ (cg1/spheretree.h), INSIDE with both ends inside the sphere.
int SegmentHitsSphere(const CMoveSegment *seg, const CVec4 *sphere);

// 0x19A9E0 (score/scoregate): ref in EAX, seg in ECX, ret AL. The movement touched the gate and ended on its far side.
bool CrossedGate(const CScoreGateRef *ref, const CMoveSegment *seg);

#endif
