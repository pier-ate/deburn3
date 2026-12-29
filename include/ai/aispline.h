// The curve an AI driver steers along: a B-spline, which passes near the nodes of the road round the car, not through them.
#ifndef AI_AISPLINE_H
#define AI_AISPLINE_H

#include "core/vec4.h"
#include "ai/airoad.h"

// The spline: two sets of six control points (m_second selects which one AISplineEval works on) and what comes out of them. It
// is a part of the planner, CAIPlanner::m_spline.
struct CAISplineBlock
{
    CVec4            m_pts[6];          // +0x00
    CVec4            m_pts2[6];         // +0x60
    CVec4            m_lastDir;         // +0xC0 direction two nodes ahead of the car (the last four points)
    CVec4            m_lastLeft;        // +0xD0 across it, to the left (up x m_lastDir)
    CVec4            m_firstDir;        // +0xE0 direction where the car is (the first four points)
    CVec4            m_firstLeft;       // +0xF0 the same for m_firstDir
    CVec4            m_splinePoint;     // +0x100 the point one node ahead of the car
    // The way to follow. While m_diverted is set it is the second pair, and the first keeps its last values.
    CVec4            m_direction;       // +0x110 copy of m_lastDir
    CVec4            m_point;           // +0x120 copy of m_splinePoint
    CVec4            m_divertedDir;     // +0x130 the same two from the second spline
    CVec4            m_divertedPoint;   // +0x140
    bool             m_second;          // +0x150 AISplineEval fills and uses m_pts2 instead of m_pts
    bool             m_diverted;        // +0x151 the second spline is the one to follow: in a corner with a wide apex, on the
                                        // way to the apex or to the end
    char             pad152[2];
    CRacer          *m_racer;           // +0x154 the planner's m_driver

    void CalculateSplineVectors();      // 0x178E10 (ai/aiplanner; this=EBX)
    // 0x1788A0 (ai/aiplanner; this=EAX, out=ECX): writes the direction to follow and returns how many seconds away the point it
    // leads to is (XMM0).
    float Direction(CVec4 *out);
    // 0x178AA0 (ai/aiplanner; this=ECX, hidden return slot in EAX): the control point at the car's node, of the second spline
    // while m_diverted is set.
    CVec4Raw GetTargetPosition();
};
bool CAIPathReset(CAISplineBlock *s, CRacer *racer);   // 0x178830 (ai/aiplanner; s=EAX, racer=ECX): clears it, returns true
// 0x00415BA0: the two cubic basis matrices (rows t^3, t^2, t, 1): [0..3] B-spline weights, [4..7] tangent weights.
extern CVec4F g_splineBasis[8];

// 0x1792F0 (ai/aiplanner): lays the spline along six nodes, each control point lanes[i] of the way across the lane, and writes the
// directions and the point that are wanted (0 = not wanted).
void __stdcall AISplineEval(CAISplineBlock *s, const int *nodes, CAILaneView *seg, const float *lanes,
                            CVec4 *dirHere, CVec4 *dirNext, CVec4 *dirAfter, CVec4 *pointNext);


#endif
