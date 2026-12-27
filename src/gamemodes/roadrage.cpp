// Road Rage (CB3OfflineRoadRageLogic): rivals are sent into the race one after another, every hit damages a car, a wrecked rival counts for
// the player who did it, and the event ends when the time is up or the player's own car is wrecked.
// `progress.boost` (+0x16C4) here is the state of the car: 1 is whole, 0 is wrecked.
#define OWN_g_slotCars            // config/inobject_keep.txt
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
#include "gamemodes/offlinemodes.h"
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
#include "frontend/online/lobbypage.h"
#include "game/eventrequest.h"
#include "frontend/flow.h"
#include "frontend/carview.h"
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

// The file's own constants, in the game's order. The two gaps are the distances at which a rival is moved back to the player.
const float krGapBehindWarning = 140.0f;
const float krGapAheadWarning  = 160.0f;
const float krEventTime        = 180.0f;

// Raw field access for CRacer / CPlayerCar offsets that have no name yet.
template <class T>
static inline T &RawField(void *base, int off)
{
    return *(T *)((char *)base + off);
}

#define g_startDamagePercent IN_OBJECT(g_eventRequest, 0x38, int *)  // 0x00463B28 (the damage in percent a player's car starts with)

// A racer record seen through its vtable (the 0x27E0-byte records are polymorphic vehicle objects).
struct CRacerVtView
{
    virtual void S0(); virtual void S1(); virtual void S2(); virtual void S3();
    virtual void S4(); virtual void S5(); virtual void S6(); virtual void S7();
    virtual void Slot8(bool restart);
};

#define g_649B9E IN_OBJECT(g_world, 0x3b19e, char *)  // 0x00649B9E (byte +3 of g_taskFlag649B9B's block; set when a human finishes)

// The time must stay an argument, not krStartCountdown read in here (the game's 4.5 is at 0x3B1AB4).
static __forceinline void ArmRacerTimers(float rCountdown)
{
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CRacer *r = g_raceState.racers[i];
        if (RawField<float>(r, 0x1350) < 0.0f)
            RawField<float>(r, 0x1350) = rCountdown;
    }
}

extern int g_roadRageTakedownPoints[];            // 0x003F7530 (score per award step: 100, 250, 500, 1000, ...)

#pragma inline_depth(0)                 // ONLY-MATCHING: Min (0x114E0) and Max (0x11510) must be called, not inlined
static __forceinline int GmMin(int a, int b) { return Min(a, b); }
static __forceinline int GmMax(int a, int b) { return Max(a, b); }
#pragma inline_depth()

// The start value of UpdatePlayingState's statics (their guard bits are at 0x754B84). Must stay a function, so that they are not constants.
static inline float StaticIdentity(float v) { return v; }
int g_roadRageMedalTakedowns[3] = { 2, 4, 6 };                           // 0x003C84B4

// FUNCTION: 0x00025040 ?Prepare@CB3OfflineRoadRageLogic@@UAE_NXZ
bool CB3OfflineRoadRageLogic::Prepare()
{
    m_playerCanBeWrecked = true;
    m_4d = true;
    return CModeRaceSlots::Prepare();
}

// FUNCTION: 0x00025050 ?Update@CB3OfflineRoadRageLogic@@UAEXXZ
// Slot 2 (the mode's per-frame state machine; shared with 0x3A9B18). State 2 (starting): switches the
// music to mode 5, then arms the racers' timers and, once every local racer has finished (state 3),
// ends the race (or lets a pad press pick the local player); state 1 (finished): back to the front
// end after a delay. Both end by running the per-racer score update and releasing the show cars.
void CB3OfflineRoadRageLogic::Update()
{
    UpdateSlots();
    switch (m_state) {
    case 2: {
        int prevMusicMode = g_musicPlayer.m_mode;
        bool canRestartMusic = true;
        bool restarted = false;
        bool canStopMusic = true;
        g_sfxMixFlagsB |= 4;
        g_musicPlayer.m_fade = g_sfxScaleD;
        g_musicOn = true;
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
                        g_musicPlayer.StopAll();
                        if (g_musicPlayer.m_mode == 3)
                            goto stopped;
                    }
                    if (canRestartMusic) {
                        if (g_musicPlayer.IsIdle() || !g_musicPlayer.IsReady()) {
                            g_musicPlayer.Restart();
                            restarted = true;
                        }
                        if (g_musicPlayer.m_noSongForMode)
                            g_musicPlayer.m_state = 11;
                        else {
                            g_musicPlayer.PrepareSong();
                            g_musicPlayer.m_state = 0;
                        }
                    }
                stopped:
                    if (g_musicPlayer.m_mode == 4) {
                        g_musicPlayer.StopDjStream();
                        if (!restarted && (!g_musicPlayer.m_isBuiltIn || g_musicPlayer.m_isIdle || !g_musicPlayer.IsReady()))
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
            m_state = 3;
            if (!g_noFrontEndReturn) {
                g_game.current->owner->OnChallengeFinishDriving();
                OnRaceFinished(g_raceRequest);
                ChangeState(&g_menuFlow, 0x94413EA3518C496Cui64, 0);
            }
        } else {
            UpdateCarDamage();
            UpdatePlayingState();
            if (g_game.pausedBy == -1 && !g_noFrontEndReturn) {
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
            bool armed = m_worldPrepared;
            m_48 = -1.0f;
            if (armed) {
                g_menuFlow.SetState(0x94413E497BA7576Bui64, 0);
                g_raceClockHeld = true;
                if (g_raceClock.m_running) {
                    g_raceClock.Update();
                    g_raceClock.m_running = false;
                }
                m_worldPrepared = false;
                if (CanRestart()) {
                    OnQuit();
                    ArmRacerTimers(krStartCountdown);
                }
            } else if (CanRestart()) {
                if (g_worldTime > RawField<float>(&g_raceState.racerPool[0], 0x1350))
                    m_state = 2;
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

// FUNCTION: 0x00025500 ?UpdatePlayingState@CB3OfflineRoadRageLogic@@UAEXXZ
// Slot 67, per frame, the rivals (AI racers) that are not out: a rival that has fallen too far behind or got too far ahead of
// its target player is put 30 track points in front of or behind that player with a whole car and some speed (at most every 4
// seconds, timers at this+0x50); one that has not started yet is put in front of the player once its staggered start time passes.
void CB3OfflineRoadRageLogic::UpdatePlayingState()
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
                                ResetCarInSlice(RawField < int > (target, 0x18D0) + 0x1E, RawField < void * > (RawField < void * > (target, 0x2440), 0x204), racer);
                                ResetCarDamage(racer);
                                static float s0 = StaticIdentity(13.4112f);
                                ((CVehicle *) *pcar)->SetForwardSpeed(s0);
                                RawField < float > (this, 0x50 + RawField < signed char > (racer, 0x19BC) * 4) = g_worldTime + 4.0f;
                            }
                        } else if ((!*pcar || !RawField < char > (*pcar, 0x1550)) && RawField < int > (*pcar, 0x1558) == 2 && gap < -krGapAheadWarning) {
                            if (!g_raceState.pointToPoint || RawField < int > (target, 0x18D0) - 0x1E > 0) {
                                ResetCarInSlice(RawField < int > (target, 0x18D0) - 0x1E, RawField < void * > (RawField < void * > (target, 0x2440), 0x204), racer);
                                ResetCarDamage(racer);
                                static float s1 = StaticIdentity(44.704f);
                                ((CVehicle *) *pcar)->SetForwardSpeed(s1);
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
                            ResetCarInSlice(RawField < int > (target, 0x18D0) + 0x1E, RawField < void * > (RawField < void * > (target, 0x2440), 0x204), racer);
                            bool wasZero = RawField < int > (racer, 0x16C8) == 0;
                            RawField < int > (racer, 0x16C8) = 1;
                            if (wasZero != false) {
                                if (wasZero)
                                    g_raceState.numActiveRacers++;
                                else
                                    g_raceState.numActiveRacers--;
                            }
                            RawField < float > (racer, 0x16C4) = 1.0f;
                            ((CRacerSlotObject *) g_slotCars[RawField < signed char > (racer, 0x19BC)].car)->OnBoostRefilled();
                            if (RawField < char > (racer, 0x19A8) != 1) {
                                RawField < char > (racer, 0x19A8) = 1;
                                ((CRacerVtView *) racer)->Slot8(true);
                            }
                            static float s2 = StaticIdentity(13.4112f);
                            ((CVehicle *) *pcar)->SetForwardSpeed(s2);
                            RawField < float > (this, 0x50 + RawField < signed char > (racer, 0x19BC) * 4) = g_worldTime + 4.0f;
                        }
                    }
                }
            }
        }
    }
}

// FUNCTION: 0x00025850 ?OnPreCrashReset@CB3OfflineRoadRageLogic@@UAEXPAUCCarEntity@@@Z
// Slot 19 (shared by 0x3A9B18): a car has crashed. It takes the damage of a crash; a player whose car is then wrecked is out.
void CB3OfflineRoadRageLogic::OnPreCrashReset(CCarEntity *car)
{
    CRacer *racer = car->m_racer;
    if (RawField<bool>(racer, 0x15D6) && RawField<int>(racer, 0x15DC))
        DamageRaceCar(racer, RawField<int>(racer, 0x15DC), 7);
    else
        DamageRaceCar(racer, 0, 8);
    if (RawField<int>(racer, 0x16C8) && racer->progress.boost == 0.0f && racer->progress.kind == 0)
        OnCarWrecked(racer, 0);
    if (RacerEffect(car->m_racer))
        UpdateComboCollidingPairs(RacerEffect(car->m_racer));
    if (racer->progress.kind == 0) {
        char &flag = RawField<char>(this, racer->progress.playerIndex + 0x68);
        if (flag) {
            flag = 0;
            for (int i = 0; i < g_raceState.numRemote; i++)
                g_raceState.aiDrivers[i].m_23F8 = 2;
        }
    }
}

// FUNCTION: 0x00025930
int CB3OfflineRoadRageLogic::GetTitleType()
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

// FUNCTION: 0x00025970 ?OnRaceCarCollision@CB3OfflineRoadRageLogic@@UAE_NHPAUCCarEntity@@0H@Z
// Slot 25: racer A has hit racer B in the way `kind`; B's car takes the damage for it, and hard hits also knock a part off.
bool CB3OfflineRoadRageLogic::OnRaceCarCollision(int kind, CCarEntity *racerA, CCarEntity *racerB, int c)
{
    CRacer *a = (CRacer *)racerA;           // slot 25 hands the offline modes racers
    CRacer *b = (CRacer *)racerB;
    bool ok = CModeRaceSlots::OnRaceCarCollision(kind, racerA, racerB, c);
    if (ok) {
        switch (kind) {
        case 1:
            DamageRaceCar(b->progress.opponent, (int)a->progress.opponent, 5);
            break;
        case 2:
            DamageRaceCar(b->progress.opponent, (int)a->progress.opponent, 4);
            break;
        case 3:
            DamageRaceCar(b->progress.opponent, (int)a->progress.opponent, 2);
            break;
        case 4:
            DamageRaceCar(b->progress.opponent, (int)a->progress.opponent, 3);
            break;
        case 5:
            DamageRaceCar(b->progress.opponent, (int)a->progress.opponent, 0);
            DetachNextPart(b->progress.opponent);
            break;
        case 6:
            DamageRaceCar(b->progress.opponent, (int)a->progress.opponent, 1);
            DetachNextPart(b->progress.opponent);
            break;
        }
    }
    return ok;
}

// FUNCTION: 0x00025a30 ?OnTakedown@CB3OfflineRoadRageLogic@@UAEXPAUCRacer@@0@Z
void CB3OfflineRoadRageLogic::OnTakedown(CRacer *a, CRacer *b)
{
    CModeSlots::OnTakedown(a, b);
    if (RawField<bool>(b, 0x11F1) && b->progress.kind == 0)
        RawField<char>(this, 0x68 + b->progress.playerIndex) = 1;
    if (a->progress.kind == 1 && b->progress.kind == 0)
        OnCarWrecked(a, b);
    if (a->progress.kind == 0 && 0.3f > a->progress.boost)
        OnCarWrecked(a, b);
}

// FUNCTION: 0x00025ab0 ?OnWorldPrepared@CB3OfflineRoadRageLogic@@UAEXXZ
// Race-start reset (shared with 0x3A9B18): every car is whole (a player's less the damage carried over), the rivals wait, a
// single player gets the medal targets and 180 seconds, and the per-player flag/state arrays at +0x68/+0x6C are cleared.
void CB3OfflineRoadRageLogic::OnWorldPrepared()
{
    CB3StageLogic::OnWorldPrepared();
    for (int racerIdx = 0; racerIdx < g_raceState.numRacers; racerIdx++) {
        CRacer *racer = g_raceState.racers[racerIdx];
        bool wasInactive = (RawField < int > (racer, 0x16C8)) == 0;
        RawField < int > (racer, 0x16C8) = 1;
        if (wasInactive != false) {
            if (wasInactive)
                g_raceState.numActiveRacers++;
            else
                g_raceState.numActiveRacers--;
        }
        if (racer->progress.kind == 0)
            RawField < float > (racer, 0x16C4) = 1.0f - (float) g_startDamagePercent * g_k3A7ED8;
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
                    g_raceState.numActiveRacers++;
                else
                    g_raceState.numActiveRacers--;
            }
        }
        RawField < float > (this, 0x50 + racerIdx * 4) = 0.0f;
    }
    int *tuning = 0;
    if (g_raceState.numLocal == 1) {
        g_roadRageMedalTakedowns[0] = (int) RawField < float > (g_currentEvent, 0x3A8);
        g_roadRageMedalTakedowns[1] = (int) RawField < float > (g_currentEvent, 0x3A4);
        g_roadRageMedalTakedowns[2] = (int) RawField < float > (g_currentEvent, 0x3A0);
        tuning = g_roadRageMedalTakedowns;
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

// FUNCTION: 0x00025c50 ?OnPlayerCarDeath@CB3OfflineRoadRageLogic@@UAEXPAUCRacer@@@Z
void CB3OfflineRoadRageLogic::OnPlayerCarDeath(CRacer *racer)
{
    OnCarWrecked(racer, 0);
    int slot = racer->progress.slot;
    CSlotCar *car = g_slotCars[slot].car;
    StartCrashOfRaceCar(&g_crashActionDirector, car, slot, 0, 0);
    car->FireAirRamWithDirection(10, 0.3f, RawField<char *>(car, 0x204) + 0x10);
    RawField<unsigned char>(RawField<void *>(car, 0xCC4), 0x1015) |= 0x18;
}
// FUNCTION: 0x00025cc0 ?OnCarWrecked@CB3OfflineRoadRageLogic@@QAEXPAUCRacer@@0@Z
// A racer's car is wrecked: it is counted out of the active racers; a player retires (which ends the mode), and the opponent's
// counter +0x113C goes up. A player who is that opponent then collects the points for the medal they are working towards.
void CB3OfflineRoadRageLogic::OnCarWrecked(CRacer *racer, CRacer *other)
{
    int active = (*(int *)((char *)(racer) + (0x16C8)));
    if (active != -1) {
        if (active > 0) {
            (*(int *)((char *)(racer) + (0x16C8))) = --active;
            if (active == 0) {
                g_raceState.numActiveRacers--;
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
        if (!m_playerCanBeWrecked) {
            return;
        }
        if ((*(int *)((char *)(racer) + (0x10D8))) == 0) {
            if (4 == (*(int *)((char *)(racer) + (0x1144)))) {
                racer->Retire(4);
            } else {
                racer->Retire(5);
            }
        }
        g_timeScaleMode = 5;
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
            CB3StageLogic *mode = (CB3StageLogic *) * (void * *)((char *) g_session + 0x1B8);
            amount = g_roadRageTakedownPoints[step];
            if (mode->GetScoreModeFlags() & 2) {
                int d = (int)(float) amount;
                (*(int *)((char *)r + 0x111C)) += d;
                *points += d;
            }
            int *last = (int *)((char *)(this) + (0x6C + i * 4));
            // The same racer as r. Must stay looked up again.
            CRacer *local = &g_raceState.racerPool[i];
            if (*last != (*(int *)((char *)local + 0x1144))) {
                *last = (*(int *)((char *)local + 0x1144));
                ((CScoreCombo *)((char *)local + 0x11F4))->PostAward((*(int *)((char *)local + 0x1144)), 0);
            }
        }
        bool seen = (*(bool *)((char *)r + 0x1205));
        if (g_game.IsCrashMode()) {
            continue;
        }
        if ((*(int *)((char *)r + 0x1324)) > 0x85) {
            if (((CB3StageLogic *) * (void * *)((char *) g_session + 0x1B8))->GetScoreModeFlags() & 2) {
                (*(int *)((char *)r + 0x1328)) = Max(amount, (*(int *)((char *)r + 0x1328)));
            }
        } else {
            (*(bool *)((char *)r + 0x1205)) = seen;
            if (*(char *)((char *)(*(CRacer **)((char *)r + 0x133C)) + (0x18FA))) {
                if (!seen) {
                    continue;
                }
            }
            if (!(((CB3StageLogic *) * (void * *)((char *) g_session + 0x1B8))->GetScoreModeFlags() & 2)) {
                amount = 0;
            }
            (*(int *)((char *)r + 0x1324)) = 0x85;
            (*(int *)((char *)r + 0x1328)) = Max(amount, (*(int *)((char *)r + 0x1328)));
            (*(int *)((char *)r + 0x132C)) = (*(int *)((char *)(*(CRacer **)((char *)r + 0x133C)) + (0x10DC)));
            (*(bool *)((char *)r + 0x1204)) = true;
        }
    }
}

// FUNCTION: 0x00025f40 ?ClearUpCrash@CB3OfflineRoadRageLogic@@UAE_NH@Z
bool CB3OfflineRoadRageLogic::ClearUpCrash(int id)
{
    if (m_playerCanBeWrecked) {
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

// FUNCTION: 0x00025fb0 ?GetGameModeScore@CB3OfflineRoadRageLogic@@UAEXHPBUCModeQuery@@PAH@Z
void CB3OfflineRoadRageLogic::GetGameModeScore(int, const CModeQuery *query, int *out)
{
    *out = *(const int *)((const char *)query + 0x68);
}
