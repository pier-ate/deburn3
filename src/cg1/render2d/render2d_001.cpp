// 2D/UI rendering library, first part (config/tu_split.csv tu 543, 0x1BF590-0x1C0430).
// 0x1BF590-0x1BF760 is really the end of the sphere-tree TU (online_010, 0x1BEEF0): detaching
// nodes and the leaf query (see include/cg1/spheretree.h). The 2D library proper starts at 0x1BF760.
#include "cg1/spheretree.h"
#include "cg1/twod.h"
#include "rw/rwcore.h"
#include <string.h>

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

// FUNCTION: 0x001bf760
// Resets the RenderWare Xbox driver to the 2D library's default state: shaders and bound textures
// cleared, the per-stage texture stage states and the global render states queued with their
// defaults (the inlined RwXbSetStageState / RwXbSetRenderState queue pattern), then flushed.
void Reset2DRenderState()
{
    float one = 1.0f;
#define ONE_BITS (*(RwUInt32 *)&one)
    RwXbSetVertexShader(0);
    RwXbSetPixelShader(0);
    RwUInt32 stage = 0;
    memset(g_rwXbStageTexture, 0, sizeof g_rwXbStageTexture);
    do {
        RwXbSetStageState(stage, 12, 1);
        RwXbSetStageState(stage, 16, 1);
        RwXbSetStageState(stage, 0, 1);
        RwXbSetStageState(stage, 1, 1);
        RwXbSetStageState(stage, 2, 1);
        RwXbSetStageState(stage, 3, 2);
        RwXbSetStageState(stage, 4, 2);
        RwXbSetStageState(stage, 5, 1);
        RwXbSetStageState(stage, 6, 0);
        RwXbSetStageState(stage, 7, 0);
        RwXbSetStageState(stage, 9, 0);
        RwXbSetStageState(stage, 10, 0);
        RwXbSetStageState(stage, 11, 0);
        RwXbSetStageState(stage, 21, 0);
        RwXbSetStageState(stage, 20, 1);
        stage++;
    } while (stage < 4);
    RwXbSetRenderState(0x39, 0x203);
    RwXbSetRenderState(0x3e, 0x302);
    RwXbSetRenderState(0x3f, 0x303);
    RwXbSetRenderState(0x41, 0x0);
    RwXbSetRenderState(0x42, 0x1d01);
    RwXbSetRenderState(0x43, 0x10101);
    RwXbSetRenderState(0x4a, 0x8006);
    RwXbSetRenderState(0x4c, 0x4);
    RwXbSetRenderState(0x4d, 0x0);
    RwXbSetRenderState(0x4e, 0x0);
    RwXbSetRenderState(0x4f, 0x0);
    RwXbSetRenderState(0x50, 0x0);
    RwXbSetRenderState(0x51, 0x0);
    RwXbSetRenderState(0x52, 0x1);
    RwXbSetRenderState(0x53, 0x0);
    RwXbSetRenderState(0x5c, 0x0);
    RwXbSetRenderState(0x5d, 0x3);
    RwXbSetRenderState(0x60, ONE_BITS);
    RwXbSetRenderState(0x61, 0x0);
    RwXbSetRenderState(0x62, 0x0);
    RwXbSetRenderState(0x63, 0x0);
    RwXbSetRenderState(0x64, 0x0);
    RwXbSetRenderState(0x65, 0x0);
    RwXbSetRenderState(0x66, 0x0);
    RwXbSetRenderState(0x67, 0x0);
    RwXbSetRenderState(0x68, 0x1);
    RwXbSetRenderState(0x69, 0x1);
    RwXbSetRenderState(0x6a, 0x2);
    RwXbSetRenderState(0x6b, 0x1);
    RwXbSetRenderState(0x6c, 0x2);
    RwXbSetRenderState(0x6d, 0x0);
    RwXbSetRenderState(0x6e, 0x2);
    RwXbSetRenderState(0x6f, 0x1);
    RwXbSetRenderState(0x70, 0x2);
    RwXbSetRenderState(0x71, 0x0);
    RwXbSetRenderState(0x72, 0x0);
    RwXbSetRenderState(0x73, 0x0);
    RwXbSetRenderState(0x76, 0x0);
    RwXbSetRenderState(0x89, 0x0);
    RwXbSetRenderState(0x8a, 0x0);
    RwXbSetRenderState(0x8b, 0x1b02);
    RwXbSetRenderState(0x8c, 0x1b02);
    RwXbSetRenderState(0x8d, 0x0);
    RwXbSetRenderState(0x8e, 0x0);
    RwXbSetRenderState(0x8f, 0x1);
    RwXbSetRenderState(0x90, 0x0);
    RwXbSetRenderState(0x92, 0x901);
    RwXbSetRenderState(0x93, 0x900);
    RwXbSetRenderState(0x95, 0x0);
    RwXbSetRenderState(0x96, 0x0);
    RwXbSetRenderState(0x97, 0x0);
    RwXbSetRenderState(0x98, 0x1);
    RwXbSetRenderState(0x99, 0xffffffff);
    RwXbSetRenderState(0x9b, 0x0);
    RwXbSetRenderState(0x9c, 0x200);
    RwXbSetRenderState(0x9d, ONE_BITS);
    RwXbSetRenderState(0x9f, 0x1);
    RwXbSetRenderState(0xa0, 0x0);
    RwXbSetRenderState(0xa1, 0x1);
    RwXbSetRenderState(0xa2, 0x1);
    RwXbSetRenderState(0xa3, 0x0);
    RwXbSetRenderState(0xa4, 0x0);
    RwXbSetRenderState(0xa5, 0x0);
    RwXbFlushRenderStates();
#undef ONE_BITS
}
