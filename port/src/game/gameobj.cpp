// PC port partial override of src/game/gameobj.cpp (docs/research/pc-port.md "Port build": a partial override
// includes the src/ TU through PORT_ORIGINAL_TU). It adds a function and replaces two names.
//
// PortRenderOnlyFrame (pc-port.md "High refresh rate"): the render half of CB3Game::Update 0x165F0 for an extra,
// interpolated frame between two simulation frames: the task's Render (RenderCurrent: the 3D views and the HUD), then
// the frame's tail exactly as Update ends it (the 2D pass over the views, the front-end sprites, the EA Trax panel,
// the per-frame camera release, the Swap through PortShowRaster). It runs no simulation step, no input poll and no
// sound service; the two per-player flags Update clears after its Swap are cleared there, after the extra frames.
//
// Every RwCameraShowRaster of this file goes to PortShowRaster (port/rw/names.cpp), which does the same and then draws the
// extra frames.
//
// The PAL release (port/include/port/region.h) starts in British English where the USA one starts in American: SetUsLanguage's only
// use of LANGUAGE_ENGLISH. PortRegionFile gives it the texts that belong to it.
// UpdateNumberSeparators has more languages there (PAL 0x174C0).
#include "frontend/flow.h"
#include "input/options.h"
#include "cg1/wstring.h"
#include <port/region.h>
void UpdateNumberSeparatorsUsa();
#define UpdateNumberSeparators UpdateNumberSeparatorsUsa
#define RwCameraShowRaster PortShowRaster
#define LANGUAGE_ENGLISH (PortIsPal() ? LANGUAGE_ENGLISH_UK : LANGUAGE_ENGLISH)
#include PORT_ORIGINAL_TU
#undef LANGUAGE_ENGLISH
#undef UpdateNumberSeparators

void UpdateNumberSeparators()
{
    if (!PortIsPal()) {
        UpdateNumberSeparatorsUsa();
        return;
    }
    const UTF16 kNoBreakSpace = 0xA0;
    switch (g_language) {
    case LANGUAGE_FRENCH:
        g_thousandSep = kNoBreakSpace;
        g_decimalPoint = ',';
        break;
    case LANGUAGE_SWEDISH:
        g_thousandSep = kNoBreakSpace;
        g_decimalPoint = '.';
        break;
    case LANGUAGE_GERMAN:
    case LANGUAGE_SPANISH:
    case LANGUAGE_ITALIAN:
    case LANGUAGE_DUTCH:
        g_thousandSep = '.';
        g_decimalPoint = ',';
        break;
    default:
        g_thousandSep = ',';
        g_decimalPoint = '.';
        break;
    }
}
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
