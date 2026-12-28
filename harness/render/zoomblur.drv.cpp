// Harness driver for src/render/zoomblur.cpp (run with rw.standins.cpp and d3d.standins.cpp).
#include <xtl.h>
#include "render/graphicsmgr.h"

void SetScreenBlurStates();
void DrawScreenBlur(const float *p);
void DrawScreenBlur2(const float *p);

CGraphicsManager g_graphicsManager;
static const float *volatile g_blurParams;      // the view's blur block (g_graphicsManager.m_currentBlurView+0x60)

extern "C" __declspec(dllexport) void HarnessEntry()
{
    SetScreenBlurStates();
    DrawScreenBlur(g_blurParams);               // 0x1AE68E (params in EAX)
    DrawScreenBlur2(g_blurParams);              // 0x1AE693 (params in EDI)
}
