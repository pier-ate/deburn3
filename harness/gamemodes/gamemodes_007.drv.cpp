// Harness driver for src/gamemodes/gamemodes_007.cpp.
#define HAVE_RESETFORRACE
#define NEED_GETQUERYVALUE
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#define NEED_BOTHKINDZERO_B
#include "gamemodes/moderules.standins.h"
#include "common/conv.h"
#include "common/pin.h"
#include "gamemodes/modes007.h"
#include "gamemodes/racestats.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "gamemodes/modec.h"
#include "race/playerflow.h"
#include "vehicle/netsnapshot.h"
#include "audio/soundmgr.h"
#include "game/savegame.h"

// Raw storage for the polymorphic g_playerFlows.
extern "C" char g_playerFlowsStorage[0xC50 * 2];
char g_playerFlowsStorage[0xC50 * 2];
#pragma comment(linker, "/alternatename:?g_playerFlows@@3PAUCPlayerFlow@@A=_g_playerFlowsStorage")

static int g_sink9;
void CStateMachine::Notify(int a, int b) { g_sink9 = a + b; }
CRaceObj g_race;
CRaceState g_raceState;                 // 0x0073A184
CCarEntity *g_playerCar;
bool g_4D538C, g_752D80;
void *volatile harness_escape[] = { &g_race, &g_raceState, &g_4D538C, &g_752D80, &g_60EA24 };

static void (*volatile g_fp)();
static int g_sink;

// 0x197750 stand-in: result=EAX, progress on the stack, ret 4.
const CRaceResult *volatile g_lastResult;
void __stdcall SetRaceResult(const CRaceResult *result, CRaceProgress *progress)
{
    CONV_STACK(progress);
    g_lastResult = result;
    g_fp();
    if (g_lastResult)
        ((char *)progress)[0x11F] = 1;
}

// 0x197920 stand-in: progress=ECX, arg=EDX.
void __fastcall Func_197920(CRaceProgress *progress, int arg)
{
    g_sink = (int)progress + arg;
    g_fp();
}

CSnapSession *g_session;
SGameOptions g_options;
float g_audio3EBFD0;
int g_60EA24;

// 0x197840: progress=ESI.
void Func_197840(CRaceProgress *progress)
{
    g_fp();
    g_sink = progress->kind;
    g_fp();
    g_sink += progress->rank;
}

// 0x18E050: this=EAX, reason on the stack, ret 4.
void CRacer::Retire(int reason)
{
    CONV_STACK(reason);
    g_sink = (int)this;
    g_fp();
    g_sink = reason;
}

// 0x242E0: this=ECX, ret 8.
void CGameMode::RecordGoals(const CRaceEvent *event, CRacer *racer)
{
    CONV_STACK(event);
    CONV_STACK(racer);
    g_sink = (int)event + (int)racer;
    g_fp();
}

// 0x279C0 (this=EDX), 0x27A60 (this=EDX, returns AL), 0x27920 (this=ESI): shaped like the real bodies.
void CGameMode::ResetForRace() { g_fp(); g_sink = 27; }
static int g_sh;
void SModeSlot::Release()
{
    g_sink <<= g_sh;
    CRacer *r = &g_raceState.racerPool[player];
    *((char *)r + 0x245D) = 0;
    if (r->progress.out) {
        r->progress.out = false;
        g_60EA24 = 2;
    }
    g_audio3EBFD0 = 1.0f;
    armed = false;
    m_0f = false;
    target = 0;
    time = -1.0f;
}
bool SModeSlot::Check()
{
    g_sink <<= g_sh;
    CRacer *r = &g_raceState.racerPool[player];
    CRacer *t = *(CRacer **)((char *)r + 0x15A4);
    if (t && *((char *)t + 0x18FA) && !*((char *)r + 0x18FA) && !m_0f && t != target)
        return t->progress.opponent == 0;
    return false;
}
void SModeSlot::Activate()
{
    CRacer *r = &g_raceState.racerPool[player];
    g_sink = (int)r;
    g_fp();
    target = *(CRacer **)((char *)r + 0x15A4);
    g_fp();
    active = true;
}

PIN_FUNC(Func_197920);
typedef bool (CModeSlots::*PFN_RS)();
PIN_METHOD(CModeSlots, ResetSlots, PFN_RS);
PIN_METHOD(CModeSlots, ResetSlotsAndFlag, PFN_RS);
typedef void (C_vt_003A9048::*PFN_OnV20b)(CRacer *);
PIN_METHOD(C_vt_003A9048, OnV20, PFN_OnV20b);
typedef void (C_vt_003A9048::*PFN_ORE)(CRacer *, CRacer *);
PIN_METHOD(C_vt_003A9048, OnRaceEvent, PFN_ORE);
typedef void (C_vt_003A9170::*PFN_OnV20)(CRacer *);
PIN_METHOD(C_vt_003A9170, OnV20, PFN_OnV20);
typedef void (C_vt_003A9048::*PFN_OnV21)(CRacer *, int);
PIN_METHOD(C_vt_003A9048, OnV21, PFN_OnV21);

C_vt_003A9048 g_m1;
C_vt_003A9170 g_m2;
C_vt_003A9B18 g_m3;
C_vt_003A9D50 g_m4;
C_vt_003A9770 g_m5;
typedef bool (C_vt_003A9B18::*PFN_F26)();
PIN_METHOD(C_vt_003A9B18, Func_26CC0, PFN_F26);
CRaceResult g_result;

extern "C" __declspec(dllexport) void HarnessEntry(C_vt_003A9048 *a, C_vt_003A9170 *b, C_vt_003A9B18 *c,
                                                   C_vt_003A9D50 *d, CRacer *racer)
{
    a->OnRacerResult(racer, &g_result);
    g_sink += a->V10();
    g_sink += a->Slot13();
    g_sink += a->OnV53();
    a->OnV21(racer, g_sink);
    b->V06();
    g_sink += b->V09();
    g_sink += b->Slot13();
    b->ResetForRace();
    b->OnV20(racer);
    g_sink += c->V01();
    g_sink += d->V33(g_sink);
    d->ResetForRace();
    g_sink += c->Slot13();
    g_sink += c->V09();
    g_sink += c->Func_26CC0();
    C_vt_003A9770 *e = &g_m5;
    g_sink += e->Slot13();
    g_sink += a->V09();
    g_sink += a->V01();
    a->OnV20(racer);
    a->OnRaceEvent(racer, racer);
    g_sink += b->V33(g_sink);
}
