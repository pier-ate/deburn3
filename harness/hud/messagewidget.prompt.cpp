// hud/messagewidget extra (k1p): the REAL CHudSprite::SetPromptText 0x5AA60 (src/hud/stylisedtext2d.cpp) in place of
// hud_prompt_standins.h's stand-in. What stylisedtext2d.cpp needs beyond it stays unresolved.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "../../src/hud/stylisedtext2d.cpp"
