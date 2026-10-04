// Harness driver for src/frontend/render/render_004.cpp.
#include "render/eatrax.h"
#include "frontend/feicons.h"

CFont *g_font;
float g_widthSink;
// 0x58F80 calls it with the text in EAX and the flags pushed.
extern "C" __declspec(dllexport) void HarnessEntry(const unsigned short *text, unsigned char flags)
{
    g_widthSink = MeasureFeText(text, flags | 0x40);
}
