// Callees of CB3World::Update (0x1AA720) with the game's conventions (h13v; they were undefined externals, which
// LTCG calls with the default conventions: every register set-up in the caller differed).
#include <xtl.h>
#include "debug/entitymgr.h"
#include "ai/aiavoidance.h"
#include "assets/idlist.h"
#include "game/raceobj.h"
#include "physics/corona.h"
#include "race/flowrecord.h"
#include "vehicle/raceresults.h"
#include "world/worldenv.h"
#include "core/conv.h"

struct CRetireView;
static void (*volatile g_ucFp)();
static volatile int g_uc[16];
static volatile int g_ucSaveA, g_ucSaveB;

// this = ESI: used twice after a call, never written, each time as a plain store (`p + n` gives EAX).
#define USE_ESI(p, n)                            \
    static volatile int s##n##a, s##n##b;        \
    g_ucFp();                                    \
    s##n##a = (int)(p);                          \
    g_ucFp();                                    \
    s##n##b = (int)(p)

void TrafficUpdate_1A20F0(void *traffic)                    // 0x1A20F0 (EBX)
{
    g_uc[0] = (int)traffic;
    int a = g_ucSaveA;
    int b = g_ucSaveB;
    g_ucFp();
    g_ucSaveA = a + b;
    g_ucSaveB = a - b;
    g_ucFp();
    g_uc[0] = (int)traffic;
    g_ucSaveA = a;
    g_ucSaveB = b;
}
void CB3GameData::Update() { USE_ESI(this, 3); }            // 0x18BC90 (ESI)
void CB3EffectsManager::EndUpdate() { USE_ESI(this, 4); }   // 0x17F290 (ESI)
void CB3EffectsManager::Func_17F360() { USE_ESI(this, 5); } // 0x17F360 (ESI)
void SFxCrashCarEx::UpdateEffects(CB3EffectsManager *fx)    // 0x1803C0 (ESI, manager on the stack)
{
    CONV_STACK(fx);
    USE_ESI(this, 6);
    g_uc[7] = (int)fx;
}
void FxCrashUpdate(CB3EffectsManager *fx, SFxCrashCar *car) // 0x180520 (EAX, ESI)
{
    g_uc[7] = (int)fx;
    USE_ESI(car, 8);
}
void CB3CrashAnalyser::Func_164FB0(float dt)                     // 0x164FB0 (EAX, dt on the stack)
{
    CONV_STACK(dt);
    g_uc[9] = (int)this;
    g_uc[10] = (int)dt;
    g_ucFp();
}
void RetireFinishedSlots(CRetireView *bank) { USE_ESI(bank, 11); }  // 0x111850 (ESI)
void __stdcall FxUpdate_1839E0(CB3EffectsManager *fx)       // 0x1839E0
{
    CONV_STACK(fx);
    g_uc[12] = (int)fx;
    g_ucFp();
}
void FxContactsAddAll() { g_uc[13] = 1; g_ucFp(); }         // 0x17AAC0
void __stdcall UpdateRaceResults(CRaceResults *r)           // 0x18E890
{
    CONV_STACK(r);
    g_uc[14] = (int)r;
    g_ucFp();
}
void __stdcall EntityBankUpdate_110AF0(void *bank, float dt)    // 0x110AF0 (bank, dt on the stack)
{
    CONV_STACK(bank);
    CONV_STACK(dt);
    g_ucFp();
    g_uc[15] = (int)bank + (int)dt;
    g_ucFp();
}
