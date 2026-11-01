// Stand-ins for the 2D library's text metrics (0x1C3380, 0x1C34A0; render2d_005, not decompiled).
#include "frontend/fetextpos.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"
#include "common/align.h"

static void (*volatile g_tpClob)();
static volatile int g_tpSink[8];
static volatile float g_tpF, g_tpF2;

// 0x1C3380: text and out on the stack, index=EDI, ret 8; returns out.
#include "fetextcharpos_real.h"     // esc186: the real leaf body (was a g_tpClob stand-in)

// 0x1C34A0: out=EAX, index=EDX, text on the stack, ret 4; returns out.
// esc285: the real leaf body (MATCH in src/cg1/render2d/render2d_005.cpp; keep in step), was an
// opaque g_tpSink stand-in.
CVec2 * __stdcall FeTextCharSize(CFeSpriteDef *text, CVec2 *out, int index)
{
    CFeTextLayout *lay = *(CFeTextLayout **)&text->textScale;
    if (!lay || index < 0 || index > lay->lines) {
        out->x = 0.0f;
        out->y = 0.0f;
        return out;
    }
    CFeTextMetric *rows = lay->rows;
    CFeTextMetric *cv = lay->colv;
    CVec2 r;
    r.y = rows[index].b;
    r.x = cv[0].b;
    int n = lay->cols;
    for (int i = 1; i < n; i++) {
        r.x += cv[i].a;
        r.x += cv[i].b;
    }
    *out = r;
    return out;
}

#include "frontend/widgetmgr.h"
#include "hud/hudwidget.h"
#include "common/align.h"
static volatile float g_tbF, g_tbF2, g_pF;
// esc25: stand-ins for the callees of the real 0xEDAF0 body.
// 0x1C2790 CFeSpriteDef::SetupTextBox: this=ESI (direct), height=XMM6, 7 on the stack, ret 0x1C.
void CFeSpriteDef::SetupTextBox(float height, const CVec2 *pos, const CVec2 *pivot, const CFeFade *fade,
                                const unsigned short *text, const void *params, int a, int b)
{
    g_tbF = height;
    XmmBusy6();
    g_tbF2 = height;
    CONV_STACK(pos); CONV_STACK(pivot); CONV_STACK(fade); CONV_STACK(text); CONV_STACK(params);
    CONV_STACK(a); CONV_STACK(b);
    ALIGN_NEED();
    g_tpClob();
    g_tpSink[5] = *(char *)this;
    g_tpSink[6] = ((char *)this)[9];
}
// 0x5AA60 CHudSprite::SetPromptText (font=EAX, text=ECX, this=EDI, 9 on the stack, ret 0x24; body from
// harness/hud/hud_prompt_standins.h).
void CHudSprite::SetPromptText(CFont *font, const wchar_t *text, const CVec2 *pos, const CVec2 *pivot,
                               const CVec4 *colour, int a, int b, int c, float height, int d,
                               float maxWidth)
{
    CONV_STACK(pos);
    CONV_STACK(pivot);
    CONV_STACK(colour);
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(c);
    CONV_STACK(height);
    CONV_STACK(d);
    CONV_STACK(maxWidth);
    g_tpSink[7] = (int)font->baseline;
    g_tpSink[7] += *text;
    g_tpClob();
    g_pF = font->baseline;
    g_pF = font->baseline + 1.0f;
    g_pF = font->baseline + 2.0f;
    g_pF = font->baseline + 3.0f;
    g_pF = font->baseline + 4.0f;
    this->colour.x = 1.0f;
    this->pos.x = 2.0f;
    for (int i = 0; i < g_tpSink[7]; i++)
        g_tpClob();
}
