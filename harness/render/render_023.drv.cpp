// Harness driver for src/render/render_023.cpp (run with rw.standins.cpp and d3d.standins.cpp).
#include <xtl.h>
#include "render/graphicsmgr.h"

void SetScreenBlurStates();

CGraphicsManager g_graphicsManager;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    SetScreenBlurStates();
}
