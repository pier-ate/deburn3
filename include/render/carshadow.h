// The view and the drawing of a shadow under a car (carshadow.cpp, 0x19A3E0, 0x19A7C0).
#ifndef RENDER_CARSHADOW_H
#define RENDER_CARSHADOW_H

#include "core/matrix.h"
#include "score/scoregate.h"

// What the shadow drawing knows of a view, at 0x0060E680 (0x19A3E0 writes the camera's place and the sun, 0x19A580 also the stream).
struct __declspec(align(16)) CCarShadowView
{
    unsigned int eye[4];              // +0x00 the place of the camera, copied from CGraphicsManager::m_eye (0x660)
    class CWorldStream *stream;         // +0x10 the loaded track around this view's player
    char         pad14[0x20 - 0x14];
    CVec4        negSun;                // +0x20 the current environment entry's first vector, negated
};

// 0x0019A3E0 (view=EAX, racerIndex=ECX; caller 0x1AE9FE passes view=0x60E680).
void DrawCarShadow(CCarShadowView *view, int racerIndex);
// 0x0019A580 (view and viewIndex on the stack, ret 8; caller 0x1AE4B9 passes g_environment+0x640): the shadows
// of the racers, of the traffic near the view's racer and of the crashed traffic cars.
void __stdcall DrawBlobShadows(CCarShadowView *view, int viewIndex);

// The caster of the shadow: a car's SCarDefinition (physics/cardamage.h), of which this names what the shadow needs. A racer has
// it at +0x10, a traffic car at +0x70.
struct CCarShadowCaster
{
    char  pad00[0x20];
    CVec4 at;                           // +0x20 row 2 of the car's matrix: the way it faces
    CVec4 pos;                         // +0x30
    struct SCarPartModel *model;        // +0x40
    char  pad44[0x60 - 0x44];
    float strength;                     // +0x60 SCarDefinition::light[1], how much more light comes from above: the less, the fainter the shadow
    // 0x0019A7C0 (this=EAX, three stack arguments, ret 0xC; 0x19A580 passes a copy of a CVec4, a float and 0.06).
    void DrawShadow(const CVec4 *groundNormal, float height, float planeOffset);
};

// src/render/shadow.cpp: 0x00043350 state set-up, 0x00043570 draws the segment pair (it only reads the segments and m).
void SetupBlobShadow();                 // 0x00043350 (shadow.cpp)
void ShadowDrawSegments(const CMoveSegment *seg1, const CMoveSegment *seg2, const CMatrix *m, float alpha, float darkness, float height);   // 0x00043570 (the first pointer arrives in ECX, the second in EAX: callers pass (seg1, seg2) = (ECX, EAX))
void SetAlphaBlendStages();             // 0x00043850 (shadow.cpp)

// 0x0011A720: up vector in EAX, forward in ECX, the matrix returned through a hidden pointer on the stack.
CMatrix LookAt(const CVec4 &up, const CVec4 &fwd);

#endif
