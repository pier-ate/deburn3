// Harness driver for src/render/render_006.cpp.
#include "render/flare.h"
#include "common/align.h"

CFlareVertex g_flareVerts[4];
CFlareCorner g_flareCorners[4];
C2DTexture  *g_flareTex;
// g_flareArg: defined in src/render/render_006.cpp (tools/datadefs.py)
// g_flareTex2: defined in src/render/render_006.cpp (tools/datadefs.py)
CTexture    *g_flareSunTex;
int          g_flareQueryIdx;
int          g_flareFrame;
void *volatile harness_escape[] = { &g_flareVerts, &g_flareCorners, &g_flareTex, &g_flareArg, &g_flareTex2,
                                    &g_flareSunTex, &g_flareQueryIdx, &g_flareFrame };


#pragma inline_depth(0)
CVec4 g_m[4], g_buf[8];
extern "C" __declspec(dllexport) void HarnessEntry(CTexture *tex, int arg, void *tex2)
{
    ALIGN_PROVIDER();
    TransformVec3Array(g_m, g_buf, g_buf, 4);
    InitFlareQuad();
    SetFlareTextures(tex, arg, tex2);
}
