// render_006 (config/tu_split.csv, 0x32930-0x340E0): lens flare quad set-up and drawing.
// 0x32930, 0x32DC0, 0x33270 and 0x33F20 are not decompiled yet.
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include <xtl.h>
#include "core/conv.h"
#include "rw/rwcore.h"
#include "render/flare.h"

extern CTexDict *g_hudTextures;         // 0x004D1FE0 (declared in hud/hudwidget.h)

struct CFlareUV { float u, v; };

// FUNCTION: 0x00032c40 (NONMATCHING: the game hoists the three rows into xmm4-6 (loaded via ESI=m) and has an AE EBP frame (push esi/edi, no `and esp`), computes x then y then z; ours reorders z first and realigns with `and esp,-16`; tried: named __m128 rows, single expression, dependent chain, CONV_ALIGN_NEED, CONV_STACK on all four)
void TransformVec3Array(const CVec4 *m, CVec4 *dst, const CVec4 *src, int n)
{
    CONV_STACK(m);
    CONV_STACK(dst);
    CONV_STACK(src);
    CONV_STACK(n);
    __m128 r0 = m[0].v;
    __m128 r1 = m[1].v;
    __m128 r2 = m[2].v;
    do
    {
        __m128 t = _mm_mul_ps(_mm_load1_ps(&src->x), r0);
        t = _mm_add_ps(t, _mm_mul_ps(_mm_load1_ps(&src->y), r1));
        t = _mm_add_ps(t, _mm_mul_ps(_mm_load1_ps(&src->z), r2));
        dst->v = t;
        dst++;
        src++;
    } while (--n);
}

// FUNCTION: 0x00032ca0 (NONMATCHING: stores and the CVec2 stack round trips match; the game's temporaries use ECX/EDX (EAX holds the zero from the third UV on), ours EAX/ECX; tried: direct float stores, CVec2 local via struct copy)
void InitFlareQuad()
{
    { CVec2 t = CVec2(0.0f, 0.0f); *(CFlareUV *)&g_flareVerts[0].u = *(CFlareUV *)&t; }
    { CVec2 t = CVec2(1.0f, 0.0f); *(CFlareUV *)&g_flareVerts[1].u = *(CFlareUV *)&t; }
    { CVec2 t = CVec2(1.0f, 1.0f); *(CFlareUV *)&g_flareVerts[2].u = *(CFlareUV *)&t; }
    { CVec2 t = CVec2(0.0f, 1.0f); *(CFlareUV *)&g_flareVerts[3].u = *(CFlareUV *)&t; }
    g_flareTex = 0;
    g_flareArg = 0;
    g_flareCorners[0].x = 0.0f; g_flareCorners[0].y = 0.0f;
    g_flareCorners[1].x = 1.0f; g_flareCorners[1].y = 0.0f;
    g_flareCorners[2].x = 1.0f; g_flareCorners[2].y = 1.0f;
    g_flareCorners[3].x = 0.0f; g_flareCorners[3].y = 1.0f;
    g_flareFrame = 0;
}

// FUNCTION: 0x00032d80
bool SetFlareTextures(CTexture *tex, int arg, void *tex2)
{
    CONV_STACK(tex2);
    g_flareTex = (C2DTexture *)tex;
    g_flareArg = arg;
    g_flareTex2 = tex2;
    g_flareQueryIdx = 0;
    g_flareFrame = 0;
    g_flareSunTex = g_hudTextures->Find("envmapsun");
    return true;
}

// TODO 0x00033130 FlushFlareA (not attempted: 0x607 bytes, out of batch budget; see build/reports/p31_rend.txt for the data/callee map)
