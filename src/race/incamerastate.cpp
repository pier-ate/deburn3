// A player's camera state while racing (vtable 0x3A9398, race/playerflow.h): chooses between the player's two views,
// look back, and the views at the start and for special moments. Names are placeholders.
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
// Enters one of the two views of the player's car, by the field at +0xC3C (not named in CB3PlayerCameraManager yet).
void Flow_PickSubState(CB3PlayerCameraManager *flow)
{
    if (*(int *)((char *)flow + 0xC3C) == 2)
        flow->SetActiveBehaviour(2);
    else
        flow->SetActiveBehaviour(5);
}

// The context of the messages is the CB3PlayerCameraManager. Sub-state numbers: 1 = the chase camera after the start, 2/5 =
// the two views Flow_PickSubState picks from +0xC3C, 4 = look back (notify 8), 10 = the timer's blend view.
#include "race/incamerastate.h"
#include "cg1/statemachine.h"
#include "camera/cameratuning.h"   // CChaseState::Setup 0x15EF20
#include "camera/flowblend.h"      // CB3BehaviourEffect::Start 0x15B690
#include "physics/corona.h"        // ArmTimer 0x188720
#include "audio/audiogame.h"       // CAudioGame::StartTakeLoop 0x13F2C0
#include "audio/ambientaudio.h"    // PlayMenuLoop 0x1419F0
#include "game/racers.h"           // g_raceState.racers (0x73A1A8)
#include "game/savegame.h"         // g_options (0x4AE1A0; +0x3D per-player view flag)

extern CB3EffectsManager  g_effectsManager;                     // 0x005A9A00 (its head is a timer)
#define g_audioGame40E120 IN_OBJECT(g_vehicleAudioMgr, 0, CAudioGame *)  // 0x0040E120
#define g_camFlag1 IN_OBJECT(g_game, 0x2e21d, bool *)  // 0x004D53BD
#define g_camFlag2 IN_OBJECT(g_game, 0x2e21e, bool *)  // 0x004D53BE
extern float g_audio3EBFD0;                 // 0x003EBFD0
#define g_flow411E50 IN_OBJECT(g_soundMgr, 0x6b40, float *)  // 0x00411E50 (reset to 0 when the state is left)
#define g_racerSlotObjs64B38C IN_OBJECT(g_world, 0x3c98c, char (*)[])  // 0x0064B38C g_racerSlots[i].m_object (stride 0x30)

static inline char *MvpFlowAt(CB3PlayerCameraManager *f, int ofs) { return (char *)f + ofs; }
// Must be taken at each use, not into locals.
static inline CB3BehaviourEffect *MvpBlend(CB3PlayerCameraManager *f) { return (CB3BehaviourEffect *)MvpFlowAt(f, 0x500); }
static inline CChaseState *MvpChase(CB3PlayerCameraManager *f) { return (CChaseState *)MvpFlowAt(f, 0x2F0); }

// CFlowTimer::Start (0x15D090, camera/blendcamera.cpp) as the game expands it here: starts the flow's timer view
// (sub-state 10) in place of sub-state i170.
static __forceinline void StartTimer(CFlowTimer *t, int i174, int i180, int i170, float f168, int mode)
{
    t->fromState = i170;
    t->toState = i174;
    t->curve = i180;
    t->mode = mode;
    t->duration = f168;
    switch (mode) {
    case 0:
        t->startTime = *(float *)(t->owner + 0xC28);
        break;
    case 1:
        t->startTime = *(float *)(t->owner + 0xC2C);
        break;
    case 2:
        t->startTime = 0.0f;
        t->ownTime = 0.0f;
        break;
    }
    CB3PlayerCameraManager *flow = (CB3PlayerCameraManager *)t->owner;
    flow->m_flags &= ~(1ui64 << i170);
    flow = (CB3PlayerCameraManager *)t->owner;
    if (flow->m_live)
        flow->m_states[10]->Enter(flow->m_context);
    flow->m_flags |= PLAYERFLOW_FLAG_400;
}

// The start view's blend, effect timer and sound.
static __forceinline void BeginStartView(CB3PlayerCameraManager *flow)
{
    MvpBlend(flow)->Start(1, 1);
    ArmTimer((SFxTimer *)&g_effectsManager);
    PlayMenuLoop();
}

static __forceinline int MvpViewMode(CB3PlayerCameraManager *flow)
{
    if (flow->TestFlag(2))
        return 2;
    return flow->TestFlag(5) ? 5 : 4;
}

// Notifies 9 and 0xB: the chase-camera take view (setupMode 2 / 1); two expanded copies in the game.
static __forceinline void MvpTakeView(CB3PlayerCameraStateInGame *self, CB3PlayerCameraManager *flow, int b, int setupMode)
{
    if (flow->TestFlag(0xF))
        flow->LeaveSubState(0xF);
    g_audioGame40E120.StartTakeLoop();
    self->m_slot = *(int *)b;
    int mode = MvpViewMode(flow);
    MvpChase(flow)->Setup(self->m_slot, setupMode);
    StartTimer(&flow->m_timer, 1, 1, mode, 0.5f, 1);
}

// FUNCTION: 0x00168380 ?OnMessage@CB3PlayerCameraStateInGame@@UAEXHHHH@Z
// Notify 7 changes the view (and remembers it in the options), 8 looks back, 9 and 0xB start a take view, 0xA ends it;
// the others go to another state. Only notify 0xB restarts the start-view timer; notify 9 does not.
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
        if (((CState *)a)->m_id != 0xBA38E8350DC6A797ui64)
            Flow_PickSubState(flow);
        m_phase = 0;
        return;
    case STATEMSG_UPDATE:
        if (m_phase == 2) {
            float t = (float)g_audio4D53AC * g_timeStep + m_time;
            m_time = t;
            if (!flow->TestFlag(10) && m_step == 0) {
                m_step = 1;
                g_camFlag1 = true;
                BeginStartView(flow);
            } else if (t > 1.5f && m_step == 1) {
                m_step = 2;
                MvpChase(flow)->Setup(m_slot, 0);
                flow->SetActiveBehaviour(1);
                BeginStartView(flow);
            }
        }
        if (flow->TestFlag(4) && !m_lookBack)
            Flow_PickSubState(flow);
        m_lookBack = false;
        return;
    case STATEMSG_NOTIFY:
        // The order of the cases must stay (jump table 0x1689EC, byte map 0x168A20).
        switch (a) {
        case 0x14: flow->SetState(0xBA38E82B9CC11F7Fui64, b); return;
        case 0x15:
            flow->SetState(0xBA38E5FB73BF9888ui64, *(int *)(g_racerSlotObjs64B38C + flow->m_racer * 0x30));
            return;
        case 7:
        if (g_feFade.m_inGameMenu)
            return;
        if (flow->TestFlag(2)) {
            *(int *)MvpFlowAt(flow, 0xC3C) = 5;
            *(&g_options.flag3D + flow->m_index) = false;   // must not be written `(&flag3D)[i]`
            Flow_PickSubState(flow);
        } else if (flow->TestFlag(5)) {
            *(int *)MvpFlowAt(flow, 0xC3C) = 2;
            *(&g_options.flag3D + flow->m_index) = true;
            Flow_PickSubState(flow);
        }
        return;
    case 8:
        if (!flow->TestFlag(4))
            flow->SetActiveBehaviour(4);
        m_lookBack = true;
        return;
        case 9:
            MvpTakeView(this, flow, b, 2);
            return;
        case 0xA:
            StartTimer(&flow->m_timer, *(int *)MvpFlowAt(flow, 0xC3C), 1, 1, 0.5f, 1);
            if (m_phase == 2) {
                m_phase = 0;
                g_camFlag2 = true;
            }
            return;
        case 0xB:
            MvpTakeView(this, flow, b, 1);
            m_phase = 2;                    // only this copy restarts the start-view timer (game 0x168526)
            m_step = 0;
            m_time = 0.0f;
            return;
        case 0:
            if (flow->TestFlag(2) || flow->TestFlag(5)) {
                CRacer *racer = g_raceState.racers[flow->m_racer];
                MvpBlend(flow)->Start(3, 0);
                float f = *(float *)((char *)racer + 0x11B8) - 1.0f;
                *(float *)MvpFlowAt(flow, 0x514) = 1.0f - f * f;
            }
            return;
        case 0xF:  flow->SetState(0xBA38E6DCF8C737FFui64, b); return;
        case 0x12: flow->SetState(0xBA38E7C8878337FFui64, b); return;
        case 0x16: flow->SetState(0xBA38E63A96099FBFui64, b); return;
        case 0xE:  flow->SetState(0xBA38E6DC828A38A1ui64, b); return;
        }
        return;
    case STATEMSG_LEAVE:                    // must be the last case
        g_flow411E50 = 0.0f;
        g_audio3EBFD0 = 1.0f;
        g_camFlag2 = true;
        return;
    }
}
