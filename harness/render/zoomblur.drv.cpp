// Harness driver for src/render/zoomblur.cpp (run with rw.standins.cpp and d3d.standins.cpp).
#include <xtl.h>
#include "render/graphicsmgr.h"

void SetScreenBlurStates();
struct SBlurParams;                             // render/blurview.h
void DrawScreenBlur(const SBlurParams *blur);
void DrawScreenBlur2(const SBlurParams *blur);

CGraphicsManager g_graphicsManager;
static const SBlurParams *volatile g_blurParams;      // the view's blur block (g_graphicsManager.m_currentBlurView+0x60)

extern "C" __declspec(dllexport) void HarnessEntry()
{
    SetScreenBlurStates();
    DrawScreenBlur(g_blurParams);               // 0x1AE68E (params in EAX)
    DrawScreenBlur2(g_blurParams);              // 0x1AE693 (params in EDI)
}
