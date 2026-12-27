// hud/scorelist extra (h7d): the REAL CFeSprite::SetText 0xF68E0 and MeasureFeText 0xF67B0 (src/frontend/render/textsprites.cpp)
// in place of the driver's stand-ins (as hudscore.settext.cpp).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "render/graphicsmgr.h"
#include "../../src/frontend/render/textsprites.cpp"

void *volatile g_escSetText13[] = { &g_graphicsManager.m_font };
