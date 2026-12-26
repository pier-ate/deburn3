// The Xbox Live server screen C_vt_003ABE44 (config/tu_split.csv tu 248, 0x95F10-0x967D0, .CRT$XCU
// segment 237: headers H1 H2 H3 H5 H4 H6).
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
#include "frontend/textpanel.h"

// The file's own constants, in the game's order (row 250 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
extern const char kLobbyServer[] = "xblburnout05.ea.com";   // 0x00393090 (p5x: a constant array in the game)
const float krMessageTextHeight = 32.0f;

const float krConnectListExtent = krListWidth;                          // 0x0056E5F4 384
const CVec2 kMessagePosition(krMenuTotalWidth * 0.5f, 168.0f);          // 0x00404EA0 320
const float krBoxPixelWidth = 512.0f - krTilePixels;                    // 0x0056E574 496
const CVec2 kMessagePivot(0.5f, 0.5f);                                  // 0x00404EA8
const CVec2 kPanelAnchor(64.0f, 112.0f);                                // 0x00404EB0
const CVec2 kPanelSize(513.0f, 113.0f);                                 // 0x00404EB8

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants250(float r) { return r * krPopupWidth; }

// The layout of the connect screen's panel and text box (.data constants at 0x404EA0).
extern CVec2 g_fe_4A2F00;               // 0x004A2F00 (0, 0)

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// The one-entry help box of this screen (no aligned object: keeps SetHelp's help in EBX, esc44).
static __forceinline void ShowHelpOne(const unsigned short *text)
{
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.list.count = 1;
    g_fe_46889C.text = text;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, krPopupTop, &g_fe_46889C.list, 1);
}

// FUNCTION: 0x00095F10 ?Activate@COnlineScreen3ABE44@@
// (sv82_06: SetHelp help=EBX via the ShowHelpOne forceinline wrapper, esc44; the help text is stored after
// the list fields, which lets it reuse the dead this register)
// Makes this the current screen, shows the title, and the text box on a panel (the screen without a connect).
bool COnlineScreen3ABE44::Activate()
{
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    unsigned short *heap = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x32;
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    *(unsigned short **)((char *)this + 8) = heap;
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x65]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0A7C.Refresh();
    m_state = 0;
    m_phase = 1;
    *(const unsigned short **)((char *)this + 8) = g_textBank->strings[0x69];
    g_widgetMgr.m_w4A30.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_fe_4A2F00, &kPanelSize,
                                      (int)g_textBank->strings[0x69], krMessageTextHeight, true, krBoxPixelWidth, 0x67, 0);
    if (g_widgetMgr.m_w0D08.m_active) {
        g_widgetMgr.m_w0D08.SetText(*(const unsigned short **)((char *)this + 8), 0, 0, 80.0f);
    } else {
        ShowHelpOne(*(const unsigned short **)((char *)this + 8));
    }
    return true;
}

// FUNCTION: 0x00096120 ?Activate2@COnlineScreen3ABE44@@
// (match_m24: the text box + panel block is C_vt_003AB550::Func_EDA80 inlined on m_w4A30 with its Func_EDAF0,
// written with the header twin ShowTextPanel (frontend/textpanel.h); the box height g_fe_56E574 is not escaped)
// Makes this the current screen, shows the title and its text box on a panel and starts connecting.
bool COnlineScreen3ABE44::Activate2()
{
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    unsigned short *heap = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x32;
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    *(unsigned short **)((char *)this + 8) = heap;
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x65]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w4A30.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_fe_4A2F00, &kPanelSize,
                                      (int)g_textBank->strings[0x66], krMessageTextHeight, true, krBoxPixelWidth, 0x67, 0);
    m_state = 1;
    StartConnect();
    return true;
}

// FUNCTION: 0x000962C0 ?StartConnect@COnlineScreen3ABE44@@
// (esc151: MATCH from BuildText calling SetupTextBox through the member (frontend/textpanel.h: no hoisted EBX
// zero, texture in EBX) and CBuddyClient::Create taking language as an int (pushed as is))
// Rebuilds the text box and panel, opens the lobby session and creates the buddy client for the login.
bool COnlineScreen3ABE44::StartConnect()
{
    if (g_widgetMgr.m_w4A30.m_active) {
        g_widgetMgr.m_w4A30.m_active = false;
        g_feFade.m_texDict.Free(g_widgetMgr.m_w4A30.m_layer + 1, g_widgetMgr.m_w4A30.Raw<void *>(0x30));
        if (g_widgetMgr.m_w4A30.Raw<void *>(0x34)) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_w4A30.m_layer, g_widgetMgr.m_w4A30.Raw<void *>(0x34));
            g_widgetMgr.m_w4A30.Raw<void *>(0x34) = 0;
        }
        g_widgetMgr.m_w4A30.Raw<void *>(0x30) = 0;
    }
    g_widgetMgr.m_w4A30.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_fe_4A2F00, &kPanelSize,
                                      (int)g_textBank->strings[0x69], krMessageTextHeight, true, krBoxPixelWidth, 0x67, 0);
    g_netSession.m_lobby.OpenSession(kLobbyServer, 0x5532);
    char user[100];
    char password[100];
    UnicodeToUtf8(g_textBank->strings[0x16], user, 100);
    UnicodeToUtf8(g_textBank->strings[0xBF3], password, 100);
    g_buddyClient.Create(user, password, g_onlineLocales[g_language], g_language);
    *(const unsigned short **)((char *)this + 8) = g_textBank->strings[0x69];
    if (g_widgetMgr.m_w0D08.m_active) {
        g_widgetMgr.m_w0D08.SetText(*(const unsigned short **)((char *)this + 8), 0, 0, 80.0f);
    } else {
        ShowHelpOne(*(const unsigned short **)((char *)this + 8));
    }
    return true;
}

// FUNCTION: 0x000964f0 ?Slot0@COnlineScreen3ABE44@@
void COnlineScreen3ABE44::Slot0()
{
    if (g_feFade.m_phase != 5)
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

// Polls the network link: stamps the low 16 bits of the net clock (0 while it reads 0xFFFF) and returns
// the link state. Phase 1 discards the result, but the game still reads g_xnetLink.m_14 there (0x966BF).
#define g_audioTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200 (audio/soundmgr.h)

static __forceinline int PollLinkState()
{
    unsigned short clock = (unsigned short)g_netClock;
    if (clock == 0xFFFF)
        clock = 0;
    NetConnIdle();
    g_xnetLink.m_10 = clock;
    return g_xnetLink.m_14;
}

// The same poll with its result dropped (phase 1): the game still reads m_14 (0x966BF).
static __forceinline int PollLinkDrop()
{
    unsigned short clock = (unsigned short)g_netClock;
    if (clock == 0xFFFF)
        clock = 0;
    NetConnIdle();
    g_xnetLink.m_10 = clock;
    int status = *(MATCH_VOLATILE int *)&g_xnetLink.m_14;
    return status;
}

// FUNCTION: 0x00096520 ?PollAuth@COnlineScreen3ABE44@@QAEXXZ
// i4s/i4o 10 -> MATCH: phase 1 polls through PollLinkDrop, whose dead m_14 read is volatile and written AFTER the stamp
// (the compiler moves it in front of the store, into ECX, as the game's 0x966BF).
// (older notes; w56b: promoted from the B3_FINAL_DRAFTS / XBL_POLLAUTH_DRAFT-only draft to the scored body (the harness stand-in is gone): 467 (the stand-in's score) -> 13 with Slot0 0x964F0 still a MATCH. The harness 0x1B7A40 stand-in now takes link in EDI (link stored before and after its first call, this used after every call), so PollAuth's this stays in EBX as the game's (esc194's "next"); 0x1B9480 takes this in ECX (OnlFast first), 0xFC5D0 reads this before its call (this=EAX). Left: the game's dead `mov ecx,[0x57BC3C]` in phase 1, loaded BEFORE the clock stamp (phase 0 loads it after): a MATCH_VOLATILE read in a phase-1-only helper restores it (insns 130 = 130) but scores 18, the load goes to EAX where the game's is ECX; a volatile read in the shared helper breaks phase 0 (46); the 0x1B7A40 stand-in takes this directly in ESI where the game's arrives in EAX and is copied (ours `mov esi,imm`, the game `mov eax,imm` and ecx before edi); esc64: it was built in the final link only because a carried-over blob's call to CSfxPlayer::Play 0x141010 forced Play's standard convention on its ~140 src callers; Play is src-defined now. Relink with ltcgfull before landing (w55b). Older notes: esc347: the default build's score (467, scores.tsv) was the driver's stand-in, not this draft; esc194, measured with /DXBL_POLLAUTH_DRAFT (the driver then drops its stand-in; Slot0 0x964F0 is 25 there, MATCH with the stand-in): 244 -> 85: PollLinkState helper (unsigned short clock, the switch on its result: the game's dec/je chain and the dead g_fe_57BC3C read in phase 1), g_audioTime, CONV_ALIGN_OBJ gives the `and esp,-8` frame, the 0x1B9480 stand-in all-stack; left: this arrives in EAX (kept in EDI, started in BL) where the game has this=EBX and started spilled to [esp+0xf], because the game's 0x1B7A40 takes link in EDI (regs eax ecx ebx edi) and our stand-in takes it on the stack; next: a 0x1B7A40 stand-in with link=EDI; (p264: passing g_audioTime (non-volatile float, 0x4AE200) to Func_1B7A40 gives the game's `mov edx,[g]; push edx`, not g_timeNow; a dead CVec2 local does not create the frame): the game has an EBP frame with `and esp,-8` and this in EBX, a bool spilled to [esp+0xf] (EBX is this, so no byte register); ours has no frame, this in EDI and the bool in BL; tried: u/int clock, started-first order; stand-ins for 0x1B7A40/0xFC5D0/0x1B9480 guessed)
// f38y (12 -> 10): difference 1 below is fixed, 0x1B7A40 is declared (link, a, b, time) now; g_fe_57BC38 / 3C are
// g_xnetLink.m_10 / m_14 (score unchanged by that). Left: only the dead m_14 load of phase 1 (one instruction).
// The same poll idiom is inlined at five sites: its result is used at 0x96552, 0xFC6B4 (load AFTER the stamp) and
// discarded at 0x966BF here and 0xFC8CD in CNetSession::Func_FC710 (dead load kept BEFORE the stamp, in the
// register after the clock's). Also tried: `s = m_14; m_10 = clock; m_14 = s;` (the store-back and the load are
// both removed, 10), the m_10 / m_14 pair returned by value from the inline and discarded (10), the pair read
// back as one __int64 result (47: phase 0 gains a sign extension and the dead half is still removed).
// f38w (12, unchanged; two separate differences left):
// 1. `mov ecx,0x102B50` before `mov edi,&g_xnetLink` in the game, the reverse here. Register arguments are loaded
//    right to left, so the real parameter order of 0x1B7A40 has link LEFT of a: (link, a, b, time) fits the pushes
//    (time, then b) too. The declaration is in include/net/netsession_min.h with the body in
//    src/cg1/online/online_001.cpp, both outside this batch: merge item.
// 2. The dead `mov ecx,[g_xnetLink.m_14]` of phase 1. Discarding forms that all leave nothing: an empty switch on
//    the result (`case 1: break;`, `default: break;`, three empty cases), an empty `if (.. == 1) {}`, a comma
//    expression in the `if (started)` test, an unused `int state` local, `else if (state == 1) return;` after the
//    started block; a plain read placed before the stamp is removed too (12); forms that use the value cost a
//    compare (13, 16). A volatile read before the stamp lands in EAX after the started reload (17), not the game's
//    ECX in front of `movzx eax,si`.
// Authentication: phase 0 waits for the Xbox Live link and starts the lobby connection, 1 starts
// the session and waits for it, 2 waits for the lobby connection.
void COnlineScreen3ABE44::PollAuth()
{
    CONV_ALIGN_OBJ();
    if (m_phase == 0) {
        switch (PollLinkState()) {
        case 1:
            return;
        case 2:
            g_fe_5A3749 = false;
            g_netSession.m_lobby.Func_1B9480(0x4D2, NetSessionLobbyCallbackA, &g_netSession,
                                             NetSessionLobbyCallbackB, &g_netSession, g_language);
            m_phase = 2;
            return;
        case 3:
            g_fe_5A3749 = false;
            g_feFade.m_result = 0x14;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
            return;
        }
    } else if (m_phase == 2) {
        if (g_netSession.Func_FC5D0(0)) {
            m_phase = 1;
            g_widgetMgr.m_w0D08.SetText(g_textBank->strings[0x68], 0, 0, 80.0f);
        }
    } else if (m_phase == 1) {
        bool started = g_netSession.Func_1B7A40(&g_xnetLink, 0x102B50, 0, g_audioTime);
        PollLinkDrop();
        if (started) {
            m_phase = 3;
            g_fe_5A3749 = false;
            m_state = 1;
            StartConnect();
        }
    }
}

// FUNCTION: 0x000966f0 ?PollConnected@COnlineScreen3ABE44@@
void COnlineScreen3ABE44::PollConnected()
{
    // Called through a pointer: the game's call is virtual (g_netSession.m_lobby.f() would be direct).
    CLobbyClient *lobby = &g_netSession.m_lobby;
    switch (lobby->GetRequestStatus()) {
    case LOBBYREQ_PENDING:
        return;
    case LOBBYREQ_FAILED:
        g_feFade.m_result = 0x15;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
        return;
    case LOBBYREQ_DONE:
        g_feFade.m_pad = g_game.input.m_b38;
        g_feFade.m_result = 1;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
        return;
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
CVec2 g_fe_4A2F00;                                       // 0x004A2F00
// ==== end of data ====
