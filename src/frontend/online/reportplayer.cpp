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
#include "net/netsession_min.h"
#include "core/conv.h"
#include "frontend/helpbar.h"

#include "frontend/textpanel.h"
#include "frontend/online/boardinput.h"                 // g_feFade.m_strings.m_next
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
static int s_reasonIds[8][2] = { { 0x42e, 0x435 }, { 0x42f, 0x436 }, { 0x430, 0x437 }, { 0x431, 0x438 },
                                 { 0x432, 0x439 }, { 0x433, 0x43a }, { 0x434, 0x43b }, { 0xbfd, 0xbfe } };

static __forceinline void SetListPosCount(CFeListPos *list, int pos, int count)
{
    unsigned short *p = (unsigned short *)list;
    p[0] = (unsigned short)pos;
    p[1] = (unsigned short)count;
}
static __forceinline void ShowHelp(const unsigned short *text)
{
    CFeHelpText *h = &g_singleHelp;
    h->text = text;
    SetListPosCount(&h->list, 0, 1);
    g_widgetMgr.m_helpBar.SetHelp(h, krPopupTop, &h->list, 0);
}
static __forceinline void SetMenuItem(CMenuItem &item, const unsigned short *text, bool disabled, bool highlight)
{
    item.text = text;
    item.disabled = disabled;
    item.isNew = highlight;
}

// FUNCTION: 0x000977d0 ?Activate@CB3OnlineFeedbackPage@@
// Makes this the current screen for `persona` (a UTF-8 name): the title "<caption> - <persona>", the
// list of report reasons (mode 1, after a message was read: only "offensive message"; mode 0: the 7 others; else all 8) with
// the help text of the first, and the warning against misuse on its panel. ONLY-MATCHING: the setters and the odd `X ? X : 0`.
bool CB3OnlineFeedbackPage::Activate(const unsigned short *persona, int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = CFeFade::PHASE_FADE_IN;
    m_mode = mode;
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x105, 3);
    g_widgetMgr.m_promptBar.Refresh();
    unsigned short *title = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x20;
    m_title = title;
    m_persona = (const char *)persona;
    Utf8ToUnicode((const char *)persona, title, 0x20);
    unsigned short *line = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x40;
    const unsigned short *caption = g_textBank->strings[TEXT_FEEDBACK];
    OnlineFormatPair(&caption, line, L"%1 - %2", &m_title);
    g_widgetMgr.m_heading.SetText(0xE, line);
    if (m_mode == 1) {
        SetListPosCount(&m_list, 0, 1);
        SetMenuItem(m_items[0], g_textBank->strings[TEXT_OFFENSIVE_MESSAGE], false, false);
        ShowHelp(g_textBank->strings[TEXT_OFFENSIVE_MESSAGE_LONG] ? g_textBank->strings[TEXT_OFFENSIVE_MESSAGE_LONG] : 0);      // both calls must have this form
    } else {
        if (m_mode == 0)        // each arm must have its own call
            SetListPosCount(&m_list, 0, 7);
        else
            SetListPosCount(&m_list, 0, 8);
        ShowHelp(g_textBank->strings[s_reasonIds[0][1]] ? g_textBank->strings[s_reasonIds[0][1]] : 0);
        for (int i = 0; i < 8; i++)
            SetMenuItem(m_items[i], g_textBank->strings[s_reasonIds[i][0]], false, false);
    }
    g_widgetMgr.m_vSelect.Setup(krMenuIndent, 240.0f, krMenuGapX, krMenuGapY, &m_list, m_items, false, krMenuSpan, false);
    g_widgetMgr.m_text.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &kPanelPivot, &kPanelSize,
                                      (int)g_textBank->strings[TEXT_FEEDBACK_WARNING], krMessageTextHeight, true, krMessageSizeX, 3, 0);
    m_state = 0;
    return true;
}

// FUNCTION: 0x00097af0 ?Update@CB3OnlineFeedbackPage@@
void CB3OnlineFeedbackPage::Update()
{
    CONV_ALIGN_NEED();
    if (g_feFade.m_phase != CFeFade::PHASE_SHOWN)
        return;

    switch (m_state) {
    case 0:
        PollList();
        break;
    case 1:
        PollPrompt();
        break;
    case 2:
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
        if (p && p->menu.rep[2].pressed) {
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
        if (m_mode == 1 || m_list.pos >= 2) {
            FeSetPrompt(7, g_textBank->strings[TEXT_COMMUNITY_REPORT_WARNING], 5, false);
            m_state = 1;
        } else {
            g_netSession.m_lobby.ReportPlayer(m_persona, m_list.pos);
            FeSetPrompt(2, g_textBank->strings[TEXT_FEEDBACK_SENT], 0xf, false);
            m_state = 2;
        }
        return;
    }
    if (g_game.input.MenuBack(0)) {
        // Each arm must do all of its own stores.
        if (m_mode == 1) {
            g_feFade.m_result = 0x25;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = CFeFade::PHASE_FORWARD;
            PlayFeStartSound();
        } else {
            OnlineScreenBack(3);
        }
    }
}

// FUNCTION: 0x00097e30 ?PollDone@CB3OnlineFeedbackPage@@
// "Feedback has been sent" is on screen: accept leaves. Each arm must do all of its own stores.
void CB3OnlineFeedbackPage::PollDone()
{
    if (g_game.input.MenuAccept(0)) {
        if (m_mode == 1) {
            g_feFade.m_result = 0x25;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = CFeFade::PHASE_FORWARD;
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
// The question before a complaint: 4 (yes) sends it (for mode 1 with the type "language"), 5 (no) goes back to the list.
void CB3OnlineFeedbackPage::PollPrompt()
{
    CONV_ALIGN_NEED();
    int result = g_widgetMgr.m_messageBox.Poll(0, true);
    if (result == 4) {
        g_widgetMgr.m_messageBox.DoRelease();
        if (m_mode == 1) {
            TagFieldStartString(g_lobbyRecord, LOBBY_RECORD_SIZE, "PERS", m_persona);
            TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "TYPE", "language");
            LobbyApiRequest(g_netSession.m_lobby.m_lobby, LOBBYCMD_REPORT, g_lobbyRecord, 0, 0);
        } else {
            g_netSession.m_lobby.ReportPlayer(m_persona, m_list.pos);
        }
        FeSetPrompt(2, g_textBank->strings[TEXT_FEEDBACK_SENT], 0xf, false);
        m_state = 2;
    } else if (result == 5) {
        g_widgetMgr.m_messageBox.DoRelease();
        m_state = 0;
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
