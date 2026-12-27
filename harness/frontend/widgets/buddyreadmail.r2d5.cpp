// CB3BuddyReadMailComponent extra (esc677): the REAL sprites.cpp body of CFeSpriteDef::SetupTextBox 0x1C2790
// instead of the clobber-set stand-in (esc675 rule 1; see harness/cg1/render2d/render2d005_real.h).
// HARNESS-LINK: /FORCE:UNRESOLVED
// FeFreeRootSprite 0x1C17A0 and CFeSpriteDef::SetupFontText 0x1C1B20 stay the driver's (widget_standins.h
// FE_FREEROOT / FE_FONTTEXT, both real bodies there): the copies of this TU are renamed out of the way
// (LNK2005 otherwise).
#define FeFreeRootSprite FeFreeRootSprite_r2d5_unused
#define SetupFontText SetupFontText_r2d5_unused
#include "../../cg1/render2d/render2d005_real.h"
