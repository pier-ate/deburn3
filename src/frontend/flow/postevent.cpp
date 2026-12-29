// Menu-flow state of the end of an event (CB3PostEventState, g_menuFlow+0x240): shows the pages of the post-event screen in a
// sequence that depends on the kind of event, and asks before the event is left or started again.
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
#include "core/inobject.h"
#include "frontend/toursetup.h"
#include "frontend/flowviews.h"
#include "audio/soundmgr.h"
#include "app/racetask.h"
#include "app/feloader.h"
#include "gamemodes/challenge.h"
#include "vehicle/snapshotbuffer.h"
#include "audio/musicplayer.h"
#include "frontend/online/lobbypage.h"
#include "frontend/crasheventpick.h"
#include "assets/events.h"
#include "net/netvoice.h"
#include "core/conv.h"
#include "frontend/felist.h"
#include "track/series.h"
// The sequences of pages for each kind of event, in this order: a party crash after a turn (4EC), at its end (4F0) and after a round
// (4F4); a team game (4F8), a game of two players (4FC), a Grand Prix between its races (500) and at its end (504), any other event (508).
#define PAGE_STATISTICS CB3PostEventState::PAGE_STATISTICS
#define PAGE_RESULTS    CB3PostEventState::PAGE_RESULTS
#define PAGE_TOTALS     CB3PostEventState::PAGE_TOTALS
#define PAGE_END        CB3PostEventState::PAGE_END
static const unsigned char kSeq4EC[] = { PAGE_STATISTICS, PAGE_END, 0, 0 };                         // 0x0038D4EC
static const unsigned char kSeq4F0[] = { PAGE_STATISTICS, PAGE_RESULTS, PAGE_TOTALS, PAGE_END };    // 0x0038D4F0
static const unsigned char kSeq4F4[] = { PAGE_STATISTICS, PAGE_RESULTS, PAGE_END, 0 };              // 0x0038D4F4
static const unsigned char kSeq4F8[] = { PAGE_STATISTICS, PAGE_END, 0, 0 };                         // 0x0038D4F8
static const unsigned char kSeq4FC[] = { PAGE_STATISTICS, PAGE_TOTALS, PAGE_END, 0 };               // 0x0038D4FC
static const unsigned char kSeq500[] = { PAGE_RESULTS, PAGE_TOTALS, PAGE_END, 0 };                  // 0x0038D500
static const unsigned char kSeq504[] = { PAGE_RESULTS, PAGE_STATISTICS, PAGE_END, 0 };              // 0x0038D504
static const unsigned char kSeq508[] = { PAGE_STATISTICS, PAGE_END, 0, 0 };                         // 0x0038D508
#undef PAGE_STATISTICS
#undef PAGE_RESULTS
#undef PAGE_TOTALS
#undef PAGE_END

// FUNCTION: 0x0006b7a0
// Asks whether to do what `code` says (a result: start again or leave); the text also depends on the kind of event.
void AskToConfirm(CB3PostEventState *self, int code)
{
    self->m_asking = true;
    int textId;
    switch (code) {
    case CFrontEndShared::RESULT_QUIT_EVENT:
        if (g_frontEndRequest.m_grandPrix)
            textId = TEXT_ASK_QUIT_GRAND_PRIX;
        else
            textId = g_frontEndRequest.m_online ? TEXT_ASK_LEAVE_ONLINE_GAME : TEXT_ASK_QUIT_EVENT;
        break;
    default:
        textId = g_frontEndRequest.m_grandPrix ? TEXT_ASK_RETRY_RACE : TEXT_ASK_RETRY;
        break;
    case CFrontEndShared::RESULT_RESTART_STAGE:
        textId = g_frontEndRequest.m_grandPrix ? TEXT_ASK_RETRY_RACE : TEXT_ASK_RETRY;
        break;
    case CFrontEndShared::RESULT_RESTART:
        textId = TEXT_ASK_RESTART_GRAND_PRIX;
        break;
    }
    g_screenMgr.m_confirm.Show(code, textId);
}

// FUNCTION: 0x0006b830
// Opens a page of the post-event screen; PAGE_END goes on to the next round, or out of the race back to the front-end.
// `fromReplay` is set when the page was up before the replay, and always in a party crash.
void __stdcall OpenPostEventPage(CB3PostEventState *self, bool fromReplay, signed char page)
{
    self->m_asking = false;
    switch (page) {
    case CB3PostEventState::PAGE_STATISTICS:
        View(&g_screenMgr.m_postEvent)->OpenStats((const unsigned short *)g_postEventScratch, fromReplay);
        return;
    case CB3PostEventState::PAGE_RESULTS:
        View(&g_screenMgr.m_postEvent)->OpenResults((const unsigned short *)g_postEventScratch, fromReplay);
        return;
    case CB3PostEventState::PAGE_TOTALS:
        View(&g_screenMgr.m_postEvent)->OpenTotals(fromReplay, (const unsigned short *)g_postEventScratch);
        return;
    }
    if (g_frontEndRequest.m_crashParty) {
        g_game.current->owner->OnEndOfChallenge();
        return;
    }
    if (g_frontEndRequest.m_grandPrix && g_frontEndRequest.m_moreRounds) {
        ((CB3ChampionshipChallenge *)&g_game.series)->CB3ChampionshipChallenge::OnEndOfChallenge();
        return;
    }
    g_menuFlow.SetState(kMenuStateLoading, 0);
    g_initialMenuState = kMenuStateAutoSave;
    if (g_game.mode == GAMESTATE_RUN) {
        g_game.nextTask = &g_frontEnd;
        g_game.state = GAMESTATE_LEAVE_STAGE;
    }
}

// Starts the event again: through the task it belongs to if there is one, else by loading it anew.
static __forceinline void FlowRestartEvent()
{
    if (g_game.current) {
        CChallenge *task = g_game.current->owner;
        if (task) {
            task->OnChallengeRestart();
            return;
        }
    }
    g_menuFlow.SetState(kMenuStateLoading, 0);
    g_game.state = GAMESTATE_START_STAGE;
    g_replayRunning = false;
}

// FUNCTION: 0x0006b920 ?OnMessage@CB3PostEventState@@UAEXHHHH@Z
// The state's message handler: ENTER picks the sequence and opens its first page; RESULT steps through it, or
// (m_asking set) takes the answer to the question. Both switches must keep their own calls, and each case that
// ends in `break` must not end in `return`.
void CB3PostEventState::OnMessage(int msg, int a, int b, int c)
{
    CFeListPos *list = (CFeListPos *)g_postEventScratch;    // which page of m_sequence is up (see the end of this file)
    switch (msg) {
    case FLOW_MSG_RESULT:
        if (m_asking) {
            // The answer to the question: what it was about, or no.
            switch (b) {
            case CFrontEndShared::RESULT_QUIT_EVENT:
                g_menuFlow.SetState(kMenuStateLoading, 0);
                g_initialMenuState = kMenuStateAutoSave;
                g_game.LeaveFor(&g_frontEnd);
                break;
            case CFrontEndShared::RESULT_RESTART_STAGE:
                if (g_frontEndRequest.m_grandPrix) {
                    ((CB3ChampionshipChallenge *)&g_game.series)->Restart(true);
                    return;
                }
                // fall through
            case CFrontEndShared::RESULT_RESTART:
                FlowRestartEvent();
                break;
            case CFrontEndShared::RESULT_BACK:
            case 4:                     // the question never gives this one
                OpenPostEventPage(this, false, m_sequence[list->pos]);
                break;
            }
        } else {
            // A page is left: on to the next one, a question first, or back to the page before or the replay.
            switch (b) {
            case CFrontEndShared::RESULT_DONE_2:
            {
                signed char page;
                if (list->Next())
                    page = m_sequence[list->pos];
                else
                    page = PAGE_END;
                OpenPostEventPage(this, false, page);
                break;
            }
            case CFrontEndShared::RESULT_RESTART:
            case CFrontEndShared::RESULT_QUIT_EVENT:
                AskToConfirm(this, b);
                break;
            case CFrontEndShared::RESULT_RESTART_STAGE:
                if (g_game.IsCrashMode() && !g_onlineStage) {
                    m_asking = true;
                    FlowRestartEvent();
                    return;
                }
                AskToConfirm(this, b);
                break;
            case CFrontEndShared::RESULT_BACK:
                if (list->pos != 0) {
                    list->pos--;
                } else if (g_frontEndRequest.m_canReplay) {
                    g_menuFlow.SetState(kMenuStateReplay, 0);
                    return;
                }
                OpenPostEventPage(this, false, m_sequence[list->pos]);
                break;
            }
        }
        return;
    case FLOW_MSG_ENTER: {
        // Picks the pages that this kind of event has, and opens the first one.
        bool fromReplay = b == (int)&g_menuFlow.m_replay;
        m_sequence = 0;
        m_asking = false;
        if (g_frontEndRequest.m_crashParty) {
            if (!g_frontEndRequest.m_moreRounds)
                m_sequence = kSeq4F0;
            else if (g_frontEndRequest.m_roundOver)
                m_sequence = kSeq4F4;
            else
                m_sequence = kSeq4EC;
            fromReplay = true;
        } else if (g_frontEndRequest.m_teams) {
            m_sequence = kSeq4F8;
        } else if (g_frontEndRequest.m_twoPlayers) {
            m_sequence = kSeq4FC;
        } else if (g_frontEndRequest.m_grandPrix) {
            if (g_frontEndRequest.m_moreRounds)
                m_sequence = kSeq500;
            else
                m_sequence = kSeq504;
        } else {
            m_sequence = kSeq508;
        }
        int numPages = 0;
        while (m_sequence[numPages] != PAGE_END)
            numPages++;
        list->count = numPages;
        list->pos = 0;
        OpenPostEventPage(this, fromReplay, m_sequence[0]);
        return;
    }
    case STATEMSG_INIT:
        m_sequence = 0;
        m_asking = false;
        return;
    }
}
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "game/eventrequest.h"
#include "profile/calculateddata.h"

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
// Used for two things that have nothing to do with each other: [0] is no pointer but the CFeListPos of the pages here (which one is
// up, how many there are); [1] is the text of screens/savesearch.cpp.
unsigned short *g_postEventScratch[2];                          // 0x00467730
