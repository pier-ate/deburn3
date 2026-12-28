// EA online library stand-ins (non-LTCG, cdecl, pointer arguments escape) for CB3OnlineNewsMenuPageStorage.
#include "cg1/lobbyclient.h"
#include "common/pin.h"
static void (*volatile g_tosLib)(int);
static void *volatile g_tosEsc[4];
static volatile int g_tosSink[4];
extern "C" {
ProtoHttpRefT *ProtoHttpCreate(int size) { g_tosLib(size); return (ProtoHttpRefT *)g_tosEsc[0]; }
int ProtoHttpRequest(ProtoHttpRefT *h, const char *url, int mode) { g_tosEsc[1] = (void *)url; g_tosEsc[2] = h; g_tosLib(mode); return 0; }
void ProtoHttpDestroy(ProtoHttpRefT *h) { g_tosEsc[2] = h; g_tosLib(1); }
}
PIN_FUNC(ProtoHttpCreate);
PIN_FUNC(ProtoHttpRequest);
PIN_FUNC(ProtoHttpDestroy);

#include "common/conv.h"
// 0x1BA710 CLobbyClient::GetConfigUrl: this=ESI (kept), buf and size on the stack, ret 8; calls out.
void CLobbyClient::GetConfigUrl(char *buf, int size)
{
    CONV_STACK(buf);
    CONV_STACK(size);
    char *p = (char *)this;
    g_tosLib(1);
    g_tosSink[0] = p[8];
    g_tosSink[1] = p[9];
    g_tosEsc[3] = buf;
    g_tosSink[2] = size;
}

#include "frontend/online/onlinescreens.h"
#include <math.h>
// 0xD0150 CB3PageTextComponent::Setup: this=EDI (kept), pos=EBX, size/text/mode on the stack, ret 0xC.
bool CB3PageTextComponent::Setup(const CVec2f *pos, const CVec2f *size, const unsigned short *text, int mode)
{
    CONV_STACK(size);
    CONV_STACK(text);
    CONV_STACK(mode);
    CONV_ALIGN_NEED();                  // esc188: 0xD0150 has an 8-aligned EBP frame in the game
    char *p = (char *)this;
    int k = g_tosSink[6];               // esc188: a busier local takes ESI, so this=EDI and pos=EBX (game)
    g_tosLib(4);
    g_tosSink[0] = (int)pos->x + k;
    g_tosLib(5);
    g_tosSink[1] = (int)pos->y + k;
    g_tosSink[2] = p[8] + p[9] + p[10] + k;
    g_tosSink[7] = k * k;
    g_tosEsc[3] = (void *)size;
    g_tosEsc[3] = (void *)text;
    g_tosSink[3] = mode;
    return true;
}

// 0xE2880 CB3ScrollBarComponent::Init: this and anchor on the stack, list=EAX, pivot=ECX, height=XMM0, ret 8.
bool CB3ScrollBarComponent::Init(const CVec2 *anchor, const CVec2 *pivot, const CFeListPos *list, float height)
{
    CONV_STACK_THIS();
    CONV_STACK(anchor);
    CONV_ALIGN_NEED();                      // esc188: 0xE2880 realigns in the game (alignscan: W for 0xA66A0)
    g_tosSink[8] = (int)(height + 1.0f);    // esc188: terms.stubs.cpp's form (height used before the call: XMM0)
    g_tosEsc[2] = (void *)list;
    g_tosEsc[3] = (void *)pivot;
    g_tosSink[0] = list->pos;
    g_tosSink[1] = (int)pivot->x;
    g_tosLib(6);
    g_tosSink[2] = (int)anchor->x;
    return true;
}

// CRT ceil (0x243373, not LTCG): standard convention, kept by taking its address.
static volatile double g_tosCeil;
extern "C" double __cdecl ceil(double x) { g_tosCeil = x; g_tosLib(7); return g_tosCeil; }
void *volatile g_tosPinCeil = (void *)(double (__cdecl *)(double))&ceil;
