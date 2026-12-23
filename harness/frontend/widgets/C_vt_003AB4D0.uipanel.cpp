// C_vt_003AB4D0 extra (i4w): the REAL SUiPanel::Init 0x1C0520 (src/cg1/render2d/render2d_004.cpp, MATCH). It only
// reads origin / scale / colour; the driver's old stand-in kept the pointers (CONV_STACK), so the callers' points
// escaped in the harness only (0xDAED0: 9 here against 82 in the whole-program link).
// i5w: with the real CRaceClock::Update (its only call) Init writes XMM0-XMM5 only, as in the game, so Func_D8530 keeps
// its 0.0f in XMM7 across the call.
// Its other callees and globals the harness does not define stay unresolved (opaque calls).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "../../../src/cg1/render2d/render2d_004.cpp"
#include "../../cg1/timer/raceclock_real.h"
