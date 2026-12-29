// Glow sprites: the glow of the cars' lamps and boost flames, as quads that face the camera. src/fx/effectsmanager.cpp queues them
// for every view into three pools, one per texture; CoronaFxDraw draws them.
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
    float pushDistance;                         // +0x14
    char  _pad18[8];
    RwV3d colour;                          // +0x20 its colour, not a direction (times 64)
    int   m_2C;                         // +0x2C (0 when added), no reader found
};

// A pool of them, drawn with one texture.
struct CGlowPool
{
    CGlowSprite   *sprites;             // +0x00
    unsigned short max;                 // +0x04
    unsigned short count;               // +0x06

    // 0x42B00: this ECX, pos EDX, the rest on the stack (ret 0x10).
    void Add(const RwV3d &pos, const CVec4 &colour, float range, float size, float pushDistance);
};

// 0x42BC0: draws the sprites of a pool as camera-facing quads with `tex` bound (cdecl, caller-pop; the pool
// first, the texture second).
void DrawGlowPool(CGlowPool *pool, C2DTexture *tex);

#endif
