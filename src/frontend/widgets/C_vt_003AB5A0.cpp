// Button-prompt bar widget C_vt_003AB5A0 (g_widgetMgr+0xE70; config/tu_split.csv tu 305,
// 0xCBE40-0xCD350, .CRT$XCU segment 290: headers H1 H2 H3 H5 H4 H6, then this file's statics).
// p20_fe: the row layout helpers (0xCCF00, 0xCCFF0, 0xCD0A0) and the cursor poll (0xCD2A0).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "net/fesprites.h"
#include "game/raceobj.h"
#include "common/conv.h"

// Row metrics (.data, 0x4077D0..0x4077DC): label/icon padding and the icon size.
float g_promptPadX = 4.0f;              // 0x004077D0
float g_promptPadY = 4.0f;              // 0x004077D4
float g_promptIconW = 42.0f;            // 0x004077D8 (+ g_promptIconH: a CVec2 for SetImage)
float g_promptIconH = 32.0f;            // 0x004077DC (row pitch)
extern CTexture *g_promptIconTex[];     // 0x004645EC (one texture per row)

// Per-TU statics (.CRT$XCU dynamic initialisers: 0x570CC4, 0x570C84, 0x570C8C).
static float kPromptScale = 0.6f;
static float kBarEdge = 640.0f;
static float kBarSlide = kPromptScale * 40.0f + g_promptPadX;

void DrawFeMenuText(CFeSpriteDef *spr, void *ctx);      // 0x000F29B0

// FUNCTION: 0x000ccf00
// Row `index`'s label: font text at (x, row y), 40 high and bold when flag, else 30.
void C_vt_003AB5A0::PlaceLabel(int index, float x, bool flag)
{
    float y;
    if (Raw<char>(0x94) == 8)
        y = (float)index * 40.0f + Raw<float>(0x50);
    else
        y = (g_promptIconH + 2.0f) * (float)index + Raw<float>(0x50);
    float height;
    int style;
    if (flag) {
        style = 1;
        Raw<float>(0x5C) = 0.0f;
        height = 40.0f;
    } else {
        height = 30.0f;
        style = 0;
    }
    CFeSpriteDef *spr = Raw<CFeSpriteDef *>(0x20 + index * 4);
    CVec2 pivot(0.5f, 0.5f);
    CVec2 anchor(x, y);
    spr->SetupFontText(g_font, &anchor, &pivot, &(&g_feFade.colour)[style],
                       Raw<const unsigned short *>(0x10 + index * 8), DrawFeMenuText, height);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->m_2C = -1.0f;
}

// FUNCTION: 0x000ccff0
// Row `index`'s icon: a g_promptIconW x g_promptIconH image of the row's texture.
void C_vt_003AB5A0::PlaceIcon(int index, float x)
{
    float y;
    if (Raw<char>(0x94) == 8)
        y = (float)index * 40.0f + Raw<float>(0x50);
    else
        y = (g_promptIconH + 2.0f) * (float)index + Raw<float>(0x50);
    CVec2 uv1(1.0f, 1.0f);
    CVec2 uv0(0.0f, 0.0f);
    CVec2 pivot(0.5f, 0.5f);
    CVec2 pos(x, y);
    Raw<CFeSprite *>(0x28 + index * 4)->SetImage(&pos, &pivot, (const CVec2 *)&g_promptIconW,
                                                 (const CVec4 *)g_feCameraTarget,
                                                 g_promptIconTex[index], &uv0, &uv1, 0);
}

// FUNCTION: 0x000cd0a0
// Slides the highlight bar to the cursor row (t = 0..1 between the bar's edge and the row's width).
void C_vt_003AB5A0::MoveBar(float t)
{
    int row = Raw<unsigned short>(0x0C);
    char mode = Raw<char>(0x94);
    float half = 0.0f;
    CFeSpriteDef *spr;
    float top;
    if (mode == 8) {
        spr = Raw<CFeSpriteDef *>(0x28 + row * 4);
        top = spr->size.x + kBarSlide;
    } else {
        spr = Raw<CFeSpriteDef *>(0x20 + row * 4);
        top = spr->size.x + kBarSlide;
        half = kBarSlide * 0.5f;
    }
    t = (top - kBarEdge) * t + kBarEdge;
    CVec2 pivot(0.0f, 0.5f);
    float y;
    if (mode == 8)
        y = (float)row * 40.0f + Raw<float>(0x50);
    else
        y = (g_promptIconH + 2.0f) * (float)row + Raw<float>(0x50);
    CVec2 anchor(0.0f, y);
    Raw<CFeSpriteSetup *>(0x44)->SetupBar(&anchor, &pivot, ((kBarEdge - t) + half) * 0.5f, t,
                                          (const CVec4 *)g_feCameraTarget, kBarEdge);
}

// FUNCTION: 0x000cd2a0
// Moves the cursor with up/down and returns the chosen prompt's result (15 = nothing).
int C_vt_003AB5A0::Poll(char player, bool accept)
{
    CONV_STACK(player);
    if (!m_active)
        return 15;
    if (g_race.input.MenuUp(player) && Raw<unsigned short>(0x0C) != 0) {
        Raw<unsigned short>(0x0C) = Raw<unsigned short>(0x0C) - 1;
        return 15;
    }
    if (g_race.input.MenuDown(player) && Raw<unsigned short>(0x0C) + 1 < Raw<unsigned short>(0x0E)) {
        Raw<unsigned short>(0x0C) = Raw<unsigned short>(0x0C) + 1;
        return 15;
    }
    bool pressed;
    if (!accept)
        pressed = g_race.input.MenuSelect(player);
    else
        pressed = g_race.input.MenuAccept(player);
    if (!pressed)
        return 15;
    char mode = Raw<char>(0x94);
    if (mode != 8)
        return (&g_promptButtons[mode].first)[Raw<unsigned short>(0x0C)];
    return Raw<unsigned short>(0x0C) + 6;
}
