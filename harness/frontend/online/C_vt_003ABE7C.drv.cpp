// Harness driver for src/frontend/online/C_vt_003ABE7C.cpp.
#include "frontend/online/screens_C_vt_003ABE7C.h"
#include "common/pin.h"                // ASM_OPAQUE (esc41, R6d)
#define FE_DEFINE_SCREEN_GLOBALS
#define FE_STANDIN_FADE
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
#define ONL_FAITHFUL_W                  // esc97: the game's classes (CCC90 not W, SetPromptTexts W)
#define ONL_POLL
#define ONL_SETTEXT_CAD00
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"

// The colours sit inside the front-end object at 0x557880, whose address escapes (recipe 7).
void *volatile g_escapeColours[] = { &g_feFade, &g_feColourHighlight };
extern const int g_onlineRowTexts2[]; const int g_onlineRowTexts2[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
extern const int g_onlineColCaptions[]; const int g_onlineColCaptions[5] = { 0xF90, 0x38B, 0x38C, 0x38E, 0x38F };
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
#define UTF8_REAL_XMM_CLOBBER
#include "cg1/string/utf8_real.h"     // esc186: the real leaf body (was Utf8Sink + g_onlClob)
// Layout constants UpdateList (0x9CB60) reads from .data (dynamic initialisers so LTCG cannot fold them).
static volatile int g_ulDyn = 1;
float g_fe_56EA80 = (float)g_ulDyn, g_fe_56EA4C = (float)g_ulDyn + 1.0f, g_fe_56EAB4 = (float)g_ulDyn + 2.0f, g_fe_56EB0C = (float)g_ulDyn + 3.0f;
CVec2 g_fe_56EA90(g_ulDyn + 4.0f, g_ulDyn + 5.0f);
float g_fe_56EACC = (float)g_ulDyn + 6.0f;
CVec2 g_feJoinListPivot(0.5f, g_ulDyn + 7.0f);
// 0x1B35F0 LobbyRequestGetId: DirtySock code, built without /GL: see C_vt_003ABE7C.sprintf.nogl.cpp (i8o).
void *volatile g_escape4900[] = { &g_widgetMgr.m_w49D0.m_active, &g_widgetMgr.m_w4A10.m_active, &g_widgetMgr.m_w4A10.m_layer, &g_widgetMgr.m_w4A10.Raw<void *>(0x14) };
void CB3TableComponent::Func_ED140() { ((COnlPinned *)this)->Touch(); g_onlSink[8] = 1; }
void C_vt_003AB5D8::Release() { ((COnlPinned *)this)->Touch(); g_onlSink[9] = 1; }
void DrawFeIcon(CVec2 *pos, const CVec2 *size, int a, int b, CFeIconRow *row) { ASM_OPAQUE(); g_onlSink[1] = 11; }
void FeDrawIconTextAt(CVec2 *out, int unused, CFeIconData *data) { g_onlSink[2] = 22; }
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell) { g_onlSink[4] = 33; }
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell) { g_onlSink[5] = 44; }
void COnlineScreen3ABE7C::Slot1() {}
COnlineScreen3ABE7C g_screenFriends;
// 0x9D580 is reached through the vtable only (this=ECX): a plain noinline caller, no aligned frame.
__declspec(noinline) void Slot0Caller() { g_screenFriends.COnlineScreen3ABE7C::Slot0(); }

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
void *volatile g_pinListCb;
extern "C" __declspec(dllexport) int HarnessEntry(int index)
{
    g_pinListCb = (void *)&OnlineListGameCb;
    int r = 0;
    g_screenFriends.SetRowIcon(index > 3, index);
    g_screenFriends.SetRowHeader(index, index + 1);
    g_screenFriends.SetRowLabel(index, index + 2);
    g_screenFriends.SetRowCount(index, index + 1, index + 3);
    AlignedCaller1();
    AlignedCaller2(index);
    g_screenFriends.ShowLobbyError(index);
    r += g_screenFriends.JoinEntry(index);
    g_screenFriends.Func_9E880();
    r += g_screenFriends.UpdateList();          // 0x9D5B6: push this; call
    r +=g_screenFriends.Func_9C360((const char *)&g_screenFriends, index, (const char *)&g_feFade, index + 4);
    g_screenFriends.Func_9E160();
    Slot0Caller();
    return r;
}

// ---- 0x9D490's callees ----
int g_fe_463B70, g_fe_463B74;
bool g_titleKeySet;
void *volatile g_escapeJoin[] = { &g_fe_4D617E /* i8o: the game reads it again after each call */, &g_titleKeySet, &g_fe_463B70, &g_fe_463B74 };
// 0xFD710 / 0xFD720 (netsession.cpp): taken by address only.
void NetSessionLobbyCallbackA(void *session) { g_onlSink[26] = (int)session; g_onlClob(); }
void NetSessionLobbyCallbackB(void *session) { g_onlSink[27] = (int)session; g_onlClob(); }
// 0x1BAD70: this=ECX (lobby client), request on the stack, ret 4. The game's body only reads the request (k2o:
// a stand-in that keeps the pointer puts Slot0's store of request.b one row early).
int CLobbyClient::Join(const SLobbyRequest *request)
{
    g_onlSink[30] = request->a + request->b + request->c + request->slot + (int)request->name + (int)request->password +
                    (int)request->callbackA + (int)request->userA + (int)request->callbackB + (int)request->userB;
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
// esc410: the game's body is a leaf that writes through this with EAX/EDX only (ECX survives the call: the
// caller's `mov edi,ecx` after it), so the stand-in is a register-only leaf loop over the message entries.
void CNetSession::Func_1B81B0()
{
    int *p = (int *)this;
    p[0xC8] = 0;
    for (int i = 0; i < 32; i++)
        p[0x2A + i * 5] = p[0x21] * i + p[0x26];
}
typedef void (CNetSession::*NetSession1B81B0Fn)();
PIN_METHOD(CNetSession, Func_1B81B0, NetSession1B81B0Fn);   // keeps this=ECX (the body alone picks EAX/EDX)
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

// ---- 0x9E880's callees ----
CVec2 g_feJoinTextPos, g_feJoinTextPivot, g_feJoinAnchor, g_feJoinSize, g_feJoinPivot;
float g_feJoinUnused;
void *volatile g_escapeJoinVecs[] = { &g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4), &g_feJoinTextPos, &g_feJoinTextPivot, &g_feJoinAnchor,
                                      &g_feJoinSize, &g_feJoinPivot, &g_feJoinUnused };
// 0x1B2B90 UnicodeToUtf8: src=EAX, dst=ECX, size on the stack.
#include "cg1/string/utf16to8_real.h"     // esc186: the real leaf body (was g_onlClob)
// 0x62B00 FormatWithText: text=EAX, fmt=ECX, dst on the stack (cdecl).
struct CUniText
{
    const UTF16 *text;
    CUniText(const UTF16 *t) { text = t; }
};
void FormatWithText(UTF16 *dst, const UTF16 *fmt, const CUniText &text)
{
    CONV_STACK(dst);
    g_crtEsc[7] = (void *)&text;
    g_onlSink[21] = (int)fmt;
    g_onlClob();
    g_onlSink[21] += (int)dst;
}
void C_vt_003AB590::Release() { ((COnlPinned *)this)->Touch(); g_onlSink[10] = 3; }
void C_vt_003AB550::Release() { ((COnlPinned *)this)->Touch(); g_onlSink[11] = 4; }
// 0xEDA80 C_vt_003AB550::Func_EDA80: this=EDI, flags=EAX, the rest on the stack (ret 0x2C).
bool C_vt_003AB550::Func_EDA80(int flags, const CVec2 *textPos, const CVec2 *textPivot,
                               const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int text,
                               float height, bool mode, float unused, int a9, int a10)
{
    CONV_STACK(textPos); CONV_STACK(textPivot); CONV_STACK(anchor); CONV_STACK(pivot); CONV_STACK(size);
    CONV_STACK(text); CONV_STACK(height); CONV_STACK(mode); CONV_STACK(unused); CONV_STACK(a9); CONV_STACK(a10);
    char *p = (char *)this;
    g_onlSink[22] = flags;
    g_onlClob();
    for (int i = 0; i < 4; i++) {
        g_onlClob();
        g_onlSink[23] += p[i];
    }
    g_onlSink[22] = (int)textPos + (int)textPivot + (int)anchor + (int)pivot + (int)size + text + mode + a9 + a10 + (int)height + (int)unused;
    return p[5] != 0;
}

int g_fe_557740[4];
struct CTexture *g_feArrowTexture[32];
CVec4 g_feTextColour;
CFont *g_fontSmall;
void *volatile g_escapeBars[] = { g_fe_557740, g_feArrowTexture, &g_fontSmall, &g_feTextColour };
