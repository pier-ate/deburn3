// hud/hudscore extra (h14d): the REAL CHudSprite::SetPromptText 0x5AA60 (src/hud/stylisedtext2d.cpp) in place of hudscore.show.cpp's
// stand-in, which never read pos / pivot / colour, so LTCG dropped those pushes from ShowBarEntry (0x57FA0). What
// stylisedtext2d.cpp needs beyond it stays unresolved.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "../../src/hud/stylisedtext2d.cpp"
extern const float krPromptSizeTable[3];  // stylisedtext2d.cpp
void *volatile g_promptEsc012[] = { (void *)krPromptSizeTable, &g_2dScratch };
