// Stand-ins for the callees of 0xA01F0 Func_A01F0 (p410_fron): the buddy roster queries, Alloc, SetupPanelEx (real body)
// and the pop-up widget globals.
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "frontend/online/onlinefe.h"
#include "frontend/feheap.h"
#include "net/fesprites.h"
#include "cg1/buddyclient.h"
#include "common/pin.h"
#include "core/conv.h"

static void (*volatile g_a01Clob)();
static const void *volatile g_a01Esc;
static volatile int g_a01Sink[4];

extern float g_fe_56EBDC;  extern float g_fe_56EBB8;  extern float g_fe_56EB58;  extern float g_fe_56EB20;
extern CVec2 g_fe_4A2FD8;
void *volatile g_a01Escape[] = { &g_widgetMgr.m_w49D0.m_active, &g_widgetMgr.m_w4A10.m_layer, &g_widgetMgr.m_w4A10.Raw<void *>(0x14),
                                 &g_fe_4A2FD8 };

extern "C" {
int BuddyRosterIsPending(BuddyRosterT *e) { g_a01Esc = e; g_a01Clob(); return g_a01Sink[0]; }
int BuddyRosterFlag(BuddyRosterT *e) { g_a01Esc = e; g_a01Sink[1] = 3; g_a01Clob(); return g_a01Sink[1]; }
int BuddyRosterIsInvited(BuddyRosterT *e) { g_a01Esc = e; g_a01Sink[2] = 5; g_a01Clob(); return g_a01Sink[2]; }
int BuddyRosterIsBlocked(BuddyRosterT *e) { g_a01Esc = e; g_a01Sink[3] = 7; g_a01Clob(); return g_a01Sink[3]; }
}
PIN_FUNC(BuddyRosterIsPending);
PIN_FUNC(BuddyRosterFlag);
PIN_FUNC(BuddyRosterIsInvited);
PIN_FUNC(BuddyRosterIsBlocked);

// 0x1C6850 CFeTexDict::Alloc: the real body, a leaf that clobbers EDX/ECX but no XMM register.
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
// 0xFAD30 CFeSpriteSetup::SetupPanelEx: the real body.
#include "../../../src/net/net_004.cpp"
CVec4 g_feWhite;
static void *volatile g_a01Sink2;
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_a01Sink2 = spr; }
