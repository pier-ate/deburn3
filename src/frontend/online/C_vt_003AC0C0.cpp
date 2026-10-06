// Online terms-of-service screen C_vt_003AC0C0 (config/tu_split.csv tu 260, 0xA52F0-0xA6140,
// .CRT$XCU segment 247: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include <math.h>
#include "frontend/online/screens_C_vt_003AC0C0.h"
#include "net/fesprites.h"
#include "core/conv.h"
#include "net/netvoice.h"

extern const char g_lobbyRequestData[];         // 0x003830E0 (screens_C_vt_003ABE74.h)
extern unsigned short *g_feTextHeap;            // 0x00559278 (screens_C_vt_003ABF04.h)
extern CFeHelpText g_fe_46889C;                 // 0x0046889C (screens_C_vt_003ABE4C.cpp)
char *SkipBlockHeader(char *text);              // 0x00104800 (vehicle/vehiclesim.h)

// Initialised data at 0x405630-0x405660 (the terms text box and its prompt panel).
static CVec2   s_boxPos      = CVec2(0.0f, 168.0f);        // 0x405630 text box position
static CVec2   s_boxPivot    = CVec2(0.5f, 0.5f);          // 0x405638
static CVec2   s_panelAnchor = CVec2(64.0f, 112.0f);       // 0x405640
static CVec2   s_panelSize   = CVec2(513.0f, 113.0f);      // 0x405648
static CVec2f  s_textPos     = { 48.0f, 96.0f };           // 0x405650
static CVec2f  s_textSize    = { 544.0f, 224.0f };         // 0x405658
static CVec2   s_scrollPivot = CVec2(0.5f, 0.0f);          // 0x405660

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

// FUNCTION: 0x000a5d80 ?ShowLoadFailedPrompt@COnlineScreen3AC0C0@@
// The terms text could not be loaded: close the entry widget's blocks and say so.
void COnlineScreen3AC0C0::ShowLoadFailedPrompt()
{
    m_state = 0xb;
    g_fe_55496A = false;
    g_feTexDict.Free(g_fe_554990, g_fe_554968 + 1);
    if (g_fe_554994) {
        g_feTexDict.Free(g_fe_554994, g_fe_554968);
        g_fe_554994 = 0;
    }
    g_fe_554990 = 0;
    FeSetPrompt(7, g_textBank->strings[0xB2], 5, false);
}

// FUNCTION: 0x000a5e70 ?ShowDeclinePrompt@COnlineScreen3AC0C0@@
void COnlineScreen3AC0C0::ShowDeclinePrompt()
{
    m_state = 0xc;
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    FeSetPrompt(7, g_textBank->strings[0xB3], 5, false);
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

// FUNCTION: 0x000a60c0 ?PollDone@COnlineScreen3AC0C0@@
void COnlineScreen3AC0C0::PollDone()
{
    // Two identical cases (the game compares 4 and 5 with sub/dec, not a range check).
    switch (g_widgetMgr.m_w0E70.Poll(0, true)) {
    case 4:
        g_fe_557A68 = 0x13;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
        break;
    case 5:
        g_fe_557A68 = 0x13;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
        break;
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

// FUNCTION: 0x000a6030 ?HandleLobbyStatus@COnlineScreen3AC0C0@@ (NONMATCHING only the order of `mov eax,g_lobbyRequestData` / `mov ecx,account` before CBuddyClient::Connect is swapped (2 lines); tried: baseline, account local, persona local, reversed case order; esc45: Connect stand-in reading persona first gives account=EDX, same order; same symptom as 0xA59A0)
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

// FUNCTION: 0x000a59a0 ?ShowTermsText@COnlineScreen3AC0C0@@ (NONMATCHING esc45: only the Init (0xE2880) call set-up order is left: the game moves list into EAX before pivot into ECX, ours ECX first (same as 0xA6030); fixed: rows computed before the list stores through one `list` pointer (this then EAX->ESI), Setup/Init stand-in conventions, no direct PollDownload call from the aligned HarnessEntry)
// The text arrived: close the entry widget, lay the text out in the text box and add the scroll bar.
void COnlineScreen3AC0C0::ShowTermsText()
{
    g_fe_55496A = false;
    g_feTexDict.Free(g_fe_554990, g_fe_554968 + 1);
    if (g_fe_554994) {
        g_feTexDict.Free(g_fe_554994, g_fe_554968);
        g_fe_554994 = 0;
    }
    g_fe_554990 = 0;
    g_widgetMgr.m_w4A70.Setup(&s_textPos, &s_textSize, (const unsigned short *)m_text, 0x65);
    short rows = (short)ceil(g_widgetMgr.m_w4A70.m_text->size.y * (1.0f / 27.0f));
    CFeListPos *list = &m_list;
    list->pos = 0;
    list->count = rows;
    CFeWidget *prompt = &g_widgetMgr.m_w0D80;
    if (g_widgetMgr.m_w0D80.m_active)
        prompt->Release();
    g_widgetMgr.m_w0D80.Func_D4700(9, 0, 3);
    g_widgetMgr.m_w6078.Init(list, &s_scrollPivot, &g_fe_56ECD8, g_fe_56ED58);
    g_widgetMgr.m_w4A70.PlaceCursor();
    g_widgetMgr.m_w0D08.Release();
}

// FUNCTION: 0x000a5890 ?PollDownload@COnlineScreen3AC0C0@@ (NONMATCHING not diffed to the end: the SkipBlockHeader (EAX) / Utf8ToUnicode (stack +4) stand-in conventions and the inlined ShowTermsText-less tail still differ; tried: baseline only)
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
        char *text = SkipBlockHeader((char *)g_fe_57C1C4);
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

// FUNCTION: 0x000a5ee0 ?PollTermsPrompt@COnlineScreen3AC0C0@@ (NONMATCHING SendSpam arg bytes now loaded as bool but the g_feTextBoxParams store order/CVec2 temporary, the Alloc this/layer set-up and SetupTextBox (this=ESI) stand-in convention differ; tried: baseline, bool member change)
// The accept / decline answer: report it to the lobby, then replace the entry widget by the text box
// and its panel again.
void COnlineScreen3AC0C0::PollTermsPrompt()
{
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
    g_netSession.m_lobby.SendSpam(m_accepted, m_agreed);
    m_state = 0;
    g_widgetMgr.m_w0E70.Func_CCC90();
    const unsigned short *text = g_textBank->strings[0xB4];
    CVec2 offset(0.0f, 0.0f);
    g_feTextBoxParams.offset = offset;
    g_feTextBoxParams.size = 32.0f;
    g_feTextBoxParams.scale = 1.0f;
    g_feTextBoxParams.font = g_font;
    g_feTextBoxParams.a = -1;
    g_feTextBoxParams.b = -1;
    int texture = g_feTextureId;
    g_fe_55496A = true;
    g_widgetMgr.m_w4A30.m_0B = false;
    CFeSpriteDef *box = g_feTexDict.Alloc(g_fe_554968 + 1, texture);
    box->SetupTextBox(g_fe_56ECCC, &s_boxPos, &s_boxPivot, &g_feFade, text, &g_feTextBoxParams, 0x67, 0);
    g_fe_554990 = box;
    g_fe_554994 = 0;
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feTexDict.Alloc(g_fe_554968, texture);
    g_fe_554994 = panel;
    panel->SetupPanelEx(&s_panelAnchor, &g_fe_4A3000, &s_panelSize, 0x1b, 0);
}

// FUNCTION: 0x000a5aa0 ?PollTermsText@COnlineScreen3AC0C0@@ (NONMATCHING structure/calls/branches match; the text-box parameter block is the same unsolved region as OnlineTermsShow/PollTermsPrompt: game keeps text in EDI, texture in ECX then EBX, box in ESI and stores g_feTextBoxParams in the order +4,+0x14/+0x16,+0,+0xc,+0x10,+8 interleaved with the texture/font loads; ours text EBX, texture ESI, box EDI and loads the font first; tried: baseline copy of OnlineTermsShow, real-body Alloc stand-in, texture declared first, field stores reordered)
// State 10, the terms text on screen: accept closes the text and asks for the lobby's TOS
// acknowledgement, back returns to the previous screen, up/down scroll the text.
void COnlineScreen3AC0C0::PollTermsText()
{
    if (g_race.input.MenuAccept(0)) {
        m_state = 0;
        g_widgetMgr.m_w4A70.Release();
        g_widgetMgr.m_w6078.Release();
        int texture = g_feTextureId;
        const unsigned short *text = g_textBank->strings[0xA3];
        CVec2 offset(0.0f, 0.0f);
        g_feTextBoxParams.offset = offset;
        g_feTextBoxParams.a = -1;
        g_feTextBoxParams.b = -1;
        g_feTextBoxParams.scale = 1.0f;
        g_feTextBoxParams.font = g_font;
        g_feTextBoxParams.size = 32.0f;
        g_fe_55496A = true;
        g_widgetMgr.m_w4A30.m_0B = false;
        CFeSpriteDef *box = g_feTexDict.Alloc(g_fe_554968 + 1, texture);
        box->SetupTextBox(g_fe_56ECCC, &s_boxPos, &s_boxPivot, &g_feFade, text, &g_feTextBoxParams, 0x67, 0);
        g_fe_554990 = box;
        g_fe_554994 = 0;
        CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feTexDict.Alloc(g_fe_554968, texture);
        g_fe_554994 = panel;
        panel->SetupPanelEx(&s_panelAnchor, &g_fe_4A3000, &s_panelSize, 0x1b, 0);
        int id = LobbySessionGetId(g_netSession.m_lobby.m_session);
        g_lobbyRecord[0] = 0;
        TagFieldSetNumber(g_lobbyRecord, 0x400, "TOS", 1);
        LobbySessionSend(g_netSession.m_lobby.m_session, id, g_lobbyRecord, LobbyLoginCallback,
                         &g_netSession.m_lobby);
        g_netSession.m_lobby.m_busy = true;
        g_netSession.m_lobby.m_aborted = false;
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0, 0, 0);
    } else if (g_race.input.MenuBack(0)) {
        g_fe_557A68 = 0x17;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
    } else if (g_race.input.MenuUp(0)) {
        if (g_widgetMgr.m_w4A70.ScrollUp()) {
            m_list.pos--;
            m_list.count = ((C_vt_003AB4D8 *)&g_widgetMgr.m_w4A70)->NumRows();
        }
    } else if (g_race.input.MenuDown(0)) {
        if (g_widgetMgr.m_w4A70.ScrollDown()) {
            m_list.pos++;
            m_list.count = ((C_vt_003AB4D8 *)&g_widgetMgr.m_w4A70)->NumRows();
        }
    }
}

// FUNCTION: 0x000a52f0 ?OnlineTermsShow@@YG_NPAVC_vt_003AC0C0@@PBD1_N@Z (NONMATCHING the game keeps the zero in EBX and re-reads `screen` from [ebp+8] twice (start, end); ours holds `screen` in EBX (9 uses) so every zero becomes an immediate store and the order of the first stores differs; tried: CONV_STACK/CONV_STACK_ASM(screen), separate casts at start and end, volatile param (changes the mangled name))
// Opens the terms-of-service screen for a persona: resets the front-end transition state, sets up
// the entry widgets (title, help text, text box and panel) and logs in to the lobby.
bool __stdcall OnlineTermsShow(C_vt_003AC0C0 *screen, const char *name, const char *tag, bool flag)
{
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = screen;
    ((COnlineScreen3AC0C0 *)screen)->m_04 = g_feTextHeap;
    g_feTextHeap += 0x12;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    g_widgetMgr.m_w0A98.SetText(0xe, g_textBank->strings[0x62]);
    g_widgetMgr.m_w0000.Open(0);
    g_fe_46889C.text = g_textBank->strings[0xA2];
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.list.count = 1;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 1);
    g_widgetMgr.m_w0D80.Func_D4700(0, 0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    const unsigned short *text = g_textBank->strings[0xA3];
    CVec2 offset(0.0f, 0.0f);
    g_feTextBoxParams.offset = offset;
    g_feTextBoxParams.size = 32.0f;
    g_feTextBoxParams.scale = 1.0f;
    g_feTextBoxParams.font = g_font;
    g_feTextBoxParams.a = -1;
    g_feTextBoxParams.b = -1;
    int texture = g_feTextureId;
    g_fe_55496A = true;
    g_widgetMgr.m_w4A30.m_0B = false;
    CFeSpriteDef *box = g_feTexDict.Alloc(g_fe_554968 + 1, texture);
    box->SetupTextBox(g_fe_56ECCC, &s_boxPos, &s_boxPivot, &g_feFade, text, &g_feTextBoxParams, 0x67, 0);
    g_fe_554990 = box;
    g_fe_554994 = 0;
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feTexDict.Alloc(g_fe_554968, texture);
    g_fe_554994 = panel;
    panel->SetupPanelEx(&s_panelAnchor, &g_fe_4A3000, &s_panelSize, 0x1b, 0);
    COnlineScreen3AC0C0 *s = (COnlineScreen3AC0C0 *)screen;
    s->m_name = name;
    s->m_tag = tag;
    s->m_flag = flag;
    s->m_state = 0;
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
    if (g_feScreenPhase != 5)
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
            g_fe_557A68 = 0x13;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            PlayFeStartSound();
            break;
        }
        break;
    }
    case 7:
        if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
            g_fe_557A68 = 0x17;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            PlayFeStartSound();
        }
        break;
    }
}
