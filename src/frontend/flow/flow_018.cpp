// Menu-flow helpers of the states C_vt_003AC1C4 (+0x240) / C_vt_003AC1D4 (+0x100) and the OnMessage
// of C_vt_003AC1D8 (+0x228) / C_vt_003AC1C8 (+0x528) (config/tu_split.csv, 0x6B7A0-0x6C920).
// 0x6B920 (C_vt_003AC1C4::OnMessage) and 0x6C410 (C_vt_003AC1D4::OnMessage) are not decompiled yet.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/p17_fe.h"
#include "audio/soundmgr.h"
#include "app/racetask.h"
#include "app/feloader.h"
#include "gamemodes/task.h"
#include "vehicle/netsnapshot.h"

// FUNCTION: 0x0006b7a0
// Shows the message screen for `code`; the text id follows the code and two flags.
void FlowStepA(CFlowSel1C4 *self, int code)
{
    self->m_1c = true;
    int textId;
    switch (code) {
    case 11:
        if (g_fe_463D49)
            textId = 0xB1D;
        else
            textId = g_fe_463D4E ? 0x137 : 0x138;
        break;
    default:
        textId = g_fe_463D49 ? 0xB1C : 0xB1E;
        break;
    case 8:
        textId = g_fe_463D49 ? 0xB1C : 0xB1E;
        break;
    case 7:
        textId = 0x13C;
        break;
    }
    Screen0D78().Show(code, textId);
}

// FUNCTION: 0x0006b830
void __stdcall FlowStepB(CFlowSel1C4 *self, bool a, signed char code)
{
    self->m_1c = false;
    switch (code) {
    case 0:
        View(&g_screenMgr.m_s0D28)->Func_87B40((const unsigned short *)g_fe_467730, a);
        return;
    case 1:
        View(&g_screenMgr.m_s0D28)->Func_87AD0((const unsigned short *)g_fe_467730, a);
        return;
    case 2:
        View(&g_screenMgr.m_s0D28)->Func_87BA0(a, (const unsigned short *)g_fe_467730);
        return;
    }
    if (g_fe_463D4F) {
        ((CTask *)*(void **)((char *)g_session + 0x1BC))->Slot5();
        return;
    }
    if (g_fe_463D49 && g_fe_463D4A) {
        ((CSeriesNextView *)&g_race.series)->Slot5();
        return;
    }
    g_menuFlow.SetState(kState_018, 0);
    g_raceMusicId = 0x94413E09C8514CA1ui64;
    if (g_race.mode == 5) {
        g_race.thing = &g_feLoader;
        g_race.state = 6;
    }
}

// FUNCTION: 0x0006c180
void C_vt_003AC1D8::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        ScreenRefresh(false, &g_screenMgr.m_s0D1C);
        return;
    case STATEMSG_UPDATE:
        if (g_feFlag_55927D) {
            if (g_feCurrentScreen)
                g_feFade.Reset();
            g_fe_463AF0 = 3;
            g_menuFlow.SetState(kState_018, 0);
        }
        return;
    case FLOW_MSG_RESULT:
        switch (b) {
        case 2:
            g_menuFlow.SetState(kState_240, 0);
            break;
        }
        return;
    }
}

// FUNCTION: 0x0006c210
void C_vt_003AC1C8::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        *(float *)m_data = g_audioTime;
        Func_8D790(&g_screenMgr.m_s31E4);
        return;
    case FLOW_MSG_RESULT:
        switch (b) {
        case 1:
            g_menuFlow.SetState(kState_0C0, 0);
            break;
        case 5:
            g_menuFlow.SetState(kState_568, 0);
            break;
        }
        return;
    }
}

// FUNCTION: 0x0006c8b0
void FlowStepC(CFlowSel1D4 *self)
{
    switch (g_fe_463AFC) {
    case 4:
        g_menuFlow.SetState(kState_158, 0);
        return;
    case 2:
    case 3:
        self->m_18 = 2;
        g_screenMgr.m_s3304.Start(true, -1, 0, 0);
        return;
    }
    self->m_18 = 2;
    Screen2A08().Func_78DD0(g_fe_463AFC);
}
