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
#include "gamemodes/task.h"
#include "vehicle/netsnapshot.h"
#include "audio/musicplayer.h"
#include "frontend/online/lobbypage.h"
#include "frontend/vehiclepick.h"
#include "assets/events.h"
#include "net/netvoice.h"
#include "core/conv.h"
#include "frontend/felist.h"
#include "track/series.h"
// The sequences of pages (codes of FlowStepB; 3 ends one).
static const unsigned char kSeq4EC[] = { 0, 3, 0, 0 };          // 0x0038D4EC
static const unsigned char kSeq4F0[] = { 0, 1, 2, 3 };          // 0x0038D4F0
static const unsigned char kSeq4F4[] = { 0, 1, 3, 0 };          // 0x0038D4F4
static const unsigned char kSeq4F8[] = { 0, 3, 0, 0 };          // 0x0038D4F8
static const unsigned char kSeq4FC[] = { 0, 2, 3, 0 };          // 0x0038D4FC
static const unsigned char kSeq500[] = { 1, 2, 3, 0 };          // 0x0038D500
static const unsigned char kSeq504[] = { 1, 0, 3, 0 };          // 0x0038D504
static const unsigned char kSeq508[] = { 0, 3, 0, 0 };          // 0x0038D508

// FUNCTION: 0x0006b7a0
// Asks whether to do what `code` says (7, 8: again; 11: leave); the text also depends on the kind of event.
void FlowStepA(CB3PostEventState *self, int code)
{
    self->m_asking = true;
    int textId;
    switch (code) {
    case 11:
        if (g_frontEndRequest.m_grandPrix)
            textId = TEXT_ASK_QUIT_GRAND_PRIX;
        else
            textId = g_frontEndRequest.m_online ? TEXT_ASK_LEAVE_ONLINE_GAME : TEXT_ASK_QUIT_EVENT;
        break;
    default:
        textId = g_frontEndRequest.m_grandPrix ? TEXT_ASK_RETRY_RACE : TEXT_ASK_RETRY;
        break;
    case 8:
        textId = g_frontEndRequest.m_grandPrix ? TEXT_ASK_RETRY_RACE : TEXT_ASK_RETRY;
        break;
    case 7:
        textId = TEXT_ASK_RESTART_GRAND_PRIX;
        break;
    }
    g_screenMgr.m_confirm.Show(code, textId);
}

// FUNCTION: 0x0006b830
// Opens page `code` of the post-event screen (0-2); 3 ends the sequence: on to the next round, or out of the race
// back to the front-end.
void __stdcall FlowStepB(CB3PostEventState *self, bool a, signed char code)
{
    self->m_asking = false;
    switch (code) {
    case 0:
        View(&g_screenMgr.m_postEvent)->OpenStats((const unsigned short *)g_postEventScratch, a);
        return;
    case 1:
        View(&g_screenMgr.m_postEvent)->OpenResults((const unsigned short *)g_postEventScratch, a);
        return;
    case 2:
        View(&g_screenMgr.m_postEvent)->OpenTotals(a, (const unsigned short *)g_postEventScratch);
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
        CTask *task = g_game.current->owner;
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
    CFeListPos *list = (CFeListPos *)g_postEventScratch;
    switch (msg) {
    case FLOW_MSG_RESULT:
        if (m_asking) {
            switch (b) {
            case 11:
                g_menuFlow.SetState(kMenuStateLoading, 0);
                g_initialMenuState = kMenuStateAutoSave;
                g_game.LeaveFor(&g_frontEnd);
                break;
            case 8:
                if (g_frontEndRequest.m_grandPrix) {
                    ((CB3ChampionshipChallenge *)&g_game.series)->Restart(true);
                    return;
                }
                // fall through
            case 7:
                FlowRestartEvent();
                break;
            case 3:
            case 4:
                FlowStepB(this, false, m_sequence[list->pos]);
                break;
            }
        } else {
            switch (b) {
            case 2:
            {
                signed char code;
                if (list->Next())
                    code = m_sequence[list->pos];
                else
                    code = 3;
                FlowStepB(this, false, code);
                break;
            }
            case 7:
            case 11:
                FlowStepA(this, b);
                break;
            case 8:
                if (g_game.IsCrashMode() && !g_onlineStage) {
                    m_asking = true;
                    FlowRestartEvent();
                    return;
                }
                FlowStepA(this, b);
                break;
            case 3:
                if (list->pos != 0) {
                    list->pos--;
                } else if (g_frontEndRequest.m_canReplay) {
                    g_menuFlow.SetState(kMenuStateReplay, 0);
                    return;
                }
                FlowStepB(this, false, m_sequence[list->pos]);
                break;
            }
        }
        return;
    case FLOW_MSG_ENTER: {
        bool fromMessage = b == (int)&g_menuFlow.m_replay;
        m_sequence = 0;
        m_asking = false;
        if (g_frontEndRequest.m_crashParty) {
            if (!g_frontEndRequest.m_moreRounds)
                m_sequence = kSeq4F0;
            else if (g_frontEndRequest.m_roundOver)
                m_sequence = kSeq4F4;
            else
                m_sequence = kSeq4EC;
            fromMessage = true;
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
        int n = 0;
        while (m_sequence[n] != 3)
            n++;
        list->count = n;
        list->pos = 0;
        FlowStepB(this, fromMessage, m_sequence[0]);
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
unsigned short *g_postEventScratch[2];                          // 0x00467730
