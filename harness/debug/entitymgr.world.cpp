// Stand-ins and data for CB3World::Construct (0x1A9C50, the world/entity reset), batch p466_dbg.
#include <xtl.h>
#include "debug/entitymgr.h"
#include "app/racetask.h"
#include "game/locks.h"
#include "world/worldstream.h"
#include "world/trafficnet.h"
#include "world/worldenv.h"
#include "race/flowrecord.h"
#include "ai/aiavoidance.h"
#include "vehicle/vehiclemodel.h"
#include "physics/corona.h"
#include "render/flare.h"
#include "hud/hudwidget.h"
#include "core/conv.h"
#include "common/pin.h"
#include "common/align.h"

static void (*volatile g_wdFp)();
static volatile int g_wdA, g_wdB, g_wdC;

struct CVehicleBank;

// ---- data ----
CLock g_snapBufferLock;                 // 0x003F9D24
CB3EffectsManager g_effectsManager;                         // 0x005A9A00
CB3HUDManager g_hudManager;                             // 0x0054F900
D3DVertexBuffer *g_effectVB;            // 0x004A1CF8
int g_effectDrawArg;                    // 0x004A1CFC
int g_effectDrawArg2;                   // 0x004A1D00
char g_45BC18[4];                       // 0x0045BC18
char g_45C698[4];                       // 0x0045C698
int g_45D120;                           // 0x0045D120
int g_45D124;                           // 0x0045D124

// ---- callees ----
// 0x19C6E0: this=EAX.
void CWorldStream::Reset() { m_curA = 0; g_wdFp(); }
// 0x1A10E0: this=ESI.
void CB3TrafficSystem::ResetAll() { g_wdFp(); g_wdA = (int)this; g_wdFp(); g_wdB = (int)this; }
// 0x18BB0 (game/locks.cpp): this=ECX id=EDX.
int CLock::TryAcquire(int id)
{
    if (owner >= 0 && owner != id)
        return 0;
    if (busy != 0)
        return 0;
    busy = -1;
    return value;
}
// 0x110280 (ret 4).
void __stdcall Func_110280(CVehicleBank *bank) { g_wdA = (int)bank; g_wdFp(); }
// 0x18B150: this=EAX.
void CB3GameData::Reset() { m_560 = 0; g_wdFp(); }
// 0x163E70: this=ECX.
void CFlowRecord::Setup() { g_wdA <<= (int)this; g_wdFp(); }
// 0x1705F0: self=ESI.
void ResetAIDriver(CB3AICar *self) { g_wdFp(); g_wdA = (int)self; g_wdFp(); g_wdB = (int)self; }
// 0x18D020: self=EAX.
void ResetModelState(CB3AICar *self) { g_wdA = (int)self; g_wdFp(); }
// 0x32020 (cdecl).
void BuildEffectDome(int pass) { g_wdA = pass; g_wdFp(); }
PIN_FUNC(BuildEffectDome);
// 0x34FAF0 (library).
D3DSurface *WINAPI D3DDevice_CreateSurface2(DWORD Width, DWORD Height, DWORD Usage, D3DFORMAT Format)
{
    g_wdA = Width + Height + Usage + Format;
    g_wdFp();
    return (D3DSurface *)g_wdA;
}
// 0x32CA0.
void InitFlareQuad() { g_wdFp(); g_wdB = 1; }
// 0x17E8A0: this=EBX.
void CB3EffectsManager::Construct() { g_wdFp(); g_wdA = (int)this; g_wdFp(); g_wdB = (int)this; }
// 0x526C0: this=EDI, realigns (and esp,-16).
void CB3HUDManager::Construct()
{
    ALIGN_NEED();
    int v = g_wdC;              // esc77: the later local takes ESI, `this` keeps EDI
    g_wdFp();
    g_wdA = (int)this;
    g_wdC = v;
    g_wdFp();
    g_wdB = (int)this;
    g_wdC = v;
}
