// Front-end widget C_vt_003AB4C8 (config/tu_split.csv tu 331, 0xEF060-0xF0E70, g_widgetMgr+0xB9C):
// the options-style menu with up to 9 items per column. Init (0xEF060) heads the TU (moved from
// C_vt_003AB528.cpp by consolidation4); the virtuals (0xEFF90/0xF0910) and SetItem (0xEF600) aren't decompiled yet.
// (p12_fe)
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"         // g_feFade
#include "frontend/felist.h"
#include "frontend/fecommon.h"
#include "net/fesprites.h"
#include "core/conv.h"
#include "frontend/feicons.h"
#include "cg1/fenode.h"

extern float g_fe_572104[];             // 0x00572104 the scale per item type
extern CFont *g_fontSmall;              // 0x004D6188
extern float g_fe_408A28;               // 0x00408A28 (256.0)

void DrawFeMenuText(CFeSpriteDef *spr, void *ctx);      // 0x000F29B0
extern float g_fe_572034;               // 0x00572034
extern float g_fe_572070;               // 0x00572070

// The start of C_vt_003AB558's layout (include/frontend/widgetmgr.h; the rest is in
// src/frontend/widgets/C_vt_003AB558.cpp).
struct C558Init
{
    char  m_00[0x14];
    void *sprites[2][9];                // +0x14
    char  m_5C[0xC4 - 0x5C];
    float m_C4;                         // +0xC4
};

// FUNCTION: 0x000ef060
void C_vt_003AB4C8::Init()
{
    Register();
    for (int i = 0; i < 9; i++) {
        m_lists[0][i] = 0;
        m_lists[1][i] = 0;
        m_lists[2][i] = 0;
        m_lists[3][i] = 0;
        m_extra[i] = 0;
    }
    m_A4 = 0;
    m_A8 = 0;
    m_D0 = 0;
    m_D4 = 0;
    m_D8 = 0;
}

// FUNCTION: 0x000ef450
// Lays out an item's label text (item = index, firstWord = the float x of the label anchor) and
// shrinks its height until it fits the item's column; falls back to the small font under 18.
void C_vt_003AB4C8::Func_EF450(int item, int firstWord, bool selected)
{
    CONV_STACK_THIS();
    CONV_STACK(item);
    CONV_STACK(selected);
    CFont *font = g_font;
    float y = (float)item * 32.0f + Raw<float>(0xE4);
    CItem4C8 *it = &Items()[item];
    int style;
    if (it->disabled)
        style = 2;
    else
        style = (selected != 0);
    float maxW;
    if (it->type == 0)
        maxW = g_fe_408A28 + g_fe_572104[1] - 68.0f;
    else
        maxW = g_fe_572104[it->type] - 68.0f - 40.0f;
    float height;
    if (selected) {
        height = 40.0f;
        Raw<float>(0xE0) = 0.0f;
    } else {
        height = 30.0f;
    }
    const unsigned short *text = *(const unsigned short **)it;
    float w = HudFontTextWidth(font, text);
    if (w * height > maxW)
        height = maxW / w;
    if (18.0f > height) {
        font = g_fontSmall;
        if (selected) {
            height = 40.0f;
            Raw<float>(0xE0) = 0.0f;
        } else {
            height = 30.0f;
        }
        text = *(const unsigned short **)it;
        w = HudFontTextWidth(font, text);
        if (w * height > maxW)
            height = maxW / w;
    }
    CFeSpriteDef *spr = (CFeSpriteDef *)m_lists[0][item];
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(*(float *)&firstWord, y);
    spr->SetupFontText(font, &anchor, &pivot, &(&g_feFade.colour)[style], text, DrawFeMenuText, height);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->m_2C = -1.0f;
}

// FUNCTION: 0x000efed0
void C_vt_003AB4C8::MoveBar(float t)
{
    int idx = ((CFeListPos *)m_0C)->pos;
    CFeSpriteDef *item = (CFeSpriteDef *)m_lists[0][idx];
    float top = item->size.x + g_fe_572034;
    float base = g_fe_572070 + 136.0f;
    t = (top - base) * t + base;
    float diff = t - top;
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(diff * -0.5f, (float)idx * 32.0f + Raw<float>(0xE4));
    ((CFeSpriteSetup *)m_D0)->SetupBar(&anchor, &pivot, 68.0f, t, (const CVec4 *)g_feCameraTarget,
                                       diff + 640.0f);
}

// FUNCTION: 0x000f0cb0
// Switches an item on or off, unless it is an action or a separator.
void C_vt_003AB4C8::SetItemOn(int item, bool on)
{
    unsigned char type = Items()[item].type;
    if (type != 0 && type != 6)
        SetItem(item, on, g_fe_572104[type]);
}

// FUNCTION: 0x000f0cf0
void C_vt_003AB4C8::SetSeparatorOn(int item, bool value)
{
    unsigned char type = Items()[item].type;
    int off = 0;
    if (type == 6) {
        if (!value)
            off = 1;
        SetItem(item, *(bool *)&off, g_fe_572104[6]);   // the int 0/1 is passed as is (no setne)
    }
}

// FUNCTION: 0x000f0d30
// Shows an item as disabled (!on) and refreshes its colours.
void C_vt_003AB4C8::SetItemEnabled(bool on, int item)
{
    Items()[item].disabled = !on;
    Func_EF450(item, *(int *)m_lists[0][item], Raw < int > (0xDC) == item);
    CFeSpriteDef *label = (CFeSpriteDef *)m_lists[2][item];
    if (label) {
        if ((&Items()[item])->type != 7) {
            if ((&Items()[item])->type != 8) {
                label->colour = ((CVec4 *)& g_feFade)[(&Items()[item])->disabled ? 2 : Raw < int > (0xDC) == item];
            }
        }
    }
    CFeSpriteDef *value = (CFeSpriteDef *)m_lists[3][item];
    if (value) {
        int shade;
        if (Items()[item].disabled)
            shade = 2;
        else
            if (Raw < int > (0xDC) == item) {
                shade = 0x11;
            } else {
                shade = 0;
            }
        value->colour = ((CVec4 *)& g_feFade)[shade];
    }
}

// FUNCTION: 0x000f0df0
void C_vt_003AB558::Init()
{
    Register(4);
    C558Init *d = (C558Init *)this;
    for (int i = 0; i < 9; i++) {
        d->sprites[0][i] = 0;
        d->sprites[1][i] = 0;
    }
    d->m_C4 = -1.0f;
}
