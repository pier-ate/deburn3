// Glow sprites (render_016, 0x42B00-0x42EC0): camera-facing quads queued by the car code
// (0x1871E0) into three pools and drawn by 0x42BC0 (called three times from 0x17F9AB between
// BeginShapeParticles and EndShapeParticles, render_018). Names are placeholders.
#ifndef RENDER_GLOWPOOL_H
#define RENDER_GLOWPOOL_H

#include "rw/rwcore.h"
#include "core/vec4.h"
#include "cg1/twod.h"

// One sprite (0x30 bytes).
struct __declspec(align(16)) CGlowSprite
{
    RwV3d pos;                          // +0x00
    float range;                        // +0x0C (fades out towards this depth)
    float halfSize;                     // +0x10
    float m_14;                         // +0x14
    char  _pad18[8];
    RwV3d dir;                          // +0x20 (scaled by 64)
    int   m_2C;                         // +0x2C (0 when added)
};

struct CGlowPool
{
    CGlowSprite   *sprites;             // +0x00
    unsigned short max;                 // +0x04
    unsigned short count;               // +0x06

    // 0x42B00: this ECX, pos EDX, the rest on the stack (ret 0x10).
    void Add(const RwV3d &pos, const CVec4 &dir, float range, float size, float m14);
};

// 0x42BC0: draws the sprites of a pool as camera-facing quads with `tex` bound (cdecl, caller-pop; the pool
// first, the texture second). Placeholder name.
void DrawGlowPool(CGlowPool *pool, C2DTexture *tex);

#endif
