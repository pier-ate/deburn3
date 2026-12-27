// hud/hudscore extra (esc691): the REAL CFeSprite::SetText 0xF68E0 (src/frontend/render/textsprites.cpp) in place of
// hudscore.standins.cpp's stand-in (esc690's lever: ShowBarEntry 0x57FA0 and Refresh 0x585B0 pass the addresses
// of their locals to it). g_graphicsManager.m_font is defined by hudscore.show.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "render/graphicsmgr.h"
#include "../../src/frontend/render/textsprites.cpp"

void *volatile g_escSetText691[] = { &g_graphicsManager.m_font };
