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

const float krCrashTimeLimit = 30.0f;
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
#include "game/b3game.h"
#include "audio/sfxplayer.h"
#include "gamemodes/onlinemodeglobals.h"
#include "race/playerflow.h"
#include "vehicle/snapshotbuffer.h"
#include "audio/soundmgr.h"
#include "game/savegame.h"
#include "audio/sound3d.h"
#include "hud/hudplayer_min.h"
#include "world/entitymgr.h"
#include "frontend/menuflow.h"
#include "render/graphicsmgr.h"
#include "game/input.h"
#include "hud/playercars.h"
#include "frontend/online/lobbypage.h"
#include "game/eventrequest.h"
#include "frontend/flow.h"
#include "frontend/carview.h"
#include "app/racetask.h"
#include "world/eventmarkers.h"         // CEventHeader
#include "score/boostbar.h"
#include "score/combo.h"
#include "score/scoreprogress.h"
#include "vehicle/vehiclemodel.h"
#include "ai/b3aicar.h"
#include "game/gameobj.h"
#include "audio/musicplayer.h"
#include "audio/musicplayerdata.h"
#include "input/options.h"
#include "fx/fxtypes.h"
#include "fx/screenflash.h"
#include "traffic/trafficcar.h"
#include "core/conv.h"
#include <string.h>

// The file's own constants, in the game's order. The first two are the length of the slow motion after the car has thrown up a
// traffic car, and how long after the hit it begins; the last is the pause before the menus.
const float krShowDelay     = 0.35f;
const float krNextStepDelay = 0.05f;
const float krResultTime    = 3.0f;

// ONLY-MATCHING: takes the addresses of these globals, so that the compiler reads them again after each call.
__declspec(selectany) void *volatile g_linkEscapeModes007[] = { &g_raceClockNewRate, &g_replayRunning, &g_aftermathTint };

// FUNCTION: 0x00025fc0 ?Construct@CB3OfflineSingleCrashLogic@@UAEXXZ
void CB3OfflineSingleCrashLogic::Construct() { m_stageFinished = false; m_state = 0; }

static const unsigned __int64 kEventFinishedStateId = 0x94413EA3518C496Cui64;   // app/splitscreenstage.cpp's name

// FUNCTION: 0x00025fd0 ?Prepare@CB3OfflineSingleCrashLogic@@UAE_NXZ
bool CB3OfflineSingleCrashLogic::Prepare()
{
    if (!static_cast<CModeSlots *>(static_cast<CB3StageLogic *>(this))->ResetSlotsAndFlag())
        return false;
    m_stageFinished = false;
    if (!g_replayRunning) {
        g_crashSceneActive = true;
        CStateMachine *flow0 = &g_playerFlows[0];
        flow0->Notify(CAMEVENT_INTRO, 0);
        CStateMachine *flow1 = &g_playerFlows[1];
        flow1->Notify(CAMEVENT_INTRO, 0);
        m_state = CRASHMODE_INTRO;
        m_loadingTrack = false;
    }
    g_aftermathTint = false;
    m_crashNode[0] = 0;
    m_crashNode[1] = 0;
    m_slowMotionArmed = false;
    m_slowMotionStart = -1.0f;
    m_finishTime = -1.0f;
    g_graphicsManager.m_hudOn = 0;
    m_introStarted = false;
    return true;
}

// The music of a crash event (MUSICMODE_CRASH is 6), by the music player's inline SetMode. Must stay a helper of its own.
static __forceinline void SetCrashMusic()
{
    g_musicPlayer.SetModeForwarded(MUSICMODE_CRASH);
}

struct CB3EffectsManager;
extern CB3EffectsManager g_effectsManager;                  // 0x005A9A00 (its head is the screen flash)
class CB3CrashAftermathPage;                                // frontend/screenmgr.h
#define g_crashAftermathPage IN_OBJECT(g_screenMgr, 0xd90, CB3CrashAftermathPage *)  // 0x0055A120 (g_screenMgr.m_crashAftermath)
int  NoIntroRunning();                    // 0x00167DF0
void FeExitScreen();                    // 0x00073C60
void StartAftermathCamera();                    // 0x00167EC0
void ReturnToFrontEnd();                // 0x00023BD0
bool __stdcall PrepareCrashAftermathPage(CB3CrashAftermathPage *screen);   // 0x00072A30

// FUNCTION: 0x00026050 ?Update@CB3OfflineSingleCrashLogic@@UAEXXZ
// Slot 2 of the crash modes, once per frame: the intro of the junction, then the track loads
// (m_loadingTrack), the screen with the event's goals (OnIntroFinished, when it closes, leads on to the run), the run and the
// crash, the aftermath screen, or a pause before the menus. Every state ends with the update of the racers' scores.
// Must stay: the do-while loop over the racers, the place of `anyCrashing`, and the (char) cast.
void CB3OfflineSingleCrashLogic::Update()
{
    CONV_ALIGN_NEED();
    static_cast<CModeSlots *>(static_cast<CB3StageLogic *>(this))->UpdateSlots();
    int numRacers = g_raceState.numRacers;
    int i;
    switch (m_state) {
    case CRASHMODE_INTRO:
        // First the camera's flight over the junction, behind it the loading screen; then the track, and its info screen.
        if (m_loadingTrack) {
            SetCrashMusic();
            if (g_worldReady) {
                CStateMachine *flow0 = &g_playerFlows[0];
                flow0->Notify(CAMEVENT_INTRO, 0);
                CStateMachine *flow1 = &g_playerFlows[1];
                flow1->Notify(CAMEVENT_INTRO, 0);
                g_menuFlow.SetState(kMenuStateChallengeInfo, 0);
                m_state = CRASHMODE_INFO;
                m_loadingTrack = false;
                g_ambientMuted = true;
                if (g_game.IsSplitScreen())
                    g_graphicsManager.SetSplitViews();
                g_raceClockHeld = true;
                if (g_raceClock.m_running) {
                    g_raceClock.Update();
                    g_raceClock.m_running = false;
                }
            }
        } else {
            g_musicPlayer.SetModeOol(MUSICMODE_PRE_RACE);
            if (!m_introStarted) {
                g_menuFlow.SetState(kMenuStateCrashIntro, 0);
                m_introStarted = true;
                m_titleClosed = false;
            }
            if ((char)NoIntroRunning()) {
                if (g_musicPlayer.m_state == MUSICSTATE_OFF) {
                    if (!m_titleClosed) {
                        FeExitScreen();
                        m_titleClosed = true;
                    }
                }
            }
        }
        break;
    case CRASHMODE_INFO:
        SetCrashMusic();
        if (!g_graphicsManager.m_hudOn)
            g_graphicsManager.m_hudOn = true;
        break;
    case CRASHMODE_RUN:
        SetCrashMusic();
        i = 0;
        if (i < numRacers) {
            do {
                CRacer *r = g_raceState.racers[i];
                if (r->progress.startTime < 0.0f)
                    r->progress.startTime = krStartCountdown;
            } while (++i < numRacers);
        }
        // slow motion for a while after the car has thrown up a traffic car (OnNonFatalCollision)
        if (m_slowMotionArmed) {
            float t = g_worldTime - m_slowMotionStart;
            if (t > krShowDelay) {
                g_raceClockNewRate = 1;
                g_soundPitchScale = 1.0f;
                m_slowMotionStart = -1.0f;
                m_slowMotionArmed = false;
            } else if (t > 0.0f) {
                g_raceClockNewRate = 6;
                g_soundPitchScale = 0.75f;
            }
        }
        {
            // has every player at this console finished?
            bool allDone = true;
            for (int i = 0; i < g_raceState.numLocal; i++) {
                CRacer *r = &g_raceState.racerPool[i];
                CStateMachine *flow = &g_playerFlows[i];
                if (!r->progress.crashing && r->progress.state == RACESTATE_FINISHED) {
                    flow->Notify(CAMEVENT_OUTRO, 0);
                    r->progress.watching = true;
                }
                if (r->progress.state != RACESTATE_FINISHED)
                    allDone = false;
            }
            // everybody has finished: a white flash, and at its brightest the game goes on
            bool finish = allDone;
            if (allDone && !g_replayPlaying) {
                CScreenFlash *t = reinterpret_cast<CScreenFlash *>(&g_effectsManager);
                if (t->m_mode == CScreenFlash::FLASH_NONE) {
                    t->m_time = 0.0f;
                    t->m_mode = CScreenFlash::FLASH_WHITE;
                    t->m_duration = 0.5f;
                    finish = false;
                } else if (t->m_mode == CScreenFlash::FLASH_WHITE && !(t->m_time > t->m_duration * 0.5f)) {
                    finish = false;
                }
            }
            if (finish) {
                bool anyCrashing = false;
                if (m_slowMotionArmed) {
                    g_raceClockNewRate = 1;
                    g_soundPitchScale = 1.0f;
                    m_slowMotionStart = -1.0f;
                    m_slowMotionArmed = false;
                }
                if (!g_replayPlaying && g_raceState.numLocal > 0) {
                    for (int i = 0; i < g_raceState.numLocal; i++) {
                        if ((&g_player1Crashing)[i * 0x27E0])
                            anyCrashing = true;
                    }
                }
                if (anyCrashing) {
                    // too few cars crashed: straight to the menus; else the aftermath screen over the stopped world
                    if (g_raceState.racerPool[0].progress.finalScore.carsCrashed < g_currentEvent->m_crashBreakerCars - 2) {
                        m_stageFinished = true;
                        if (!g_replayPlaying) {
                            g_game.current->owner->OnChallengeFinishDriving();
                            OnRaceFinished(g_raceRequest);
                            g_menuFlow.SetState(kMenuStateEventFinished, 0);
                        }
                    } else {
                        g_hudManager.hudLayout = HUDTYPE_NONE;
                        g_hudManager.Setup();
                        m_state = CRASHMODE_AFTERMATH;
                        PrepareCrashAftermathPage(&g_crashAftermathPage);
                        StartAftermathCamera();
                        CrashScoreRefresh(&g_crashScore);
                        g_raceClockNewRate = 1;
                        g_soundPitchScale = 1.0f;
                        m_slowMotionStart = -1.0f;
                        m_slowMotionArmed = false;
                        g_game.stopWorldRequest = true;
                        if (!g_replayPlaying) {
                            g_crashSceneActive = true;
                            g_aftermathTint = true;
                        }
                    }
                } else {
                    m_finishTime = g_worldTime;
                    m_state = CRASHMODE_PAUSE;
                }
            } else if (g_game.pausedBy == -1 && !g_replayPlaying) {
                for (char p = 0; p < 2; p++) {
                    if ((&g_player1Active)[p * 0x24]) {
                        if (g_game.input.StartButtonPressed(true, p))
                            g_game.pauseRequest = p;
                    }
                }
            }
        }
        break;
    case CRASHMODE_PAUSE:
        if (g_worldTime - m_finishTime > krResultTime) {
            m_stageFinished = true;
            if (!g_replayPlaying)
                ReturnToFrontEnd();
            m_state = CRASHMODE_OVER;
        }
        break;
    }
    for (int i = 0; i < numRacers; i++)
        ScoreUpdate(&g_raceState.racers[i]->progress);
}

// FUNCTION: 0x00026890 ?Release@CB3OfflineSingleCrashLogic@@UAEXXZ
void CB3OfflineSingleCrashLogic::Release() { m_stageFinished = false; m_state = 0; m_worldPrepared = false; }

// FUNCTION: 0x000268a0
int CB3OfflineSingleCrashLogic::GetTitleType()
{
    CChallenge *owner = g_game.current->owner;
    if (owner) {
        switch (owner->type) {
        case CHALLENGETYPE_SINGLE:
            return EVENTTITLE_SINGLE_CRASH;
        case CHALLENGETYPE_SERIES:
            return EVENTTITLE_CRASH;
        case CHALLENGETYPE_CRASH_TOURNAMENT:
            return EVENTTITLE_CRASH_PARTY;
        }
    }
    return EVENTTITLE_SINGLE_CRASH;
}

// FUNCTION: 0x000268d0 ?OnIntroFinished@CB3OfflineSingleCrashLogic@@UAEXXZ
// The info screen closes: the run begins. The four derived crash modes use it too.
void CB3OfflineSingleCrashLogic::OnIntroFinished()
{
    ChangeState(&g_menuFlow, kMenuStateGame, 0);
    m_state = CRASHMODE_RUN;
    CStateMachine *flow0 = &g_playerFlows[0];
    flow0->Notify(CAMEVENT_IN_GAME, 0);
    CStateMachine *flow1 = &g_playerFlows[1];
    flow1->Notify(CAMEVENT_IN_GAME, 0);
    g_raceClockHeld = false;
    if (!g_waitsForTrack && !g_raceClock.m_running) {
        g_raceClock.Update();
        g_raceClock.m_running = true;
    }
    g_ambientMuted = false;
}

// FUNCTION: 0x000269a0
void CB3OfflineSingleCrashLogic::StartLoadingTrack()
{
    g_game.state = GAMESTATE_LOAD_WORLD;
    g_worldReady = false;
    g_crashSceneActive = false;
    m_loadingTrack = true;
}

// FUNCTION: 0x000269c0 ?GetHUDType@CB3OfflineSingleCrashLogic@@UAEHXZ
int CB3OfflineSingleCrashLogic::GetHUDType() { return HUDTYPE_CRASH; }

// FUNCTION: 0x000269d0
// The player's crash is over, and with it their event, unless they had already finished. The wrecks stay where they are.
bool CB3OfflineSingleCrashLogic::ClearUpCrash(int racerIndex)
{
    CRacer *racer = g_raceState.racers[racerIndex];
    int reason = racer->progress.finalScore.finishReason;
    if (reason != FINISH_FINISHED && reason != FINISH_OUT)
        racer->Retire(FINISH_CRASHED);
    g_raceClockNewRate = 1;
    g_soundPitchScale = 1.0f;
    m_slowMotionStart = -1.0f;
    m_slowMotionArmed = false;
    return false;
}

// FUNCTION: 0x00026a30
bool CB3OfflineSingleCrashLogic::StartReplay()
{
    m_stageFinished = false;
    m_state = CRASHMODE_RUN;
    CStateMachine *flow0 = &g_playerFlows[0];
    flow0->Notify(CAMEVENT_REPLAY, 0);
    CStateMachine *flow1 = &g_playerFlows[1];
    flow1->Notify(CAMEVENT_REPLAY, 0);
    return true;
}

// The kick of OnNonFatalCollision. ONLY-MATCHING: must stay a helper, so that OnNonFatalCollision itself has no aligned local.
static __forceinline void KickSlotCar(CSlotCar *car)
{
    CVec4 dir;
    dir = kPartAxisY;
    car->FireAirRamWithDirection(RAM_LIFT, 0.5f, &dir);
    car->FireAirRamWithDirection(RAM_PUSH, 1.6f, &((CCarEntity *)car)->m_matrix->row[2]);
}

// FUNCTION: 0x00026a70 ?OnNonFatalCollision@CB3OfflineSingleCrashLogic@@UAEXPAUCCarEntity@@PAUCB3TrafficVehicle@@@Z
// Slot 21: a car has hit a traffic vehicle without crashing. If it is the one scripted vehicle of the event (trafficcar.h) and still
// whole, it is made to crash and thrown up and forwards, a short slow motion begins, and the car that hit it goes on: no hits with
// cars in this frame (m_collisionOff), and m_trafficInvulnerable for a while.
void CB3OfflineSingleCrashLogic::OnNonFatalCollision(CCarEntity *hitter, CB3TrafficVehicle *vehicle)
{
    HandleNonFatalCollision(&hitter->m_racer->progress, (int)vehicle);
    unsigned char flags = vehicle->m_flags;
    if ((flags & TRAFFICFLAG_SCRIPTED) && !(flags & TRAFFICFLAG_CRASHED)) {
        unsigned char state = hitter->m_collisionOff | 2;
        hitter->m_trafficInvulnerable = true;
        hitter->m_collisionOff = state;
        hitter->m_trafficInvulnerableTime = g_worldTime;
        CSlotCar *car = InduceTrafficVehicleCrash(&g_carMgr, (CRacer *)vehicle, (CRacer *)hitter, 0);
        KickSlotCar(car);
        m_slowMotionStart = g_worldTime + krNextStepDelay;
        m_slowMotionArmed = true;
    }
}

// FUNCTION: 0x00026b40 ?HasStageFinished@CB3OfflineSingleCrashLogic@@UAE_NXZ
bool CB3OfflineSingleCrashLogic::HasStageFinished() { return m_stageFinished; }

// FUNCTION: 0x00026b50
void CB3OfflineSingleCrashLogic::OnPostCrashReset(CCarEntity *car)
{
    CRacer *racer = car->m_racer;
    if (racer->progress.kind == RACERKIND_PLAYER) {
        int player = racer->progress.playerIndex;
        m_timerB[player] = 4.0f;
        m_timerC[player] = 4.0f;
    }
}

// FUNCTION: 0x00026b90 ?OnTakedown@CB3OfflineBurningLapLogic@@UAEXPAUCRacer@@0@Z
void CB3OfflineBurningLapLogic::OnTakedown(CRacer *victim, CRacer *attacker) { CModeSlotsBase::OnTakedown(victim, attacker); }
// The crash modes' own, the same body once more; the linker folds the two.
void CB3OfflineSingleCrashLogic::OnTakedown(CRacer *victim, CRacer *attacker) { CModeSlotsBase::OnTakedown(victim, attacker); }

// The single crash's and the crash party's (slot 18 of 0x3A9170 and 0x3A9650), the body of COnlineCrashMode's 0x2BFE0 once more; the linker folds the two.
void CB3OfflineSingleCrashLogic::OnCrashStart(CCarEntity *car, const CRaceResult *result)
{
    HandleCrashStart(result, &car->m_racer->progress);
    m_crashNode[car->m_racer->progress.slot] = car->m_racer->progress.roadNode;
}

// FUNCTION: 0x00026ba0 ?OnRaceCarCollision@CB3OfflineSingleCrashLogic@@UAE_NHPAUCCarEntity@@0M@Z
bool CB3OfflineSingleCrashLogic::OnRaceCarCollision(int, CCarEntity *, CCarEntity *, float) { return true; }

// FUNCTION: 0x00026bb0 ?GetGameModeScore@CB3OfflineSingleCrashLogic@@UAEXHPBUCB3FinishedScore@@PAH@Z
void CB3OfflineSingleCrashLogic::GetGameModeScore(int, const CB3FinishedScore *score, int *out)
{
    *out = score->crashDamage;
}

// FUNCTION: 0x00026bd0
void CB3OfflineSingleCrashLogic::OnWorldPrepared()
{
    CB3StageLogic::OnWorldPrepared();
    for (int i = 0; i < g_raceState.numLocal; i++)
        g_raceState.racerPool[i].progress.timeLimit = krCrashTimeLimit;
}

// FUNCTION: 0x00026c10 ?IsAftermathPlaying@CB3OfflineSingleCrashLogic@@UAE_NXZ
bool CB3OfflineSingleCrashLogic::IsAftermathPlaying() { if (m_state == CRASHMODE_AFTERMATH) return true; return false; }

// FUNCTION: 0x00026c20 ?EndEvent@CB3OfflineSingleCrashLogic@@QAEXXZ
// The aftermath screen is left: the event is over, and unless a replay runs its results go to the menus.
void CB3OfflineSingleCrashLogic::EndEvent()
{
    m_stageFinished = true;
    g_game.runWorldRequest = true;
    bool replaying = g_replayPlaying;
    if (!replaying) {
        CStageBase *session = g_session;
        CChallenge *owner = session->owner;
#if defined(_M_IX86) && defined(_MSC_VER) && _MSC_VER < 1400
        // ONLY-MATCHING: owner->OnChallengeFinishDriving() (slot 7) through the vtable, with an argument that the callee does not
        // read.
        typedef void (__fastcall *FinishFn)(CChallenge *owner, void *unused);
        (*(FinishFn **)owner)[7](owner, session);
#else
        owner->OnChallengeFinishDriving();
#endif
        OnRaceFinished(&g_raceRequest);
        g_menuFlow.SetState(kEventFinishedStateId, 0);
    }
    if (g_session && g_session == &g_splitScreenStage)
        g_graphicsManager.SetSplitViews();
    g_crashSceneActive = false;
    g_aftermathTint = false;
}
