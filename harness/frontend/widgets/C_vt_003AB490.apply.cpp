// Callee stand-ins of FeTitleApplyStyle (0xC8CD0) for src/frontend/widgets/C_vt_003AB490.cpp (own file: hudwidget.h's
// CFont clashes with eatrax.h, which the driver pulls in).
#include "hud/hudwidget.h"
#include "hud/timerwidget.h"
#include "cg1/unicode.h"
#include "common/conv.h"

static void (*volatile g_applyClob)();
static volatile int g_applySink;
static volatile float g_applySinkF;
// 0x1B2C60 Utf8ToUnicode: the real body, in CB3HeadingComponent.unicode.cpp.
// 0x5A920: dst=EAX, src=ECX, size and lastWord on the stack, caller-pop; a leaf.
void FormatTitleText(wchar_t *dst, const wchar_t *src, int size, bool lastWord)
{
    CONV_STACK(size);
    CONV_STACK(lastWord);
    dst[0] = src[0];
    dst[size - 1] = lastWord;
    __asm { xor ecx, ecx } __asm { xor edx, edx }   // esc189: integer scratch only; the game's callers keep XMM across it (0xC4170)
}
// 0x5AA60 CHudSprite::SetPromptText (font=EAX, text=ECX, this=EDI, 9 on the stack, ret 0x24).
void CHudSprite::SetPromptText(CFont *font, const wchar_t *text, const CVec2 *pos, const CVec2 *pivot,
                               const CVec4 *colour, int a, int b, int c, float height, int d, float maxWidth)
{
    CONV_STACK(pos); CONV_STACK(pivot); CONV_STACK(colour); CONV_STACK(a); CONV_STACK(b);
    CONV_STACK(c); CONV_STACK(height); CONV_STACK(d); CONV_STACK(maxWidth);
    g_applySink = *(int *)font;
    g_applySink += *text;
    g_applyClob();
    g_applySinkF = *(float *)font;
    this->colour.x = 1.0f;
    this->pos.x = 2.0f;
    for (int i = 0; i < g_applySink; i++)
        g_applyClob();
}
