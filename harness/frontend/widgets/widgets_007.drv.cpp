// Harness driver for src/frontend/widgets/widgets_007.cpp.
#define SS_GLOBALS
#define SS_PLAY
#define SS_ALLOC
#define SS_ALIGNED_CALLEE
#include "../screens/screen_standins.h"
#include "frontend/fetextfit.h"
#include "cg1/fenode.h"
#include "net/fesprites.h"
#include "render/eatrax.h"
#include "common/pin.h"

CFont *g_font;
CVec4 g_feBackdropColour;
// g_feTextLimit: defined in src/frontend/widgets/widgets_007.cpp (tools/datadefs.py)
// g_feTextLimitNarrow: defined in src/frontend/widgets/widgets_007.cpp (tools/datadefs.py)
int g_feSelectSink;
int g_feArrowsEnabled;              // 0x4A1D70 (widgets_009)
// 0x1C68C0 FeFree out of line (mem=EAX, layer=ECX, this on the stack, ret 4).
void CFeTexDict::Free(void *mem, int layer)
{
    CONV_STACK_THIS();
    FreeInline(mem, layer);
}
void *volatile g_wEscape[] = { &g_feTextureId, &g_font, &g_feTextLimit, &g_feTextLimitNarrow, &g_feBackdropColour };
void C_vt_003AB520::Slot0(int arg) {}
void C_vt_003AB520::Release() {}
void C_vt_003AB4A8::Slot0(int arg) {}
void C_vt_003AB4A8::Release() {}
// 0xED140 is also vtable slot 1 (Release): it keeps the declared thiscall.
typedef void (C_vt_003AB4A8::*PFN_ED140)();
PIN_METHOD(C_vt_003AB4A8, Func_ED140, PFN_ED140);

// 0xEAA10 C_vt_003AB520::Select: this=EDI, index on the stack (ret 4); calls out.
void C_vt_003AB520::Select(int index)
{
    CONV_STACK(index);
    int keep = g_ssSink[14];
    int keep2 = g_ssSink[15];
    g_ssSink[0] = Raw<int>(0x60);
    g_ssClob();
    g_ssSink[1] = Raw<int>(0x64) + keep;
    g_ssSink[2] = (int)this + keep;
    g_ssClob2();
    g_ssSink[12] = Raw<int>(0x68) + keep + keep2;
    g_ssSink[13] = Raw<int>(0x6C) + keep + keep2;
    g_ssClob();
    g_ssSink[16] = keep + index;
}

// 0x1C0F50: font=EDI, text=EDX, XMM0; a leaf that keeps XMM2 (the real shape).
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

// 0x1C32C0: this on the stack, size=EAX, pivot=ECX, then data, anchor, colour on the stack (ret 0x10).
void CFeSpriteDef::SetupAnchoredRect(const CVec2 *size, const CVec2 *pivot, const void *data, const CVec2 *anchor, const CVec4 *colour)
{
    CONV_STACK_THIS();
    CONV_STACK(data);
    CONV_STACK(anchor);
    CONV_STACK(colour);
    g_ssSink[3] = (int)size;
    g_ssSink[15] = (int)pivot;
    SS_ALIGNED_FRAME();
    g_ssSink[4] = (int)data;
    g_ssSink[5] = (int)anchor;
    g_ssSink[6] = (int)colour;
    g_ssSink[7] = (int)this;
}

#include "../../../src/cg1/string/string_001.cpp"
CVec4 g_feWhite;
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { g_ssSink[11] = (int)spr; }
#include "../../../src/net/net_004.cpp"

// 0x1C3380: text and out on the stack, index=EDI, ret 8; returns out (8-aligned frame in the game).
CVec2 * __stdcall FeTextCharPos(CFeSpriteDef *text, CVec2 *out, int index)
{
    CONV_STACK(text);
    CONV_STACK(out);
    ALIGN_NEED();
    g_ssSink[24] = index;
    g_ssClob();
    g_ssSink[25] = index;
    out->x = (float)g_ssSink[26];
    out->y = (float)g_ssSink[27];
    return out;
}
// 0x1C34A0: out=EAX, index=EDX, text on the stack, ret 4; returns out.
CVec2 * __stdcall FeTextCharSize(CFeSpriteDef *text, CVec2 *out, int index)
{
    CONV_STACK(text);
    ALIGN_NEED();
    g_ssSink[28] <<= g_ssSink[29];      // busy ECX: index takes EDX
    g_ssSink[30] = index;
    out->x = (float)index;
    out->y = (float)g_ssSink[31];
    return out;
}

static unsigned short g_table[40][9];
static const unsigned short g_text[] = { 'a', 'b', 0 };

// The two original callers (0x9CE2B, 0xA9F32) hold CVec2 locals: aligned frames.
__declspec(noinline) void BoxCaller1(int flag)
{
    SS_ALIGNED_FRAME();
    CVec2 anchor(g_ssF[0], g_ssF[1]);
    CVec2 pivot(g_ssF[2], g_ssF[3]);
    CVec2 size(g_ssF[4], g_ssF[5]);
    g_widgetMgr.m_w49D0.Func_ED090(true, &anchor, &pivot, &size, &g_table, flag != 0);
}
__declspec(noinline) void BoxCaller2(int flag)
{
    SS_ALIGNED_FRAME();
    CVec2 anchor(g_ssF[6], g_ssF[7]);
    CVec2 pivot(g_ssF[8], g_ssF[9]);
    CVec2 size(g_ssF[10], g_ssF[11]);
    g_widgetMgr.m_w49D0.Func_ED090(true, &anchor, &pivot, &size, &g_text, flag != 0);
}

// The original callers (0x9FC20, 0xABD70, 0xB08A0) pass four pointers on the stack.
static CVec2 g_ecaA, g_ecaB, g_ecaC;
__declspec(noinline) void EcaCaller()
{
    SS_ALIGNED_FRAME();
    g_widgetMgr.m_w49D0.Func_ECA20(&g_ecaA, &g_ecaB, &g_ecaC, &g_table);
}

extern "C" __declspec(dllexport) void HarnessEntry(int row, int flag)
{
    g_widgetMgr.m_w5B58.SelectPrev();
    g_widgetMgr.m_w5B58.SelectNext();
    g_ssSink[8] = (int)FeFitText(row, g_table, 0, g_text);
    g_ssSink[9] = (int)FeFitText(row, g_table, 1, g_text);
    g_widgetMgr.m_w49D0.Func_ED140();       // 0x7561b: mov ecx, g_widgetMgr+0x49d0
    BoxCaller1(flag);
    BoxCaller2(flag);
    EcaCaller();
}
