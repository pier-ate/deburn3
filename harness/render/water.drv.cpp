#include "common/align.h"
// Real xgraphicsltcg.lib for XGMatrixReflect/XGMatrixMultiply (RULES 17).
// HARNESS-LINK: xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
// Harness driver for src/render/water.cpp (run with water.d3d.cpp).
// Call sites: 0x3DA9F/0x42A4F (RestoreBackBuffer: `push &g_graphicsManager; call`), 0x1AD246 etc.
// (SetViewTransforms: view pushed), 0x42C85 and 40 others (NormaliseLook: matrix pushed),
// 0x1AE6B9 (FeViewDrawPasses: record in EAX).
#include <xtl.h>
#include "core/conv.h"
#include "common/pin.h"
#include "core/matrix.h"
#include "game/eventrequest.h"
#include "render/graphicsmgr.h"
#include "render/water.h"
#include "vehicle/netsnapshot.h"
#include "world/environment.h"
#include "game/racers.h"
#include "game/raceobj.h"               // g_race.crashSetup2P
#include "vehicle/vehiclesim.h"

// 0x1C8F70 (real callee, this=EAX, out=ECX)
#include "../../src/cg1/movie/movie_005.cpp"

CGraphicsManager g_graphicsManager;
CSnapSession    *g_session;
CB3Game g_game;
struct CFeViewRecord { char pad[0x2C]; int m_2C; };
CFeViewRecord   *g_feViewRecord;
bool             g_feViewPasses;
void *volatile g_pinWater[] = { &g_graphicsManager, &g_session, &g_game.crashSetup2P, &g_feViewRecord,
                                &g_feViewPasses };

static void (*volatile g_fp)();
static volatile int g_sink;
const void *volatile g_sinkP;

// 0x34F8F0 (register in ECX, data in EDX; LTCG)
static void __fastcall ConstSink(int a, const void *b) { g_sink = a + (int)b; }
PIN_FUNC(ConstSink);
void FeViewPassA(CFeViewRecord *rec);
void FeViewPassB(CFeViewRecord *rec);
void D3DFASTCALL D3DDevice_SetVertexShaderConstant4(INT reg, CONST void *data)   // 0x34F8F0 (esc230: was SetVSConstant4)
{
    ConstSink(reg, data);
    g_fp();
}

// 0x41480 (record in EBX) and 0x41EC0 (record in ESI)
// The 3D passes keep aligned locals (they use SSE vectors), which puts their callers in
// stack-alignment mode (dead push ecx/pop ecx).
#ifndef B3_FINAL_DRAFTS
void FeViewPassA(CFeViewRecord *rec)
{
    __asm { xor esi, esi }
    __asm { xor edi, edi }
    ALIGN_NEED();
    CVec4 aligned;
    aligned.v = _mm_setzero_ps();
    g_fp();
    g_sink = (int)rec;
    g_sink += rec->m_2C;
    g_sinkP = &aligned;
}
#endif
// FeViewPassB 0x41EC0 is the real function (src/render/water.cpp).

// 0x2F330 BeginView (radialblur TU): this=EAX, view=ECX.
static int g_beginSink;
void CGraphicsManager::BeginView(int view)
{
    g_sink = (int)this;
    g_beginSink <<= view;
    g_fp();
}

SWaterView g_views[2];
CMatrix g_mats[4];

// The game's caller (0x1AE340) is an aligned context: a provider of four aligned callees (R7b).
static __declspec(noinline) void DrawPassesAligned()
{
    ALIGN_PROVIDER();
    FeViewDrawPasses(g_feViewRecord);
}

// 0x3FBCE: the caller (RenderWater side) is an aligned context.
CVec4 g_cubePos;
static __declspec(noinline) void CubeFaceAligned(int i)
{
    ALIGN_PROVIDER();
    SetCubeFaceView((SCubeProbe *)((char *)&g_graphicsManager + 0x9d0), &g_cubePos, i);
}

// 0x3FEE0: the caller 0x1AE6F0 holds a zeroed aligned CVec4 (`xorps; movaps [esp+0x10]`) and pushes
// (g_graphicsManager, &zero).
struct CMeshRenderer { char pad[0x100]; };
CMeshRenderer g_meshRenderer;           // 0x007397B0
CEnvironment g_environment;             // 0x0060E040
CRaceState g_raceState;                 // 0x0073A184 (0x3FA20 tests +0xC/+0x10)
CWorldStream g_worldStreams[2];         // 0x007397C8
void *volatile g_pinCubeGlobals[] = { &g_raceState, g_worldStreams };
static __declspec(noinline) void LobbyCubeAligned()
{
    ALIGN_PROVIDER();
    CVec4 zero;
    zero.v = _mm_setzero_ps();
    RenderLobbyCube(&g_graphicsManager, &zero);
}

// 0x3FA20: the caller 0x1AE340 (EntityMgr_Prepare) is a realign8 context and pushes (gm, racer+0x12B810, view).
static __declspec(noinline) void EnvCubeAligned(int view)
{
    ALIGN_PROVIDER();
    RenderEnvCube(&g_graphicsManager, &g_cubePos, view);
}

bool g_752D80;                              // 0x00752D80
float g_compositeView[8];
float g_bloomView[8];                       // 0x1AE340 pushes (gm, current view + 0x50, the racer's flag byte)
unsigned char g_bloomFlag;                  // 0x004D0766 (g_playerFlows[0] + 0xC46)
// UpdateViewBlock 0x40660 has three game sites: 0x3DA87 (inlined RefreshViewBlock in src) and
// 0x135C7 / 0x1AE7AB (`push 0x4D6170; mov edx, 0x4D6670`: the global manager and its +0x500 block).
// A second driver site with the constant manager (esc156).
static __declspec(noinline) void ViewBlockSiteGlobal(const char *target)
{
    *(int *)((char *)&g_graphicsManager + 0x998) = *(const int *)(target + 0x78);
    *(int *)((char *)&g_graphicsManager + 0x99C) = *(const int *)(target + 0x7C);
    UpdateViewBlock(&g_graphicsManager, (char *)&g_graphicsManager + 0x500);
}

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    ViewBlockSiteGlobal((const char *)&g_views[i]);
    LobbyCubeAligned();
    EnvCubeAligned(i);

    CubeFaceAligned(i);
    SetWaterBlurPassStates();               // 0x41D2D (FeViewPassA)
    SetPlainTexturedPassStates();           // 0x42A8E, 0x42ABF, 0x48085: plain calls
    RestoreBackBuffer(&g_graphicsManager);
    InitCubeProbe((SCubeProbe *)((char *)&g_graphicsManager + 0x9d0));
    SetViewTransforms(&g_views[i]);
    SetViewTransforms(&g_views[1]);
    NormaliseLook(&g_mats[i]);
    NormaliseLook(&g_mats[1]);
    DrawPassesAligned();
    g_graphicsManager.RenderWater(i);
    g_graphicsManager.ReflectView(g_sink * 0.5f);
    g_graphicsManager.CompositeView(g_compositeView);   // 0x1AE610 / 0x1AEA6B: view record pushed, manager in EAX
    RenderBloom(&g_graphicsManager, g_bloomView, g_bloomFlag);
}
