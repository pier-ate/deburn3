// Harness driver for src/frontend/online/C_vt_003ABE7C.cpp.
#include "frontend/online/screens_C_vt_003ABE7C.h"
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
CTextBank *g_textBank;
bool g_fe_4D617E;
CVec4 g_feColourHighlight;
#define ONL_WIDGETMGR
#define ONL_CDDD0
#define ONL_FEFREE
#define ONL_ERRORTEXT
#define ONL_PROMPTTEXTS
#define ONL_CCC90
#define ONL_LOBBY
#define ONL_ALIGNED_CALLEE
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"

// The colours sit inside the front-end object at 0x557880, whose address escapes (recipe 7).
void *volatile g_escapeColours[] = { &g_feFade, &g_feColourHighlight };
extern const int g_onlineRowTexts2[]; const int g_onlineRowTexts2[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
static void *volatile g_crtEsc[8];
extern "C" int __cdecl _snprintf(char *buf, unsigned int n, const char *fmt, ...)
{
    g_crtEsc[3] = buf;
    g_crtEsc[4] = (void *)fmt;
    buf[0] = fmt[0];
    buf[n - 1] = 0;
    return 0;
}
PIN_FUNC(_snprintf);
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX (second argument of a pinned __fastcall sink), size on the stack.
static void __fastcall Utf8Sink(int a, const char *src) { g_onlSink[24] += *src + a; }
PIN_FUNC(Utf8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_crtEsc[5] = dst;
    Utf8Sink(1, src);
    g_onlClob();
    g_onlSink[24] += size;
}
bool g_fe_55490A, g_fe_55494A;
short g_fe_554948;
void *g_fe_554954;
void *volatile g_escape4900[] = { &g_fe_55490A, &g_fe_55494A, &g_fe_554948, &g_fe_554954 };
void C_vt_003AB4A8::Func_ED140() { ((COnlPinned *)this)->Touch(); g_onlSink[8] = 1; }
void C_vt_003AB5D8::Release() { ((COnlPinned *)this)->Touch(); g_onlSink[9] = 1; }
void DrawFeIcon(CVec2 *pos, const CVec2 *size, int a, int b, CFeIconRow *row) { g_onlSink[1] = 11; }
void FeDrawIconTextAt(CVec2 *out, int unused, CFeIconData *data) { g_onlSink[2] = 22; }
void FeDrawCell() { g_onlSink[4] = 33; }
void FeDrawCellText() { g_onlSink[5] = 44; }
void COnlineScreen3ABE7C::Slot0() {}
void COnlineScreen3ABE7C::Slot1() {}
COnlineScreen3ABE7C g_screenFriends;

// CDDD0 holds an aligned local, so its callers keep the stack aligned (the dead push ecx slot).
void AlignedCaller1()
{
    ONL_ALIGNED_FRAME();
    g_screenFriends.HideDialog();
}
void AlignedCaller2(int n)
{
    ONL_ALIGNED_FRAME();
    g_widgetMgr.m_w0F40.Func_CDDD0(true, n);
    g_screenFriends.HideDialog();
}
extern "C" __declspec(dllexport) int HarnessEntry(int index)
{
    int r = 0;
    g_screenFriends.SetRowIcon(index > 3, index);
    g_screenFriends.SetRowHeader(index, index + 1);
    g_screenFriends.SetRowLabel(index, index + 2);
    g_screenFriends.SetRowCount(index, index + 1, index + 3);
    AlignedCaller1();
    AlignedCaller2(index);
    g_screenFriends.ShowLobbyError(index);
    r += g_screenFriends.JoinEntry(index);
    return r;
}

// ---- 0x9D490's callees ----
int g_fe_463B70, g_fe_463B74;
bool g_titleKeySet;
void *volatile g_escapeJoin[] = { &g_titleKeySet, &g_fe_463B70, &g_fe_463B74 };
// 0xFD710 / 0xFD720 (netsession.cpp): taken by address only.
void NetSessionLobbyCallbackA(void *session) { g_onlSink[26] = (int)session; g_onlClob(); }
void NetSessionLobbyCallbackB(void *session) { g_onlSink[27] = (int)session; g_onlClob(); }
// 0x1BAD70: this=ECX (lobby client), request on the stack, ret 4; the request escapes.
static void *volatile g_onlReqEsc;
int CLobbyClient::Join(const SLobbyRequest *request)
{
    g_onlReqEsc = (void *)request;
    g_onlClob();
    return m_error;
}
typedef int (CLobbyClient::*PFN_OnlJoin)(const SLobbyRequest *);
PFN_OnlJoin volatile g_onlPinJoin = &CLobbyClient::Join;
// 0x1B7AB0 CNetSession::Func_1B7AB0: this=ECX, id on the stack (ret 4).
void CNetSession::Func_1B7AB0(int id)
{
    CONV_STACK(id);
    ((COnlPinned *)this)->Touch();
    g_onlSink[6] = id;
}
// 0x1B81B0 CNetSession::Func_1B81B0: this=ECX.
void CNetSession::Func_1B81B0() { ((COnlPinned *)this)->Touch(); g_onlSink[7] = 1; }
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
