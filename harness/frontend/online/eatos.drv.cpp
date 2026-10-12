// Harness driver for src/frontend/online/eatos.cpp.
#include "frontend/online/screens_eatos.h"
#include "frontend/menudesc.h"
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
CTextBank *g_textBank;
#define ONL_WIDGETMGR
#define ONL_CDDD0
#define ONL_WIDGETS
#define ONL_PROMPTTEXTS
#define ONL_ALIGNED_CALLEE
#define ONL_ESCAPE_SCREEN_GLOBALS
#define ONL_POLL
#define ONL_CCC90
#define ONL_ERRORTEXT
#define ONL_REL_AB558
#include "online_standins.h"

extern const unsigned g_eaMonthDays[13];
const unsigned g_eaMonthDays[13] = { 118, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
void *g_fe_57C1C4;
ProtoHttpRefT *g_fe_57C1B8;
void *(*g_onlineAlloc)(int size, int flags);
void (*g_onlineFree)(void *mem);
static void *volatile g_crtEsc[8];
extern "C" void ProtoHttpDestroy(ProtoHttpRefT *http) { g_crtEsc[0] = http; g_onlClob(); }
PIN_FUNC(ProtoHttpDestroy);

// g_menuFlow is a member of a bigger object in the game: raw storage.
extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
unsigned short *g_feTextHeap;
void *volatile g_eaEsc2[] = { g_menuFlowStorage, &g_feTextHeap };
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX (second argument of a pinned __fastcall sink), size on the stack.
static void __fastcall EaUtf8Sink(int a, const char *src) { g_onlSink[24] += *src + a; }
PIN_FUNC(EaUtf8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_onlEsc3[3] = dst;
    EaUtf8Sink(1, src);
    g_onlClob();
    g_onlSink[24] += size;
}
// 0xCD7F0: this=ECX (kept), calls out.
bool C_vt_003AB5A8::Func_CD7F0() { ((COnlPinned *)this)->Touch(); g_onlSink[10] = 1; return true; }
bool g_fe_550E8C;
const unsigned short *g_fe_553F44;
float g_fe_572104[16];
void *volatile g_eaEsc[] = { g_fe_572104, &g_fe_553F44, &g_fe_550E8C };
#include "common/xmmparam.h"
static volatile float g_eaF[2];
// 0xEF600: this on the stack, scale=XMM5, item/on on the stack, ret 0xC.
void C_vt_003AB4C8::SetItem(int item, bool on, float scale)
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
// 0xEF600, the int overload (the form passes a computed 0/1 dword).
void C_vt_003AB4C8::SetItem(int item, int on, float scale)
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
void C_vt_003AB4C8::Func_EF170(const SMenuHeader *header, float centreX, const SMenuBody *body)
{
    CONV_STACK(body);
    ONL_ALIGNED_FRAME();
    g_onlSink[3] = (int)header;
    g_onlSink[11] = header->columns;
    g_eaF[0] = centreX;
    XmmBusy1();
    g_eaF[1] = centreX;
    g_onlSink[4] = (int)body + (int)this;
    g_onlClob();
    g_onlSink[5] = (int)this;
}
// 0xF0D30 C_vt_003AB4C8::SetItemEnabled: this=ESI, on=AL, item=EDI (both kept across calls).
void C_vt_003AB4C8::SetItemEnabled(bool on, int item)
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
void COnlineScreen3AC02C::Slot1() {}
COnlineScreen3AC02C g_screenForm;
COnlineScreen3ABF3C g_screenDob;
SEaEntry g_entries[4];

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
    g_widgetMgr.m_w0B9C.SetItemEnabled(n > 2, n);
    g_screenDob.FinishEmail();
    g_screenDob.CheckEmail();
}
void StartEaTosDownload();
bool __stdcall EaFormShow(COnlineScreen3AC02C *screen, bool flag);
bool __stdcall EaDobShow(COnlineScreen3ABF3C *screen);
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
    vs->Slot0();                        // virtual: keeps the declared thiscall
    g_screenForm.CheckForm();
    g_screenForm.FinishForm();
    g_screenDob.ClampMonth();           // this in ECX
    g_screenDob.ClampDay();             // this in EAX
    g_screenDob.Func_90C50();
    g_screenForm.Func_8E8D0();
    EaFormShow(&g_screenForm, n > 5);
    EaDobShow(&g_screenDob);
    g_entries[n & 3].Init(n, (char)n, n * 3);
}
