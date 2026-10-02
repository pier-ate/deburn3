// 2D-library sprite-pool calls used by the front-end widgets beyond CFeTexDict (feheap.h, which
// has the allocator 0x1C6850 CFeTexDict::Alloc, once declared here as FeAllocSprite).
#ifndef FRONTEND_FESPRITE_H
#define FRONTEND_FESPRITE_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef

// 0x1C1610: frees a root/clip node (node=EAX) back to its own layer's pool.
void FeFreeRootSprite(CFeSpriteDef *node);

#endif
