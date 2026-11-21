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
float g_frameTime;                      // 0x0060EA1C (esc350: was unresolved; read by 0x367C0)
static void (*volatile g_fp)();
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);
// esc336: g_2dBoundTexture escaped again (esc305 had removed it as DIRECT-RW; with harness_escape_c's
// g_flareFade/g_flareNoZ/g_rwXbStageTexture1 0x33740 is 630 again, 639 without them).
void *volatile g_d3dEscape[] = { (void *)&D3DDevice_SetVertexShaderConstant4, (void *)&RwXbDrawWithState, &g_graphicsManager, &g_flareQuad, &g_rsCount, &g_2dBoundTexture, g_rsList,
                                 g_rsQueuedTab, g_rsValueTab };
// RwXbDrawWithState (0x1D7D50, RW, cdecl): native in render_006.rwshader.nogl.cpp (an IL copy got
// inlined into FlushFlareB once FlushFlareA was added, match_m13).
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_flareCorners, g_flareTex, g_flareTex2, g_flareArg
void *volatile harness_escape[] = { &g_flareVerts, &g_flareSunTex, &g_flareQueryIdx, &g_flareFrame };

// ---- 0x33130 (FlushFlareA) stand-ins and data ----
#include "world/environment.h"
#include "core/maths.h"
void FlushFlareA();
extern float g_flareSkyVScale;
CEnvironment g_environment;
extern "C" void VctorPin();             // render_006.vctor.nogl.cpp (keeps ??_H stdcall)
void *volatile harness_escape_a[] = { &g_environment, &g_flareSkyVScale, (void *)&VctorPin };
// 0x1A9C40: the folded empty constructor FlushFlareA's vector constructor iterator calls run (the real body).
#include "debug/entitymgr.h"
SVehicleFlags *SVehicleFlags::Func_1A9C40() { return this; }
// 0x189660 EnvDirToAngle: the real body from world/environment.cpp (dir=EAX, angle=ECX, radial pushed, ret 4).
void __stdcall EnvDirToAngle(float *angle, const float *dir, float *radial)
{
    float y = dir[1];
    float r;
    if (y >= 0.0f) {
        float s = Sqrt(1.0f - dir[1]);
        r = 1.0f - s;
    } else {
        float s = Sqrt(dir[1] + 1.0f);
        r = s - 1.0f;
    }
    float a;
    if (dir[2] >= 0.0f) {
        if (dir[0] >= 0.0f) {
            if (dir[0] > dir[2])
                a = ATan2(dir[2], dir[0]) * 0.159155f;
            else
                a = 0.25f - ATan2(dir[0], dir[2]) * 0.159155f;
        } else {
            if (dir[2] > 0.0f - dir[0])
                a = ATan2(0.0f - dir[0], dir[2]) * 0.159155f + 0.25f;
            else {
                float yy = dir[2];
                a = 0.5f - ATan2(yy, 0.0f - dir[0]) * 0.159155f;
            }
        }
    } else if (0.0f > dir[0]) {
        if (dir[2] > dir[0])
            a = ATan2(0.0f - dir[2], 0.0f - dir[0]) * 0.159155f + 0.5f;
        else
            a = 0.75f - ATan2(0.0f - dir[0], 0.0f - dir[2]) * 0.159155f;
    } else {
        if (0.0f - dir[2] > dir[0]) {
            float xx = dir[0];
            a = ATan2(xx, 0.0f - dir[2]) * 0.159155f + 0.75f;
        } else
            a = 1.0f - ATan2(0.0f - dir[2], dir[0]) * 0.159155f;
    }
    *radial = r;
    *angle = a;
}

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
    FlushFlareA();      // 0x188F76 (no arguments); two call sites so LTCG keeps it out of line
    FlushFlareC();
    FlushFlareA();
    // 0x188F6E etc: a=EAX, p=EDI, two floats pushed.
    SetupFlareA(&g_flareP, &g_flareA, g_flareH, g_flareS);
}

// 0x17F9C9: view=ECX, sparksOn pushed (ret 4); virtual-free single caller 0x17F7E0 is MVP-only. p565 promoted draft.
// The game calls it from CoronaFxDraw only (0x17F9C9); no driver call, so LTCG specialises it to that one site.
void __fastcall Mvp_TrailHistory_38200(int view, int, bool sparksOn);
// D3D__DirtyFlags is address-taken in the full program: escaped, or LTCG keeps the inlined
// SetTransform's flags in a register across the rep movsd (as in render_020's driver).
extern "C" DWORD D3D__DirtyFlags;
void *volatile harness_escape_d3d[] = { (void *)&D3D__DirtyFlags };
// Address-taken so the real lib keeps its standard (stack) conventions, as in the full program.
extern "C" __declspec(dllexport) void *g_keepD3D[] = { (void *)D3DDevice_SetPixelShader, (void *)D3DDevice_SetVertexShader };

// 0x17F7E0: push trail; call 0x367C0 (ret 4), six times; the driver calls it from two sites so it stays out of line.
#include "render/trails.h"
void __stdcall DrawLightTrails(CTrail *trail);
extern "C" __declspec(dllexport) void HarnessEntry3(CTrail *t)
{
    DrawLightTrails(t);
    DrawLightTrails(t + 1);
}

// 0x1AE4CB (in 0x1AE340): fx and view pushed, ret 8 (esc75: the real draft since its promotion).
struct CB3EffectsManager;
void __stdcall CoronaFxDraw(CB3EffectsManager *fx, int view);
extern "C" __declspec(dllexport) void HarnessEntry4(CB3EffectsManager *fx, int view)
{
    CoronaFxDraw(fx, view);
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
extern const SFlareGhost g_flareGhostTab[12] = { {0.1f, 0.2f, 1, 1, 1, 0}, {0.2f, 0.3f, 1, 1, 1, 1}, {0.3f, 0.4f, 1, 1, 1, 2}, {0.4f, 0.5f, 1, 1, 1, 3}, {0.5f, 0.2f, 1, 1, 1, 4}, {0.6f, 0.2f, 1, 1, 1, 5}, {0.7f, 0.2f, 1, 1, 1, 6}, {0.8f, 0.2f, 1, 1, 1, 7}, {0.9f, 0.2f, 1, 1, 1, 0}, {1.0f, 0.2f, 1, 1, 1, 1}, {1.1f, 0.2f, 1, 1, 1, 2}, {1.2f, 0.2f, 1, 1, 1, 3} };
struct CFlareUV { float u, v; };
struct SFlareUVSet { int w[8]; };
extern const SFlareUVSet g_flareGhostUV[8] = { { { 0, 0, 0x3f800000, 0, 0x3f800000, 0x3f800000, 0, 0x3f800000 } } };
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
// 0x34C750: res=EDI (kept across the call: the game reads [res], calls out, then 0x34C700 with res again).
static volatile unsigned g_destroySink, g_destroyKeep;
void D3D_DestroyResource(D3DResource *res)
{
    unsigned keep = g_destroyKeep;      // more uses than res: takes ESI, so res is homed in EDI (keep-value form)
    g_destroySink = *(volatile unsigned *)res + keep;
    g_fp();
    g_destroySink = (unsigned)res;
    g_destroyKeep = keep + 1;
    g_destroyKeep = keep + 2;
    g_destroySink = keep;
}
// esc336: g_flareNoZ, g_flareFade, g_rwXbStageTexture1 escaped again (esc305 had removed them; see g_d3dEscape).
void *volatile harness_escape_c[] = { &g_flareFade, &g_flareAlpha, &g_flareNoZ, g_flareSunVerts, &g_rwXbStageTexture1, &g_pD3DDevice };
// ---- 0x38200 (Mvp_TrailHistory) data: the game's globals it reads, with their real types ----
#include "game/raceobj.h"
CB3Game g_game;
bool g_paused;
struct STrailCamHist { CVec4 row[4]; float time; };    // as src/auto/b3_render_render_006.cpp
STrailCamHist g_trailCamHist[2][18];
float g_raceFrameTime;                                  // 0x004D53B0 (g_game+0x2E210)
int g_fe_4D537C;                                         // 0x004D537C (g_game+0x2E1DC)
char g_4D53BC;                                          // 0x004D53BC (g_game+0x2E21C)
unsigned char g_flowFlagsC20[2 * 0xC50];                // 0x004D0740 (g_game+0x295A0; per view 0xC50)
extern const CVec4 g_549280 = CVec4(_mm_set1_ps(0.0f)); // 0x00549280 (just before g_trailCamHist)
