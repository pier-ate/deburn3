// Callees of DrawGlowPool (0x42BC0): the real out-of-line Normalise (0x11640) and CQuatPos::ToMatrix (0x13E50).
#pragma inline_depth(0)
#include "../../src/core/vec4.cpp"
#include "common/quatpos_opaque.h"        // esc517: memory-opaque ToMatrix (game 0x13E50 calls COMDAT 0x13D10)
