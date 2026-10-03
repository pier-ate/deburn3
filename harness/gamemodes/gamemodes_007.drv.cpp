// Harness driver for src/gamemodes/gamemodes_007.cpp.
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
void *volatile harness_escape[] = { &g_race, &g_raceState, &g_4D538C, &g_752D80 };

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

// 0x26CC0 stand-in: this=ECX, returns AL.
bool C_vt_003A9B18::Func_26CC0()
{
    g_sink = g_sink << (int)this;
    g_fp();
    return g_sink != 0;
}

PIN_FUNC(Func_197920);
typedef void (C_vt_003A9170::*PFN_OnV20)(CRacer *);
PIN_METHOD(C_vt_003A9170, OnV20, PFN_OnV20);
typedef void (C_vt_003A9048::*PFN_OnV21)(CRacer *, int);
PIN_METHOD(C_vt_003A9048, OnV21, PFN_OnV21);

C_vt_003A9048 g_m1;
C_vt_003A9170 g_m2;
C_vt_003A9B18 g_m3;
C_vt_003A9D50 g_m4;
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
}
