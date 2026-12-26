// hud_012 extra (h14d): the REAL CHudSprite::SetPromptText 0x5AA60 (src/game/game_010.cpp) in place of hud_012.show.cpp's
// stand-in, which never read pos / pivot / colour, so LTCG dropped those pushes from ShowBarEntry (0x57FA0). What
// game_010.cpp needs beyond it stays unresolved.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "../../src/game/game_010.cpp"
extern const float krPromptSizeTable[3];  // game_010.cpp
extern CUiFadeEntry g_uiFadeTable[];
void *volatile g_promptEsc012[] = { (void *)krPromptSizeTable, g_uiFadeTable };
