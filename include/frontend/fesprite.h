// 2D-library sprite-pool calls used by the front-end widgets beyond CFeTexDict (feheap.h, which
// has the allocator 0x1C6850 CFeTexDict::Alloc, once declared here as FeAllocSprite).
#ifndef FRONTEND_FESPRITE_H
#define FRONTEND_FESPRITE_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef

// 0x1C1610: frees a root/clip node (node=EAX) back to its own layer's pool.
void FeFreeRootSprite(CFeSpriteDef *node);

// The front end's texture dictionary (Data/Frontend.txd), at g_feLoader+0x1C8.
struct CTexDict;
extern CTexDict *g_feTextures;          // 0x004D41D0

// Text colours of g_feFade (0x557880): +0x40 the text, +0x50 its shadow/outline.
extern CVec4 g_feTextColour;            // 0x005578C0
extern CVec4 g_feTextColour2;           // 0x005578D0

#endif
