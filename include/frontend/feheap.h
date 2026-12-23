// Front-end block heap and the widget base (wave 1, widgets C_vt_003AB528 / C_vt_003AB548).
//
// Widgets allocate from per-layer heaps. Each widget owns two layer numbers (m_layer and
// m_layer + 1), handed out 5 at a time from g_feNextLayer as widgets register. Blocks carry an
// 8-byte header {next, prev} in front of the memory; the layer keeps the list of blocks in use,
// its heap keeps the free list. Freeing is CFeTexDict::Free (FeFree), below.
//
// g_feHeapLayers (0x557A4C) was also fecommon.h's g_feLayers (CFeLayer {mode, pad[3]}), and
// CFeWidget was widgetmgr.h's CWidget (header consolidation). Names are placeholders.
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


// The 2D library's sprite-pool object at 0x557A20 (render2d_006). Its +0x2C is the heap layer
// table. Free (0x1C68C0, mem=EAX, layer=ECX, this on the stack, ret 4) is FeFree: defined
// `inline` in its own file, so LTCG inlines it into the widgets (0xEE490 has 7 copies) while
// 0xE2B50 calls it out of line.
struct CFeTexDict
{
    // 0x1C6850: takes a free sprite node from a layer's heap and returns its payload (node+8);
    // `parent` (in practice g_feTextureId) is stored at +0x38 of the node (this=ECX, layer=EAX,
    // parent on the stack, ret 4). Was also declared as `int Find(int id)` (feheap.h),
    // `FeAllocSprite` (fesprite.h) and hud's CHudView::AllocSprite.
    // match_m24/m26: the original declares it (parent, layer). Arguments are evaluated right to left, so its
    // callers compute the layer before they load and push the parent; with (layer, parent) the parent's
    // load+push came first and took EAX (0xEDC70, 0xEDAF0, 0x96120, 0xED090 MATCH). Call it directly: an
    // inline (layer, parent) forwarder is not equivalent (it moved ShowCentre 0xB84C0's `parent` to the stack).
    struct CFeSpriteDef *Alloc(int parent, int layer);
    void Free(int layer, void *mem);    // 0x1C68C0

    // The same body inlined: the game inlines FeFree into loops (e.g. 0xD3860) and calls
    // 0x1C68C0 out of line from straight-line code in the same TU, which one definition marked
    // `inline` can't reproduce (LTCG inlines every site), so the loops use this copy (W4D).
    // esc678: __forceinline; as a plain in-class inline the whole-program link called an out-of-line copy
    // five times from 0xD1440 (a harness MATCH).
    __forceinline void FreeInline(void *mem, int layer)
    {
        CFeBlock *block = (CFeBlock *)mem - 1;
        CFeBlockList *list = &m_layers[layer].blocks;
        if (block->next)
            block->next->prev = block->prev;
        if (block->prev) {
            block->prev->next = block->next;
            block->prev = 0;
        } else {
            // matching (i4w): VC folds the null test away, but it sets the ECX / EDX order of the push below
            list->used = block->next ? block->next : 0;
        }
        block->next = list->heap->freeList;
        if (block->next)
            block->next->prev = block;
        list->heap->freeList = block;
    }

    char          m_pad00[0x14];
    // +0x14 (0x557A34): the frontend's texture id, the `parent` every widget passes to Alloc. esc70: the
    // game reads it as a member of this address-taken object, so LTCG keeps its loads in order with
    // stores through pointers and reloads it after calls. A standalone `g_feTextureId` let LTCG move the
    // load (Show 0xC6690); esc71 converted every use to this member and removed the global.
    int           m_textureId;
    char          m_pad18[0x14];
    CFeHeapLayer *m_layers;             // +0x2C (0x557A4C)
};
extern CFeTexDict g_feTexDict;          // 0x00557A20

class CFeWidget;
extern int        g_feNextLayer;        // 0x00557A54 next free layer number (bumped by 5)
extern CFeWidget *g_feWidgets;          // 0x00557A58 list of registered widgets

// I11 widget base (classes.md; 45 instances in g_widgetMgr 0x54FF30).
class CFeWidget
{
public:
    virtual void Slot0(int arg) = 0;    // slot 0: update (0x249B0, the shared empty one, is `ret 4`)
    virtual void Release() = 0;         // slot 1: free this widget's heap blocks

    // Inlined into each widget's Init.
    void Register(int layers = 5)
    {
        m_active = false;
        m_0B = false;
        m_layer = g_feNextLayer;
        g_feNextLayer += layers;
        m_next = g_feWidgets;
        g_feWidgets = this;
    }

    // W4B (added): a field of a derived widget by byte offset, for the screens that poke widget
    // internals inline before the layouts are named. MERGE ITEM: replace each use by a named member.
    template <class T> T &Raw(int offset) { return *(T *)((char *)this + offset); }

    CFeWidget *m_next;                  // +0x04
    short      m_layer;                 // +0x08
    bool       m_active;                // +0x0A
    bool       m_0B;                    // +0x0B
};

#endif
