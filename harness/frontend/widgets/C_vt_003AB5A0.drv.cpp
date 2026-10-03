// Harness driver for src/frontend/widgets/C_vt_003AB5A0.cpp.
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "net/fesprites.h"
#include "render/eatrax.h"
#include "game/raceobj.h"
#include "common/conv.h"
#include "common/pin.h"
#include "frontend/widgets/widget_standins.h"

extern "C" int __cdecl _purecall() { return 0; }
CTextBank *g_textBank;
CPromptButtons g_promptButtons[16];
int            g_buttonTextIds[10];
CFont     *g_font;
CFeFade    g_feFade;
char       g_feCameraTarget[16];
CRaceObj   g_race;
CTexture  *g_promptIconTex[4];
static volatile float g_fsink[8];
void *volatile g_esc5A0[] = { &g_feFade, g_feCameraTarget, &g_race, g_promptIconTex };

void C_vt_003AB5A0::SetPromptTexts(int, const unsigned short *, const unsigned short *,
                                   const unsigned short *, int, bool) { g_feSink[9] = 1; }
void C_vt_003AB5A0::Slot0(int arg) { g_feSink[0] = arg; }
void C_vt_003AB5A0::Release() { g_feSink[1] = 1; }

void DrawFeMenuText(CFeSpriteDef *spr, void *ctx) { g_feSink[4] = (int)spr; }
void *volatile g_pinDraw = (void *)&DrawFeMenuText;

// 0x1C1B20 CFeSpriteDef::SetupFontText (real body, as in C_vt_003AB538.drv.cpp).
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

// 0xFB810 CFeSpriteSetup::SetupBar: the real body.
float g_barHeight;
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { g_feSink[7] = (int)spr; }
#include "../../../src/net/net_005.cpp"

// 0x1C19A0 CFeSprite::SetImage: the real body.
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_feSink[8] = (int)spr; }
#include "frontend/widgets/fe_setimage.h"

C_vt_003AB5A0 g_w5A0;

__declspec(noinline) void RowCallerA(int i, float x)
{
    FE_ALIGNED_FRAME();
    g_w5A0.PlaceLabel(i, x, false);
    g_w5A0.PlaceIcon(i, x);
    g_w5A0.MoveBar(x);
}
__declspec(noinline) void RowCallerB(int i, float x)
{
    FE_ALIGNED_FRAME();
    g_w5A0.PlaceLabel(i, 320.0f, false);
    g_w5A0.PlaceLabel(i, 320.0f, true);
    g_w5A0.PlaceIcon(i, 320.0f);
    g_w5A0.MoveBar(x);
}

extern "C" __declspec(dllexport) int HarnessEntry(int i, float x, char player, bool accept)
{
    RowCallerA(i, x);
    RowCallerB(i, x);
    return g_w5A0.Poll(player, accept);
}
