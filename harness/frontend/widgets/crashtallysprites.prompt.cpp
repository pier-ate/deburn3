// h8w: the real CHudSprite::SetPromptText (0x5AA60) for src/frontend/widgets/crashtallysprites.cpp (0xB7E60 225 -> 210).
// What stylisedtext2d.cpp needs beyond it stays unresolved.
#include "../../../src/hud/stylisedtext2d.cpp"
extern const float krPromptSizeTable[3];  // stylisedtext2d.cpp
void *volatile g_prompt002Esc[] = { (void *)krPromptSizeTable, &g_2dScratch };
