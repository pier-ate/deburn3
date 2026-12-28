// C_vt_003AB538 extra (esc678): the REAL sprites.cpp body of CFeSpriteDef::SetupTextBox 0x1C2790
// instead of the clobber-set stand-in (esc675 rule 1; see harness/cg1/render2d/render2d005_real.h).
// HARNESS-LINK: /FORCE:UNRESOLVED
// CFeSpriteDef::SetupFontText 0x1C1B20 and HudFontTextWidth 0x1C0F50 stay the driver's (real bodies there):
// this TU's copies are renamed out of the way (LNK2005 otherwise).
#define SetupFontText SetupFontText_r2d5_unused
#define HudFontTextWidth HudFontTextWidth_r2d5_unused
// FeGetCellTextSize and DrawFeCellFitB also stay the harness's (case1.obj). w49t: CFeSpriteDef::SetupAnchoredRect
// 0x1C32C0 is the real body now (the clobber-set stand-in took pivot/size in EAX/EDX, the game ECX/EAX).
#define FeGetCellTextSize FeDrawCellText_r2d5_unused
#define DrawFeCellFitB DrawFeCellFitB_r2d5_unused
#include "../../cg1/render2d/render2d005_real.h"
