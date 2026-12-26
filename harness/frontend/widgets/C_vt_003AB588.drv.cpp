// Harness driver for src/frontend/widgets/C_vt_003AB588.cpp.
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/fecommon.h"
#include "net/fesprites.h"
#include "common/align.h"
#include "frontend/screenmgr.h"
#include "frontend/felist.h"
#include "frontend/feicons.h"
#include "cg1/fenode.h"
#include "render/eatrax.h"
#include "render/graphicsmgr.h"

extern "C" int __cdecl _purecall() { return 0; }
void CB3ScrollVSelectComponent::Release() {}
CB3ScrollVSelectComponent g_w588;
CFeFade g_feFade;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_feFade };
extern float g_fe_571940;  extern float g_fe_5718C0;  extern float g_fe_5718B4;  extern float g_fe_571888;
static int g_sfxSink588[2];
static void (*volatile g_sfxClob588)();
// 0x141400 CSfxPlayer::Func_141400: this=EAX, calls out.
void CSfxPlayer::Func_141400() { g_sfxSink588[0] = (int)this; g_sfxClob588(); }
extern float g_fe_571950;
extern float g_fe_5718C8;
extern float g_fe_5718AC;
// 0xFB810 CFeSpriteSetup::SetupBar: the real body gives the real convention.
extern float g_barHeight;
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { *(volatile int *)&g_barHeight = (int)spr; }
#define B3_NET005_DRAWFEBAR_STANDIN 1
#include "../../../src/net/net_005.cpp"
extern float g_fe_5718C4;
CVec4 g_fe_408310;
CVec4 g_fe_408320;
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
static void (*volatile g_clob588)();
static volatile int g_sink588[4];
#include "common/pin.h"
void DrawFeMenuText(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_sink588[0] = (int)spr; }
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

// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_5718C4
void *volatile g_escape588[] = { &g_feFade.m_widgets, &g_feFade.m_nextLayer, &g_feFade.m_texDict.m_layers, &g_feFade, &g_feFade.m_selected, &g_feFade.m_highlight, &g_graphicsManager.m_font, &g_feFade.m_progress, &g_feArrowTexture };

static CVec2 *volatile g_alignedPtr588;
__declspec(noinline) void CallMoveBar(float t)
{
    CVec2 al(1.0f, 2.0f);               // 0xE33B0 has a 16-aligned frame
    g_alignedPtr588 = &al;
    g_w588.MoveBar(t);
}
__declspec(noinline) void CallRow(int row)
{
    CVec2 al(1.0f, 2.0f);
    g_alignedPtr588 = &al;
    g_w588.Func_E3140(row);
}
// 0xE33B0 Slot0 (this=ECX, dt on the stack): reached through the vtable only; called from an unaligned helper.
__declspec(noinline) void CallSlot0(float dt)
{
    g_w588.CB3ScrollVSelectComponent::Slot0(*(int *)&dt);
}
CFeListPos *volatile g_setupList;
CMenuItem *volatile g_setupItems;
__declspec(noinline) void CallSetup()
{
    CVec2 al(1.0f, 2.0f);               // the callers (0xA4900 ...) are aligned at the call
    g_alignedPtr588 = &al;
    g_w588.Setup(g_setupList, g_setupItems);
}
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CallSetup();
    g_w588.Init();
    CallMoveBar(1.0f);
    g_w588.Func_E3980();
    CallRow(g_sink588[1]);
    CallSlot0(1.0f);
}
