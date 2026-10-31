// Harness driver for src/ai/ai_018.cpp: call sites shaped like the originals.
#include "score/boostbar.h"
#include "score/boostfx.h"
#include "vehicle/carentity.h"
#include "core/matrix.h"
#include "common/align.h"

struct CFlameRacer
{
    char      pad0000[0x119C];
    CBoostBar bar;                      // +0x119C
    char      pad11F4[0x1901 - 0x11F4];
    bool      strongFlame;              // +0x1901
};

volatile float g_sink;
float g_audio4AE1FC;                    // 0x004AE1FC
float g_boostBarSizes[4];               // 0x003F72E4


// 0x18720a: xor eax,eax; mov al,[esi+0x1901]; lea ecx,[esi+0x119c]; push eax; lea eax,[esp+..]; call
extern "C" __declspec(dllexport) void HarnessEntry(CFlameRacer *r)
{
    CBoostFlame flame;
    r->bar.GetFlame(&flame, r->strongFlame);
    g_sink = flame.intensity + flame.colour.x;
}

// Stand-ins for globals and callees owned by other TUs.
CPlayerSlot g_playerSlots[8];           // 0x0064B380
float       g_boostFxA, g_boostFxB;     // 0x007397C0 / C4
CRaceState  g_raceState;
// g_playerFlows holds polymorphic objects: raw storage under the symbol.
extern "C" char g_playerFlowsStorage[0xC50 * 2];
char g_playerFlowsStorage[0xC50 * 2];
#pragma comment(linker, "/alternatename:?g_playerFlows@@3PAUCPlayerFlow@@A=_g_playerFlowsStorage")
// 0x36220 (this=ESI, bit=ECX): the matched body of src/render/render_007.cpp.
bool CPlayerFlow::TestFlag(int bit) const
{
    return (m_flags & ((unsigned __int64)1 << bit)) != 0;
}

CBoostFx   g_effectsManager[2];
// The game's Render call sites (CB3TwoPlayerSplitScreenStage::Render+0x5D: push 0x4d6340;
// mov eax, 0x73a1d0; mov ebx, 0x4d6200; CB3OnePlayerStage/CB3OnlineStage::Render: mov ebx, edi)
// pass the racers, the view camera and the boost effect block, all globals.
CRacer     g_racers[2];                 // 0x0073A1D0
CBoostView g_viewCamera;                // 0x004D6200
CBoostFx   g_boostEffectView;           // 0x004D6340
// The renderer also keeps the fx block's address in a global pointer (g_currentView2,
// render/water.cpp): an address escape, as in the game.
void *volatile g_escapeBoostFx[] = { &g_boostEffectView };
extern "C" __declspec(dllexport) void HarnessBoostFx(const CBoostView *view)
{
    ALIGN_PROVIDER();                   // the Render callers have `and esp,-8` frames (SetupBoostFx pads: sub esp,0xc)
    SetupBoostFx(&g_viewCamera, g_racers, &g_boostEffectView);
    SetupBoostFx(view, g_racers, &g_boostEffectView);
}

// 0x17A480 (Update) tail-calls UpdateEffects: this=ECX, racer=EAX.
extern "C" __declspec(dllexport) void HarnessUpdateFx(CFlameRacer *r)
{
    r->bar.UpdateEffects((CRacer *)r);
}
