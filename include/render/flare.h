// The lens flare of the sun (src/render/lensflare.cpp): its vertices, textures and set-up.
#ifndef RENDER_FLARE_H
#define RENDER_FLARE_H

#include "core/inobject.h"
#include "core/vec2.h"
#include "core/vec4.h"
#include "cg1/twod.h"
#include "track/texdict.h"

// One vertex of the flare quad (0x30 bytes, drawn with a DrawPrimitiveUP-style call at 0x1D7D50).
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

extern CFlareVertex g_flareVerts[4];    // 0x004D9240
struct CFlareQuadVertex { float x, y, z; unsigned int colour; float u, v; CFlareQuadVertex() {} };  // the constructor must stay, as above
extern CFlareQuadVertex g_flareQuad[4];  // 0x004D9198
#define g_flareCorners IN_OBJECT(g_flareQuad, 0x10, CFlareCorner (*)[4])  // 0x004D91A8
extern C2DTexture  *g_sunBlobTexture;         // 0x0045D128 (texture drawn by FlushFlareA)
extern int          g_flareTexture;         // 0x0045D138
extern void        *g_flareSkyTexture;        // 0x0045D164
extern CTexture    *g_flareSunTex;      // 0x0045D184 ("envmapsun")
extern int          g_flareQueryIdx;    // 0x0045D174
extern int          g_flareFrame;       // 0x0045D18C

// 0x32930: in-place inverse of an affine CMatrix (this in EAX; render/lensflare).
struct CMatrix;
void MatrixInverse(CMatrix *m);
// 0x32C40: dst[i] = m[0] * src[i].x + m[1] * src[i].y + m[2] * src[i].z for i < n (cdecl; dst may be src).
void TransformVec3Array(const CVec4 *m, CVec4 *dst, const CVec4 *src, int n);
// 0x32CA0: resets the quad's UVs, the corner table and the flare state (no arguments).
void InitFlareQuad();
// 0x32D80: sunBlob=EAX, flare=ECX, sky on the stack (caller-pop); looks up the "envmapsun" texture.
bool SetFlareTextures(CTexture *sunBlob, int flare, void *sky);

// 0x32DC0: sun flare set-up (sunColour=EAX, sunDir=EDI, testSize and flareSize on the stack; caller-pop). Must keep sunDir first,
// for the four callers in world/environment.cpp.
void SetupFlareA(const CVec4 *sunDir, const CVec4 *sunColour, float testSize, float flareSize);

#endif
