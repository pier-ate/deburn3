// Stand-ins for src/frontend/online/C_vt_003ABE74.cpp's 0xA9D10 (ShowResults): the list widget, scroll bar,
// font text and the list-view globals (esc44_parked).
#include "frontend/online/screens_C_vt_003ABE74.h"
#include "frontend/textpanel.h"
#include "common/conv.h"
// w55b: textpanel_stubs.h's body inlined here so SetupFontText can have the game's convention (this=ESI, font=EAX,
// height=XMM2, 5 stack args, ret 0x14): the stub took only font=EAX, which left ShowResults' call set-up out of line.
static void *volatile g_tpStubSink[4];
char g_feCameraTarget[16];
static void TextPanelDrawStub(CFeSpriteDef *spr, void *ctx) { g_tpStubSink[0] = spr; }
PFN_FeSpriteDraw const g_2dTextDrawB[] = { TextPanelDrawStub, TextPanelDrawStub };
void CHudSprite::SetPromptText(CFont *font, const CVec2 *pos, const CVec2 *pivot, const CVec4 *colour, int a, int b, int c, float h, const unsigned short *text, int d, float e)
{
    g_tpStubSink[1] = (void *)text;
}
static __declspec(noinline) float MeasureFontText(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}
// 0x1C1B20 CFeSpriteDef::SetupFontText: this=ESI, font=EAX, height=XMM2, 5 stack args, ret 0x14.
void CFeSpriteDef::SetupFontText(float height, CFont *font, const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw draw)
{
    g_tpStubSink[3] = (void *)(int)height;               // height live across the call: xmm2 (esc3 recipe)
    float w = MeasureFontText(font, text);
    *(CFont **)&invSize.x = font;
    *(const unsigned short **)&invSize.y = text;
    *(float *)&m_28 = 1.0f / w;
    float sw = w * height;
    pos.x = anchor->x - pivot->x * sw;
    pos.y = anchor->y - pivot->y * height;
    size.x = sw;
    size.y = height;
    g_tpStubSink[3] = (void *)(int)(height * height);   // a register use of height (xmm2 argument)
    this->colour = *colour;
    this->draw = draw;
    __asm xorps xmm3, xmm3
}

static volatile int g_rsSink[8];
static const void *volatile g_rsEsc[8];
static void (*volatile g_rsClob)();

// 0xED090 CB3TableComponent::Func_ED090: first=ECX, this=EDI (w55b: the header used to say the reverse and the
// stand-in came out first=EDX this=ESI), five stack arguments (ret 0x14); calls out.
bool CB3TableComponent::Func_ED090(bool first, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                               const void *table, bool flag)
{
    CONV_STACK(anchor); CONV_STACK(pivot); CONV_STACK(size); CONV_STACK(table); CONV_STACK(flag);
    // esc363: the game's opening (first tested at entry into m_30, this kept in EDI with ESI/EBX also live
    // across the call); `first` used once in a sum stayed on the stack (ret 0x1C/0x18), and so did it while
    // the four escape stores at entry held EAX/ECX/EDX: they go after the call.
    char *p = (char *)this;
    *(int *)(p + 0x30) = 0;                   // w55b: the game's `test cl,cl` first (first=ECX, this=EDI)
    if (first)
        *(int *)(p + 0x30) = 1;
    int keep = g_rsSink[5];
    p[0xA] = 1;
    p[0xB] = 0;
    if (flag)
        *(int *)(p + 0x30) |= 2;
    *(int *)(p + 0x1C) = 0;
    g_rsSink[0] = *(short *)(p + 8) + 1 + keep;
    g_rsClob();
    g_rsEsc[0] = anchor; g_rsEsc[1] = pivot; g_rsEsc[2] = size; g_rsEsc[3] = table;
    g_rsSink[3] = *(int *)(p + 4) + keep;
    // w55b: keep must be the heavier web (ESI) so `this` takes EDI as in the game (the register goes to the web with
    // more uses, then to the earlier definition).
    g_rsSink[4] = keep + g_rsSink[3];
    g_rsSink[5] = keep ^ g_rsSink[4];
    g_rsSink[6] = keep - g_rsSink[5];
    g_rsSink[7] = keep | g_rsSink[6];
    g_rsSink[1] = keep & g_rsSink[7];
    return true;
}
// 0xED6C0 CB3TableComponent::Func_ED6C0: this on the stack (ret 4), calls out.
void CB3TableComponent::Func_ED6C0() { CONV_STACK_THIS(); g_rsSink[1] = 1; g_rsClob(); }
// 0xE2880 C_vt_003AB5D8::Init: this and anchor on the stack, list=EAX, pivot=ECX, height=XMM0, ret 8.
bool C_vt_003AB5D8::Init(const CVec2 *anchor, const CVec2 *pivot, const CFeListPos *list, float height)
{
    CONV_STACK_THIS();
    CONV_STACK(anchor);
    g_rsEsc[5] = list;                      // i9o: list first; with pivot first the two registers cross
    g_rsSink[5] <<= (int)pivot;             // a shift count: pivot in ECX, as in the game (i7o)
    g_rsEsc[6] = anchor;
    g_rsSink[2] = (int)(height * height);   // esc352: a register use = XMM0 (cvttss2si [mem] kept it on the stack)
    g_rsClob();
    return true;
}

extern float g_fe_56F050;  extern float g_fe_56F018;  extern float g_fe_56EFF8;  extern float g_fe_56EFF0;  extern float g_fe_56EFBC;
extern CVec2 g_fe_56EFD8;
CVec4 g_feColourSelected;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_56EFF0, g_fe_56F050, g_fe_56EFBC
void *volatile g_rsEscape[] = { &g_fe_56F018, &g_fe_56EFF8, &g_fe_56EFD8, &g_feColourSelected, &g_widgetMgr.m_w4A10.Raw<CFeListPos *>(0x0C), &g_widgetMgr.m_w4A10.m_0B, &g_widgetMgr.m_w4A10.Raw<void *>(0x10),
                                &g_widgetMgr.m_w4A10.Raw<int>(0x18), &g_widgetMgr.m_w4A10.Raw<int>(0x1C) };
