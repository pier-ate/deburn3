// Stand-in for CHudSprite::SetPromptText for src/frontend/widgets/C_vt_003AB558.cpp (its own file:
// hud/hudwidget.h's CFont clashes with render/eatrax.h that widget_standins.h pulls in).
#include "frontend/fetally.h"
#include "frontend/feicons.h"
#include "common/conv.h"

static void (*volatile g_prompt558Clob)();
static volatile int g_prompt558Sink;
// 0x5AA60 CHudSprite::SetPromptText (font=EAX, text=ECX, this=EDI, 9 on the stack, ret 0x24).
static volatile float g_prompt558SinkF;
void CHudSprite::SetPromptText(CFont *font, const wchar_t *text, const CVec2 *pos, const CVec2 *pivot,
                               const CVec4 *colour, int a, int b, int c, float height, int d,
                               float maxWidth)
{
    CONV_STACK(pos); CONV_STACK(pivot); CONV_STACK(colour); CONV_STACK(a); CONV_STACK(b);
    CONV_STACK(c); CONV_STACK(height); CONV_STACK(d); CONV_STACK(maxWidth);
    g_prompt558Sink = *(int *)font;
    g_prompt558Sink += *text;
    g_prompt558Clob();
    g_prompt558SinkF = *(float *)font;
    g_prompt558SinkF = *(float *)font + 1.0f;
    g_prompt558SinkF = *(float *)font + 2.0f;
    g_prompt558SinkF = *(float *)font + 3.0f;
    g_prompt558SinkF = *(float *)font + 4.0f;
    this->colour.x = 1.0f;
    this->pos.x = 2.0f;
    for (int i = 0; i < g_prompt558Sink; i++)
        g_prompt558Clob();
}

