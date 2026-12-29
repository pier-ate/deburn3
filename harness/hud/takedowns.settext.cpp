// awards extra (esc691): the REAL CFeSprite::SetText 0xF68E0 (src/frontend/render/textsprites.cpp) in place of
// takedowns.standins.cpp's stand-in (esc690's lever: Init 0x59D20 and Refresh 0x5A010 pass the addresses of their
// CVec2 / CVec4 locals to it; the stand-in copied them and called opaque code).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "core/inobject.h"
#include "render/graphicsmgr.h"
#include "../../src/frontend/render/textsprites.cpp"
#include "../../src/cg1/string/unicode.cpp"     // h16d: the real Utf8ToUnicode (0x5A010)

struct CTextBank;
#define g_textBank IN_OBJECT(g_game, 0x2e18c, struct CTextBank **)  // 0x004D532C
void *volatile g_escSetText691[] = { &g_graphicsManager.m_font, &g_graphicsManager.m_font, &g_textBank };    // h16d: the last two are written by other TUs
