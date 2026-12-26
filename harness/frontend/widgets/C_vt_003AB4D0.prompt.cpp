// h16w: the real CHudSprite::SetPromptText (0x5AA60), MeasurePromptText (0x5DFD0) and PromptDrawA for
// src/frontend/widgets/C_vt_003AB4D0.cpp. The stand-in in C_vt_003AB4D0.da0b0.cpp kept its three pointer arguments on
// the stack (CONV_STACK), so CB3SatNavComponent::Func_DA0B0's vectors escaped in the harness and not in the link.
// What game_010.cpp needs beyond these stays unresolved.
#include "../../../src/game/game_010.cpp"
extern const float krPromptSizeTable[3];  // game_010.cpp
extern CUiFadeEntry g_uiFadeTable[];
void *volatile g_escapeSatNavPrompt[] = { (void *)krPromptSizeTable, g_uiFadeTable, (void *)&PromptDrawA };
