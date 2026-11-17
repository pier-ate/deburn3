// Stand-in callees for src/hud/hud_006.cpp (shared definitions in hud_standins.h).
#define HUD_SETTEXT_OWN
#define HUD_STRICMP_NOGL    // esc690: _stricmp in hud_006.stricmp.nogl.cpp (esc539 / esc689 rule 1)
#include "hud_standins.h"
#include "common/pin.h"                // ASM_OPAQUE (esc41, R6d)

// ---- 0xF68E0 SetText: this and 7 more on the stack (ret 0x20), text=EAX, pivot=ECX (esc427: awards'
// esc425 form; the shared body took this in EBX and ret 0x1c here).
// esc691: the real body (an extra case file including src/frontend/render/render_004.cpp, as awards.settext.cpp)
// was tried and rejected: 0x51230 24 -> 91 (define H6_SETTEXT_REAL and add the case file to re-test).
#ifndef H6_SETTEXT_REAL
int g_h6SetTextSink;
void (*volatile g_h6SetTextFp)();
void CFeSprite::SetText(const CVec2 *volatile pos, const CVec4 *volatile colour, const CVec4 *volatile colour2,
                        float height, float scale, unsigned char flags, float maxWidth, const CVec2 *pivot,
                        const wchar_t *text)
{
    CONV_STACK_THIS(); CONV_STACK(height); CONV_STACK(pos);
    CONV_STACK(scale); CONV_STACK(flags); CONV_STACK(maxWidth);
    g_h6SetTextSink = (int)text;
    g_h6SetTextSink += (int)pivot;
    g_h6SetTextFp();
    CHudSprite *spr = (CHudSprite *)this;
    spr->pos = *pos;
    spr->colour = *colour;
    spr->colour.w = colour2->w + height + scale + maxWidth + flags;
}
#endif

// 0x4FCA0 lives in src/hud/hud_003.cpp; only its address is used here.
void HudDrawBoostIcon(CHudSprite *spr, void *ctx)
{ ASM_OPAQUE();
    spr->v = 4.0f;
}
