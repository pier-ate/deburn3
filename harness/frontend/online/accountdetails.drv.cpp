// Harness driver for src/frontend/online/accountdetails.cpp.
#include "frontend/online/createaccount.h"
#include "frontend/menudesc.h"
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#define ONL_WIDGETMGR
#define ONL_CDDD0
#define ONL_WIDGETS
#define ONL_PROMPTTEXTS
#define ONL_ALIGNED_CALLEE
#define ONL_FAITHFUL_W                  // esc97: the game's classes (CCC90 not W, SetPromptTexts W)
#define ONL_ESCAPE_SCREEN_GLOBALS
#define ONL_POLL
#define ONL_CCC90
#define ONL_ERRORTEXT
#define ONL_REL_AB558
#include "online_standins.h"

void *(*g_onlineAlloc)(int size, int flags);
void (*g_onlineFree)(void *mem);
static void *volatile g_crtEsc[8];
extern "C" void ProtoHttpDestroy(ProtoHttpRefT *http) { g_crtEsc[0] = http; g_onlClob(); }
PIN_FUNC(ProtoHttpDestroy);

// g_menuFlow is a member of a bigger object in the game: raw storage.
extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
void *volatile g_eaEsc2[] = { g_menuFlowStorage, &g_frontEndShared.m_strings.m_next };
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX (second argument of a pinned __fastcall sink), size on the stack.
static void __fastcall EaUtf8Sink(int a, const char *src) { g_onlSink[24] += *src + a; }
PIN_FUNC(EaUtf8Sink);
#define UTF8_REAL_XMM_CLOBBER
#include "cg1/string/utf8_real.h"     // esc186: the real leaf body (was EaUtf8Sink + g_onlClob)
// 0xCD7F0: this=ECX (kept), calls out.
bool CB3OnScreenKeyboardComponent::Prepare() { ((COnlPinned *)this)->Touch(); g_onlSink[10] = 1; return true; }
static volatile float s_krItemTextCentreX[9]; extern const float krItemTextCentreX[9] = { s_krItemTextCentreX[0], s_krItemTextCentreX[1], s_krItemTextCentreX[2], s_krItemTextCentreX[3], s_krItemTextCentreX[4], s_krItemTextCentreX[5], s_krItemTextCentreX[6], s_krItemTextCentreX[7], s_krItemTextCentreX[8] };
void *volatile g_eaEsc[] = { (void *)krItemTextCentreX, &g_widgetMgr.m_onScreenKeyboard.Raw<const unsigned short *>(0x30D4), &g_widgetMgr.m_onScreenKeyboard.Raw<bool>(0x1C) };
#include "common/xmmparam.h"
static volatile float g_eaF[2];
// 0xEF600: this on the stack, scale=XMM5, item/on on the stack, ret 0xC (esc69: the only out-of-line form;
// the bool form is a forceinline forwarder in the header).
void CB3VOptionsSelectComponent::SetItem(int item, int on, float scale)
{
    CONV_STACK_THIS();
    CONV_STACK(item);
    CONV_STACK(on);
    g_eaF[0] = scale;
    XmmBusy5();
    g_eaF[1] = scale;
    g_onlSink[9] = item + on;
    g_onlClob();
}
// 0xEF170: this=ESI, header=EAX, centreX=XMM1, body on the stack (ret 4).
bool CB3VOptionsSelectComponent::OpenList(const SMenuHeader *header, float centreX, const COption *body)
{
    CONV_STACK(body);
    ONL_ALIGNED_FRAME();
    g_onlSink[3] = (int)header;
    g_onlSink[11] = header->numRows;
    g_eaF[0] = centreX;
    XmmBusy1();
    g_eaF[1] = centreX;
    g_onlSink[4] = (int)body + (int)this;
    g_onlClob();
    g_onlSink[5] = (int)this;
    return true;
}
// 0xF0D30 CB3VOptionsSelectComponent::SetItemEnabled: this=ESI, on=AL, item=EDI (both kept across calls).
void CB3VOptionsSelectComponent::SetItemEnabled(int item, bool on)
{
    char *p = (char *)this;
    g_onlSink[3] = on;
    g_onlClob();
    g_onlSink[4] = p[1] + p[2];
    g_onlClob();
    g_onlSink[5] = p[3] + item;
    g_onlClob();
    g_onlSink[6] = p[4] + item;
    CVec2 v(1.0f, 2.0f);
    g_onlAlignedPtr = &v;
}
extern "C" char *__cdecl strchr(const char *s, int c)
{
    g_onlEsc3[0] = (void *)s;
    g_onlClob();
    return (char *)s + c;
}
PIN_FUNC(strchr);
extern "C" int __cdecl _stricmp(const char *a, const char *b) { g_onlEsc3[1] = (void *)a; g_onlEsc3[2] = (void *)b; g_onlClob(); return *a - *b; }
PIN_FUNC(_stricmp);
void CB3CreateAccount1MenuPage::Release() {}
CB3CreateAccount1MenuPage g_screenForm;
CB3CreateAccount2MenuPage g_screenDob;
COption g_entries[4];

// The widget callees hold aligned locals: their callers keep the stack aligned (the dead push ecx
// slot): two aligned caller functions and an aligned HarnessEntry (wave3-frontend-2 rule 4).
void AlignedCaller1()
{
    ONL_ALIGNED_FRAME();
    g_screenDob.CheckEmail();
    g_screenDob.FinishEmail();
}
void AlignedCaller2(int n)
{
    ONL_ALIGNED_FRAME();
    g_widgetMgr.m_vOptionsSelect.SetItemEnabled(n, n > 2);
    g_screenDob.FinishEmail();
    g_screenDob.CheckEmail();
}
void StartEaTosDownload();
bool __stdcall EaFormShow(CB3CreateAccount1MenuPage *screen, bool flag);
bool __stdcall EaDobShow(CB3CreateAccount2MenuPage *screen);
extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    ONL_ALIGNED_FRAME();
    StartEaTosDownload();
    AlignedCaller1();
    AlignedCaller2(n);
}
extern "C" __declspec(dllexport) void HarnessEntry2(int n)
{
    CScreen *vs = &g_screenDob;
    vs->Update();                        // virtual: keeps the declared thiscall
    g_screenForm.CheckForm();
    g_screenForm.OnKeyboardCancel();
    g_screenDob.WrapMonth();           // this in ECX
    g_screenDob.WrapDay();             // this in EAX
    g_screenDob.OnKeyboardDone();
    g_screenForm.OnKeyboardDone();
    EaFormShow(&g_screenForm, n > 5);
    EaDobShow(&g_screenDob);
    g_entries[n & 3].InitYesNo(n, n > 1, (const bool *)(n * 3));
}
