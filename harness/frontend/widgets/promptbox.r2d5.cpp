// CB3MessageBoxComponent extra (esc678): the REAL sprites.cpp body of CFeSpriteDef::SetupTextBox 0x1C2790
// instead of the opaque-call stand-in (esc675 rule 1; see harness/cg1/render2d/render2d005_real.h).
// HARNESS-LINK: /FORCE:UNRESOLVED
// CFeSpriteDef::SetupFontText 0x1C1B20 stays the driver's (a real body there): this TU's copy is renamed out
// of the way (LNK2005 otherwise).
#define SetupFontText SetupFontText_r2d5_unused
// CFeSprite::SetImage and Draw2DSprite also stay the harness's (case1.obj).
#define SetImage SetImage_r2d5_unused
#define Draw2DSprite Draw2DSprite_r2d5_unused
#include "../../cg1/render2d/render2d005_real.h"
