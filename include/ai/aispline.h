// The curve an AI driver steers along, laid through the coming nodes of the road.
#ifndef AI_AISPLINE_H
#define AI_AISPLINE_H

#include "core/vec4.h"
#include "ai/airoad.h"

// The spline control block 0x1792F0 evaluates: two sets of six control points (+0x00 and +0x60, selected by
// m_second) and the racer (+0x154) whose lane view (+0x1BD4) and spline parameter (+0x1BE0) it reads.
struct CAISplineRacer
{
    char       pad00[0x1BD4];
    CRoadSeg  *m_seg;                   // +0x1BD4
    char       pad1BD8[0x1BE0 - 0x1BD8];
    float      m_t;                     // +0x1BE0
};
struct CAISplineBlock
{
    CVec4            m_pts[6];          // +0x00
    CVec4            m_pts2[6];         // +0x60
    char             pad0C0[0x150 - 0xC0];
    bool             m_second;          // +0x150
    bool             m_diverted;        // +0x151 (CalculateSplineVectors: the second spline m_130/m_140 is valid)
    char             pad152[2];
    CAISplineRacer  *m_racer;           // +0x154
    void CalculateSplineVectors();      // 0x178E10 (ai/aiplanner; this=EBX; the block is planner+0x10)
};
// 0x00415BA0: the two cubic basis matrices (rows t^3, t^2, t, 1): [0..3] B-spline weights, [4..7] tangent weights.
extern CVec4F g_splineBasis[8];

void __stdcall AISplineEval(CAISplineBlock *s, const int *nodes, CAILaneView *seg, const float *lanes,
                            CVec4 *p5, CVec4 *p6, CVec4 *p7, CVec4 *p8);


#endif
