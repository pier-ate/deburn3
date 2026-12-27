// The crash mode for one player (CB3OfflineSingleCrashLogic), also the base of the other crash modes: from the intro over the run to the results.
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

const float krFirstStartTimer = 30.0f;
const float krStartCountdown  = 3.0f;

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
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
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

// The file's own constants, in the game's order.
const float krShowDelay     = 0.35f;
const float krNextStepDelay = 0.05f;
const float krResultTime    = 3.0f;

// ONLY-MATCHING: takes the addresses of these globals, so that the compiler reads them again after each call.
__declspec(selectany) void *volatile g_linkEscapeModes007[] = { &g_timeScaleMode, &g_raceOver, &g_aftermathTint };

// FUNCTION: 0x00025fc0 ?Construct@CB3OfflineSingleCrashLogic@@UAEXXZ
void CB3OfflineSingleCrashLogic::Construct() { m_finished51 = false; m_state = 0; }

// Raw field access for CRacer / CPlayerCar offsets that have no name yet.
template <class T>
static inline T &RawField(void *base, int off)
{
    return *(T *)((char *)base + off);
}

static const unsigned __int64 kEventFinishedStateId = 0x94413EA3518C496Cui64;   // app/splitscreenstage.cpp's name

// FUNCTION: 0x00025fd0 ?Prepare@CB3OfflineSingleCrashLogic@@UAE_NXZ
bool CB3OfflineSingleCrashLogic::Prepare()
{
    if (!static_cast<CModeSlots *>(static_cast<CB3StageLogic *>(this))->ResetSlotsAndFlag())
        return false;
    m_finished51 = false;
    if (!g_raceOver) {
        g_crashSceneActive = true;
        CStateMachine *flow0 = &g_playerFlows[0];
        flow0->Notify(0xF, 0);
        CStateMachine *flow1 = &g_playerFlows[1];
        flow1->Notify(0xF, 0);
        m_state = 1;
        m_loadingTrack = false;
    }
    g_aftermathTint = false;
    RawField<short>(this, 0x4C) = 0;
    RawField<short>(this, 0x4E) = 0;
    m_slowMotionArmed = false;
    m_slowMotionStart = -1.0f;
    RawField<float>(this, 0x48) = -1.0f;
    RawField<char>(&g_graphicsManager, 0x63) = 0;
    RawField<bool>(this, 0x53) = false;
    return true;
}

// SetMode(6) with the scaled fade (the music player's inline SetMode).
static __forceinline void SetMusicMode6()
{
    g_musicPlayer.SetModeForwarded(6);
}

struct CB3EffectsManager;
extern CB3EffectsManager g_effectsManager;                  // 0x005A9A00 (its head is a timer: value, limit, state)
struct SModeTimer { float value; float limit; int state; };
#define g_crashAftermathPage IN_OBJECT(g_screenMgr, 0xd90, char (*)[])  // 0x0055A120 (passed to 0x72A30)
int  NoFlowActive();                    // 0x00167DF0
void FeExitScreen();                    // 0x00073C60
void NotifyLeader();                    // 0x00167EC0
void ReturnToFrontEnd();                // 0x00023BD0
bool __stdcall PrepareCrashAftermathPage(void *screen);    // 0x00072A30

// FUNCTION: 0x00026050 ?Update@CB3OfflineSingleCrashLogic@@UAEXXZ
// Slot 2 of the crash modes, once per frame. State 1: with the intro flag (m_loadingTrack) the music switches to mode 6
// and, once the front end has released the flows, the race starts (state 2); without it the front
// end screen is left when the music state is 13. State 2: music mode 6, then the view flag.
// State 3: arms the racers' timers (3 s) and ends the race once every local racer has finished
// (hud hidden; laps; or the delay), going to state 4 or 5. State 5: back to the front end.
// Every state ends with the per-racer score update.
// Must stay: the do-while loop over the racers, the place of `hidden`, and the (char) cast.
void CB3OfflineSingleCrashLogic::Update()
{
    CONV_ALIGN_NEED();
    static_cast<CModeSlots *>(static_cast<CB3StageLogic *>(this))->UpdateSlots();
    int numRacers = g_raceState.numRacers;
    int i;
    switch (m_state) {
    case 1:
        if (m_loadingTrack) {
            SetMusicMode6();
            if (g_worldReady) {
                CStateMachine *flow0 = &g_playerFlows[0];
                flow0->Notify(0xf, 0);
                CStateMachine *flow1 = &g_playerFlows[1];
                flow1->Notify(0xf, 0);
                g_menuFlow.SetState(0x94413E497BA7576Bui64, 0);
                m_state = 2;
                m_loadingTrack = false;
                g_40FC80 = true;
                if (g_game.Is390())
                    g_graphicsManager.SetSplitViews();
                g_raceClockHeld = true;
                if (g_raceClock.m_running) {
                    g_raceClock.Update();
                    g_raceClock.m_running = false;
                }
            }
        } else {
            g_musicPlayer.SetModeOol(4);
            if (!m_introStarted) {
                g_menuFlow.SetState(0x94413E532FEFE99Eui64, 0);
                m_introStarted = true;
                m_loadingScreenLeft = false;
            }
            if ((char)NoFlowActive()) {
                if (g_musicPlayer.m_state == 13) {
                    if (!m_loadingScreenLeft) {
                        FeExitScreen();
                        m_loadingScreenLeft = true;
                    }
                }
            }
        }
        break;
    case 2:
        SetMusicMode6();
        if (!RawField<bool>(&g_graphicsManager, 0x63))
            RawField<bool>(&g_graphicsManager, 0x63) = true;
        break;
    case 3:
        SetMusicMode6();
        i = 0;
        if (i < numRacers) {
            do {
                CRacer *r = g_raceState.racers[i];
                if (RawField<float>(r, 0x1350) < 0.0f)
                    RawField<float>(r, 0x1350) = krStartCountdown;
            } while (++i < numRacers);
        }
        if (m_slowMotionArmed) {
            float t = g_worldTime - m_slowMotionStart;
            if (t > krShowDelay) {
                g_timeScaleMode = 1;
                g_soundPitchScale = 1.0f;
                m_slowMotionStart = -1.0f;
                m_slowMotionArmed = false;
            } else if (t > 0.0f) {
                g_timeScaleMode = 6;
                g_soundPitchScale = 0.75f;
            }
        }
        {
            bool allDone = true;
            for (int i = 0; i < g_raceState.numLocal; i++) {
                CRacer *r = &g_raceState.racerPool[i];
                CStateMachine *flow = &g_playerFlows[i];
                if (!RawField<bool>(r, 0x18FA) && RawField<int>(r, 0x134C) == 3) {
                    flow->Notify(0x12, 0);
                    RawField<char>(r, 0x27D9) = 1;
                }
                if (RawField<int>(r, 0x134C) != 3)
                    allDone = false;
            }
            bool finish = allDone;
            if (allDone && !g_noFrontEndReturn) {
                SModeTimer *t = reinterpret_cast<SModeTimer *>(&g_effectsManager);
                if (t->state == 0) {
                    t->value = 0.0f;
                    t->state = 1;
                    t->limit = 0.5f;
                    finish = false;
                } else if (t->state == 1 && !(t->value > t->limit * 0.5f)) {
                    finish = false;
                }
            }
            if (finish) {
                bool hidden = false;
                if (m_slowMotionArmed) {
                    g_timeScaleMode = 1;
                    g_soundPitchScale = 1.0f;
                    m_slowMotionStart = -1.0f;
                    m_slowMotionArmed = false;
                }
                if (!g_noFrontEndReturn && g_raceState.numLocal > 0) {
                    for (int i = 0; i < g_raceState.numLocal; i++) {
                        if ((&g_hudHidden)[i * 0x27E0])
                            hidden = true;
                    }
                }
                if (hidden) {
                    if (RawField<int>(&g_raceState.racerPool[0], 0x1758) < RawField<int>(g_currentEvent, 0x3AC) - 2) {
                        m_finished51 = true;
                        if (!g_noFrontEndReturn) {
                            g_game.current->owner->OnChallengeFinishDriving();
                            OnRaceFinished(g_raceRequest);
                            g_menuFlow.SetState(0x94413EA3518C496Cui64, 0);
                        }
                    } else {
                        g_hudManager.m_174 = 0;
                        g_hudManager.Setup();
                        m_state = 4;
                        PrepareCrashAftermathPage(g_crashAftermathPage);
                        NotifyLeader();
                        BreakerRefresh(&g_breakerState);
                        g_timeScaleMode = 1;
                        g_soundPitchScale = 1.0f;
                        m_slowMotionStart = -1.0f;
                        m_slowMotionArmed = false;
                        RawField<bool>(&g_game, 0x2E21D) = true;
                        if (!g_noFrontEndReturn) {
                            g_crashSceneActive = true;
                            g_aftermathTint = true;
                        }
                    }
                } else {
                    m_finishTime = g_worldTime;
                    m_state = 5;
                }
            } else if (g_game.pausedBy == -1 && !g_noFrontEndReturn) {
                for (char p = 0; p < 2; p++) {
                    if ((&g_raceViewReset)[p * 0x24]) {
                        if (g_game.input.ButtonAPressed(true, p))
                            RawField<int>(&g_game, 0x2E1E0) = p;
                    }
                }
            }
        }
        break;
    case 5:
        if (g_worldTime - m_finishTime > krResultTime) {
            m_finished51 = true;
            if (!g_noFrontEndReturn)
                ReturnToFrontEnd();
            m_state = 6;
        }
        break;
    }
    for (int i = 0; i < numRacers; i++)
        ScoreUpdate(&g_raceState.racers[i]->progress);
}

// FUNCTION: 0x00026890 ?Release@CB3OfflineSingleCrashLogic@@UAEXXZ
void CB3OfflineSingleCrashLogic::Release() { m_finished51 = false; m_state = 0; m_worldPrepared = false; }

// FUNCTION: 0x000268a0
int CB3OfflineSingleCrashLogic::GetTitleType()
{
    CTaskView *owner = (CTaskView *)g_game.current->owner;
    if (owner) {
        switch (owner->m_state) {
        case 0:
            return 10;
        case 1:
            return 6;
        case 2:
            return 15;
        }
    }
    return 10;
}

// FUNCTION: 0x000268d0 ?OnQuit@CB3OfflineSingleCrashLogic@@UAEXXZ
// Slot 7 (shared by 0x3A93E8, 0x3A9650, 0x3A9C40).
void CB3OfflineSingleCrashLogic::OnQuit()
{
    ChangeState(&g_menuFlow, kMenuStateGame, 0);
    m_state = 3;
    CStateMachine *flow0 = &g_playerFlows[0];
    flow0->Notify(0x11, 0);
    CStateMachine *flow1 = &g_playerFlows[1];
    flow1->Notify(0x11, 0);
    g_raceClockHeld = false;
    if (!g_racePaused && !g_raceClock.m_running) {
        g_raceClock.Update();
        g_raceClock.m_running = true;
    }
    g_40FC80 = false;
}

// FUNCTION: 0x000269a0
void CB3OfflineSingleCrashLogic::StartLoadingTrack()
{
    g_game.state = 4;
    g_worldReady = false;
    g_crashSceneActive = false;
    m_loadingTrack = true;
}

// FUNCTION: 0x000269c0 ?GetHUDType@CB3OfflineSingleCrashLogic@@UAEHXZ
int CB3OfflineSingleCrashLogic::GetHUDType() { return 10; }

// FUNCTION: 0x000269d0
bool CB3OfflineSingleCrashLogic::ClearUpCrash(int id)
{
    CRacer *racer = g_raceState.racers[id];
    int state = *(int *)((char *)racer + 0x16D8);
    if (state != 1 && state != 2)
        racer->Retire(6);
    g_timeScaleMode = 1;
    g_soundPitchScale = 1.0f;
    m_slowMotionStart = -1.0f;
    m_slowMotionArmed = false;
    return false;
}

// FUNCTION: 0x00026a30
bool CB3OfflineSingleCrashLogic::StartReplay()
{
    m_finished51 = false;
    m_state = 3;
    CStateMachine *flow0 = &g_playerFlows[0];
    flow0->Notify(0x14, 0);
    CStateMachine *flow1 = &g_playerFlows[1];
    flow1->Notify(0x14, 0);
    return true;
}

// The kick of OnNonFatalCollision. ONLY-MATCHING: must stay a helper, so that OnNonFatalCollision itself has no aligned local.
static __forceinline void KickSlotCar(CSlotCar *car)
{
    CVec4 dir;
    dir = kPartAxisY;
    car->FireAirRamWithDirection(0x10, 0.5f, &dir);
    car->FireAirRamWithDirection(0x80, 1.6f, RawField<char *>(car, 0x204) + 0x20);
}

// FUNCTION: 0x00026a70 ?OnNonFatalCollision@CB3OfflineSingleCrashLogic@@UAEXPAUCRacer@@H@Z
// Slot 21: the other car's flags say it was hit hard; flag the racer and kick the slot car.
void CB3OfflineSingleCrashLogic::OnNonFatalCollision(CRacer *racer, int arg)
{
    CRacer *other = (CRacer *)arg;          // slot 21 hands a racer over as an int
    HandleNonFatalCollision(&((CCarEntity *)racer)->m_racer->progress, arg);
    unsigned char flags = RawField<unsigned char>(other, 0x174);
    if ((flags & 8) && !(flags & 2)) {
        unsigned char state = RawField<unsigned char>(racer, 0x1353) | 2;
        RawField<bool>(racer, 0x153F) = true;
        RawField<unsigned char>(racer, 0x1353) = state;
        RawField<float>(racer, 0x1538) = g_worldTime;
        CSlotCar *car = InduceTrafficVehicleCrash(&g_carMgr, other, racer, 0);
        KickSlotCar(car);
        m_slowMotionStart = g_worldTime + krNextStepDelay;
        m_slowMotionArmed = true;
    }
}

// FUNCTION: 0x00026b40 ?HasStageFinished@CB3OfflineSingleCrashLogic@@UAE_NXZ
bool CB3OfflineSingleCrashLogic::HasStageFinished() { return m_finished51; }

// FUNCTION: 0x00026b50
void CB3OfflineSingleCrashLogic::OnPostCrashReset(CCarEntity *car)
{
    CRacer *other = car->m_racer;
    if (other->progress.kind == 0) {
        int player = other->progress.playerIndex;
        m_timerB[player] = 4.0f;
        m_timerC[player] = 4.0f;
    }
}

// FUNCTION: 0x00026b90 ?OnTakedown@CB3OfflineBurningLapLogic@@UAEXPAUCRacer@@0@Z
void CB3OfflineBurningLapLogic::OnTakedown(CRacer *a, CRacer *b) { CModeSlotsBase::OnTakedown(a, b); }
// Slot 23 of the 0x3A9170 family, the same body once more; the linker folds the two.
void CB3OfflineSingleCrashLogic::OnTakedown(CRacer *a, CRacer *b) { CModeSlotsBase::OnTakedown(a, b); }

// Slot 18 of 0x3A9170 and 0x3A9650, the body of CModeCRacing's 0x2BFE0 once more; the linker folds the two.
void CB3OfflineSingleCrashLogic::OnCrashStart(CRacer *racer, const CRaceResult *result)
{
    SetRaceResult(result, &((CCarEntity *)racer)->m_racer->progress);
    m_numCrashes[((CCarEntity *)racer)->m_racer->progress.slot] = RacerPoints(((CCarEntity *)racer)->m_racer);
}

// FUNCTION: 0x00026ba0 ?OnRaceCarCollision@CB3OfflineSingleCrashLogic@@UAE_NHPAUCCarEntity@@0H@Z
bool CB3OfflineSingleCrashLogic::OnRaceCarCollision(int, CCarEntity *, CCarEntity *, int) { return true; }

// FUNCTION: 0x00026bb0 ?GetGameModeScore@CB3OfflineSingleCrashLogic@@UAEXHPBUCModeQuery@@PAH@Z
void CB3OfflineSingleCrashLogic::GetGameModeScore(int, const CModeQuery *query, int *out)
{
    *out = *(const int *)((const char *)query + 0x84);
}

// FUNCTION: 0x00026bd0
void CB3OfflineSingleCrashLogic::OnWorldPrepared()
{
    CB3StageLogic::OnWorldPrepared();
    for (int i = 0; i < g_raceState.numLocal; i++)
        g_raceState.racerPool[i].progress.startTimer = krFirstStartTimer;
}

// FUNCTION: 0x00026c10 ?IsAftermathPlaying@CB3OfflineSingleCrashLogic@@UAE_NXZ
bool CB3OfflineSingleCrashLogic::IsAftermathPlaying() { if (m_state == 4) return true; return false; }

// FUNCTION: 0x00026c20 ?EndEvent@CB3OfflineSingleCrashLogic@@QAEXXZ
// Ends the race and opens the menu behind it. The modes' Update have inlined copies (0x25271, 0x26F51).
void CB3OfflineSingleCrashLogic::EndEvent()
{
    m_finished51 = true;
    g_game.runWorldRequest = true;
    bool paused = g_noFrontEndReturn;
    if (!paused) {
        void *session = (void *)g_session;
        CB3StageLogic *mode = *(CB3StageLogic **)((char *)session + 0x1BC);
#if defined(_M_IX86) && defined(_MSC_VER) && _MSC_VER < 1400
        // ONLY-MATCHING: mode->OnQuit() (slot 7) through the vtable, with an argument that the callee does not read.
        typedef void (__fastcall *QuitFn)(CB3StageLogic *mode, void *unused);
        (*(QuitFn **)mode)[7](mode, session);
#else
        mode->OnQuit();
#endif
        OnRaceFinished(&g_raceRequest);
        g_menuFlow.SetState(kEventFinishedStateId, 0);
    }
    if (g_session && (void *)g_session == (void *)&g_game.crashSetup2P)
        g_graphicsManager.SetSplitViews();
    g_crashSceneActive = false;
    g_aftermathTint = false;
}
