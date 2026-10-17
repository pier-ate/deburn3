// Stand-in for CHudSprite::SetPromptText for src/frontend/widgets/C_vt_003AB500.cpp (its own file:
// hud/hudwidget.h's CFont clashes with render/eatrax.h that widget_standins.h pulls in).
#include "frontend/fetally.h"
#include "frontend/feicons.h"
#include "common/conv.h"

static void (*volatile g_promptClob)();
static volatile int g_promptSink;
// 0x5AA60 CHudSprite::SetPromptText (font=EAX, text=ECX, this=EDI, 9 on the stack, ret 0x24).
static volatile float g_promptSinkF;
void CHudSprite::SetPromptText(CFont *font, const wchar_t *text, const CVec2 *volatile pos, const CVec2 *volatile pivot,
                               const CVec4 *volatile colour, int a, int b, int c, float height, int d,
                               float maxWidth)
{
    // esc52: volatile pointer params (no CONV_STACK) so the caller's locals don't escape
    CONV_STACK(a); CONV_STACK(b);
    CONV_STACK(c); CONV_STACK(height); CONV_STACK(d); CONV_STACK(maxWidth);
    g_promptSink = *(int *)font;
    g_promptSink += *text;
    g_promptClob();
    // esc196: read pos/pivot/colour (the real one does); unread, LTCG dropped all three params and the caller's
    // pos/pivot stores (E46D0 45 insns vs 66, ret 0x18 vs 0x24).
    g_promptSinkF = pos->x + pos->y + pivot->x + pivot->y + colour->x;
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
