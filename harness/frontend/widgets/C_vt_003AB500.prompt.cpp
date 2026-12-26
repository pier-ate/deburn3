// h8w: the real CHudSprite::SetPromptText (0x5AA60), MeasurePromptText (0x5DFD0) and PromptDrawA for
// src/frontend/widgets/C_vt_003AB500.cpp (0xE68F0 6 -> MATCH, 0xE6320 52 -> 8; the stand-ins' memory effects differed).
// What game_010.cpp needs beyond these stays unresolved.
#include "../../../src/game/game_010.cpp"
extern const float krPromptSizeTable[3];  // game_010.cpp
extern CUiFadeEntry g_uiFadeTable[];
void *volatile g_escapeE44D0[] = { (void *)krPromptSizeTable, g_uiFadeTable, (void *)&PromptDrawA };
