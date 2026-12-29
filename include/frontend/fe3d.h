// The 3D part of the front end: the turning globe of the World Tour and its helpers (render/fe3d.cpp, 0xF2E70-0xF67B0).
#ifndef FRONTEND_FE3D_H
#define FRONTEND_FE3D_H

#include "core/matrix.h"
#include "core/vec4init.h"
#include "game/memoryblock.h"
#include "core/colour.h"

// A front-end sprite record as the 3D helpers' callers set it up (the widgets' CFeSpriteDef at
// +0x20 of a CB3HUDComponent-style owner). Only the packed angle/scale words are modelled.
struct CSprite
{
    char           pad00[0x2C];
    unsigned short pitch;               // +0x2C 0..180 degrees -> 0..65535
    unsigned short yaw;                 // +0x2E 0..360 degrees -> 0..65535
    unsigned short scale0;              // +0x30 0..1 -> 0..65535: the globe's spin (SGlobeParams)
    unsigned short scale1;              // +0x32 the same: how flat it is

    // 0x000F3170 (this=ESI, two floats on the stack, ret 8).
    void SetAngles(float pitchDegrees, float yawDegrees);
    // 0x000F31B0 (this=ESI, two floats on the stack, ret 8).
    void SetScale(float x, float y);
};

// The unit axes in .data (0x00408F10, 0x00408F20, 0x00408F30).
// Must stay SVec4Init, not CVec4 (core/vec4init.h). Defined in fe3d.cpp.
extern SVec4Init g_unitXData;           // 0x00408F10
extern SVec4Init g_unitYData;           // 0x00408F20
extern SVec4Init g_unitZData;           // 0x00408F30
#define g_unitX ((CVec4 &)g_unitXData)
#define g_unitY ((CVec4 &)g_unitYData)
#define g_unitZ ((CVec4 &)g_unitZData)

// The globe the front end draws: a 33 x 65 lat/long grid of per-vertex vectors, generated into the
// scratch buffer held by the lock at 0x003FA5C4 (CMemoryBlock::address).
enum { kGlobeRows = 33, kGlobeCols = 65, kGlobeVerts = kGlobeRows * kGlobeCols };

// One vertex of the globe's lines, strips and quads (Xbox vertex format: position, texture coordinates, then the
// diffuse colour at +0x18).
struct SGlobeVertex
{
    float    x, y, z;                   // +0x00
    char     pad0C[4];
    float    u, v;                      // +0x10 texture coordinates (0xF5D50)
    unsigned colour;                    // +0x18 packed CRGBA
    char     pad1C[4];
};
typedef char CheckSize_SGlobeVertex[sizeof(SGlobeVertex) == 0x20 ? 1 : -1];

// The globe's vertices, once as a ball and once spread out as a flat map, and the backdrop. One object, g_globeMesh, made
// anew in the scratch buffer for each globe sprite.
struct CGlobeMesh
{
    CVec4 up[kGlobeVerts];              // +0x00000 the point on a ball of radius 1, which is what is drawn
    CVec4 dir[kGlobeVerts];             // +0x08610 GlobeDirection's direction; drawn with a weight of 0
    CVec4 pos[kGlobeVerts];             // +0x10C20 the flat-map position (x = longitude, y = latitude)
    SGlobeVertex quad[4];               // +0x19230 room for the vertices of all drawing, up to 66: it goes on behind the four

    // 0x000F2E70 (this=EAX, no stack arguments): fills all three tables.
    void Build();
};

// 0x000F3000 (lon=XMM0, lat on the stack (ret 4), return slot in EDI): the direction from the globe's centre for a
// longitude/latitude pair, not normalised.
CVec4 __stdcall GlobeDirection(float lon, float lat);   // callee-pop: lat on the stack, ret 4 (0xF3000)

extern CGlobeMesh *g_globeMesh;         // 0x004A1D80

// 0x000F30F0 (this=EAX): initialises a 3D sprite (zero rect, white, draw callback 0xF31E0) and
// builds the globe mesh in the scratch buffer; false when the buffer is taken.
struct CFeSpriteDef;
bool InitGlobeSprite(CFeSpriteDef *spr);

// 0x000F31E0: the sprite draw callback of the globe.
void DrawGlobe(CFeSpriteDef *spr, void *ctx);

// 0x000F59B0 (cdecl, one stack argument): draws black quads before the globe; `where` = its place, z = the depth.
void DrawGlobeQuads(const CVec4 *where);

// 0x000F5D50 (where=EDI, colour and angle on the stack, cdecl): draws the globe's halo in four quads around `where`; from an
// `angle` of 180 degrees on also the two at negative x, which unfold until 270.
void DrawGlobeBackdrop(const CVec4 *where, unsigned colour, float angle);

#endif
