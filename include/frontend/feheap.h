// CFeWidget, the base of the front end's widgets. The sprite pool (CFeSpritePool) is in frontend/fefade.h.
//
// Widgets allocate from per-layer heaps. Each widget owns two layer numbers (m_layer and
// m_layer + 1), handed out 5 at a time from g_frontEndShared.m_nextLayer as widgets register. Blocks carry an
// 8-byte header {next, prev} in front of the memory; the layer keeps the list of blocks in use,
// its heap keeps the free list. Freeing is CFeSpritePool::Free (FeFree).
#ifndef FRONTEND_FEHEAP_H
#define FRONTEND_FEHEAP_H

#include "frontend/fefade.h"

// I11 widget base (classes.md; 45 instances in g_widgetMgr 0x54FF30).
class CFeWidget
{
public:
    virtual void UpdateFrame(int arg) = 0;    // slot 0: update (0x249B0, the shared empty one, is `ret 4`)
    virtual void Release() = 0;         // slot 1: free this widget's heap blocks

    // Inlined into each widget's Init.
    void Register(int layers = 5)
    {
        m_active = false;
        m_0B = false;
        m_layer = g_frontEndShared.m_nextLayer;
        g_frontEndShared.m_nextLayer += layers;
        m_next = g_frontEndShared.m_widgets;
        g_frontEndShared.m_widgets = this;
    }

    // A field of a derived widget by byte offset, for the screens that use widget fields without a name yet.
    template <class T> T &Raw(int offset) { return *(T *)((char *)this + offset); }

    CFeWidget *m_next;                  // +0x04
    short      m_layer;                 // +0x08
    bool       m_active;                // +0x0A
    bool       m_0B;                    // +0x0B no reader found
};

#endif
