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

static void (*volatile g_clob)();
static volatile int g_sink[16];
static volatile float g_fsink[16];
static const void *volatile g_psink[4];

void *volatile harness_escape_feHeapLayers = &g_feTexDict.m_layers;
CFeTexDict g_feTexDict;
void CFeTexDict::Free(int layer, void *mem)
{
    CONV_STACK_THIS();
    FreeInline(mem, layer);
}
extern float g_fe_572148;
extern float g_fe_572168;
char  g_feCameraTarget[16];
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_572148, g_fe_572168
// h14w: storage of their own: undefined, these all shared one address and VC merged their loads (0xF1410 44 -> 30, as
// in the link). Not escaped: escaping them gives 285.
float g_fe_557A60;  extern float g_feMenuStaggerInv;  extern float g_feMenuStagger;  extern float g_feMenuGlowRate;  extern float g_feMenuFlashRate;  extern float g_feMenuAnimTime;
int   g_feScreenPhase;
void *volatile g_esc558[] = { g_feCameraTarget };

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
CFont *g_font;
CFeFade g_feFade;
CTextBank *g_textBank;
void DrawFeMenuText(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_sink[9] = (int)spr; }
// w48k: 0x141400 CSfxPlayer::Func_141400 (this=EAX, calls out): was an opaque cdecl call (UNRES-REGS).
#include "audio/sfxplayer.h"
void CSfxPlayer::Func_141400() { g_sink[10] = (int)this; g_clob(); }
void *volatile g_esc558b[] = { &g_font, &g_feFade, &g_textBank };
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
