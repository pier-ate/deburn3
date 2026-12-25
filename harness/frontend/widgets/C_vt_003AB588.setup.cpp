// Stand-ins for src/frontend/widgets/C_vt_003AB588.cpp's Setup (0xE2D80): Alloc, SetImage and the globals it reads.
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/fecommon.h"
#include "frontend/C_vt_003AB5D8.h"
#include "common/conv.h"
#include "frontend/fesprite.h"          // Draw2DImage
extern float g_fe_571970;  extern float g_fe_57191C;  extern float g_fe_57190C;  extern float g_fe_5718E0;  extern float g_fe_571890;
CTexture *g_feArrowTexture[32];
CFeUVRect g_feIconUVs[16];
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_571970, g_fe_57190C, g_fe_57191C, g_fe_571890, g_fe_5718E0
void *volatile g_setupEsc[] = { &g_feTexDict.m_textureId };
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_fe_571890 = (float)(int)spr; }
// 0x1C1A60 Draw2DImage: only its address is taken (esc449: Setup's inlined SetImage copy stores it).
void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx) { g_fe_5718E0 = (float)(int)ctx; }
#include "frontend/widgets/fe_setimage.h"
// 0x1C6850 CFeTexDict::Alloc: the real body, a leaf.
CFeSpriteDef *CFeTexDict::Alloc(int parent, int layer)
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
    *(int *)spr->m_38 = parent;
    return spr;
}
