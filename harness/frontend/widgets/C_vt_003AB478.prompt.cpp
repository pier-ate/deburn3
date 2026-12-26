// h8w: the real callees of C_vt_003AB478::Func_B8BC0 (0xB8BC0): CHudSprite::SetPromptText (0x5AA60), MeasurePromptText
// (0x5DFD0) and PromptDrawA. The earlier stand-in kept its pointer arguments (CONV_STACK), which made the caller's CVec2
// temporaries escape. What game_010.cpp needs beyond these stays unresolved.
#include "../../../src/game/game_010.cpp"
extern const float krPromptSizeTable[3];  // game_010.cpp
extern CUiFadeEntry g_uiFadeTable[];
void *volatile g_p478Esc[] = { (void *)krPromptSizeTable, g_uiFadeTable, (void *)&PromptDrawA };
