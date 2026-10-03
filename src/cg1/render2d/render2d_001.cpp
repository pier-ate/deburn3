// 2D/UI rendering library, first part (config/tu_split.csv tu 543, 0x1BF590-0x1C0430).
// 0x1BF590-0x1BF760 is really the end of the sphere-tree TU (online_010, 0x1BEEF0): detaching
// nodes and the leaf query (see include/cg1/spheretree.h). The 2D library proper starts at 0x1BF760.
#include "cg1/spheretree.h"

// FUNCTION: 0x001bf590
// Detaches `node` from its parent. A parent left without children is unlinked, taken off the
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

// FUNCTION: 0x001bf6e0
void CSphereQueryTree::Visit(SSphereNode *node, int mode)
{
    SSphereHit box;
    int result = mode;
    if (mode == 1) {
        result = SphereTest(node, m_query, &box);
        if (result == 0)
            return;
    }
    if (node->m_numChildren == 0) {
        m_callback(node, result, &box, m_ctx);
        return;
    }
    for (SListLink *l = node->m_children.m_next; l != &node->m_children;) {
        SSphereNode *child = (SSphereNode *)((char *)l - 0x14);
        l = l->m_next;
        Visit(child, result);
    }
}

// FUNCTION: 0x001bf640
void CSphereQueryTree::Query(const CVec4 *query, SphereQueryFn fn, void *ctx)
{
    SSphereHit box;
    m_query = query;
    m_callback = fn;
    m_ctx = ctx;
    for (SListLink *l = m_roots.m_next; l != &m_roots; l = l->m_next)
        Visit((SSphereNode *)((char *)l - 0x14), 1);
    for (SListLink *l = m_pending.m_next; l != &m_pending; l = l->m_next) {
        SSphereNode *leaf = (SSphereNode *)((char *)l - 0x14);
        int result = SphereTest(leaf, m_query, &box);
        if (result)
            m_callback(leaf, result, &box, m_ctx);
    }
}
