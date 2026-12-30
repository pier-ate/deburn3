// CModeSlots, the part of the offline modes that shows a takedown: for a few seconds (STakedownShow, one per player) the player's
// car is driven by the AI while the camera and the HUD show the car that was taken down.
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
#include "core/conv.h"
#include <string.h>

// The file's own constants, in the game's order. In seconds: STakedownShow::Update says what happens at 2.5, 2.8 and 4.8.
const float krShowTargetTime  = 2.5f;
const float krEarlyEndTime    = 2.8f;
const float krAiDriveTime     = 2.8f;
const float krSlotReleaseTime = 4.8f;
const float krSlotWindowTime  = 4.8f;
const float krTriggerMaxAge   = 1.5f;
const float krIdleTimeout     = 300.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants44(float r) { return r * krAiDriveTime + r * krSlotReleaseTime; }

// SetAIControlled 0x18CB60 (src/vehicle/vehiclemodel.cpp) for Release, which calls it with on = false.
// ONLY-MATCHING: the arm for `on` never runs, but must stay.
static __forceinline void SetAIControlledInline(CRacer *racer, bool on)
{
    if (on == racer->progress.aiControlled)
        return;
    racer->progress.aiControlled = on;
    if (on) {
        ((CB3AICar *)racer)->m_lastDriveDir = CVec4(_mm_setzero_ps());
        ((CB3AICar *)racer)->m_planner.Reset();
        return;
    }
    CCarEntity *car = racer->progress.car;
    car->m_crashResistance = 1.0f;
    car = racer->progress.car;
    if (car->m_powerslide == POWERSLIDE_OFF)
        car->m_powerslide = POWERSLIDE_NONE;
}

// A frame's idle time of the pads a player may use (CInput::IdleTime, 0x181C0, inlined).
static __forceinline float PadIdleTime(char player)
{
    float idle = 100000000.0f;
    CPad *list[kNumPads];
    g_game.input.GetPads(list, player);
    float now = g_timeNow;
    for (char i = 0; i < kNumPads; i++) {
        if (list[i]) {
            float t = now - list[i]->lastActive;
            if (t < idle)
                idle = t;
        }
    }
    return idle;
}

// FUNCTION: 0x00027670
bool CModeSlots::Prepare()
{
    for (int i = 0; i < 2; i++) {
        STakedownShow &s = m_takedownCameras[i];
        if (s.active)
            s.Release();
        s.time = -1.0f;
        s.active = false;
        s.armed = false;
        s.wasBoosting = false;
        s.target = 0;
    }
    return m_worldPrepared = true;
}

// FUNCTION: 0x000276c0
// ResetSlots: CModeSlots's own slot 9; the modes' StartReplay call it by its class name.
bool CModeSlots::StartReplay()
{
    for (int i = 0; i < 2; i++) {
        STakedownShow &s = m_takedownCameras[i];
        if (s.active)
            s.Release();
        s.time = -1.0f;
        s.active = false;
        s.armed = false;
        s.wasBoosting = false;
        s.target = 0;
    }
    return true;
}

// FUNCTION: 0x00027700 ?Update@CModeSlots@@UAEXXZ
// CModeSlots's own slot 2, per frame; the modes' Update call it by its class name. When nobody has touched a pad for five minutes,
// the game pauses as if player 0 had pressed START.
void CModeSlots::Update()
{
    for (int i = 0; i < 2; i++)
        m_takedownCameras[i].Update();
    if (PadIdleTime(0) > krIdleTimeout && PadIdleTime(1) > krIdleTimeout && !g_replayPlaying && !g_frontEndShared.m_screen)
        g_game.pauseRequest = 0;     // 0x4D5380: the player who asks for the pause
}

// Slot 3: the players' camera buttons, sent to the player's camera (race/incamerastate.cpp): X looks back as long as it is held
// (not while a takedown is shown), Y goes to the next view. g_pads are the pads of this console, g_padOfPlayer1
// the first of the numbers that say which pad a player uses (CInput::pads and padOfPlayer); nothing here is online.
// FUNCTION: 0x000277e0 ?UpdateCameras@CModeSlotsBase@@UAEXXZ
void CModeSlotsBase::UpdateCameras()
{
    if (!CanAdjustCameras())
        return;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        bool replaying = g_replayPlaying;
        CPad *pad = &g_pads[(&g_padOfPlayer1)[(char)i]];
        if (!replaying) {
            if (g_playerCars[i].m_buttons & CARBUTTON_SHIFT_DOWN_2) {
                if (!m_takedownCameras[i].armed) {
                    CStateMachine *flow = &g_playerFlows[i];
                    flow->Notify(CAMEVENT_LOOK_BACK, 0);
                }
            } else {
                if (pad->ButtonYPress() != 0.0f) {
                    CStateMachine *flow = &g_playerFlows[i];
                    flow->Notify(CAMEVENT_CHANGE_VIEW, 0);
                }
            }
        }
    }
}

// FUNCTION: 0x000278a0 ?IsUsingTakedownCamera@CB3StageLogic@@UAEEH@Z
unsigned char CB3StageLogic::IsUsingTakedownCamera(int player) { return ((CModeSlotsBase *)this)->m_takedownCameras[player].active; }

// FUNCTION: 0x000278b0 ?OnTakedown@CModeSlotsBase@@UAEXPAUCRacer@@0@Z
// Slot 23: counts the takedown for the goals and, if the option is on, starts showing it to the attacker's player.
void CModeSlotsBase::OnTakedown(CRacer *victim, CRacer *attacker)
{
    RecordGoals((const CRaceEvent *)victim, attacker);
    if (attacker->progress.kind == RACERKIND_PLAYER) {
        int player = attacker->progress.playerIndex;
        if (victim && g_options.takedownCamera && UseTakedownCamera(attacker, victim)) {
            if (m_takedownCameras[player].MayStart())
                m_takedownCameras[player].Start();
        }
    }
}

// Starts showing the player's last takedown: slow motion (a fifth of the speed), the camera goes to the other car, with pictures
// for a signature takedown, and the HUD changes to its takedown state.
// FUNCTION: 0x00027920 ?Start@STakedownShow@@QAEXXZ
void STakedownShow::Start()
{
    CRacer *racer = &g_raceState.racerPool[player];
    if (!active) {
        target = racer->progress.lastTakedown;
        active = true;
        armed = true;
        time = 0.0f;
        targetShown = false;
        wasBoosting = racer->progress.boostBar.m_boosting;
        g_raceClockNewRate = 5;
        int slot = target->progress.slot;
        if (racer->progress.combo.m_signature == -1)
            ((CStateMachine *)&g_playerFlows[player])->Notify(CAMEVENT_SHOW_TAKEDOWN, (int)&slot);
        else
            ((CStateMachine *)&g_playerFlows[player])->Notify(CAMEVENT_SHOW_SIGNATURE, (int)&slot);
        g_hudManager.players[player].SetState(3);      // HUDSTATE_TAKEDOWN (hud/hudwidget.h, which this file cannot include)
    }
}

// FUNCTION: 0x000279c0 ?Release@STakedownShow@@QAEXXZ
// Ends the showing and gives the car back to the player.
void STakedownShow::Release()
{
    CRacer *racer = &g_raceState.racerPool[player];
    racer->progress.crashProtected = false;
    SetAIControlledInline(racer, false);
    CCarEntity *car = (CCarEntity *)g_slotCars[racer->progress.slot].car;
    if (car->m_powerslide == POWERSLIDE_OFF)
        car->m_powerslide = POWERSLIDE_NONE;
    g_raceClockNewRate = 1;
    armed = false;
    active = false;
    target = 0;
    time = -1.0f;
}

// FUNCTION: 0x00027a60 ?MayStart@STakedownShow@@QAE_NXZ
// May the showing start? The other car must have crashed at most 1.5 s ago, and the player's own must not have.
bool STakedownShow::MayStart()
{
    CRacer *racer = &g_raceState.racerPool[player];
    CRacer *t = racer->progress.lastTakedown;
    if (t && t->progress.crashing && !racer->progress.crashing && !active && t != target) {
        float d = t->progress.time - t->progress.crashTime;
        if (d >= 0.0f && d <= krTriggerMaxAge)
            return true;
    }
    return false;
}

// FUNCTION: 0x00027ad0 ?Update@STakedownShow@@QAEXXZ
// The showing of a takedown, per frame. After 2.5 s the camera and the HUD go back to the player's own car; until 2.8 s the AI
// drives it (boosting if the player was) and time runs slowly; until 4.8 s neither walls nor traffic make it crash
// (m_collisionOff). It ends early when the player's race is over or they crash.
void STakedownShow::Update()
{
    if (!active)
        return;
    time = g_timeStep + time;
    CRacer *racer = &g_raceState.racerPool[player];
    if (racer->progress.state == RACESTATE_FINISHED || racer->progress.crashing) {
        Release();
        return;
    }
    int targetSlot = -1;
    if (target)
        targetSlot = target->progress.slot;
    if (!(krSlotWindowTime > time)) {
        Release();
        return;
    }
    bool beforeWindowEnd = time < krSlotWindowTime;
    bool beforeEarlyEnd = krEarlyEndTime > time;
    bool aiMode = krEarlyEndTime > time;
    if (racer->progress.aiControlled && !beforeEarlyEnd) {
        CCarEntity *car = (CCarEntity *)g_slotCars[racer->progress.slot].car;
        if (car->m_powerslide == POWERSLIDE_OFF)
            car->m_powerslide = POWERSLIDE_NONE;
    }
    SetAIControlled((CB3AICar *)racer, beforeEarlyEnd);
    g_raceClockNewRate = aiMode ? 5 : 1;
    if (!targetShown && time >= krShowTargetTime && targetSlot != -1) {
        ((CStateMachine *)&g_playerFlows[player])->Notify(CAMEVENT_END_TAKEDOWN, (int)&targetSlot);
        g_hudManager.players[player].SetState(1);      // HUDSTATE_DRIVING
        targetShown = true;
    }
    if (armed && time >= krShowTargetTime && targetSlot != -1)
        armed = false;
    if (beforeEarlyEnd) {
        if (wasBoosting && !racer->progress.boostBar.m_locked)
            racer->progress.wantsBoost = true;
        racer->progress.crashProtected = beforeWindowEnd;
    } else if (beforeWindowEnd) {
        CCarEntity *car = (CCarEntity *)g_slotCars[racer->progress.slot].car;
        car->m_collisionOff |= 0x18;
    }
}
