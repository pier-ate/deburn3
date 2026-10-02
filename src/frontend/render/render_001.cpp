// Front-end button-glyph sprites (config/tu_split.csv tu 333, 0xF2010-0xF29B0, .CRT$XCU segment
// 314: headers H1 H2 H3 H5 H4). Only 0xF2140 is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "frontend/feicons.h"

// FUNCTION: 0x000f2140  (NONMATCHING: stack-slot layout only. The game puts the glyph copy at esp+8 and the 1/size temporary at esp+0x10 (the harness swaps them) and computes 1/size.x before loading size.y; convention and stores match)
// 7 callers (0xD406E ... 0xD45CD).
void CFeSpriteDef::SetupButton(const CVec2 *anchor, const CVec2 *pivot, int id)
{
    m_28 = id;
    CVec2 glyph = g_feButtonSizes[id];
    invSize = CVec2(1.0f / glyph.x, 1.0f / glyph.y);
    pos = *anchor - *pivot * glyph;
    size = glyph;
    colour = g_feWhite;
    draw = DrawFeButtonSprite;
}
