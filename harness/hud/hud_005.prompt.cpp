// hud_005 extra (k1p): the REAL CHudSprite::SetPromptText 0x5AA60 (src/game/game_010.cpp) in place of
// hud_prompt_standins.h's stand-in. What game_010.cpp needs beyond it stays unresolved.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "../../src/game/game_010.cpp"
