// Harness driver for src/frontend/online/C_vt_003ABE74.cpp.
#include "frontend/online/screens_C_vt_003ABE74.h"
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#include "cg1/wstring.h"
CTextBank *g_textBank;
extern const int g_onlineRowTexts[]; const int g_onlineRowTexts[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
#define ONL_WIDGETMGR
#define ONL_LOBBY
#define ONL_FEFREE
#define ONL_ERRORTEXT
#define ONL_PROMPTTEXTS
#define ONL_CCC90
#define ONL_POLL
#define ONL_ALIGNED_CALLEE
#define ONL_FAITHFUL_W                  // esc97: the game's classes (CCC90 not W, SetPromptTexts W)
#define ONL_ESCAPE_SCREEN_GLOBALS
#define ONL_SETTEXT_CAD00
#define ONL_REL_AB5D8
#include "online_standins.h"
void *volatile g_escape4900[] = { &g_widgetMgr.m_w49D0.m_active, &g_widgetMgr.m_w4A10.m_active, &g_widgetMgr.m_w4A10.m_layer, &g_widgetMgr.m_w4A10.Raw<void *>(0x14) };
// 0xED140 CB3TableComponent::Func_ED140: this=ECX; calls out.
void CB3TableComponent::Func_ED140() { ((COnlPinned *)this)->Touch(); g_onlSink[8] = 1; }
// 0xEDD80 C_vt_003AB550::Release (called directly): this=ECX, calls out.
void C_vt_003AB550::Release() { ((COnlPinned *)this)->Touch(); g_onlSink[26] = 3; }
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell) { g_onlSink[1] = 11; }
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell) { g_onlSink[2] = 22; }

// CRT and library stand-ins: cdecl, outside LTCG, their pointer arguments escape.
static void *volatile g_crtEsc[8];
extern "C" void __cdecl qsort(void *base, unsigned n, unsigned size, int (__cdecl *cmp)(const void *, const void *))
{
    g_crtEsc[0] = base;
    g_onlSink[30] = n + size;
    g_onlSink[31] = cmp(base, (char *)base + size);
}
PIN_FUNC(qsort);
extern "C" int __cdecl _stricmp(const char *a, const char *b)
{
    g_crtEsc[1] = (void *)a;
    g_crtEsc[2] = (void *)b;
    g_onlClob();
    return *a - *b;
}
PIN_FUNC(_stricmp);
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
// 0x1BB370 CLobbyClient::ListGames: this=ECX, callback and user on the stack, ret 8.
int CLobbyClient::ListGames(void *callback, void *user)
{
    CONV_STACK(callback);
    CONV_STACK(user);
    ((COnlPinned *)this)->Touch();
    g_crtEsc[7] = callback;
    g_onlSink[29] = (int)user;
    return g_onlSink[30];
}

SOnlineServiceId g_lobbyServiceId = { 5, 6 };
void *volatile g_idEscape = &g_lobbyServiceId;     // address-taken in the game (recipe 7)
extern const char g_lobbyRequestData[]; const char g_lobbyRequestData[] = "x";
bool Func_FD710(void *, CNetSession *) { g_onlSink[3] = 1; return true; }          // 0x FD710 (address only)
bool NotifyLobbyEvent(int, CNetSession *) { g_onlSink[4] = 2; return true; }       // 0xFD720 (address only)
extern "C" char *__cdecl strncpy(char *dst, const char *src, size_t n)
{
    g_crtEsc[1] = dst;
    g_crtEsc[2] = (void *)src;
    g_onlSink[5] = (int)n;
    g_onlClob();
    return dst;
}
PIN_FUNC(strncpy);
// 0x1B7AB0 CNetSession::Func_1B7AB0: this=ECX, id on the stack (ret 4).
void CNetSession::Func_1B7AB0(int id)
{
    CONV_STACK(id);
    ((COnlPinned *)this)->Touch();
    g_onlSink[6] = id;
}
void COnlineScreen3ABE74::Slot1() {}
COnlineScreen3ABE74 g_screenBrowser;

// Callees holding an aligned local (CCC90, ED140...) make their callers keep the stack aligned
// (the dead push ecx slot); that needs at least two aligned caller functions.
void AlignedCaller1()
{
    ONL_ALIGNED_FRAME();
    FeSetPrompt(7, g_textBank->strings[1], 5, false);
    g_screenBrowser.ShowLobbyError(g_netSession.m_lobby.m_resultCount);
}
void AlignedCaller2(int n)
{
    ONL_ALIGNED_FRAME();
    g_widgetMgr.m_w0E70.Func_CCC90();
    FeSetPrompt(6, g_textBank->strings[2], 4, true);
    g_screenBrowser.ShowLobbyError(n);
}
static COnlineScreen3ABE74 *volatile g_joinScr = &g_screenBrowser;
__declspec(noinline) void PlainJoinCaller(int row)
{
    if (g_joinScr->ShowJoinProgress(row))
        g_onlSink[9] = 1;
}
extern "C" __declspec(dllexport) void HarnessEntry(int row, int a, int b)
{
    PlainJoinCaller(row);
    ONL_ALIGNED_FRAME();
    AlignedCaller1();
    AlignedCaller2(row);
    // The callbacks are passed to the lobby library as pointers.
    g_crtEsc[0] = (void *)OnlineListGames;
    g_crtEsc[1] = (void *)OnlineListAddId;
    g_crtEsc[2] = (void *)CompareGameEntries;
    // i5o: OnlineAddGame's address is NOT taken here: from this aligned frame it changes the callback's prologue
    // (all four pushes in front of the first test, 16 -> 123). OnlineListGames takes it in the source.
    if (g_screenBrowser.SelectRow(row))
        g_onlSink[7] = 1;
}
void OnlineInitTable(COnlineScreen3ABE74 *s);      // 0xAAD00 (s=EAX)
__declspec(noinline) void TableCaller() { OnlineInitTable(&g_screenBrowser); }
// 0xA9D10 is called from Slot0 (0xAA4D0, this pushed): a plain wrapper.
__declspec(noinline) void ResultsCaller() { if (g_screenBrowser.ShowResults()) g_onlSink[12] = 1; }
struct CFeSpriteSetup;
void JoinPanelCaller(CFeSpriteSetup *panel);        // C_vt_003ABE74.join.cpp
// 0xAA4D0 is a virtual slot: reached through the vtable, here by a qualified direct call.
__declspec(noinline) void Slot0Caller() { g_screenBrowser.COnlineScreen3ABE74::Slot0(); }
// 0xA9590 is called from a flow state that keeps the stack aligned (0x6F0E0).
__declspec(noinline) void AlignedActivate(int mode, void *filter)
{
    CONV_ALIGN_NEED();      // esc188: a double, not ONL_ALIGNED_FRAME's CVec2 (esc57: a CVec2 re-homes SetHelp's help=EBX below it)
    if (g_screenBrowser.Activate(mode, filter))
        g_onlSink[10] = 1;
}
extern "C" __declspec(dllexport) void HarnessEntry2(int row, int a, int b)
{
    AlignedActivate(a, (void *)b);
    if (g_screenBrowser.Activate(b, (void *)row))
        g_onlSink[11] = 2;
    TableCaller();
    ResultsCaller();
    Slot0Caller();
    JoinPanelCaller((CFeSpriteSetup *)&g_screenBrowser);
    g_screenBrowser.SetRowHeader(row, b);
    g_screenBrowser.SetRowLabel(row, a);
    g_screenBrowser.SetRowCount(a, b, row);
}
