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
    int           m_B4;
    float         y;                    // +0xB8
    float         width;                // +0xBC
    float         m_C0;
    float         m_C4;                 // +0xC4
    char          m_C8[0xD2 - 0xC8];
    bool          m_D2;                 // +0xD2
    bool          m_D3;                 // +0xD3
    bool          centred;              // +0xD4
};

extern float g_fe_572148;               // 0x00572148
extern float g_fe_572168;               // 0x00572168

// FUNCTION: 0x000f0e70
void C_vt_003AB558::SetupDefault(CMenuItem *items, CFeListPos *list, float width)
{
    Setup(84.0f, 240.0f, 30.0f, 40.0f, list, items, false, width, false);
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
