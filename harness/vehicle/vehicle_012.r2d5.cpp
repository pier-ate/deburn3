// vehicle_012 extra (w9b): the REAL render2d_005.cpp bodies of CFeSpriteDef::SetupStyledText 0x1C1BF0,
// SetupStyledTextB 0x1C4EE0 and SetupFontText 0x1C1B20 (see harness/cg1/render2d/render2d005_real.h) instead of
// opaque stand-ins whose convention differed from the game's (regs[ecx edx] xmm0 ret 0x18 vs style=EAX text=EDX
// scale=EDI height=XMM2 ret 0x14).
// HARNESS-LINK: /FORCE:UNRESOLVED
// SetupRect 0x1C18A0 stays vehicle_012.tag.cpp's stand-in.
#define SetupRect SetupRect_r2d5_unused
#include "../cg1/render2d/render2d005_real.h"
