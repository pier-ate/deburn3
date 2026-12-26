// hud_013 extra (h7d): the REAL CFeSprite::SetText 0xF68E0 and MeasureFeText 0xF67B0 (src/frontend/render/render_004.cpp)
// in place of the driver's stand-ins (as hud_012.settext.cpp).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "render/graphicsmgr.h"
#include "../../src/frontend/render/render_004.cpp"

void *volatile g_escSetText13[] = { &g_graphicsManager.m_font };
