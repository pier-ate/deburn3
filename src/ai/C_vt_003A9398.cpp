// Per-player flow state helper (config/tu_split.csv tu 452, 0x168360-0x168A40). Placeholder names.
#include "race/playerflow.h"

// FUNCTION: 0x00168360
// Called from the state at 0x168380 (flow in EAX): picks a sub-state from the mode field at
// +0xC3C (TODO(merge): CPlayerFlow +0xC38..0xC3F is unnamed padding).
void Flow_PickSubState(CPlayerFlow *flow)
{
    if (*(int *)((char *)flow + 0xC3C) == 2)
        flow->Func_167CE0(2);
    else
        flow->Func_167CE0(5);
}

#ifdef B3_MVP
// MVP draft (mvploop21) of the in-race flow state (vtable 0x3A9398; relocation 0x3A9398 -> 0x168380).
// Written from the disassembly; not checked in a harness. The context is the CPlayerFlow (this TU's
// sub-state helpers take it in ESI/EAX). Sub-state numbers: 1 = the chase camera after the start, 2/5 =
// the two views Flow_PickSubState picks from +0xC3C, 4 = look back (notify 8), 10 = the timer's blend view.
#include "cg1/statemachine.h"
#include "camera/cameratuning.h"   // CChaseState::Setup 0x15EF20
#include "camera/flowblend.h"      // C_vt_003AA118::Start 0x15B690
#include "physics/corona.h"        // ArmTimer 0x188720
#include "audio/audiogame.h"       // CAudioGame::StartTakeLoop 0x13F2C0
#include "audio/ambientaudio.h"    // PlayMenuLoop 0x1419F0
#include "game/racers.h"           // g_raceState.racers (0x73A1A8)
#include "game/savegame.h"         // g_options (0x4AE1A0; +0x3D per-player view flag)

extern CCoronaFx  g_fx;                     // 0x005A9A00 (its head is a timer)
extern CAudioGame g_audioGame40E120;        // 0x0040E120
extern int   g_audio4D53AC;                 // 0x004D53AC (frame count of the last step)
extern float g_timeStep;                    // 0x004AE1FC (frame time, seconds)
extern bool  g_camFlag1;                    // 0x004D53BD
extern bool  g_camFlag2;                    // 0x004D53BE
extern float g_audio3EBFD0;                 // 0x003EBFD0
extern float g_flow411E50;                  // 0x00411E50 (reset to 0 when the state is left)
extern bool  g_feFlag_55927E;               // 0x0055927E
extern char  g_racerSlotObjs64B38C[];       // 0x0064B38C g_racerSlots[i].m_object (stride 0x30)

class C_vt_003A9398 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);

    CgsID m_next;                           // +0x18 (set by Init, not read here)
    float m_time;                           // +0x20 time since the start view began (state 2)
    int   m_phase;                          // +0x24 2 = start view running
    int   m_step;                           // +0x28 0, 1 (flag set), 2 (chase camera entered)
    int   m_slot;                           // +0x2C chase camera slot (from the notify's b)
    bool  m_lookBack;                       // +0x30 notify 8 this frame
};

static inline char *MvpFlowAt(CPlayerFlow *f, int ofs) { return (char *)f + ofs; }

// The flow-timer view (sub-state 10) the notifies 9/10/11 start: blend parameters, sub-state bit
// `clearBit` cleared, sub-state 10 entered when sub-states are live, bit 10 set.
static void MvpStartTimerView(CPlayerFlow *flow, int a94, int a90, int clearBit)
{
    CPlayerFlow *owner = *(CPlayerFlow **)MvpFlowAt(flow, 0xA80);
    *(int *)MvpFlowAt(flow, 0xA94) = a94;
    *(int *)MvpFlowAt(flow, 0xAA0) = 1;
    *(int *)MvpFlowAt(flow, 0xAA4) = 1;
    *(float *)MvpFlowAt(flow, 0xA88) = 0.5f;
    *(int *)MvpFlowAt(flow, 0xA90) = a90;
    *(int *)MvpFlowAt(flow, 0xA84) = *(int *)MvpFlowAt(owner, 0xC2C);
    owner->m_flags &= ~((unsigned __int64)1 << clearBit);
    owner = *(CPlayerFlow **)MvpFlowAt(flow, 0xA80);
    if (owner->m_c44)
        owner->m_states[10]->Enter(owner->m_context);
    owner->m_flags |= 0x400;
}

static int MvpViewMode(CPlayerFlow *flow)
{
    if (flow->TestFlag(2))
        return 2;
    return flow->TestFlag(5) ? 5 : 4;
}

// FUNCTION: 0x00168380 (NONMATCHING MVP draft; B3_MVP only, not built in the harness)
void C_vt_003A9398::OnMessage(int msg, int context, int a, int b)
{
    CPlayerFlow *flow = (CPlayerFlow *)context;
    C_vt_003AA118 *blend = (C_vt_003AA118 *)MvpFlowAt(flow, 0x500);
    CChaseState *chase = (CChaseState *)MvpFlowAt(flow, 0x2F0);
    switch (msg) {
    case STATEMSG_INIT:
        m_next = 0xFD46290702B9D6F8ui64;
        return;
    case STATEMSG_LEAVE:
        g_flow411E50 = 0.0f;
        g_audio3EBFD0 = 1.0f;
        g_camFlag2 = true;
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
            bool start = false;
            if (!flow->TestFlag(10) && m_step == 0) {
                m_step = 1;
                g_camFlag1 = true;
                start = true;
            } else if (t > 1.5f && m_step == 1) {
                m_step = 2;
                chase->Setup(m_slot, 0);
                flow->Func_167CE0(1);
                start = true;
            }
            if (start) {
                blend->Start(1, 1);
                ArmTimer((SFxTimer *)&g_fx);
                PlayMenuLoop();
            }
        }
        if (flow->TestFlag(4) && !m_lookBack)
            Flow_PickSubState(flow);
        m_lookBack = false;
        return;
    case STATEMSG_NOTIFY:
        break;
    default:
        return;
    }
    switch (a) {
    case 0:
        if (flow->TestFlag(2) || flow->TestFlag(5)) {
            CRacer *racer = g_raceState.racers[flow->m_racer];
            blend->Start(3, 0);
            float f = *(float *)((char *)racer + 0x11B8) - 1.0f;
            *(float *)MvpFlowAt(flow, 0x514) = 1.0f - f * f;
        }
        return;
    case 7:
        if (g_feFlag_55927E)
            return;
        if (flow->TestFlag(2)) {
            *(int *)MvpFlowAt(flow, 0xC3C) = 5;
            (&g_options.flag3D)[flow->m_index] = false;
            Flow_PickSubState(flow);
        } else if (flow->TestFlag(5)) {
            *(int *)MvpFlowAt(flow, 0xC3C) = 2;
            (&g_options.flag3D)[flow->m_index] = true;
            Flow_PickSubState(flow);
        }
        return;
    case 8:
        if (!flow->TestFlag(4))
            flow->Func_167CE0(4);
        m_lookBack = true;
        return;
    case 9:
    case 0xB: {
        if (flow->TestFlag(0xF))
            flow->LeaveSubState(0xF);
        g_audioGame40E120.StartTakeLoop();
        m_slot = *(int *)b;
        int mode = MvpViewMode(flow);
        chase->Setup(m_slot, a == 9 ? 2 : 1);
        MvpStartTimerView(flow, 1, mode, mode);
        m_phase = 2;
        m_step = 0;
        m_time = 0.0f;
        return;
    }
    case 0xA:
        MvpStartTimerView(flow, *(int *)MvpFlowAt(flow, 0xC3C), 1, 1);
        if (m_phase == 2) {
            m_phase = 0;
            g_camFlag2 = true;
        }
        return;
    case 0xE:  flow->SetState(0xBA38E6DC828A38A1ui64, b); return;
    case 0xF:  flow->SetState(0xBA38E6DCF8C737FFui64, b); return;
    case 0x12: flow->SetState(0xBA38E7C8878337FFui64, b); return;
    case 0x14: flow->SetState(0xBA38E82B9CC11F7Fui64, b); return;
    case 0x15:
        flow->SetState(0xBA38E5FB73BF9888ui64, *(int *)(g_racerSlotObjs64B38C + flow->m_racer * 0x30));
        return;
    case 0x16: flow->SetState(0xBA38E63A96099FBFui64, b); return;
    }
}
#endif // B3_MVP
