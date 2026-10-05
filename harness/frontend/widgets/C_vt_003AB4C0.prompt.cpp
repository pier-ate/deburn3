// Stand-in for CHudSprite::SetPromptText for src/frontend/widgets/C_vt_003AB4C0.cpp (its own file:
// hud/hudwidget.h's CFont clashes with render/eatrax.h that widget_standins.h pulls in).
#include "frontend/fetally.h"
#include "frontend/feicons.h"
#include "common/conv.h"

static void (*volatile g_promptClob)();
static volatile int g_promptSink;
// 0x5AA60 CHudSprite::SetPromptText (font=EAX, text=ECX, this=EDI, 9 on the stack, ret 0x24).
static volatile float g_promptSinkF;
void CHudSprite::SetPromptText(CFont *font, const wchar_t *text, const CVec2 *pos, const CVec2 *pivot,
                               const CVec4 *colour, int a, int b, int c, float height, int d,
                               float maxWidth)
{
    CONV_STACK(pos); CONV_STACK(pivot); CONV_STACK(colour); CONV_STACK(a); CONV_STACK(b);
    CONV_STACK(c); CONV_STACK(height); CONV_STACK(d); CONV_STACK(maxWidth);
    g_promptSink = *(int *)font;
    g_promptSink += *text;
    g_promptClob();
    g_promptSinkF = *(float *)font;
    g_promptSinkF = *(float *)font + 1.0f;
    g_promptSinkF = *(float *)font + 2.0f;
    g_promptSinkF = *(float *)font + 3.0f;
    g_promptSinkF = *(float *)font + 4.0f;
    this->colour.x = 1.0f;
    this->pos.x = 2.0f;
    for (int i = 0; i < g_promptSink; i++)
        g_promptClob();
}

#include "frontend/fecommon.h"
char g_feCameraTarget[16];
void *volatile g_prompt4C0Esc[] = { &g_feCameraTarget };
