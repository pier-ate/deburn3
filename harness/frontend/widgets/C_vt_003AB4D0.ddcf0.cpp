// Data and callback stand-ins of CB3SatNavComponent::Func_DDCF0 (0xDDCF0): the picker backdrop texture tables
// (.rdata 0x39F830 / 0x39F848), the icon textures/UVs, and the two sprite draw callbacks it stores
// (Draw2DImage 0x1C1A60, FeEndView 0xFAC70; only their addresses are used).
#include "frontend/fesprite.h"
#include "frontend/feicons.h"
#include "frontend/feview.h"
#include "frontend/C_vt_003AB5D8.h"
#include "common/pin.h"

extern const int kPickerBackTex[6];
extern const int kPickerFrontTex[6];
const int kPickerBackTex[6] = { 0x45, 0x46, 0x51, 0x52, 0x5D, 0x5E };
const int kPickerFrontTex[6] = { 0x42, 0x43, 0x4E, 0x4F, 0x5A, 0x5B };
C2DTexture *g_feIconTextures[0x60];
CFeUVRect g_feIconUVs[16];

static volatile int g_ddcf0Sink;
void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx) { ASM_OPAQUE(); g_ddcf0Sink = (int)spr; }
void FeEndView(int unused, const CFeBounds *bounds) { ASM_OPAQUE(); g_ddcf0Sink = unused + (int)bounds; }

// m42x: CTexDictNodes::AllocNode (layer, parent), the real body from src/hud/hud_012.cpp (folded into CFeTexDict::Alloc 0x1C6850 by /OPT:ICF)
struct CTexDictNodes : CFeTexDict
{
    CFeSpriteDef *AllocNode(int layer, int parent);
};

static inline CFeBlock *MoveBlock(CFeBlockList *list)
{
    CFeHeap *heap = list->heap;
    CFeBlock *b = heap->freeList;
    if (!b)
        return 0;
    heap->freeList = b->next;
    if (b->next)
        b->next->prev = 0;
    CFeBlock *used = list->used;
    if (!used) {
        b->next = used;
    } else {
        b->next = used;
        used->prev = b;
    }
    list->used = b;
    return b;
}

CFeSpriteDef *CTexDictNodes::AllocNode(int layer, int parent)
{
    CONV_STACK(parent);
    CFeBlock *block = MoveBlock(&m_layers[layer].blocks);
    char *spr = (char *)(block + 1);
    *(int *)(spr + 0x38) = parent;
    return (CFeSpriteDef *)spr;
}
