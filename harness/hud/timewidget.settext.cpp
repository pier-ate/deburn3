// hud/timewidget extra (esc691): the REAL CFeSprite::SetText 0xF68E0 (src/frontend/render/textsprites.cpp) in place of
// timewidget.standins.cpp's stand-in (esc690's lever: 0x521F0 passes the addresses of its locals to it).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "render/graphicsmgr.h"
#include "../../src/frontend/render/textsprites.cpp"

void *volatile g_escSetText691[] = { &g_graphicsManager.m_font };
