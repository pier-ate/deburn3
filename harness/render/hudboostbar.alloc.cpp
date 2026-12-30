// Stand-in for 0x1C6850 CFeSpritePool::Alloc used by 0x4D130: the real body (copy of
// src/cg1/render2d/batch2d.cpp), a leaf that clobbers EDX/ECX but no XMM register.
#include "render/boostwidget.h"
#include "frontend/barsprites.h"
#include "core/conv.h"

// esc676: CFeSpritePool::Alloc = the real batch2d.cpp body (r2d6 case file).
