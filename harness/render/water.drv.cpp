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

CGraphicsManager g_graphicsManager;
CSnapSession    *g_session;
CRaceSetup       g_crashSetup2P;
struct CFeViewRecord { char pad[0x2C]; int m_2C; };
CFeViewRecord   *g_feViewRecord;
bool             g_feViewPasses;
void *volatile g_pinWater[] = { &g_graphicsManager, &g_session, &g_crashSetup2P, &g_feViewRecord,
                                &g_feViewPasses };

static void (*volatile g_fp)();
static volatile int g_sink;
const void *volatile g_sinkP;

// 0x34F8F0 (register in ECX, data in EDX; LTCG)
static void __fastcall ConstSink(int a, const void *b) { g_sink = a + (int)b; }
PIN_FUNC(ConstSink);
void FeViewPassA(CFeViewRecord *rec);
void FeViewPassB(CFeViewRecord *rec);
void SetVSConstant4(int reg, const void *data)
{
    ConstSink(reg, data);
    g_fp();
}
// 0x3FE10 (dst in EAX, src in EDX)
struct SViewBlock { int d[0x174 / 4]; };
void CopyViewBlock(void *dst, const void *src)
{
    g_sinkP = dst;
    *(SViewBlock *)dst = *(const SViewBlock *)src;
    g_fp();
}

// 0x41480 (record in EBX) and 0x41EC0 (record in ESI)
// The 3D passes keep aligned locals (they use SSE vectors), which puts their callers in
// stack-alignment mode (dead push ecx/pop ecx).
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
void FeViewPassB(CFeViewRecord *rec)
{
    ALIGN_NEED();
    CVec4 aligned;
    aligned.v = _mm_setzero_ps();
    g_fp();
    g_sink = (int)rec;
    g_fp();
    g_sink += rec->m_2C;
    g_sinkP = &aligned;
}

// 0x2F330 BeginView (radialblur TU): this=EAX, view=ECX.
static int g_beginSink;
void CGraphicsManager::BeginView(int view)
{
    g_sink = (int)this;
    g_beginSink <<= view;
    g_fp();
}
// 0x40660: block=EDX, gm pushed (ret 4), ECX unused.
void __fastcall UpdateViewBlock(int unused, void *block, CGraphicsManager *gm)
{
    CONV_STACK(gm);
    g_sinkP = gm;
    g_sinkP = block;
    g_fp();
}
PIN_FUNC(UpdateViewBlock);

SWaterView g_views[2];
CMatrix g_mats[4];

// The game's caller (0x1AE340) is an aligned context: a provider of four aligned callees (R7b).
static __declspec(noinline) void DrawPassesAligned()
{
    ALIGN_PROVIDER();
    FeViewDrawPasses(g_feViewRecord);
}

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{

    RestoreBackBuffer(&g_graphicsManager);
    SetViewTransforms(&g_views[i]);
    SetViewTransforms(&g_views[1]);
    NormaliseLook(&g_mats[i]);
    NormaliseLook(&g_mats[1]);
    DrawPassesAligned();
    g_graphicsManager.RenderWater(i);
    g_graphicsManager.ReflectView(g_sink * 0.5f);
}
