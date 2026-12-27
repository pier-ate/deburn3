// Out-of-line CMatrix copies (0x116E0, 0x11900, 0x11B10) and CQuatPos::ToMatrix (0x13E50), called by Update 0x15B750.
#pragma inline_depth(0)
#include "../../src/core/vec4.cpp"
#include "common/quatpos_opaque.h"        // esc517: memory-opaque ToMatrix (game 0x13E50 calls COMDAT 0x13D10)
