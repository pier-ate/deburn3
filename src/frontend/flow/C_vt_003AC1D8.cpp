// C_vt_003AC1D8: the game's source file of row 169 of config/xcu/header_profiles.csv. Part of flow_018.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/inobject.h"
#include "frontend/toursetup.h"
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/p17_fe.h"
#include "audio/soundmgr.h"
#include "app/racetask.h"
#include "app/feloader.h"
#include "gamemodes/task.h"
#include "vehicle/netsnapshot.h"
#include "audio/musicplayer.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "frontend/vehiclepick.h"
#include "assets/events.h"
#include "net/netvoice.h"
#include "core/conv.h"
#include "frontend/felist.h"
#include "track/series.h"

// FUNCTION: 0x0006c180
void C_vt_003AC1D8::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        ScreenRefresh(false, &g_screenMgr.m_s0D1C);
        return;
    case STATEMSG_UPDATE:
        if (g_feFade.m_19fd) {
            if (g_feFade.m_screen)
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
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "game/eventrequest.h"
#include "profile/calculateddata.h"
