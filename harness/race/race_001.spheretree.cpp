// 0x1BF590 CSphereTree::RemoveChild: copy of the matched body (src/cg1/render2d/render2d_001.cpp).
#include "cg1/spheretree.h"
// dirty list and moved to the free list; otherwise it is queued on the dirty list.
void CSphereTree::RemoveChild(SSphereNode *node)
{
    SSphereNode *parent = node->m_parent;
    node->m_link.Unlink();
    parent->m_numChildren--;
    node->m_parent = 0;
    if (parent->m_numChildren == 0) {
        if (parent->m_parent)
            RemoveChild(parent);
        else
            parent->m_link.Unlink();
        if (parent->m_dirtyLink.m_next) {
            parent->m_dirtyLink.m_prev->m_next = parent->m_dirtyLink.m_next;
            parent->m_dirtyLink.m_next->m_prev = parent->m_dirtyLink.m_prev;
        }
        parent->m_link.m_next = m_free.m_next;
        parent->m_link.m_prev = &m_free;
        m_free.m_next->m_prev = &parent->m_link;
        m_free.m_next = &parent->m_link;
        m_numFree++;
    } else if (!parent->m_dirtyLink.m_next) {
        parent->m_dirtyLink.m_next = m_dirty.m_next;
        parent->m_dirtyLink.m_prev = &m_dirty;
        m_dirty.m_next->m_prev = &parent->m_dirtyLink;
        m_dirty.m_next = &parent->m_dirtyLink;
    }
}
