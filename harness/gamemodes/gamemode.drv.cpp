// HARNESS-LINK: /FORCE:UNRESOLVED
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#define NEED_GETQUERYVALUE
#define HAVE_RESETFORRACE
#define HAVE_SLOT60
// Harness driver for src/gamemodes/gamemode.cpp. The targets are virtual (thiscall); the
// objects are constructed here so the vtables exist. Stand-ins for the base status table.
#include "common/conv.h"
#include "gamemodes/savestate.h"
#include "game/statustable.h"
#include "game/locks.h"
#include "core/maths.h"
#include "../game/statustable_vstubs.h"

// The real state-machine base (0x1B4170-0x1B42E0).
#include "../../src/cg1/fs/statemachine.cpp"
#include "core/conv.h"
#include "game/racers.h"
#include "gamemodes/gamemode.h"
#include "gamemodes/carparts.h"

static void (*volatile g_fp)();
static void (*volatile g_lib)(void *);
volatile int g_sink;
extern "C" void __stdcall XPhysicalFree(void *address) { g_lib(address); }
void *volatile harness_pin_free = (void *)&XPhysicalFree;

// game/locks.cpp: CLock::TryAcquire (this=ECX, id=EDX) and the base virtuals.
int CLock::TryAcquire(int id)
{
    if (owner >= 0 && owner != id)
        return 0;
    if (busy != 0)
        return 0;
    busy = -1;
    return value;
}
void CB3MemoryManager::Update() { if (m_modeHold > 0 && --m_modeHold == 0) mode = -1; }   // keeps ECX
int  CB3MemoryManager::AcquireBlock(int type, int index) { g_fp(); return m_globalText.size + type + index; }
void CB3MemoryManager::ReleaseBlock(int type, int index) { g_fp(); m_globalText.busy = type + index; }
int  CB3MemoryManager::GetBlockSize(int type) { g_fp(); return m_globalText.size + type; }

#include "gamemodes/saveflow.h"         // CB3MemCardMasterFSM
#include "core/inobject.h"
#include "game/raceobj.h"
#include "gamemodes/racestats.h"
#include "game/savegame.h"
#include "common/pin.h"
struct CB3MemoryManagerXBox : CB3MemoryManager
{
    virtual void Construct();
    virtual void Destruct();
    virtual void Update();
    virtual int  AcquireBlock(int type, int index);
    virtual void ReleaseBlock(int type, int index);
    virtual int  GetBlockSize(int type);
    int GetOwnerValue(int type, int index);
    CLock m_locks[6];
    void *m_buffers[3];
};

CB3MemCardMasterFSM g_saveFlowObj;
CB3MemoryManagerXBox g_status;                 // 0x003F9CC0

typedef int (CB3MemoryManagerXBox::*PFN_Owner)(int, int);
PFN_Owner volatile harness_pin_owner = &CB3MemoryManagerXBox::GetOwnerValue;

#pragma inline_depth(0)
float ClampTop(float x, float y) { return MinF(y, x); }
#pragma inline_depth()

extern "C" __declspec(dllexport) int HarnessEntry(CB3MemoryManager *t, int type, int index)
{
    if (!t) {
        g_sink = (int)ClampTop((float)type, (float)index);
        g_saveFlowObj.Init(0, 0, 0);
        return 0;
    }
    g_status.CB3MemoryManagerXBox::Construct();
    t->Update();
    t->ReleaseBlock(type, index);
    return t->AcquireBlock(type, index) + t->GetBlockSize(type) + g_status.GetOwnerValue(type, index);
}

// ---- the driver of gamemodes_003.cpp before the merge (tools/filemerge.py) ----
static int  g_det1, g_det2;
float       g_sink3;

// 0x12B280: this=ESI, car=EAX, three stack arguments, ret 0xC.
void CPartEffects::FlashPart(CCarEntity *car, int part, float intensity, float duration)
{
    CONV_STACK(part); CONV_STACK(intensity); CONV_STACK(duration);
    m_car = car;
    g_fp();
    m_a = m_b;
    m_c = m_a;
    g_sink3 = intensity + duration;
}

// 0x12AD60: this=EBX, car=EAX, four stack arguments, ret 0x10.
// (NOT yet reproduced: this lands in EDI/ESI here; see docs/research/wave4-gameplay.md.)
void CPartEffects::PlayEffect(CCarEntity *car, CgsID id, float intensity, float duration)
{
    CONV_STACK(id); CONV_STACK(intensity); CONV_STACK(duration);
    m_b = car;
    g_fp();
    __asm { xor esi, esi }              // uses ESI and EDI itself, so `this` is homed in EBX
    __asm { xor edi, edi }
    m_a = m_b;
    m_c = m_a;
    g_sink3 = intensity + duration;
}

// 0x125A50: car on the stack, part in ESI, ret 4.
void __stdcall DetachPart(CCarEntity *car, int part)
{
    CONV_STACK(car);
    g_fp();
    g_det1 = part;
    g_det2 = part + 1;
    g_fp();
    g_det1 += part;
}

void DetachNextPart(CRacer *racer);
void UpdateCarDamage();

// The game's sites (OnV25+0x89, OnRaceCarCollision+0x89) load the racer from a mode block: mov eax,[edi+0x13f4].
struct SDetachOwner { char pad[0x13F4]; CRacer *racer; };
static __declspec(noinline) void DetachFromOwner(SDetachOwner *owner)
{
    DetachNextPart(owner->racer);
    g_fp();
}
// The game has two such sites (OnV25 in gamemodes/crashmode, OnRaceCarCollision in gamemodes/onlinemode).
static __declspec(noinline) void DetachFromOwner2(SDetachOwner *owner)
{
    DetachNextPart(owner->racer);
    g_fp();
    g_det2 = 0;
}
extern "C" __declspec(dllexport) void HarnessEntry_gamemodes_003(SDetachOwner *owner)
{
    DetachFromOwner(owner);
    DetachFromOwner2(owner);
    UpdateCarDamage();
}

// ---- the driver of gamemodes_004.cpp before the merge (tools/filemerge.py) ----
void CRacerSlotObject::Update() {}
void CRacerSlotObject::Release() {}
void CRacerSlotObject::StartCrashing() {}
void CRacerSlotObject::OnBoostRefilled() { g_sink++; }
CRacerSlotObject g_slotObject;

extern "C" __declspec(dllexport) void HarnessEntry_gamemodes_004(CB3StageLogic *mode, CRacer *racer, CModeQuery *q)
{
    int v;
    mode->GetGameModeScore(0, q, &v);
    g_sink += v;
    // 0x25623 / 0x256DD: racer in EDX.
    ResetCarDamage(racer);
    ResetCarDamage(racer + 1);
}

// ---- the driver of gamemodes_005.cpp before the merge (tools/filemerge.py) ----
extern const float g_k3A7F34 = 10.0f;   // 0x003A7F34 (rdataconst.h)
void CLink::Reset() {}
void CLink::Start() {}
void CLink::Update() {}
void CLink::Render() {}
void CLink::Stop() {}
void CLink::IsFinished() {}
int  CLink::GetLapCount() { return 0; }
#define g_modeNoGoalsB IN_OBJECT(g_game, 0x2dbac, CB3StageLogic *)  // 0x004D4D4C
#define g_crashBattleLogic IN_OBJECT(g_game, 0x2dc5c, CB3StageLogic *)  // 0x004D4DFC
SProfileRecord *g_profile;              // 0x44CFBC
extern CRaceStats g_raceStats;
void *volatile harness_escape[] = { &g_profile, &g_raceStats, &g_raceState };

// 0x1B4A0 stand-in, shaped like the original: this=EAX, event=EDX, flag in BL (the remaining byte
// register; ECX is the body's temporary), no calls.
unsigned char g_statFlagA, g_statFlagB;
int g_statShift, g_statBits;
void CRaceStats::Record(const CRaceEvent *event, bool flag)
{
    g_statBits <<= g_statShift;         // ECX busy at entry (shift count): event=EDX, flag=BL
    if (event->progress.takenDownBy != g_raceState.racerPool)
        return;
    if (flag)
        counts[10]++;
    else
        counts[9]++;
    if (event->progress.lastHit.m_byTraffic && event->progress.lastHit.m_hitter) {
        counts[8]++;
        if (!flag)
            counts[1]++;
    }
    if (event->progress.lastHit.m_byRacer && !flag)
        counts[5]++;
    if (g_statFlagA)
        counts[7]++;
    if (g_statFlagB && !flag)
        counts[6]++;
}

// 0x1D2C0 stand-in, shaped like the original: set=EDX, goal=EDI (read at the start and the end),
// ESI and ECX as temporaries, result in AL.
int      g_goalTypes[kNumGoals];        // 0x0039FBB0
unsigned g_goalTargets[kNumGoals];      // 0x0039FC00
bool IsGoalMet(const CGoalSet *set, int goal)
{
    bool met = false;
    unsigned v = 0;
    switch (g_goalTypes[goal]) {
    case 0:
        v = set->values[5];
        if (g_raceStats.counts[13] > v)
            v = g_raceStats.counts[13];
        break;
    case 1:
        v = set->values[0];
        if (g_raceStats.counts[0] > v)
            v = g_raceStats.counts[0];
        break;
    case 2:
        v = set->values[3];
        if (g_raceStats.counts[3] > v)
            v = g_raceStats.counts[3];
        break;
    case 3:
        v = set->values[1];
        if (g_raceStats.counts[1] > v)
            v = g_raceStats.counts[1];
        break;
    case 4:
        v = set->values[2] + g_raceStats.counts[4] + g_raceStats.counts[6];
        break;
    }
    if ((int)v >= (int)g_goalTargets[goal])
        met = true;
    return met;
}

// 0x278BF / 0x29DFB: overrides that pass their own two stack arguments through.
class CModeCaller : public CB3StageLogic
{
public:
    // q31x: the slots every mode overrides are pure in the base
    virtual void Construct() {} virtual bool Prepare() { return true; } virtual void Update() {} virtual void UpdateCameras() {} virtual void Release() {} virtual void OnQuit() {}
    virtual int GetHUDType() { return 10; } virtual int GetTitleType() { return 13; } virtual void OnPostCrashReset(CCarEntity *) {} virtual void OnTakedown(CRacer *, CRacer *) {}
    virtual bool OnRaceCarCollision(int, CCarEntity *, CCarEntity *, int) { return false; }
    virtual bool IsCrashType();
    void Caller(const CRaceEvent *event, CRacer *racer)
    {
        RecordGoals(event, racer);
    }
};
bool CModeCaller::IsCrashType() { return false; }
CModeCaller g_modeCaller;
typedef void (CB3StageLogic::*PFN_RecordGoals)(const CRaceEvent *, CRacer *);
PIN_METHOD(CB3StageLogic, RecordGoals, PFN_RecordGoals);

extern "C" __declspec(dllexport) void HarnessEntry_gamemodes_005(CModeCaller *mode, const CRaceEvent *e, CRacer *r)
{
    mode->Caller(e, r);
    mode->OnWorldPrepared();
    g_sink += mode->AssignStartPositionIndex(g_sink);
}
