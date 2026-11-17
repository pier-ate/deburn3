// C_vt_003AB568 extra (esc690): the REAL CFeSprite::SetText 0xF68E0 (src/frontend/render/render_004.cpp) in
// place of the driver's stand-in, which wrote three fields and called opaque code. Refresh 0xCB040 matches in
// the whole-program link (esc689 FULL-MATCH) and scored 9 in the harness: four hoisted constants in other XMM
// registers. The other functions of render_004.cpp are reached only through the draw-callback pointers SetText
// stores; what they call stays unresolved (opaque).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "../../../src/frontend/render/render_004.cpp"

CFont *g_font;                          // 0x0055C1C8 stand-in storage (the driver has none without FE_FONTTEXT)
void *volatile g_escSetText690[] = { &g_font };
