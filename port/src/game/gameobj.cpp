// PC port partial override of src/game/gameobj.cpp (docs/research/pc-port.md "Port build": a partial override
// includes the src/ TU through PORT_ORIGINAL_TU). Nothing of the original is replaced; this only adds a function.
//
// PortRenderOnlyFrame (pc-port.md "High refresh rate"): the render half of CB3Game::Update 0x165F0 for an extra,
// interpolated frame between two simulation frames: the task's Render (RenderCurrent: the 3D views and the HUD), then
// the frame's tail exactly as Update ends it (the 2D pass over the views, the front-end sprites, the EA Trax panel,
// the per-frame camera release, the Swap through PortShowRaster). It runs no simulation step, no input poll and no
// sound service; the two per-player flags Update clears after its Swap are cleared there, after the extra frames.
//
// Every RwCameraShowRaster of this file goes to PortShowRaster (port/rw/names.cpp), which does the same and then draws the
// extra frames.
#define RwCameraShowRaster PortShowRaster
#include PORT_ORIGINAL_TU
#include "render/graphicsmgr.h"
#include "frontend/fefade.h"

void PortRenderOnlyFrame()
{
    g_game.RenderCurrent();
    g_graphicsManager.StartView(0);
    if (g_frontEndShared.m_screen || g_padPromptActive)
        reinterpret_cast<CSpriteView *>(&g_frontEndShared.m_spritePool)->Render(0, g_frontEndShared.m_numPools);
    g_eaTraxDisplay.Render();
    RwCameraEndUpdate(g_graphicsManager.m_currentView->m_camera);
    g_graphicsManager.m_currentView = 0;
    g_graphicsManager.m_currentBlurView = 0;
    g_graphicsManager.m_feClearedFlag = false;
    RwCameraShowRaster(g_graphicsManager.m_fullView.camera, 0, 1);
}
