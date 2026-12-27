// widgets/tip extra (esc691): the REAL CFeSprite::SetText 0xF68E0 (src/frontend/render/textsprites.cpp) in place
// of the driver's stand-in (esc690's lever; as trackselector.settext.cpp). g_graphicsManager.m_font is the driver's.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "render/graphicsmgr.h"
#include "../../../src/frontend/render/textsprites.cpp"

void *volatile g_escSetText691[] = { &g_graphicsManager.m_font };
