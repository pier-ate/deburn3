// Stand-ins for src/frontend/widgets/C_vt_003AB4B0.cpp's Func_C4170 (own file: hud/hudwidget.h's
// CFont clashes with render/eatrax.h that widget_standins.h pulls in).
#include "frontend/loadscreen.h"
#include "frontend/feicons.h"
#include "hud/hudwidget.h"
#include "hud/timerwidget.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "common/conv.h"

static void (*volatile g_promptClob)();
static volatile int g_promptSink;
static volatile float g_promptSinkF;
CFont *g_font;
unsigned short *g_feTextHeap;
CFrontEndRequest g_frontEndRequest;
float g_fe_570510;
CVec4 g_fe_4A32C0;
void *volatile g_prompt4B0Esc[] = { &g_feTextHeap, &g_frontEndRequest, &g_fe_570510, &g_fe_4A32C0, &g_font };

// 0x5A920: dst=EAX, src=ECX, size and lastWord on the stack, caller-pop; a leaf.
void FormatTitleText(wchar_t *dst, const wchar_t *src, int size, bool lastWord)
{
    CONV_STACK(size);
    CONV_STACK(lastWord);
    dst[0] = src[0];
    dst[size - 1] = lastWord;
    __asm { xor ecx, ecx } __asm { xor edx, edx }   // esc189: integer scratch only; LEAF_CLOBBER's XMM part cost 0xC4170 24->68
}
// 0x5AA60 CHudSprite::SetPromptText (font=EAX, text=ECX, this=EDI, 9 on the stack, ret 0x24).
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
    this->colour.x = 1.0f;
    this->pos.x = 2.0f;
    for (int i = 0; i < g_promptSink; i++)
        g_promptClob();
}
