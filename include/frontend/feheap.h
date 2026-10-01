// Front-end block heap and the widget base (wave 1, widgets C_vt_003AB528 / C_vt_003AB548).
//
// Widgets allocate from per-layer heaps. Each widget owns two layer numbers (m_layer and
// m_layer + 1), handed out 5 at a time from g_feNextLayer as widgets register. Blocks carry an
// 8-byte header {next, prev} in front of the memory; the layer keeps the list of blocks in use,
// its heap keeps the free list. FeFree is inlined at every call site (0xEE490 has 7 copies).
//
// MERGE ITEMS: g_feHeapLayers is the same global as g_feLayers in include/frontend/fecommon.h
// (0x557A4C, declared there as CFeLayer {mode, pad[3]}); CFeWidget is CWidget of
// include/frontend/widgetmgr.h with its data members filled in. Names are placeholders.
#ifndef FRONTEND_FEHEAP_H
#define FRONTEND_FEHEAP_H

struct CFeBlock
{
    CFeBlock *next;
    CFeBlock *prev;
};

struct CFeHeap
{
    char      m_pad00[0x10];
    CFeBlock *freeList;                 // +0x10
};

struct CFeBlockList
{
    CFeHeap  *heap;                     // +0x00 owner of the free list
    CFeBlock *used;                     // +0x04 blocks in use
};

struct CFeHeapLayer                     // 0x10 bytes
{
    int          mode;                  // +0x00
    CFeBlockList blocks;                // +0x04
    int          m_0C;
};

extern CFeHeapLayer *g_feHeapLayers;    // 0x00557A4C

// Return a block to its layer's heap.
inline void FeFree(void *mem, int layer)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &g_feHeapLayers[layer].blocks;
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

class CFeWidget;
extern int        g_feNextLayer;        // 0x00557A54 next free layer number (bumped by 5)
extern CFeWidget *g_feWidgets;          // 0x00557A58 list of registered widgets

// I11 widget base (classes.md; 45 instances in g_widgetMgr 0x54FF30).
class CFeWidget
{
public:
    virtual int  Slot0(int arg) = 0;
    virtual void Release() = 0;         // slot 1: free this widget's heap blocks

    // Inlined into each widget's Init.
    void Register()
    {
        m_active = false;
        m_0B = false;
        m_layer = g_feNextLayer;
        g_feNextLayer += 5;
        m_next = g_feWidgets;
        g_feWidgets = this;
    }

    CFeWidget *m_next;                  // +0x04
    short      m_layer;                 // +0x08
    bool       m_active;                // +0x0A
    bool       m_0B;                    // +0x0B
};

#endif
