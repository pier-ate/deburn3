// The online "feedback on this player" screen (CB3OnlineFeedbackPage, g_screenMgr+0x6BE0): a list of reasons, a prompt, and the
// report to the lobby.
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
#include "frontend/online/reportplayer.h"
#include "cg1/wstring.h"
#include "cg1/lobbyclient.h"
#include "net/netsession.h"
#include "core/conv.h"
#include "frontend/helpbar.h"

#include "frontend/textpanel.h"
#include "frontend/online/boardinput.h"                 // g_frontEndShared.m_strings.m_next
#include "cg1/unicode.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
const float krMessageTextHeight = 24.0f;

const CVec2 kMessagePosition(496.0f, 224.0f);                           // 0x004050A0
const CVec2 kMessagePivot(0.5f, 0.5f);                                  // 0x004050A8
const CVec2 kPanelAnchor(496.0f, 224.0f);                               // 0x004050B0
const CVec2 kPanelPivot(0.5f, 0.5f);                                    // 0x004050B8
const CVec2 kPanelSize(225.0f, 257.0f);                                 // 0x004050C0
const float krMessageSizeX = krTitleBarPixels * 2.8f;                   // 0x0056E78C 179.2
const float krMenuSpan = krTitleBarPixels * krTitleBarRows;             // 0x0056E788 256

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants253(float r) { return r * krPopupWidth; }

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// The text id of each report reason ({list text id, help text id} pairs, 0x3EB018).
static int s_reasonIds[CB3OnlineFeedbackPage::REASONS][2] = {
    { TEXT_FEEDBACK_GOOD_ATTITUDE, TEXT_FEEDBACK_GOOD_ATTITUDE_LONG },
    { TEXT_FEEDBACK_GREAT_SESSION, TEXT_FEEDBACK_GREAT_SESSION_LONG },
    { TEXT_FEEDBACK_BAD_NAME, TEXT_FEEDBACK_BAD_NAME_LONG },
    { TEXT_FEEDBACK_CHEATING, TEXT_FEEDBACK_CHEATING_LONG },
    { TEXT_FEEDBACK_SCREAMING, TEXT_FEEDBACK_SCREAMING_LONG },
    { TEXT_FEEDBACK_HARASSMENT, TEXT_FEEDBACK_HARASSMENT_LONG },
    { TEXT_FEEDBACK_CURSING, TEXT_FEEDBACK_CURSING_LONG },
    { TEXT_OFFENSIVE_MESSAGE, TEXT_OFFENSIVE_MESSAGE_LONG } };

static __forceinline void SetListPosCount(CFeListPos *list, int pos, int count)
{
    unsigned short *p = (unsigned short *)list;
    p[0] = (unsigned short)pos;
    p[1] = (unsigned short)count;
}
static __forceinline void ShowHelp(const unsigned short *text)
{
    CFeHelpText *help = &g_singleHelp;
    help->text = text;
    SetListPosCount(&help->list, 0, 1);
    g_widgetMgr.m_helpBar.SetHelp(help, krPopupTop, &help->list, 0);
}
static __forceinline void SetMenuItem(CMenuItem &item, const unsigned short *text, bool disabled, bool isNew)
{
    item.text = text;
    item.disabled = disabled;
    item.isNew = isNew;
}

// FUNCTION: 0x000977d0 ?Activate@CB3OnlineFeedbackPage@@
// Makes this the current screen for `persona` (a UTF-8 name): the title "<caption> - <persona>", the
// list of report reasons (`mode`, an EMode, says which) with
// the help text of the first, and the warning against misuse on its panel. ONLY-MATCHING: the setters and the odd `X ? X : 0`.
bool CB3OnlineFeedbackPage::Activate(const unsigned short *persona, int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    m_mode = mode;
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    unsigned short *title = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x20;
    m_personaText = title;
    m_persona = (const char *)persona;
    Utf8ToUnicode((const char *)persona, title, 0x20);
    unsigned short *line = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x40;
    const unsigned short *caption = g_textBank->strings[TEXT_FEEDBACK];
    OnlineFormatPair(&caption, line, L"%1 - %2", &m_personaText);
    g_widgetMgr.m_heading.SetText(HEADING_MENU, line);
    if (m_mode == MODE_MESSAGE) {
        SetListPosCount(&m_list, 0, 1);
        SetMenuItem(m_items[0], g_textBank->strings[TEXT_OFFENSIVE_MESSAGE], false, false);
        ShowHelp(g_textBank->strings[TEXT_OFFENSIVE_MESSAGE_LONG] ? g_textBank->strings[TEXT_OFFENSIVE_MESSAGE_LONG] : 0);      // both calls must have this form
    } else {
        if (m_mode == MODE_PLAYER)        // each arm must have its own call
            SetListPosCount(&m_list, 0, REASON_OFFENSIVE_MESSAGE);
        else
            SetListPosCount(&m_list, 0, REASONS);
        ShowHelp(g_textBank->strings[s_reasonIds[0][1]] ? g_textBank->strings[s_reasonIds[0][1]] : 0);
        for (int i = 0; i < REASONS; i++)
            SetMenuItem(m_items[i], g_textBank->strings[s_reasonIds[i][0]], false, false);
    }
    g_widgetMgr.m_vSelect.Setup(krMenuIndent, 240.0f, krMenuGapX, krMenuGapY, &m_list, m_items, false, krMenuSpan, false);
    g_widgetMgr.m_text.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &kPanelPivot, &kPanelSize,
                                      (int)g_textBank->strings[TEXT_FEEDBACK_WARNING], krMessageTextHeight, true, krMessageSizeX, 3, 0);
    m_state = STATE_LIST;
    return true;
}

// FUNCTION: 0x00097af0 ?Update@CB3OnlineFeedbackPage@@
void CB3OnlineFeedbackPage::Update()
{
    CONV_ALIGN_NEED();
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;

    switch (m_state) {
    case STATE_LIST:
        PollList();
        break;
    case STATE_ASK:
        PollPrompt();
        break;
    case STATE_SENT:
        PollDone();
        break;
    }
}

// FUNCTION: 0x00097b40 ?PollList@CB3OnlineFeedbackPage@@
// The list of reasons: up / down move and change the help text, accept sends the first two ("good attitude", "great
// session") at once and asks before the others, which are complaints; back leaves.
void CB3OnlineFeedbackPage::PollList()
{
    CONV_STACK_THIS();
    CONV_ALIGN_NEED();      // ONLY-MATCHING: for Update
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    bool up = false;
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[kMenuUp].pressed) {
            up = true;
            break;
        }
    }
    if ((up && m_list.pos != 0 && (m_list.pos--, true)) ||
        (g_game.input.MenuDown(0) && m_list.pos + 1 < m_list.count && (m_list.pos++, true))) {
        g_widgetMgr.m_helpBar.Release();
        const unsigned short *help = g_textBank->strings[s_reasonIds[m_list.pos][1]];
        g_singleHelp.list.pos = 0;
        g_singleHelp.text = help;
        g_singleHelp.list.count = 1;
        g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, 80.0f, &g_singleHelp.list, 0);
        return;
    }
    if (g_game.input.MenuAccept(0)) {
        if (m_mode == MODE_MESSAGE || m_list.pos >= REASON_BAD_NAME) {
            FeSetPrompt(MSGBOX_YES_NO, g_textBank->strings[TEXT_COMMUNITY_REPORT_WARNING], ANSWER_NO, false);
            m_state = STATE_ASK;
        } else {
            g_netSession.m_lobby.ReportPlayer(m_persona, m_list.pos);
            FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FEEDBACK_SENT], ANSWER_NONE, false);
            m_state = STATE_SENT;
        }
        return;
    }
    if (g_game.input.MenuBack(0)) {
        // Each arm must do all of its own stores.
        if (m_mode == MODE_MESSAGE) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_READ_MESSAGE;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
        } else {
            OnlineScreenBack(CFrontEndShared::RESULT_BACK);
        }
    }
}

// FUNCTION: 0x00097e30 ?PollDone@CB3OnlineFeedbackPage@@
// "Feedback has been sent" is on screen: accept leaves. Each arm must do all of its own stores.
void CB3OnlineFeedbackPage::PollDone()
{
    if (g_game.input.MenuAccept(0)) {
        if (m_mode == MODE_MESSAGE) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_READ_MESSAGE;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
        } else {
            OnlineScreenAccept();
        }
    }
}

// Starts a tag record with its first field. PollPrompt must use this helper.
static __forceinline void TagFieldStartString(char *buf, int size, const char *tag, const char *value)
{
    buf[0] = 0;
    TagFieldSetString(buf, size, tag, value);
}

// FUNCTION: 0x00097ee0 ?PollPrompt@CB3OnlineFeedbackPage@@
// The question before a complaint: yes sends it (about a message with the type "language"), no goes back to the list.
void CB3OnlineFeedbackPage::PollPrompt()
{
    CONV_ALIGN_NEED();
    int result = g_widgetMgr.m_messageBox.Poll(0, true);
    if (result == ANSWER_YES) {
        g_widgetMgr.m_messageBox.DoRelease();
        if (m_mode == MODE_MESSAGE) {
            TagFieldStartString(g_lobbyRecord, LOBBY_RECORD_SIZE, "PERS", m_persona);
            TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "TYPE", "language");
            LobbyApiRequest(g_netSession.m_lobby.m_lobby, LOBBYCMD_REPORT, g_lobbyRecord, 0, 0);
        } else {
            g_netSession.m_lobby.ReportPlayer(m_persona, m_list.pos);
        }
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_FEEDBACK_SENT], ANSWER_NONE, false);
        m_state = STATE_SENT;
    } else if (result == ANSWER_NO) {
        g_widgetMgr.m_messageBox.DoRelease();
        m_state = STATE_LIST;
    }
}

// FUNCTION: 0x00097ff0 ?OnlineFormatPair@@
void OnlineFormatPair(const unsigned short *const *a, unsigned short *dst, const unsigned short *fmt,
                      const unsigned short *const *b)
{
    COnlineTextArg argA(*a);
    COnlineTextArg argB(*b);
    WStrFormat(dst, fmt, argA.Get(), argB.Get(), 0, 0);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====
