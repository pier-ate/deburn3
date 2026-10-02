// A front-end panel sprite with two parameters (config/tu_split.csv tu 347, 0xFAD30-0xFB810).
// Front-end 2D code filed under net/ (see include/net/fesprites.h). 0xFAE00 (the draw
// callback) is not decompiled.
#include "net/fesprites.h"

// FUNCTION: 0x000fad30 ?SetupPanelEx@CFeSpriteSetup@@
void CFeSpriteSetup::SetupPanelEx(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int a,
                                  int b)
{
    invSize = CVec2(1.0f / size->x, 1.0f / size->y);
    m_28 = a;
    *(int *)&m_2C = b;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = g_feWhite;
    draw = DrawFePanelEx;
}
