// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/gamemodes/gamemodes_007.cpp.
#define HAVE_RESETFORRACE
#define HAVE_GM007_SLOTS
#define NEED_GETQUERYVALUE
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#define NEED_BOTHKINDZERO_B
#define OWN_g_slotCars            // (b6x) config/inobject_keep.txt
#include "core/inobject.h"
#include "gamemodes/moderules.standins.h"
extern const float g_k3A7964 = 30.0f;   // 0x003A7964 (rdataconst.h)
extern const float g_k3A7ED8 = 0.01f;   // 0x003A7ED8
extern const float g_k385A00;    // 0x00385A00
extern const float g_k395E88;    // 0x00395E88
extern const float g_k3A2D50 = 2.5f;    // 0x003A2D50
extern const float g_k3A5FF0 = 1800.0f; // 0x003A5FF0
#include "score/combo.h"
const SScoreEventInfo g_scoreEvents[SCOREEVENT_NONE] = { { 1, 25, 0, 0 } };     // 0x003A4B40 (src/core/gamedata.cpp); q11x: const now, the links without /FORCE need it
#include "audio/sfxplayer.standins.h"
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
#include "audio/sound3d.h"
#include "hud/hudplayer_min.h"
#include "debug/entitymgr.h"
#include "frontend/menuflow.h"
#include "render/graphicsmgr.h"
#include "game/input.h"
#include "hud/racestate.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "game/eventrequest.h"
#include "frontend/flow.h"
#include "frontend/C_vt_003AB4E8.h"
#include "app/racetask.h"
#include "score/boostbar.h"
#include "vehicle/vehiclemodel.h"
#include "ai/aiplanner.h"
#include <string.h>

// Raw storage for the polymorphic g_playerFlows.
extern "C" char g_playerFlowsStorage[0xC50 * 2];
char g_playerFlowsStorage[0xC50 * 2];
#pragma comment(linker, "/alternatename:?g_playerFlows@@3PAUCPlayerFlow@@A=_g_playerFlowsStorage")

static int g_sink9;
void CStateMachine::Notify(int a, int b) { g_sink9 = a + b; }
CB3Game g_game;
// esc329: re-escaped g_4D538C (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// g_60EA24 escaped again (esc316): it is g_raceClock.m_newRate (CRaceClock +0x24), a field of an address-taken object.
void *volatile harness_escape[] = { &g_timeStep, &g_game, &g_raceState, &g_752D80, &g_hudManager, g_slotCars, &g_60EA24, &g_4D538C };

static void (*volatile g_fp)();
static int g_sink;
static int g_sink2, g_sink3, g_sink4;
static int g_sink5, g_sink6;            // esc144: Func_111750's EBP/EDI locals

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

extern float g_audio3EBFD0;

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

// 0x242E0: this=ECX, ret 8. esc601: the stand-in reads `this` (the real body calls the virtual
// Slot44), so LTCG keeps it in ECX like the game (it had regs[-]: OnRaceEvent 0x278B0's this/b swap).
void CB3GameMode::RecordGoals(const CRaceEvent *event, CRacer *racer)
{
    CONV_STACK(event);
    CONV_STACK(racer);
    g_sink = g_sink << (int)this;
    g_fp();
    g_sink = (int)event + (int)racer;
}

// 0x279C0 (this=EDX), 0x27A60 (this=EDX, returns AL), 0x27920 (this=ESI): shaped like the real bodies.
void CB3GameMode::ResetForRace() { g_fp(); g_sink = 27; }
CB3HUDManager g_hudManager;
CRacerSlotRec g_slotCars[8];
// 0x53D20: state=EAX, this=EDI.
void CB3HUD::SetState(int s)
{
    g_sink = s;
    __asm xor esi, esi
    g_fp();
    *(int *)(pad + 4) = g_sink;
    *(int *)(pad + 8) = g_sink;
    g_fp();
    *(int *)(pad + 0xC) = *(int *)(pad + 4);
}

// Globals owned by other TUs.
CGraphicsManager g_graphicsManager;
__declspec(align(16)) char g_menuFlowStorage[0x4000];
#pragma comment(linker, "/ALTERNATENAME:?g_menuFlow@@3VCMenuFlow@@A=?g_menuFlowStorage@@3PADA")
// esc329: re-escaped g_752D81 (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape2[] = { &g_raceOver, &g_noFrontEndReturn, &g_worldTime, &g_onlineActivePlayer,
                                     g_onlinePlayers, g_playerCars, &g_game.crashSetup2P, &g_graphicsManager, g_menuFlowStorage, &g_752D81 };
static volatile float g_padv;

// 0x146E0: this and the id on the stack, arg=EDI, ret 0xC.
void CStateMachine::SetState(CgsID id, int arg)
{
    CONV_STACK_THIS();
    CONV_STACK(id);
    int t = g_sink2;
    g_fp();
    g_sink = arg;
    t += g_sink;
    g_fp();
    g_sink += arg;
    g_sink2 = t;
    g_sink = t + g_sink2;
}
// 0x2F480: this=ESI.
void CGraphicsManager::SetSplitViews()
{
    g_fp();
    g_sink = (int)this;
    g_fp();
    g_sink = m_trailPS;
}
// 0x21140
float CPad::Button19Press()
{
    g_sink = g_sink2 << (int)this;
    g_fp();
    return g_padv;
}
// 0x61FC0
void __stdcall Func_61FC0(const void *request)
{
    CONV_STACK(request);
    g_sink = (int)request;
    g_fp();
}
// 0x23CF0: racer=EAX.
void DetachNextPart(CRacer *racer) { g_sink = (int)racer; g_fp(); }
// 0x17A530 CBoostBar::Add: only named by BarSetFull's dead top-up arm (OnRacerResult 0x27250, f38p).
void CBoostBar::Add(float amount) { g_sink = (int)(m_fill + amount); g_fp(); }
// p79: callees of 0x27500 (shapes copied from gamemodes_013.drv.cpp).
// 0x1979E0 (real body shape): progress=EAX, other=ECX.
void ScoreMarkMet(CRaceProgress *progress, CRacer *other)
{
    if (progress->state != 3) {
        ((char *)progress)[0x55E + ((signed char *)other)[0x19BC]] = 1;
        *(int *)((char *)progress + 0x510 + ((signed char *)other)[0x19BC] * 4) = *(int *)((char *)progress + 0xC);
    }
}
// 0x197EA0: b=EAX, a=ECX (a is read first), returns AL.
bool Func_197EA0(CRacer *a, CRacer *b)
{
    g_sink = (int)b;
    g_sink += (int)a;
    g_fp();
    return g_sink != 0;
}
// 0x197D20: a=EAX, b=EBX, two stack arguments (caller pops), returns AL.
bool Func_197D20(CCarEntity *a, CCarEntity *b, int d, bool flag)
{
    CONV_STACK(d); CONV_STACK(flag);
    __asm xor esi, esi
    __asm xor edi, edi
    g_sink = (int)a;
    g_fp();
    g_sink = (int)b;
    g_fp();
    g_sink += (int)b;
    return g_sink != 0;
}
// 0x197BE0: flag=AL, a=ECX, b=EDI, d on the stack (caller pops), returns AL.
bool Func_197BE0(CCarEntity *a, bool flag, CCarEntity *b, int d)
{
    CONV_STACK(d);
    __asm xor esi, esi
    g_sink3 = (int)b + flag;
    g_sink = g_sink2 << (int)a;
    g_fp();
    g_sink += (int)b;
    return g_sink != 0;
}
// 0x10DCA0: two zeros in EDI/ESI, three stack arguments, ret 0xC.
void __stdcall Func_10DCA0(void *table, CSlotCar *car, int slot, int zeroB, int zeroA)
{
    CONV_STACK(table); CONV_STACK(car); CONV_STACK(slot);
    g_fp();
    g_sink = zeroA;
    g_sink2 = zeroB;
    g_fp();
    g_sink2 += zeroA;
    g_sink += zeroB;
}
// 0x125100: this=ESI, three stack arguments, ret 0xC.
void CSlotCar::Func_125100(int a, float b, void *c)
{
    CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    g_fp();
    g_sink = (int)this;
    g_fp();
    g_sink2 = (int)this;
}

// ---- p163_gm: 0x24BB0 ----
#define g_64B30C IN_OBJECT(g_world, 0x3c90c, bool *)  // 0x0064B30C
int g_3F7530[16] = { 100, 250, 500, 1000, 1250, 1500, 1750, 2000, 0, 0, 0, 0, 0, 0, 0, 0 };
// 0x198390: progress=EAX, clobbers like a call.
void ProgressReplayHook(CRaceProgress *p)
{
    g_sink = (int)p;
    g_fp();
}
// 0x26D30 C_vt_003A9D50::Func_26D30 is real source now (p555); the pin keeps its standard convention (this=ECX).
typedef void (C_vt_003A9D50::*PFN_F26D30)();
PIN_METHOD(C_vt_003A9D50, Func_26D30, PFN_F26D30);

// (q15x) src/score/score_004.cpp is a file of its own beside this one (<file>.score_004_src.cpp): its headers declare CVehicle again.

// ---- p5_gm stand-ins and globals ----
float g_boostBarSizes[4] = { 240.0f, 360.0f, 600.0f, 720.0f };
float g_boostEarningMult[4] = { 1.0f, 1.5f, 2.5f, 3.0f };
float g_boostRate[4] = { 36.0f, 36.0f, 36.0f, 36.0f };
float g_minBoostTime = 1.0f;
float g_boostEarnBase = 720.0f;
#define g_649B9E IN_OBJECT(g_world, 0x3b19e, char *)  // 0x00649B9E
// 0x17310 CB3Game::IsShowingReplay: this=EAX, ret AL (shape from hud_standins.h).
int (*volatile g_replayModeSlot)(void *mode);
bool CB3Game::IsShowingReplay()
{
    CLink *cur = current;
    if (!cur)
        return false;
    CB3GameMode *m = cur->mode;
    if (!m)
        return false;
    if (g_replayModeSlot(m) == 6)
        return true;
    if (g_replayModeSlot(m) == 3)
        return true;
    return false;
}
extern float g_3C84A8[];
extern int g_3C84B4[];
#define g_463B28 IN_OBJECT(g_eventRequest, 0x38, int *)  // 0x00463B28
CVec4 g_40ADF0;
CFeFade g_feFade;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_feFade };
// esc329: re-escaped g_752D30, g_40FC80, g_649B9E (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape3[] = { &g_752D31, &g_raceClock, &g_735524, g_boostBarSizes,
                                     g_boostEarningMult, g_boostRate, &g_minBoostTime, &g_boostEarnBase, &g_64B30C, &g_session, g_3F7530, g_3C84A8, g_3C84B4, &g_463B28, &g_40ADF0,
                                     g_feShowCars, &g_feFade.m_screen, (void *)&g_timeNow, &g_carMgr, &g_752D30, &g_40FC80, &g_649B9E };

// 0x1B4260: this in EBX, callee-pop (the real body)
CState *CStateMachine::FindState(CgsID id)
{
    for (const CStateEntry *e = m_table; e->m_id != 0; e++) {
        if (e->m_id == id)
            return reinterpret_cast<CState *>(reinterpret_cast<char *>(this) + e->m_offset);
    }
    return 0;
}
void CRaceClock::Update() { g_sink = 1 << (int)this; g_fp(); }
// 0x17BB0 (real body): this=EDX, out=EDI, player=AL.
void CInput::GetPads(CPad *out[kNumPads], char player)
{
    if (player < 0) {
        for (char i = 0; i < kNumPads; i++)
            out[i] = &pads[i];
        return;
    }
    if (m_b3b[player]) {
        memset(out, 0, sizeof(CPad *) * kNumPads);
        out[padOfPlayer[player]] = &pads[padOfPlayer[player]];
        return;
    }
    for (char i = 0; i < kNumPads; i++)
        out[i] = &pads[i];
    for (char p = 0; p < kNumPlayers; p++) {
        if (m_b3b[p])
            out[padOfPlayer[p]] = 0;
    }
}
// 0x18CB60: self=EAX, on=ECX (shaped like the real body: compares against a flag, then acts).
static bool g_modelOut;
void SetAIControlled(CB3AICar *self, bool on)
{
    g_sink = (int)self;
    g_sink2 = on;
    g_fp();
}
// 0x179760: this=EAX. Only referenced from the dead `on` arm of Release's SetAIControlled twin.
void CAIPlanner::Reset() { g_sink = (int)this; g_fp(); }
// 0x17ACE0: effect=EAX.
void Func_17ACE0(void *effect) { g_sink = (int)effect; g_fp(); }
// 0x111750: racer=EBX, mgr=ESI, other and zero on the stack, ret 8.
CSlotCar *__stdcall Func_111750(CCarMgr *mgr, CRacer *other, CRacer *racer, int zero)
{
    CONV_STACK(other); CONV_STACK(zero);
    // esc144: the game never writes EBX/ESI (racer/mgr direct) and keeps two values in EBP/EDI across calls.
    int a = g_sink5;
    int b = g_sink6;
    g_fp();
    g_sink = (int)racer;
    g_sink2 = (int)mgr;
    g_sink5 = a;
    g_fp();
    g_sink3 = (int)racer;
    g_sink4 = (int)mgr;
    g_sink6 = b + a;
    g_sink9 = (int)mgr;
    return (CSlotCar *)g_sink2;
}
// 0x27700 / 0x276C0 need no pin: CModeSlots's own virtual V02/V09 (esc56).
typedef void (C_vt_003A9170::*PFN_OnV21b)(CRacer *, CRacer *);
PIN_METHOD(C_vt_003A9170, OnV21, PFN_OnV21b);

PIN_FUNC(Func_197920);
// 0x27670 needs no pin: CModeSlots's own virtual V01 (p562).
// 0x278B0 needs no pin: CModeSlotsBase's own virtual V23 (esc680).

C_vt_003A9048 g_m1;
C_vt_003A9170 g_m2;
C_vt_003A9B18 g_m3;
C_vt_003A9D50 g_m4;
C_vt_003A9770 g_m5;
C_vt_003A99A8 g_m6;
typedef bool (C_vt_003A99A8::*PFN_OnV25)(int, CRacer *, CRacer *, CRacer *);
PIN_METHOD(C_vt_003A99A8, OnV25, PFN_OnV25);
typedef void (C_vt_003A9170::*PFN_F26C20)();
PIN_METHOD(C_vt_003A9170, Func_26C20, PFN_F26C20);
typedef bool (C_vt_003A9B18::*PFN_F26)();
PIN_METHOD(C_vt_003A9B18, Func_26CC0, PFN_F26);
CRaceResult g_result;


// esc20: the tiny slot bodies are virtual overrides. A qualified (direct) call keeps each one in
// the link; being virtual, it keeps its declared thiscall (R1).
static volatile int g_slotSink;
extern "C" __declspec(dllexport) void KeepSlots(CB3GameMode *m, C_vt_003A9048 *c48, C_vt_003A9170 *c170,
    C_vt_003A93E8 *e8, C_vt_003A9770 *c770, CModeSlots *sl, C_vt_003A99A8 *a8, CRacer *racer, CCarEntity *car)
{
    m->CB3GameMode::V22(g_slotSink);
    g_slotSink += m->CB3GameMode::V14();
    m->CB3GameMode::V31(racer, g_slotSink);
    g_slotSink += m->CB3GameMode::SlotActive(g_slotSink);
    g_slotSink += c48->C_vt_003A9048::V25(g_slotSink, car, car, g_slotSink);
    g_slotSink += (int)c48->C_vt_003A9048::GetBoostEarnScale();
    c170->C_vt_003A9170::V00();
    c170->C_vt_003A9170::V04();
    c170->C_vt_003A9170::V02();
    g_slotSink += c170->C_vt_003A9170::V08();
    g_slotSink += c170->C_vt_003A9170::V25(g_slotSink, car, car, g_slotSink);
    g_slotSink += c170->C_vt_003A9170::Slot63();
    g_slotSink += c170->C_vt_003A9170::V10();
    g_slotSink += e8->C_vt_003A93E8::V10();
    g_slotSink += c770->C_vt_003A9770::Slot11();
    sl->CModeSlots::V04();
    g_slotSink += a8->C_vt_003A99A8::V01();
}

extern "C" __declspec(dllexport) void HarnessEntry(C_vt_003A9048 *a, C_vt_003A9170 *b, C_vt_003A9B18 *c,
                                                   C_vt_003A9D50 *d, CRacer *racer, CCarEntity *car)
{
    a->OnRacerResult(racer, &g_result);
    g_sink += a->V10();
    g_sink += a->Slot13();
    g_sink += a->C_vt_003A9048::V53();
    a->C_vt_003A9048::V21(racer, g_sink);
    b->V06();
    g_sink += b->V09();
    g_sink += b->Slot13();
    b->ResetForRace();
    b->C_vt_003A9170::V20(car);
    g_sink += c->V01();
    c->C_vt_003A9B18::V67();
    g_sink += d->V33(g_sink);
    d->ResetForRace();
    g_sink += c->Slot13();
    g_sink += c->V09();
    g_sink += c->Func_26CC0();
    C_vt_003A9770 *e = &g_m5;
    g_sink += e->Slot13();
    g_sink += a->V09();
    g_sink += a->V01();
    a->C_vt_003A9048::V20(car);
    a->CModeSlotsBase::V23(racer, racer);
    g_sink += b->V33(g_sink);
    a->C_vt_003A9048::V26(racer);
    d->C_vt_003A9D50::V26(racer);
    d->C_vt_003A9D50::V02();
    a->V03();
    g_sink += b->V01();
    b->Func_26C20();
    C_vt_003A99A8 *f = &g_m6;
    f->C_vt_003A99A8::V23(racer, racer);
    g_sink += f->OnV25(g_sink, racer, racer, racer);
    f->C_vt_003A99A8::V29(racer);
    f->C_vt_003A99A8::V67();
    g_sink += f->C_vt_003A99A8::V33(g_sink);
    a->OnQuit();
    b->OnQuit();
    a->ResetForRace();
    a->Func_27700();
    ((CModeSlots *)a)->CModeSlots::V23(racer, racer);
    a->C_vt_003A9048::V23(racer, racer);
    b->OnV21(racer, racer);
    C_vt_003A99A8 *volatile fv = &g_m6;
    fv->V19(car);
}

// ---- p207_gm: callees of 0x24400 / 0x25500 ----
#define g_463C60 IN_OBJECT(g_eventRequest, 0x170, unsigned char *)  // 0x00463C60
void *volatile g_esc463C60[] = { &g_463C60 };   // the game sets the lap limit elsewhere
// 0x241A0 (real body shape): racer=EDX, tail call of slot 3.
void RefillBoost(CRacer *racer)
{
    CRacerSlotObject *object = g_racerSlots[racer->progress.slot].m_object;
    racer->progress.boost = 1.0f;
    object->OnBoostRefilled();
}
// 0x1714F0: value=EAX, carField=ECX, driver=ESI (used after calls).
void Func_1714F0(int value, void *carField, CRacer *driver)
{
    g_sink = value;
    g_sink2 = (int)carField;
    g_fp();
    g_sink3 = (int)driver;
    g_fp();
    g_sink3 += (int)driver;
}
// 0x1204C0: this=EAX, t=XMM0.
static float g_t1204;
void CVehicle::Func_1204C0(float t)
{
    g_sink = (int)this;
    g_t1204 = t;
    g_fp();                             // the game's 0x1204C0 calls out: not a leaf
}
void *volatile harness_escape4[] = { g_racerSlots, &g_463C60 };

// p79: 0x27500 is slot 25 of three other mode vtables as well, so it keeps its declared convention.
typedef bool (C_vt_003A99A8::*PFN_Func_27500)(int, CRacer *, CRacer *, CRacer *);
PIN_METHOD(C_vt_003A99A8, Func_27500, PFN_Func_27500);

