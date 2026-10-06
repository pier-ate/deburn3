// Harness driver for src/frontend/widgets/C_vt_003AB540.cpp.
#include "frontend/C_vt_003AB540.h"
#define FE_W3B_SET
#include "frontend/widgets/widget_standins.h"

void C_vt_003AB540::Slot0(int arg) {}
C_vt_003AB540 g_w540;

#include "cg1/fenode.h"
#include "render/eatrax.h"
#include "common/xmmparam.h"
CFont *g_fontSmall;
void *volatile g_escapeFont540[] = { &g_fontSmall };
// 0x1C0F50 HudFontTextWidth: font=EDI, text=EDX, XMM0 (the real body, as in C_vt_003AB5A8.drv.cpp).
__declspec(noinline) float HudFontTextWidth(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}
// 0x1C1060 FeWrapLine: cursor=ECX, text=EDX, font=EDI, scale=XMM3, next and flag on the stack (ret 8).
static volatile int g_wrapSink540[8];
static void (*volatile g_fpWrap540)();
static __declspec(noinline) void __fastcall WrapSink540(int a, int b) { g_wrapSink540[0] = a; g_wrapSink540[1] = b; }
void *volatile g_wrapSinkPin540[] = { (void *)&WrapSink540 };
static float g_tcF540, g_tcF2540;
float __stdcall FeWrapLine(const unsigned short **cursor, const unsigned short *text, CFont *font, float scale,
                          const unsigned short **next, bool flag)
{
    CONV_STACK(next);
    CONV_STACK(flag);
    WrapSink540((int)cursor, (int)text);
    int t = g_wrapSink540[6];
    g_tcF540 = scale;
    XmmBusy3();
    g_tcF2540 = scale;
    WrapSink540(t, 3);
    g_wrapSink540[3] = (int)font;
    g_wrapSink540[4] = (int)font + t;
    g_wrapSink540[7] = t;
    g_wrapSink540[6] = t + 1;
    *next = (const unsigned short *)g_wrapSink540[5];
    return g_tcF2540;
}

extern unsigned short *g_feTextHeap;
unsigned short *g_feTextHeap;
void *volatile g_escapeHeap540[] = { &g_feTextHeap };
// 0xC1BD0 (this=EAX, mode on the stack, ret 4): an aligned (`and esp,-16`) frame in the game.
static CVec4 *volatile g_c1bdAligned;
static void (*volatile g_c1bdClob)();
void C_vt_003AB540::Func_C1BD0(int mode)
{
    CONV_STACK(mode);
    m_active = true;
    CVec4 v; v.x = (float)mode;
    g_c1bdAligned = &v;
    g_c1bdClob();
}

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w)
{
    w->Release();
    g_w540.Func_C21F0(9);
}
extern "C" __declspec(dllexport) void HarnessEntry2(C_vt_003AB540 *w, int mode)
{
    w->Func_C1970(mode);
}
