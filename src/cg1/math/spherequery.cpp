// Searching a tree of bounding spheres (cg1/spheretree.h): calls a function for every leaf that lies at
// least partly between the query's six planes.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "cg1/spheretree.h"
#include "cg1/twod.h"
#include "rw/rwcore.h"
#include <string.h>

// FUNCTION: 0x001bf640
// Also tests the leaves that wait to be put into the tree, one by one. A link lies 0x14 bytes into its node (SSphereNode::m_link).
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

// FUNCTION: 0x001bf6e0
// Goes through a node and what is below it. `mode` is the result for the parent: 1 = it crosses a plane, so this node is tested; 2 = it is
// inside, and so is everything below. The callback then gets a `box` that nobody filled in.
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
