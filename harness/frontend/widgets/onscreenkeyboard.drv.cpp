// HARNESS-LINK: /FORCE:UNRESOLVED
#include "core/inobject.h"
#include "common/pin.h"
// Harness driver for src/frontend/widgets/onscreenkeyboard.cpp.
#include "frontend/onscreenkeyboard.h"
#define FE_W3B_SET
#define FE_R2D6_REAL                    // esc691: CFeSpritePool::Free from the real batch2d.cpp (onscreenkeyboard.r2d6.cpp)
#include "frontend/widgets/widget_standins.h"
#include "cg1/unicode.h"
#include "common/align.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "render/graphicsmgr.h"
#define FE_WIDGETMGR_STORAGE

#define g_keyboardClosed IN_OBJECT(g_soundMgr, 0x6908, bool *)  // 0x00411C18
void *volatile g_escape5A8 = &g_keyboardClosed;
CB3OnScreenKeyboardComponent g_w5A8;

// 0x3973C4: the key ids (kFeKeyShift on) are defined in the TU.

// p389_fron: 0xCED80 is decompiled (src); the text bank it reads.
#include "core/textbank.h"
void *volatile g_escapeTextBank[] = { &g_textBank };

// 0xCF0D0 (this=ESI, flag=AL, type/index on the stack, ret 8) is decompiled in src (match_m11);
// its colours (globals of other TUs).
CVec4 g_feKeyHighlight;                 // 0x407930
void *volatile g_escapeCF0D0[] = { &g_frontEndShared, &g_frontEndShared.m_selected };   // esc284: g_feKeyHighlight unescaped (game W0 A0)

// 0x4D6188 / 0x570E18 (globals of other TUs); 0x1C0F50 HudFontTextWidth: font=EDI, text=EDX, XMM0.
#include "cg1/fenode.h"
#include "render/eatrax.h"
#include "net/netsession.h"

extern "C" char g_menuFlowStorage[0x970];         // g_menuFlow: m_current 0x567174, m_context 0x567178 (0xCFA90)
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_feTextRightEdge
void *volatile g_escapeFont[] = { &g_graphicsManager.m_fontSmall, g_menuFlowStorage };
// A leaf that keeps XMM2 (the real shape, as in recordlist.drv.cpp).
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
#include "frontend/fedraw.h"
void DrawFeIcon(CVec2 *pos, const CVec2 *size, int a, int b, CFeIconRow *row) { ASM_OPAQUE();   /* esc35: original is opaque (asm, tools/standinaudit.py) */ g_feSink[27] = a + b; }
void *volatile g_escapeMore[] = { &g_frontEndShared.m_screen, &g_frontEndShared.m_phase, &g_widgetMgrStorage, &g_screenMgrStorage };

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
#include "../../../src/frontend/render/panelexsprite.cpp"
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_feSink[10] = (int)spr + (int)ctx; }
// 0x1C4A60 (sprite=ESI, caller-pop; 8-aligned frame).
void MeasureSpriteGrid(CFeSpriteDef *spr)
{ ASM_OPAQUE();   /* esc35: original is opaque (asm, tools/standinaudit.py) */
    ALIGN_NEED();
    g_feClob();
    spr->drawData = 0;
    g_feClob();
    spr->drawParam = 0;
}
// 0xD4700: this, a, b on the stack, c=EDX, ret 0xC; 0xD5AD0 Release (this=ECX).
void __fastcall FeD4700Sink(int a, int b) { g_feSink[22] = a + b; g_feClob(); }
PIN_FUNC(FeD4700Sink);
bool CB3PromptsComponent::Prepare(unsigned __int64 ab, int c)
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
void CB3PromptsComponent::UpdateFrame(int arg) { g_feSink[26] = arg; }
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
// esc676: Draw2DStrip = the real batch2d.cpp body (r2d6 case file).
#include "core/vec4init.h"
extern CVec4F g_keyNotSelectedColour;
void *volatile g_escape4A33 = &g_keyNotSelectedColour;
#include "frontend/fetextrecord.h"
struct CFeStyledCell;
extern const char g_feKbCursor[];
extern const char g_feKbCursor[];         // 0x003AC6C8
void FeKeyCellMeasure(CVec2 *out, int unused, CFeKeyCell *key);
void FeKeyCellDraw(CVec2 *pos, CVec2 *size, unsigned short *buf, CFeIconXform *xf, CFeKeyCell *key);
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
    m_outlineColour = o.m_outlineColour;
    m_shadowOffset = o.m_shadowOffset; m_outlineSize = o.m_outlineSize;
    m_colour = o.m_colour;
    m_pivot = o.m_pivot; m_scale = o.m_scale;
    m_height = o.m_height; m_font = o.m_font; m_text = o.m_text; m_style = o.m_style;
    return *this;
}
// The key cells' callbacks are reached only through the grid's cell table.
void *volatile g_keyCellFns[] = { (void *)FeKeyCellMeasure, (void *)FeKeyCellDraw };
PIN_FUNC(FeDrawArrowCell);
extern "C" __declspec(dllexport) void HarnessEntry2(const CFeImageBox *t, const CFeIconXform *st)
{
    FeDrawKeyBox(g_scaleArg + 1, st, g_scaleArg, t);    // 0xCF54E: from 0xCF510 (and esp,-16 frame)
}
// esc30: the provider frame lives in its own helper so the ALIGN_UNTRUSTED_CALL above is not an aligned edge (esc29).
static __declspec(noinline) void ProviderCDDD0(int v)
{
    ALIGN_PROVIDER();
    g_w5A8.Show(v != 0, v);
}
int g_language;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_language
// esc312: re-escaped g_frontEndShared.m_strings.m_next (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escapeCD7F0[] = { &g_frontEndShared.m_strings.m_next };
// w40b: the game takes the address of the two texture dictionary pointers (the icon cells' Find calls load them after the stores)
void *volatile g_escapeTex5A8[] = { &g_feTextures, &g_hudTextures };
static __declspec(noinline) void ProviderCD7F0()
{
    ALIGN_PROVIDER();
    g_feSink[2] = g_w5A8.Prepare();
}
// esc158: a second SelectNextRight site (the game has 15, `mov eax, 0x550E70; call`).
static __declspec(noinline) void CE140Again(int v)
{
    g_feSink[3] = v;
    g_w5A8.SelectNextRight();
    g_feSink[3] = 0;
}
extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, const char *text, int v)
{
    CE140Again(v);
    w->Release();
    CB3OnScreenKeyboardComponent *x = &g_w5A8;
    CVec4 *pv = (CVec4 *)g_escape5A8;
    g_feSink[1] = FeVec4Equal(pv[1], pv[0]);
    x->SelectShift();
    x->SelectNextUp();
    x->SelectNextDown();
    x->SelectCapsLock();
    x->SelectSymbols();
    x->SelectAccents();
    x->SetAllowableCharacters(v);
    x->SetTextUtf8(text, v != 0);
    x->SelectNextLeft();
    x->SelectNextRight();
    x->MoveCursorLeft();
    x->MoveCursorRight();
    x->AddCharToString((unsigned short)v);
    ALIGN_UNTRUSTED_CALL(g_w5A8.UpdateFrame(g_feSink[0]));
    { CFeIdPair q, r; q.type = v; q.index = v + 1; r.type = v; r.index = g_feSink[1]; g_feSink[0] = r.Is(q); }   // a local pair: the game never takes the table's address
    ProviderCDDD0(v);
    ProviderCD7F0();
    x->SetupKeys((unsigned char)v, v > 1, v > 2);
    { CFeIdPair pg; pg.type = v; pg.index = v + 1; x->PressKey(pg); }
}
