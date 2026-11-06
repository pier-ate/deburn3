// Stand-ins for src/frontend/widgets/C_vt_003AB580.cpp's LayoutTexts (p243_fe; 0xCD5E0).
#include "frontend/C_vt_003AB580.h"
#include "cg1/wstring.h"
#include "render/eatrax.h"
#include "common/conv.h"
#include "common/align.h"
#include "common/leafclob.h"

static void (*volatile g_lyClob)();
static volatile int g_lySink[8];

UTF16 g_playerNames[4][18];
int   g_fe_4D4960[2];
CVec4 g_feColourSelected;
CVec4 g_feCaptionColour;
CVec2 g_fe_407880 = CVec2(1.2f, 1.2f);
CFont *g_font;
void *volatile g_lyEscape[] = { g_playerNames, g_fe_4D4960, &g_feColourSelected, &g_feCaptionColour, &g_font };

static void DrawA(CFeSpriteDef *spr, void *ctx) { g_lySink[0] = (int)spr; }
static void DrawB(CFeSpriteDef *spr, void *ctx) { g_lySink[1] = (int)spr; }
static void DrawC(CFeSpriteDef *spr, void *ctx) { g_lySink[2] = (int)spr; }
PFN_FeSpriteDraw const g_2dTextDraw[] = { DrawA, DrawB, DrawC };

// 0x1B2EF0 IntToWStr: dst=EAX, value=ECX, minDigits and separator on the stack (caller-pop).
// (esc363: string_001's matched body still had dst on the stack here and 0xCD5E0 stayed 143: caller-decided.)
UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    CONV_STACK(minDigits);
    CONV_STACK(separator);
    UTF16 digits[16];
    int length = 0;
    do {
        unsigned rest = value / 10;
        digits[length++] = (UTF16)(value - rest * 10 + '0');
        value = rest;
    } while (value != 0 && length < 12);
    for (int i = length; i < minDigits; i++)
        *dst++ = '0';
    while (length > 0)
        *dst++ = digits[--length] + separator;
    *dst = 0;
    // esc510: the game's callers keep no XMM value across IntToWStr (0xCD5E0 spills x to [ebp-0x10] and loads
    // its constants per iteration) although the game body uses none: XMM0-7 clobbered, as esc186's Utf8ToUnicode.
    CLOB_XMM0(); CLOB_XMM1(); CLOB_XMM2(); CLOB_XMM3();
    CLOB_XMM4(); CLOB_XMM5(); CLOB_XMM6(); CLOB_XMM7();
    return dst;
}

// 0x1C1B20 CFeSpriteDef::SetupFontText (real body, as in C_vt_003AB5A0.drv.cpp).
static __declspec(noinline) float MeasureFontText(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}
void CFeSpriteDef::SetupFontText(CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                                 const CVec4 *colour, const unsigned short *text,
                                 PFN_FeSpriteDraw draw, float height)
{
    float w = MeasureFontText(font, text);
    *(CFont **)&invSize.x = font;
    *(const unsigned short **)&invSize.y = text;
    *(float *)&m_28 = 1.0f / w;
    float sw = w * height;
    CVec2 sz(sw, height);
    CVec2 off(pivot->x * sw, pivot->y * height);
    pos = CVec2(anchor->x - off.x, anchor->y - off.y);
    size = sz;
    this->colour = *colour;
    this->draw = draw;
    __asm xorps xmm3, xmm3
}
