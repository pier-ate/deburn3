// A player's camera state while racing (vtable 0x3A9398, race/playerflow.h): chooses between the player's two views,
// look back, and the look at a car he has taken down.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/inobject.h"
#include "race/playerflow.h"
#include "frontend/fefade.h"

// FUNCTION: 0x00168360
// Enters the view of the car the player has chosen.
void Flow_PickSubState(CB3PlayerCameraManager *flow)
{
    if (flow->m_viewState == CAMVIEW_BEHIND)
        flow->SetActiveBehaviour(CAMVIEW_BEHIND);
    else
        flow->SetActiveBehaviour(CAMVIEW_BUMPER);
}

// The context of the messages is the CB3PlayerCameraManager.
#include "race/incamerastate.h"
#include "cg1/statemachine.h"
#include "camera/cameratuning.h"   // CChaseState::Setup 0x15EF20
#include "camera/flowblend.h"      // CB3BehaviourEffect::Start 0x15B690
#include "fx/effectsmanager.h"     // StartScreenFlash 0x188720
#include "audio/audiogame.h"       // CAudioGame::StartTakeLoop 0x13F2C0
#include "audio/carscrape.h"       // PlayFlash 0x1419F0
#include "game/racers.h"           // g_raceState.racers (0x73A1A8)
#include "game/savegame.h"         // g_options (0x4AE1A0; +0x3D per-player view flag)

extern CB3EffectsManager  g_effectsManager;                     // 0x005A9A00 (its head is a timer)
#define g_worldAudioMgr IN_OBJECT(g_vehicleAudioMgr, 0, CAudioGame *)  // 0x0040E120
#define g_stopWorldRequest IN_OBJECT(g_game, 0x2e21d, bool *)  // 0x004D53BD CB3Game::stopWorldRequest
#define g_runWorldRequest IN_OBJECT(g_game, 0x2e21e, bool *)  // 0x004D53BE CB3Game::runWorldRequest
extern float g_soundPitchScale;                 // 0x003EBFD0
#define g_takeTimeLeft IN_OBJECT(g_soundMgr, 0x6b40, float *)  // 0x00411E50 (reset to 0 when the state is left)
#define g_racerSlotCars IN_OBJECT(g_world, 0x3c98c, char (*)[])  // 0x0064B38C g_racerSlots[i].m_object (stride 0x30)

// Must be taken at each use, not into locals.
static inline CB3BehaviourEffect *ShakeOf(CB3PlayerCameraManager *f) { return (CB3BehaviourEffect *)f->m_shake; }
static inline CChaseState *ChaseCameraOf(CB3PlayerCameraManager *f) { return (CChaseState *)f->m_chaseCamera; }

// CFlowTimer::Start (0x15D090, camera/blendcamera.cpp) as the game expands it here: starts the glide from view `from`
// to view `to`.
static __forceinline void StartTimer(CFlowTimer *t, int to, int curve, int from, float seconds, int mode)
{
    t->fromState = from;
    t->toState = to;
    t->curve = curve;
    t->mode = mode;
    t->duration = seconds;
    switch (mode) {
    case BLENDCLOCK_GAME:
        t->startTime = ((CB3PlayerCameraManager *)t->owner)->m_time;
        break;
    case BLENDCLOCK_REAL:
        t->startTime = ((CB3PlayerCameraManager *)t->owner)->m_timeNoSlowMo;
        break;
    case BLENDCLOCK_OWN:
        t->startTime = 0.0f;
        t->ownTime = 0.0f;
        break;
    }
    CB3PlayerCameraManager *flow = (CB3PlayerCameraManager *)t->owner;
    flow->m_flags &= ~(1ui64 << from);
    flow = (CB3PlayerCameraManager *)t->owner;
    if (flow->m_live)
        flow->m_states[CAMVIEW_BLEND]->Enter(flow->m_context);
    flow->m_flags |= PLAYERFLOW_BLENDING;
}

// A picture of a signature takedown is taken: a jolt of the camera, the flash over the screen and its sound.
static __forceinline void TakePicture(CB3PlayerCameraManager *flow)
{
    ShakeOf(flow)->Start(SHAKE_PICTURE, SHAKECLOCK_REAL);
    StartScreenFlash(&g_effectsManager.m_flash);
    PlayFlash();
}

static __forceinline int CurrentView(CB3PlayerCameraManager *flow)
{
    if (flow->TestFlag(CAMVIEW_BEHIND))
        return CAMVIEW_BEHIND;
    return flow->TestFlag(CAMVIEW_BUMPER) ? CAMVIEW_BUMPER : CAMVIEW_LOOK_BACK;
}

// Glides to the car taken down, whose slot `b` points to; setupMode is an EChaseSetup. Two expanded copies in the game.
static __forceinline void GlideToTakedown(CB3PlayerCameraStateInGame *self, CB3PlayerCameraManager *flow, int b, int setupMode)
{
    if (flow->TestFlag(CAMVIEW_SHAKE))
        flow->LeaveSubState(CAMVIEW_SHAKE);
    g_worldAudioMgr.StartTakeLoop();
    self->m_slot = *(int *)b;
    int mode = CurrentView(flow);
    ChaseCameraOf(flow)->Setup(self->m_slot, setupMode);
    StartTimer(&flow->m_timer, CAMVIEW_TAKEDOWN, BLENDCURVE_VERY_SMOOTH, mode, 0.5f, BLENDCLOCK_REAL);
}

// FUNCTION: 0x00168380 ?OnMessage@CB3PlayerCameraStateInGame@@UAEXHHHH@Z
// The camera events (ECameraEvent) that do not go to another state: the start of the boost shakes, changing the view is
// remembered in the options, and the takedown events show the car taken down. A signature takedown stops the world
// for two pictures with a flash: the first when the camera has arrived, the second 1.5 s after the start, from the side.
void CB3PlayerCameraStateInGame::OnMessage(int msg, int context, int a, int b)
{
    CB3PlayerCameraManager *flow = (CB3PlayerCameraManager *)context;
    switch (msg) {
    case STATEMSG_INIT:
        m_random.b = 0x02B9D6F8;
        m_random.a = (int)0xFD462907;
        return;
    case STATEMSG_ENTER:
        m_lookBack = false;
        if (((CState *)a)->m_id != CAMSTATE_ROLLING_START)
            Flow_PickSubState(flow);
        m_phase = PHASE_DRIVING;
        return;
    case STATEMSG_UPDATE:
        if (m_phase == PHASE_SIGNATURE) {
            float t = (float)g_lastStepFrames * g_timeStep + m_time;
            m_time = t;
            if (!flow->TestFlag(CAMVIEW_BLEND) && m_numPictures == 0) {
                m_numPictures = 1;
                g_stopWorldRequest = true;
                TakePicture(flow);
            } else if (t > 1.5f && m_numPictures == 1) {
                m_numPictures = 2;
                ChaseCameraOf(flow)->Setup(m_slot, CHASE_FROM_SIDE);
                flow->SetActiveBehaviour(CAMVIEW_TAKEDOWN);
                TakePicture(flow);
            }
        }
        if (flow->TestFlag(CAMVIEW_LOOK_BACK) && !m_lookBack)
            Flow_PickSubState(flow);
        m_lookBack = false;
        return;
    case STATEMSG_NOTIFY:
        // The order of the cases must stay (jump table 0x1689EC, byte map 0x168A20).
        switch (a) {
        case CAMEVENT_REPLAY: flow->SetState(CAMSTATE_REPLAY, b); return;
        case CAMEVENT_CRASH_MODE:
            flow->SetState(CAMSTATE_CRASH_MODE, *(int *)(g_racerSlotCars + flow->m_racer * 0x30));
            return;
        case CAMEVENT_CHANGE_VIEW:
        if (g_frontEndShared.m_inGameMenu)
            return;
        if (flow->TestFlag(CAMVIEW_BEHIND)) {
            flow->m_viewState = CAMVIEW_BUMPER;
            *(&g_options.chaseView1 + flow->m_index) = false;   // must not be written `(&chaseView1)[i]`
            Flow_PickSubState(flow);
        } else if (flow->TestFlag(CAMVIEW_BUMPER)) {
            flow->m_viewState = CAMVIEW_BEHIND;
            *(&g_options.chaseView1 + flow->m_index) = true;
            Flow_PickSubState(flow);
        }
        return;
    case CAMEVENT_LOOK_BACK:
        if (!flow->TestFlag(CAMVIEW_LOOK_BACK))
            flow->SetActiveBehaviour(CAMVIEW_LOOK_BACK);
        m_lookBack = true;
        return;
        case CAMEVENT_SHOW_TAKEDOWN:
            GlideToTakedown(this, flow, b, CHASE_CIRCLE);
            return;
        case CAMEVENT_END_TAKEDOWN:
            StartTimer(&flow->m_timer, flow->m_viewState, BLENDCURVE_VERY_SMOOTH, CAMVIEW_TAKEDOWN, 0.5f, BLENDCLOCK_REAL);
            if (m_phase == PHASE_SIGNATURE) {
                m_phase = PHASE_DRIVING;
                g_runWorldRequest = true;
            }
            return;
        case CAMEVENT_SHOW_SIGNATURE:
            GlideToTakedown(this, flow, b, CHASE_FROM_BEHIND);
            m_phase = PHASE_SIGNATURE;      // only this copy has the two pictures (game 0x168526)
            m_numPictures = 0;
            m_time = 0.0f;
            return;
        case CAMEVENT_BOOST:
            if (flow->TestFlag(CAMVIEW_BEHIND) || flow->TestFlag(CAMVIEW_BUMPER)) {
                CRacer *racer = g_raceState.racers[flow->m_racer];
                ShakeOf(flow)->Start(SHAKE_BOOST, SHAKECLOCK_GAME);
                float f = racer->progress.boostBar.m_carried - 1.0f;
                ShakeOf(flow)->m_strength = 1.0f - f * f;
            }
            return;
        case CAMEVENT_INTRO:    flow->SetState(CAMSTATE_INTRO, b); return;
        case CAMEVENT_OUTRO:    flow->SetState(CAMSTATE_OUTRO, b); return;
        case CAMEVENT_EDITOR:   flow->SetState(CAMSTATE_EDITOR, b); return;
        case CAMEVENT_INACTIVE: flow->SetState(CAMSTATE_INACTIVE, b); return;
        }
        return;
    case STATEMSG_LEAVE:                    // must be the last case
        g_takeTimeLeft = 0.0f;
        g_soundPitchScale = 1.0f;
        g_runWorldRequest = true;
        return;
    }
}
