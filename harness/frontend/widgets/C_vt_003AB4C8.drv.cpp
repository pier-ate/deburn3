// Harness driver for src/frontend/widgets/C_vt_003AB4C8.cpp.
#include "frontend/widgetmgr.h"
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

static void (*volatile g_clob)();
static volatile int g_sink[16];
static volatile float g_fsink[16];
static const void *volatile g_psink[4];

extern CFont *g_fontSmall;
extern float g_fe_408A28;
float g_fe_572104[9];
float g_fe_572034;
float g_fe_572070;
char  g_feCameraTarget[16];
CFeFade g_feFade;
int        g_feNextLayer;
CFeWidget *g_feWidgets;
void *volatile g_esc4C8[] = { g_fe_572104, &g_fe_572034, &g_fe_572070, g_feCameraTarget, &g_feFade,
                              &g_feNextLayer, &g_feWidgets, &g_font, &g_fontSmall, &g_fe_408A28 };

// 0xEF600: this on the stack, scale=XMM5, item/on on the stack, ret 0xC.
void C_vt_003AB4C8::SetItem(int item, bool on, float scale)
{
    CONV_STACK_THIS();
    CONV_STACK(item);
    CONV_STACK(on);
    CVec2 al(5.0f, 6.0f);               // the game's SetItem holds an 8-aligned local
    g_psink[3] = &al;
    g_fsink[0] = scale;
    g_sink[0] = item;
    XmmBusy5();
    g_fsink[1] = scale;
    g_sink[1] = on;
    g_clob();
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
// 0x1C1B20 SetupFontText: this=ESI, font=EAX, height=XMM2, 5 stack args, ret 0x14.
void CFeSpriteDef::SetupFontText(CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                                 const CVec4 *colour, const unsigned short *text,
                                 PFN_FeSpriteDraw draw, float height)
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
float g_fe_408A28 = 256.0f;
void DrawFeMenuText(CFeSpriteDef *spr, void *ctx) { g_sink[9] = (int)spr; }
// 0xFB810 CFeSpriteSetup::SetupBar: the real body gives the real convention.
float g_barHeight;
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { g_sink[7] = (int)spr; }
#include "../../../src/net/net_005.cpp"

void C_vt_003AB4C8::Slot0(int arg) { g_sink[5] = arg; }
void C_vt_003AB4C8::Release() { g_sink[6] = 1; }
void C_vt_003AB558::Slot0(int arg) { g_sink[7] = arg; }
void C_vt_003AB558::Release() { g_sink[8] = 1; }

C_vt_003AB4C8 g_w4C8;
struct CMgrStub { char m_pad[0xB9C]; C_vt_003AB4C8 m_w4C8; } g_mgr4C8;
C_vt_003AB558 g_w558;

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

extern "C" __declspec(dllexport) int HarnessEntry(int item, bool on, float t)
{
    C_vt_003AB4C8 *w = &g_w4C8;
    w->SetItemOn(item, on);             // 0x7AC02: ecx=item, edx=this, push on
    w->SetSeparatorOn(item, on);        // 0x8E525
    w->SetItemEnabled(on, item);        // 0x7983E: esi=this, al, edi
    BarCallerA(t);
    BarCallerB(t);
    g_w558.Init();                      // 0x6076E: lea eax,[edi+0xAC4]
    g_mgr4C8.m_w4C8.Init();             // 0x60784: lea eax,[edi+0xB9C]; call (0xEF060)
    return 0;
}
