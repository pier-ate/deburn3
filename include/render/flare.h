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

// What the sun's drawing keeps from one step to the next (lensflare.cpp). The class and most names are the original's: together with
// `private` they give the order in memory (final-link.md "pb3").
class CB3SunRenderer
{
    static CGtTexture *mpBlobTexture;       // 0x0045D128 our name: "sunblob", drawn by TestSunSeen
    static int         mnScreenSizeX;       // 0x0045D12C in pixels
    static int         mnScreenSizeY;       // 0x0045D130
    static float       mrBlobRadius;        // 0x0045D134 half the width of TestSunSeen's rectangle
    static CGtTexture *mpCoronaTexture;     // 0x0045D138 the flare and its ghosts (DrawSunFlare)
    static void       *mpSkyTexture;        // 0x0045D164 our name: the second texture of TestSunSeen
    static bool        mbBehind;            // 0x0045D168 the sun is behind the camera
    static float       mrCoronaRadius;      // 0x0045D16C
    static int         mnGhostAlpha;        // 0x0045D170 our name: the alpha byte of the ghosts' colours
    static int         mnReadQuery;         // 0x0045D174 our name: the visibility test whose result is read next, of ten in a ring
    static float       mrAspectRatio;       // 0x0045D178
    static float       mrFOVScale;          // 0x0045D17C
    static float       mrVisibility;        // 0x0045D180 our name: the share of the sun that is seen
    static CGtTexture *mpEnvmapSunTexture;  // 0x0045D184 our name: "envmapsun" (DrawSunForReflections)
    static bool        mbSeenThisFrame;     // 0x0045D188 our name: the visibility test has counted
    static int         mnWriteQuery;        // 0x0045D18C our name: the visibility test that is used next

    friend void InitFlareQuad();
    friend bool SetFlareTextures(CGtTexture *sunBlob, int flare, void *sky);
    friend void SetupSunFlare(const CVec4 *sunDir, const CVec4 *sunColour, float testSize, float flareSize);
    friend void TestSunSeen();
    friend void DrawSunFlare();
    friend void DrawSunForReflections();
    friend struct HarnessSunAccess;         // harness/render/lensflare.drv.cpp
};

// 0x32930: in-place inverse of an affine CMatrix (this in EAX; render/lensflare).
struct CMatrix;
void MatrixInverse(CMatrix *m);
// 0x32C40: dst[i] = m[0] * src[i].x + m[1] * src[i].y + m[2] * src[i].z for i < n (cdecl; dst may be src).
void TransformVec3Array(const CVec4 *m, CVec4 *dst, const CVec4 *src, int n);
// 0x32CA0: once when the world object is made: the texture coordinates of g_flareVerts and g_flareQuad, and no textures.
void InitFlareQuad();
// 0x32D80: the textures of the track that was loaded (sunBlob=EAX, flare=ECX, sky on the stack, caller-pop); looks up "envmapsun".
bool SetFlareTextures(CGtTexture *sunBlob, int flare, void *sky);

// 0x32DC0: sun flare set-up (sunColour=EAX, sunDir=EDI, testSize and flareSize on the stack; caller-pop). Must keep sunDir first,
// for the four callers in world/environment.cpp.
void SetupSunFlare(const CVec4 *sunDir, const CVec4 *sunColour, float testSize, float flareSize);

#endif
