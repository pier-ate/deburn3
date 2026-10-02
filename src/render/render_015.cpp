// render_015 (config/tu_split.csv tu 74, 0x3C810-0x3C8A0, .CRT$XCU segment 68).
// Next in .text is CGraphicsManager::Construct (0x3C8A0), so this may belong to the graphics
// manager's TU.
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include <xtl.h>
#include "render/graphicsmgr.h"

// FUNCTION: 0x0003c810
// Saves the current render target and depth buffer (both AddRef'd by the D3D getters, which
// d3d8ltcg.lib inlines here), then switches to one of the manager's own targets with no depth
// buffer. Called twice from the radial-blur set-up path (0x1AE3AD, 0x1AE7B7) with target 1.
void CGraphicsManager::PushRenderTarget(int target)
{
    D3DDevice_GetRenderTarget(&m_savedRenderTarget);
    D3DDevice_GetDepthStencilSurface(&m_savedDepthStencil);
    D3DDevice_SetRenderTarget(m_renderTargets[target], NULL);
}
