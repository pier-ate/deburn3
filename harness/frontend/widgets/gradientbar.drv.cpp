// Harness driver for src/frontend/widgets/gradientbar.cpp.
#include "frontend/febar.h"
// c1x: DrawFeColouredQuad 0x1C7EC0 and DrawFeSolidQuad 0x1C7C90 are the real bodies now (gradientbar.r2d6.cpp).

CFeBarSprite g_bar;
CVec4 g_white;
CVec4 g_fade;

extern "C" __declspec(dllexport) void HarnessEntry(const CVec2 *a, const CVec2 *p, const CVec2 *s, float f)
{
    CFeBarSprite *b = &g_bar;
    b->Setup(a, p, s, &g_fade, 0.0f, &g_white);
    b->Setup(a, p, s, &g_fade, f, &g_white);
}
