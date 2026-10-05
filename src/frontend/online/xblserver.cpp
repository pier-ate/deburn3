// The Xbox Live server screen C_vt_003ABE44 (config/tu_split.csv tu 248, 0x95F10-0x967D0, .CRT$XCU
// segment 237: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/screens_xblserver.h"
#include "net/netsession_min.h"
#include "net/netmsg.h"
#include "net/fesprites.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/online/screens_C_vt_003AC0C0.h"
#include "core/textbank.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "frontend/feicons.h"
#include "frontend/online/onlinefe.h"
#include "cg1/unicode.h"
#include "cg1/buddyclient.h"
#include "frontend/C_vt_003AB4C0.h"

// The layout of the connect screen's panel and text box (.data constants at 0x404EA0).
extern float g_fe_56E574;               // 0x0056E574 text box height
extern CVec2 g_fe_4A2F00;               // 0x004A2F00 (0, 0)
static CVec2 s_boxPos    = CVec2(0.0f, 168.0f);         // 0x404EA0
static CVec2 s_boxPivot  = CVec2(0.5f, 0.5f);           // 0x404EA8
static CVec2 s_panelPos  = CVec2(64.0f, 112.0f);        // 0x404EB0
static CVec2 s_panelSize = CVec2(513.0f, 113.0f);       // 0x404EB8

extern CFeHelpText g_fe_46889C;         // 0x0046889C

// FUNCTION: 0x00095F10 ?Activate@COnlineScreen3ABE44@@ (NONMATCHING the game receives this in EAX and copies it to EBX (EBX is rewritten for the help pointer: `mov ebx,[ebx+8]` ... SetHelp(this=EAX, help=EBX)), ours keeps this in EBX: the SetHelp stand-in does not take help in EBX (EDI/stack, see 0xB3020 note); also the g_feTextBoxParams store interleave, as in Activate2; tried: tex local before the stores, SetHelp stand-in with 0..3 locals)
// Makes this the current screen, shows the title, and the text box on a panel (the screen without a connect).
bool COnlineScreen3ABE44::Activate()
{
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    unsigned short *heap = g_feTextHeap;
    g_feTextHeap += 0x32;
    g_feCurrentScreen = this;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    *(unsigned short **)((char *)this + 8) = heap;
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x65]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0A7C.Refresh();
    m_state = 0;
    m_phase = 1;
    *(const unsigned short **)((char *)this + 8) = g_textBank->strings[0x69];
    const unsigned short *text = g_textBank->strings[0x69];
    int tex = g_feTextureId;
    CVec2 offset(0.0f, 0.0f);
    g_feTextBoxParams.offset = offset;
    g_feTextBoxParams.size = 32.0f;
    g_feTextBoxParams.scale = 1.0f;
    g_feTextBoxParams.font = g_font;
    g_feTextBoxParams.a = -1;
    g_feTextBoxParams.b = -1;
    g_fe_55496A = true;
    g_widgetMgr.m_w4A30.m_0B = false;
    CFeSpriteDef *box = g_feTexDict.Alloc(g_fe_554968 + 1, tex);
    g_fe_554990 = box;
    box->SetupTextBox(g_fe_56E574, &s_boxPos, &s_boxPivot, &g_feFade, text, &g_feTextBoxParams, 0x67, 0);
    g_fe_554994 = 0;
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feTexDict.Alloc(g_fe_554968, tex);
    g_fe_554994 = panel;
    panel->SetupPanelEx(&s_panelPos, &g_fe_4A2F00, &s_panelSize, 0x1b, 0);
    if (g_widgetMgr.m_w0D08.m_active) {
        g_widgetMgr.m_w0D08.SetText(*(const unsigned short **)((char *)this + 8), 0, 0, 80.0f);
    } else {
        g_fe_46889C.text = *(const unsigned short **)((char *)this + 8);
        g_fe_46889C.list.pos = 0;
        g_fe_46889C.list.count = 1;
        g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 1);
    }
    return true;
}

// FUNCTION: 0x00096120 ?Activate2@COnlineScreen3ABE44@@ (NONMATCHING convention, frame and call sequence agree (this=EBX, EBP frame, no `and esp`); differs in the g_feTextBoxParams store interleave and g_feTextureId: the game loads it once (ECX, copied to EDI for the second Alloc) with the params stores scheduled around the Alloc set-up, ours reloads it after SetupTextBox and orders the stores differently; tried: SetCurrentScreen inline vs open-coded, texture/text locals in both orders, no locals, local declared just before Alloc, g_feTextureId unescaped)
// Makes this the current screen, shows the title and its text box on a panel and starts connecting.
bool COnlineScreen3ABE44::Activate2()
{
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    unsigned short *heap = g_feTextHeap;
    g_feTextHeap += 0x32;
    g_feCurrentScreen = this;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    *(unsigned short **)((char *)this + 8) = heap;
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x65]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0A7C.Refresh();
    const unsigned short *text = g_textBank->strings[0x66];
    CVec2 offset(0.0f, 0.0f);
    g_feTextBoxParams.offset = offset;
    g_feTextBoxParams.size = 32.0f;
    g_feTextBoxParams.scale = 1.0f;
    g_feTextBoxParams.font = g_font;
    g_feTextBoxParams.a = -1;
    g_feTextBoxParams.b = -1;
    g_fe_55496A = true;
    g_widgetMgr.m_w4A30.m_0B = false;
    CFeSpriteDef *box = g_feTexDict.Alloc(g_fe_554968 + 1, g_feTextureId);
    g_fe_554990 = box;
    box->SetupTextBox(g_fe_56E574, &s_boxPos, &s_boxPivot, &g_feFade, text, &g_feTextBoxParams, 0x67, 0);
    g_fe_554994 = 0;
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feTexDict.Alloc(g_fe_554968, g_feTextureId);
    g_fe_554994 = panel;
    panel->SetupPanelEx(&s_panelPos, &g_fe_4A2F00, &s_panelSize, 0x1b, 0);
    m_state = 1;
    StartConnect();
    return true;
}

// FUNCTION: 0x000962C0 ?StartConnect@COnlineScreen3ABE44@@ (NONMATCHING ours hoists a zero register (xor ebx,ebx at entry) where the game uses xor esi,esi / xor edi,edi locally and holds the texture id in EBX; Create pushes language as an int in the game (ours xor ecx,ecx; mov cl,al); tried: tex local before the stores, harness stand-ins for OpenSession/Create/Free/SetHelp)
// Rebuilds the text box and panel, opens the lobby session and creates the buddy client for the login.
bool COnlineScreen3ABE44::StartConnect()
{
    if (g_fe_55496A) {
        g_fe_55496A = false;
        g_feTexDict.Free(g_fe_554990, g_fe_554968 + 1);
        if (g_fe_554994) {
            g_feTexDict.Free(g_fe_554994, g_fe_554968);
            g_fe_554994 = 0;
        }
        g_fe_554990 = 0;
    }
    const unsigned short *text = g_textBank->strings[0x69];
    int tex = g_feTextureId;
    CVec2 offset(0.0f, 0.0f);
    g_feTextBoxParams.offset = offset;
    g_feTextBoxParams.size = 32.0f;
    g_feTextBoxParams.scale = 1.0f;
    g_feTextBoxParams.font = g_font;
    g_feTextBoxParams.a = -1;
    g_feTextBoxParams.b = -1;
    g_fe_55496A = true;
    g_widgetMgr.m_w4A30.m_0B = false;
    CFeSpriteDef *box = g_feTexDict.Alloc(g_fe_554968 + 1, tex);
    g_fe_554990 = box;
    box->SetupTextBox(g_fe_56E574, &s_boxPos, &s_boxPivot, &g_feFade, text, &g_feTextBoxParams, 0x67, 0);
    g_fe_554994 = 0;
    CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feTexDict.Alloc(g_fe_554968, tex);
    g_fe_554994 = panel;
    panel->SetupPanelEx(&s_panelPos, &g_fe_4A2F00, &s_panelSize, 0x1b, 0);
    g_netSession.m_lobby.OpenSession("xblburnout05.ea.com", 0x5532);
    char user[100];
    char password[100];
    UnicodeToUtf8(g_textBank->strings[0x16], user, 100);
    UnicodeToUtf8(g_textBank->strings[0xBF3], password, 100);
    g_buddyClient.Create(user, password, g_onlineLocales[g_language], (char)g_language);
    *(const unsigned short **)((char *)this + 8) = g_textBank->strings[0x69];
    if (g_widgetMgr.m_w0D08.m_active) {
        g_widgetMgr.m_w0D08.SetText(*(const unsigned short **)((char *)this + 8), 0, 0, 80.0f);
    } else {
        g_fe_46889C.text = *(const unsigned short **)((char *)this + 8);
        g_fe_46889C.list.pos = 0;
        g_fe_46889C.list.count = 1;
        g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 1);
    }
    return true;
}

// FUNCTION: 0x000964f0 ?Slot0@COnlineScreen3ABE44@@
void COnlineScreen3ABE44::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    switch (m_state) {
    case 0:
        PollAuth();
        break;
    case 1:
        PollConnected();
        break;
    }
}

// 0x00096520 PollAuth is kept out of the build (#if 0): our NONMATCHING version gives `this` in EDI
// where the game uses EBX (EBP frame, and esp,-8), which breaks Slot0 (0x964F0), which only matches
// against a callee with this in EBX (the harness driver has a stand-in). Best attempt follows.
#if 0
// FUNCTION: 0x00096520 ?PollAuth@COnlineScreen3ABE44@@ (NONMATCHING (p264: passing g_audioTime (non-volatile float, 0x4AE200) to Func_1B7A40 gives the game's `mov edx,[g]; push edx`, not g_timeNow; a dead CVec2 local does not create the frame): the game has an EBP frame with `and esp,-8` and this in EBX, a bool spilled to [esp+0xf] (EBX is this, so no byte register); ours has no frame, this in EDI and the bool in BL; tried: u/int clock, started-first order; stand-ins for 0x1B7A40/0xFC5D0/0x1B9480 guessed)
// Authentication: phase 0 waits for the Xbox Live link and starts the lobby connection, 1 starts
// the session and waits for it, 2 waits for the lobby connection.
void COnlineScreen3ABE44::PollAuth()
{
    if (m_phase == 0) {
        int clock = g_netClock;
        if ((short)clock == -1)
            clock = 0;
        NetConnIdle();
        g_fe_57BC38 = clock & 0xFFFF;
        if (g_fe_57BC3C == 1)
            return;
        if (g_fe_57BC3C == 2) {
            g_fe_5A3749 = false;
            g_netSession.m_lobby.Func_1B9480(0x4D2, NetSessionLobbyCallbackA, &g_netSession,
                                             NetSessionLobbyCallbackB, &g_netSession, g_language);
            m_phase = 2;
            return;
        }
        if (g_fe_57BC3C == 3) {
            g_fe_5A3749 = false;
            g_fe_557A68 = 0x14;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            PlayFeStartSound();
        }
    } else if (m_phase == 2) {
        if (g_netSession.Func_FC5D0(0)) {
            m_phase = 1;
            g_widgetMgr.m_w0D08.SetText(g_textBank->strings[0x68], 0, 0, 80.0f);
        }
    } else if (m_phase == 1) {
        bool started = g_netSession.Func_1B7A40(0x102B50, 0, g_timeNow, &g_xnetLink);
        int clock = g_netClock;
        if ((short)clock == -1)
            clock = 0;
        NetConnIdle();
        g_fe_57BC38 = clock & 0xFFFF;
        if (started) {
            m_phase = 3;
            g_fe_5A3749 = false;
            m_state = 1;
            StartConnect();
        }
    }
}
#endif

// FUNCTION: 0x000966f0 ?PollConnected@COnlineScreen3ABE44@@
void COnlineScreen3ABE44::PollConnected()
{
    // Called through a pointer: the game's call is virtual (g_netSession.m_lobby.f() would be direct).
    CLobbyClient *lobby = &g_netSession.m_lobby;
    switch (lobby->GetRequestStatus()) {
    case LOBBYREQ_PENDING:
        return;
    case LOBBYREQ_FAILED:
        g_fe_557A68 = 0x15;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
        return;
    case LOBBYREQ_DONE:
        g_fe_557A6C = g_race.input.m_b38;
        g_fe_557A68 = 1;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
        return;
    }
}
