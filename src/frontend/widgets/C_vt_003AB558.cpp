// Front-end widget C_vt_003AB558 (config/tu_split.csv, 0xF0E70-0xF2010, g_widgetMgr+0xAC4): a
// vertical menu with a highlight bar. Only the small methods are here so far. (p7_fe)
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"         // CMenuItem
#include "frontend/felist.h"
#include "frontend/fecommon.h"
#include "net/fesprites.h"
#include "cg1/fenode.h"
#include "frontend/feicons.h"
#include "hud/hudwidget.h"
#include "hud/timerwidget.h"          // FormatTitleText
#include "core/textbank.h"
#include <float.h>
#include "core/conv.h"

// The layout of m_data (the object starts at +0x0C).
struct C558Data
{
    CFeListPos   *list;                 // +0x0C
    CMenuItem    *items;                // +0x10
    CFeSpriteDef *sprites[18];          // +0x14 one per item
    CFeSpriteSetup *bar;                // +0x5C
    CFeSpriteDef *m_60;                 // +0x60 (layer)
    char          m_64[0xA8 - 0x64];
    CFeSpriteDef *root;                 // +0xA8
    float         m_AC;                 // +0xAC
    float         itemH;                // +0xB0
    float         m_B4;                 // +0xB4 height of the selected item
    float         y;                    // +0xB8
    float         width;                // +0xBC
    float         m_C0;
    float         m_C4;                 // +0xC4
    float         m_C8;                 // +0xC8
    char          m_CC[0xD2 - 0xCC];
    bool          m_D2;                 // +0xD2
    bool          m_D3;                 // +0xD3
    bool          centred;              // +0xD4
};

extern float g_fe_572148;               // 0x00572148
extern float g_fe_572168;               // 0x00572168
void DrawFeMenuText(CFeSpriteDef *spr, void *ctx);      // 0x000F29B0

// FUNCTION: 0x000f0e70
void C_vt_003AB558::SetupDefault(CMenuItem *items, CFeListPos *list, float width)
{
    Setup(84.0f, 240.0f, 30.0f, 40.0f, list, items, false, width, false);
}

// FUNCTION: 0x000f1160 ?RefreshItem@C_vt_003AB558@@QAEXH_NM@Z
// Redraws item `index`: its label (colour by state, shrunk to fit width m_C0) and, if the item has
// one, the small title above it.
void C_vt_003AB558::RefreshItem(int index, bool selected, float width)
{
    CONV_STACK_THIS();
    C558Data &d = *(C558Data *)m_data;
    CVec2 pivot(0.0f, 0.5f);
    float y = (d.itemH + 2.0f) * (float)index + d.y;
    int style;
    float height;
    if (d.items[index].enabled) {
        style = 2;
    } else if (selected) {
        style = 1;
    } else {
        style = 0;
    }
    if (selected) {
        height = d.m_B4;
        d.m_C8 = 0.0f;
    } else {
        height = d.itemH;
    }
    CFont *font = g_font;
    const unsigned short *text = d.items[index].text;
    float w = HudFontTextWidth(font, text);
    if (w * height > d.m_C0)
        height = d.m_C0 / w;
    if (d.centred)
        pivot.x = 0.5f;
    CFeSpriteDef *spr = d.sprites[index];
    CVec2 anchor(width, y);
    spr->SetupFontText(g_font, &anchor, &pivot, &(&g_feFade.colour)[style], text, DrawFeMenuText, height);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->m_2C = -1.0f;
    if (d.sprites[9 + index]) {
        wchar_t *buf = (wchar_t *)d.m_64;
        FormatTitleText(buf, (const wchar_t *)g_textBank->strings[0xF4], 0x20, false);
        CVec2 pivot2(0.5f, 1.15f);
        CVec2 pos(width, y);
        ((CHudSprite *)d.sprites[9 + index])->SetPromptText(g_font, buf, &pos, &pivot2,
                                                            (const CVec4 *)g_feCameraTarget, 1, 2, 0,
                                                            d.itemH * 0.75f, 0, FLT_MAX);
    }
}

// FUNCTION: 0x000f1320 (NONMATCHING constant/zero register scheduling and local slot order (anchor/pivot swapped) differ; tried: CVec2 vs CVec2f locals, declaration order, half as if/ternary, y first)
void C_vt_003AB558::MoveBar(float t)
{
    C558Data &d = *(C558Data *)m_data;
    int idx = d.list->pos;
    CFeSpriteDef *item = d.sprites[idx];
    float top = item->size.x + g_fe_572148;
    float base = d.width * 2.0f + g_fe_572168;
    t = (top - base) * t + base;
    float diff = t - top;
    float half = d.centred ? item->size.x * 0.5f : 0.0f;
    CVec2 anchor(diff * -0.5f - half, (d.itemH + 2.0f) * (float)idx + d.y);
    CVec2 pivot(0.0f, 0.5f);
    d.bar->SetupBar(&anchor, &pivot, d.width, t, (const CVec4 *)g_feCameraTarget, diff + 640.0f);
}

// FUNCTION: 0x000f1db0 (NONMATCHING loop counter counts up with cmp 9 in the game (ours dec/jne) and register swap (ecx/edx) in the 2nd-layer Free; first free matches; tried: layer locals, l2/l3 locals, pointer walk, do-while, char counter)
// Slot 1: free the item sprites (two rows of nine), the bar sprites and the root node.
void C_vt_003AB558::Release()
{
    C558Data &d = *(C558Data *)m_data;
    int layer = m_layer;
    int textLayer = layer + 1;
    int l2 = layer + 2;
    int l3 = layer + 3;
    m_active = false;
    CFeSpriteDef **p = d.sprites;
    int i = 0;
    do {
        if (p[9]) {
            g_feTexDict.FreeInline(p[9], l3);
            p[9] = 0;
        }
        if (p[0]) {
            g_feTexDict.FreeInline(p[0], l2);
            p[0] = 0;
        }
        p++;
    } while (++i < 9);
    if (d.m_60) {
        g_feTexDict.FreeInline(d.m_60, layer);
        d.m_60 = 0;
    }
    if (d.bar) {
        g_feTexDict.FreeInline(d.bar, textLayer);
        d.bar = 0;
    }
    FeFreeRootSprite(d.root);
    d.root = 0;
}

// FUNCTION: 0x000f1f90
void C_vt_003AB558::SetItemDisabled(int index, bool disabled)
{
    C558Data &d = *(C558Data *)m_data;
    d.items[index].enabled = !disabled;
    RefreshItem(index, *(int *)(m_data + 0x98) == index, d.width);
}

// FUNCTION: 0x000f1fc0 (NONMATCHING the game pushes EDI at entry, before the first branch; ours pushes it inside `if (!a)` (XMM5 width solved, esc3); tried: early return, while, int cast, i declared/initialised at the top, ternary clamp, 0 > x, float zero local)
void C_vt_003AB558::SetFlags(bool a, bool b)
{
    C558Data &d = *(C558Data *)m_data;
    if (d.m_C4 < 0.0f)
        d.m_C4 = 0.0f;
    d.m_D2 = a;
    d.m_D3 = b;
    if (!a) {
        for (int i = 0; i < d.list->count; i++)
            RefreshItem(i, false, d.m_AC);
    }
}
