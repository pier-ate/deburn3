// HARNESS-LINK: /FORCE:UNRESOLVED
#include "common/pin.h"
// Harness driver for src/frontend/widgets/C_vt_003AB5A8.cpp.
#include "frontend/C_vt_003AB5A8.h"
#define FE_W3B_SET
#define FE_R2D6_REAL                    // esc691: CFeTexDict::Free from the real render2d_006.cpp (C_vt_003AB5A8.r2d6.cpp)
#include "frontend/widgets/widget_standins.h"
#include "cg1/unicode.h"
#include "common/align.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#define FE_WIDGETMGR_STORAGE

bool g_fe_411C18;
void *volatile g_escape5A8 = &g_fe_411C18;
CB3OnScreenKeyboardComponent g_w5A8;

// 0x3973C4: the page ids (read-only data of another TU).
// Dynamically initialised so that LTCG cannot fold the values into the callers.
static volatile int g_pageSeed = 1;
const CFeIdPair g_fePageIds[] = { {g_pageSeed, 1}, {2 * g_pageSeed, 1}, {3 * g_pageSeed, 1}, {4 * g_pageSeed, 1}, {3, 9}, {4 * g_pageSeed, 2}, {4 * g_pageSeed, 8} };

// p389_fron: 0xCED80 is decompiled (src); the text bank it reads.
#include "core/textbank.h"
CTextBank *g_textBank;
void *volatile g_escapeTextBank[] = { &g_textBank };

// 0xCF0D0 (this=ESI, flag=AL, type/index on the stack, ret 8) is decompiled in src (match_m11);
// its colours (globals of other TUs).
CVec4 g_feKeyHighlight;                 // 0x407930
CFeFade g_feFade;                       // 0x557880
CVec4 g_feColourSelected;               // 0x557890
void *volatile g_escapeCF0D0[] = { &g_feFade, &g_feColourSelected };   // esc284: g_feKeyHighlight unescaped (game W0 A0)

// 0x4D6188 / 0x570E18 (globals of other TUs); 0x1C0F50 HudFontTextWidth: font=EDI, text=EDX, XMM0.
#include "cg1/fenode.h"
#include "render/eatrax.h"
#include "net/netsession_min.h"
CFont *g_fontSmall;
float g_feTextRightEdge;
extern "C" char g_menuFlowStorage[0x970];         // g_menuFlow: m_current 0x567174, m_context 0x567178 (0xCFA90)
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_feTextRightEdge
void *volatile g_escapeFont[] = { &g_fontSmall, g_menuFlowStorage };
// A leaf that keeps XMM2 (the real shape, as in widgets_007.drv.cpp).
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

// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX, size on the stack, caller-pop.
static volatile int g_u8Sink;
static void __fastcall Utf8Sink(int a, const char *src) { g_u8Sink += *src + a; }
PIN_FUNC(Utf8Sink);
static UTF16 *volatile g_u8Dst;
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_u8Dst = dst;
    g_u8Sink += *src;
    Utf8Sink(1, src);
    g_feClob();
    g_u8Sink += size;
}

// Globals of other TUs.
extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }
void *g_feCurrentScreen;
int g_feScreenPhase;
#include "frontend/fedraw.h"
void DrawFeIcon(CVec2 *pos, const CVec2 *size, int a, int b, CFeIconRow *row) { ASM_OPAQUE();   /* esc35: original is opaque (asm, tools/standinaudit.py) */ g_feSink[27] = a + b; }
void *volatile g_escapeMore[] = { &g_feCurrentScreen, &g_feScreenPhase, &g_widgetMgrStorage, &g_screenMgrStorage };

// 0x1C32C0: this on the stack, size=EAX, pivot=ECX, then data, anchor, colour on the stack (ret 0x10).
void CFeSpriteDef::SetupAnchoredRect(const void *data, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot, const CVec2 *size)
{
    CONV_STACK_THIS();
    CONV_STACK(data);
    CONV_STACK(anchor);
    CONV_STACK(colour);
    g_feSink[3] = (int)size;
    g_feSink[4] = (int)pivot;
    CVec2 al(1.0f, 2.0f);
    g_feSink[5] = (int)&al;
    g_feSink[6] = (int)data;
    g_feSink[7] = (int)anchor;
    g_feSink[8] = (int)colour;
    g_feSink[9] = (int)this;
    g_feClob();
}
// 0xFAD30 CFeSpriteSetup::SetupPanelEx: the real body.
#include "../../../src/net/net_004.cpp"
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_feSink[10] = (int)spr + (int)ctx; }
// 0x1C4A60 (sprite=ESI, caller-pop; 8-aligned frame).
void FeSpriteFunc_1C4A60(CFeSpriteDef *spr)
{ ASM_OPAQUE();   /* esc35: original is opaque (asm, tools/standinaudit.py) */
    ALIGN_NEED();
    g_feClob();
    spr->m_28 = 0;
    g_feClob();
    spr->m_2C = 0;
}
// 0xD4700: this, a, b on the stack, c=EDX, ret 0xC; 0xD5AD0 Release (this=ECX).
void __fastcall FeD4700Sink(int a, int b) { g_feSink[22] = a + b; g_feClob(); }
PIN_FUNC(FeD4700Sink);
bool CB3PromptsComponent::Func_D4700(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK_THIS(); CONV_STACK(ab);
    FeD4700Sink(0, c);
    g_feSink[23] = a + b + (int)this;
    return true;
}
struct CFePinned { void Touch(); };
void CFePinned::Touch() { g_feSink[24] = (int)this; g_feClob(); }
typedef void (CFePinned::*PFN_FeTouch)();
PFN_FeTouch volatile g_fePinTouch = &CFePinned::Touch;
void CB3PromptsComponent::Release() { ((CFePinned *)this)->Touch(); g_feSink[25] = 1; }
void CB3PromptsComponent::Slot0(int arg) { g_feSink[26] = arg; }
CVec2 *volatile g_scaleArg;
// 0x1C4510 DrawFeIconAnchored: icon=EAX, xf=ECX, pos and size on the stack, caller-pop; realigns to 16.
void DrawFeIconAnchored(const CFeIconXform *xf, const CFeImageBox *icon, const CVec2 *pos, const CVec2 *size)
{ ASM_OPAQUE();  /* esc35: original is opaque (asm, tools/standinaudit.py) */
    CONV_STACK(pos);
    CONV_STACK(size);
    g_feSink[28] = (int)icon;
    CVec4 v; v.x = xf->scale.x * pos->x;
    static CVec4 *volatile keep; keep = &v;
    g_feClob();
    g_feSink[30] = (int)pos + (int)size;
}
// 0x1C7C90 Draw2DStrip: pts=EAX, colour=ECX, origin and count on the stack, caller-pop; 8-aligned frame.
// esc100: the game's order (pts stored first = EAX, colour pinned to ECX by a shift count).
int g_flatColourShift;
// esc676: Draw2DStrip = the real render2d_006.cpp body (r2d6 case file).
CVec4 g_fe_4A33A0;
void *volatile g_escape4A33 = &g_fe_4A33A0;
#include "frontend/fetextrecord.h"
struct CFeStyledCell;
extern const char g_feKbCursor[];
extern const char g_feKbCursor[] = "|";         // 0x003AC6C8
void FeKeyCellMeasure(CVec2 *out, int arg, void *data);
void FeKeyCellDraw(CVec2 *pos, CVec2 *size, int arg, CFeIconXform *xf, void *data);
// 0x1C3750 DrawFeCellFitB: cdecl, five stack args; realigns to 16.
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell)
{ ASM_OPAQUE();
    CONV_STACK(pos); CONV_STACK(limit); CONV_STACK(buf); CONV_STACK(xf); CONV_STACK(cell);
    CVec4 v; v.x = 1.0f;
    static CVec4 *volatile keep; keep = &v;
    g_feSink[11] = (int)pos + (int)limit + (int)buf;
    g_feClob();
    g_feSink[12] = (int)xf + (int)cell;
}
// 0x75950 CFeTextRecord::operator= (this=EAX, o=ECX).
CFeTextRecord &CFeTextRecord::operator=(const CFeTextRecord &o)
{
    m_00 = o.m_00;
    m_10 = o.m_10; m_14 = o.m_14; m_18 = o.m_18; m_1c = o.m_1c;
    m_20 = o.m_20;
    m_30 = o.m_30; m_34 = o.m_34; m_38 = o.m_38; m_3c = o.m_3c;
    m_40 = o.m_40; m_44 = o.m_44; m_text = o.m_text; m_4c = o.m_4c;
    return *this;
}
// The key cells' callbacks are reached only through the grid's cell table.
void *volatile g_keyCellFns[] = { (void *)FeKeyCellMeasure, (void *)FeKeyCellDraw };
PIN_FUNC(FeDrawArrowCell);
extern "C" __declspec(dllexport) void HarnessEntry2(const SFeScaledText *t, const SFeTextStyle *st)
{
    FeDrawScaledText(g_scaleArg + 1, st, g_scaleArg, t);    // 0xCF54E: from 0xCF510 (and esp,-16 frame)
}
// esc30: the provider frame lives in its own helper so the ALIGN_UNTRUSTED_CALL above is not an aligned edge (esc29).
static __declspec(noinline) void ProviderCDDD0(int v)
{
    ALIGN_PROVIDER();
    g_w5A8.Func_CDDD0(v != 0, v);
}
int g_language;
unsigned short *g_feTextHeap;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_language
// esc312: re-escaped g_feTextHeap (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escapeCD7F0[] = { &g_feTextHeap };
// w40b: the game takes the address of the two texture dictionary pointers (the icon cells' Find calls load them after the stores)
CTexDict *g_hudTextures;
void *volatile g_escapeTex5A8[] = { &g_feTextures, &g_hudTextures };
static __declspec(noinline) void ProviderCD7F0()
{
    ALIGN_PROVIDER();
    g_feSink[2] = g_w5A8.Func_CD7F0();
}
// esc158: a second Func_CE140 site (the game has 15, `mov eax, 0x550E70; call`).
static __declspec(noinline) void CE140Again(int v)
{
    g_feSink[3] = v;
    g_w5A8.Func_CE140();
    g_feSink[3] = 0;
}
extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, const char *text, int v)
{
    CE140Again(v);
    w->Release();
    CB3OnScreenKeyboardComponent *x = &g_w5A8;
    CVec4 *pv = (CVec4 *)g_escape5A8;
    g_feSink[1] = FeVec4Equal(pv[1], pv[0]);
    x->Func_CDF80();
    x->Func_CE200();
    x->Func_CE250();
    x->SelectPage2();
    x->SelectPage3();
    x->SelectPage4();
    x->Func_D0120(v);
    x->SetTextUtf8(text, v != 0);
    x->Func_CE080();
    x->Func_CE140();
    x->Func_CFCC0();
    x->Func_CFDE0();
    x->Func_CFA90((unsigned short)v);
    ALIGN_UNTRUSTED_CALL(g_w5A8.Slot0(g_feSink[0]));
    g_feSink[0] = g_fePageIds[0].Is(v, v + 1);
    ProviderCDDD0(v);
    ProviderCD7F0();
    x->Func_CED80B((unsigned char)v, v > 1, v > 2);
    { CFeIdPair pg; pg.type = v; pg.index = v + 1; x->Func_CF2E0(pg); }
}
