// Harness driver for src/frontend/render/fe3d.cpp.
#include "frontend/fe3d.h"
#include "frontend/feicons.h"
#include <xtl.h>
#include "render/graphicsmgr.h"
#include "app/racetask.h"
#include "physics/physicsdebug.h"
#include "common/pin.h"
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xmv.lib xboxkrnl.lib /FORCE:UNRESOLVED

struct CWidgetStub { char pad[0x20]; CSprite *sprite; char pad2[0x60 - 0x24]; float v60; float v64; };
CWidgetStub g_widgets[4];
float g_f[4];
CVec4 g_unitZ;  // g_unitX: defined in src/frontend/render/fe3d.cpp (tools/datadefs.py)  // g_unitY: defined in src/frontend/render/fe3d.cpp (tools/datadefs.py)
CVec4 g_feWhite;
int g_localOwnerId;
CLock g_scratchLock;
CGlobeMesh *g_globeMesh;
void DrawGlobe(CFeSpriteDef *, void *) {}
CFeSpriteDef g_sprites[2];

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
// 0x43BF0 BindShadowTexture: texture=EAX (outside the module's LTCG view: opaque).
void BindShadowTexture(void *texture) { g_sink = (int)texture; g_fp(); }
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
// 0xF58EC: where=EDI, colour and angle pushed.
static volatile float g_backdropAngle;
static volatile unsigned g_backdropColour;
static __declspec(noinline) void CallBackdrop() { DrawGlobeBackdrop(g_quadArg, g_backdropColour, g_backdropAngle); }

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
    CallBackdrop();
}

// Inlining budget (esc9, ltcg-matching.md "Inlining budget"): the game calls TransformPoint out of line in 0xF3000;
// the full program exhausts the LTCG inliner budget, this small harness does not.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
