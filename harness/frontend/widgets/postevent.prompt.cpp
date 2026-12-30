// h8w: the real CHudSprite::SetPromptText (0x5AA60), MeasurePromptText (0x5DFD0) and PromptDrawPlain for
// src/frontend/widgets/postevent.cpp (0xE68F0 6 -> MATCH, 0xE6320 52 -> 8; the stand-ins' memory effects differed).
// What stylisedtext2d.cpp needs beyond these stays unresolved.
#include "../../../src/hud/stylisedtext2d.cpp"
extern const float krPromptSizeTable[3];  // stylisedtext2d.cpp
void *volatile g_escapeE44D0[] = { (void *)krPromptSizeTable, &g_2dScratch, (void *)&PromptDrawPlain };
