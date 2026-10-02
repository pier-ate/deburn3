// A front-end bar sprite (config/tu_split.csv tu 348, 0xFB810-0xFBCE0). Front-end 2D code
// filed under net/ (see include/net/fesprites.h). 0xFB900 (the draw callback) is not decompiled.
#include "net/fesprites.h"

// FUNCTION: 0x000fb810 ?SetupBar@CFeSpriteSetup@@  (NONMATCHING: the game loads g_barHeight before `this`; 3 lines, six orders tried)
void CFeSpriteSetup::SetupBar(const CVec2 *anchor, const CVec2 *pivot, float a, float b,
                              const CVec4 *colour, float width)
{
    CVec2 size(width, g_barHeight);
    invSize = CVec2(1.0f / size.x, 1.0f / size.y);
    *(float *)&m_28 = a;
    m_2C = b;
    pos = *anchor - *pivot * size;
    this->size = size;
    this->colour = *colour;
    draw = DrawFeBar;
}
