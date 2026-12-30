// Stand-ins for src/frontend/widgets/scrollvselect.cpp's Setup (0xE2D80): Alloc, SetImage and the globals it reads.
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/fecommon.h"
#include "frontend/scrollbar.h"
#include "common/conv.h"
#include "frontend/fesprite.h"          // Draw2DImage
extern const float krMenuLeftBarMidY; extern const float krLeftRowX; extern const float krVSelectScrollArrowOffset; extern const float krLeftMenuArrowPositionX; float g_fe_571890;
CFeUVRect g_iconRects[16];
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): krMenuLeftBarMidY, krVSelectScrollArrowOffset, krLeftRowX, g_fe_571890, krLeftMenuArrowPositionX
void *volatile g_setupEsc[] = { &g_frontEndShared.m_spritePool.m_rootNode };
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_fe_571890 = (float)(int)spr; }
// 0x1C1A60 Draw2DImage: only its address is taken (esc449: Setup's inlined SetImage copy stores it).
void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx) { g_fe_571890 = (float)(int)ctx; }
#include "frontend/widgets/fe_setimage.h"
// 0x1C6850 CFeSpritePool::Alloc: the real body, a leaf.
CFeSpriteDef *CFeSpritePool::Alloc(int parent, int layer)
{
    CONV_STACK(parent);
    CFeHeap *heap = m_layers[layer].blocks.heap;
    CFeBlockList *list = &m_layers[layer].blocks;
    CFeBlock *block = heap->freeList;
    if (block) {
        heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        if (list->used) {
            block->next = list->used;
            list->used->prev = block;
        } else {
            block->next = 0;
        }
        list->used = block;
    }
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    *(int *)spr->nodeBytes = parent;
    return spr;
}
