// Stand-in for 0x1C6850 CFeTexDict::Alloc used by 0x4D130: the real body (copy of
// src/cg1/render2d/render2d_006.cpp), a leaf that clobbers EDX/ECX but no XMM register.
#include "render/boostwidget.h"
#include "net/fesprites.h"
#include "core/conv.h"

// esc676: CFeTexDict::Alloc = the real render2d_006.cpp body (r2d6 case file).
