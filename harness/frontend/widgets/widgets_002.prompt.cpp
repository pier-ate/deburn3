// h8w: the real CHudSprite::SetPromptText (0x5AA60) for src/frontend/widgets/widgets_002.cpp (0xB7E60 225 -> 210).
// What game_010.cpp needs beyond it stays unresolved.
#include "../../../src/game/game_010.cpp"
float g_hudPromptTable[16];
extern CUiFadeEntry g_uiFadeTable[];
void *volatile g_prompt002Esc[] = { g_hudPromptTable, g_uiFadeTable };
