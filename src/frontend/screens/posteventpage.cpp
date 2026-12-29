// The screen after an event (CB3PostEventPage, g_screenMgr.m_postEvent): results and statistics, with a small menu (next
// round, retry, quit ...) or, online, prompts and a countdown until everybody has finished.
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
#include "core/inobject.h"
#include "core/conv.h"
#include "core/rdataconst.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/posteventpage.h"
#include "frontend/afterrace.h"
#include "frontend/postevent.h"
#include "frontend/online/lobbypage.h"
#include "frontend/online/crashboard.h"
#include "core/textbank.h"
#include "audio/sfxplayer.h"
#include "audio/soundmgr.h"
#include "frontend/online/boardinput.h"
#include "gamemodes/onlinemodeglobals.h"
#include "net/netsession.h"
#include "vehicle/snapshotbuffer.h"
#include "score/crashmessage.h"
#include "frontend/raceresults.h"
#include "frontend/helpbar.h"
#include "frontend/felist.h"
#include "frontend/online/onlinefe.h"
#include <stdlib.h>
#include <stdio.h>
#include <float.h>
#include "frontend/fetextrecord.h"
#include "frontend/fetext.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"

// The file's own constants, in the game's order.
const float krPostEventMenuTop        = 340.0f;
const float krSessionWaitSeconds = 115.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants236(float r) { return r * krSessionWaitSeconds; }


// The button-prompt bar of the screen: SetPrompt (0xCBDE0) open-coded.
static __forceinline void SetPromptBar(int textId, int style)
{
    const unsigned short *const *strings = g_textBank->strings;
    const unsigned short *text = strings[textId];
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[MSGBOX_YES_NO].first <= 9)
        button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_YES_NO].first]];
    if (g_promptButtons[MSGBOX_YES_NO].second <= 9)
        button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_YES_NO].second]];
    g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_YES_NO, text, button1, button2, style, false);
}

// One row of the menu: text, not disabled, not marked as new. Must be a helper.
static __forceinline void SetMaskItem(CMenuItem *item, const unsigned short *text)
{
    item->text = text;
    item->disabled = false;
    item->isNew = false;
}

#include "frontend/drivermenu.h"        // FormatTextArgs
#include "frontend/feheap.h"            // CFeWidget
#include "game/racers.h"                // g_raceState
#include "game/b3game.h"
#include "gamemodes/gamemode.h"

// FUNCTION: 0x00087600
// Rebuilds the menu from the rows the game asked for (g_frontEndRequest.m_promptRows, one bit each; the result codes go
// into m_results) and places it; `underFigures` puts it lower and narrower, under the event's figures.
// Must be an if / else with SetMaskItem in each arm.
void CPostEventView::BuildMenu(bool underFigures)
{
    if (!m_lastPage)
        return;

    int count = 0;
    for (unsigned bit = 1; bit < 0x10; bit <<= 1) {
        switch (g_frontEndRequest.m_promptRows & bit) {
        case 0:
            continue;
        case PROMPTROW_CONTINUE:
            if (g_frontEndRequest.m_grandPrix && g_frontEndRequest.m_moreRounds)
                SetMaskItem(&m_items[count], g_textBank->strings[TEXT_NEXT_RACE]);
            else
                SetMaskItem(&m_items[count], g_textBank->strings[TEXT_EVENT_CONTINUE]);
            m_results[count] = CFrontEndShared::RESULT_DONE_2;
            break;
        case PROMPTROW_RETRY:
            if (g_frontEndRequest.m_grandPrix)
                SetMaskItem(&m_items[count], g_textBank->strings[TEXT_RETRY_RACE]);
            else
                SetMaskItem(&m_items[count], g_textBank->strings[TEXT_EVENT_RETRY]);
            m_results[count] = CFrontEndShared::RESULT_RESTART_STAGE;
            break;
        case PROMPTROW_RESTART:
            if (g_frontEndRequest.m_grandPrix)
                SetMaskItem(&m_items[count], g_textBank->strings[TEXT_RESTART_GP]);
            else
                SetMaskItem(&m_items[count], g_textBank->strings[TEXT_EVENT_RESTART]);
            m_results[count] = CFrontEndShared::RESULT_RESTART;
            break;
        case PROMPTROW_QUIT:
            if (g_frontEndRequest.m_online)
                SetMaskItem(&m_items[count], g_textBank->strings[TEXT_LEAVE_GAME]);
            else
                SetMaskItem(&m_items[count], g_textBank->strings[TEXT_EVENT_QUIT]);
            m_results[count] = CFrontEndShared::RESULT_QUIT_EVENT;
            break;
        }
        count++;
    }
    if (count == 0)
        return;

    CFeListPos *list = &m_list;
    list->pos = 0;
    list->count = (unsigned short)count;
    if (underFigures)
        g_widgetMgr.m_vSelect.Setup(84.0f, krPostEventMenuTop, 30.0f, 40.0f, list, m_items, false, 150.0f, false);
    else
        g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, m_items, false, 400.0f, false);
    RefreshButtons();
}

// FUNCTION: 0x000877d0 SetPageButtons
// Sets which pad buttons the screen offers (`mask`: HINT_ bits), and shows them in the prompt bar. The two numbers are all the
// prompts that stand beside B ("back", "quit", "replay" ..) and all beside A ("select", "continue", "retry" ..).
void __stdcall SetPageButtons(CB3PostEventPage *screen, unsigned __int64 mask)
{
    CPostEventView *s = View(screen);
    s->m_canGoBack = (mask & 0x419E9003) != 0;
    s->m_canAccept = (mask & 0x000001C00020681Cui64) != 0;
    if (mask != s->m_mask) {
        s->m_mask = mask;
        s->RefreshButtons();
    }
}

// FUNCTION: 0x00087830
// Online: fills in the results that have come since the screen was opened, and who has won with them.
void RefreshLateResults()
{
    RefreshMissingResults(&g_widgetMgr.m_postEvent);
    FillOnlineTeamResult(&g_frontEndRequest);
    ShowWinnerCaption(g_frontEndRequest.m_titleStyle, &g_widgetMgr.m_heading);
}

// FUNCTION: 0x00087860
// Works out the prompt bar's buttons from the screen's state and opens the bar anew.
void CPostEventView::RefreshButtons()
{
    CONV_ALIGN_NEED();                  // must stay: its callers 0x877D0, 0x87600 and 0x87790 align the stack for it
    unsigned __int64 mask = 0;
    if (g_onlineStage) {
        if (g_widgetMgr.m_vSelect.m_active) {
            mask = HINT_SELECT;
            if (m_list.count > 1)
                mask = HINT_SELECT | HINT_CHANGE;
        } else {
            mask = m_mask;
        }
    } else {
        if (m_canGoBack) {
            mask = HINT_REPLAY;
            if (!m_backToReplay)
                mask = HINT_BACK;
        }
        if (g_widgetMgr.m_vSelect.m_active) {
            mask |= HINT_SELECT;
            if (m_list.count > 1)
                mask |= HINT_CHANGE;
        } else {
            mask |= HINT_CONTINUE;
        }
    }
    CFeWidget *side = &g_widgetMgr.m_prompts;
    if (g_widgetMgr.m_prompts.m_active)
        side->Release();
    g_widgetMgr.m_prompts.Prepare(mask, PADARROW_UP_DOWN);
}

// Init must call FormatTextArgs through this helper: called directly, functions further down take their parameters in
// other registers.
static __forceinline void MaskCaptionText(const int *args, unsigned short *out, const unsigned short *fmt,
                                          const int *rest)
{
    FormatTextArgs(args, out, fmt, rest);
}

// FUNCTION: 0x00087900
// Opens the screen: `list` is the (position, count) pair of the pages after the event (null: none), `id` the
// text id of the caption (TEXT_NONE: no text). `slideIn`: the bars are not up yet (from the game or the replay) and slide in.
void CPostEventView::Init(bool slideIn, const unsigned short *list, int id)
{
    { CVec4 align16; (void)align16; }   // ONLY-MATCHING: makes the stack frame 16-byte aligned
    MakeCurrent(slideIn);
    m_loadingShown = false;
    m_finishedTime = 0.0f;
    m_promptKind = PROMPT_NONE;
    unsigned short *texts = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x80;
    m_countdownText = texts;
    m_medalPending = false;
    m_mask = 0xFFFFFFFFu;
    // B goes to the page before; on the first page to the replay, if there is one.
    if (list) {
        if (list[0] > 0) {
            m_canGoBack = true;
            m_backToReplay = false;
        } else if (g_frontEndRequest.m_canReplay) {
            m_canGoBack = true;
            m_backToReplay = true;
        } else {
            m_canGoBack = false;
            m_backToReplay = true;
        }
        m_lastPage = (list[0] + 1 == list[1]);
    } else {
        m_canGoBack = false;
        m_backToReplay = false;
        m_lastPage = false;
    }
    // The heading has the medal beside it, or says who won.
    int style;
    switch (g_frontEndRequest.m_medal) {
    case REQUESTMEDAL_GOLD:
        style = HEADING_GOLD;
        break;
    case REQUESTMEDAL_SILVER:
        style = HEADING_SILVER;
        break;
    case REQUESTMEDAL_BRONZE:
        style = HEADING_BRONZE;
        break;
    default:
        style = g_frontEndRequest.m_titleStyle;
        break;
    }

    CB3BackgroundComponent &fader = g_widgetMgr.m_background;
    fader.m_active = true;
    // Two separate reads, here and in this order.
    int lo = g_widgetMgr.m_background.m_layer + 1;
    int hi = g_widgetMgr.m_background.m_layer + 2;
    fader.m_loadingShown = g_frontEndShared.m_loading;
    fader.m_0B = false;
    fader.m_style = 8;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_frontEndShared.m_spritePool.m_layers[hi].mode = 16;
    g_frontEndShared.m_spritePool.m_layers[lo].mode = 8;
    if (fader.m_loadingShown) {
        fader.Start(0);
        fader.LayPattern();
    }

    // The title, with "round n of m" filled in.
    if (id < TEXT_NONE) {
        unsigned short *text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x40;
        m_caption = text;
        int arg1 = g_frontEndRequest.m_numRounds;
        int arg0 = g_frontEndRequest.m_round;
        MaskCaptionText(&arg0, (unsigned short *)m_caption, g_textBank->strings[id], &arg1);
        g_widgetMgr.m_heading.SetText(style, m_caption);
    } else {
        m_caption = 0;
        FeTitleSetStyle(&g_widgetMgr.m_heading, style);
    }
    g_widgetMgr.m_promptBar.Refresh();
    RefreshButtons();
}

// FUNCTION: 0x00087ad0
// Opens the screen as the result page.
bool CPostEventView::OpenResults(const unsigned short *list, bool slideIn)
{
    Init(slideIn, list, g_frontEndRequest.m_resultTextId);
    if (g_frontEndRequest.m_grandPrix) {
        g_widgetMgr.m_postEvent.PrepareSeriesStandings();   // 0xE54F0 CB3PostEventComponent::PrepareSeriesStandings (this=EDI)
        if (!g_frontEndRequest.m_moreRounds)
            m_medalPending = true;
    } else if (g_frontEndRequest.m_crashParty || (g_frontEndRequest.m_twoPlayers && g_frontEndRequest.m_online && !g_frontEndRequest.m_teams)) {
        ShowResultStandings(&g_widgetMgr.m_postEvent);
    }
    return true;
}

// FUNCTION: 0x00087b40
// Opens the screen as the statistics page, with the menu. `a`: Init's slideIn; then whether there are figures above the menu.
bool CPostEventView::OpenStats(const unsigned short *list, bool a)
{
    Init(a, list, g_frontEndRequest.m_statsTextId);
    ShowRaceResults(&g_widgetMgr.m_postEvent);
    if (!g_widgetMgr.m_postEvent.m_active)
        a = false;
    else
        a = g_widgetMgr.m_postEvent.m_numItems > 0;
    BuildMenu(a);
    return true;
}

// FUNCTION: 0x00087ba0
// Opens the screen as the page of the totals, with the menu: the events won by each of two players, or the figures of the event; in
// a Crash Party nothing above the menu. `a` as in OpenStats.
bool CPostEventView::OpenTotals(bool a, const unsigned short *list)
{
    int id = TEXT_NONE;
    if (!g_frontEndRequest.m_crashParty) {
        if (g_frontEndRequest.m_twoPlayers) {
            ShowTotalWins(&g_widgetMgr.m_postEvent);
            id = TEXT_SCORE_TITLE;
        } else {
            ShowRaceResults(&g_widgetMgr.m_postEvent);
            id = g_frontEndRequest.m_statsTextId;
        }
    }
    Init(a, list, id);
    if (!g_widgetMgr.m_postEvent.m_active)
        a = false;
    else
        a = g_widgetMgr.m_postEvent.m_numItems > 0;
    BuildMenu(a);
    return true;
}

// FUNCTION: 0x00087c30
bool CPostEventView::AskLeave()
{
    Init(false, 0, g_frontEndRequest.m_statsTextId);
    m_promptKind = PROMPT_LEAVE;
    SetPromptBar(TEXT_ASK_LEAVE_NOT_ALL_FINISHED, ANSWER_NO);
    return true;
}

// FUNCTION: 0x00087cb0
bool CPostEventView::AskQuit()
{
    Init(false, 0, g_frontEndRequest.m_statsTextId);
    m_promptKind = PROMPT_QUIT;
    SetPromptBar(TEXT_ASK_QUIT, ANSWER_YES);
    return true;
}

// FUNCTION: 0x00087d30
// Opens the screen with "Leaving in %1 seconds" and CANCEL, and tells the other players. 20 seconds; the first text says 21, but
// the next frame's PromptCountdown writes it anew.
bool CPostEventView::PromptCountdownStart()
{
    Init(false, 0, g_frontEndRequest.m_statsTextId);
    m_promptKind = PROMPT_COUNTDOWN;
    m_countdown = kTwenty;
    int value = 21;
    FormatInt(&value, m_countdownText, g_textBank->strings[TEXT_LEAVING_IN_SECONDS]);
    const unsigned short *text = m_countdownText;
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[MSGBOX_CANCEL].first <= 9)
        button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[MSGBOX_CANCEL].first]];
    if (g_promptButtons[MSGBOX_CANCEL].second <= 9)
        button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[MSGBOX_CANCEL].second]];
    g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_CANCEL, text, button1, button2, ANSWER_CANCEL, false);
    SendLeaveCountdown();
    return true;
}

// The pick-list help text of the screen (0x46889C, one entry).
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// Must be a helper: the `ready || m_loadingShown` value is then made once and stored once. (`ready` in Update: the results are
// still being counted up.)
static __forceinline void HidePrompts(bool hide) { g_widgetMgr.m_prompts.m_hidden = hide; }

// FUNCTION: 0x00087de0
// Per frame while the screen runs: while the game loads, heading and help text say "LOADING" and nothing else happens. While the
// results are still being shown, accept hurries them on; after that the title's medal is set once and the screen
// takes the active player's input.
void CB3PostEventPage::Update()
{
    const unsigned short **bank;        // ONLY-MATCHING: set but never used
    CONV_ALIGN_NEED();
    CPostEventView *view = this;
    bool ready = g_widgetMgr.m_postEvent.m_active && !g_widgetMgr.m_postEvent.m_finished;
    HidePrompts(ready || view->m_loadingShown);
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    if (view->m_loadingShown != g_frontEndShared.m_loading) {
        view->m_loadingShown = g_frontEndShared.m_loading;
        if (view->m_loadingShown) {
            g_widgetMgr.m_heading.m_newTextId = TEXT_LOADING_TITLE;
            bank = g_textBank->strings;
            const unsigned short *help = g_textBank->strings[TEXT_LOADING_TITLE];
            g_singleHelp.list.pos = 0;
            g_singleHelp.text = help;
            g_singleHelp.list.count = 1;
            g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, krPopupTop, &g_singleHelp.list, 0);
        } else {
            g_widgetMgr.m_heading.m_newText = view->m_caption;
            g_widgetMgr.m_helpBar.Release();
        }
        g_widgetMgr.m_vSelect.m_menuFadingOut = view->m_loadingShown;
    }
    if (view->m_loadingShown)
        return;
    if (ready) {
        if (g_game.input.MenuAccept(0))
            g_widgetMgr.m_postEvent.m_clock = krPopupWidth;     // 600 seconds: later than anything on it ends
        return;
    }
    if (view->m_medalPending) {
        int style;
        switch (g_frontEndRequest.m_seriesMedal) {  // 0x463D40 (+0xC8)
        case REQUESTMEDAL_GOLD:
            style = HEADING_GOLD;
            break;
        case REQUESTMEDAL_SILVER:
            style = HEADING_SILVER;
            break;
        case REQUESTMEDAL_BRONZE:
            style = HEADING_BRONZE;
            break;
        default:
            style = g_frontEndRequest.m_titleStyle;
            break;
        }
        g_widgetMgr.m_heading.ShowMedal(style, g_frontEndRequest.m_placeTextId);
        view->m_medalPending = false;
    }
    view->UpdateInput(&g_pads[g_padOfPlayer1]);
}

// FUNCTION: 0x00087f40 ?UpdateInput@CPostEventView@@
// Per-frame input of the screen. Online the prompt that is up is polled; otherwise back leaves (when the
// mask allows it), and with the menu showing the pad moves the selection or confirms it (its result code
// is in m_results), without it accept starts the fade-out.
// In the back branch the two reads and the four stores must keep their order.
void CPostEventView::UpdateInput(CPad *player)
{
    if (g_onlineStage) {
        switch (m_promptKind) {
        case PROMPT_NONE:
            UpdateResults(player);
            UpdateAutoLeave();
            return;
        case PROMPT_QUIT:
            PollQuitEventPrompt(this);
            UpdateAutoLeave();
            return;
        case PROMPT_LEAVE:
            PollLeavePagePrompt(PostEventViewArg(this));
            UpdateAutoLeave();
            return;
        case PROMPT_COUNTDOWN:
            PromptCountdown();
            break;
        }
        UpdateAutoLeave();
        return;
    }
    if (m_canGoBack && g_game.input.MenuBack(0)) {
        float timer = g_feFadeDuration;
        bool flag = m_backToReplay;
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
        g_frontEndShared.m_timer = timer;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        g_frontEndShared.m_startFlag = flag;
        PlayFeBackSound();
        return;
    }
    if (g_widgetMgr.m_vSelect.m_active) {
        if (g_game.input.MenuAccept(0)) {
            FeStartScreenForward(&g_frontEndShared, m_results[m_list.pos], false);
            return;
        }
        if (g_game.input.MenuUp(0) && m_list.pos != 0) {
            m_list.pos--;
            return;
        }
        if (g_game.input.MenuDown(0))
            m_list.Next();
    } else if (g_game.input.MenuAccept(0)) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_2;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        g_frontEndShared.m_pad = g_game.input.acceptPad;
        PlayFeStartSound();
    }
}
void LeavePostEventPage();

// FUNCTION: 0x00088170
// "Are you sure you want to quit?": NO goes back to the results, YES leaves.
void __stdcall PollQuitEventPrompt(CPostEventView *view)
{
    if (g_quitRequested)
        LeavePostEventPage();
    if (g_widgetMgr.m_messageBox.Poll(0, true) == ANSWER_NO) {
        view->m_promptKind = CPostEventView::PROMPT_NONE;
        g_widgetMgr.m_messageBox.DoRelease();
    }
    if (g_widgetMgr.m_messageBox.Poll(0, true) == ANSWER_YES) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_QUIT_GAME;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        PlayFeStartSound();
    }
}
void LeavePostEventPage();

// FUNCTION: 0x00088230
// "Are you sure you want to leave? Not all racers have finished" (`view` is not used): the question answers itself when the
// mode ends the event or everyone has finished; else NO goes back to the results and YES on to the countdown.
void __stdcall PollLeavePagePrompt(SPostEventViewArg view)
{
    if (g_quitRequested)
        LeavePostEventPage();
    if (NetAllPlayersFinished())
        LeavePostEventPage();
    if (g_widgetMgr.m_messageBox.Poll(0, true) == ANSWER_NO) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_STAY;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        PlayFeBackSound();
    } else if (g_widgetMgr.m_messageBox.Poll(0, true) == ANSWER_YES) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_COUNTDOWN;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        PlayFeStartSound();
    }
}
void LeavePostEventPage();

// FUNCTION: 0x00088380
// "Leaving in %1 seconds": CANCEL takes the leaving back; otherwise the screen is left when the time
// is up or all have finished (LeavePostEventPage says who goes along).
void CPostEventView::PromptCountdown()
{
    CONV_ALIGN_NEED();                  // must stay: the caller 0x87F40 aligns the stack for it
    if (g_widgetMgr.m_messageBox.Poll(0, true) == ANSWER_CANCEL) {
        SendLeaveCancelled();
        g_widgetMgr.m_messageBox.DoRelease();
        g_frontEndShared.m_result = CFrontEndShared::RESULT_STAY;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        PlayFeStartSound();
        return;
    }
    float left = m_countdown - g_timeStep;
    m_countdown = left;
    if (left < 0.0f || NetAllPlayersFinished()) {
        LeavePostEventPage();
        return;
    }
    FormatTextNumber(m_countdownText, TEXT_LEAVING_IN_SECONDS, left);
    CB3MessageBoxComponent *prompt = &g_widgetMgr.m_messageBox;
    if (!prompt->m_active)
        prompt->SetPrompt(MSGBOX_CANCEL, m_countdownText, ANSWER_CANCEL, false);
    else
        prompt->SetText(m_countdownText);
}
void LeavePostEventPage();

// FUNCTION: 0x00088490 ?UpdateResults@CPostEventView@@
// Back and accept while the results are up online: the button prompts that are shown decide what they do.
void CPostEventView::UpdateResults(CPad *player)
{
    unsigned __int64 mask = m_mask;
    bool quit = false, quitToLobby = false, continueToLobby = false;
    if ((mask & BUTTON_QUIT) == BUTTON_QUIT) quit = true;
    if ((mask & BUTTON_QUIT_TO_LOBBY) == BUTTON_QUIT_TO_LOBBY) quitToLobby = true;
    if ((mask & BUTTON_CONTINUE_TO_LOBBY) == BUTTON_CONTINUE_TO_LOBBY) continueToLobby = true;
    if (m_canGoBack && player->menu.rep[kMenuBack].pressed) {
        if (quit) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_ASK_QUIT;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
        } else if (quitToLobby) {
            if (NetAllPlayersFinished()) {
                LeavePostEventPage();
            } else {
                g_frontEndShared.m_result = CFrontEndShared::RESULT_ASK_LEAVE;
                g_frontEndShared.m_startFlag = false;
                g_frontEndShared.m_timer = g_feFadeDuration;
                g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
                PlayFeStartSound();
            }
        } else {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            PlayFeBackSound();
        }
    }
    if (g_quitRequested)
        LeavePostEventPage();
    if (m_canAccept && player->menu.rep[kMenuAccept].pressed) {
        if (continueToLobby) {
            if (NetAllPlayersFinished()) {
                LeavePostEventPage();
                return;
            }
            g_frontEndShared.m_result = CFrontEndShared::RESULT_ASK_LEAVE;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
        } else {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            PlayFeStartSound();
        }
    }
}

// FUNCTION: 0x00088720
// Leaves the screen for the lobby; in Team Crush, or on the game owner's console, all players are told to
// leave for the menus.
void LeavePostEventPage()
{
    CB3StageLogic *mode = g_game.current->mode;
    if (mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_COOPERATIVE || g_netSession.IsGameOwner())
        SendLeaveNow();
    g_frontEndShared.m_result = CFrontEndShared::RESULT_TO_LOBBY;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = g_feFadeDuration;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
    PlayFeStartSound();
}

// FUNCTION: 0x000887c0
// Leaves the screen by itself 115 seconds after all players have finished.
void CPostEventView::UpdateAutoLeave()
{
    if (!NetAllPlayersFinished())
        return;
    m_finishedTime += g_timeStep;
    if (m_finishedTime > 115.0f) {                // must be a plain number
        if ((m_mask & BUTTON_CONTINUE_TO_LOBBY) == BUTTON_CONTINUE_TO_LOBBY) {
            LeavePostEventPage();
            return;
        }
        if (m_canAccept) {
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
        }
    }
}

extern UTF16 g_feBoardTexts[9][5][35];                             // 0x00467A28

// Layout constants of the online score table.
extern float g_boardCellSizes[9];  // 0x003EAFF4
extern const float krBoardAnchorX; extern const float krTableHeight; extern const float krBoardTop; extern const float krPanelSpan;  // 0x0056C570, 0x0056C59C, 0x0056C5BC, 0x0056C5C4

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
float g_boardCellSizes[9] = { 15.0f, 170.0f, 100.0f, 110.0f, 115.0f, 5.0f, 5.0f, 5.0f, 5.0f }; // 0x003EAFF4 must be plain numbers
// ==== end of data ====
