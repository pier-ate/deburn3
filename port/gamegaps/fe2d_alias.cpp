// PORT-ALIAS: src/frontend/widgets/gradientbar.cpp calls the 2D library's untextured strip 0x1C7C90 under the name
// DrawFeSolidQuad (the MVP link maps it with `#define DrawFeSolidQuad Draw2DStrip` under B3_MVP); the body is
// Draw2DStrip (src/cg1/render2d/batch2d.cpp). Same argument order (esc100).
#include "core/vec4.h"
#include "cg1/twod.h"

void DrawFeSolidQuad(const CVec4 *colour, const CVec2 *origin, const CVec2 *corners, int count)
{
    Draw2DStrip(colour, origin, corners, count);
}
