// h8w: the real body of CFeSprite::SetText (0xF68E0) for CB3AwardTextComponent::Func_B8BC0 (0xB8BC0), as h6w did for 0xCB5F0.
#include "core/inobject.h"
#include "render/graphicsmgr.h"
#include "../../../src/frontend/render/textsprites.cpp"
// The whole-program link escapes both globals: the function re-reads them after every call.
struct CTextBank;
#define g_textBank IN_OBJECT(g_game, 0x2e18c, CTextBank **)  // 0x004D532C
void *volatile g_b8bc0Esc[] = { &g_graphicsManager.m_font, &g_textBank };
