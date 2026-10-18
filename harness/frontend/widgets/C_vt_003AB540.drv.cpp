// Harness driver for src/frontend/widgets/C_vt_003AB540.cpp.
#include "frontend/C_vt_003AB540.h"
#define FE_W3B_SET
#include "frontend/widgets/widget_standins.h"

void CB3ChatDisplayComponent::Slot0(int arg) {}
CB3ChatDisplayComponent g_w540;

#include "cg1/fenode.h"
#include "render/eatrax.h"
#include "common/xmmparam.h"
#include "common/align.h"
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
// 0xC1BD0 is the real function now (src); its callees:
#include "frontend/screenmgr.h"
CFeFade g_feFade;                       // 0x00557880
void *volatile g_escapeFade540[] = { &g_feFade };
static void (*volatile g_cbClob540)();
// 0x1C3750 / 0x1C4750: draw callbacks, only their addresses are stored.
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell) { g_cbClob540(); }
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell) { g_cbClob540(); }

#include "common/align.h"
#include "core/conv.h"
#include "cg1/unicode.h"
static void (*volatile g_clob540)();
static void *volatile g_esc540[4];
// 0x1C4A60 (sprite=ESI, 8-aligned frame), 0x1B2C60 Utf8ToUnicode (dst=EAX, src=EDX, size on the stack).
void FeSpriteFunc_1C4A60(CFeSpriteDef *spr) { ALIGN_NEED(); g_clob540(); spr->m_28 = 0; g_clob540(); spr->m_2C = 0; }
static void __fastcall U8Sink540(int a, const char *src) { g_wrapSink540[2] += *src + a; }
void *volatile g_u8Pin540 = (void *)&U8Sink540;
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_esc540[0] = dst;
    U8Sink540(1, src);
    g_clob540();
    g_wrapSink540[2] += size;
}
extern "C" __declspec(dllexport) void HarnessEntry3(CB3ChatDisplayComponent *w, const unsigned short *text, const char *tag)
{
    w->Func_C1ED0(text, tag);
}
extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w)
{
    w->Release();
    g_w540.Func_C21F0(9);
}
extern "C" __declspec(dllexport) void HarnessEntry2(CB3ChatDisplayComponent *w, int mode)
{
    w->Func_C1970(mode);
}

// p389_fron: globals and callees of 0xC1630.
CVec2 g_fe_406C60[4], g_fe_406C90[4], g_fe_406CB0[4], g_fe_406C80, g_fe_4A3270, g_fe_406C88;
float g_fe_5701F0, g_fe_5701FC;
CVec4 g_feListColour, g_feWhite;
void *volatile g_escape540b[] = { g_fe_406C90, g_fe_406CB0, &g_fe_4A3270, &g_fe_5701F0, &g_fe_5701FC, &g_feListColour };
// 0x1C32C0: this on the stack, size=EAX, pivot=ECX, then data, anchor, colour on the stack (ret 0x10).
void CFeSpriteDef::SetupAnchoredRect(const void *data, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot, const CVec2 *size)
{
    CONV_STACK_THIS();
    CONV_STACK(data);
    CONV_STACK(anchor);
    CONV_STACK(colour);
    g_feSink[3] = (int)size;
    g_feSink[4] = (int)pivot;
    ALIGN_NEED();
    g_feSink[6] = (int)data;
    g_feSink[7] = (int)anchor;
    g_feSink[8] = (int)colour;
    g_feSink[9] = (int)this;
    g_feClob();
}
// 0xFAD30 CFeSpriteSetup::SetupPanelEx: the real body.
#include "../../../src/net/net_004.cpp"
#include "common/pin.h"
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_feSink[10] = (int)spr + (int)ctx; }
