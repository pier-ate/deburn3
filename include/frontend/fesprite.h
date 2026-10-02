// 2D-library sprite-pool calls used by the wave-3 W3B widgets that include/frontend/feheap.h does
// not declare yet. MERGE ITEM (feheap.h owner): these are members of CFeTexDict (g_feTexDict,
// 0x557A20, the HUD's CHudView): 0x1C6850 is feheap.h's `int Find(int id)`, which really takes
// two arguments (it pops a node from layer `layer`'s free list and sets its parent, +0x38).
#ifndef FRONTEND_FESPRITE_H
#define FRONTEND_FESPRITE_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef

// 0x1C6850 CFeTexDict::Alloc(layer, parent): layer=EAX, this=ECX, parent on the stack, ret 4.
// Returns the node's payload (node+8). (Declared with layer first so that LTCG passes it in EAX.)
CFeSpriteDef *__stdcall FeAllocSprite(int layer, CFeTexDict *dict, int parent);

// 0x1C1610: frees a root/clip node (node=EAX) back to its own layer's pool.
void FeFreeRootSprite(CFeSpriteDef *node);

#endif
