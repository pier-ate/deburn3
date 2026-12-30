// h8w: the real callees of CB3AwardTextComponent::BuildTexts (0xB8BC0): CHudSprite::SetPromptText (0x5AA60), MeasurePromptText
// (0x5DFD0) and PromptDrawPlain. The earlier stand-in kept its pointer arguments (CONV_STACK), which made the caller's CVec2
// temporaries escape. What stylisedtext2d.cpp needs beyond these stays unresolved.
#include "../../../src/hud/stylisedtext2d.cpp"
extern const float krPromptSizeTable[3];  // stylisedtext2d.cpp
void *volatile g_p478Esc[] = { (void *)krPromptSizeTable, &g_2dScratch, (void *)&PromptDrawPlain };
