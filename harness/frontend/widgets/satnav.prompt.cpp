// h16w: the real CHudSprite::SetPromptText (0x5AA60), MeasurePromptText (0x5DFD0) and PromptDrawPlain for
// src/frontend/widgets/satnav.cpp. The stand-in in satnav.da0b0.cpp kept its three pointer arguments on
// the stack (CONV_STACK), so CB3SatNavComponent::PrepareTrackIcons's vectors escaped in the harness and not in the link.
// What stylisedtext2d.cpp needs beyond these stays unresolved.
#include "../../../src/hud/stylisedtext2d.cpp"
extern const float krPromptSizeTable[3];  // stylisedtext2d.cpp
void *volatile g_escapeSatNavPrompt[] = { (void *)krPromptSizeTable, &g_2dScratch, (void *)&PromptDrawPlain };
