// awards extra (esc691): the REAL CFeSprite::SetText 0xF68E0 (src/frontend/render/render_004.cpp) in place of
// awards.standins.cpp's stand-in (esc690's lever: Init 0x59D20 and Refresh 0x5A010 pass the addresses of their
// CVec2 / CVec4 locals to it; the stand-in copied them and called opaque code).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "../../src/frontend/render/render_004.cpp"

CFont *g_font;                          // 0x0055C1C8 stand-in storage
void *volatile g_escSetText691[] = { &g_font };
