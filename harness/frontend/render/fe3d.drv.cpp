// Harness driver for src/frontend/render/fe3d.cpp.
#include "core/inobject.h"
#include "frontend/fe3d.h"
#include "core/rdataconst.h"
#include "gamemodes/memorymanagerxbox.h"
#include "frontend/fefade.h"
extern const float g_k3A69D0 = 65535.0f;    // cg1/input/pad.cpp
extern const float g_k39922C;      // 0x0039922C (rdataconst.h)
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
__declspec(align(16)) char g_statusTableStorage[0x9F8];   // 0x003F9CC0 (tools/partmember.py)
#pragma comment(linker, "/alternatename:?g_memoryManager@@3UCB3MemoryManagerXBox@@A=?g_statusTableStorage@@3PADA")
void *volatile harness_escape_g_statusTable[] = { &g_memoryManager };
CFeSpriteDef g_sprites[2];
// The 2D batch flush DrawGlobe expands at its tail (stand-ins as harness/render/hudboostbar.strip.cpp).
unsigned g_2dVSConst[8];                // 0x004A1AE0
extern const int g_2dPrimTable[10][3] = { // 0x003A7C28 (the values of batch2d.cpp)
    { 8, 7424, 4 }, { 8, 7424, 2 }, { 6, 7424, 4 }, { 6, 7425, 4 }, { 6, 7424, 2 }, { 6, 7425, 2 }, { 5, 7424, 4 },
    { 5, 7425, 4 }, { 5, 7424, 2 }, { 5, 7425, 2 },
};
int g_2dPrim;                           // 0x004A1AD0
struct C2DVertex { CVec2 pos, uv; unsigned colour, pad14; };
C2DVertex g_2dVerts[256];               // 0x00752F78
// (b4x) SetVertexShaderConstantNotInline and 0x34F9A0 come from d3d8ltcg.lib.
// Both are addressed from other TUs in the final link, so a store through the sprite pointer may alias them.
void *volatile g_fe3dEsc[] = { &g_memoryManager.mode, &g_memoryManager.m_globeData, g_2dVSConst,
                               (void *)g_2dPrimTable, g_2dVerts };
// DrawGlobe (0xF31E0) is the real body in src/frontend/render/fe3d.cpp; its externals:
bool g_2dZTest;                       // 0x004A1B98
unsigned int g_2dBatchCount;            // 0x004A1B9C
extern "C" {
RwUInt32 g_rwXbRenderState[168];        // 0x0075D4A0
RwUInt32 g_rwXbRenderStateDirty[168];   // 0x0075DB80
RwUInt32 g_rwXbRenderStateList[168];    // 0x0075DE20
RwInt32  g_rwXbRenderStateNumDirty;     // 0x0075DB60
}
#define g_europeTexture IN_OBJECT(g_carSlots, 0x5a8, void **)  // 0x004645C0
#define g_farEastTexture IN_OBJECT(g_carSlots, 0x5a4, void **)  // 0x004645BC
#define g_usaTexture IN_OBJECT(g_carSlots, 0x59c, void **)  // 0x004645B4
#define g_worldMapTexture IN_OBJECT(g_carSlots, 0x598, void **)  // 0x004645B0
unsigned char g_globeGridPass;  unsigned char g_globeTexturedPass;     // render/shadow.cpp's
float g_debugQuadAlpha;                 // 0x004A1D34
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
static void (*volatile g_fp0)();
// k1b: a sink of its own each, or the linker folds the five identical bodies into one address (tools/foldaudit.py)
static volatile int g_sinkFlush, g_sinkEnd, g_sinkPresent, g_sinkBegin, g_sinkReset;
__declspec(noinline) void Flush2D() { g_sinkFlush = 0; g_fp0(); }           // 0x1C69C0
__declspec(noinline) void HudEndBatch() { g_sinkEnd = 0; g_fp0(); }         // 0x1C6F30
__declspec(noinline) void Set2DRenderStates() { g_sinkPresent = 0; g_fp0(); }       // 0x1C6B30
__declspec(noinline) void BeginSimpleDraw() { g_sinkBegin = 0; g_fp0(); }    // 0x43920
__declspec(noinline) void ResetAlphaBlend() { g_sinkReset = 0; g_fp0(); }   // 0x43B80
static CFeSpriteDef *volatile g_globeSpr;
static void *volatile g_globeCtx;
// j1b: an aligned provider, as in the whole-program link: DrawGlobeBackdrop then pops Rotation's argument before the
// first TransformPoint call (0xF5D50 102 -> 18; the link gave 20).
static __declspec(noinline) void CallGlobe() { ALIGN_PROVIDER(); DrawGlobe(g_globeSpr, g_globeCtx); }

// 0x18BB0 (game/memorymanager.cpp), this=ECX id=EDX.
int CMemoryBlock::TryAcquire(int id)
{
    if (mode >= 0 && mode != id)
        return 0;
    if (busy != 0)
        return 0;
    busy = -1;
    return address;
}

static void (*volatile g_fp)();
static volatile int g_sink;
char g_viewStorage[0x100];
CGraphicsManager g_graphicsManager;
// 0x43BF0 BindDrawTexture: texture=EAX. In the game it is a leaf that writes RW stage-state globals and
// touches no XMM register, so its callers keep floats in XMM across the call (0xF5D50 keeps 500/z in XMM0).
// n2x: the real body (src/render/shadow.cpp), with RenderWare's stage caches left undefined (opaque): behind the short
// stand-in that wrote two globals of its own, DrawGlobe kept the 1 of its next render states in EAX (0xF3665): 100 -> 0.
// The real BeginSimpleDraw / ResetAlphaBlend too: 8.
void *g_bstTexture;                     // n2x: unused; without these two symbols the reloads at 0xF49B7 come in another order (14).
unsigned char g_bstTextured;            // The whole-program link needs no such pad: DrawGlobe is 0 there.
extern unsigned char g_texturedFlag;
extern void *g_rwBoundTexture;
__declspec(noinline) void BindDrawTexture(void *texture)
{
    if (texture) {
        g_rwBoundTexture = texture;
        RwXbSetStageState(0, 0, 1);
        RwXbSetStageState(0, 1, 1);
        RwXbSetStageState(0, 0xC, 4);
        RwXbSetStageState(0, 0x10, 4);
        g_texturedFlag = 1;
        return;
    }
    g_rwBoundTexture = 0;
    RwXbSetStageState(0, 0xC, 2);
    RwXbSetStageState(0, 0x10, 2);
    g_texturedFlag = 0;
}
unsigned char g_texturedFlag;           // 0x004A1D2A
void *g_rwBoundTexture;                 // 0x0075DB70
// 0x1D7D50 RW draw (cdecl, outside LTCG)
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size)
{
    g_sink = mode + b + a + size;
    g_fp();
}
PIN_FUNC(RwXbDrawWithState);
#define g_globeHaloTexture IN_OBJECT(g_carSlots, 0x5ac, void **)  // 0x004645C4
// DrawGlobeBackdrop (0xF5D50) has one call site, in DrawGlobe (0xF58EC: where=EDI, colour and angle pushed):
// the driver doesn't call it, so the linker specialises it for that call. The same for DrawGlobeQuads (0xF59B0; its call
// is at 0xF35C2, m63x / m68x).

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
    CallGlobe();
}

// Inlining budget (esc9, ltcg-matching.md "Inlining budget"): the game calls TransformPoint out of line in 0xF3000;
// the full program exhausts the LTCG inliner budget, this small harness does not.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
