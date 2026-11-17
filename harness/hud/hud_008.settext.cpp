// hud_008 extra (esc691): the REAL CFeSprite::SetText 0xF68E0 (src/frontend/render/render_004.cpp) in place of
// hud_008.standins.cpp's stand-in (esc690's lever: 0x521F0 passes the addresses of its locals to it).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "../../src/frontend/render/render_004.cpp"

CFont *g_font;                          // 0x0055C1C8 stand-in storage
void *volatile g_escSetText691[] = { &g_font };
