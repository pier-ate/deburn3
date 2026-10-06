// Harness driver for src/render/render_006.cpp.
// Real d3d8ltcg.lib (RULES 17/19): SetVertexShaderConstant4 (0x34F8F0).
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#include <xtl.h>
#include "render/graphicsmgr.h"
#include "render/flare.h"
#include "common/align.h"
#include "core/matrix.h"
void FlushFlareB();
void FlushFlareC();

CFlareVertex g_flareVerts[4];
CFlareCorner g_flareCorners[4];
C2DTexture  *g_flareTex;
// g_flareArg: defined in src/render/render_006.cpp (tools/datadefs.py)
// g_flareTex2: defined in src/render/render_006.cpp (tools/datadefs.py)
CTexture    *g_flareSunTex;
int          g_flareQueryIdx;
int          g_flareFrame;
struct CFlareQuadVertex { float x, y, z; unsigned int colour; float u, v; };
CFlareQuadVertex g_flareQuad[4];
CGraphicsManager g_graphicsManager;
bool  g_flareBehind;
float g_flareSizeX, g_flareSizeY, g_flareAspect, g_flareInvFov, g_flareScreenW, g_flareScreenH, g_flareProjX, g_flareProjY;
int   g_flareWidth, g_flareHeight;
CVec4 g_flareSunA, g_flareSunB;
CVec4 g_flareA, g_flareP;
float g_flareH, g_flareS;
C2DTexture *g_2dBoundTexture;
int g_rsCount, g_rsList[64], g_rsQueuedTab[256], g_rsValueTab[256];
static void (*volatile g_fp)();
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);
void *volatile g_d3dEscape[] = { (void *)&D3DDevice_SetVertexShaderConstant4, (void *)&RwXbDrawWithState, &g_graphicsManager, &g_flareQuad, &g_rsCount, &g_2dBoundTexture, g_rsList,
                                 g_rsQueuedTab, g_rsValueTab };
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size) { g_rsCount += mode + b + a + size; g_fp(); }
void *volatile harness_escape[] = { &g_flareVerts, &g_flareCorners, &g_flareTex, &g_flareArg, &g_flareTex2,
                                    &g_flareSunTex, &g_flareQueryIdx, &g_flareFrame };


#pragma inline_depth(0)
CVec4 g_m[4], g_buf[8];
extern "C" __declspec(dllexport) void HarnessEntry(CTexture *tex, int arg, void *tex2)
{
    ALIGN_PROVIDER();
    MatrixInverse((CMatrix *)g_m);
    TransformVec3Array(g_m, g_buf, g_buf, 4);
    InitFlareQuad();
    SetFlareTextures(tex, arg, tex2);
    FlushFlareB();
    FlushFlareC();
    // 0x188F6E etc: a=EAX, p=EDI, two floats pushed.
    SetupFlareA(&g_flareA, &g_flareP, g_flareH, g_flareS);
}

// ---- 0x33740 (FlushFlareC) stand-ins and data ----
#include "render/radialblur.h"
#include "game/gameobj.h"
float g_flareFade; int g_flareAlpha; bool g_flareNoZ, g_flareGhosts;
CFlareVertex g_flareSunVerts[4];
CTexture *g_rwXbStageTexture1;
float g_worldTime;
void *g_pD3DDevice;
float g_flareSizeY_unused;
struct SFlareGhost { float pos, size, r, g, b; int uvSet; };
const SFlareGhost g_flareGhostTab[12] = { {0.1f, 0.2f, 1, 1, 1, 0}, {0.2f, 0.3f, 1, 1, 1, 1}, {0.3f, 0.4f, 1, 1, 1, 2}, {0.4f, 0.5f, 1, 1, 1, 3}, {0.5f, 0.2f, 1, 1, 1, 4}, {0.6f, 0.2f, 1, 1, 1, 5}, {0.7f, 0.2f, 1, 1, 1, 6}, {0.8f, 0.2f, 1, 1, 1, 7}, {0.9f, 0.2f, 1, 1, 1, 0}, {1.0f, 0.2f, 1, 1, 1, 1}, {1.1f, 0.2f, 1, 1, 1, 2}, {1.2f, 0.2f, 1, 1, 1, 3} };
const CFlareVertex g_flareGhostUV[8] = {};
static volatile unsigned g_oolSink;
static void (*volatile g_oolFp)();
static void __fastcall OolSink(int a, unsigned b) { g_oolSink = a + b; g_oolFp(); }
void *volatile g_oolPin = (void *)&OolSink;
__declspec(noinline) void RwXbSetRenderStateOOL(unsigned state, unsigned value)   // 0x15750 (state=EAX, value=EDX)
{
    g_oolSink = state;
    OolSink(0, value);
}
// 0x313A0 BlurSlotSet: the matched body (slot ECX, id ESI, value EDI).
int g_blurSlotQueued[256], g_blurSlotValue[256], g_blurSlotCount[4], g_blurSlotList[256];
void BlurSlotSet(int slot, int id, int value)
{
    if (!g_blurSlotQueued[slot + id * 4]) {
        int n = g_blurSlotCount[slot];
        g_blurSlotList[slot + n * 4] = id;
        g_blurSlotQueued[slot + id * 4] = 1;
        g_blurSlotCount[slot] = n + 1;
    }
    g_blurSlotValue[slot + id * 4] = value;
}
void D3D_DestroyResource(void *res) { g_fp(); }
void *volatile harness_escape_c[] = { &g_flareFade, &g_flareAlpha, &g_flareNoZ, &g_flareGhosts, g_flareSunVerts, &g_rwXbStageTexture1, &g_pD3DDevice };
