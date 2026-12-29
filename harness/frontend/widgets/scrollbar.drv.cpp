// Harness driver for src/frontend/widgets/scrollbar.cpp.
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "common/conv.h"

extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };

// 0x1C68C0 stand-in: mem=EAX, layer=ECX, this on the stack (ret 4); the FeFree body
// (include/frontend/feheap.h) on this object's layer table at +0x2C.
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
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

// Init (0xE2880) and SetupArrow (0xE2A60) callees, as in widgets_006's former harness.
CFeUVRect  g_iconRects[20];
static volatile int g_sink5D8[4];
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_sink5D8[0] = (int)spr; }
#include "frontend/widgets/fe_setimage.h"
// 0x1C6850 CFeSpritePool::Alloc: this=ECX, layer=EAX, parent on the stack (ret 4); the real body.
CFeSpriteDef *CFeSpritePool::Alloc(int parent, int layer)
{
    CFeBlockList *list = &m_layers[layer].blocks;
    CFeBlock *b = list->heap->freeList;
    if (b) {
        list->heap->freeList = b->next;
        if (b->next)
            b->next->prev = 0;
        b->next = list->used;
        if (list->used)
            list->used->prev = b;
        list->used = b;
    }
    CFeSpriteDef *s = (CFeSpriteDef *)(b + 1);
    *(int *)((char *)s + 0x38) = parent;
    return s;
}

CB3ScrollBarComponent g_scrollBar;
CFeListPos    g_scrollList;
CVec2         g_v1, g_v2;

// The game's callers of Init have 8-aligned frames.
static __declspec(noinline) void InitCaller()
{
    CVec2 aligned(1.0f, 2.0f);
    g_sink5D8[1] = (int)&aligned;
    g_sink5D8[2] = (int)&g_frontEndShared.m_spritePool.m_rootNode;
    g_scrollBar.Init(&g_v2, &g_v1, &g_scrollList, 300.0f);
}

extern "C" __declspec(dllexport) void HarnessEntry(int arg)
{
    CFeWidget *w = &g_scrollBar;
    w->UpdateFrame(arg);
    w->Release();
    g_widgetMgr.m_scrollBar.Release();      // 0x901B8 etc.: direct calls, this in ECX
    InitCaller();
}
