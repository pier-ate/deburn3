// C_vt_003AB4D0 extra (esc676/esc678): the REAL render2d_006.cpp bodies of the 2D batch draws instead of
// pointer-storing stand-ins (esc675 rule 1; see harness/cg1/render2d/render2d006_real.h).
// HARNESS-LINK: /FORCE:UNRESOLVED
// CFeTexDict::Alloc 0x1C6850 stays widget_standins.h's (FE_ALLOC): this TU's copy is renamed out of the way.
#define Alloc Alloc_r2d6_unused
#include "../../cg1/render2d/render2d006_real.h"
