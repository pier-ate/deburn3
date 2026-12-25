// Harness driver for src/frontend/online/online_002.cpp (0x98E80 OpenOnlineScreen98E80).
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#include "frontend/online/screens_C_vt_003ABE7C.h"
#include "frontend/online/lobbyflow.h"
#include "render/graphicsmgr.h"
#include "common/pin.h"
#define FE_DEFINE_SCREEN_GLOBALS
#define FE_STANDIN_FADE
#include "../fe_standins.h"
CTextBank *g_textBank;
CVec4 g_feColourHighlight;
#define ONL_WIDGETMGR
#define ONL_ALIGNED_CALLEE
#define ONL_LOBBY
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"
// The ABE7C "enter" stand-ins: SetText, Open, Refresh, SetHelp, Alloc, SetupTextBox, SetupPanelEx.
#include "C_vt_003ABE7C.enter.cpp"
#include "textpanel_stubs.h"            // esc121: 0x98E80 expands the ShowTextPanel twin

CFeTexDict g_feTexDict;
void *volatile g_escapeText[] = { &g_widgetMgr.m_w4A30.Raw<void *>(0x34), &g_widgetMgr.m_w4A30.Raw<void *>(0x30), &g_widgetMgr.m_w4A30.m_layer, &g_widgetMgr.m_w4A30.m_active };
CGraphicsManager g_graphicsManager;
bool g_titleKeySet;
CgsID g_tourEvent, g_tourTrack;
CVec2 g_feOpenTextPos, g_feOpenTextPivot, g_feOpenAnchor, g_feOpenSize;  extern CVec2 g_feOpenPivot;
extern float g_feOpenUnused;
// esc312: re-escaped g_tourTrack, g_tourEvent (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escape2[] = { &g_graphicsManager, &g_titleKeySet, &g_feOpenTextPos,
                               &g_feOpenTextPivot, &g_feOpenAnchor, &g_feOpenSize, &g_feOpenPivot, &g_feOpenUnused, &g_tourTrack, &g_tourEvent };
static void *volatile g_crtEsc[8];
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX, size on the stack.
static void __fastcall Utf8Sink(int a, const char *src) { g_onlSink[24] += *src + a; }
PIN_FUNC(Utf8Sink);
// esc416: cg1/string/utf8_real.h here changed no score (0x98E80 10): kept.
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_crtEsc[5] = dst;
    Utf8Sink(1, src);
    g_onlClob();
    g_onlSink[24] += size;
}
// 0xFD710 / 0xFD720 (netsession.cpp): taken by address only.
void NetSessionLobbyCallbackA(void *session) { g_onlSink[26] = (int)session; g_onlClob(); }
void NetSessionLobbyCallbackB(void *session) { g_onlSink[27] = (int)session; g_onlClob(); }
// 0x1BAAF0 CLobbyClient::CreateIdentGame: this=ECX, params on the stack, ret 4; the block escapes.
static void *volatile g_onlParamsEsc;
int CLobbyClient::CreateIdentGame(const SLobbyCreateParams *params)
{
    CONV_STACK(params);
    g_onlParamsEsc = (void *)params;
    g_onlClob();
    return m_error;
}
// 0x1B81B0 CNetSession::Func_1B81B0: this=ECX.
// esc155: a leaf like the game's body (no call): the game's caller keeps this in ECX across it (`mov edi,ecx`).
void CNetSession::Func_1B81B0() { *(int *)((char *)this + 0x320) = 0; g_onlSink[7] = 1; }
typedef void (CNetSession::*NetSessionVoidFn)();
PIN_METHOD(CNetSession, Func_1B81B0, NetSessionVoidFn);
// 0xFDAC0 CNetSession::Func_FDAC0: this=EDI (kept), calls out.
void CNetSession::Func_FDAC0()
{
    char *p = (char *)this;
    g_onlClob();
    for (int i = 0; i < 4; i++) {       // the loop takes ESI; this gets EDI
        g_onlClob();
        g_onlSink[8] += p[i];
    }
    g_onlSink[9] = p[5];
}
void *volatile g_pinCbs[] = { (void *)&NetSessionLobbyCallbackA, (void *)&NetSessionLobbyCallbackB };

COnlineScreen3ABE7C g_screenOpen;
void COnlineScreen3ABE7C::Slot0() {}
void COnlineScreen3ABE7C::Slot1() {}
extern "C" __declspec(dllexport) int HarnessEntry()
{
    ALIGN_PROVIDER();               // 0x6D100 realigns (and esp,-8) and pads for this callee
    // 0x6D203: push 0x55DF90 (request); push 0x55E07C (screen); call
    OpenOnlineScreen98E80(&g_screenOpen, g_screenMgrStorage);
    return 0;
}
