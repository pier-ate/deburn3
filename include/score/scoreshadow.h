// Score-side light/shadow view set-up (score_007.cpp, 0x19A3E0). Placeholder names.
#ifndef SCORE_SCORESHADOW_H
#define SCORE_SCORESHADOW_H

#include "core/matrix.h"
#include "score/scoregate.h"

// The light view block at 0x0060E680 (written by 0x19A3E0, 0x19A580 fills more of it later).
struct __declspec(align(16)) CScoreShadowView
{
    unsigned int light[4];              // +0x00 copied from g_graphicsManager+0x660
    char         pad10[0x20 - 0x10];
    CVec4        negSun;                // +0x20 the current environment entry's first vector, negated
};

// 0x0019A3E0 (view=EAX, racerIndex=ECX; caller 0x1AE9FE passes view=0x60E680).
void SetupScoreShadow(CScoreShadowView *view, int racerIndex);
// 0x0019A580 (view and viewIndex on the stack, ret 8; caller 0x1AE4B9 passes g_environment+0x640): the blob
// shadows of the racers, the view racer's near traffic and the HUD cars.
void __stdcall DrawBlobShadows(CScoreShadowView *view, int viewIndex);

// The caster of the score shadow (the object at view+0x10 of the list at 0x19A580); placeholder name.
struct CScoreShadowCaster
{
    char  pad00[0x20];
    CVec4 up;                           // +0x20
    CVec4 pos;                          // +0x30
    char *car;                          // +0x40 the car record (+0x18 time, +0xBF8, +0xE80/+0xE90 points)
    char  pad44[0x60 - 0x44];
    float strength;                     // +0x60
    // 0x0019A7C0 (this=EAX, three stack arguments, ret 0xC; 0x19A580 passes a copy of a CVec4, a float and 0.06).
    void DrawShadow(const CVec4 *fwd, float height, float fade);
};

// src/render/shadow.cpp: 0x00043350 state set-up, 0x00043570 draws the segment pair (it only reads the segments and m).
void ShadowBeginState();                // 0x00043350 (= SetupBlobShadow, shadow.cpp)
void ShadowDrawSegments(const CMoveSegment *seg1, const CMoveSegment *seg2, const CMatrix *m, float a, float b, float c);   // 0x00043570 (the first pointer arrives in ECX, the second in EAX: callers pass (seg1, seg2) = (ECX, EAX))
void SetAlphaBlendStages();             // 0x00043850 (shadow.cpp)

// 0x0011A720: forward vector in EAX, up in ECX, the matrix returned through a hidden pointer on the stack.
CMatrix LookAt(const CVec4 &fwd, const CVec4 &up);

#endif
