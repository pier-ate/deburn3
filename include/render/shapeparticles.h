// The solid debris of a crash: four pools of small pieces that fly about, each drawn with one of four built-in shapes
// (CB3EffectsManager::pools, fx/effectsmanager.h; set up by its Construct 0x17E8A0). FxBodyPartBurst 0x1834E0 throws the pieces.
#ifndef RENDER_SHAPEPARTICLES_H
#define RENDER_SHAPEPARTICLES_H

#include <xtl.h>
#include "rw/rwcore.h"
#include "core/vec4.h"

// One built-in shape (table at 0x00387358, 16 bytes each): a vertex list and a triangle strip
// of byte indices into it.
struct CShapeDef
{
    int            numVerts;        // +0x0
    int            numIndices;      // +0x4
    const RwV3d   *verts;           // +0x8
    const RwUInt8 *indices;         // +0xC
};

// One particle (0x60 bytes); written by AddParticle (0x3C0D0).
struct __declspec(align(16)) CShapeParticle
{
    RwV3d    pos;                   // +0x00
    float    landY;                 // +0x0C: height at the start of the path after the first bounce, worked back (or the start y)
    RwV3d    vel;                   // +0x10
    float    landVelY;              // +0x1C: .. and its vertical speed there
    RwV3d    spin;                  // +0x20 the axis it turns about
    float    turnsPerSecond;        // +0x2C
    float    startTime;             // +0x30
    float    endTime;               // +0x34 = start + 4 seconds
    char     _pad38[8];
    CVec4    colour;                // +0x40 DrawShapePool draws all pieces of a pool in the colour of the first one
    float    alpha;                 // +0x50 always 1, never read
    char     _pad54[0xC];
};

// All pieces of one shape (0x18 bytes). Nothing is ever taken out: a new piece writes over the oldest one, and pieces older than four
// seconds are not drawn.
struct CShapeParticlePool
{
    D3DVertexBuffer *vb;            // +0x00: the shape, unindexed (numTriVerts * 12 bytes)
    CShapeParticle  *particles;     // +0x04
    int              maxParticles;  // +0x08
    int              next;          // +0x0C: ring-buffer index
    int              numTriVerts;   // +0x10
    float            radius;        // +0x14: bounding radius of the shape

    void CreateShape(int shape);    // 0x3BFB0 (this in EDI, shape in EAX)
    // 0x3C0D0: this ECX, pos EAX, vel EDX, spin EDI, height XMM5, the rest on the stack (ret 0xC)
    // Must keep the order of the parameters, for the call at 0x1839A5.
    void AddParticle(const CVec4 &colour, float turnsPerSecond, float time, float height, const RwV3d &vel,
                     const RwV3d &spin, const RwV3d &pos);
};

// 0x3C390: draws one pool (pool in EDI, time on the stack, caller-pop: a free function, not a
// member).
void DrawShapePool(CShapeParticlePool *pool, float time);

// MaxF (SSE inline asm) is in include/core/maths.h.

// Gravity for the particle physics (m/s^2, y up).
extern const float kParticleGravity;            // 0x00387464 (-9.8)

#endif
