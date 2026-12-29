// The lens flare of the sun (src/render/lensflare.cpp): its vertices, textures and set-up.
#ifndef RENDER_FLARE_H
#define RENDER_FLARE_H

#include "core/inobject.h"
#include "core/vec2.h"
#include "core/vec4.h"
#include "cg1/twod.h"
#include "track/texdict.h"

// One vertex of a flare rectangle on the screen (0x30 bytes); RwXbDrawWithState 0x1D7D50 draws four straight from memory.
struct CFlareVertex
{
    float          x, y, z, rhw;        // 0x00
    unsigned int   colour;              // 0x10
    float          u, v;                // 0x14
    float          u2, v2;              // 0x1C
    char           pad24[0x30 - 0x24];
    CFlareVertex() {}                   // must stay: it decides where the arrays of these lie in memory
};
typedef char CheckSize_CFlareVertex[sizeof(CFlareVertex) == 0x30 ? 1 : -1];

// The texture coordinates of g_flareQuad's vertices (u and v, stride 0x18, the first at 0x4D91A8).
struct CFlareCorner
{
    float x, y;                         // u, v
    char  pad8[0x18 - 8];
};

extern CFlareVertex g_flareVerts[4];    // 0x004D9240 the rectangle TestSunSeen draws to test how much of the sun is seen
// A vertex in the world. The constructor must stay, as above.
struct CFlareQuadVertex { float x, y, z; unsigned int colour; float u, v; CFlareQuadVertex() {} };
extern CFlareQuadVertex g_flareQuad[4];  // 0x004D9198 the sun itself, 8000 m away (DrawSunForReflections)
#define g_flareCorners IN_OBJECT(g_flareQuad, 0x10, CFlareCorner (*)[4])  // 0x004D91A8
extern C2DTexture  *g_sunBlobTexture;         // 0x0045D128 (texture drawn by TestSunSeen)
extern int          g_flareTexture;         // 0x0045D138 a pointer: the texture of the flare and its ghosts (DrawSunFlare)
extern void        *g_flareSkyTexture;        // 0x0045D164 a texture of the sky, the second one of TestSunSeen
extern CTexture    *g_flareSunTex;      // 0x0045D184 ("envmapsun", DrawSunForReflections)
extern int          g_flareQueryIdx;    // 0x0045D174 the visibility test whose result is read next, of ten in a ring
extern int          g_flareFrame;       // 0x0045D18C the one that is used next

// 0x32930: in-place inverse of an affine CMatrix (this in EAX; render/lensflare).
struct CMatrix;
void MatrixInverse(CMatrix *m);
// 0x32C40: dst[i] = m[0] * src[i].x + m[1] * src[i].y + m[2] * src[i].z for i < n (cdecl; dst may be src).
void TransformVec3Array(const CVec4 *m, CVec4 *dst, const CVec4 *src, int n);
// 0x32CA0: once when the world object is made: the texture coordinates of g_flareVerts and g_flareQuad, and no textures.
void InitFlareQuad();
// 0x32D80: the textures of the track that was loaded (sunBlob=EAX, flare=ECX, sky on the stack, caller-pop); looks up "envmapsun".
bool SetFlareTextures(CTexture *sunBlob, int flare, void *sky);

// 0x32DC0: sun flare set-up (sunColour=EAX, sunDir=EDI, testSize and flareSize on the stack; caller-pop). Must keep sunDir first,
// for the four callers in world/environment.cpp.
void SetupSunFlare(const CVec4 *sunDir, const CVec4 *sunColour, float testSize, float flareSize);

#endif
