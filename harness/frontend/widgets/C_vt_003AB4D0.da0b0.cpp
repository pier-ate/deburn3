// Callee stand-ins of CB3SatNavComponent::Func_DA0B0 (0xDA0B0): CHudSprite::SetPromptText (0x5AA60) and
// FormatTitleText (0x5A920). Own file: hud/hudwidget.h's CFont clashes with render/eatrax.h that
// widget_standins.h pulls in (same reason as C_vt_003AB478.prompt.cpp).
#include "frontend/fetally.h"
#include "frontend/feicons.h"
#include "frontend/C_vt_003AB5D8.h"
#include "hud/timerwidget.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"

static void (*volatile g_pa0Clob)();
static volatile int g_pa0Sink[4];
static volatile float g_pa0SinkF;

// 0x5A920: dst=EAX, src=ECX, size and lastWord on the stack, caller-pop; a leaf.
void FormatTitleText(wchar_t *dst, const wchar_t *src, int size, bool lastWord)
{
    CONV_STACK(size);
    CONV_STACK(lastWord);
    dst[0] = src[0];
    dst[size - 1] = lastWord;
}

// 0x5AA60 CHudSprite::SetPromptText (font=EAX, text=ECX, this=EDI, 9 on the stack, ret 0x24).
void CHudSprite::SetPromptText(CFont *font, const wchar_t *text, const CVec2 *pos, const CVec2 *pivot,
                               const CVec4 *colour, int a, int b, int c, float height, int d, float maxWidth)
{
    ALIGN_NEED();
    CONV_STACK(pos); CONV_STACK(pivot); CONV_STACK(colour); CONV_STACK(a); CONV_STACK(b);
    CONV_STACK(c); CONV_STACK(height); CONV_STACK(d); CONV_STACK(maxWidth);
    g_pa0Sink[0] = *(int *)font;
    g_pa0Sink[0] += *text;
    g_pa0Clob();
    g_pa0SinkF = *(float *)font;
    g_pa0SinkF = *(float *)font + 1.0f;
    this->colour.x = 1.0f;
    this->pos.x = 2.0f;
    for (int i = 0; i < g_pa0Sink[0]; i++)
        g_pa0Clob();
}
