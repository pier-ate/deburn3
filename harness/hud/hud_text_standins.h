// Text stand-ins for the wave-3 HUD drivers (hud_016, awards, ...). Include after hud_standins.h.
#include "cg1/unicode.h"
#include "common/pin.h"
#include "frontend/feicons.h"           // CFeSpriteDef::SetupFontText (0x1C1B20 stand-in below)

// ---- 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX, size on the stack, caller-pop.
//      src is passed as the second argument of a pinned __fastcall sink, which makes it EDX.
static volatile int g_u8Sink;
static void (*volatile g_u8Clobber)();
static UTF16 *volatile g_u8Dst;
static void __fastcall Utf8Sink(int a, const char *src)
{
    g_u8Sink += *src + a;
}
PIN_FUNC(Utf8Sink);
// esc186: the real leaf body plus asm clobbers of XMM0-7 (0x5A010 200->197). The real body alone cost
// 0x5A010 200->294, 0x5A640 6->40: the callers then keep XMM values live across the call; the game's do not.
// h16d: the asm hides from the callers what the body reads and writes (0x5A010: harness 40, link 205). A driver
// that defines HUD_UTF8_OWN links the real src/cg1/string/unicode.cpp instead (awards.settext.cpp).
#ifndef HUD_UTF8_OWN
#define UTF8_REAL_XMM_CLOBBER
#include "cg1/string/utf8_real.h"
#endif

// ---- 0x1B2E20 WStrNCpy (dst=EAX, src=ECX, size on the stack): the matched body of
//      src/cg1/string/string_001.cpp.
UTF16 *WStrNCpy(UTF16 *dst, const UTF16 *src, int size)
{
    { const void *sizeAddr = &size; (void)sizeAddr; }
    UTF16 *last = dst + size - 1;
    *dst = *src;
    while (dst < last) {
        if (*src == 0)
            return dst;
        *++dst = *++src;
    }
    *last = 0;
    return last;
}

// ---- CRT _snprintf (0x243816, outside LTCG): cdecl, lets its pointers escape and writes the buffer.
//      esc689: a unit that calls it defines HUD_SNPRINTF_NOGL and carries the stand-in in a
//      <tu>.snprintf.nogl.cpp file (as HUD_STRICMP_NOGL, esc539): a /GL leaf body tells the caller exactly
//      what it reads and writes, and CB3HUDTimer::Refresh 0x5A640 then scheduled its m_shown store one
//      instruction early (6 -> MATCH with the non-LTCG copy, as in the whole-program link).
#ifdef HUD_SNPRINTF_NOGL
extern "C" int __cdecl _snprintf(char *buf, unsigned int n, const char *fmt, ...);
#else
static void *volatile g_snpEscape;
extern "C" int __cdecl _snprintf(char *buf, unsigned int n, const char *fmt, ...)
{
    g_snpEscape = buf;
    g_snpEscape = (void *)fmt;
    buf[0] = fmt[0];
    buf[n - 1] = 0;
    return 0;
}
PIN_FUNC(_snprintf);
#endif

// ---- 0x1C0F50 font text width (font=EDI, text=EDX, ret XMM0; uses XMM0/XMM1 only) and
//      0x1C1B20 CFeSpriteDef::SetupFontText (this=ESI, font=EAX, height=XMM2, 5 stack, ret 0x14).
//      Both are close copies of the game's bodies: the height survives the width call in XMM2.
struct CFontScale
{
    char  pad[8];
    float scale;                        // 0x08
};
static float HudFontTextWidth(CFont *font, const wchar_t *text)
{
    CFontGlyphs *f = (CFontGlyphs *)font;
    CGlyph *g = FindGlyph(f, *text);
    float w = 0.0f - g->left;
    for (text++; *text; text++) {
        w = g->width + w;
        g = FindGlyph(f, *text);
    }
    return (g->left + g->advance + w) * ((CFontScale *)font)->scale;
}

// esc68: the HUD callers call CFeSpriteDef::SetupFontText directly (the old CHudSprite::SetFontText
// view was an /ALTERNATENAME alias in the final link, which cost 0x1C1B20 its register convention).
void CFeSpriteDef::SetupFontText(CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                                 const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw drawFn,
                                 float height)
{
    CONV_STACK(anchor);
    CONV_STACK(pivot);
    CONV_STACK(colour);
    CONV_STACK(text);
    CONV_STACK(drawFn);
#ifdef HUD_FONTTEXT_GAMEBODY
    // esc297 opt-in: widget_standins.h's FE_FONTTEXT_GAMEBODY order (render2d_005's body: 1/w in XMM3, the
    // height kept in XMM2, nothing above XMM3), so callers may keep values in XMM4+ across the call.
    float w = HudFontTextWidth(font, (const wchar_t *)text);
    *(const unsigned short **)&invSize.y = text;
    *(CFont **)&invSize.x = font;
    float sw = height * w;
    *(float *)&m_28 = 1.0f / w;
    CVec2 off(*pivot * CVec2(sw, height));
    pos = *anchor - off;
    size = CVec2(sw, height);
    this->colour = *colour;
    this->draw = drawFn;
#else
    CHudSprite *s = (CHudSprite *)this;
    float w = HudFontTextWidth(font, (const wchar_t *)text);
    *(CFont **)&s->u = font;
    *(const unsigned short **)&s->v = text;
    *(float *)((char *)this + 0x28) = 1.0f / w;
    float sx = w * height;
    CVec2 off(pivot->x * sx, pivot->y * height);
    s->pos = CVec2(anchor->x - off.x, anchor->y - off.y);
    s->size = CVec2(sx, height);
    s->colour = *colour;
    s->draw = (HudDrawFn)drawFn;
#endif
}

void HudDrawFontText(CHudSprite *spr, void *ctx) { ASM_OPAQUE(); spr->v = 4.0f; }   // m30: original 0x1C5330 contains asm
HudDrawFn g_hudFontTextDraw = HudDrawFontText;

