// Harness driver for src/render/pushrendertarget.cpp: `push 1; mov edi, g_graphicsManager; call` (0x1AE3A4).
// Run with harness/render/d3d.standins.cpp.
#include <xtl.h>
#include "render/graphicsmgr.h"

CGraphicsManager g_graphicsManager;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_graphicsManager.PushRenderTarget(1);
}
