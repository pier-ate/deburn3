// Stand-ins for the callees of 0xA8330 (p221_fe).
#include "frontend/online/screens_online_004.h"
#include "frontend/feicons.h"
#include "net/fesprites.h"
#include "frontend/C_vt_003AB5D8.h"
#include "frontend/screenmgr.h"
#include "core/conv.h"
#include "common/align.h"
#include "audio/sfxplayer.h"

CVec4 g_feListColour;
CVec2 g_feScrollAnchor;
float g_feScrollHeight;
int g_feTextureId;
void *volatile g_onl8330Escape[] = { &g_feListColour, &g_feScrollAnchor, &g_feScrollHeight, &g_feTextureId };
static void (*volatile g_onl8330Clob)();
static volatile int g_onl8330Sink[8];
static CVec4 *volatile g_onl8330Aligned;
static volatile float g_onl8330F;

// 0x1C6850 CFeTexDict::Alloc: the real body (copy of src/cg1/render2d/render2d_006.cpp), a leaf that
// clobbers EDX/ECX but no XMM register.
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

// 0x1C32C0: this on the stack, size=EAX, pivot=ECX, then data, anchor, colour on the stack (ret 0x10).
void CFeSpriteDef::SetupAnchoredRect(const CVec2 *size, const CVec2 *pivot, const void *data, const CVec2 *anchor, const CVec4 *colour)
{
    CONV_STACK_THIS();
    CONV_STACK(data);
    CONV_STACK(anchor);
    CONV_STACK(colour);
    g_onl8330Sink[0] = (int)size;
    g_onl8330Sink[1] = (int)pivot;
    CVec2 al(1.0f, 2.0f);
    g_onl8330Aligned = (CVec4 *)&al;
    g_onl8330Sink[2] = (int)data;
    g_onl8330Sink[3] = (int)anchor;
    g_onl8330Sink[4] = (int)colour;
    g_onl8330Sink[5] = (int)this;
}

// 0xE2880 C_vt_003AB5D8::Init: this and anchor on the stack, list=EAX, pivot=ECX, height=XMM0, ret 8; realigns.
bool C_vt_003AB5D8::Init(const CVec2 *pivot, const CFeListPos *list, const CVec2 *anchor, float height)
{
    CONV_STACK_THIS();
    CONV_STACK(anchor);
    g_onl8330Sink[6] = list->pos << (int)pivot;
    g_onl8330Sink[7] = (int)pivot->x;
    g_onl8330F = height;
    CVec4 al;
    al.x = 1.0f;
    g_onl8330Aligned = &al;
    g_onl8330Clob();
    g_onl8330Sink[0] = (int)anchor->x;
    return true;
}

// 0xFAD30 CFeSpriteSetup::SetupPanelEx: the real body.
#include "../../../src/net/net_004.cpp"
CVec4 g_feWhite;
#include "common/pin.h"
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_onl8330Sink[0] = (int)spr + (int)ctx; }
