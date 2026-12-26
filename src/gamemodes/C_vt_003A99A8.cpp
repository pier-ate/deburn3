// C_vt_003A99A8: the game's source file of row 41 of config/xcu/header_profiles.csv. Part of gamemodes_007.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
// Game-mode rules: small per-mode overrides (config/tu_split.csv tu 39, 0x243D0-0x27CC0).
#define OWN_g_slotCars            // (b6x) config/inobject_keep.txt
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"

const float krStartCountdown = 4.5f;

#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/inobject.h"
#include "gamemodes/modes007.h"
#include "core/rdataconst.h"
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
#include "score/combo.h"
#include "score/scoreprogress.h"
#include "vehicle/vehiclemodel.h"
#include "ai/aidriver.h"
#include "game/gameobj.h"
#include "audio/musicplayer.h"
#include "audio/musicplayerdata.h"
#include "input/options.h"
#include "fx/fxtypes.h"
#include "core/conv.h"
#include <string.h>

// The file's own constants, in the game's order (row 41 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krGapBehindWarning = 140.0f;
const float krGapAheadWarning  = 160.0f;
const float krEventTime        = 180.0f;

// Raw field access for CRacer / CPlayerCar offsets that have no name yet.
template <class T>
static inline T &RawField(void *base, int off)
{
    return *(T *)((char *)base + off);
}

#define g_463B28 IN_OBJECT(g_eventRequest, 0x38, int *)  // 0x00463B28 (scales the human racers' 0x16C4 handicap by 1%)

// A racer record seen through its vtable (the 0x27E0-byte records are polymorphic vehicle objects).
struct CRacerVtView
{
    virtual void S0(); virtual void S1(); virtual void S2(); virtual void S3();
    virtual void S4(); virtual void S5(); virtual void S6(); virtual void S7();
    virtual void Slot8(bool restart);
};

#define g_649B9E IN_OBJECT(g_world, 0x3b19e, char *)  // 0x00649B9E (byte +3 of g_taskFlag649B9B's block; set when a human finishes)

// The time is an argument (q19x): a helper that reads krStartCountdown itself is compiled before every other reader
// of 4.5 and makes this file's constant the program's address of the value; the game's is a literal's (0x3B1AB4).
static __forceinline void ArmRacerTimers(float rCountdown)
{
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CRacer *r = g_raceState.racers[i];
        if (RawField<float>(r, 0x1350) < 0.0f)
            RawField<float>(r, 0x1350) = rCountdown;
    }
}

extern int g_3F7530[];            // 0x003F7530 (score per award step: 100, 250, 500, 1000, ...)

#pragma inline_depth(0)                 // esc550: the game calls Min (0x114E0) and Max (0x11510) out of line here
static __forceinline int GmMin(int a, int b) { return Min(a, b); }
static __forceinline int GmMax(int a, int b) { return Max(a, b); }
#pragma inline_depth()

// Function-local statics with a dynamic-looking initialiser: the game guards them with bits of one
// per-function flag dword (0x754B84), so the initialiser must not fold to a plain constant.
static inline float StaticIdentity(float v) { return v; }
int g_3C84B4[3] = { 2, 4, 6 };                           // 0x003C84B4

// FUNCTION: 0x00025040 ?V01@C_vt_003A99A8@@UAE_NXZ
bool C_vt_003A99A8::V01()
{
    m_4c = true;
    m_4d = true;
    return CModeRaceSlots::V01();
}

// FUNCTION: 0x00025050 ?V02@C_vt_003A99A8@@UAEXXZ
// Slot 2 (the mode's per-frame state machine; shared with 0x3A9B18). State 2 (starting): switches the
// music to mode 5, then arms the racers' timers and, once every local racer has finished (state 3),
// ends the race (or lets a pad press pick the local player); state 1 (finished): back to the front
// end after a delay. Both end by running the per-racer score update and releasing the show cars.
void C_vt_003A99A8::V02()
{
    Func_27700();
    switch (m_40) {
    case 2: {
        int prevMusicMode = g_musicPlayer.m_mode;
        bool canRestartMusic = true;
        bool restarted = false;
        bool canStopMusic = true;
        g_sfxMixFlagsB |= 4;
        g_musicPlayer.m_fade = g_sfxScaleD;
        g_musicFlag_40FBAE = true;
        if (prevMusicMode != 5) {
            g_musicPlayer.m_mode = 5;
            switch (prevMusicMode) {
            case 4:
                if (g_musicPlayer.m_state != 13) {
                    canRestartMusic = false;
                    canStopMusic = false;
                }
                // fall through
            case 1:
            case 2:
            case 3:
            case 5:
                if (g_musicPlayer.m_state != 1) {
                    if (canStopMusic) {
                        g_musicPlayer.Func_155330();
                        if (g_musicPlayer.m_mode == 3)
                            goto stopped;
                    }
                    if (canRestartMusic) {
                        if (g_musicPlayer.IsIdle() || !g_musicPlayer.IsReady()) {
                            g_musicPlayer.Restart();
                            restarted = true;
                        }
                        if (g_musicPlayer.m_d0)
                            g_musicPlayer.m_state = 11;
                        else {
                            g_musicPlayer.Func_153230();
                            g_musicPlayer.m_state = 0;
                        }
                    }
                stopped:
                    if (g_musicPlayer.m_mode == 4) {
                        g_musicPlayer.Func_1552E0();
                        if (!restarted && (!g_musicPlayer.m_538 || g_musicPlayer.m_566 || !g_musicPlayer.IsReady()))
                            g_musicPlayer.Restart();
                        g_musicPlayer.m_state = 0;
                    }
                }
                break;
            }
        }
        m_48 = -1.0f;
        if (!CanRestart())
            ArmRacerTimers(krStartCountdown);
        bool allFinished = true;
        for (int i = 0; i < g_raceState.numLocal; i++) {
            CStateMachine *flow = &g_playerFlows[i];
            char *done = &RawField<char>(&g_raceState.racerPool[i], 0x27D9);
            if (RawField<int>(&g_raceState.racerPool[i], 0x134C) == 3) {
                flow->Notify(0x12, 0);
                *done = 1;
            } else {
                allFinished = false;
            }
        }
        if (allFinished) {
            m_40 = 3;
            if (!g_noFrontEndReturn) {
                g_game.current->owner->Slot7();
                Func_61FC0(g_463C78);
                ChangeState(&g_menuFlow, 0x94413EA3518C496Cui64, 0);
            }
        } else {
            UpdateCarParts();
            V67();
            if (g_game.feLocalPlayer == -1 && !g_noFrontEndReturn) {
                for (char pad = 0; pad < 2; pad++) {
                    if ((&g_raceViewReset)[pad * 0x24]) {
                        if (g_game.input.ButtonAPressed(true, pad))
                            RawField<int>(&g_game, 0x2E1E0) = pad;
                    }
                }
            }
        }
        break;
    }
    case 1:
        g_musicPlayer.SetModeOol(4);
        {
            bool armed = m_05;
            m_48 = -1.0f;
            if (armed) {
                g_menuFlow.SetState(0x94413E497BA7576Bui64, 0);
                g_752D30 = true;
                if (g_raceClock.m_running) {
                    g_raceClock.Update();
                    g_raceClock.m_running = false;
                }
                m_05 = false;
                if (CanRestart()) {
                    OnQuit();
                    ArmRacerTimers(krStartCountdown);
                }
            } else if (CanRestart()) {
                if (g_worldTime > RawField<float>(&g_raceState.racerPool[0], 0x1350))
                    m_40 = 2;
            }
        }
        break;
    }
    for (int i = 0; i < g_raceState.numRacers; i++)
        ScoreUpdate(&g_raceState.racers[i]->progress);
    for (int i = 0; i < g_raceState.numRemote; i++) {
        CAIDriverSlot *driver = &g_raceState.aiDrivers[i];
        if (g_raceState.pointToPoint && RawField<int>(driver, 0x18D0) >= g_raceState.numSplits - 20 &&
            RawField<char>(driver, 0x19A8)) {
            RawField<char>(driver, 0x19A8) = 0;
            ((CRacerVtView *)driver)->Slot8(false);
        }
    }
}

// FUNCTION: 0x00025500 ?V67@C_vt_003A99A8@@UAEXXZ
// Slot 67: each remote (AI) racer that is not out is released into the race on a timer against
// the local racer it is chasing (the per-slot timers are at this+0x50). A racer far ahead of or
// behind the player, or one that has not started yet, gets its position moved by 30, its boost
// refilled and its car kicked (0x1204C0), then the timer restarts at +4 s.
// Per-frame update of the extra (remote) racers: while a racer is active, every 4 seconds it is moved
// 30 splits ahead of or behind its target racer when the gap is large (catch-up); a racer that has not
// started yet is placed near its target and given a full boost once its staggered start time passes.
void C_vt_003A99A8::V67()
{
    for (int i = 0; i < g_raceState.numRemote; i++) {
        CRacer *racer = (CRacer *)&g_raceState.aiDrivers[i];
        void **pcar = &RawField < void * > (racer, 0x2440);
        if (!RawField < char > (racer, 0x18FA)) {
            CRacer *target = g_raceState.numLocal == 0 ? 0 : &g_raceState.racerPool[RawField < signed char > (*pcar, 0x1554)];
            if (!g_raceState.pointToPoint || RawField < int > (target, 0x18D0) < g_raceState.numSplits - 0x1E) {
                if (RawField < char > (racer, 0x19A8)) {
                    if (RawField < float > (this, 0x50 + RawField < signed char > (racer, 0x19BC) * 4) < g_worldTime) {
                        float gap = RawField < float > (racer, 0x18A4 + RawField < signed char > (target, 0x19BC) * 4);
                        if ((!*pcar || !RawField < char > (*pcar, 0x1550)) && RawField < int > (*pcar, 0x1558) == 3 && gap > krGapBehindWarning) {
                            if (!g_raceState.pointToPoint || RawField < int > (target, 0x18D0) + 0x1E < g_raceState.numSplits - 0x19) {
                                Func_1714F0(RawField < int > (target, 0x18D0) + 0x1E, RawField < void * > (RawField < void * > (target, 0x2440), 0x204), racer);
                                RefillBoost(racer);
                                static float s0 = StaticIdentity(13.4112f);
                                ((CVehicle *) *pcar)->Func_1204C0(s0);
                                RawField < float > (this, 0x50 + RawField < signed char > (racer, 0x19BC) * 4) = g_worldTime + 4.0f;
                            }
                        } else if ((!*pcar || !RawField < char > (*pcar, 0x1550)) && RawField < int > (*pcar, 0x1558) == 2 && gap < -krGapAheadWarning) {
                            if (!g_raceState.pointToPoint || RawField < int > (target, 0x18D0) - 0x1E > 0) {
                                Func_1714F0(RawField < int > (target, 0x18D0) - 0x1E, RawField < void * > (RawField < void * > (target, 0x2440), 0x204), racer);
                                RefillBoost(racer);
                                static float s1 = StaticIdentity(44.704f);
                                ((CVehicle *) *pcar)->Func_1204C0(s1);
                                RawField < float > (this, 0x50 + RawField < signed char > (racer, 0x19BC) * 4) = g_worldTime + 4.0f;
                            }
                        }
                    }
                } else {
                    bool startTimePassed;
                    if (g_raceState.numLocal == 1)
                        startTimePassed = g_worldTime > i * 5.0f;
                    else
                        startTimePassed = g_worldTime > (i / 2) * 5.0f;
                    if (RawField < int > (racer, 0x16C8) == 0) {
                        if (startTimePassed) {
                            Func_1714F0(RawField < int > (target, 0x18D0) + 0x1E, RawField < void * > (RawField < void * > (target, 0x2440), 0x204), racer);
                            bool wasZero = RawField < int > (racer, 0x16C8) == 0;
                            RawField < int > (racer, 0x16C8) = 1;
                            if (wasZero != false) {
                                if (wasZero)
                                    g_raceState.numHumanRacers++;
                                else
                                    g_raceState.numHumanRacers--;
                            }
                            RawField < float > (racer, 0x16C4) = 1.0f;
                            ((CRacerSlotObject *) g_slotCars[RawField < signed char > (racer, 0x19BC)].car)->OnBoostRefilled();
                            if (RawField < char > (racer, 0x19A8) != 1) {
                                RawField < char > (racer, 0x19A8) = 1;
                                ((CRacerVtView *) racer)->Slot8(true);
                            }
                            static float s2 = StaticIdentity(13.4112f);
                            ((CVehicle *) *pcar)->Func_1204C0(s2);
                            RawField < float > (this, 0x50 + RawField < signed char > (racer, 0x19BC) * 4) = g_worldTime + 4.0f;
                        }
                    }
                }
            }
        }
    }
}

// FUNCTION: 0x00025850 ?V19@C_vt_003A99A8@@UAEXPAUCCarEntity@@@Z
// Slot 19 (ret 4; shared by 0x3A9B18): a car's racer is released.
void C_vt_003A99A8::V19(CCarEntity *car)
{
    CRacer *racer = car->m_racer;
    if (RawField<bool>(racer, 0x15D6) && RawField<int>(racer, 0x15DC))
        DrainBoost(racer, RawField<int>(racer, 0x15DC), 7);
    else
        DrainBoost(racer, 0, 8);
    if (RawField<int>(racer, 0x16C8) && racer->progress.boost == 0.0f && racer->progress.kind == 0)
        Func_25CC0(racer, 0);
    if (RacerEffect(car->m_racer))
        Func_17ACE0(RacerEffect(car->m_racer));
    if (racer->progress.kind == 0) {
        char &flag = RawField<char>(this, racer->progress.playerIndex + 0x68);
        if (flag) {
            flag = 0;
            // The AI drivers live in g_raceState, so each store may alias numRemote (reloaded).
            for (int i = 0; i < g_raceState.numRemote; i++)
                g_raceState.aiDrivers[i].m_23F8 = 2;
        }
    }
}

// FUNCTION: 0x00025930
int C_vt_003A99A8::Slot13()
{
    CTaskView *owner = *(CTaskView **)((char *)g_session + 0x1BC);
    if (owner) {
        switch (owner->m_state) {
        case 0:
            return (((g_raceState.numLocal <= 1) - 1U) & 3) + 9;
        case 1:
            return 2;
        }
    }
    return 9;
}

// FUNCTION: 0x00025970 ?V25@C_vt_003A99A8@@UAE_NHPAUCCarEntity@@0H@Z
bool C_vt_003A99A8::V25(int kind, CCarEntity *racerA, CCarEntity *racerB, int c)
{
    CRacer *a = (CRacer *)racerA;           // q31x: slot 25 hands the offline modes racers
    CRacer *b = (CRacer *)racerB;
    bool ok = CModeRaceSlots::V25(kind, racerA, racerB, c);
    if (ok) {
        switch (kind) {
        case 1:
            DrainBoost(b->progress.opponent, (int)a->progress.opponent, 5);
            break;
        case 2:
            DrainBoost(b->progress.opponent, (int)a->progress.opponent, 4);
            break;
        case 3:
            DrainBoost(b->progress.opponent, (int)a->progress.opponent, 2);
            break;
        case 4:
            DrainBoost(b->progress.opponent, (int)a->progress.opponent, 3);
            break;
        case 5:
            DrainBoost(b->progress.opponent, (int)a->progress.opponent, 0);
            DetachNextPart(b->progress.opponent);
            break;
        case 6:
            DrainBoost(b->progress.opponent, (int)a->progress.opponent, 1);
            DetachNextPart(b->progress.opponent);
            break;
        }
    }
    return ok;
}

// FUNCTION: 0x00025a30 ?V23@C_vt_003A99A8@@UAEXPAUCRacer@@0@Z
void C_vt_003A99A8::V23(CRacer *a, CRacer *b)
{
    CModeSlots::V23(a, b);
    if (RawField<bool>(b, 0x11F1) && b->progress.kind == 0)
        RawField<char>(this, 0x68 + b->progress.playerIndex) = 1;
    if (a->progress.kind == 1 && b->progress.kind == 0)
        Func_25CC0(a, b);
    if (a->progress.kind == 0 && 0.3f > a->progress.boost)
        Func_25CC0(a, b);
}

// FUNCTION: 0x00025ab0 ?ResetForRace@C_vt_003A99A8@@UAEXXZ
// Race-start reset (shared with 0x3A9B18): activates every racer, resets its handicap and
// lap-tuning pointers, and clears the per-player flag/state arrays at +0x68/+0x6C.
void C_vt_003A99A8::ResetForRace()
{
    CB3GameMode::ResetForRace();
    for (int racerIdx = 0; racerIdx < g_raceState.numRacers; racerIdx++) {
        CRacer *racer = g_raceState.racers[racerIdx];
        bool wasInactive = (RawField < int > (racer, 0x16C8)) == 0;
        RawField < int > (racer, 0x16C8) = 1;
        if (wasInactive != false) {
            if (wasInactive)
                g_raceState.numHumanRacers++;
            else
                g_raceState.numHumanRacers--;
        }
        if (racer->progress.kind == 0)
            RawField < float > (racer, 0x16C4) = 1.0f - (float) g_463B28 * g_k3A7ED8;
        else
            RawField < float > (racer, 0x16C4) = 1.0f;
        if (racer->progress.kind == 1) {
            if (RawField < char > (racer, 0x19A8)) {
                RawField < char > (racer, 0x19A8) = 0;
                ((CRacerVtView *)racer)->Slot8(false);
            }
            bool wasInactive2 = (RawField < int > (racer, 0x16C8)) == 0;
            RawField < int > (racer, 0x16C8) = 0;
            if (wasInactive2 != true) {
                if (wasInactive2)
                    g_raceState.numHumanRacers++;
                else
                    g_raceState.numHumanRacers--;
            }
        }
        RawField < float > (this, 0x50 + racerIdx * 4) = 0.0f;
    }
    int *tuning = 0;
    if (g_raceState.numLocal == 1) {
        g_3C84B4[0] = (int) RawField < float > (g_735524, 0x3A8);
        g_3C84B4[1] = (int) RawField < float > (g_735524, 0x3A4);
        g_3C84B4[2] = (int) RawField < float > (g_735524, 0x3A0);
        tuning = g_3C84B4;
    }
    for (int playerIdx = 0; playerIdx < g_raceState.numLocal; playerIdx++) {
        CRacer *localRacer = &g_raceState.racerPool[playerIdx];
        RawField < int > (localRacer, 0x1340) = 0x87;
        RawField < char > (this, 0x68 + playerIdx) = 0;
        if (g_session) {
            if (*(void * *)((char *)g_session + 0x1BC) == (void *)& g_game.series) {
                RawField < int * > (localRacer, 0x1150) = tuning;
                RawField < float > (localRacer, 0x13A0) = krEventTime;
            }
        }
        RawField < int > (this, 0x6C + playerIdx * 4) = 4;
    }
}

// FUNCTION: 0x00025c50 ?V29@C_vt_003A99A8@@UAEXPAUCRacer@@@Z
void C_vt_003A99A8::V29(CRacer *racer)
{
    Func_25CC0(racer, 0);
    int slot = racer->progress.slot;
    CSlotCar *car = g_slotCars[slot].car;
    Func_10DCA0(&g_64ACE8, car, slot, 0, 0);
    car->Func_125100(10, 0.3f, RawField<char *>(car, 0x204) + 0x10);
    RawField<unsigned char>(RawField<void *>(car, 0xCC4), 0x1015) |= 0x18;
}
// FUNCTION: 0x00025cc0 ?Func_25CC0@C_vt_003A99A8@@QAEXPAUCRacer@@0@Z (m48x 18 -> MATCH, plain C++, 25 builds: see `local` below)
// Releases a racer (counts it out of the active racers and drains its boost to 0); a human racer
// retires (and ends the mode), and the opponent's counter +0x113C goes up. Each local racer
// that is the opponent then collects the award for its combo step, scaled by the mode's score flags.
void C_vt_003A99A8::Func_25CC0(CRacer *racer, CRacer *other)
{
    int active = (*(int *)((char *)(racer) + (0x16C8)));
    if (active != -1) {
        if (active > 0) {
            (*(int *)((char *)(racer) + (0x16C8))) = --active;
            if (active == 0) {
                g_raceState.numHumanRacers--;
            }
        }
    }
    (*(float *)((char *)(racer) + (0x16C4))) -= 1.0f;
    if ((*(float *)((char *)(racer) + (0x16C4))) < 0.0f) {
        (*(float *)(((char *)(racer)) + (0x16C4))) = 0.0f;
    }
    if ((*(int *)((char *)(racer) + (0x16C8))) != 0) {
        (*(float *)((char *)(racer) + (0x16C4))) = 1.0f;
        return;
    }
    if (racer->progress.kind == 0) {
        if (!m_4c) {
            return;
        }
        if ((*(int *)((char *)(racer) + (0x10D8))) == 0) {
            if (4 == (*(int *)((char *)(racer) + (0x1144)))) {
                racer->Retire(4);
            } else {
                racer->Retire(5);
            }
        }
        g_60EA24 = 5;
        g_649B9E = 1;
    }
    if (other) {
        (*(int *)((char *)(other) + (0x113C)))++;
    }
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacer *r = &g_raceState.racerPool[i];
        if ((*(int *)((char *)r + 0x16C8)) == 0) {
            continue;
        } else if (other != r) {
            continue;
        }
        int *points = (int *)((char *)r + 0x117C);
        void *tuning = (*(void * *)((char *)r + 0x1150));
        int amount = 0;
        if (tuning) {
            int step;
            switch ((*(int *)((char *)r + 0x1144))) {
            case 0 :
                step = 1;
                break;
            case 1 :
                step = 2;
                break;
            case 2 :
                step = GmMin((*(int *)((char *)r + 0x1138)) - (*(int *)((8) + (char *)(tuning))) + 3, 7);
                break;
            default :
                step = 0;
                break;
            }
            CB3GameMode *mode = (CB3GameMode *) * (void * *)((char *) g_session + 0x1B8);
            amount = g_3F7530[step];
            if (mode->ScoreFlags() & 2) {
                int d = (int)(float) amount;
                (*(int *)((char *)r + 0x111C)) += d;
                *points += d;
            }
            int *last = (int *)((char *)(this) + (0x6C + i * 4));
            // m48x (18 -> 0): the racer looked up again, not through r. The stores through r in this loop make the compiler share
            // two reads of the step made through r; read through the pool they stay two loads, as in the game.
            CRacer *local = &g_raceState.racerPool[i];
            if (*last != (*(int *)((char *)local + 0x1144))) {
                *last = (*(int *)((char *)local + 0x1144));
                ((CScoreCombo *)((char *)local + 0x11F4))->PostAward((*(int *)((char *)local + 0x1144)), 0);
            }
        }
        bool seen = (*(bool *)((char *)r + 0x1205));
        if (g_game.IsShowingReplay()) {
            continue;
        }
        if ((*(int *)((char *)r + 0x1324)) > 0x85) {
            if (((CB3GameMode *) * (void * *)((char *) g_session + 0x1B8))->ScoreFlags() & 2) {
                (*(int *)((char *)r + 0x1328)) = Max(amount, (*(int *)((char *)r + 0x1328)));
            }
        } else {
            (*(bool *)((char *)r + 0x1205)) = seen;
            if (*(char *)((char *)(*(CRacer **)((char *)r + 0x133C)) + (0x18FA))) {
                if (!seen) {
                    continue;
                }
            }
            if (!(((CB3GameMode *) * (void * *)((char *) g_session + 0x1B8))->ScoreFlags() & 2)) {
                amount = 0;
            }
            (*(int *)((char *)r + 0x1324)) = 0x85;
            (*(int *)((char *)r + 0x1328)) = Max(amount, (*(int *)((char *)r + 0x1328)));
            (*(int *)((char *)r + 0x132C)) = (*(int *)((char *)(*(CRacer **)((char *)r + 0x133C)) + (0x10DC)));
            (*(bool *)((char *)r + 0x1204)) = true;
        }
    }
}

// FUNCTION: 0x00025f40 ?V33@C_vt_003A99A8@@UAE_NH@Z
bool C_vt_003A99A8::V33(int id)
{
    if (m_4c) {
        for (int i = 0; i < g_raceState.numLocal; i++) {
            CRacer *racer = &g_raceState.racerPool[i];
            if (racer && RawField<signed char>(RawField<void *>(racer, 0x2440), 0x218) == id) {
                if (racer->progress.boost == 0.0f || RawField<int>(racer, 0x16C8) == 0)
                    return false;
            }
        }
    }
    return true;
}

// FUNCTION: 0x00025fb0 ?GetQueryValue@C_vt_003A99A8@@UAEXHPBUCModeQuery@@PAH@Z
void C_vt_003A99A8::GetQueryValue(int, const CModeQuery *query, int *out)
{
    *out = *(const int *)((const char *)query + 0x68);
}
