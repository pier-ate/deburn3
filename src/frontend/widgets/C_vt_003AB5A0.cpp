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
#include "core/conv.h"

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

// Prompt layout boxes (.data 0x4077A0..0x4077CC): three {x, y} pairs for the first layout pass
// and three for the retry when the rows overlap.
float g_promptLayoutA[6] = { 64.0f, 112.0f, 513.0f, 241.0f, 320.0f, 240.0f };    // 0x004077A0
float g_promptLayoutB[6] = { 64.0f, 80.0f, 513.0f, 321.0f, 320.0f, 240.0f };     // 0x004077B8

// FUNCTION: 0x000cbe40 ?SetPromptTexts@C_vt_003AB5A0@@QAEXHPBG00H_N@Z (NONMATCHING frame (and esp,-16), convention and control flow match; the game keeps this=EDI and g_feTextureId/style in ESI (we swap ESI/EDI), schedules the stores/constant loads differently, tail-merges the three D4700 arms differently and returns `mov al,1` (our decl is void); tried: tex local vs direct g_feTextureId, CVec2 temp vs float zero, CVec4 dead local for the frame)
// Shows a button-prompt bar: allocates the two layout sprites, lays the rows out (a second time
// with the other boxes when they overlap) and slides the overlay widget to fit the row count.
void C_vt_003AB5A0::SetPromptTexts(int prompt, const unsigned short *text,
                                   const unsigned short *button1, const unsigned short *button2,
                                   int style, bool flag)
{
    CONV_STACK(prompt);
    CONV_STACK(text);
    CONV_STACK(button1);
    CONV_STACK(button2);
    CONV_STACK(style);
    Raw<bool>(0x60) = flag;
    m_active = true;
    m_0B = false;
    Raw<char>(0x94) = (char)prompt;
    int tex = g_feTextureId;
    Raw<CFeSpriteDef *>(0x80) = g_feTexDict.Alloc(m_layer, tex);
    Raw<CFeSpriteDef *>(0x84) = g_feTexDict.Alloc(m_layer + 1, tex);
    CVec4 aligned16;                    // dead: the original frame is `and esp,-16`
    aligned16.v = _mm_setzero_ps();
    CVec2 zero(0.0f, 0.0f);
    Raw<CVec2>(0x68) = zero;
    Raw<CFont *>(0x78) = g_font;
    Raw<short>(0x7C) = -1;
    Raw<short>(0x7E) = -1;
    Raw<float>(0x74) = 1.0f;
    Raw<float>(0x70) = 30.0f;
    Raw<int>(0x20) = 0;
    Raw<int>(0x24) = 0;
    Raw<int>(0x28) = 0;
    Raw<int>(0x2C) = 0;
    Raw<int>(0x30) = 0;
    Raw<int>(0x44) = 0;
    Raw<bool>(0x95) = false;
    LayoutPrompt(&g_promptLayoutA[0], &g_promptLayoutA[2], &g_promptLayoutA[4], text, button1,
                 button2, style);
    CFeSpriteDef *a = Raw<CFeSpriteDef *>(0x80);
    CFeSpriteDef *b = Raw<CFeSpriteDef *>(0x84);
    CFeSpriteDef *first = Raw<CFeSpriteDef *>(0x20);
    bool overlap;
    if (a->pos.y > b->pos.y)
        overlap = true;
    else if (first)
        overlap = b->size.y + b->pos.y > first->pos.y;
    else
        overlap = b->size.y + b->pos.y > a->size.y + a->pos.y;
    if (overlap) {
        Raw<bool>(0x95) = true;
        LayoutPrompt(&g_promptLayoutB[0], &g_promptLayoutB[2], &g_promptLayoutB[4], text, button1,
                     button2, style);
    }
    int rows;
    char mode = Raw<char>(0x94);
    if (mode == 8)
        rows = 3;
    else if (g_promptButtons[mode].first == 15)
        rows = 0;
    else
        rows = Raw<unsigned short>(0x0E);
    if (!Raw<bool>(0x60)) {
        C_vt_003AB5D0 &overlay = g_widgetMgr.m_w0D80;
        CFeWidget *overlayBase = &overlay;
        if (overlay.m_active) {
            Raw<int>(0x88) = overlay.Raw<int>(0x10);
            Raw<int>(0x8C) = overlay.Raw<int>(0x14);
            Raw<int>(0x90) = overlay.Raw<int>(0x18);
        } else {
            Raw<int>(0x88) = 0;
            Raw<int>(0x8C) = 0;
            Raw<int>(0x90) = 0;
        }
        if (rows > 1) {
            if (overlay.m_active)
                overlayBase->Release();
            overlay.Func_D4700(0x104, 0, 3);
        } else if (rows == 1) {
            if (overlay.m_active)
                overlayBase->Release();
            overlay.Func_D4700(4, 0, 0);
        } else {
            if (overlay.m_active)
                overlayBase->Release();
            overlay.Func_D4700(0, 0, 0);
        }
    }
}

// FUNCTION: 0x000ccc90 ?Func_CCC90@C_vt_003AB5A0@@QAEXXZ (NONMATCHING prologue and block layout match; the game keeps the null in EDI (ours EBX, hoisted so the m_active store uses bl), stores m_active as an immediate, tests the overlay byte with `mov al,[x]; test al,al` and tail-jumps direct to 0xD5AD0 while we emit a vcall/ebp save; tried: qualified C_vt_003AB5D0::Release(), bool local for the active test, layer+1 fix)
// Release (vtable slot 1): frees the layout sprites and heap blocks, then re-opens the overlay
// widget with the saved parameters (or releases it when they are all zero).
void C_vt_003AB5A0::Func_CCC90()
{
    m_active = false;
    g_feTexDict.Free(Raw<void *>(0x80), m_layer);
    g_feTexDict.Free(Raw<void *>(0x84), m_layer + 1);
    if (Raw<void *>(0x44)) {
        g_feTexDict.Free(Raw<void *>(0x44), m_layer + 1);
        Raw<void *>(0x44) = 0;
    }
    if (Raw<void *>(0x20)) {
        g_feTexDict.FreeInline(Raw<void *>(0x20), m_layer + 1);
        Raw<void *>(0x20) = 0;
    }
    if (Raw<void *>(0x24)) {
        g_feTexDict.FreeInline(Raw<void *>(0x24), m_layer + 1);
        Raw<void *>(0x24) = 0;
    }
    if (Raw<void *>(0x28)) {
        g_feTexDict.FreeInline(Raw<void *>(0x28), m_layer + 1);
        Raw<void *>(0x28) = 0;
    }
    if (Raw<void *>(0x2C)) {
        g_feTexDict.FreeInline(Raw<void *>(0x2C), m_layer + 1);
        Raw<void *>(0x2C) = 0;
    }
    if (Raw<void *>(0x30)) {
        g_feTexDict.FreeInline(Raw<void *>(0x30), m_layer + 1);
        Raw<void *>(0x30) = 0;
    }
    Raw<void *>(0x80) = 0;
    Raw<void *>(0x84) = 0;
    if (!Raw<bool>(0x60) && g_feScreenPhase == 5) {
        int a = Raw<int>(0x88);
        int b = Raw<int>(0x8C);
        int c = Raw<int>(0x90);
        C_vt_003AB5D0 &overlay = g_widgetMgr.m_w0D80;
        if (!(a | b) && c == 0) {
            if (overlay.m_active)
                overlay.C_vt_003AB5D0::Release();
        } else {
            CFeWidget *overlayBase = &overlay;
            bool active = overlay.m_active;
            if (active)
                overlayBase->Release();
            overlay.Func_D4700(a, b, c);
        }
    }
}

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
