// Online screen opener (config/tu_split.csv tu 254, 0x98E80-0x99130, .CRT$XCU segment 242:
// headers H1 H2 H3 H5 H4 H6 H7).
#include "core/inobject.h"
#include "core/conv.h"
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include <string.h>
#include "frontend/online/lobbyflow.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"
#include "frontend/online/onlinefe.h"
#include "cg1/xnetlink.h"
#include "core/textbank.h"
#include "cg1/lobbyclient.h"
#include "render/graphicsmgr.h"
#include "frontend/online/screens_C_vt_003ABF04.h"      // g_feTextHeap, RawAt
#include "frontend/online/screens_C_vt_003ABF34.h"      // g_tourTrack, g_tourEvent
#include "frontend/online/screens_C_vt_003AC0C0.h"      // g_feTextBoxParams
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/feicons.h"
#include "frontend/fecommon.h"
#include "frontend/felist.h"
#include "frontend/screenmgr.h"
#include "frontend/felobby.h"
#include "net/fesprites.h"
#include "net/netsession_min.h"
#include "frontend/textpanel.h"

#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[])  // 0x00559F8C
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C the single help entry
// esc309: this screen's own copies; the g_feJoin* names belong to 0x4053B0.. (C_vt_003ABE7C.cpp, 0x9C360), and sharing
// them made both functions read one set of globals in a full link.
#include "core/vec2init.h"
extern SVec2Init g_feOpenTextPosData;  // 0x00405230 {0, 168}
#define g_feOpenTextPos ((CVec2 &)g_feOpenTextPosData)
extern SVec2Init g_feOpenTextPivotData;  // 0x00405238 {0.5, 0.5}
#define g_feOpenTextPivot ((CVec2 &)g_feOpenTextPivotData)
extern SVec2Init g_feOpenAnchorData;  // 0x00405240 {64, 112}
#define g_feOpenAnchor ((CVec2 &)g_feOpenAnchorData)
extern SVec2Init g_feOpenSizeData;  // 0x00405248
#define g_feOpenSize ((CVec2 &)g_feOpenSizeData)
extern CVec2 g_feOpenPivot;                     // 0x004A2F70
extern float g_feOpenUnused;                    // 0x0056E914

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
    if (g_feCurrentScreen == (void *)g_fe_559F8C) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    unsigned short *text = g_feTextHeap;
    g_feTextHeap += 0x40;
    g_feCurrentScreen = screen;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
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
    g_widgetMgr.m_w4A30.ShowTextPanel(3, &g_feOpenTextPos, &g_feOpenTextPivot, &g_feOpenAnchor, &g_feOpenPivot,
                                      &g_feOpenSize, (int)RawAt<unsigned short *>(screen, 4), 32.0f, true,
                                      g_feOpenUnused, 0x67, 0);

    const unsigned short *help = RawAt<unsigned short *>(screen, 4);
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.text = help;
    g_fe_46889C.list.count = 1;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 1);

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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
SVec2Init g_feOpenTextPosData = { 72.0f, 168.0f };       // 0x00405230
SVec2Init g_feOpenTextPivotData = { 0.0f, 0.5f };        // 0x00405238
SVec2Init g_feOpenAnchorData = { 64.0f, 112.0f };        // 0x00405240
SVec2Init g_feOpenSizeData = { 513.0f, 113.0f };         // 0x00405248
CVec2 g_feOpenPivot;                                     // 0x004A2F70
float g_feOpenUnused = StartValue(496.0f);               // 0x0056E914
// ==== end of data ====
