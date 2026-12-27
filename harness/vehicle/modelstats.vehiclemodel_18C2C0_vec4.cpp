// CMatrix::Rotation (0x11900) and CMatrix::operator* (0x116E0) as real out-of-line callees of 0x18DA00 (p265_vehi):
// the game's Rotation takes the axis in EAX and the return slot on the stack (same recipe as
// harness/frontend/widgets/carstats.vec4.cpp).
#pragma inline_depth(0)
#include "../../src/core/vec4.cpp"
