// widgets_011 extra (esc691): the REAL CFeSprite::SetText 0xF68E0 (src/frontend/render/render_004.cpp) in place
// of the driver's stand-in (esc690's lever; as C_vt_003AB568.settext.cpp). g_graphicsManager.m_font is the driver's.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "render/graphicsmgr.h"
#include "../../../src/frontend/render/render_004.cpp"

void *volatile g_escSetText691[] = { &g_graphicsManager.m_font };
