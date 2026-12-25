// Front-end 3D helpers (render/fe3d.cpp, 0xF2E70-0xF67B0). Names are placeholders.
#ifndef FRONTEND_FE3D_H
#define FRONTEND_FE3D_H

#include "core/matrix.h"
#include "core/vec4init.h"
#include "game/locks.h"
#include "core/colour.h"

// A front-end sprite record as the 3D helpers' callers set it up (the widgets' CFeSpriteDef at
// +0x20 of a CB3HUDComponent-style owner). Only the packed angle/scale words are modelled.
struct CSprite
{
    char           pad00[0x2C];
    unsigned short angle0;              // +0x2C pitch, 0..360 degrees -> 0..65535 (unsigned: x87 + _ftol2)
    unsigned short angle1;              // +0x2E yaw
    unsigned short scale0;              // +0x30 0..1 -> 0..65535
    unsigned short scale1;              // +0x32

    // 0x000F3170 (this=ESI, two floats on the stack, ret 8).
    void SetAngles(float pitch, float yaw);
    // 0x000F31B0 (this=ESI, two floats on the stack, ret 8).
    void SetScale(float x, float y);
};

// The unit axes in .data (0x00408F10, 0x00408F20, 0x00408F30).
// (b4x) static bytes in the game: see core/vec4init.h; defined in fe3d.cpp.
extern SVec4Init g_unitXData;           // 0x00408F10
extern SVec4Init g_unitYData;           // 0x00408F20
extern SVec4Init g_unitZData;           // 0x00408F30
#define g_unitX ((CVec4 &)g_unitXData)
#define g_unitY ((CVec4 &)g_unitYData)
#define g_unitZ ((CVec4 &)g_unitZData)

// The globe the front end draws: a 33 x 65 lat/long grid of per-vertex vectors, generated into the
// scratch buffer held by the lock at 0x003FA5C4 (CLock::value).
enum { kGlobeRows = 33, kGlobeCols = 65, kGlobeVerts = kGlobeRows * kGlobeCols };

// One vertex of the backdrop quads drawn behind the globe (Xbox vertex format: position, then the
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

struct CGlobeMesh
{
    CVec4 up[kGlobeVerts];              // +0x00000 the local up vector at each vertex
    CVec4 dir[kGlobeVerts];             // +0x08610 the view direction through the vertex
    CVec4 pos[kGlobeVerts];             // +0x10C20 the flat-map position (x = longitude, y = latitude)
    SGlobeVertex quad[4];               // +0x19230 the backdrop quad drawn by DrawGlobeQuads (0xF59B0)

    // 0x000F2E70 (this=EAX, no stack arguments): fills all three tables.
    void Build();
};

// 0x000F3000 (lon=XMM0, lat on the stack (ret 4), return slot in EDI): the point on the globe's
// view axis for a longitude/latitude pair.
CVec4 __stdcall GlobeDirection(float lon, float lat);   // callee-pop: lat on the stack, ret 4 (0xF3000)

extern int   g_localOwnerId;            // 0x003FA644 (audio/musicstream.h)
extern CLock g_scratchLock;             // 0x003FA5C4 (value = the scratch buffer)
extern CGlobeMesh *g_globeMesh;         // 0x004A1D80

// 0x000F30F0 (this=EAX): initialises a 3D sprite (zero rect, white, draw callback 0xF31E0) and
// builds the globe mesh in the scratch buffer; false when the buffer is taken.
struct CFeSpriteDef;
bool InitGlobeSprite(CFeSpriteDef *spr);

// 0x000F31E0: the sprite draw callback of the globe (10 KB; not decompiled yet).
void DrawGlobe(CFeSpriteDef *spr, void *ctx);

// 0x000F59B0 (cdecl, one stack argument): draws the globe's black backdrop quads; `where` = (x, y, scale in z).
void DrawGlobeQuads(const CVec4 *where);

// 0x000F5D50 (placeholder name; where=EDI, colour and angle on the stack, cdecl): draws the globe's textured
// backdrop quads around `where` (x, y, scale in z), the two on the far side rotated by `angle` (degrees).
void DrawGlobeBackdrop(const CVec4 *where, unsigned colour, float angle);

#endif
