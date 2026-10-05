// Front-end widget C_vt_003AB588 (config/tu_split.csv tu 321, 0xE2D30-0xE3AF0, .CRT$XCU segment 303:
// headers H1 H2 H3 H5 H4 H6). A list of menu entries (up to m_count rows); Init heads the TU
// (called with this=EAX from 0x60779 on g_widgetMgr+0xC8C).
#include <stdlib.h>
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/fecommon.h"
#include "net/fesprites.h"
#include "frontend/screenmgr.h"
#include "frontend/felist.h"
#include "frontend/feicons.h"
#include "cg1/fenode.h"

extern float g_fe_571950;               // 0x00571950
extern float g_fe_5718C8;               // 0x005718C8
extern float g_fe_5718AC;               // 0x005718AC the row pitch
extern float g_fe_5718C4;               // 0x005718C4 the default label height
extern CVec4 g_feColourSelected;        // 0x00557890 (g_feFade+0x10)
extern CVec4 g_fe_408310;               // 0x00408310 colour scale of rows two away
extern CVec4 g_fe_408320;               // 0x00408320 colour scale of rows three away
void DrawFeMenuText(CFeSpriteDef *spr, void *ctx);      // 0x000F29B0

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

// FUNCTION: 0x000e3140 ?Func_E3140@C_vt_003AB588@@QAEXH@Z (NONMATCHING the game re-reads the flag (+0x5A) and the list pointer (+0xC) from memory after the colour switch and spills delta/abs(delta) to the stack (frame 0x24, text in EBX); ours caches both in registers, spills text and has a 0x34 frame; reading both through volatile gets the 0x24 frame and EBX=text but delta is still register-resident; tried: dist = flag ? delta != 0 : abs(delta) switch, volatile flag/list reads, index computed after the switch)
// Redraws the label of row `row`: the colour fades with the distance from the selected row, the
// selected one is bigger, and the text shrinks to fit the width at +0x50.
void C_vt_003AB588::Func_E3140(int row)
{
    int delta = row - Raw<signed char>(0x59);
    float y = (float)row * g_fe_5718AC + Raw<float>(0x40);
    int index = Raw<CFeListPos *>(0xC)->pos + delta;
    float height = g_fe_5718C4;
    CVec4 colour;
    if (!Raw<bool>(0x5A)) {
        switch (abs(delta)) {
        case 0:
            colour = g_feColourSelected;
            height = 40.0f;
            break;
        case 1:
            colour = g_feFade.colour;
            break;
        case 2:
            colour = g_feFade.colour * g_fe_408310;
            break;
        case 3:
            colour = g_feFade.colour * g_fe_408320;
            break;
        }
    } else if (delta == 0) {
        colour = g_feColourSelected;
        height = 40.0f;
    } else {
        colour = g_feFade.colour;
    }
    const unsigned short *text;
    if (index >= 0 && index < Raw<CFeListPos *>(0xC)->count) {
        CMenuItem *item = &Raw<CMenuItem *>(0x10)[index];
        text = item->text;
        if (Raw<bool>(0x5A) && item->enabled)
            colour = g_feColourHighlight;
    } else {
        text = (const unsigned short *)L" ";
    }
    CFont *font = g_font;
    float w = HudFontTextWidth(font, text);
    if (w * height > Raw<float>(0x50))
        height = Raw<float>(0x50) / w;
    CVec2 pivot(Raw<float>(0x4C), 0.5f);
    CVec2 anchor(Raw<float>(0x44), y);
    CFeSpriteDef *spr = Raw<CFeSpriteDef *>(0x14 + row * 4);
    spr->SetupFontText(font, &anchor, &pivot, &colour, text, DrawFeMenuText, height);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->m_2C = -1.0f;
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
