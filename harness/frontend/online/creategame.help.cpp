// Stand-ins for src/frontend/online/creategame.cpp's help-text functions (p211_fe; 0x98BC0, 0x98D20).
#include "frontend/online/creategame.h"
#include "frontend/online/terms.h"
#include "frontend/online/onlinefe.h"
#include "frontend/barsprites.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"
#include "common/align.h"
#include "render/graphicsmgr.h"

static void (*volatile g_hlLib)(int);
static volatile int g_hlSink[16];
static volatile float g_hlF, g_hlF2;
static void *volatile g_hlAlignedPtr;
static void *volatile g_hlEsc[4];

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
    g_hlAlignedPtr = &v;
}

// 0x1C2790 CFeSpriteDef::SetupTextBox: this=ESI, height=XMM6, seven stack arguments, ret 0x1C; aligned frame.
void CFeSpriteDef::SetupTextBox(float height, const CVec2 *pos, const CVec2 *pivot, const CFrontEndShared *fade,
                                const unsigned short *text, const void *params, int a, int b)
{
    g_hlF = height;
    XmmBusy6();
    g_hlF2 = height;
    CONV_STACK(pos);
    CONV_STACK(pivot);
    CONV_STACK(fade);
    CONV_STACK(text);
    CONV_STACK(params);
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();
    g_hlEsc[3] = (void *)pos;
    g_hlEsc[2] = (void *)pivot;
    char *p = (char *)this;
    g_hlSink[10] = p[8];
    g_hlLib(8);
    g_hlSink[14] = p[10];
    g_hlSink[11] = p[9];
    g_hlEsc[0] = (void *)fade;      // match_m26: one sink per argument (the connecting.activate.cpp shape);
    g_hlEsc[1] = (void *)text;      // the summed form gave this=EAX
    g_hlEsc[2] = (void *)params;
    g_hlSink[12] = a;
    g_hlSink[13] = b;
}

extern CVec2 g_createGameHelpPanelPivot;
CFeTextBoxParams g_feTextBoxParams;
void *volatile g_hlEscape[] = { &g_widgetMgr.m_text.m_layer, &g_widgetMgr.m_text.m_active, &g_widgetMgr.m_text.Raw<void *>(0x30), &g_widgetMgr.m_text.Raw<void *>(0x34), &g_createGameHelpPanelPivot, &g_graphicsManager.m_font,
                                &g_feTextBoxParams, &g_frontEndShared.m_spritePool.m_rootNode };
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_hlSink[12] = (int)spr; }
#include "../../../src/frontend/render/panelexsprite.cpp"
// sv36_05: another of SetupPanelEx's game callers writes a CVec2 in its own body (R11), so the game's
// SetupPanelEx takes `this` on the stack (0x98BC0 pushes it); this exported caller reproduces that.
extern "C" __declspec(dllexport) void HarnessPanelAligned(CFeSpriteSetup *s, int n)
{
    CVec2 v((float)n, 2.0f);
    g_hlAlignedPtr = &v;
    s->SetupPanelEx(&v, &v, &v, n, 0);
}

// 0x1B2EA0 WStrNCat: dst=EAX, src=ECX, size on the stack (caller-pop); writes through dst, clobbers via g_hlLib.
#include "cg1/wstring.h"
UTF16 *WStrNCat(UTF16 *dst, int size, const UTF16 *src)
{
    // The real body (copy of src/cg1/string/wstring.cpp): the final link sees it, so the caller
    // knows exactly what it reads and writes (the sep[] stores are scheduled by that).
    { const void *sizeAddr = &size; (void)sizeAddr; }
    UTF16 *last = dst + size - 1;
    while (*dst != 0)
        dst++;
    *dst = *src;
    while (dst < last) {
        if (*src == 0)
            return dst;
        *++dst = *++src;
    }
    *last = 0;
    return last;
}
