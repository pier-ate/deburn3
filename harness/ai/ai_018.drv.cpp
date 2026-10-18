// Harness driver for src/ai/ai_018.cpp: call sites shaped like the originals.
#include "score/boostbar.h"
#include "score/boostfx.h"
#include "vehicle/carentity.h"
#include "core/matrix.h"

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
CBoostView g_view[2];
extern "C" __declspec(dllexport) void HarnessBoostFx(CFlameRacer *r, int i)
{
    // 0x1A6DA: eax = racer, ebx = view, the fx block pushed
    SetupBoostFx(&g_view[i], (CRacer *)r, &g_effectsManager[i]);
    SetupBoostFx(&g_view[1], 0, &g_effectsManager[0]);
}

// 0x17A480 (Update) tail-calls UpdateEffects: this=ECX, racer=EAX.
extern "C" __declspec(dllexport) void HarnessUpdateFx(CFlameRacer *r)
{
    r->bar.UpdateEffects((CRacer *)r);
}
