// Text stand-ins for the wave-3 HUD drivers (hud_016, awards, ...). Include after hud_standins.h.
#include "cg1/unicode.h"
#include "common/pin.h"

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
void Utf8ToUnicode(UTF16 *dst, const char *src, int size)
{
    CONV_STACK(size);
    g_u8Dst = dst;
    Utf8Sink(1, src);
    g_u8Clobber();
    g_u8Sink += size;
}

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

// ---- 0x1C0F50 font text width (font=EDI, text=EDX, ret XMM0; uses XMM0/XMM1 only) and
//      0x1C1B20 CHudSprite::SetFontText (this=ESI, font=EAX, height=XMM2, 5 stack, ret 0x14).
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

void CHudSprite::SetFontText(CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                             const CVec4 *colour, const wchar_t *text, HudDrawFn draw, float height)
{
    CONV_STACK(anchor);
    CONV_STACK(pivot);
    CONV_STACK(colour);
    CONV_STACK(text);
    CONV_STACK(draw);
    float w = HudFontTextWidth(font, text);
    *(CFont **)&u = font;
    *(const wchar_t **)&v = text;
    *(float *)((char *)this + 0x28) = 1.0f / w;
    float sx = w * height;
    CVec2 off(pivot->x * sx, pivot->y * height);
    pos = CVec2(anchor->x - off.x, anchor->y - off.y);
    size = CVec2(sx, height);
    this->colour = *colour;
    this->draw = draw;
}

void HudDrawFontText(CHudSprite *spr, void *ctx) { spr->v = 4.0f; }
HudDrawFn g_hudFontTextDraw = HudDrawFontText;

// ---- 0x1B2DF0 WStrCpy (dst=EAX, src=ECX), returning the end of the copy.
wchar_t *WStrCpyEnd(wchar_t *dst, const wchar_t *src)
{
    *dst = *src;
    while (*src != 0) {
        src++;
        dst++;
        *dst = *src;
    }
    return dst;
}
