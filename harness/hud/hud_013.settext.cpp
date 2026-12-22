// hud_013 extra (h7d): the REAL CFeSprite::SetText 0xF68E0 and MeasureFeText 0xF67B0 (src/frontend/render/render_004.cpp)
// in place of the driver's stand-ins (as hud_012.settext.cpp).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "../../src/frontend/render/render_004.cpp"

CFont *g_font;                          // 0x0055C1C8 stand-in storage
void *volatile g_escSetText13[] = { &g_font };
