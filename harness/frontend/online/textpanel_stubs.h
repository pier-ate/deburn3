// Stubs for the folded arms of C_vt_003AB550::ShowTextPanel / BuildText (include/frontend/textpanel.h,
// match_m24). The online screens always call them with mode = true, so the prompt-text and font-text
// arms are dead, but LTCG still resolves their references. Include from exactly one harness file per TU.
#ifndef HARNESS_TEXTPANEL_STUBS_H
#define HARNESS_TEXTPANEL_STUBS_H
#include "frontend/textpanel.h"

static void *volatile g_tpStubSink[4];
char g_feCameraTarget[16];
static void TextPanelDrawStub(CFeSpriteDef *spr, void *ctx) { g_tpStubSink[0] = spr; }
PFN_FeSpriteDraw const g_2dTextDrawB[] = { TextPanelDrawStub, TextPanelDrawStub };
void CHudSprite::SetPromptText(CFont *font, const unsigned short *text, const CVec2 *pos, const CVec2 *pivot,
                               const CVec4 *colour, int a, int b, int c, float h, int d, float e)
{
    g_tpStubSink[1] = (void *)text;
}
// esc352: convention DIFF (builds regs[eax] caller-pop; game 0x1C1B20 this=ESI font=EAX height=XMM2, ret 0x14)
// but kept: the game body here (leaf 0x1C0F50 + SetupFontText) gave C_vt_003ABE74 787 -> 759 yet cost its
// 0xAA2F0 MATCH (0 -> 5) and C_vt_003ABE7C 957 -> 971 (0x9CB60 777 -> 791); 6 other includers unchanged.
void CFeSpriteDef::SetupFontText(CFont *font, const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour,
                                 const unsigned short *text, PFN_FeSpriteDraw draw, float height)
{
    g_tpStubSink[2] = (void *)text;
#ifdef TP_FONTTEXT_CLOB
    // esc418: the game's set (0x1C1B20 writes xmm0,xmm1,xmm3,eax,ecx,edx; xmmclobber FEWER!: ours kept ECX)
    __asm { xorps xmm0, xmm0 } __asm { xorps xmm1, xmm1 } __asm { xorps xmm3, xmm3 }
    __asm { xor ecx, ecx } __asm { xor edx, edx }
#endif
}
#endif
