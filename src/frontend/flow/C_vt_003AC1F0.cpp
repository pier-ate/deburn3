// Menu-flow state C_vt_003AC1F0 (g_menuFlow+0xE0) (config/tu_split.csv tu 156, 0x69E40-0x6A130).
#include "core/inobject.h"
#include "frontend/toursetup.h"
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "vehicle/netsnapshot.h"
#include "core/conv.h"
#include "frontend/vehiclepick.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "assets/events.h"

// Placeholder tour-pick globals (.data; owners elsewhere).
extern int g_fe_463B08;                 // 0x00463B08
extern int g_fe_463C3C;                 // 0x00463C3C (g_tourEvent + 0xC)
#define g_fe_55BD84 IN_OBJECT(g_screenMgr, 0x29f4, int (*)[4])  // 0x0055BD84
#define g_fe_55B6D8 IN_OBJECT(g_screenMgr, 0x2348, unsigned (*)[5])  // 0x0055B6D8 saved tour pick: track lo/hi, event lo/hi, +0x10

// FUNCTION: 0x00069e40 ?OnMessage@C_vt_003AC1F0@@UAEXHHHH@Z
void C_vt_003AC1F0::OnMessage(int msg, int a, int b, int c)
{
    CONV_ALIGN_NEED();                  // the game's frame is realigned (`and esp,-8`); cause not found
    switch (msg) {
    case FLOW_MSG_ENTER:
        if (c != 3)
            ResetPick();
        else
            Finish();
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 3:
            if (m_data[0])
                ResetPick();
            else
                g_menuFlow.SetState(kState_0C0, 0);
            break;
        case 0: {
            if (m_data[0]) {
                if (g_gameSubMode == 3) {
                    CgsID event = GetPickedVehicle((const SVehiclePick *)&g_screenMgr.m_s3304);
                    g_tourTrack = GetEventTrack(event);
                    g_tourEvent = event;
                    g_fe_463B08 = 0;
                } else {
                    ((unsigned *)&g_tourTrack)[0] = g_fe_55B6D8[0];
                    ((unsigned *)&g_tourTrack)[1] = g_fe_55B6D8[1];
                    ((unsigned *)&g_tourEvent)[0] = g_fe_55B6D8[2];
                    ((unsigned *)&g_tourEvent)[1] = g_fe_55B6D8[3];
                    g_fe_463B08 = g_fe_55B6D8[4];
                }
                g_fe_463C3C = 0;
                g_tourSetup.index = 0;
                g_tourSetup.cls[0] = 9;
                g_menuFlow.SetState(kState_120, 0);
            } else {
                switch (g_screenMgr.m_s0214.m_cursor) {
                case 1:
                    g_gameSubMode = 1;
                    break;
                case 2:
                    g_gameSubMode = 2;
                    break;
                case 3:
                    g_gameSubMode = 3;
                    g_tourSetup.cars = 1;
                    g_tourSetup.rounds = 1;
                    break;
                default:
                    g_gameSubMode = 0;
                    break;
                }
                Finish();
            }
            break;
        }
        }
        break;
    }
}

// FUNCTION: 0x00069ff0
// Clears the tour pick and refills the four-item screen C_vt_003ABE1C (g_screenMgr+0x214) for the
// current sub-mode, then opens it (this=EAX).
void C_vt_003AC1F0::ResetPick()
{
    m_data[0] = 0;
    g_tourSetup.index = 0;
    g_tourTrack = 0;
    g_tourEvent = 0;
    g_fe_463B08 = 5;
    g_fe_463C3C = 0;
    g_fe_55BD84[0] = 0;
    g_fe_55BD84[1] = 0;
    g_fe_55BD84[2] = 0;
    g_fe_55BD84[3] = 5;
    C_vt_003ABE1C *s = &g_screenMgr.m_s0214;
    s->Reset();
    s->m_count = 4;
    s->m_titleId = 0x149;
    s->m_textIds[0] = 0x14A;
    s->m_alwaysEnabled[0] = false;
    s->m_textIds[1] = 0x14C;
    s->m_alwaysEnabled[1] = false;
    s->m_textIds[2] = 0x14B;
    s->m_alwaysEnabled[2] = false;
    s->m_textIds[3] = 0x150;
    s->m_alwaysEnabled[3] = false;
    switch (g_gameSubMode) {
    case 1:
        s->m_cursor = 1;
        break;
    case 2:
        s->m_cursor = 2;
        break;
    case 3:
        s->m_cursor = 3;
        break;
    default:
        s->m_cursor = 0;
        break;
    }
    s->Activate();
}

// FUNCTION: 0x0006a100 ?Finish@C_vt_003AC1F0@@QAEXXZ
// (esc158: the entry `push esi` comes from the stack-alignment frame: both Start callees are aligned in the
// game (alignscan), so Finish keeps one fixed aligned frame and saves ESI at entry; the driver's stand-ins
// now carry ALIGN_NEED. Without it c2 shrink-wraps the push into the else arm, score 11.)
void C_vt_003AC1F0::Finish()
{
    m_data[0] = 1;
    if (g_gameSubMode == 3)
        g_screenMgr.m_s3304.Start(true, -1, 0, 0);
    else
        g_screenMgr.m_s2340.Start(g_gameSubMode);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
int g_gameSubMode;                                       // 0x00463AF8
int g_fe_463B08;                                         // 0x00463B08
int g_fe_463C3C;                                         // 0x00463C3C
// ==== end of data ====
