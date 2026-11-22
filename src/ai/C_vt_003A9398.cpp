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

// Draft (mvploop21, harness-visible since p557) of the in-race flow state (vtable 0x3A9398; relocation 0x3A9398 -> 0x168380).
// Written from the disassembly. The context is the CPlayerFlow (this TU's
// sub-state helpers take it in ESI/EAX). Sub-state numbers: 1 = the chase camera after the start, 2/5 =
// the two views Flow_PickSubState picks from +0xC3C, 4 = look back (notify 8), 10 = the timer's blend view.
#include "ai/C_vt_003A9398.h"
#include "cg1/statemachine.h"
#include "camera/cameratuning.h"   // CChaseState::Setup 0x15EF20
#include "camera/flowblend.h"      // C_vt_003AA118::Start 0x15B690
#include "physics/corona.h"        // ArmTimer 0x188720
#include "audio/audiogame.h"       // CAudioGame::StartTakeLoop 0x13F2C0
#include "audio/ambientaudio.h"    // PlayMenuLoop 0x1419F0
#include "game/racers.h"           // g_raceState.racers (0x73A1A8)
#include "game/savegame.h"         // g_options (0x4AE1A0; +0x3D per-player view flag)

extern CB3EffectsManager  g_effectsManager;                     // 0x005A9A00 (its head is a timer)
extern CAudioGame g_audioGame40E120;        // 0x0040E120
extern int   g_audio4D53AC;                 // 0x004D53AC (frame count of the last step)
extern float g_timeStep;                    // 0x004AE1FC (frame time, seconds)
extern bool  g_camFlag1;                    // 0x004D53BD
extern bool  g_camFlag2;                    // 0x004D53BE
extern float g_audio3EBFD0;                 // 0x003EBFD0
extern float g_flow411E50;                  // 0x00411E50 (reset to 0 when the state is left)
extern bool  g_feFlag_55927E;               // 0x0055927E
extern char  g_racerSlotObjs64B38C[];       // 0x0064B38C g_racerSlots[i].m_object (stride 0x30)

static inline char *MvpFlowAt(CPlayerFlow *f, int ofs) { return (char *)f + ofs; }
// esc526: taken at each use (the game reloads the flow per arm; locals at the top hoisted `lea edi,[flow+0x2F0]`).
static inline C_vt_003AA118 *MvpBlend(CPlayerFlow *f) { return (C_vt_003AA118 *)MvpFlowAt(f, 0x500); }
static inline CChaseState *MvpChase(CPlayerFlow *f) { return (CChaseState *)MvpFlowAt(f, 0x2F0); }

// The flow-timer view (sub-state 10) the notifies 9/10/11 start: blend parameters, sub-state bit
// `clearBit` cleared, sub-state 10 entered when sub-states are live, bit 10 set.
static __forceinline void MvpStartTimerView(CPlayerFlow *flow, int a94, int a90, int clearBit)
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

static __forceinline int MvpViewMode(CPlayerFlow *flow)
{
    if (flow->TestFlag(2))
        return 2;
    return flow->TestFlag(5) ? 5 : 4;
}

// Notifies 9 and 0xB: the chase-camera take view (setupMode 2 / 1); two expanded copies in the game.
static __forceinline void MvpTakeView(C_vt_003A9398 *self, CPlayerFlow *flow, int b, int setupMode)
{
    if (flow->TestFlag(0xF))
        flow->LeaveSubState(0xF);
    g_audioGame40E120.StartTakeLoop();
    self->m_slot = *(int *)b;
    int mode = MvpViewMode(flow);
    MvpChase(flow)->Setup(self->m_slot, setupMode);
    MvpStartTimerView(flow, 1, mode, mode);
}

// FUNCTION: 0x00168380 ?OnMessage@C_vt_003A9398@@UAEXHHHH@Z (NONMATCHING w59c 434 -> 385: notify 9 (0x168585..0x1686CB) returns after StartTimerView WITHOUT the m_phase = 2 / m_step = 0 / m_time = 0 stores, only notify 0xB (0x168788..) has them (the draft stored them in both copies: a behaviour bug, 18 insns more); tried, all 391-406: ENTER stores adjacent after the call, `m_phase = m_lookBack = 0`, `m_phase = m_step = 0`, the id compare in a bool local first; the zero CSE into EBX (xor ebx,ebx at 0x1683B3 before the m_lookBack byte store, `mov [ebp+0x24],ebx` after the call) is still not reproduced and is what puts `this` in EBP (EBX is then free for Setup's this: no spill slot; flow in ESI so TestFlag needs no `mov esi,..`); w49g 434: harness only, the real CChaseState::Setup body (harness/ai/C_vt_003A9398.setup.cpp includes camera/cameratuning.cpp) replaces the stand-in, so Setup's mode is EDX as in the game and the conv line is SAME; the cause below is unchanged: `this` in EBP + the zero CSE'd into EBX (ENTER arm) in the game, `this` in EBX with a spill around Setup's `lea ebx` in ours; w22b 436, no change: Setup's mode in EDX via a stand-in shift by another value (harness/ai/C_vt_003A9398.unres.cpp) sends mode to the stack (440); the root cause stays `this` EBX (ours, pinned by Setup's this=EBX at the call, so a spill slot) vs EBP (game), then the CSE'd zero in EBX that follows from it; draft from the disassembly; esc526 900 -> 436: arms in the game's jump-table layout order (notify switch nested in case NOTIFY, LEAVE last falling into the epilogue), notifies 9/0xB as two expanded copies, blend/chase taken at each use (top-level locals hoisted `lea edi,[flow+0x2F0]` to the entry), SetState arg=EDI / StartTakeLoop this=EDI stand-ins; left: the game keeps `this` in EBP (ours EBX + a spill slot, EBX is Setup's this), CSEs the ENTER zero into EBX, stores m_next high dword first, and Setup's mode is EDX (stand-in ECX))
void C_vt_003A9398::OnMessage(int msg, int context, int a, int b)
{
    CPlayerFlow *flow = (CPlayerFlow *)context;
    switch (msg) {
    case STATEMSG_INIT:
        m_next = 0x02B9D6F8FD462907ui64;    // esc526: halves were swapped (game 0x16839D: +0x1C = 0x02B9D6F8)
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
                MvpChase(flow)->Setup(m_slot, 0);
                flow->Func_167CE0(1);
                start = true;
            }
            if (start) {
                MvpBlend(flow)->Start(1, 1);
                ArmTimer((SFxTimer *)&g_effectsManager);
                PlayMenuLoop();
            }
        }
        if (flow->TestFlag(4) && !m_lookBack)
            Flow_PickSubState(flow);
        m_lookBack = false;
        return;
    case STATEMSG_NOTIFY:
        // esc526: arms in the game's layout order (jump table 0x1689EC via the byte map 0x168A20: 0x14, 0x15,
        // 7, 8, 9, 0xA, 0xB, 0, 0xF, 0x12, 0x16, 0xE); 9 and 0xB are two separate copies in the game.
        switch (a) {
        case 0x14: flow->SetState(0xBA38E82B9CC11F7Fui64, b); return;
        case 0x15:
            flow->SetState(0xBA38E5FB73BF9888ui64, *(int *)(g_racerSlotObjs64B38C + flow->m_racer * 0x30));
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
            MvpTakeView(this, flow, b, 2);
            return;
        case 0xA:
            MvpStartTimerView(flow, *(int *)MvpFlowAt(flow, 0xC3C), 1, 1);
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
    case STATEMSG_LEAVE:                    // laid out last in the game (0x1689AA), falling into the epilogue
        g_flow411E50 = 0.0f;
        g_audio3EBFD0 = 1.0f;
        g_camFlag2 = true;
        return;
    }
}
