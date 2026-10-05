// Front-end widget C_vt_003AB588 (config/tu_split.csv tu 321, 0xE2D30-0xE3AF0, .CRT$XCU segment 303:
// headers H1 H2 H3 H5 H4 H6). A list of menu entries (up to m_count rows); Init heads the TU
// (called with this=EAX from 0x60779 on g_widgetMgr+0xC8C).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/fecommon.h"
#include "net/fesprites.h"

extern float g_fe_571950;               // 0x00571950
extern float g_fe_5718C8;               // 0x005718C8
extern float g_fe_5718AC;               // 0x005718AC the row pitch

// FUNCTION: 0x000e2d30 ?Init@C_vt_003AB588@@QAEXXZ
void C_vt_003AB588::Init()
{
    m_active = false;
    m_0B = false;
    m_layer = (short)g_feNextLayer;
    g_feNextLayer += 2;
    m_next = g_feWidgets;
    g_feWidgets = this;
    int i = 0;
    if (Raw<char>(0x58) > 0) {
        int *row = &Raw<int>(0x14);             // per-row sprite slots
        do {
            *row = 0;
            i++;
            row++;
        } while (i < Raw<char>(0x58));          // m_count
    }
}

// FUNCTION: 0x000e32f0 (NONMATCHING only instruction scheduling of the SetupBar arguments: the game pushes colour and t before computing the 4th float and the width last; tried: row/bar/arg locals, width local, operand order, inline bar cast)
// Slides the highlight bar t of the way to the selected row (same shape as C_vt_003AB4C8::MoveBar).
void C_vt_003AB588::MoveBar(float t)
{
    int idx = Raw<signed char>(0x59);
    CFeSpriteDef *row = Raw<CFeSpriteDef *>(0x14 + idx * 4);
    float rowTop = row->size.x;
    float top = g_fe_571950 + rowTop;
    CFeSpriteSetup *bar = (CFeSpriteSetup *)Raw<void *>(0x38);
    float base = g_fe_5718C8;
    t = (top - base) * t + base;
    float diff = t - top;
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(diff * -0.5f, (float)idx * g_fe_5718AC + Raw<float>(0x40));
    float a = Raw<float>(0x44) - Raw<float>(0x4C) * rowTop;
    bar->SetupBar(&anchor, &pivot, a, t, (const CVec4 *)g_feCameraTarget, diff + 640.0f);
}

// FUNCTION: 0x000e3980 ?Func_E3980@C_vt_003AB588@@QAEXXZ (NONMATCHING layer register (game edi, mine esi) and the hoisted (layer+1)*16 + 4 (game keeps the +4 in the loop lea); tried: layer+1 inline, int/short layer local, rowLayer local, m_layer reread)
// Frees the per-row sprites (layer m_layer + 1), then the three extra blocks (+0x30, +0x34, +0x38) on m_layer.
void C_vt_003AB588::Func_E3980()
{
    m_active = false;
    int layer = m_layer;
    int i = 0;
    if (Raw<char>(0x58) > 0) {
        int *row = &Raw<int>(0x14);
        do {
            g_feTexDict.FreeInline((void *)*row, layer + 1);
            *row = 0;
            i++;
            row++;
        } while (i < Raw<char>(0x58));
    }
    g_feTexDict.FreeInline(Raw<void *>(0x30), layer);
    Raw<void *>(0x30) = 0;
    g_feTexDict.FreeInline(Raw<void *>(0x34), layer);
    Raw<void *>(0x34) = 0;
    g_feTexDict.FreeInline(Raw<void *>(0x38), layer);
    Raw<void *>(0x38) = 0;
}
