// Stand-ins for src/frontend/online/creategame.cpp's 0xB3840 OnlineEnterWait (copy of the creategame.help.cpp stand-ins).
#include "frontend/online/signin.h"
#include "frontend/online/terms.h"
#include "frontend/online/onlinefe.h"
#include "frontend/barsprites.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"
#include "common/align.h"
#include "render/graphicsmgr.h"

static void (*volatile g_enLib)(int);
static volatile int g_enSink[16];
static volatile float g_enF, g_enF2;
static void *volatile g_enAlignedPtr;
static void *volatile g_enEsc[4];

// 0x1C6850 CFeSpritePool::Alloc: the real body (copy of src/cg1/render2d/batch2d.cpp), a leaf that
// clobbers EDX/ECX but no XMM register.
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

// 0x1C68C0 CFeSpritePool::Free: mem=EAX, layer=ECX, this on the stack (ret 4); holds an aligned local.
void CFeSpritePool::Free(int layer, void *mem)
{
    CONV_STACK_THIS();
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &(*(CFeHeapLayer **)((char *)this + 0x2C))[layer].blocks;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    list->heap->freeList = block;
    CVec2 v(1.0f, 2.0f);
    g_enAlignedPtr = &v;
}

// 0x1C2790 CFeSpriteDef::SetupTextBox: this=ESI, height=XMM6, seven stack arguments, ret 0x1C; aligned frame.
void CFeSpriteDef::SetupTextBox(float height, const CVec2 *pos, const CVec2 *pivot, const CFrontEndShared *fade,
                                const unsigned short *text, const void *params, int a, int b)
{
    g_enF = height;
    XmmBusy6();
    g_enF2 = height;
    CONV_STACK(pos);
    CONV_STACK(pivot);
    CONV_STACK(fade);
    CONV_STACK(text);
    CONV_STACK(params);
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();
    char *p = (char *)this;
    g_enLib(8);
    g_enSink[10] = p[8];
    g_enSink[14] = p[10];
    g_enSink[11] = p[9];
    g_enSink[0] = (int)pos;
    g_enSink[2] = (int)pivot;
    g_enSink[3] = (int)fade;
    g_enSink[4] = (int)text;
    g_enSink[5] = (int)params;
    g_enSink[6] = a;
    g_enSink[7] = b;
}

// 0xD06F0 CB3PassCodeComponent::Init: this=EDI (kept across the call), returns true; holds an aligned frame.
bool CB3PassCodeComponent::Init()
{
    ALIGN_NEED();
    int keep = g_enSink[3];   // esc363: a second value live across the call takes ESI (the game's ESI is a callee arg)
    g_enSink[4] = keep;
    g_enLib(9);
    m_numTyped = 0;
    m_panel = 0;
    g_enSink[5] = keep;
    g_enSink[6] = keep;
    return true;
}

extern CVec2 g_signInWaitPanelPivot;
extern CVec2 g_passcodePanelPivot;

CFeTextBoxParams g_feTextBoxParams;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_56F598
void *volatile g_enEscape[] = { &g_widgetMgr.m_text.m_layer, &g_widgetMgr.m_text.m_active, &g_widgetMgr.m_text.Raw<void *>(0x30), &g_widgetMgr.m_text.Raw<void *>(0x34), &g_signInWaitPanelPivot, &g_frontEndShared.m_spritePool, &g_graphicsManager.m_font,
                                &g_feTextBoxParams, &g_frontEndShared.m_spritePool.m_rootNode };
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_enSink[12] = (int)spr; }
#include "../../../src/frontend/render/panelexsprite.cpp"

