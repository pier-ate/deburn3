// Packed-table fix-up, fixed-size pools and a bounding-sphere hierarchy, config/tu_split.csv
// tu 542 (0x1BEEF0-0x1BF590). See include/cg1/spheretree.h.
#include <stddef.h>
#include "cg1/spheretree.h"

// FUNCTION: 0x001beef0
void CPackedTable::Fixup()
{
    m_entries = (SPackedEntry *)((char *)m_entries + (int)this);
    for (int i = 0; i < m_count; i++)
        m_entries[i].m_data += (int)this;
}

// FUNCTION: 0x001bef30  (NONMATCHING: count and stride swap EBP/EDI only; tried: stride decl before node, 0..count-1 loop, final store order, indexed copy loop, split prev decl; suspect: count is unsigned in the original signature or a counter/local shape; esc156: two driver sites like the game's four (EAX = 0x10, EBX = 0x50 / 0x198 constants, count/init/memory varying; the old single site passed g_memory): unchanged; best score 17)
// Carves `memory` into `count` aligned elements of `size` bytes and chains them; each one is
// filled from `init` when given.
void CPool::Init(int size, int align, int count, const void *init, void *memory)
{
    if (align == 0)
        m_align = 1;
    else
        m_align = align;
    if (count == 0) {
        m_block = NULL;
        m_stride = size;
        m_count = 0;
        m_free = NULL;
        return;
    }
    SPoolNode *node = (SPoolNode *)((((int)memory + m_align + 7) & ~(m_align - 1)) - 8);
    int stride = (m_align + size + 7) & ~(m_align - 1);
    m_block = node;
    m_free = node;
    node->m_prev = NULL;
    for (unsigned int i = 1; i < (unsigned int)count; i++) {
        SPoolNode *prev;
        prev = node;
        node = (SPoolNode *)((char *)node + stride);
        prev->m_next = node;
        node->m_prev = prev;
    }
    node->m_next = NULL;
    if (init) {
        SPoolNode *n = m_free;
        do {
            char *dst = (char *)(n + 1);
            const char *src = (const char *)init;
            for (int j = size; j != 0; j--)
                *dst++ = *src++;
            n = n->m_next;
        } while (n);
    }
    m_stride = stride;
    m_count = count;
}

// FUNCTION: 0x001beff0
// Re-chains the free nodes in address order.
void CPool::RebuildFreeList()
{
    if (m_block == NULL || m_free == NULL)
        return;
    int count = 0;
    for (SPoolNode *n = m_free; n; n = n->m_next) {
        n->m_prev = (SPoolNode *)1;
        count++;
    }
    SPoolNode *prev = NULL;
    for (SPoolNode *n = m_block; ; n = (SPoolNode *)((char *)n + m_stride)) {
        if (n->m_prev == (SPoolNode *)1) {
            if (prev == NULL) {
                m_free = n;
                n->m_prev = NULL;
            } else {
                prev->m_next = n;
                n->m_prev = prev;
            }
            prev = n;
            if (--count == 0) {
                n->m_next = NULL;
                return;
            }
        }
    }
}

// FUNCTION: 0x001bf040
bool CSphereTree::Init()
{
    m_pending.m_next = &m_pending;
    m_pending.m_prev = &m_pending;
    m_dirty.m_next = &m_dirty;
    m_dirty.m_prev = &m_dirty;
    m_roots.m_next = &m_roots;
    m_roots.m_prev = &m_roots;
    m_free.m_next = &m_free;
    m_free.m_prev = &m_free;
    m_numFree = m_numNodes;
    for (int i = 0; i < m_numNodes; i++) {
        SSphereNode *node = &m_nodes[i];
        node->m_numChildren = 0;
        node->m_parent = NULL;
        node->m_children.m_next = &node->m_children;
        node->m_children.m_prev = &node->m_children;
        node->m_link.m_next = m_free.m_next;
        node->m_link.m_prev = &m_free;
        m_free.m_next->m_prev = &node->m_link;
        m_free.m_next = &node->m_link;
    }
    return true;
}

static inline SSphereNode *NodeOfLink(SListLink *link)
{
    return (SSphereNode *)((char *)link - 0x14);
}

// FUNCTION: 0x001bf0b0  (NONMATCHING body = game except the Insert call: ours pushes this, game passes this in EDI + push-edi placement; tried: -inlT56 driver link, node->m_parent in Insert; suspect: Insert draft keeps leaf in EDI and this on the stack, game Insert reloads leaf from [ebp+8] and uses node->m_parent; best score 39)
// Inserts the pending leaves (while free nodes last) and refits the dirty nodes.
void CSphereTree::Update()
{
    while (m_pending.m_prev != &m_pending && m_numFree >= m_numLevels) {
        SListLink *link = m_pending.m_prev;
        link->Unlink();
        Insert(&m_roots, NULL, NodeOfLink(link), 1);
    }
    while (m_dirty.m_prev != &m_dirty) {
        SListLink *link = m_dirty.m_prev;
        ((SSphereNode *)((char *)link - 0x1C))->Recompute(this);
        link->Unlink();
        link->m_next = NULL;
        link->m_prev = NULL;
    }
}

// FUNCTION: 0x001bf130  (NONMATCHING: draft)
// Walks down the levels, at each one picking the closest node whose sphere (grown to fit) still
// lies inside its parent, or taking a free node; the leaf ends up under the last level.
void CSphereTree::Insert(SListLink *list, SSphereNode *parent, SSphereNode *leaf, int level)
{
    float *limit = &m_levelRadius[level];
    for (;;) {
        float best = *limit;
        float pad = (float)(m_numLevels - level) * 0.001f + m_levelRadius[0] + leaf->m_sphere.w;
        SSphereNode *found = NULL;
        bool grown = false;
        for (SListLink *link = list->m_next; link != list; ) {
            SSphereNode *node = NodeOfLink(link);
            link = link->m_next;
            float radius = Sqrt(LengthSq(Vec4Sub(node->m_sphere, leaf->m_sphere))) + pad;
            if (radius < best) {
                if (parent) {
                    CVec4 grownSphere = node->m_sphere;
                    grownSphere.w = radius;
                    float distSq = LengthSq(Vec4Sub(grownSphere, parent->m_sphere));
                    float sum = parent->m_sphere.w + radius;
                    if (distSq > sum * sum)
                        continue;
                    float slack = parent->m_sphere.w - radius;
                    if (0.0f > slack || slack * slack <= distSq)
                        continue;
                }
                found = node;
                best = radius;
            }
        }
        if (found) {
            if (best > found->m_sphere.w) {
                found->m_sphere.w = best;
                grown = true;
            }
        } else {
            SListLink *link = m_free.m_next;
            link->Unlink();
            found = NodeOfLink(link);
            found->m_sphere.x = leaf->m_sphere.x;
            found->m_sphere.y = leaf->m_sphere.y;
            found->m_sphere.z = leaf->m_sphere.z;
            found->m_sphere.w = pad;
            found->m_dirtyLink.m_prev = NULL;
            found->m_dirtyLink.m_next = NULL;
            m_numFree--;
            if (parent) {
                parent->m_numChildren++;
                found->m_parent = parent;
                found->m_link.InsertAfter(&parent->m_children);
                float slack = found->m_parent->m_sphere.w - found->m_sphere.w;
                found->m_slackSq = slack * slack;
                if (parent->m_numChildren > 1 && parent->m_dirtyLink.m_next == NULL)
                    parent->m_dirtyLink.InsertAfter(&m_dirty);
            } else {
                found->m_link.InsertAfter(list);
            }
        }
        if (level == m_numLevels) {
            found->m_numChildren++;
            leaf->m_parent = found;
            leaf->m_link.InsertAfter(&found->m_children);
            float slack = leaf->m_parent->m_sphere.w - leaf->m_sphere.w;
            leaf->m_slackSq = slack * slack;
            if (grown && found->m_numChildren > 1 && found->m_dirtyLink.m_next == NULL)
                found->m_dirtyLink.InsertAfter(&m_dirty);
            return;
        }
        limit++;
        level++;
        list = &found->m_children;
        parent = found;
    }
}

// NONMATCHING 0x001bf410: frame slots and regalloc differ. The game keeps centre at [esp+0x10] and the scale temp at [esp+0xc] (shared with the Sqrt result); ours uses 0x14/0x20. Tried: scale in block scope (kept), sphere copy removed with centre.w = radius before SphereClassify (129), 1/(float)n inline (130), zero __m128 sum (111). Suspect: scope/packing of centre, sphere and the sqrt temp. The 1.0f literal is read from 0x10002010, not .rdata 0x3B168C. Best score 92.
// FUNCTION: 0x001bf410 ?Recompute@SSphereNode@@QAEXPAVCSphereTree@@@Z (NONMATCHING see build/attempts/0x1bf410; best score 92)
void SSphereNode::Recompute(CSphereTree *tree)
{
    CVec4 centre;
    centre.x = 0.0f;
    centre.y = 0.0f;
    centre.z = 0.0f;
    __m128 sum = centre.v;
    SListLink *link;
    for (link = m_children.m_next; link != &m_children; link = link->m_next)
        sum = _mm_add_ps(sum, NodeOfLink(link)->m_sphere.v);
    {
        float scale = 1.0f / m_numChildren;
        centre.v = _mm_mul_ps(sum, _mm_load1_ps(&scale));
    }
    float radius = 0.0f;
    for (link = m_children.m_next; link != &m_children; link = link->m_next) {
        SSphereNode *child = NodeOfLink(link);
        float r = child->m_sphere.w + tree->m_levelRadius[0] + Sqrt(LengthSq(Vec4Sub(centre, child->m_sphere)));
        if (r > radius) {
            radius = r;
            if (r > m_sphere.w)
                return;
        }
    }
    if (m_parent) {
        CVec4 sphere;
        sphere.x = centre.x;
        sphere.y = centre.y;
        sphere.z = centre.z;
        sphere.w = radius;
        if (SphereClassify(sphere, m_parent->m_sphere) != 2)
            return;
        if (m_parent->m_dirtyLink.m_next == NULL)
            m_parent->m_dirtyLink.InsertAfter(&tree->m_dirty);
    }
    m_sphere.x = centre.x;
    m_sphere.y = centre.y;
    m_sphere.z = centre.z;
    m_sphere.w = radius;
    for (link = m_children.m_next; link != &m_children; link = link->m_next) {
        SSphereNode *child = NodeOfLink(link);
        float slack = child->m_parent->m_sphere.w - child->m_sphere.w;
        child->m_slackSq = slack * slack;
    }
}
