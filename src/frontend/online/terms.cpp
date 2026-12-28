// The online sign-in screen with the terms of service (CB3OnlineLoginToLobbyPage): logs in to the lobby and, when the server asks for
// it, downloads the terms, shows them and reports the answers.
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
#include <math.h>
#include "frontend/online/terms.h"
#include "frontend/barsprites.h"
#include "core/conv.h"
#include "core/startvalue.h"
#include "core/vec2init.h"
#include "net/netvoice.h"
#include "frontend/textpanel.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
const float krMessageTextHeight = 32.0f;

const float krTermsButtonFullWidth = krListWidth;                       // 0x0056ED5C 384
const CVec2 kMessagePosition(krMenuTotalWidth * 0.5f, 168.0f);          // 0x00405630 320
const CVec2 kMessagePivot(0.5f, 0.5f);                                  // 0x00405638
const CVec2 kPanelAnchor(64.0f, 112.0f);                                // 0x00405640
const CVec2 kPanelSize(513.0f, 113.0f);                                 // 0x00405648
extern const float krBoxPixelWidth = 512.0f - krTilePixels;             // 0x0056ECCC 496
const CVec2 kTermsAnchor(48.0f, 96.0f);                                 // 0x00405650
const CVec2 kTermsSize(544.0f, 224.0f);                                 // 0x00405658
extern const CVec2 kScrollStart(kTermsAnchor.x + kTermsSize.x + 8.0f, kTermsAnchor.y); // 0x0056ECD8 600 96
extern const float krPageScrollHeightInPixels = kTermsSize.y;           // 0x0056ED58 224
const CVec2 kScrollBarPivot(0.5f, 0.0f);                                // 0x00405660

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants260(float r) { return r * krPopupWidth; }

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
char *SkipBlockHeader(char *text);              // 0x00104800 (vehicle/vehiclesim.h)


// FUNCTION: 0x000a52f0 ?OnlineTermsShow@@YG_NPAVCB3OnlineLoginToLobbyPageStorage@@PBD1_N@Z
// Becomes the current screen, sets up its widgets (title, help text, text box and panel) and logs in to the lobby
// as `name`.
bool __stdcall OnlineTermsShow(CB3OnlineLoginToLobbyPageStorage *screen, const char *name, const char *tag, bool flag)
{
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = screen;
    unsigned short *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x12;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = CFeFade::PHASE_FADE_IN;
    ((CB3OnlineLoginToLobbyPage *)screen)->m_unusedText = text;
    g_widgetMgr.m_heading.SetText(0xe, g_textBank->strings[TEXT_SIGNING_IN_TITLE]);
    g_widgetMgr.m_background.Open(0);
    const unsigned short *help = g_textBank->strings[TEXT_SIGNING_IN_TO_EA_DOTS];
    g_singleHelp.list.pos = 0;
    g_singleHelp.text = help;
    g_singleHelp.list.count = 1;
    g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, krPopupTop, &g_singleHelp.list, 1);
    g_widgetMgr.m_prompts.Prepare(0, 3);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_text.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_termsPanelPivot, &kPanelSize,
                                      (int)g_textBank->strings[TEXT_SIGNING_IN_TO_EA], krMessageTextHeight, true, krBoxPixelWidth, 0x67, 0);
    CB3OnlineLoginToLobbyPage *s = (CB3OnlineLoginToLobbyPage *)screen;
    s->m_flag = flag;
    s->m_name = name;
    s->m_state = 0;
    s->m_tag = tag;
    g_netSession.m_lobby.LogInToServer(name, tag, 0);
    s->m_text = 0;
    s->m_download = 0;
    return true;
}

// FUNCTION: 0x000a5500 ?Update@CB3OnlineLoginToLobbyPage@@
// Per-frame update while the screen is showing (phase 5), by m_state (listed in terms.h): waits for the lobby, the download
// or an answer. Leaves with result 0x13 when the player is logged in, 0x17 when not.
void CB3OnlineLoginToLobbyPage::Update()
{
    if (g_feFade.m_phase != CFeFade::PHASE_SHOWN)
        return;
    switch (m_state) {
    case 0: {
        CLobbyClient *lobby = &g_netSession.m_lobby;
        switch (lobby->GetLobbyStatus()) {
        case 0:
            return;
        case 1: {
            int error = lobby->m_lastError;
            lobby->m_failed = false;
            lobby->m_busy = false;
            lobby->m_requestDone = true;
            if (error != 0) {
                m_state = 7;
                g_widgetMgr.m_text.Release();
                FeSetPrompt(2, g_textBank->strings[g_netSession.ErrorTextId(error)], 0, false);
            }
            break;
        }
        case 2:
            g_netComms.VoiceInit();
            HandleLobbyStatus();
            return;
        }
        break;
    }
    case 9:
        PollDownload();
        break;
    case 10:
        PollTermsText();
        break;
    case 11:
        PollNewsQuestion();
        break;
    case 12:
        PollShareInfoQuestion();
        break;
    case 13:
        PollDone();
        break;
    case 8: {
        CLobbyClient *lobby = &g_netSession.m_lobby;
        switch (lobby->GetLobbyStatus()) {
        case 0:
            return;
        case 1: {
            int error = lobby->m_lastError;
            lobby->m_failed = false;
            lobby->m_busy = false;
            lobby->m_requestDone = true;
            if (error != 0) {
                m_state = 7;
                g_widgetMgr.m_text.Release();
                FeSetPrompt(2, g_textBank->strings[g_netSession.ErrorTextId(error)], 0xf, false);
            }
            break;
        }
        case 2:
            g_feFade.m_result = 0x13;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = CFeFade::PHASE_FORWARD;
            PlayFeStartSound();
            break;
        }
        break;
    }
    case 7:
        if (g_widgetMgr.m_messageBox.Poll(0, true) == 0) {
            g_feFade.m_result = 0x17;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = CFeFade::PHASE_FORWARD;
            PlayFeStartSound();
        }
        break;
    }
}

// FUNCTION: 0x000a57a0 ?FreeBuffers@CB3OnlineLoginToLobbyPage@@
// Releases the download's buffers and the terms text.
void CB3OnlineLoginToLobbyPage::FreeBuffers()
{
    if (g_termsBuffer) {
        g_onlineFree(g_termsBuffer);
        g_termsBuffer = 0;
    }
    if (g_termsRequest) {
        ProtoHttpDestroy(g_termsRequest);
        g_termsRequest = 0;
    }
    if (m_text) {
        g_onlineFree(m_text);
        m_text = 0;
    }
}

// FUNCTION: 0x000a5800
// Starts downloading the terms text: from the URL in the lobby configuration, or the default.
void StartTosDownload()
{
    char url[0x100] = "";
    const char *source = "https://msgconn.beta.ea.com/easo/cso05/pub/fifa05/tos-.txt";
    CLobbyClient *lobby = &g_netSession.m_lobby;
    lobby->GetTosUrl(url, sizeof(url));
    if (url[0])
        source = url;
    g_termsRequest = ProtoHttpCreate(0x2000);
    lobby->m_webReceived = 0;
    lobby->m_webSize = 0;
    lobby->m_webPollsLeft = 0x708;
    ProtoHttpRequest(g_termsRequest, source, 3);
    g_termsBuffer = 0;
}

// FUNCTION: 0x000a5890 ?PollDownload@CB3OnlineLoginToLobbyPage@@
// The terms text download: nothing yet, failed (a prompt) or done (convert it and show it).
// SkipBlockHeader must take the buffer from m_download.
void CB3OnlineLoginToLobbyPage::PollDownload()
{
    int length = g_netSession.m_lobby.ReceiveWebText();
    if (length == 0)
        return;
    if (length < 0) {
        m_state = 7;
        g_widgetMgr.m_text.Release();
        FeSetPrompt(2, g_textBank->strings[g_netSession.ErrorTextId(LobbyTranslateError('down'))], 0xf, false);
    } else {
        m_download = g_termsBuffer;
        char *text = SkipBlockHeader((char *)m_download);
        m_state = 0xa;
        m_text = g_onlineAlloc(length * 2 + 2, 0);
        Utf8ToUnicode(text, (unsigned short *)m_text, length + 1);
        ShowTermsText();
    }
    if (g_termsBuffer) {
        g_onlineFree(g_termsBuffer);
        g_termsBuffer = 0;
    }
    if (g_termsRequest) {
        ProtoHttpDestroy(g_termsRequest);
        g_termsRequest = 0;
    }
}

// FUNCTION: 0x000a59a0 ?ShowTermsText@CB3OnlineLoginToLobbyPage@@
// The text arrived: close the message, lay the text out in the text box and add the scroll bar.
void CB3OnlineLoginToLobbyPage::ShowTermsText()
{
    g_widgetMgr.m_text.ReleaseInline();
    g_widgetMgr.m_pageText.Setup((const CVec2f *)&kTermsAnchor, (const CVec2f *)&kTermsSize,(const unsigned short *)m_text, 0x65);
    short rows = (short)ceil(g_widgetMgr.m_pageText.m_text->size.y * (1.0f / 27.0f));
    CFeListPos *list = &m_list;
    list->pos = 0;
    list->count = rows;
    CFeWidget *prompt = &g_widgetMgr.m_prompts;
    if (g_widgetMgr.m_prompts.m_active)
        prompt->Release();
    g_widgetMgr.m_prompts.Prepare(9, 3);
    g_widgetMgr.m_scrollBar.Init(&kScrollStart, &kScrollBarPivot, list, krPageScrollHeightInPixels);
    g_widgetMgr.m_pageText.PlaceCursor();
    g_widgetMgr.m_helpBar.Release();
}

// FUNCTION: 0x000a5aa0 ?PollTermsText@CB3OnlineLoginToLobbyPage@@
// State 10, the terms text on screen: accept closes the text, tells the lobby that the terms are accepted (TOS = 1) and waits
// for it again; back leaves without logging in, up/down scroll the text.
void CB3OnlineLoginToLobbyPage::PollTermsText()
{
    if (g_game.input.MenuAccept(0)) {
        m_state = 0;
        g_widgetMgr.m_pageText.Release();
        g_widgetMgr.m_scrollBar.Release();
        g_widgetMgr.m_text.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_termsPanelPivot, &kPanelSize,
                                          (int)g_textBank->strings[TEXT_SIGNING_IN_TO_EA], krMessageTextHeight, true, krBoxPixelWidth, 0x67, 0);
        int id = LobbySessionGetState(g_netSession.m_lobby.m_session);
        g_lobbyRecord[0] = 0;
        TagFieldSetNumber(g_lobbyRecord, 0x400, "TOS", 1);
        LobbySessionSend(g_netSession.m_lobby.m_session, id, g_lobbyRecord, LobbyLoginCallback,
                         &g_netSession.m_lobby);
        g_netSession.m_lobby.m_busy = true;
        g_netSession.m_lobby.m_requestDone = false;
        if (g_widgetMgr.m_prompts.m_active)
            ((CFeWidget *)&g_widgetMgr.m_prompts)->Release();
        g_widgetMgr.m_prompts.Prepare(0, 0);
    } else if (g_game.input.MenuBack(0)) {
        g_feFade.m_result = 0x17;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = CFeFade::PHASE_FORWARD;
        PlayFeStartSound();
    } else if (g_game.input.MenuUp(0) && g_widgetMgr.m_pageText.ScrollUp()) {
        int row = m_list.pos;
        int rowCount = ((CB3PassCodeComponent *)&g_widgetMgr.m_pageText)->NumRows();
        m_list.pos = row - 1;
        m_list.count = rowCount;
    } else if (g_game.input.MenuDown(0) && g_widgetMgr.m_pageText.ScrollDown()) {
        int row = m_list.pos;
        int rowCount = ((CB3PassCodeComponent *)&g_widgetMgr.m_pageText)->NumRows();
        m_list.pos = row + 1;
        m_list.count = rowCount;
    }
}

// FUNCTION: 0x000a5d80 ?AskNews@CB3OnlineLoginToLobbyPage@@
// Asks the first of the two yes / no questions, "Contact me about EA products, news and events."
void CB3OnlineLoginToLobbyPage::AskNews()
{
    m_state = 0xb;
    g_widgetMgr.m_text.ReleaseInline();
    FeSetPrompt(7, g_textBank->strings[TEXT_CONTACT_ME], 5, false);
}

// FUNCTION: 0x000a5e30 ?PollNewsQuestion@CB3OnlineLoginToLobbyPage@@
// The answer to the first question (4 = yes, 5 = no).
void CB3OnlineLoginToLobbyPage::PollNewsQuestion()
{
    switch (g_widgetMgr.m_messageBox.Poll(0, true)) {
    case 4:
        m_wantsNews = 1;
        AskShareInfo();
        break;
    case 5:
        m_wantsNews = 0;
        AskShareInfo();
        break;
    }
}

// FUNCTION: 0x000a5e70 ?AskShareInfo@CB3OnlineLoginToLobbyPage@@
// Asks the second question, "Share my info with select EA partners."
void CB3OnlineLoginToLobbyPage::AskShareInfo()
{
    m_state = 0xc;
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    FE_SET_PROMPT_DIRECT(7, g_textBank->strings[TEXT_SHARE_MY_INFO], 5, false);   // must be this macro, not FeSetPrompt
}

// FUNCTION: 0x000a5ee0 ?PollShareInfoQuestion@CB3OnlineLoginToLobbyPage@@
// The second answer: sends both to the lobby (SendSpam) and waits again (state 0).
void CB3OnlineLoginToLobbyPage::PollShareInfoQuestion()
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    switch (g_widgetMgr.m_messageBox.Poll(0, true)) {
    case 4:
        m_sharesInfo = 1;
        break;
    case 5:
        m_sharesInfo = 0;
        break;
    default:
        return;
    }
    g_netSession.m_lobby.SendSpam(m_wantsNews, m_sharesInfo);
    m_state = 0;
    g_widgetMgr.m_messageBox.DoRelease();
    g_widgetMgr.m_text.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_termsPanelPivot, &kPanelSize,
                                      (int)g_textBank->strings[TEXT_TRANSFERRING_ACCOUNT], krMessageTextHeight, true, krBoxPixelWidth, 0x67, 0);
}

// FUNCTION: 0x000a6030 ?HandleLobbyStatus@CB3OnlineLoginToLobbyPage@@
// The lobby has answered, by what it still wants: 0 nothing, the player is logged in and the friends' client connects;
// 1 the terms must be accepted, so they are downloaded; 2 the two questions must be answered.
void CB3OnlineLoginToLobbyPage::HandleLobbyStatus()
{
    switch (g_netSession.m_lobby.m_sessionStatus) {
    case 0: {
        m_state = 8;
        char host[0x100];
        int port;
        g_netSession.m_lobby.GetBuddyServer(host, sizeof(host), &port);
        if (!g_buddyClient.m_connected)
            g_buddyClient.Connect(g_netSession.m_lobby.m_sessionKey, "", (int)host, port);
        break;
    }
    case 1:
        m_state = 9;
        StartTosDownload();
        break;
    case 2:
        AskNews();
        break;
    }
}

// FUNCTION: 0x000a60c0 ?PollDone@CB3OnlineLoginToLobbyPage@@
void CB3OnlineLoginToLobbyPage::PollDone()
{
    // Must stay two equal cases.
    switch (g_widgetMgr.m_messageBox.Poll(0, true)) {
    case 4:
        g_feFade.m_result = 0x13;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = CFeFade::PHASE_FORWARD;
        PlayFeStartSound();
        break;
    case 5:
        g_feFade.m_result = 0x13;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = CFeFade::PHASE_FORWARD;
        PlayFeStartSound();
        break;
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
CVec2 g_termsPanelPivot(0.0f, 0.0f);                           // 0x004A3000
// ==== end of data ====
