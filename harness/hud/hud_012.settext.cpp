// hud_012 extra (esc691): the REAL CFeSprite::SetText 0xF68E0 (src/frontend/render/render_004.cpp) in place of
// hud_012.standins.cpp's stand-in (esc690's lever: ShowBarEntry 0x57FA0 and Refresh 0x585B0 pass the addresses
// of their locals to it). g_graphicsManager.m_font is defined by hud_012.show.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "render/graphicsmgr.h"
#include "../../src/frontend/render/render_004.cpp"

void *volatile g_escSetText691[] = { &g_graphicsManager.m_font };
