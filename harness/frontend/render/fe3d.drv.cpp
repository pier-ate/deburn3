// Harness driver for src/frontend/render/fe3d.cpp.
#include "frontend/fe3d.h"
#include "core/rdataconst.h"
extern const float g_k3A69D0 = 65535.0f;
extern const float g_k39922C = 0.875f;      // 0x0039922C (rdataconst.h)
#include "frontend/feicons.h"
#include <xtl.h>
#include "render/graphicsmgr.h"
#include "app/racetask.h"
#include "physics/physicsdebug.h"
#include "common/pin.h"
#include "common/align.h"
#include "cg1/twod.h"
#include "rw/rwcore.h"
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xmv.lib xboxkrnl.lib /FORCE:UNRESOLVED

struct CWidgetStub { char pad[0x20]; CSprite *sprite; char pad2[0x60 - 0x24]; float v60; float v64; };
CWidgetStub g_widgets[4];
float g_f[4];
CVec4 g_unitZ;  // g_unitX: defined in src/frontend/render/fe3d.cpp (tools/datadefs.py)  // g_unitY: defined in src/frontend/render/fe3d.cpp (tools/datadefs.py)
CVec4 g_feWhite;
int g_localOwnerId;
CLock g_scratchLock;
CGlobeMesh *g_globeMesh;
CFeSpriteDef g_sprites[2];
// The 2D batch flush DrawGlobe expands at its tail (stand-ins as harness/render/C_vt_003AB368.strip.cpp).
unsigned char g_d3dDirtyFlags;          // 0x0035D6A8
unsigned g_d3dVSConstShadow[8];         // 0x003609D8
unsigned g_2dVSConst[8];                // 0x004A1AE0
int g_2dPrimTable[8][3];                // 0x003A7C28
int g_2dPrim;                           // 0x004A1AD0
struct C2DVertex { CVec2 pos, uv; unsigned colour, pad14; };
C2DVertex g_2dVerts[256];               // 0x00752F78
// 0x34F9A0 (reg=ECX, data=EDX, count on the stack, ret 4)
static void (*volatile g_fpVS)();
static volatile int g_sinkVS;
void __fastcall D3D_SetVSConstNotInlineFast(int reg, const void *data, int count)
{
    g_sinkVS = reg + (int)data + count;
    g_fpVS();
}
PIN_FUNC(D3D_SetVSConstNotInlineFast);
// Both are addressed from other TUs in the final link, so a store through the sprite pointer may alias them.
void *volatile g_fe3dEsc[] = { &g_localOwnerId, &g_scratchLock, &g_d3dDirtyFlags, g_d3dVSConstShadow, g_2dVSConst,
                               g_2dPrimTable, g_2dVerts };
// DrawGlobe (0xF31E0) is the real body in src/frontend/render/fe3d.cpp; its externals:
bool g_2dState8F;                       // 0x004A1B98
unsigned int g_2dBatchCount;            // 0x004A1B9C
extern "C" {
RwUInt32 g_rwXbRenderState[168];        // 0x0075D4A0
RwUInt32 g_rwXbRenderStateDirty[168];   // 0x0075DB80
RwUInt32 g_rwXbRenderStateList[168];    // 0x0075DE20
RwInt32  g_rwXbRenderStateNumDirty;     // 0x0075DB60
}
void *g_fe_4645B0, *g_fe_4645B4, *g_fe_4645BC, *g_fe_4645C0;
unsigned char g_fe_4A1D2B, g_fe_4A1D2C;
unsigned g_rsDefault93;                 // 0x004D6B34
float g_debugQuadAlpha;                 // 0x004A1D34
CVec4 g_feColourSelected;               // 0x00557890
static void (*volatile g_fp0)();
// k1b: a sink of its own each, or the linker folds the five identical bodies into one address (tools/foldaudit.py)
static volatile int g_sinkFlush, g_sinkEnd, g_sinkPresent, g_sinkBegin, g_sinkReset;
__declspec(noinline) void Flush2D() { g_sinkFlush = 0; g_fp0(); }           // 0x1C69C0
__declspec(noinline) void HudEndBatch() { g_sinkEnd = 0; g_fp0(); }         // 0x1C6F30
__declspec(noinline) void Present2D() { g_sinkPresent = 0; g_fp0(); }       // 0x1C6B30
__declspec(noinline) void BeginDebugDraw() { g_sinkBegin = 0; g_fp0(); }    // 0x43920
__declspec(noinline) void ResetAlphaBlend() { g_sinkReset = 0; g_fp0(); }   // 0x43B80
static CFeSpriteDef *volatile g_globeSpr;
static void *volatile g_globeCtx;
// j1b: an aligned provider, as in the whole-program link: DrawGlobeBackdrop then pops Rotation's argument before the
// first TransformPoint call (0xF5D50 102 -> 18; the link gave 20).
static __declspec(noinline) void CallGlobe() { ALIGN_PROVIDER(); DrawGlobe(g_globeSpr, g_globeCtx); }

// 0x18BB0 (game/locks.cpp), this=ECX id=EDX.
int CLock::TryAcquire(int id)
{
    if (owner >= 0 && owner != id)
        return 0;
    if (busy != 0)
        return 0;
    busy = -1;
    return value;
}

static void (*volatile g_fp)();
static volatile int g_sink;
char g_viewStorage[0x100];
CViewCamera *g_currentView = (CViewCamera *)g_viewStorage;
CGraphicsManager g_graphicsManager;
// 0x43BF0 BindShadowTexture: texture=EAX. In the game it is a leaf that writes RW stage-state globals and
// touches no XMM register, so its callers keep floats in XMM across the call (0xF5D50 keeps 500/z in XMM0).
void *g_bstTexture;
unsigned char g_bstTextured;
__declspec(noinline) void BindShadowTexture(void *texture)
{
    if (texture) {
        g_bstTexture = texture;
        g_bstTextured = 1;
        return;
    }
    g_bstTexture = 0;
    g_bstTextured = 0;
}
// 0x1D7D50 RW draw (cdecl, outside LTCG)
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size)
{
    g_sink = mode + b + a + size;
    g_fp();
}
PIN_FUNC(RwXbDrawWithState);
static CVec4 *volatile g_quadArg;
static __declspec(noinline) void CallQuads() { DrawGlobeQuads(g_quadArg); }
void *g_fe_4645C4;                      // 0x004645C4
// DrawGlobeBackdrop (0xF5D50) has one call site, in DrawGlobe (0xF58EC: where=EDI, colour and angle pushed):
// the driver doesn't call it, so the linker specialises it for that call.

extern "C" __declspec(dllexport) void HarnessEntry(int i, float x, int e)
{
    // 0xC6817: push edx; push 10.0f; mov esi,[ebx+0x20]; call
    CWidgetStub *w = &g_widgets[i];
    w->sprite->SetAngles(10.0f, w->v64);
    w->sprite->SetScale(1.0f, *(float *)&e);
    g_widgets[1].sprite->SetAngles(x, g_f[1]);
    g_widgets[1].sprite->SetScale(x, g_f[2]);
    // 0xC5B4F: call; mov [ebx+0x20], eax
    *(bool *)&g_widgets[2].pad[0x20] = InitGlobeSprite(&g_sprites[0]);
    g_widgets[3].v60 = InitGlobeSprite(&g_sprites[1]);
    CallQuads();
    CallGlobe();
}

// Inlining budget (esc9, ltcg-matching.md "Inlining budget"): the game calls TransformPoint out of line in 0xF3000;
// the full program exhausts the LTCG inliner budget, this small harness does not.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
