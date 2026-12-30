// Stand-ins for the callees of 0xABE10 BuildMenu (p393_fron): Alloc, SetupPanelEx (real body) and the
// menu layout globals.
#include "frontend/online/playerlist.h"
#include "frontend/feicons.h"
#include "frontend/barsprites.h"
#include "frontend/feheap.h"
#include "core/conv.h"
#include "common/align.h"


CVec2 g_fe_405AB0, g_fe_405AB8;  extern CVec2 g_playerMenuPanelPivot;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_56F1AC, g_fe_56F140, g_fe_56F154
void *volatile g_menuEsc[] = { &g_fe_405AB0, &g_fe_405AB8, &g_playerMenuPanelPivot };

// 0x1C6850 CFeSpritePool::Alloc: the real body, a leaf that clobbers EDX/ECX but no XMM register.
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
// 0xFAD30 CFeSpriteSetup::SetupPanelEx: the real body.
#include "../../../src/frontend/render/panelexsprite.cpp"
static void *volatile g_menuSink;
#include "common/pin.h"
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_menuSink = spr; }
