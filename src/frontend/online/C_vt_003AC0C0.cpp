// Online terms-of-service screen C_vt_003AC0C0 (config/tu_split.csv tu 260, 0xA52F0-0xA6140,
// .CRT$XCU segment 247: headers H1 H2 H3 H5 H4 H6).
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
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include <math.h>
#include "frontend/online/screens_C_vt_003AC0C0.h"
#include "net/fesprites.h"
#include "core/conv.h"
#include "core/startvalue.h"
#include "core/vec2init.h"
#include "net/netvoice.h"
#include "frontend/textpanel.h"

// The file's own constants, in the game's order (row 260 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krMessageTextHeight = 32.0f;

const float krTermsButtonFullWidth = krListWidth;                       // 0x0056ED5C 384
const CVec2 kMessagePosition(krMenuTotalWidth * 0.5f, 168.0f);          // 0x00405630 320
extern const float krBoxPixelWidth = 512.0f - krTilePixels;             // 0x0056ECCC 496
const CVec2 kTermsAnchor(48.0f, 96.0f);                                 // 0x00405650
const CVec2 kTermsSize(544.0f, 224.0f);                                 // 0x00405658
extern const CVec2 kScrollStart(kTermsAnchor.x + kTermsSize.x + 8.0f, kTermsAnchor.y); // 0x0056ECD8 600 96
extern const float krPageScrollHeightInPixels = kTermsSize.y;           // 0x0056ED58 224
const CVec2 kMessagePivot(0.5f, 0.5f);                                  // 0x00405638
const CVec2 kPanelAnchor(64.0f, 112.0f);                                // 0x00405640
const CVec2 kPanelSize(513.0f, 113.0f);                                 // 0x00405648
const CVec2 kScrollBarPivot(0.5f, 0.0f);                                // 0x00405660

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants260(float r) { return r * krPopupWidth; }

extern const char g_lobbyRequestData[];         // 0x003830E0 (screens_C_vt_003ABE74.h)
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C (screens_C_vt_003ABE4C.cpp)
char *SkipBlockHeader(char *text);              // 0x00104800 (vehicle/vehiclesim.h)


// FUNCTION: 0x000a52f0 ?OnlineTermsShow@@YG_NPAVC_vt_003AC0C0@@PBD1_N@Z
// (esc374 89 -> MATCH: the driver's SetHelp stand-in now stores width to a float sink first so it
// arrives in XMM0 as in the game (89 -> 80); the text heap is read into a local and stored to m_04
// after the screen globals (80 -> 14); the tail stores follow the game's order flag, name, state,
// tag (14 -> 0). Earlier: esc188 driver alignment helper, esc153 Login stand-in this=ECX.)
// Opens the terms-of-service screen for a persona: resets the front-end transition state, sets up
// the entry widgets (title, help text, text box and panel) and logs in to the lobby.
bool __stdcall OnlineTermsShow(C_vt_003AC0C0 *screen, const char *name, const char *tag, bool flag)
{
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = screen;
    unsigned short *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x12;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    ((COnlineScreen3AC0C0 *)screen)->m_04 = text;
    g_widgetMgr.m_w0A98.SetText(0xe, g_textBank->strings[0x62]);
    g_widgetMgr.m_w0000.Open(0);
    const unsigned short *help = g_textBank->strings[0xA2];
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.text = help;
    g_fe_46889C.list.count = 1;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, krPopupTop, &g_fe_46889C.list, 1);
    g_widgetMgr.m_w0D80.Func_D4700(0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w4A30.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_fe_4A3000, &kPanelSize,
                                      (int)g_textBank->strings[0xA3], krMessageTextHeight, true, krBoxPixelWidth, 0x67, 0);
    COnlineScreen3AC0C0 *s = (COnlineScreen3AC0C0 *)screen;
    s->m_flag = flag;
    s->m_name = name;
    s->m_state = 0;
    s->m_tag = tag;
    g_netSession.m_lobby.Login(name, tag, 0);
    s->m_text = 0;
    s->m_download = 0;
    return true;
}

// FUNCTION: 0x000a5500 ?Slot0@COnlineScreen3AC0C0@@
// Per-frame update of the terms-of-service screen: runs the state machine in m_state (lobby
// connect, download, text, accept prompt) while the screen is showing (phase 5).
void COnlineScreen3AC0C0::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    switch (m_state) {
    case 0: {
        CLobbyClient *lobby = &g_netSession.m_lobby;
        switch (lobby->GetRequestStatus()) {
        case 0:
            return;
        case 1: {
            int error = lobby->m_resultCount;
            lobby->m_failed = false;
            lobby->m_busy = false;
            lobby->m_aborted = true;
            if (error != 0) {
                m_state = 7;
                g_widgetMgr.m_w4A30.Release();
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
        PollAccept();
        break;
    case 12:
        PollTermsPrompt();
        break;
    case 13:
        PollDone();
        break;
    case 8: {
        CLobbyClient *lobby = &g_netSession.m_lobby;
        switch (lobby->GetRequestStatus()) {
        case 0:
            return;
        case 1: {
            int error = lobby->m_resultCount;
            lobby->m_failed = false;
            lobby->m_busy = false;
            lobby->m_aborted = true;
            if (error != 0) {
                m_state = 7;
                g_widgetMgr.m_w4A30.Release();
                FeSetPrompt(2, g_textBank->strings[g_netSession.ErrorTextId(error)], 0xf, false);
            }
            break;
        }
        case 2:
            g_feFade.m_result = 0x13;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
            break;
        }
        break;
    }
    case 7:
        if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
            g_feFade.m_result = 0x17;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
        }
        break;
    }
}

// FUNCTION: 0x000a57a0 ?FreeBuffers@COnlineScreen3AC0C0@@
// Releases the download's buffers and the terms text.
void COnlineScreen3AC0C0::FreeBuffers()
{
    if (g_fe_57C1C4) {
        g_onlineFree(g_fe_57C1C4);
        g_fe_57C1C4 = 0;
    }
    if (g_fe_57C1B8) {
        ProtoHttpDestroy(g_fe_57C1B8);
        g_fe_57C1B8 = 0;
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
    g_fe_57C1B8 = ProtoHttpCreate(0x2000);
    lobby->m_webReceived = 0;
    lobby->m_webSize = 0;
    lobby->m_webPollsLeft = 0x708;
    ProtoHttpGet(g_fe_57C1B8, source, 3);
    g_fe_57C1C4 = 0;
}

// FUNCTION: 0x000a5890 ?PollDownload@COnlineScreen3AC0C0@@
// esc125: SkipBlockHeader reads the buffer back from m_download (just stored): the forwarded value is
// its own web, hence the game's `mov edx,[g]; mov eax,edx; mov [edi+18h],edx` copy (22 -> MATCH).
// The terms text download: nothing yet, failed (a prompt) or done (convert it and show it).
void COnlineScreen3AC0C0::PollDownload()
{
    int length = g_netSession.m_lobby.ReceiveWebText();
    if (length == 0)
        return;
    if (length < 0) {
        m_state = 7;
        g_widgetMgr.m_w4A30.Release();
        FeSetPrompt(2, g_textBank->strings[g_netSession.ErrorTextId(LobbyTranslateError('down'))], 0xf, false);
    } else {
        m_download = g_fe_57C1C4;
        char *text = SkipBlockHeader((char *)m_download);
        m_state = 0xa;
        m_text = g_onlineAlloc(length * 2 + 2, 0);
        Utf8ToUnicode(text, (unsigned short *)m_text, length + 1);
        ShowTermsText();
    }
    if (g_fe_57C1C4) {
        g_onlineFree(g_fe_57C1C4);
        g_fe_57C1C4 = 0;
    }
    if (g_fe_57C1B8) {
        ProtoHttpDestroy(g_fe_57C1B8);
        g_fe_57C1B8 = 0;
    }
}

// FUNCTION: 0x000a59a0 ?ShowTermsText@COnlineScreen3AC0C0@@ (esc49: Init 0xE2880 declared (pivot, list, ...) so list is set up first, like the game; the Init stand-in dereferences list, which keeps it in EAX. esc45: rows computed before the list stores through one `list` pointer, no direct PollDownload call from the aligned HarnessEntry)
// The text arrived: close the entry widget, lay the text out in the text box and add the scroll bar.
void COnlineScreen3AC0C0::ShowTermsText()
{
    g_widgetMgr.m_w4A30.ReleaseInline();
    g_widgetMgr.m_w4A70.Setup((const CVec2f *)&kTermsAnchor, (const CVec2f *)&kTermsSize,(const unsigned short *)m_text, 0x65);
    short rows = (short)ceil(g_widgetMgr.m_w4A70.m_text->size.y * (1.0f / 27.0f));
    CFeListPos *list = &m_list;
    list->pos = 0;
    list->count = rows;
    CFeWidget *prompt = &g_widgetMgr.m_w0D80;
    if (g_widgetMgr.m_w0D80.m_active)
        prompt->Release();
    g_widgetMgr.m_w0D80.Func_D4700(9, 3);
    g_widgetMgr.m_w6078.Init(&kScrollStart, &kScrollBarPivot, list, krPageScrollHeightInPixels);
    g_widgetMgr.m_w4A70.PlaceCursor();
    g_widgetMgr.m_w0D08.Release();
}

// FUNCTION: 0x000a5aa0 ?PollTermsText@COnlineScreen3AC0C0@@
// State 10, the terms text on screen: accept closes the text and asks for the lobby's TOS
// acknowledgement, back returns to the previous screen, up/down scroll the text.
void COnlineScreen3AC0C0::PollTermsText()
{
    if (g_game.input.MenuAccept(0)) {
        m_state = 0;
        g_widgetMgr.m_w4A70.Release();
        g_widgetMgr.m_w6078.Release();
        g_widgetMgr.m_w4A30.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_fe_4A3000, &kPanelSize,
                                          (int)g_textBank->strings[0xA3], krMessageTextHeight, true, krBoxPixelWidth, 0x67, 0);
        int id = LobbySessionGetState(g_netSession.m_lobby.m_session);
        g_lobbyRecord[0] = 0;
        TagFieldSetNumber(g_lobbyRecord, 0x400, "TOS", 1);
        LobbySessionSend(g_netSession.m_lobby.m_session, id, g_lobbyRecord, LobbyLoginCallback,
                         &g_netSession.m_lobby);
        g_netSession.m_lobby.m_busy = true;
        g_netSession.m_lobby.m_aborted = false;
        if (g_widgetMgr.m_w0D80.m_active)
            ((CFeWidget *)&g_widgetMgr.m_w0D80)->Release();
        g_widgetMgr.m_w0D80.Func_D4700(0, 0);
    } else if (g_game.input.MenuBack(0)) {
        g_feFade.m_result = 0x17;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    } else if (g_game.input.MenuUp(0) && g_widgetMgr.m_w4A70.ScrollUp()) {
        int row = m_list.pos;
        int rowCount = ((C_vt_003AB4D8 *)&g_widgetMgr.m_w4A70)->NumRows();
        m_list.pos = row - 1;
        m_list.count = rowCount;
    } else if (g_game.input.MenuDown(0) && g_widgetMgr.m_w4A70.ScrollDown()) {
        int row = m_list.pos;
        int rowCount = ((C_vt_003AB4D8 *)&g_widgetMgr.m_w4A70)->NumRows();
        m_list.pos = row + 1;
        m_list.count = rowCount;
    }
}

// FUNCTION: 0x000a5d80 ?ShowLoadFailedPrompt@COnlineScreen3AC0C0@@
// The terms text could not be loaded: close the entry widget's blocks and say so.
void COnlineScreen3AC0C0::ShowLoadFailedPrompt()
{
    m_state = 0xb;
    g_widgetMgr.m_w4A30.ReleaseInline();
    FeSetPrompt(7, g_textBank->strings[0xB2], 5, false);
}

// FUNCTION: 0x000a5e30 ?PollAccept@COnlineScreen3AC0C0@@
// The accept / decline prompt: 4 accepts, 5 declines.
void COnlineScreen3AC0C0::PollAccept()
{
    switch (g_widgetMgr.m_w0E70.Poll(0, true)) {
    case 4:
        m_agreed = 1;
        ShowDeclinePrompt();
        break;
    case 5:
        m_agreed = 0;
        ShowDeclinePrompt();
        break;
    }
}

// FUNCTION: 0x000a5e70 ?ShowDeclinePrompt@COnlineScreen3AC0C0@@
void COnlineScreen3AC0C0::ShowDeclinePrompt()
{
    m_state = 0xc;
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    FE_SET_PROMPT_DIRECT(7, g_textBank->strings[0xB3], 5, false);   // pads for SetPromptTexts (esc97)
}

// FUNCTION: 0x000a5ee0 ?PollTermsPrompt@COnlineScreen3AC0C0@@
// (esc151: MATCH once BuildText (frontend/textpanel.h) calls SetupTextBox through the member m_30 instead of a
// sprite local: the sprite web then takes ESI and text/texture EDI/EBX as in the game)
// The accept / decline answer: report it to the lobby, then replace the entry widget by the text box
// and its panel again.
void COnlineScreen3AC0C0::PollTermsPrompt()
{
    CONV_STACK_THIS();      // esc692: this on the stack, ret 4 (EAX and caller-pop in the whole-program link)
    switch (g_widgetMgr.m_w0E70.Poll(0, true)) {
    case 4:
        m_accepted = 1;
        break;
    case 5:
        m_accepted = 0;
        break;
    default:
        return;
    }
    g_netSession.m_lobby.SendSpam(m_agreed, m_accepted);
    m_state = 0;
    g_widgetMgr.m_w0E70.Func_CCC90();
    g_widgetMgr.m_w4A30.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_fe_4A3000, &kPanelSize,
                                      (int)g_textBank->strings[0xB4], krMessageTextHeight, true, krBoxPixelWidth, 0x67, 0);
}

// FUNCTION: 0x000a6030 ?HandleLobbyStatus@COnlineScreen3AC0C0@@
// The lobby connection finished: connect the buddy client, start the download, or give up.
void COnlineScreen3AC0C0::HandleLobbyStatus()
{
    switch (*(int *)((char *)&g_netSession.m_lobby + 0xc)) {
    case 0: {
        m_state = 8;
        char host[0x100];
        int port;
        g_netSession.m_lobby.GetBuddyServer(host, sizeof(host), &port);
        if (!g_buddyClient.m_connected)
            g_buddyClient.Connect(g_netSession.m_lobby.m_gameList, g_lobbyRequestData, (int)host, port);
        break;
    }
    case 1:
        m_state = 9;
        StartTosDownload();
        break;
    case 2:
        ShowLoadFailedPrompt();
        break;
    }
}

// FUNCTION: 0x000a60c0 ?PollDone@COnlineScreen3AC0C0@@
void COnlineScreen3AC0C0::PollDone()
{
    // Two identical cases (the game compares 4 and 5 with sub/dec, not a range check).
    switch (g_widgetMgr.m_w0E70.Poll(0, true)) {
    case 4:
        g_feFade.m_result = 0x13;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
        break;
    case 5:
        g_feFade.m_result = 0x13;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
        break;
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
CVec2 g_fe_4A3000;                                       // 0x004A3000
// ==== end of data ====
