// Menu-flow state of the friends list (CB3OnlineBuddiesState, g_menuFlow+0x6F8): the list (CB3OnlineBuddiesMenuPageStorage) and the screens
// opened from it: a message, a report, the friend's game, lobby and statistics.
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

// The file's own constants, in the game's order: none.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants173(float r) { return r * krPopupWidth; }
#include "frontend/flow.h"
#include "frontend/onlineflowscreens.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/friendslist.h"
#include "frontend/online/messagereply.h"
#include "frontend/online/reportplayer.h"
#include "frontend/online/joingame.h"
#include "frontend/online/lobbylist.h"
#include "cg1/buddyclient.h"

struct SFlowState1CC : CState
{
    CgsID         m_prev;               // +0x18 id of the state that was left (restored on the "back" result)
    int           m_arg;                 // +0x20 SetState's arg of the entry
    unsigned char m_sub;                // +0x24 sub-state
    unsigned char m_returnSub;                 // +0x25 sub-state to return to
    char          m_name[0x10];         // +0x26 the selected buddy's name
    char          m_text[0xC8];         // +0x36 the message text
    char          m_date[0x12];         // +0xFE the message date
};

static inline SFlowState1CC *View(CB3OnlineBuddiesState *s)
{
    return static_cast<SFlowState1CC *>(static_cast<CState *>(s));
}

// The screen slots of g_screenMgr hold the opaque C_vt_* types; these are the online screen views.
#define LOBBY       (reinterpret_cast<CB3OnlineBuddiesMenuPage *>(&g_screenMgr.m_onlineBuddiesMenu))
#define MSGSCREEN   (reinterpret_cast<CB3OnlineReadMailMenuPage *>(&g_screenMgr.m_onlineReadMailMenu))
#define REPORT      (reinterpret_cast<CB3OnlineFeedbackPage *>(&g_screenMgr.m_onlineFeedback))
#define ROOMS       (reinterpret_cast<CB3OnlineJoinGamePage *>(&g_screenMgr.m_onlineJoinGame))
#define LISTSCREEN  (reinterpret_cast<CB3OnlineLobbySelectPage *>(&g_screenMgr.m_onlineLobbySelect))

// FUNCTION: 0x0006c920
// msg 3 = enter (b = previous state, c = SetState's arg), msg 5 = a result of the shown screen (b). Sub-state: 0 the
// friends list, 1 the message, 2 the friend's game, 3 the lobbies, 4 the statistics, 5 the report.
void CB3OnlineBuddiesState::OnMessage(int msg, int a, int b, int c)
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
                g_widgetMgr.m_buddyDisplay.GetSelectedName(s->m_name);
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
                g_menuFlow.SetState(kMenuStateOnlineLobby, 0);
                break;
            case 3:
                g_menuFlow.SetState(kMenuStateOnlineOpenLobby, 0);
                break;
            case 4:
                s->m_sub = s->m_returnSub;
                if (s->m_sub == 0)
                    LOBBY->Activate();
                break;
            }
            break;

        case 3:
            switch (s->m_sub) {
            case 0:
                if (s->m_prev == kMenuStateOnlineLobby) {
                    if (g_inLobbyGame)
                        g_menuFlow.SetState(kMenuStateOnlineLobby, s->m_arg);
                    else
                        g_menuFlow.SetState(kMenuStateOnlineOpenLobby, s->m_arg);
                } else {
                    g_menuFlow.SetState(s->m_prev, s->m_arg);
                }
                break;
            case 1:
                LOBBY->Activate();
                s->m_sub = 0;
                break;
            case 4:
                s->m_sub = s->m_returnSub;
                if (s->m_sub == 0)
                    LOBBY->Activate();
                break;
            }
            break;

        case 0x20:
            if (s->m_sub == 0)
                ROOMS->Prepare(LOBBY->m_hostName, LOBBY->m_sessionId,
                                  (const char *)&LOBBY->m_messageText, LOBBY->m_userId);
            s->m_sub = 2;
            break;

        case 0x1f:
            if (s->m_sub == 0)
                LISTSCREEN->Activate(LOBBY->m_sessionId, true);
            s->m_sub = 3;
            break;

        case 0x2c:
            if (s->m_sub == 0) {
                s->m_returnSub = 0;
                OnlineListOpenOn(&g_screenMgr.m_onlinePlayerStats, (const char *)LOBBY + 4);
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
            return;                 // must stay, with `return`: the game's jump table has an entry for it
        }
        break;

    case STATEMSG_ENTER:
        s->m_sub = 0;
        LOBBY->Activate();
        s->m_prev = ((CState *)b)->m_id;
        s->m_arg = c;
        break;
    }
}
