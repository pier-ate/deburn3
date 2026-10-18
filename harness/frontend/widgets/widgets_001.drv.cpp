// Harness driver for src/frontend/widgets/widgets_001.cpp.
#include "frontend/febar.h"
static void (*volatile g_clob)();
static volatile int g_sink, g_sink2, g_sink3;
#include "common/pin.h"
#include "common/conv.h"

// 0x1C7EC0: corners=EAX, origin/count/colours on the stack (caller-pop). 0x1C7C90: corners=EAX,
// colour=ECX, origin/count on the stack.
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(colours);
    g_sink2 = (int)corners; g_clob(); g_sink2 = (int)origin; g_sink3 = (int)colours + count;
}
// esc100: 0x1C7C90 in the game's order (corners stored first = EAX, colour pinned to ECX by a shift count).
int g_flatColourShift;
void DrawFeSolidQuad(const CVec4 *colour, const CVec2 *origin, const CVec2 *corners, int count)
{
    CONV_STACK(origin); CONV_STACK(count);
    g_sink2 = (int)corners; g_flatColourShift <<= (int)colour; g_clob(); g_sink3 = (int)origin + count;
}


CFeBarSprite g_bar;
CVec4 g_white;
CVec4 g_fade;

extern "C" __declspec(dllexport) void HarnessEntry(const CVec2 *a, const CVec2 *p, const CVec2 *s, float f)
{
    CFeBarSprite *b = &g_bar;
    b->Setup(a, p, s, &g_fade, 0.0f, &g_white);
    b->Setup(a, p, s, &g_fade, f, &g_white);
}
