// Stand-ins for src/frontend/widgets/totalwins.cpp's LayoutTexts (p243_fe; 0xCD5E0).
#include "core/inobject.h"
#include "frontend/totalwins.h"
#include "cg1/wstring.h"
#include "render/eatrax.h"
#include "common/conv.h"
#include "common/align.h"
#include "common/leafclob.h"
#include "game/b3game.h"
#include "render/graphicsmgr.h"

static void (*volatile g_lyClob)();
static volatile int g_lySink[8];

#define g_playerNames IN_OBJECT(g_game, 0x28934, UTF16 (*)[4][18])  // 0x004CFAD4
CB3Game g_game;                         // 0x004A71A0 (f42d: the two numbers are g_game.crashSetup2P + 0x1C8)
CVec2 g_fe_407880 = CVec2(1.2f, 1.2f);
void *volatile g_lyEscape[] = { g_playerNames, &g_game, &g_frontEndShared.m_selected, &g_frontEndShared.m_caption, &g_graphicsManager.m_font };

static void DrawA(CFeSpriteDef *spr, void *ctx) { g_lySink[0] = (int)spr; }
static void DrawB(CFeSpriteDef *spr, void *ctx) { g_lySink[1] = (int)spr; }
static void DrawC(CFeSpriteDef *spr, void *ctx) { g_lySink[2] = (int)spr; }
PFN_FeSpriteDraw const g_2dTextDraw[] = { DrawA, DrawB, DrawC };

// 0x1B2EF0 IntToWStr: dst=EAX, value=ECX, minDigits and separator on the stack (caller-pop).
// (esc363: string/wstring's matched body still had dst on the stack here and 0xCD5E0 stayed 143: caller-decided.)
#include "common/inttowstr_comdat.h"

// 0x1C1B20 CFeSpriteDef::SetupFontText (real body, as in messagebox.drv.cpp).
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
void CFeSpriteDef::SetupFontText(float height, CFont *font, const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw draw)
{
    float w = MeasureFontText(font, text);
    *(CFont **)&invSize.x = font;
    *(const unsigned short **)&invSize.y = text;
    *(float *)&drawData = 1.0f / w;
    float sw = w * height;
    CVec2 sz(sw, height);
    CVec2 off(pivot->x * sw, pivot->y * height);
    pos = CVec2(anchor->x - off.x, anchor->y - off.y);
    size = sz;
    this->colour = *colour;
    this->draw = draw;
    __asm xorps xmm3, xmm3
}
