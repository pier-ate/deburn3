// Lens flare quad (render_006, 0x32930-0x340E0; config/tu_split.csv). Names are placeholders.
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
    float          u, v;                // 0x14 (the game copies a CVec2 temporary in: two integer moves)
    float          u2, v2;              // 0x1C
    char           pad24[0x30 - 0x24];
    CFlareVertex() {}                   // (q34x) puts the arrays of them into LTCG's block of start-up objects, as in the game
};
typedef char CheckSize_CFlareVertex[sizeof(CFlareVertex) == 0x30 ? 1 : -1];

// A corner offset of the unit quad (stride 0x18, 4 corners at 0x4D91A8).
struct CFlareCorner
{
    float x, y;
    char  pad8[0x18 - 8];
};

extern CFlareVertex g_flareVerts[4];    // 0x004D9240
struct CFlareQuadVertex { float x, y, z; unsigned int colour; float u, v; CFlareQuadVertex() {} };  // (q34x) the constructor: LTCG's block of start-up objects
extern CFlareQuadVertex g_flareQuad[4];  // 0x004D9198
#define g_flareCorners IN_OBJECT(g_flareQuad, 0x10, CFlareCorner (*)[4])  // 0x004D91A8
extern C2DTexture  *g_flareTex;         // 0x0045D128 (texture drawn by FlushFlareA)
extern int          g_flareArg;         // 0x0045D138
extern void        *g_flareTex2;        // 0x0045D164
extern CTexture    *g_flareSunTex;      // 0x0045D184 ("envmapsun")
extern int          g_flareQueryIdx;    // 0x0045D174
extern int          g_flareFrame;       // 0x0045D18C

// 0x32930: in-place inverse of an affine CMatrix (this in EAX; render_006).
struct CMatrix;
void MatrixInverse(CMatrix *m);
// 0x32C40: dst[i] = m[0] * src[i].x + m[1] * src[i].y + m[2] * src[i].z for i < n (cdecl; dst may be src).
void TransformVec3Array(const CVec4 *m, CVec4 *dst, const CVec4 *src, int n);
// 0x32CA0: resets the quad's UVs, the corner table and the flare state (no arguments).
void InitFlareQuad();
// 0x32D80: texture=EAX, arg=ECX, tex2 on the stack (caller-pop); looks up the "envmapsun" texture.
bool SetFlareTextures(CTexture *tex, int arg, void *tex2);

// 0x32DC0: sun flare set-up (a=EAX, p=EDI, height and size on the stack; caller-pop). esc230: p is declared
// first: with it the four CEnvironment callers (environment.cpp) get the game's local slot order, and LTCG still
// homes a in EAX and p in EDI (SetupFlareA's own harness state unchanged).
void SetupFlareA(const CVec4 *p, const CVec4 *a, float height, float size);

#endif
