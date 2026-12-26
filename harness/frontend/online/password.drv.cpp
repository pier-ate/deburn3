// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#define FE_STANDIN_FADE
#define ONL_ALIGNED_CALLEE
// Harness driver for src/frontend/online/password.cpp.
#include "frontend/online/onlinescreens.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#define ONL_WIDGETMGR
#define ONL_PROMPTTEXTS
#define ONL_POLL
#define ONL_LOBBY
#define ONL_FEFREE
#define ONL_ERRORTEXT
#define ONL_BUDDY
#define ONL_PASSWORD
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"
#include "frontend/online/screens_C_vt_003ABE7C.h"
#include "frontend/online/lobbyflow.h"
#include "render/graphicsmgr.h"
#include "common/pin.h"
#include "C_vt_003ABE7C.enter.cpp"
#include "textpanel_stubs.h"            // esc121: 0x98E80 expands the ShowTextPanel twin

void COnlineScreen3ABE8C::Slot1() {}
COnlineScreen3ABE8C g_screen4CEC;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen4CEC;
    s->Slot0();
    // As the Slot0 callers do: the lobby request failed, report its error code.
    g_netSession.m_lobby.m_failed = false;
    g_netSession.m_lobby.m_busy = false;
    g_netSession.m_lobby.m_aborted = true;
    g_screen4CEC.ShowLobbyError(g_netSession.m_lobby.m_resultCount);
}

// ---- the driver of online_002.cpp until q2x (tools/filemerge.py) ----
void *volatile g_escapeText[] = { &g_widgetMgr.m_w4A30.Raw<void *>(0x34), &g_widgetMgr.m_w4A30.Raw<void *>(0x30), &g_widgetMgr.m_w4A30.m_layer, &g_widgetMgr.m_w4A30.m_active };
CGraphicsManager g_graphicsManager;
bool g_titleKeySet;
extern CVec2 g_feOpenTextPos, g_feOpenTextPivot, g_feOpenAnchor, g_feOpenSize;  extern CVec2 g_feOpenPivot;
extern float g_feOpenUnused;
// esc312: re-escaped g_tourTrack, g_tourEvent (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escape2[] = { &g_graphicsManager, &g_titleKeySet, &g_feOpenTextPos,
                               &g_feOpenTextPivot, &g_feOpenAnchor, &g_feOpenSize, &g_feOpenPivot, &g_feOpenUnused, &g_tourTrack, &g_tourEvent };
static void *volatile g_crtEsc[8];
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX, size on the stack.
static void __fastcall Utf8Sink(int a, const char *src) { g_onlSink[24] += *src + a; }
PIN_FUNC(Utf8Sink);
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
extern "C" __declspec(dllexport) int HarnessEntry_online_002()
{
    ALIGN_PROVIDER();               // 0x6D100 realigns (and esp,-8) and pads for this callee
    // 0x6D203: push 0x55DF90 (request); push 0x55E07C (screen); call
    OpenOnlineScreen98E80(&g_screenOpen, g_screenMgrStorage);
    return 0;
}
