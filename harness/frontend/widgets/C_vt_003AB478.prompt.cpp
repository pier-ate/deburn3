// Callee stand-ins of C_vt_003AB478::Func_B8BC0 (0xB8BC0): CHudSprite::SetPromptText (0x5AA60), CFeSprite::SetText
// (0xF68E0) and MeasurePromptText (0x5DFD0). Own file: hud/hudwidget.h's CFont clashes with render/eatrax.h that
// widget_standins.h pulls in (same reason as CB3PostEventComponent.prompt.cpp).
#include "frontend/fetally.h"
#include "frontend/feicons.h"
#include "frontend/C_vt_003AB5D8.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"

static void (*volatile g_p478Clob)();
static volatile int g_p478Sink[8];
static volatile float g_p478SinkF;

// 0x5AA60 CHudSprite::SetPromptText (font=EAX, text=ECX, this=EDI, 9 on the stack, ret 0x24).
void CHudSprite::SetPromptText(CFont *font, const wchar_t *text, const CVec2 *pos, const CVec2 *pivot,
                               const CVec4 *colour, int a, int b, int c, float height, int d, float maxWidth)
{
    CONV_STACK(pos); CONV_STACK(pivot); CONV_STACK(colour); CONV_STACK(a); CONV_STACK(b);
    CONV_STACK(c); CONV_STACK(height); CONV_STACK(d); CONV_STACK(maxWidth);
    g_p478Sink[0] = *(int *)font;
    g_p478Sink[0] += *text;
    g_p478Clob();
    g_p478SinkF = *(float *)font;
    g_p478SinkF = *(float *)font + 1.0f;
    g_p478SinkF = *(float *)font + 2.0f;
    g_p478SinkF = *(float *)font + 3.0f;
    g_p478SinkF = *(float *)font + 4.0f;
    this->colour.x = 1.0f;
    this->pos.x = 2.0f;
    for (int i = 0; i < g_p478Sink[0]; i++)
        g_p478Clob();
}

// 0xF68E0 CFeSprite::SetText: this and 7 more on the stack (ret 0x20), text=EAX, pivot=ECX.
void CFeSprite::SetText(const CVec2 *pos, const CVec4 *colour, const CVec4 *colour2, float height,
                        float scale, unsigned char flags, float maxWidth, const CVec2 *pivot,
                        const unsigned short *text)
{
    ALIGN_NEED();
    CONV_STACK_THIS(); CONV_STACK(pos); CONV_STACK(colour); CONV_STACK(colour2); CONV_STACK(height);
    CONV_STACK(scale); CONV_STACK(flags); CONV_STACK(maxWidth);
    g_p478Sink[1] = (int)text;
    g_p478Sink[2] = (int)pivot;
    g_p478Clob();
    this->pos = *pos;
    this->colour = *colour;
    this->colour.w = colour2->w + height + scale + maxWidth + flags;
}

// 0x5DFD0 MeasurePromptText: scale=EAX, view on the stack, caller-pop; an EBP frame holding an 8-aligned local.
struct CPromptTextView;
int MeasurePromptText(const CVec2 *scale, CPromptTextView *view)
{
    CONV_STACK(view);
    ALIGN_NEED();
    g_p478Sink[3] = (int)scale;
    // esc186: the game's 0x5DFD0 is a leaf: asm clobbers instead of g_p478Clob() (esc184's form)
    __asm { xorps xmm0, xmm0 }
    __asm { xorps xmm1, xmm1 }
    __asm { xorps xmm2, xmm2 }
    __asm { xorps xmm3, xmm3 }
    __asm { xorps xmm4, xmm4 }
    __asm { xorps xmm5, xmm5 }
    __asm { xorps xmm6, xmm6 }
    __asm { xorps xmm7, xmm7 }
    __asm { xor ecx, ecx }
    __asm { xor edx, edx }
    g_p478Sink[4] = (int)view;
    return g_p478Sink[5];
}
struct CHudSprite;
void PromptDrawA(CHudSprite *spr, void *ctx) { ASM_OPAQUE(); g_p478Sink[6] = (int)spr; }
float g_hudPromptTable[16];
struct CUiFadeEntry { float a, b; };
CUiFadeEntry g_uiFadeTable[16];
void *volatile g_p478Esc[] = { g_hudPromptTable, g_uiFadeTable, (void *)&PromptDrawA };
