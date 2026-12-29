// Menu-flow state of the friends list (CB3OnlineBuddiesState, g_menuFlow+0x6F8): the list (CB3OnlineBuddiesMenuPage) and the screens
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

// g_screenMgr only keeps the room for these screens (CScreenPlace, frontend/screenmgr.h); here they are as their classes.
#define FRIENDSLIST (reinterpret_cast<CB3OnlineBuddiesMenuPage *>(&g_screenMgr.m_onlineBuddiesMenu))
#define MSGSCREEN   (reinterpret_cast<CB3OnlineReadMailMenuPage *>(&g_screenMgr.m_onlineReadMailMenu))
#define REPORT      (reinterpret_cast<CB3OnlineFeedbackPage *>(&g_screenMgr.m_onlineFeedback))
#define JOINSCREEN  (reinterpret_cast<CB3OnlineJoinGamePage *>(&g_screenMgr.m_onlineJoinGame))
#define LOBBYLIST   (reinterpret_cast<CB3OnlineLobbySelectPage *>(&g_screenMgr.m_onlineLobbySelect))

// FUNCTION: 0x0006c920
// Entering (b = the state before, c = SetState's arg, both kept for the way back) opens the list of friends. A result of the
// screen that is up (b) opens another one or leaves.
void CB3OnlineBuddiesState::OnMessage(int msg, int a, int b, int c)
{
    CB3OnlineBuddiesState *s = this;
    switch (msg) {
    case STATEMSG_NOTIFY:
        switch (b) {
        case CFrontEndShared::RESULT_LEAVE_LIST:
            s->m_sub = SUB_FRIENDS;
            FRIENDSLIST->Activate();
            break;

        case CFrontEndShared::RESULT_READ_MESSAGE:
            if (s->m_sub != SUB_REPORT) {
                g_widgetMgr.m_buddyDisplay.GetSelectedName(s->m_name);
                g_buddyClient.GetMessage(s->m_name, 0, s->m_text, s->m_date);
            }
            MSGSCREEN->Activate();
            s->m_sub = SUB_MESSAGE;
            break;

        case CFrontEndShared::RESULT_REPORT_SENDER:
            REPORT->Activate((const unsigned short *)s->m_name, CB3OnlineFeedbackPage::MODE_MESSAGE);
            s->m_sub = SUB_REPORT;
            break;

        case CFrontEndShared::RESULT_DONE:
            switch (s->m_sub) {
            case SUB_MESSAGE:
                FRIENDSLIST->Activate();
                s->m_sub = SUB_FRIENDS;
                break;
            case SUB_JOINING:
                g_menuFlow.SetState(kMenuStateOnlineLobby, 0);
                break;
            case SUB_LOBBIES:
                g_menuFlow.SetState(kMenuStateOnlineOpenLobby, 0);
                break;
            case SUB_STATISTICS:
                s->m_sub = s->m_returnSub;
                if (s->m_sub == SUB_FRIENDS)
                    FRIENDSLIST->Activate();
                break;
            }
            break;

        case CFrontEndShared::RESULT_BACK:
            switch (s->m_sub) {
            case SUB_FRIENDS:
                // Leaves the list for where the player came from.
                if (s->m_prev == kMenuStateOnlineLobby) {
                    if (g_inLobbyGame)
                        g_menuFlow.SetState(kMenuStateOnlineLobby, s->m_arg);
                    else
                        g_menuFlow.SetState(kMenuStateOnlineOpenLobby, s->m_arg);
                } else {
                    g_menuFlow.SetState(s->m_prev, s->m_arg);
                }
                break;
            case SUB_MESSAGE:
                FRIENDSLIST->Activate();
                s->m_sub = SUB_FRIENDS;
                break;
            case SUB_STATISTICS:
                s->m_sub = s->m_returnSub;
                if (s->m_sub == SUB_FRIENDS)
                    FRIENDSLIST->Activate();
                break;
            }
            break;

        case CFrontEndShared::RESULT_FRIENDS_GAME:
            if (s->m_sub == SUB_FRIENDS)
                JOINSCREEN->Prepare(FRIENDSLIST->m_gameName, FRIENDSLIST->m_roomId,
                                    FRIENDSLIST->m_joinPassword, FRIENDSLIST->m_gameId);
            s->m_sub = SUB_JOINING;
            break;

        case CFrontEndShared::RESULT_FRIENDS_LOBBY:
            if (s->m_sub == SUB_FRIENDS)
                LOBBYLIST->Activate(FRIENDSLIST->m_roomId, true);
            s->m_sub = SUB_LOBBIES;
            break;

        case CFrontEndShared::RESULT_PLAYER_STATS:
            if (s->m_sub == SUB_FRIENDS) {
                s->m_returnSub = SUB_FRIENDS;
                OpenPlayerStats(&g_screenMgr.m_onlinePlayerStats, FRIENDSLIST->m_friendName);
            }
            s->m_sub = SUB_STATISTICS;
            break;

        case CFrontEndShared::RESULT_KEYBOARD_DONE:
            switch (s->m_sub) {
            case SUB_MESSAGE:
                MSGSCREEN->SendEnteredText();
                break;
            case SUB_FRIENDS:
                FRIENDSLIST->OnKeyboardDone();
                break;
            }
            break;

        case CFrontEndShared::RESULT_KEYBOARD_LEFT:
            switch (s->m_sub) {
            case SUB_MESSAGE:
                MSGSCREEN->CloseKeyboard();
                break;
            case SUB_FRIENDS:
                FRIENDSLIST->OnKeyboardCancel();
                break;
            }
            break;

        case CFrontEndShared::RESULT_OPEN_KEYBOARD:
            return;                 // must stay, with `return`: the game's jump table has an entry for it
        }
        break;

    case STATEMSG_ENTER:
        s->m_sub = SUB_FRIENDS;
        FRIENDSLIST->Activate();
        s->m_prev = ((CState *)b)->m_id;
        s->m_arg = c;
        break;
    }
}
