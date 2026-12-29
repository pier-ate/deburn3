// strikeout extra (h8d): the REAL CHudSprite::SetPromptText 0x5AA60 and PromptDrawDissolving 0x5C380 (src/hud/stylisedtext2d.cpp)
// in place of the driver's stand-ins: the stand-in kept `pos`, so CB3HUDPrimaryMessage::Refresh's position escaped
// (0x54700 270 here against 246 in the whole-program link).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "../../src/hud/stylisedtext2d.cpp"
