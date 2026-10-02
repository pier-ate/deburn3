// The real CFeSpriteDef::SetupText (0xF9C00, render_010) as the stand-in.
#include "../../../src/frontend/render/render_010.cpp"
CVec4 g_feWhite;
static volatile int g_sink010;
void DrawFeTextSprite(CFeSpriteDef *spr, void *ctx) { g_sink010 = (int)spr + (int)ctx; }
