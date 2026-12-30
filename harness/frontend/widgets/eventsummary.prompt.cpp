// h8w: the real CHudSprite::SetPromptText (0x5AA60), MeasurePromptText (0x5DFD0) and PromptDrawPlain for
// src/frontend/widgets/eventsummary.cpp. What stylisedtext2d.cpp needs beyond these stays unresolved.
#include "../../../src/hud/stylisedtext2d.cpp"
extern const float krPromptSizeTable[3];  // stylisedtext2d.cpp
void *volatile g_prompt480Esc[] = { (void *)krPromptSizeTable, &g_2dScratch, (void *)&PromptDrawPlain };
