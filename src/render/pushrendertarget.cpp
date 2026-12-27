// CGraphicsManager::PushRenderTarget: draws into a texture from here on. It probably belongs to graphicsmgr.cpp.
#include <xtl.h>
#include "render/graphicsmgr.h"

// FUNCTION: 0x0003c810
// Saves the current render target and depth buffer (the D3D getters count a reference to both), then
// switches to one of the manager's own targets with no depth buffer. Called twice from the radial-blur set-up path (0x1AE3AD, 0x1AE7B7) with target 1.
void CGraphicsManager::PushRenderTarget(int target)
{
    D3DDevice_GetRenderTarget(&m_savedRenderTarget);
    D3DDevice_GetDepthStencilSurface(&m_savedDepthStencil);
    D3DDevice_SetRenderTarget(m_renderTargets[target], NULL);
}
