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
void CFeSpriteDef::SetupFontText(CFont *font, const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour,
                                 const unsigned short *text, PFN_FeSpriteDraw draw, float height)
{
    g_tpStubSink[2] = (void *)text;
}
#endif
