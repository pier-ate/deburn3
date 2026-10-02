// Harness driver for src/frontend/widgets/C_vt_003AB5D8.cpp.
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "common/conv.h"

extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

int        g_feScreenPhase;
CFeFade    g_feFade;
CVec4      g_feColourHighlight;
CFeTexDict g_feTexDict;

// 0x1C68C0 stand-in: mem=EAX, layer=ECX, this on the stack (ret 4); the FeFree body
// (include/frontend/feheap.h) on this object's layer table at +0x2C.
void CFeTexDict::Free(void *mem, int layer)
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

C_vt_003AB5D8 g_scrollBar;

extern "C" __declspec(dllexport) void HarnessEntry(int arg)
{
    CFeWidget *w = &g_scrollBar;
    w->Slot0(arg);
    w->Release();
    g_widgetMgr.m_w6078.Release();      // 0x901B8 etc.: direct calls, this in ECX
}
