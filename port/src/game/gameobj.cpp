// PC port partial override of src/game/gameobj.cpp (docs/research/pc-port.md "Port build": a partial override
// includes the src/ TU through PORT_ORIGINAL_TU). Nothing of the original is replaced; this only adds a function.
//
// PortRenderOnlyFrame (pc-port.md "High refresh rate"): the render half of CB3Game::Update 0x165F0 for an extra,
// interpolated frame between two simulation frames: the task's Render (RenderCurrent: the 3D views and the HUD), then
// the frame's tail exactly as Update ends it (the 2D pass over the views, the front-end sprites, the EA Trax panel,
// the per-frame camera release, the Swap through RwCameraSetup). It runs no simulation step, no input poll and no
// sound service; the two per-player flags Update clears after its Swap are cleared there, after the extra frames.
#include PORT_ORIGINAL_TU
#include "render/graphicsmgr.h"
#include "frontend/fefade.h"

void PortRenderOnlyFrame()
{
    g_game.RenderCurrent();
    g_graphicsManager.StartView(0);
    if (g_feFade.m_screen || g_padPromptActive)
        reinterpret_cast<CSpriteView *>(&g_feFade.m_texDict)->Render(0, (int)g_feFade.m_viewCamera);
    g_eaTraxDisplay.Render();
    RwObjectRelease(*reinterpret_cast<int *>(reinterpret_cast<char *>(g_graphicsManager.m_currentView) + 0x58));
    g_graphicsManager.m_currentView = 0;
    g_graphicsManager.m_currentBlurView = 0;
    g_graphicsManager.m_feClearedFlag = false;
    RwCameraSetup(g_graphicsManager.m_rwCamera, 0, 1);
}
