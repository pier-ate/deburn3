// The password screen C_vt_003ABE8C (g_screenMgr+0x4CEC) (config/tu_split.csv tu 255,
// 0x99130-0x99510, .CRT$XCU segment 243: headers H1 H2 H3 H5 H4 H6).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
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
#include "core/consts/oldnames.h"
#include "frontend/online/onlinescreens.h"
#include "net/netsession_min.h"
#include "cg1/unicode.h"
#include "gamemodes/modetext.h"
#include "core/inobject.h"
#include "core/conv.h"
#include <string.h>
#include "frontend/online/lobbyflow.h"
#include "cg1/wstring.h"
#include "frontend/online/onlinefe.h"
#include "cg1/xnetlink.h"
#include "core/textbank.h"
#include "cg1/lobbyclient.h"
#include "render/graphicsmgr.h"
#include "frontend/online/screens_C_vt_003ABF04.h"      // g_feFade.m_strings.m_next, RawAt
#include "frontend/online/screens_C_vt_003ABF34.h"      // g_tourTrack, g_tourEvent
#include "frontend/online/screens_C_vt_003AC0C0.h"      // g_feTextBoxParams
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/feicons.h"
#include "frontend/fecommon.h"
#include "frontend/felist.h"
#include "frontend/screenmgr.h"
#include "frontend/felobby.h"
#include "net/fesprites.h"
#include "frontend/textpanel.h"
#include "core/vec2init.h"
#include "core/startvalue.h"

// The file's own constants, in the game's order (row 255 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krMessageTextHeight = 32.0f;

const float krBoxPixelWidth = 512.0f - krTilePixels;                    // 0x0056E914 496
const CVec2 kMessagePosition(72.0f, 168.0f);                            // 0x00405230
const CVec2 kMessagePivot(0.0f, 0.5f);                                  // 0x00405238
const CVec2 kPanelAnchor(64.0f, 112.0f);                                // 0x00405240
const CVec2 kPanelSize(513.0f, 113.0f);                                 // 0x00405248

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants255(float r) { return r * krPopupWidth; }

// ---- online_002.cpp until q2x (tools/filemerge.py) ----
#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[])  // 0x00559F8C
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C the single help entry
extern CVec2 g_feOpenPivot;                     // 0x004A2F70

// A 64-bit id as the two dword parameters the lobby request carries it in. The id is taken BY VALUE: that
// copy is what leaves the game's dead store of the low dword on the stack (f38u).
static __forceinline void SplitId(int &hi, int &lo, CgsID id)
{
    lo = (int)id;
    hi = (int)(id >> 32);
}

// FUNCTION: 0x00098e80 ?OpenOnlineScreen98E80@@YG_NPAX0@Z
// f38u 10 -> MATCH: the track / event ids go through SplitId(int &hi, int &lo, CgsID id). A forceinline's
// by-value 64-bit parameter is a stack temporary; when both halves are read separately VC forwards both reads
// but deletes only the store of the half read SECOND, so the half read first (`lo = (int)id`) keeps a dead
// `mov [ebp-8],eax`. The destinations as reference (or pointer) parameters give the game's store order (hi
// store emitted first although lo is assigned first); the same body storing through `p->m_params[i]` emits
// lo first (4), and with hi assigned first the dead store is the high dword at [ebp-4] (21). No dead store:
// a const CgsID & parameter, a CgsID local, a struct / union by value, one half read only (25).
// History (NONMATCHING score 10 (esc257,ddc's PAL form: `if (pal50) { zero; |= 0x14; } else { SLobbyCreateParams *q = params; zero; |= 0x24; }` reading the flag in the test, 28 -> 10; left only the two dead [ebp-8] stores of trackLo / event lo; ddc's `volatile unsigned sink` takes them to [ebp+0xC] for 9, not kept (volatile policy). Before: score 28 (esc155, was 60; the Func_1B81B0 stand-in is now a pinned leaf that keeps ECX, as the game's body does, so the caller copies this with `mov edi,ecx`: 31 -> 28): the name buffer, the [ebp-0x48] word and the [ebp-0xC] pointer are one struct `{ UTF16 buf[0x40]; UTF16 empty[0x1E]; UTF16 *name; } s` passed as `s.name ? s.name : s.empty` (the 0x9EA20 form; its member stores are kept because its address escapes), with dst read into a local after fmt (alone 93, with dst first 31); everything up to CreateIdentGame's set-up now equal. Left: the PAL test `cmp byte [g],bl` with the zero store per arm, and two dead stores of the track/event lo dwords at [ebp-8] (the slot ShowTextPanel's CVec2 temp uses, so a block/inline-scoped memory local); tried esc155 for [ebp-8]: CgsID locals (address-taken casts, shifts, one reused), an SIdPair struct copy, a union, an unsigned local, a CgsID store into m_params[0], const struct references (none store); per-arm PAL forms 33-50. esc153 72 -> 60: the ShowTextPanel box height by const reference (read after the Alloc, as the game) and an R11 SetupPanelEx caller in C_vt_003ABE7C.enter.cpp (the game pushes the panel `this`); left: the dead stores (&name at [ebp-0xC] after the WStrFormat pushes, `spare[0]=0` word store, two at [ebp-8] before CreateIdentGame) and the order of the m_34=0 store vs the panel Alloc set-up; esc143 132 -> 72: esc141's help-text local (125), then a `SLobbyCreateParams *p = params;` local for the tail with the PAL flag read into a bool first and a byte zero store (the game holds request in ESI there and reloads it from [ebp+0xC] only in the NTSC arm); left: frame 0xCC with dead copies at [ebp-0xC]/[ebp-8] (game) vs 0xC4, the zero store per arm in the game (per-arm forms 74), the name-buffer offset. Before esc143: all calls, stand-ins, call set-up and ret 8 right; register allocation differs: the game keeps a zero in EBX for the whole body (xor ebx,ebx at entry; stores/pushes of 0 use BL/EBX), the request is reloaded from [ebp+0xc] at each use and the frame is 0xCC with a 0x82-byte name buffer at ebp-0xC8 plus a dead pointer store at ebp-0xC; ours caches request in a register, no zero register, frame 0xC4; tried: CONV_STACK on both params, volatile request, name[0x41]/[0x5C], ALIGN_PROVIDER caller; untried: reading request through the volatile at every use)
// Opens the online "creating game" screen: shows the title and the help bar, formats the game name
// into the screen's text block, shows it in a text box with a panel, resets the net session and
// asks the lobby to create the identified game described by `request` (an SLobbyCreateParams
// whose flags and tour track/event are filled in here); the game name is copied into the screen.
bool __stdcall OpenOnlineScreen98E80(void *screen, void *MATCH_VOLATILE request)   // MATCH_VOLATILE: plain pointer scores 28 -> 36
{
    CONV_STACK(screen);
    // The game reloads request from [ebp+0xC] at each use; a cached copy would live in EBX across the WStrFormat
    // call, and a caller holding EBX there takes EBX (arg4) away from WStrFormat in the whole program (esc72).
#define params ((SLobbyCreateParams *)request)
    if (g_feFade.m_screen == (void *)g_fe_559F8C) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    unsigned short *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x40;
    g_feFade.m_screen = screen;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    RawAt<unsigned short *>(screen, 4) = text;
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x105C / 4]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0A7C.Refresh();

    struct { UTF16 buf[0x40]; UTF16 empty[0x1E]; UTF16 *name; } s;
    Utf8ToUnicode(params->m_name, s.buf, 0x40);
    const UTF16 *fmt = g_textBank->strings[0x1C0 / 4];
    UTF16 *dst = RawAt<UTF16 *>(screen, 4);
    s.empty[0] = 0;
    s.name = s.buf;
    WStrFormat(dst, fmt, s.name ? s.name : s.empty, 0, 0, 0);

    // esc121: the header-inline ShowTextPanel (frontend/textpanel.h); its CVec2 offset temporary sits in
    // the inline helper, so it doesn't take EBX from WStrFormat (R11).
    g_widgetMgr.m_w4A30.ShowTextPanel(3, &kMessagePosition, &kMessagePivot, &kPanelAnchor, &g_feOpenPivot,
                                      &kPanelSize, (int)RawAt<unsigned short *>(screen, 4), krMessageTextHeight, true,
                                      krBoxPixelWidth, 0x67, 0);

    const unsigned short *help = RawAt<unsigned short *>(screen, 4);
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.text = help;
    g_fe_46889C.list.count = 1;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, krPopupTop, &g_fe_46889C.list, 1);

    RawAt<char>(screen, 0x2C) = 0;
    g_netSession.Func_1B81B0();
    g_titleKeySet = false;
    g_netSession.Func_FDAC0();
    g_netSession.Func_1B7CC0();

    SLobbyCreateParams *p = params;
    if (g_graphicsManager.m_pal50) {
        *(char *)&p->m_params[3] = 0;
        p->m_params[3] |= 0x14;
    } else {
        SLobbyCreateParams *q = params;
        *(char *)&q->m_params[3] = 0;
        q->m_params[3] |= 0x24;
    }
    p->m_playersCb = (LobbyListenerT)NetSessionLobbyCallbackA;
    p->m_leaveCb = (LobbyListenerT)NetSessionLobbyCallbackB;
    p->m_playersArg = (int)&g_netSession;
    p->m_leaveArg = (int)&g_netSession;
    SplitId(p->m_params[5], p->m_params[0], g_tourTrack);
    SplitId(p->m_params[7], p->m_params[6], g_tourEvent);
    RawAt<char>(&g_netSession, 0x9A56) = 0;
    g_netSession.m_lobby.CreateIdentGame(p);
    strncpy((char *)screen + 0xC, p->m_name, 0x20);
    return true;
#undef params
}
CVec2 g_feOpenPivot(0.0f, 0.0f);                         // 0x004A2F70
// ==== end of data ====
// ---- end of it ----

// FUNCTION: 0x00099130 ?ShowLobbyError@COnlineScreen3ABE8C@@
// Closes the entry widget's blocks and shows the lobby error `code` as a prompt (this EAX, code on
// the stack). Called from Slot0 (0x991F0) after the lobby client reports a failure.
void COnlineScreen3ABE8C::ShowLobbyError(int code)
{
    m_state = 2;
    g_widgetMgr.m_w4A30.m_active = false;
    g_feFade.m_texDict.Free(g_widgetMgr.m_w4A30.m_layer + 1, g_widgetMgr.m_w4A30.Raw<void *>(0x30));
    if (g_widgetMgr.m_w4A30.Raw<void *>(0x34)) {
        g_feFade.m_texDict.Free(g_widgetMgr.m_w4A30.m_layer, g_widgetMgr.m_w4A30.Raw<void *>(0x34));
        g_widgetMgr.m_w4A30.Raw<void *>(0x34) = 0;
    }
    g_widgetMgr.m_w4A30.Raw<void *>(0x30) = 0;
    FeSetPrompt(2, g_textBank->strings[g_netSession.ErrorTextId(code)], 0, false);
}

//

// Logs the buddy client in under the name entered on this screen. The format string is a
// parameter (loaded at the call site) because the game loads it before storing the name's
// CUtf8Text pointer; loading it inside the helper schedules the store first.
static __forceinline void BuddyLoginAs(const char *name, const UTF16 *fmt)
{
    unsigned short wideUser[100];
    char user[100];
    char password[100];
    CUtf8Text text;
    text.text = name;
    FormatWithText(text, wideUser, fmt);
    UnicodeToUtf8(wideUser, user, 100);
    UnicodeToUtf8(g_textBank->strings[0xBF3], password, 100);
    g_buddyClient.SetLogin(user, password, g_onlineLocales[g_language]);
    FeBuddyLogin(&g_buddyClient);
}

// FUNCTION: 0x000991f0 ?Slot0@COnlineScreen3ABE8C@@
void COnlineScreen3ABE8C::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;

    CLobbyClient *lobby = &g_netSession.m_lobby;
    switch (m_state) {
    case 0:
        switch (lobby->GetRequestStatus()) {
        case LOBBYREQ_PENDING:
            return;
        case LOBBYREQ_FAILED:
            lobby->m_failed = false;
            lobby->m_busy = false;
            lobby->m_aborted = true;
            ShowLobbyError(lobby->m_resultCount);
            return;
        case LOBBYREQ_DONE: {
            // Joins the lobby with the "password" request.
            SLobbyRequest request;
            request.slot = -1;
            request.a = g_fe_463B70;
            request.b = g_fe_463B74;
            request.c = 0;
            request.password = "password";
            request.callbackA = NetSessionLobbyCallbackA;
            request.userA = &g_netSession;
            request.callbackB = NetSessionLobbyCallbackB;
            request.userB = &g_netSession;
            lobby->Join(&request);
            m_state = 1;
            return;
        }
        }
        return;
    case 1:
        switch (lobby->GetRequestStatus()) {
        case LOBBYREQ_PENDING:
            return;
        case LOBBYREQ_FAILED:
            lobby->m_failed = false;
            lobby->m_busy = false;
            lobby->m_aborted = true;
            ShowLobbyError(lobby->m_resultCount);
            return;
        case LOBBYREQ_DONE:
            if (g_netSession.IsOnlineFlag5() && g_netSession.FindFreeSlot() > -1) {
                g_sfx.PlayGameMade();
                g_feFade.m_result = 1;
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 3;
                g_feFade.m_pad = g_game.input.m_b38;
                PlayFeStartSound();

                BuddyLoginAs((const char *)this + 0x0c, g_textBank->strings[0xBF2]);
            }
            return;
        }
        return;
    case 2:
        if (g_widgetMgr.m_w0E70.Poll(0, true) == 0)
            OnlineScreenBack(3);
        return;
    }
}
