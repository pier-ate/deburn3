// h8w: the real body of CFeSprite::SetText (0xF68E0) for C_vt_003AB478::Func_B8BC0 (0xB8BC0), as h6w did for 0xCB5F0.
#include "../../../src/frontend/render/render_004.cpp"
// The whole-program link escapes both globals: the function re-reads them after every call.
extern CFont *g_font;
struct CTextBank;
extern CTextBank *g_textBank;
void *volatile g_b8bc0Esc[] = { &g_font, &g_textBank };
