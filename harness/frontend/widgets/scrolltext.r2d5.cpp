// CB3PageTextComponent extra (esc677): the REAL sprites.cpp body of CFeSpriteDef::SetupTextBox 0x1C2790
// instead of the opaque-call stand-in (esc675 rule 1; see harness/cg1/render2d/render2d005_real.h).
// HARNESS-LINK: /FORCE:UNRESOLVED
// FeFreeRootSprite 0x1C17A0 stays widget_standins.h's (FE_W3B_SET, shared with 35 more widget TUs): the real one
// is renamed out of the way here (LNK2005 otherwise); this TU's targets do not call it.
#define FeFreeRootSprite FeFreeRootSprite_r2d5_unused
#include "../../cg1/render2d/render2d005_real.h"
