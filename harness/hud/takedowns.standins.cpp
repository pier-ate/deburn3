// Stand-in callees for src/hud/takedowns.cpp (shared definitions in hud_standins.h).
#define HUD_SETTEXT_OWN
#define AW_SETTEXT_REAL
#include "hud_standins.h"

// ---- 0xF68E0 SetText: this and 7 more on the stack (ret 0x20), text=EAX, pivot=ECX (hud/scorelist's form, esc425:
// the shared body took this in EBX here, 0x5A010 pushed one argument fewer).
#ifndef AW_SETTEXT_REAL
int g_awSetTextSink;
void (*volatile g_awSetTextFp)();
void CFeSprite::SetText(const CVec2 *volatile pos, const CVec2 *pivot, const CVec4 *volatile colour, const CVec4 *volatile colour2, float height, float scale, const wchar_t *text, unsigned char flags, float maxWidth)
{
    CONV_STACK_THIS(); CONV_STACK(height); CONV_STACK(pos);
    CONV_STACK(scale); CONV_STACK(flags); CONV_STACK(maxWidth);
    g_awSetTextSink = (int)text;
    g_awSetTextSink += (int)pivot;
    g_awSetTextFp();
    CHudSprite *spr = (CHudSprite *)this;
    spr->pos = *pos;
    spr->colour = *colour;
    spr->colour.w = colour2->w + height + scale + maxWidth + flags;
}
#endif
#define HUD_FONTTEXT_GAMEBODY
#define HUD_UTF8_OWN                    // Utf8ToUnicode: the real unicode.cpp, in takedowns.settext.cpp
#include "hud_text_standins.h"

HudDrawFn *volatile g_escFontTextDraw = &g_hudFontTextDraw;     // h16d: read again at each use, as in the game

// ---- 0x1B2DF0 WStrCopy (dst=EAX, src=ECX), returning the end of the copy (real body, wstring.cpp).
unsigned short *WStrCopy(unsigned short *dst, const unsigned short *src)
{
    *dst = *src;
    while (*src != 0) {
        src++;
        dst++;
        *dst = *src;
    }
    return dst;
}
