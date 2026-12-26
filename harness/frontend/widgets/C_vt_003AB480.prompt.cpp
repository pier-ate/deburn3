// h8w: the real CHudSprite::SetPromptText (0x5AA60), MeasurePromptText (0x5DFD0) and PromptDrawA for
// src/frontend/widgets/C_vt_003AB480.cpp. What game_010.cpp needs beyond these stays unresolved.
#include "../../../src/game/game_010.cpp"
extern const float krPromptSizeTable[3];  // game_010.cpp
extern CUiFadeEntry g_uiFadeTable[];
void *volatile g_prompt480Esc[] = { (void *)krPromptSizeTable, g_uiFadeTable, (void *)&PromptDrawA };
