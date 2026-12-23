// hud_012 extra (h14d): the REAL CHudSprite::SetPromptText 0x5AA60 (src/game/game_010.cpp) in place of hud_012.show.cpp's
// stand-in, which never read pos / pivot / colour, so LTCG dropped those pushes from ShowBarEntry (0x57FA0). What
// game_010.cpp needs beyond it stays unresolved.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "../../src/game/game_010.cpp"
float g_hudPromptTable[16];
CUiFadeEntry g_uiFadeTable[64];
void *volatile g_promptEsc012[] = { g_hudPromptTable, g_uiFadeTable };
