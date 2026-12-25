// Harness driver for src/frontend/widgets/C_vt_003AB4C8.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "frontend/widgetmgr.h"
#include "core/rdataconst.h"
extern const float g_k3A7964 = 30.0f;
extern const float g_k398B94;
#include "frontend/screenmgr.h"
#include "frontend/felist.h"
#include "frontend/fecommon.h"
#include "net/fesprites.h"
#include "frontend/feicons.h"
#include "cg1/fenode.h"
#include "render/eatrax.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"
#include "frontend/menudesc.h"
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_ALLOC
#include "widget_standins.h"

static void (*volatile g_clob)();
static volatile int g_sink[16];
static volatile float g_fsink[16];
static const void *volatile g_psink[4];

extern CFont *g_fontSmall;
extern CVec2 g_fe_408A28;
float g_fe_572104[9];
float g_fe_572034;
float g_fe_572070;
char  g_feCameraTarget[16];
CFeFade g_feFade;
int        g_feNextLayer;
CFeWidget *g_feWidgets;
// h14w: storage of their own (undefined globals share one address): 0xEFF90 88 -> 78, 0xEF600 341 -> 339, the link's
// scores. Not escaped: escaping them gives 144.
float g_fe_557A60;  extern float g_fe_5720FC;  extern float g_fe_5720D0;  extern float g_fe_5720A4;  extern float g_fe_572090;  extern float g_fe_572060;
extern float g_fe_408A38[];  extern float g_fe_408A30[];       // 0xEF600 339 -> 335
void *volatile g_esc4C8[] = { g_fe_572104, &g_fe_572034, &g_fe_572070, g_feCameraTarget, &g_feFade,
                              &g_feNextLayer, &g_feWidgets, &g_font, &g_fontSmall, &g_fe_408A28 };

// 0xEF600 SetItem: the real body is built from the src TU since esc494 (the stand-in is gone).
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
CFont *g_font;
CFont *g_fontSmall;
CVec2 g_fe_408A28(256.0f, 24.0f);
// w48k: 0x141400 CSfxPlayer::Func_141400 (this=EAX, calls out): was an opaque cdecl call (UNRES-REGS).
#include "audio/sfxplayer.h"
void CSfxPlayer::Func_141400() { g_sink[13] = (int)this; g_clob(); }
void DrawFeMenuText(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_sink[9] = (int)spr; }
// 0xFB810 CFeSpriteSetup::SetupBar: the real body gives the real convention.
extern float g_barHeight;
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { g_sink[7] = (int)spr; }
#define B3_NET005_DRAWFEBAR_STANDIN 1
#include "../../../src/net/net_005.cpp"

// 0x1C1740 CGt2dFrame::FreeChildren: this=ECX, calls out.
void CGt2dFrame::FreeChildren() { g_sink[6] = (int)this; g_clob(); }
typedef void (CGt2dFrame::*PFN_FreeKids4C8)();
PIN_METHOD(CGt2dFrame, FreeChildren, PFN_FreeKids4C8);
int g_feScreenPhase;
// esc409: address-taken in the game (LTCG keeps 0xF0910's load after the m_active store), as in C_vt_003AB480.drv.cpp.
void *volatile g_escape4C8[] = { &g_feScreenPhase };
void CB3VSelectComponent::Slot0(int arg) { g_sink[7] = arg; }
void CB3VSelectComponent::Release() { g_sink[8] = 1; }

CB3VOptionsSelectComponent g_w4C8;
struct CMgrStub { char m_pad[0xB9C]; CB3VOptionsSelectComponent m_w4C8; } g_mgr4C8;
CB3VSelectComponent g_w558;

__declspec(noinline) void BarCallerA(float t)
{
    CVec2 al(1.0f, 2.0f);               // the game's callers have 8-aligned frames
    g_psink[1] = &al;
    g_w4C8.MoveBar(0.0f);
}
__declspec(noinline) void BarCallerB(float t)
{
    CVec2 al(3.0f, 4.0f);
    g_psink[2] = &al;
    g_w4C8.MoveBar(t);
}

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
unsigned short *g_feTextHeap;
extern float g_fe_5720F0;
int g_fe_572044;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_5720F0, g_fe_572044
// esc312: re-escaped g_feTextHeap (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_esc4C8c[] = { &g_feTexDict.m_textureId, &g_feTexDict.m_layers, &g_feTextHeap };
CVec4 g_feColourSelected;
CVec4 g_feColourHighlight;              // n6x: was undefined here; escapes as in the game, so 0xEFF90 loads it again after every sprite store
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_sink[12] = (int)spr; }
#define FE_SETIMAGE_UV0_FREE            // i7t: SetItem 0xEF600 14 -> 11 (the pin made its uv local escape)
#include "frontend/widgets/fe_setimage.h"
CFeUVRect g_feIconUVs[24];
void *volatile g_esc4C8b[] = { g_feArrowTexture, &g_feColourSelected, &g_feColourHighlight, g_feIconUVs };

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

extern "C" __declspec(dllexport) int HarnessEntry(int item, bool on, float t)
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
