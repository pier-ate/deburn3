// CB3HSelectComponent extra (esc690): the REAL CFeSprite::SetText 0xF68E0 (src/frontend/render/textsprites.cpp) in
// place of the driver's stand-in, which wrote three fields and called opaque code. Refresh 0xCB040 matches in
// the whole-program link (esc689 FULL-MATCH) and scored 9 in the harness: four hoisted constants in other XMM
// registers. The other functions of textsprites.cpp are reached only through the draw-callback pointers SetText
// stores; what they call stays unresolved (opaque).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "render/graphicsmgr.h"
#include "../../../src/frontend/render/textsprites.cpp"

void *volatile g_escSetText690[] = { &g_graphicsManager.m_font };
