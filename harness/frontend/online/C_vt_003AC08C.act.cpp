// Stand-ins for the callees of COnlineScreen3AC08C::Activate (0xA4900) and the 0xA4BC0 callback;
// conventions from convprobe on the original (shapes copied from C_vt_003ABF94.act.cpp and
// C_vt_003AC0C0.drv.cpp).
#include "core/inobject.h"
#include "frontend/online/screens_C_vt_003AC08C.h"
#include "frontend/widgetmgr.h"
#include "frontend/C_vt_003AB4C0.h"
#include "net/netsession_min.h"
#include "cg1/lobbyclient.h"
#include "cg1/unicode.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "core/vec4.h"

static void (*volatile g_a8Clob)();
static volatile int g_a8Sink[16];
static void *volatile g_a8Esc[8];
static CVec4 *volatile g_a8V16;
static CVec2 *volatile g_a8Aligned;
static volatile float g_a8SinkF;
// g_netSession (0x572980) as raw storage: CLobbyClient is polymorphic.
extern "C" char g_a8NetSessionStorage[0x30E00];
char g_a8NetSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_a8NetSessionStorage")
void *volatile g_a8NetEsc = &g_a8NetSessionStorage;
unsigned short *g_feTextHeap;
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
void *volatile g_a8Escape[] = { &g_feTextHeap, &g_fe_57BD1C, &g_fe_46889C };

// 0xC9240: this=ECX, style=EAX, text on the stack, ret 4.
bool CB3HeadingComponent::SetText(int style, const unsigned short *text)
{
    CONV_STACK(text);
    g_a8Sink[3] = style;
    g_a8Sink[4] = (int)this;
    g_a8Clob();
    g_a8Sink[5] = (int)text;
    return true;
}
// 0xB9620 Open: this and mode on the stack, ret 8.
bool CB3BackgroundComponent::Open(int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_a8Clob();
    m_style = (char)mode;
    return true;
}
// 0xD3AF0: this=EDI.
bool C_vt_003AB4A0::Refresh()
{
    volatile int *p = &g_a8Sink[g_a8Sink[6]];
    g_a8Clob();
    p[0] = (int)m_0c;
    g_a8Clob();
    p[1] = (int)m_10;
    return true;
}
// 0xC6690 CB3GlobeComponent::Show: this=ESI (kept).
bool CB3GlobeComponent::Show()
{
    char *p = (char *)this;
    g_a8Clob();
    g_a8Sink[7] = p[8];
    g_a8Sink[8] = p[9];
    return true;
}
// 0xD4700: this, a, b on the stack, c in EDX, ret 0xC.
void __fastcall A8Fast(int a, int b) { g_a8Sink[9] = a + b; g_a8Clob(); }
PIN_FUNC(A8Fast);
bool CB3PromptsComponent::Func_D4700(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK_THIS();
    CONV_STACK(ab);
    CVec4 v16;
    v16.v = _mm_setzero_ps();
    g_a8V16 = &v16;
    A8Fast(0, c);
    g_a8Sink[10] = a + b + m_data[0];
    return true;
}
// 0xCA090 CB3HelpBarComponent::SetHelp: this=EAX, help=EBX, width=XMM0, list and b on the stack.
bool CB3HelpBarComponent::SetHelp(const CFeHelpText *help, float width, CFeListPos *list, bool b)
{
    CONV_STACK(list);
    CONV_STACK(b);
    g_a8SinkF = width;                  // stored first: width stays in XMM0
    CVec2 v(1.0f, 2.0f);
    g_a8Aligned = &v;
    g_a8Sink[12] = (int)this + m_layer;
    int x = g_a8Sink[13] + 1;
    int y = g_a8Sink[13] + 2;
    g_a8Clob();
    g_a8Sink[14] = x + (int)list + b;
    g_a8Sink[15] = y + (int)help->text;
    g_a8Clob();
    g_a8Sink[0] = x + y + (int)help;
    return true;
}
// 0xE2D80 CB3ScrollVSelectComponent::Setup: this=ESI (kept), list=ECX, items=EDX; `and esp,-16` frame.
void __fastcall A8Fast2(int a, int b) { g_a8Sink[1] = a + b; g_a8Clob(); }
PIN_FUNC(A8Fast2);
bool CB3ScrollVSelectComponent::Setup(CFeListPos *list, CMenuItem *items)
{
    CVec4 v16;
    v16.v = _mm_setzero_ps();
    g_a8V16 = &v16;
    A8Fast2((int)list, (int)items);
    char *p = (char *)this;
    g_a8Sink[2] = p[8];
    g_a8Sink[3] = p[9];
    return true;                        // w52g: the game returns true (mov al,1)
}
// 0x1BC090 CLobbyClient::ListBuddies: this=ECX, cb and ctx on the stack, ret 8 (virtual slot 37).
void CLobbyClient::ListBuddies(BuddyListCb cb, void *ctx)
{
    CONV_STACK(cb);
    CONV_STACK(ctx);
    ALIGN_NEED();
    g_a8Esc[0] = (void *)cb;
    g_a8Esc[1] = ctx;
    g_a8Clob();
    // esc363: storing this here gives the game's this=ECX (SAME) but 0xA4CB0 stays 198 (neutral): not kept.
}
// Virtual in the game (slot 37): address-taken, so it keeps the declared thiscall and callers load ECX.
typedef void (CLobbyClient::*ListBuddiesFn)(CLobbyClient::BuddyListCb, void *);
PIN_METHOD(CLobbyClient, ListBuddies, ListBuddiesFn);
// 0x1BC150 CLobbyClient::SelectRoom: this=ECX, id on the stack, ret 4.
int CLobbyClient::SelectRoom(int id)
{
    CONV_STACK(id);
    ALIGN_NEED();
    g_a8Sink[4] = id;
    g_a8Sink[5] <<= (int)this;          // this=ECX (read, so the caller sets it up)
    g_a8Clob();
    return g_a8Sink[5];
}
// 0x1BD550 CLobbyClient::LeaveGame: this=ESI (kept), calls out.
int CLobbyClient::LeaveGame()
{
    g_a8Clob();
    g_a8Sink[6] = m_error;
    return m_busy;
}
// 0x1B7CC0 CNetSession::Func_1B7CC0: this=ESI (kept), calls out.
void CNetSession::Func_1B7CC0()
{
    g_a8Clob();
    g_a8Sink[7] = m_numPlayers;
    g_a8Sink[8] = m_localPlayerId;
}
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX, size on the stack.
static void __fastcall U8Sink(int a, int b) { g_a8Sink[10] = a + b; g_a8Clob(); }
PIN_FUNC(U8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    ALIGN_NEED();
    CONV_STACK(size);
    g_a8Esc[3] = dst;
    g_a8Esc[2] = (void *)src;
    g_a8Sink[9] = size;
    U8Sink(size, (int)src);
}
