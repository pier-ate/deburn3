// Front-end text sprite (config/tu_split.csv tu 343, 0xF9C00-0xFA4E0, .CRT$XCU segment 324:
// headers H1 H2 H3 H5 H4). 0xF9CE0 (the draw callback, 0x7FC bytes) is not decompiled yet.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "frontend/feicons.h"

// FUNCTION: 0x000f9c00
// 11 callers (0xBC480, 0xBD27B, 0xCB7FB, ...), all with lea'd CVec2 locals in ECX/EDX/ESI.
void CFeSpriteDef::SetupText(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int a,
                             float b)
{
    invSize = CVec2(1.0f / size->x, 1.0f / size->y);
    m_28 = a;
    m_2C = b + 1.0f;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = g_feWhite;
    draw = DrawFeTextSprite;
}
