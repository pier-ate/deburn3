// Harness driver for src/frontend/widgets/C_vt_003AB558.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#define FE_REAL_FREEROOT
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/felist.h"
#include "frontend/fecommon.h"
#include "net/fesprites.h"
#include "cg1/fenode.h"
#include "widget_standins.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"
#include "render/graphicsmgr.h"

static void (*volatile g_clob)();
static volatile int g_sink[16];
static volatile float g_fsink[16];
static const void *volatile g_psink[4];

void *volatile harness_escape_feHeapLayers = &g_feFade.m_texDict.m_layers;
void CFeTexDict::Free(int layer, void *mem)
{
    CONV_STACK_THIS();
    FreeInline(mem, layer);
}
extern float g_fe_572148;
extern float g_fe_572168;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_572148, g_fe_572168
// h14w: storage of their own: undefined, these all shared one address and VC merged their loads (0xF1410 44 -> 30, as
// in the link). Not escaped: escaping them gives 285.
extern float g_feMenuStaggerInv; extern float g_feMenuStagger; extern float g_feMenuGlowRate; extern float g_feMenuFlashRate; extern float g_feMenuAnimTime;  
void *volatile g_esc558[] = { &g_feFade.m_white };

// 0xF0EA0 Setup is the real body now (src/frontend/widgets/C_vt_003AB558.cpp, p552).
// 0x1C1530 CGt2dFrame::AddChild: this=EDX, returns the child in EAX.
// esc363: the real body (render2d_005, a leaf in the game) gives this=EDX (SAME) but 0xF0EA0 291 -> 297: not kept.
CGt2dFrame *CGt2dFrame::AddChild()
{
    g_sink[13] = (int)this;
    g_clob();
    return (CGt2dFrame *)g_sink[14];
}
// 0x1C6850 CFeTexDict::Alloc: this=ECX, layer=EAX, parent on the stack (ret 4).
CFeSpriteDef *CFeTexDict::Alloc(int parent, int layer)
{
    CONV_STACK(parent);
    g_sink[15] = layer;
    g_sink[13] = (int)m_layers;
    g_sink[12] = parent;
    return (CFeSpriteDef *)g_sink[14];
}

// 0x1C0F50 HudFontTextWidth: font=EDI, text=EDX, XMM0.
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
void DrawFeMenuText(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_sink[9] = (int)spr; }
// w48k: 0x141400 CSfxPlayer::Func_141400 (this=EAX, calls out): was an opaque cdecl call (UNRES-REGS).
#include "audio/sfxplayer.h"
void CSfxPlayer::Func_141400() { g_sink[10] = (int)this; g_clob(); }
void *volatile g_esc558b[] = { &g_graphicsManager.m_font, &g_feFade, &g_textBank };
// 0x1C1B20 SetupFontText: this=ESI, font=EAX, height=XMM2, 5 stack args, ret 0x14.
void CFeSpriteDef::SetupFontText(float height, CFont *font, const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw draw)
{
    float w = HudFontTextWidth(font, text);
    *(CFont **)&invSize.x = font;
    *(const unsigned short **)&invSize.y = text;
    *(float *)&m_28 = 1.0f / w;
    float sw = w * height;
    CVec2 sz(sw, height);
    CVec2 off(pivot->x * sw, pivot->y * height);
    pos = CVec2(anchor->x - off.x, anchor->y - off.y);
    size = sz;
    this->colour = *colour;
    this->draw = draw;
    __asm xorps xmm3, xmm3
}
// 0x5A920 FormatTitleText: dst=EAX, src=ECX, size and lastWord on the stack, caller-pop; a leaf that
// walks dst (so EAX is clobbered like the real body does).
void FormatTitleText(wchar_t *dst, const wchar_t *src, int size, bool lastWord)
{
    CONV_STACK(size);
    CONV_STACK(lastWord);
    dst[0] = src[0];
    dst[size - 1] = lastWord;
    g_sink[15] = src[2] + dst[1];       // the real body leaves EAX/EDX clobbered
}

// 0xFB810 SetupBar: this on the stack, width=XMM1, pivot=ECX, anchor=EDX, ret 0x10. esc373: the real
// body (net_005, MATCH) as in the C_vt_003AB588/AB4C8 drivers; the old stand-in took anchor=ECX, pivot=EDX.
extern float g_barHeight;
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { *(volatile int *)&g_barHeight = (int)spr; }
#define B3_NET005_DRAWFEBAR_STANDIN 1
#include "../../../src/net/net_005.cpp"
#include "core/rdataconst.h"
#include "frontend/feicons.h"
#include "render/eatrax.h"
#include "frontend/menudesc.h"
#include "frontend/widgets/fe_setimage.h"


CB3VSelectComponent g_w558;

__declspec(noinline) void BarCallerA(float t)
{
    CVec2 al(1.0f, 2.0f);               // the game's callers have 8-aligned frames
    g_psink[1] = &al;
    g_w558.MoveBar(t);
}
__declspec(noinline) void BarCallerB(float t)
{
    CVec2 al(3.0f, 4.0f);
    g_psink[2] = &al;
    g_w558.MoveBar(t * 2.0f);
}

extern "C" __declspec(dllexport) int HarnessEntry(CMenuItem *items, CFeListPos *list, float w, int idx, bool b, float t)
{
    CB3VSelectComponent *m = &g_w558;
    m->SetupDefault(list, items, w);
    m->SetItemDisabled(idx, b);
    m->SetFlags(b, !b);
    m->Release();
    BarCallerA(t);
    BarCallerB(t);
    m->RefreshItem(idx, b, w);
    return 0;
}

// ---- the driver of from C_vt_003AB4C8.cpp (tools/filemerge.py --move) ----
extern const float g_k3A7964 = 30.0f;
extern const float g_k398B94;
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_ALLOC

extern CVec2 g_fe_408A28;
float g_fe_572104[9];
float g_fe_572034;
float g_fe_572070;
// h14w: storage of their own (undefined globals share one address): 0xEFF90 88 -> 78, 0xEF600 341 -> 339, the link's
// scores. Not escaped: escaping them gives 144.
extern float g_fe_5720FC; extern float g_fe_5720D0; extern float g_fe_5720A4; extern float g_fe_572090; extern float g_fe_572060;  
extern float g_fe_408A38[];  extern float g_fe_408A30[];       // 0xEF600 339 -> 335
void *volatile g_esc4C8[] = { g_fe_572104, &g_fe_572034, &g_fe_572070, &g_feFade.m_white, &g_feFade,
                              &g_feFade.m_nextLayer, &g_feFade.m_widgets, &g_graphicsManager.m_font, &g_graphicsManager.m_fontSmall, &g_fe_408A28 };
CVec2 g_fe_408A28(256.0f, 24.0f);

// 0x1C1740 CGt2dFrame::FreeChildren: this=ECX, calls out.
void CGt2dFrame::FreeChildren() { g_sink[6] = (int)this; g_clob(); }
typedef void (CGt2dFrame::*PFN_FreeKids4C8)();
PIN_METHOD(CGt2dFrame, FreeChildren, PFN_FreeKids4C8);
// esc409: address-taken in the game (LTCG keeps 0xF0910's load after the m_active store), as in C_vt_003AB480.drv.cpp.
void *volatile g_escape4C8[] = { &g_feFade.m_phase };

CB3VOptionsSelectComponent g_w4C8;
struct CMgrStub { char m_pad[0xB9C]; CB3VOptionsSelectComponent m_w4C8; } g_mgr4C8;

// 0xD4700: this, a, b on the stack, c in EDX, ret 0xC.
static void __fastcall SinkFast4C8(int a, int b) { g_sink[10] = a + b; g_clob(); }
PIN_FUNC(SinkFast4C8);
bool CB3PromptsComponent::Func_D4700(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK_THIS();
    CONV_STACK(ab);
    SinkFast4C8(0, c);
    g_sink[11] = a + b + (int)this;
    return true;
}
extern float g_fe_5720F0;
int g_fe_572044;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_5720F0, g_fe_572044
// esc312: re-escaped g_feFade.m_strings.m_next (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_esc4C8c[] = { &g_feFade.m_texDict.m_textureId, &g_feFade.m_texDict.m_layers, &g_feFade.m_strings.m_next };
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_sink[12] = (int)spr; }
#define FE_SETIMAGE_UV0_FREE            // i7t: SetItem 0xEF600 14 -> 11 (the pin made its uv local escape)
CFeUVRect g_feIconUVs[24];
void *volatile g_esc4C8b[] = { g_feArrowTexture, &g_feFade.m_selected, &g_feFade.m_highlight, g_feIconUVs };

static __declspec(noinline) void ArrowCaller(int item, float x)
{
    FE_ALIGNED_FRAME();
    g_w4C8.Func_EFC60(item, x);
}

static __declspec(noinline) void MenuOpenCaller(const SMenuHeader *h, float cx, const SMenuBody *b)
{
    FE_ALIGNED_FRAME();
    g_w4C8.Func_EF170(h, cx, b);
}
// esc158: a second site (the game has 22: 0x79965, 0x79AB2, 0x79BB7, ...).
static __declspec(noinline) void MenuOpenCaller2(const SMenuHeader *h, const SMenuBody *b)
{
    FE_ALIGNED_FRAME();
    g_w4C8.Func_EF170(h, 320.0f, b);
    g_feSink[2] = 1;
}
const SMenuHeader *volatile g_menuHdr;
const SMenuBody *volatile g_menuBody;

extern "C" __declspec(dllexport) int HarnessEntry_C_vt_003AB4C8_F0DF0(int item, bool on, float t)
{
    CB3VOptionsSelectComponent *w = &g_w4C8;
    w->SetItemOn(item, 0);            // 0x7AC02: ecx=item, edx=this, push 0
    w->SetSeparatorOn(item, on);        // 0x8E525
    w->SetItemEnabled(item, on);        // 0x7983E: esi=this, al, edi
    BarCallerA(t);
    BarCallerB(t);
    ArrowCaller(item, t);
    MenuOpenCaller(g_menuHdr, t, g_menuBody);
    MenuOpenCaller2(g_menuHdr, g_menuBody);
    g_w558.Init();                      // 0x6076E: lea eax,[edi+0xAC4]
    g_mgr4C8.m_w4C8.Init();             // 0x60784: lea eax,[edi+0xB9C]; call (0xEF060)
    return 0;
}
