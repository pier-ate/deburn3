// The screen after an event (CB3PostEventPage, g_screenMgr.m_s0D28): results and statistics, with a small menu (next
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
#include "core/rdataconst.h"            // g_k3A7950 g_k3A1234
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
#include "gamemodes/modec.h"
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"
#include "score/scoremessage.h"
#include "frontend/loadscreen.h"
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
const float krHintTextTop        = 340.0f;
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
    if (g_promptButtons[7].first <= 9)
        button1 = strings[g_buttonTextIds[g_promptButtons[7].first]];
    if (g_promptButtons[7].second <= 9)
        button2 = strings[g_buttonTextIds[g_promptButtons[7].second]];
    g_widgetMgr.m_messageBox.SetPromptTexts(7, text, button1, button2, style, false);
}

// One row of the menu: text, not enabled, not highlighted. Must be a helper.
static __forceinline void SetMaskItem(CMenuItem *it, const unsigned short *text)
{
    it->text = text;
    it->enabled = false;
    it->highlight = false;
}

#include "frontend/drivermenu.h"        // FormatTextArgs
#include "frontend/feheap.h"            // g_feHeapLayers
#include "game/racers.h"                // g_raceState

// FUNCTION: 0x00087600
// Rebuilds the menu from the rows the game asked for (g_frontEndRequest+0x24 bits 1, 2, 4 and 8: one entry each, with
// its result code in m_pad2c) and places it; `flag` puts it lower and narrower, under the event's figures.
// Must be an if / else with SetMaskItem in each arm.
void CMaskScreenView::BuildMenu(bool flag)
{
    if (!m_lastPage)
        return;

    int count = 0;
    for (unsigned bit = 1; bit < 0x10; bit <<= 1) {
        switch (g_frontEndRequest.m_promptRows & bit) {  // 0x463C9C (+0x24)
        case 0:
            continue;
        case 1:
            if (g_frontEndRequest.m_grandPrix && g_frontEndRequest.m_moreRounds)
                SetMaskItem(&((CMenuItem *)m_pad08)[count], g_textBank->strings[0x2C6C / 4]);
            else
                SetMaskItem(&((CMenuItem *)m_pad08)[count], g_textBank->strings[0xDA4 / 4]);
            m_pad2c[count] = 2;
            break;
        case 2:
            if (g_frontEndRequest.m_grandPrix)
                SetMaskItem(&((CMenuItem *)m_pad08)[count], g_textBank->strings[0x271C / 4]);
            else
                SetMaskItem(&((CMenuItem *)m_pad08)[count], g_textBank->strings[0xDA8 / 4]);
            m_pad2c[count] = 8;
            break;
        case 4:
            if (g_frontEndRequest.m_grandPrix)
                SetMaskItem(&((CMenuItem *)m_pad08)[count], g_textBank->strings[0x2720 / 4]);
            else
                SetMaskItem(&((CMenuItem *)m_pad08)[count], g_textBank->strings[0xDAC / 4]);
            m_pad2c[count] = 7;
            break;
        case 8:
            if (g_frontEndRequest.m_online)
                SetMaskItem(&((CMenuItem *)m_pad08)[count], g_textBank->strings[0xE98 / 4]);
            else
                SetMaskItem(&((CMenuItem *)m_pad08)[count], g_textBank->strings[0xDB0 / 4]);
            m_pad2c[count] = 0xB;
            break;
        }
        count++;
    }
    if (count == 0)
        return;

    CFeListPos *list = (CFeListPos *)&m_pad04[0];
    list->pos = 0;
    list->count = (unsigned short)count;
    if (flag)
        g_widgetMgr.m_vSelect.Setup(84.0f, krHintTextTop, 30.0f, 40.0f, list, (CMenuItem *)&m_pad08[0], false, 150.0f, false);
    else
        g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, (CMenuItem *)&m_pad08[0], false, 400.0f, false);
    RefreshButtons();
}

// FUNCTION: 0x000877d0 ScreenSetMask
// Sets which pad buttons the screen offers, and shows them in the prompt bar.
void __stdcall ScreenSetMask(CB3PostEventPage *screen, unsigned __int64 mask)
{
    CMaskScreenView *s = View(screen);
    s->m_canGoBack = (mask & 0x419E9003) != 0;
    s->m_canAccept = (mask & 0x000001C00020681Cui64) != 0;
    if (mask != s->m_mask) {
        s->m_mask = mask;
        s->RefreshButtons();
    }
}

// FUNCTION: 0x00087830
void RefreshLateResults()
{
    RefreshMissingResults(&g_widgetMgr.m_postEvent);
    FillOnlineTeamResult(g_raceRequest);
    ShowWinnerCaption(g_frontEndRequest.m_titleStyle, &g_widgetMgr.m_heading);
}

// FUNCTION: 0x00087860
// Works out the prompt bar's buttons from the screen's state and opens the bar anew.
void CMaskScreenView::RefreshButtons()
{
    CONV_ALIGN_NEED();                  // must stay: its callers 0x877D0, 0x87600 and 0x87790 align the stack for it
    unsigned __int64 mask = 0;
    if (g_onlineStage) {
        if (g_widgetMgr.m_vSelect.m_active) {
            mask = 4;
            if (m_listCount > 1)
                mask = 0x104;
        } else {
            mask = m_mask;
        }
    } else {
        if (m_canGoBack) {
            mask = 0x40000;
            if (!m_backKeepsMenus)
                mask = 1;
        }
        if (g_widgetMgr.m_vSelect.m_active) {
            mask |= 4;
            if (m_listCount > 1)
                mask |= 0x100;
        } else {
            mask |= 0x10;
        }
    }
    CFeWidget *side = &g_widgetMgr.m_prompts;
    if (g_widgetMgr.m_prompts.m_active)
        side->Release();
    g_widgetMgr.m_prompts.Prepare(mask, 3);
}

// Init must call FormatTextArgs through this helper: called directly, functions further down take their parameters in
// other registers.
static __forceinline void MaskCaptionText(const int *args, unsigned short *out, const unsigned short *fmt,
                                          const int *rest)
{
    FormatTextArgs(args, out, fmt, rest);
}

// FUNCTION: 0x00087900
// Opens the screen: `list` is the (position, count) pair of the menu list (null: none), `id` the
// text id of the caption (>= 0xF90: no text).
void CMaskScreenView::Init(bool a, const unsigned short *list, int id)
{
    { CVec4 align16; (void)align16; }   // ONLY-MATCHING: makes the stack frame 16-byte aligned
    ((CScreen *)this)->MakeCurrent(a);
    m_loadingShown = false;
    m_finishedTime = 0.0f;
    m_promptKind = 0;
    unsigned short *texts = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x80;
    m_countdownText = (int)texts;
    m_medalPending = false;
    m_mask = 0xFFFFFFFFu;
    if (list) {
        if (list[0] > 0) {
            m_canGoBack = true;
            m_backKeepsMenus = false;
        } else if (g_frontEndRequest.m_canReplay) {
            m_canGoBack = true;
            m_backKeepsMenus = true;
        } else {
            m_canGoBack = false;
            m_backKeepsMenus = true;
        }
        m_lastPage = (list[0] + 1 == list[1]);
    } else {
        m_canGoBack = false;
        m_backKeepsMenus = false;
        m_lastPage = false;
    }
    int style;
    switch (g_frontEndRequest.m_medal) {
    case 0:
        style = 0;
        break;
    case 1:
        style = 1;
        break;
    case 2:
        style = 2;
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
    fader.m_loadingShown = g_feFade.m_loading;
    fader.m_0B = false;
    fader.m_style = 8;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 16;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
    if (fader.m_loadingShown) {
        fader.Start(0);
        fader.Update();
    }

    unsigned short *&caption = *(unsigned short **)((char *)this + 0x28);   // m_28
    if (id < 0xF90) {
        unsigned short *text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x40;
        caption = text;
        int arg1 = g_frontEndRequest.m_numRounds;
        int arg0 = g_frontEndRequest.m_round;
        MaskCaptionText(&arg0, caption, g_textBank->strings[id], &arg1);
        g_widgetMgr.m_heading.SetText(style, caption);
    } else {
        caption = 0;
        FeTitleSetStyle(&g_widgetMgr.m_heading, style);
    }
    g_widgetMgr.m_promptBar.Refresh();
    RefreshButtons();
}

// FUNCTION: 0x00087ad0
// Opens the screen as the result page.
bool CMaskScreenView::OpenResults(const unsigned short *list, bool a)
{
    Init(a, list, g_frontEndRequest.m_resultTextId);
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
// Opens the screen as the statistics page, with the menu.
bool CMaskScreenView::OpenStats(const unsigned short *list, bool a)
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
bool CMaskScreenView::OpenTotals(bool a, const unsigned short *list)
{
    int id = 0xF90;
    if (!g_frontEndRequest.m_crashParty) {
        if (g_frontEndRequest.m_twoPlayers) {
            ShowTotalWins(&g_widgetMgr.m_postEvent);
            id = 0xB1A;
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
bool CMaskScreenView::PromptConfirm()
{
    Init(false, 0, g_frontEndRequest.m_statsTextId);
    m_promptKind = 2;
    SetPromptBar(0x124, 5);
    return true;
}

// FUNCTION: 0x00087cb0
bool CMaskScreenView::PromptSelect()
{
    Init(false, 0, g_frontEndRequest.m_statsTextId);
    m_promptKind = 1;
    SetPromptBar(0x123, 4);
    return true;
}

// FUNCTION: 0x00087d30
// The countdown prompt: the text is the screen's string with a number (21) formatted into it.
bool CMaskScreenView::PromptCountdownStart()
{
    Init(false, 0, g_frontEndRequest.m_statsTextId);
    m_promptKind = 3;
    *(float *)m_pad40 = g_k3A7950;
    int value = 21;
    FormatInt(&value, (UTF16 *)m_countdownText, g_textBank->strings[0x126]);
    const unsigned short *text = (const unsigned short *)m_countdownText;
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[3].first <= 9)
        button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[3].first]];
    if (g_promptButtons[3].second <= 9)
        button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[3].second]];
    g_widgetMgr.m_messageBox.SetPromptTexts(3, text, button1, button2, 1, false);
    MarkPlayersPending();
    return true;
}

// The pick-list help text of the screen (0x46889C, one entry).
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// Must be a helper: the `ready || m_loadingShown` value is then made once and stored once.
static __forceinline void SetW0D80Flag(bool b) { RawAt<bool>(&g_widgetMgr.m_prompts, 0xAC) = b; }

// FUNCTION: 0x00087de0
// Per frame while the screen runs (phase 5): shows or hides the help text when the status flag changes. While the
// results are still being shown, accept hurries them on; after that the title's medal is set once and the screen
// takes the active player's input.
void CB3PostEventPage::Update()
{
    const unsigned short **bank;        // ONLY-MATCHING: set but never used
    CONV_ALIGN_NEED();
    CMaskScreenView *view = (CMaskScreenView *)this;
    bool ready = g_widgetMgr.m_postEvent.m_active && !RawAt<bool>(&g_widgetMgr.m_postEvent, 0x204);
    SetW0D80Flag(ready || view->m_loadingShown);
    if (g_feFade.m_phase != 5)
        return;
    if (view->m_loadingShown != g_feFade.m_loading) {
        view->m_loadingShown = g_feFade.m_loading;
        if (view->m_loadingShown) {
            RawAt<short>(&g_widgetMgr.m_heading, 0x24) = 0xC1;
            bank = g_textBank->strings;
            const unsigned short *help = g_textBank->strings[0xC1];
            g_singleHelp.list.pos = 0;
            g_singleHelp.text = help;
            g_singleHelp.list.count = 1;
            g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, krPopupTop, &g_singleHelp.list, 0);
        } else {
            RawAt<int>(&g_widgetMgr.m_heading, 0x20) = view->m_caption;
            g_widgetMgr.m_helpBar.Release();
        }
        RawAt<bool>(&g_widgetMgr.m_vSelect, 0xD0) = view->m_loadingShown;
    }
    if (view->m_loadingShown)
        return;
    if (ready) {
        if (g_game.input.MenuAccept(0))
            RawAt<float>(&g_widgetMgr.m_postEvent, 0x13C) = krPopupWidth;
        return;
    }
    if (view->m_medalPending) {
        int dir;
        switch (g_frontEndRequest.m_seriesMedal) {  // 0x463D40 (+0xC8)
        case 0:
            dir = 0;
            break;
        case 1:
            dir = 1;
            break;
        case 2:
            dir = 2;
            break;
        default:
            dir = g_frontEndRequest.m_titleStyle;
            break;
        }
        g_widgetMgr.m_heading.ShowMedal(dir, g_frontEndRequest.m_placeTextId);
        view->m_medalPending = false;
    }
    view->UpdateInput(&g_onlinePlayers[g_onlineActivePlayer]);
}

// FUNCTION: 0x00087f40 ?UpdateInput@CMaskScreenView@@
// Per-frame input of the screen. With the online flag set the prompt of the screen's kind
// (m_promptKind: 0 results, 1 select, 2 confirm, 3 countdown) is polled; otherwise back leaves (when the
// mask allows it), and with the menu showing the pad moves the selection or confirms it (its result code
// is one of the signed bytes at +0x2C), without it accept starts the fade-out.
// In the back branch the two reads and the four stores must keep their order.
void CMaskScreenView::UpdateInput(COnlinePlayerInput *player)
{
    if (g_onlineStage) {
        switch (m_promptKind) {
        case 0:
            UpdateResults(player);
            UpdateAutoLeave();
            return;
        case 1:
            PollSelectPrompt(this);
            UpdateAutoLeave();
            return;
        case 2:
            PollConfirmPrompt(MaskViewArg(this));
            UpdateAutoLeave();
            return;
        case 3:
            PromptCountdown();
            break;
        }
        UpdateAutoLeave();
        return;
    }
    if (m_canGoBack && g_game.input.MenuBack(0)) {
        float timer = g_feFadeDuration;
        bool flag = m_backKeepsMenus;
        g_feFade.m_result = 3;
        g_feFade.m_timer = timer;
        g_feFade.m_phase = 4;
        g_feFade.m_startFlag = flag;
        PlayFeBackSound();
        return;
    }
    if (g_widgetMgr.m_vSelect.m_active) {
        if (g_game.input.MenuAccept(0)) {
            FeStartScreenForward(&g_feFade, ((signed char *)this)[0x2C + ((CFeListPos *)((char *)this + 4))->pos], false);
            return;
        }
        if (g_game.input.MenuUp(0) && ((CFeListPos *)((char *)this + 4))->pos != 0) {
            ((CFeListPos *)((char *)this + 4))->pos--;
            return;
        }
        if (g_game.input.MenuDown(0))
            ((CFeListPos *)((char *)this + 4))->Next();
    } else if (g_game.input.MenuAccept(0)) {
        g_feFade.m_result = 2;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        g_feFade.m_pad = g_game.input.m_b38;
        PlayFeStartSound();
    }
}
void LeavePostEventPage();

// FUNCTION: 0x00088170
// The "select" prompt: answer 5 goes back to the results, answer 4 leaves.
void __stdcall PollSelectPrompt(CMaskScreenView *view)
{
    if (RawAt<char>(RawAt<void *>(g_session, 0x1B8), 0x5D))
        LeavePostEventPage();
    if (g_widgetMgr.m_messageBox.Poll(0, true) == 5) {
        view->m_promptKind = 0;
        g_widgetMgr.m_messageBox.DoRelease();
    }
    if (g_widgetMgr.m_messageBox.Poll(0, true) == 4) {
        g_feFade.m_result = 0x42;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    }
}
void LeavePostEventPage();

// FUNCTION: 0x00088230
// The "confirm" prompt (`view` is not used): leaves (LeavePostEventPage) when
// the session flag is set or everyone finished; answer 5 goes to phase 4 (back sound), answer 4
// to phase 3 (start sound).
void __stdcall PollConfirmPrompt(SMaskViewArg view)
{
    if (RawAt<char>(RawAt<void *>(g_session, 0x1B8), 0x5D))
        LeavePostEventPage();
    if (NetAllPlayersFinished())
        LeavePostEventPage();
    if (g_widgetMgr.m_messageBox.Poll(0, true) == 5) {
        g_feFade.m_result = 0x45;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        PlayFeBackSound();
    } else if (g_widgetMgr.m_messageBox.Poll(0, true) == 4) {
        g_feFade.m_result = 0x44;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    }
}
void LeavePostEventPage();

// FUNCTION: 0x00088380
// The countdown prompt: answer 1 leaves for phase 3 (state 0x45); otherwise the timer runs down
// and the screen is left (LeavePostEventPage) when it expires or every player finished, else the
// remaining time is formatted into the prompt text.
void CMaskScreenView::PromptCountdown()
{
    CONV_ALIGN_NEED();                  // must stay: the caller 0x87F40 aligns the stack for it
    if (g_widgetMgr.m_messageBox.Poll(0, true) == 1) {
        MarkPlayersPending4();
        g_widgetMgr.m_messageBox.DoRelease();
        g_feFade.m_result = 0x45;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
        return;
    }
    float *timer = (float *)((char *)this + 0x40);
    float left = *timer - g_timeStep;
    *timer = left;
    if (left < 0.0f || NetAllPlayersFinished()) {
        LeavePostEventPage();
        return;
    }
    FormatTextNumber((UTF16 *)m_countdownText, 0x126, left);
    CB3MessageBoxComponent *prompt = &g_widgetMgr.m_messageBox;
    if (!((char *)prompt)[0xA])
        prompt->SetPrompt(3, (const unsigned short *)m_countdownText, 1, false);
    else
        prompt->SetText((const unsigned short *)m_countdownText);
}
void LeavePostEventPage();

// FUNCTION: 0x00088490 ?UpdateResults@CMaskScreenView@@
// The results prompt of the mask screen: the status mask says which button was pressed. Bit
// 0x20000 (accept) or 0x800000 (back) acts on the player's own pending result.
void CMaskScreenView::UpdateResults(COnlinePlayerInput *player)
{
    unsigned __int64 mask = m_mask;
    bool a = false, b = false, c = false;
    if ((mask & 0x20000) == 0x20000) a = true;
    if ((mask & 0x800000) == 0x800000) b = true;
    if ((mask & 0x200000) == 0x200000) c = true;
    if (m_canGoBack && RawAt<unsigned short>(player, 0x58)) {
        if (a) {
            g_feFade.m_result = 0x46;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
        } else if (b) {
            if (NetAllPlayersFinished()) {
                LeavePostEventPage();
            } else {
                g_feFade.m_result = 0x43;
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 3;
                PlayFeStartSound();
            }
        } else {
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            PlayFeBackSound();
        }
    }
    if (RawAt<char>(RawAt<void *>(g_session, 0x1B8), 0x5D))
        LeavePostEventPage();
    if (m_canAccept && RawAt<unsigned short>(player, 0x40)) {
        if (c) {
            if (NetAllPlayersFinished()) {
                LeavePostEventPage();
                return;
            }
            g_feFade.m_result = 0x43;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
        } else {
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            g_feFade.m_pad = g_game.input.m_b38;
            PlayFeStartSound();
        }
    }
}

// FUNCTION: 0x00088720
// Leaves the screen: the session mode (slot 37 = 5) or the game owner flags the players, then the
// fade-out phase starts and the confirm jingle plays once.
void LeavePostEventPage()
{
    CModeIface *mode = *(CModeIface **)((char *)g_session + 0x1B8);
    if (mode->GetOnlineGameModeType() == 5 || g_netSession.IsGameOwner())
        MarkPlayersPending2();
    g_feFade.m_result = 0x41;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_feFadeDuration;
    g_feFade.m_phase = 3;
    PlayFeStartSound();
}

// FUNCTION: 0x000887c0
// Leaves the screen by itself 115 seconds after all players have finished.
void CMaskScreenView::UpdateAutoLeave()
{
    if (!NetAllPlayersFinished())
        return;
    m_finishedTime += g_timeStep;
    if (m_finishedTime > 115.0f) {                // must be a plain number
        if ((m_mask & 0x200000ui64) == 0x200000ui64) {
            LeavePostEventPage();
            return;
        }
        if (m_canAccept) {
            g_feFade.m_pad = g_game.input.m_b38;
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
        }
    }
}

// One row of g_onlineBoard (SOnlineBoardRow keeps the rest as padding).
struct SBoardRowReset
{
    char  m_used, m_b1, m_b2, m_b3;     // +0x00
    int   m_04;
    float m_08, m_0C;
    int   m_10, m_14;
    int   m_18, m_1C, m_20, m_24;
    char  m_28, m_29, m_2A, m_2B;
    int   m_score, m_30, m_name;
};
typedef char CheckSize_SBoardRowReset[sizeof(SBoardRowReset) == sizeof(SOnlineBoardRow) ? 1 : -1];
extern UTF16 g_fe_467A28[9][5][35];                             // 0x00467A28

// Layout constants of the online score table.
extern float g_boardCellSizes[9];  // 0x003EAFF4
extern const float krBoardAnchorX; extern const float krTableHeight; extern const float krBoardTop; extern const float krPanelSpan;  // 0x0056C570, 0x0056C59C, 0x0056C5BC, 0x0056C5C4

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
float g_boardCellSizes[9] = { 15.0f, 170.0f, 100.0f, 110.0f, 115.0f, 5.0f, 5.0f, 5.0f, 5.0f }; // 0x003EAFF4 must be plain numbers
// ==== end of data ====
