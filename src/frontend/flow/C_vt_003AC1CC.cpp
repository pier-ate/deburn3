// Menu-flow state C_vt_003AC1CC (g_menuFlow+0x6F8) (config/tu_split.csv tu 163, 0x6C920-0x6CC60,
// .CRT$XCU segment 156: headers H1 H2 H3 H5 H4 H6 H7). The online "buddy message" flow: shows the
// lobby screen C_vt_003ABF94 and, depending on what it reports, the message / report / list
// sub-screens. +0x24 is the sub-state, +0x25 the state that follows state 4.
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
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"

// The file's own constants, in the game's order: the tables and texts further down, or none (row 173 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants173(float r) { return r * krPopupWidth; }
#include "frontend/flow.h"
#include "frontend/flow_p15.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/screens_C_vt_003ABF94.h"
#include "frontend/online/screens_C_vt_003ABE14.h"
#include "frontend/online/screens_C_vt_003ABE04.h"
#include "frontend/online/screens_C_vt_003ABE7C.h"
#include "frontend/online/screens_C_vt_003AC08C.h"
#include "cg1/buddyclient.h"

struct SFlowState1CC : CState
{
    CgsID         m_prev;               // +0x18 id of the state that was left (restored on the "back" result)
    int           m_20;                 // +0x20 SetState's arg of the entry
    unsigned char m_sub;                // +0x24 sub-state
    unsigned char m_25;                 // +0x25 sub-state to return to
    char          m_name[0x10];         // +0x26 the selected buddy's name
    char          m_text[0xC8];         // +0x36 the message text
    char          m_date[0x12];         // +0xFE the message date
};

static inline SFlowState1CC *View(C_vt_003AC1CC *s)
{
    return static_cast<SFlowState1CC *>(static_cast<CState *>(s));
}

// The screen slots of g_screenMgr hold the opaque C_vt_* types; these are the online screen views.
#define LOBBY       (reinterpret_cast<COnlineScreen3ABF94 *>(&g_screenMgr.m_s6C5C))
#define MSGSCREEN   (reinterpret_cast<COnlineScreen3ABE14 *>(&g_screenMgr.m_s6DF4))
#define REPORT      (reinterpret_cast<COnlineScreen3ABE04 *>(&g_screenMgr.m_s6BE0))
#define ROOMS       (reinterpret_cast<COnlineScreen3ABE7C *>(&g_screenMgr.m_s4D20))
#define LISTSCREEN  (reinterpret_cast<COnlineScreen3AC08C *>(&g_screenMgr.m_s7D70))

// FUNCTION: 0x0006c920
// OnMessage (slot 0, ret 0x10). msg 3 = enter (b = previous state, c = SetState's arg), msg 5 = a
// result of the shown sub-screen (b).
void C_vt_003AC1CC::OnMessage(int msg, int a, int b, int c)
{
    SFlowState1CC *s = View(this);
    switch (msg) {
    case STATEMSG_NOTIFY:
        switch (b) {
        case 0x18:
            s->m_sub = 0;
            LOBBY->Activate();
            break;

        case 0x25:
            if (s->m_sub != 5) {
                g_widgetMgr.m_w4BF0.Func_BC490(s->m_name);
                g_buddyClient.GetMessage(s->m_name, 0, s->m_text, s->m_date);
            }
            MSGSCREEN->Activate();
            s->m_sub = 1;
            break;

        case 0x26:
            REPORT->Activate((const unsigned short *)s->m_name, 1);
            s->m_sub = 5;
            break;

        case 1:
            switch (s->m_sub) {
            case 1:
                LOBBY->Activate();
                s->m_sub = 0;
                break;
            case 2:
                g_menuFlow.SetState(kState_590, 0);
                break;
            case 3:
                g_menuFlow.SetState(kState_928, 0);
                break;
            case 4:
                s->m_sub = s->m_25;
                if (s->m_sub == 0)
                    LOBBY->Activate();
                break;
            }
            break;

        case 3:
            switch (s->m_sub) {
            case 0:
                if (s->m_prev == kState_590) {
                    if (g_fe_57BD1C)
                        g_menuFlow.SetState(kState_590, s->m_20);
                    else
                        g_menuFlow.SetState(kState_928, s->m_20);
                } else {
                    g_menuFlow.SetState(s->m_prev, s->m_20);
                }
                break;
            case 1:
                LOBBY->Activate();
                s->m_sub = 0;
                break;
            case 4:
                s->m_sub = s->m_25;
                if (s->m_sub == 0)
                    LOBBY->Activate();
                break;
            }
            break;

        case 0x20:
            if (s->m_sub == 0)
                ROOMS->Func_9C360(LOBBY->m_hostName, LOBBY->m_sessionId,
                                  (const char *)&LOBBY->m_34, LOBBY->m_userId);
            s->m_sub = 2;
            break;

        case 0x1f:
            if (s->m_sub == 0)
                LISTSCREEN->Activate(LOBBY->m_sessionId, true);
            s->m_sub = 3;
            break;

        case 0x2c:
            if (s->m_sub == 0) {
                s->m_25 = 0;
                OnlineListOpenOn(&g_screenMgr.m_sBDA0, (const char *)LOBBY + 4);
            }
            s->m_sub = 4;
            break;

        case 0x1b:
            switch (s->m_sub) {
            case 1:
                MSGSCREEN->SendEnteredText();
                break;
            case 0:
                LOBBY->PollNameEntry();
                break;
            }
            break;

        case 0x1a:
            switch (s->m_sub) {
            case 1:
                MSGSCREEN->CancelWait();
                break;
            case 0:
                LOBBY->CloseBusyDialog();
                break;
            }
            break;

        case 0x19:
            return;                 // q24x: `return`, for the entry of its own the case has in the game's jump table
        }
        break;

    case STATEMSG_ENTER:
        s->m_sub = 0;
        LOBBY->Activate();
        s->m_prev = ((CState *)b)->m_id;
        s->m_20 = c;
        break;
    }
}
