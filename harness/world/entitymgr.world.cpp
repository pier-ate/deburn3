// Stand-ins and data for CB3World::Construct (0x1A9C50, the world/entity reset), batch p466_dbg.
#include <xtl.h>
#include "world/entitymgr.h"
#include "app/racetask.h"
#include "game/memoryblock.h"
#include "world/worldstream.h"
#include "world/trafficsystem.h"
#include "world/eventdata.h"
#include "race/flowrecord.h"
#include "ai/aiavoidance.h"
#include "vehicle/vehiclemodel.h"
#include "fx/effectsmanager.h"
#include "render/flare.h"
#include "hud/hudwidget.h"
#include "core/conv.h"
#include "common/pin.h"
#include "common/align.h"

static void (*volatile g_wdFp)();
static volatile int g_wdA, g_wdB, g_wdC;
static volatile int g_wdD, g_wdE, g_wdF;      // esc330: distinct sinks for otherwise identical stand-ins

struct CVehicleBank;

// ---- data ----
CB3EffectsManager g_effectsManager;                         // 0x005A9A00
CB3HUDManager g_hudManager;                             // 0x0054F900
D3DVertexBuffer *g_effectVB;                   // 0x004A1CF8 (these and g_effectTarget: render/skydome.cpp)
int g_skyDomeUpperIndexData;                           // 0x004A1CFC
int g_skyDomeLowerIndexData;                          // 0x004A1D00
D3DSurface *g_effectTarget;                    // 0x004A1D04
char g_skyDomeUpperIndices[2688];                       // 0x0045BC18 (pb2: these four are render/skydome.cpp's)
char g_skyDomeLowerIndices[2688];                       // 0x0045C698
int g_skyDomeIndexCount;                           // 0x0045D120
int g_45D124;                           // 0x0045D124

// ---- callees ----
// 0x19C6E0: this=EAX.
void CWorldStream::Reset() { m_curA = 0; g_wdFp(); }
// 0x1A10E0: this=ESI.
// esc330: distinct sinks keep identical bodies apart (ResetAll/ResetAIDriver/Construct and Func_110280/ResetModelState
// were each folded to one address: tools/foldaudit.py FOLD/CALL/icf, 0x1A9C50). Not `+ k`: `g_wdB = (int)this + 1`
// in ResetAll changed 0x1A9C50's own code (221 -> 299/325, frame 0x24 -> 0x14); a sink address changes nothing else.
void CB3TrafficSystem::ResetAll() { g_wdFp(); g_wdA = (int)this; g_wdFp(); g_wdD = (int)this; }
// 0x18BB0 (game/memorymanager.cpp): this=ECX id=EDX.
int CMemoryBlock::TryAcquire(int id)
{
    if (mode >= 0 && mode != id)
        return 0;
    if (busy != 0)
        return 0;
    busy = -1;
    return address;
}
// 0x110280 (ret 4).
void __stdcall ResetVehicleBank(CVehicleBank *bank) { CONV_STACK(bank); g_wdF = (int)bank; g_wdFp(); }   // esc358: game bank on the stack, ret 4
// 0x18B150: this=EAX.
void CB3GameData::Reset() { m_index = 0; g_wdFp(); }
// 0x163E70: this=ECX.
void CB3CrashAnalyser::Setup() { g_wdA <<= (int)this; g_wdFp(); }
// 0x1705F0: self=ESI.
void ResetAIDriver(CB3AICar *self, int) { g_wdFp(); g_wdA = (int)self; g_wdFp(); g_wdE = (int)self; }
// 0x18D020: self=EAX.
void ResetModelState(CB3AICar *self) { g_wdA = (int)self; g_wdFp(); }
// 0x32020 (cdecl).
void BuildSkyDome(int pass) { g_wdA = pass; g_wdFp(); }
PIN_FUNC(BuildSkyDome);
// 0x32CA0.
void InitFlareQuad() { g_wdFp(); g_wdB = 1; }
// 0x17E8A0: this=EBX.
// esc366: the RULES esc328 EBX form (two locals live across the calls take ESI/EDI; this used before the first
// call and after); the old form had this=ESI
void CB3EffectsManager::Construct()
{
    g_wdB = (int)this;
    int a = g_wdC;
    int b = g_wdE;
    g_wdFp();
    g_wdC = a + b;
    g_wdE = a - b;
    g_wdFp();
    g_wdA = (int)this;
    g_wdC = a;
    g_wdE = b;
}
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
