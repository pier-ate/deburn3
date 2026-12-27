// CB3ControllerRemovedComponent extra (esc678): the REAL sprites.cpp body of CFeSpriteDef::SetupTextBox 0x1C2790
// instead of the clobber-set stand-in (esc675 rule 1; see harness/cg1/render2d/render2d005_real.h).
// HARNESS-LINK: /FORCE:UNRESOLVED
// Draw2DSprite 0x1C0E90 stays the driver's (a draw callback, address taken only): renamed out of the way.
#define Draw2DSprite Draw2DSprite_r2d5_unused
#include "../../cg1/render2d/render2d005_real.h"
