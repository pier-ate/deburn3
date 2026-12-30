// CFeWidget, the base of the front end's widgets. The sprite pool (CFeSpritePool) is in frontend/fefade.h.
//
// Widgets allocate from per-layer heaps. Each widget owns the layers from m_layer on, as many as it asks for when it
// registers (1 to 6), handed out from g_frontEndShared.m_nextLayer. A higher layer is drawn later. Blocks carry an
// 8-byte header {next, prev} in front of the memory; the layer keeps the list of blocks in use,
// its heap keeps the free list. Freeing is CFeSpritePool::Free (FeFree).
#ifndef FRONTEND_FEHEAP_H
#define FRONTEND_FEHEAP_H

#include "frontend/fefade.h"

// The base of all widgets; the objects themselves are members of g_widgetMgr (0x54FF30, frontend/widgetmgr.h).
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

    // The common start of every widget's own opening method (Prepare, Open, Setup ..), inlined into each. The name is the
    // PS2 prototype's (CB3MenuComponentBase::Prepare). Call it as CFeWidget::Prepare(): most widgets hide it.
    void Prepare()
    {
        m_active = true;
        m_0B = false;
    }

    // A field of a derived widget by byte offset, for the screens that use widget fields without a name yet.
    template <class T> T &Raw(int offset) { return *(T *)((char *)this + offset); }

    CFeWidget *m_next;                  // +0x04
    short      m_layer;                 // +0x08
    bool       m_active;                // +0x0A
    bool       m_0B;                    // +0x0B only cleared, in Register and Prepare; no reader found
};

#endif
