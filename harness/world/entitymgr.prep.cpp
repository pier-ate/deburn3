// Callee stand-ins only RenderWorldView (0x1AE340) calls, batch p592_stand; the shared ones are in entitymgr.lobby.cpp. Each is
// shaped to the registers the original's call sites load (the pack lists them: convprobe per callee). Callees defined in the
// real src/world/entitymgr.cpp (RenderStreamLit, RenderStream, DrawDebugBuffer, RenderRaceCars, RenderStreamDecals) are not stood in.
// Only built with /DB3_PREPARE_CASE (python tools/harness.py <src + every harness/world/entitymgr.*.cpp> --flags
// "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL /DB3_PREPARE_CASE" --show): without it these would replace unresolved externs.
#include <xtl.h>
#include "world/entitymgr.h"
#include "app/appstate.h"
#include "app/racetask.h"
#include "game/b3game.h"
#include "render/graphicsmgr.h"
#include "render/viewrender.h"
#include "world/environment.h"
#include "world/worldstream.h"
#include "world/trafficsystem.h"
#include "fx/effectsmanager.h"
#include "fx/crashtags.h"
#include "world/eventmarkers.h"
#include "render/carshadow.h"
#include "core/conv.h"
#include "common/align.h"
#include "common/pin.h"

static void (*volatile g_pFp)();
static volatile int g_pA, g_pB, g_pC;

struct SBlurParams;
struct CB3RacePosition;
struct SBlurView;

// 0x19D100: this=ESI.
void CWorldStream::Link() { ALIGN_NEED(); g_pFp(); g_pA = (int)this; g_pFp(); g_pB = (int)this; }
// 0x3FA20: three pushed, ret 0xC.
void __stdcall RenderEnvCube(CGraphicsManager *gm, const CVec4 *pos, int view)
{
    ALIGN_NEED();
    CONV_STACK(gm); CONV_STACK(pos); CONV_STACK(view);
    g_pA = (int)gm + (int)pos + view;
    g_pFp();
}
PIN_FUNC(RenderEnvCube);
// 0x3D9E0: this=ESI, pass=EDI.
void CGraphicsManager::StartView(int pass)
{
    ALIGN_NEED();
    g_pB = pass;                // h13v: this order gives this=ESI, pass=EDI (was swapped)
    g_pFp();
    g_pA = (int)this;
    g_pFp();
    g_pB = pass;
    g_pA = (int)this;
    g_pFp();
    g_pA = (int)this;
}
// 0x17F770: this=ESI, view pushed, ret 4.
void CB3EffectsManager::Render(int view)
{
    CONV_STACK(view);
    g_pFp();
    g_pA = (int)this + view;
    g_pFp();
    g_pB = (int)this;
}
// 0x17F7E0: two pushed, ret 8.
void __stdcall CoronaFxDraw(CB3EffectsManager *fx, int view)
{
    ALIGN_NEED();
    CONV_STACK(fx); CONV_STACK(view);
    g_pA = (int)fx + view + 1;      // esc330: the `+ k`s below keep identical bodies apart (the linker folded
                                    // CoronaFxDraw/RenderTraffic/DrawBlobShadows/DrawRacePositions: tools/foldaudit.py)
    g_pFp();
}
PIN_FUNC(CoronaFxDraw);
// 0x1A4710: world and view pushed, ret 8.
void __stdcall RenderTraffic(CB3TrafficSystem *world, int view)
{
    ALIGN_NEED();
    CONV_STACK(world); CONV_STACK(view);
    g_pA = (int)world + view + 2;
    g_pFp();
}
PIN_FUNC(RenderTraffic);
// 0x19A580: two pushed, ret 8.
void __stdcall DrawBlobShadows(CCarShadowView *view, int index)
{
    ALIGN_NEED();
    CONV_STACK(view); CONV_STACK(index);
    g_pA = (int)view + index + 3;
    g_pFp();
}
PIN_FUNC(DrawBlobShadows);
// 0x18BF70: this=ESI, player pushed, ret 4.
void CEventMarkers::DrawMarkers(int player)
{
    ALIGN_NEED();
    CONV_STACK(player);
    // esc358: the game body opens with IsCrashMode (esc355) and only READS this (ESI is never written, so it
    // is not saved). h13v: the player stored after the calls gives the game's this=ESI.
    static volatile int s_this, s_player;
    g_game.IsCrashMode();
    s_this = (int)this;
    g_pFp();
    s_this = (int)this;
    s_player = player;
}
// 0x17E100: this pushed, ret 4.
void CB3CrashScore::Render() { CONV_STACK_THIS(); ALIGN_NEED(); g_pA = (int)this + 5; g_pFp(); }   // esc330: != DrawTrafficValues
// 0x18EA50: view=EAX, results pushed, ret 4. 0x18EE10: arg pushed, ret 4.
void __stdcall DrawRacePositions(CB3RacePosition *results, int view)
{
    ALIGN_NEED();
    CONV_STACK(results);
    g_pB = view;
    g_pFp();
    g_pA = (int)results;
}
void __stdcall DrawTrafficValues(void *arg) { ALIGN_NEED(); CONV_STACK(arg); g_pA = (int)arg; g_pFp(); }
PIN_FUNC(DrawTrafficValues);
// 0x13FB0: this=EDI.
void CAppState::DrawDebug()
{
    int v = g_pC;               // esc77: the later local takes ESI, `this` keeps EDI
    g_pFp();
    g_pA = (int)this;
    g_pC = v;
    g_pFp();
    g_pB = (int)this;
    g_pC = v;
}
// 0x459C0: player=EAX, params=EDI.
bool BlurSetup(int player, SBlurParams *p)
{
    // i8v: player is read once, before the first call, so only p stays live over it: player=EAX, p=EDI as in the game
    // (0x1AE340 120 -> 89). With both live over the call it was player=ESI, p in EAX.
    // m4p: v, live over the first call as well, takes ESI; without it p came in ECX.
    ALIGN_NEED();
    int v = g_pC;
    g_pA = player;
    g_pFp();
    g_pB = (int)p;
    g_pC = v;
    g_pFp();
    g_pC = (int)p + 4 + v;
    return g_pC != 0;
}
// 0x461C0: params=EAX. 0x474D0: params=EDI.
// esc330: + 6 / + 7 keep them apart from DrawSpeedBlur / CWorldStream::Link (folded before).
void DrawScreenBlur(const SBlurParams *p) { ALIGN_NEED(); g_pA = (int)p + 6; g_pFp(); }
// esc358 (reverted, neutral 233): reading p only (`p[0]`, `p[7]`) gives p=ESI, not the game's EDI.
void DrawScreenBlur2(const SBlurParams *p) { ALIGN_NEED(); int v = g_pC; g_pFp(); g_pB = (int)p; g_pC = v; g_pFp(); g_pA = (int)p; g_pC = v; }   // EDI (h13v; h18v: sinks swapped, folded with DrawDebug)
// 0x42AD0: record=EAX.
void DrawSpeedBlur(SBlurView *rec) { g_pA = (int)rec; g_pFp(); }
