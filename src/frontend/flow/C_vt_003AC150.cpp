// Menu-flow state C_vt_003AC150 (g_menuFlow+0x178) (config/tu_split.csv tu: 0x6A130-0x6B380,
// .CRT$XCU segment: headers H1 H2 H3 H5 H4 H6 H7). The online results step.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/C_vt_003AC150.h"
#include "frontend/femode.h"
#include "frontend/online/onlinefe.h"
#include "audio/soundmgr.h"
#include "gamemodes/modec.h"
#include "frontend/screens_026.h"

// FUNCTION: 0x0006a8f0 ?UpdateSessionScreen@CFlowState3AC150@@
// The online step's per-frame screen update: shows the status mask and, once everyone finished
// in replay type 4, hands over to 0x6A130.
void CFlowState3AC150::UpdateSessionScreen()
{
    CFlowModeView *mode = (CFlowModeView *)g_race.current->mode;
    switch (mode->ReplayType()) {
    case 4:
        ScreenSetMask(&g_screenMgr.m_s0D28, StatusMaskA(mode));
        if (NetAllPlayersFinished() && ((CFlowModeView *)g_race.current->mode)->m_flag73)
            Func_6A130(&g_screenMgr.m_s0D28, mode->Slot38());
        break;
    case 3:
        ScreenSetMask(&g_screenMgr.m_s0D28, StatusMaskB(mode));
        break;
    }
}

// FUNCTION: 0x0006adb0 ?AdvanceMode@CFlowState3AC150@@
void CFlowState3AC150::AdvanceMode()
{
    if (m_mode == 0) {
        ScreenRefresh(true, &g_screenMgr.m_s0D1C);
        m_mode = 2;
    } else {
        ScreenRefresh(true, &g_screenMgr.m_s0D1C);
        m_mode = 3;
    }
}

// FUNCTION: 0x0006ade0 ?Tick@CFlowState3AC150@@
void CFlowState3AC150::Tick()
{
    m_timer = g_audio4AE1FC + m_timer;
    CFlowModeView *mode = (CFlowModeView *)g_race.current->mode;
    if (mode->ReplayType() != 3)
        return;

    switch (m_mode) {
    case 0:
    case 2:
        if (m_timer > 60.0f) {
            if (g_feCurrentScreen)
                g_feFade.Reset();
            mode->Slot54();
            Enter1();
        }
        break;
    case 1:
    case 3:
        if (m_timer > 120.0f)
            mode->Slot55();
        break;
    }
}

// FUNCTION: 0x0006aac0 ?Enter0@CFlowState3AC150@@ (NONMATCHING the m_20/m_24 zero stores use ECX (xor ecx,ecx before push esi) and EBX is cleared later (xor ebx,ebx after the slot count load); ours shares one zero in EBX and clears it first, which shifts everything after; case bodies and call set-ups look the same; tried: m_20 = m_24 = 0, stores after the loop)
// Starts the online results step: clears the per-player flags and opens the screen the mode's
// replay type calls for (0 and 2: the commit screen; 3, 4 and 5: the status mask screen).
void CFlowState3AC150::Enter0()
{
    CFlowModeView *mode = (CFlowModeView *)g_race.current->mode;
    m_20 = 0;
    m_24 = 0;
    for (int i = 0; i < g_netSession.m_numSlots; i++)
        g_netSession.m_slots[i].m_4D = 0;
    switch (mode->ReplayType()) {
    case 0:
    case 2:
        g_screenMgr.m_s0D10.Activate();
        m_mode = 0;
        break;
    case 3:
        m_mode = 0;
        StatusMaskB(mode);
        View(&g_screenMgr.m_s0D28)->Func_87B40(0, false);
        Func_6A130(&g_screenMgr.m_s0D28, mode->Slot38());
        break;
    case 4:
        m_mode = 0;
        StatusMaskA(mode);
        View(&g_screenMgr.m_s0D28)->Func_87B40(0, false);
        if (NetAllPlayersFinished() && ((CFlowModeView *)g_race.current->mode)->m_flag73)
            Func_6A130(&g_screenMgr.m_s0D28, mode->Slot38());
        break;
    case 5:
        m_mode = 1;
        mode->Slot52();
        View(&g_screenMgr.m_s0D28)->Func_87B40(0, false);
        if (*((char *)g_race.current->mode + 0x72))
            Func_6A130(&g_screenMgr.m_s0D28, mode->Slot38());
        break;
    }
}

// FUNCTION: 0x0006b110
void FlowStartStep(int kind, CFlowState3AC150 *self)
{
    if (kind >= 0 && kind <= 2) {
        if (self->m_mode == 2)
            self->Enter0();
        else
            self->Enter1();
    }
}

// FUNCTION: 0x0006b200
unsigned __int64 FlowLobbyMask()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if ((lobby->IsConnected() || g_fe_5A3759) && g_fe_5A375A)
        lobby->IsGameOwner();
    return 0x220000;
}

// FUNCTION: 0x0006b240 ?StatusMaskA@CFlowState3AC150@@ (NONMATCHING: the dispatch and every case body match; the game places the uninitialised-result default block (reads the 8-byte stack slot) last and our build places it right after the dispatch, and the return-0 tail is shared differently; tried: switch with case order 0/1 and 1/0, explicit default last / first, if/else chain (no `sub eax,0`), result-variable with break, local declared in default)
// The status mask shown for the current step. The game falls off the switch for any other m_mode
// and returns the 8-byte stack slot unset.
unsigned __int64 CFlowState3AC150::StatusMaskA(CFlowModeView *mode)
{
    unsigned __int64 result;
    switch (m_mode) {
    case 1:
        if (!mode->Slot52())
            return 1;
        if (mode->Slot62() >= g_race.current->GetLapCount())
            return 0x200001;
        return 0x8000000001;
    case 0:
        if (g_4D538C && NetAllPlayersFinished())
            return 0x10;
        return 0;
    default:
        return result;
    }
}

// FUNCTION: 0x0006b2d0 ?StatusMaskB@CFlowState3AC150@@ (NONMATCHING: same default-block placement as 0x6B240 (the uninitialised-result block is last in the game, right after the dispatch in ours) and the shared return 0; tried: the 0x6B240 shapes, ternary for 0x40010/0x40000 (neg/sbb), if-return order, break-style cases)
unsigned __int64 CFlowState3AC150::StatusMaskB(CFlowModeView *mode)
{
    unsigned __int64 result;
    switch (m_mode) {
    case 1:
        if (g_4D538C) {
            if (!mode->Slot52())
                return 0x80000;
            if (mode->Slot62() >= g_race.current->GetLapCount())
                return 0x280000;
            return 0x8000080000;
        }
        break;
    case 0:
        if (g_4D538C) {
            if (mode->Slot61())
                return 0x40010;
            return 0x40000;
        }
        break;
    default:
        return result;
    }
    return 0;
}
