// Packed-table fix-up, fixed-size pools and a bounding-sphere hierarchy, config/tu_split.csv
// tu 542 (0x1BEEF0-0x1BF590). See include/cg1/spheretree.h.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include "core/consts/oldnames.h"
#include <stddef.h>
#include "cg1/spheretree.h"
#include "core/rdataconst.h"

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

// FUNCTION: 0x001bf0b0
// (esc257: the chained `link->m_next = link->m_prev = NULL` gives the game's +4-then-+0 store order; esc262: R9 on
// both calls: Insert declared (parent, list, ...) since the game sets list EAX before parent ECX, and the refit is
// the tree's member RefitNode(node) since the game sets node EDI before pushing the tree.)
// Inserts the pending leaves (while free nodes last) and refits the dirty nodes.
void CSphereTree::Update()
{
    while (m_pending.m_prev != &m_pending && m_numFree >= m_numLevels) {
        SListLink *link = m_pending.m_prev;
        link->Unlink();
        Insert(NULL, &m_roots, NodeOfLink(link), 1);
    }
    while (m_dirty.m_prev != &m_dirty) {
        SListLink *link = m_dirty.m_prev;
        RefitNode((SSphereNode *)((char *)link - 0x1C));
        link->Unlink();
        link->m_next = link->m_prev = NULL;
    }
}

// FUNCTION: 0x001bf130
// Walks down the levels, at each one picking the closest node whose sphere (grown to fit) still
// lies inside its parent, or taking a free node; the leaf ends up under the last level.
void CSphereTree::Insert(SSphereNode *parent, SListLink *list, SSphereNode *leaf, int level)
{
again:
    SSphereNode *found = NULL;
    bool grown = false;
    float bestRadius = m_levelRadius[level];
    float paddedRadius = (float)(m_numLevels - level) * 0.001f + m_levelRadius[0];
    paddedRadius += leaf->m_sphere.w;
    for (SListLink *link = list->m_next; link != list;) {
        SSphereNode *node = NodeOfLink(link);
        link = link->m_next;
        float radius = Vec4Sub(node->m_sphere, leaf->m_sphere).Length() + paddedRadius;
        if (bestRadius > radius) {
            if (parent) {
                CVec4 nodeCentre;
                nodeCentre.v = node->m_sphere.v;
                CVec4 grownSphere;
                grownSphere.x = nodeCentre.x;
                grownSphere.y = nodeCentre.y;
                grownSphere.z = nodeCentre.z;
                grownSphere.w = radius;
                const CVec4 &outer = node->m_parent->m_sphere;
                float distSq = LengthSq(Vec4Sub(grownSphere, outer));
                float radiusSum = outer.w + grownSphere.w;
                if (distSq > radiusSum * radiusSum)
                    continue;
                float radiusDiff = outer.w - grownSphere.w;
                if (radiusDiff < 0.0f || !(radiusDiff * radiusDiff > distSq))
                    continue;
            }
            found = node;
            bestRadius = radius;
        }
    }
    if (found) {
        if (bestRadius > found->m_sphere.w) {
            found->m_sphere.w = bestRadius;
            grown = true;
        }
    } else {
        CVec4 leafCentre;
        leafCentre.v = leaf->m_sphere.v;
        SListLink *link = m_free.m_next;
        link->Unlink();
        found = NodeOfLink(link);
        found->m_sphere.x = leafCentre.x;
        found->m_sphere.y = leafCentre.y;
        found->m_sphere.z = leafCentre.z;
        found->m_sphere.w = paddedRadius;
        found->m_dirtyLink.m_prev = NULL;
        found->m_dirtyLink.m_next = NULL;
        m_numFree--;
        if (parent) {
            parent->m_numChildren++;
            found->m_parent = parent;
            found->m_link.m_next = parent->m_children.m_next;
            found->m_link.m_prev = &parent->m_children;
            parent->m_children.m_next->m_prev = &found->m_link;
            parent->m_children.m_next = &found->m_link;
            float slack = found->m_parent->m_sphere.w - found->m_sphere.w;
            found->m_slackSq = slack * slack;
            if (parent->m_numChildren > 1 && parent->m_dirtyLink.m_next == NULL) {
                parent->m_dirtyLink.m_next = m_dirty.m_next;
                parent->m_dirtyLink.m_prev = &m_dirty;
                m_dirty.m_next->m_prev = &parent->m_dirtyLink;
                m_dirty.m_next = &parent->m_dirtyLink;
            }
        } else {
            found->m_link.m_next = list->m_next;
            found->m_link.m_prev = list;
            list->m_next->m_prev = &found->m_link;
            list->m_next = &found->m_link;
        }
    }
    if (level != m_numLevels) {
        level++;
        list = &found->m_children;
        parent = found;
        goto again;
    }
    found->m_numChildren++;
    leaf->m_parent = found;
    leaf->m_link.m_next = found->m_children.m_next;
    leaf->m_link.m_prev = &found->m_children;
    found->m_children.m_next->m_prev = &leaf->m_link;
    found->m_children.m_next = &leaf->m_link;
    float slack = leaf->m_parent->m_sphere.w - leaf->m_sphere.w;
    leaf->m_slackSq = slack * slack;
    if (grown && found->m_numChildren > 1 && found->m_dirtyLink.m_next == NULL) {
        found->m_dirtyLink.m_next = m_dirty.m_next;
        found->m_dirtyLink.m_prev = &m_dirty;
        m_dirty.m_next->m_prev = &found->m_dirtyLink;
        m_dirty.m_next = &found->m_dirtyLink;
    }
}

// NONMATCHING 0x001bf410: frame slots and regalloc differ. The game keeps centre at [esp+0x10] and the scale temp at [esp+0xc] (shared with the Sqrt result); ours uses 0x14/0x20. Tried: scale in block scope (kept), sphere copy removed with centre.w = radius before SphereClassify (129), 1/(float)n inline (130), zero __m128 sum (111). Suspect: scope/packing of centre, sphere and the sqrt temp. The 1.0f literal is read from 0x10002010, not .rdata 0x3B168C. Best score 92.
// FUNCTION: 0x001bf410 ?RefitNode@CSphereTree@@
// (esc262: a CSphereTree member taking the node in EDI with the tree pushed: Update sets up `lea edi` before
// `push tree`, R9's "this last"; was SSphereNode::Recompute(tree).)
void CSphereTree::RefitNode(SSphereNode *node)
{
    CVec4 centre;
    centre.x = 0.0f;
    centre.y = 0.0f;
    centre.z = 0.0f;
    __m128 sum = centre.v;
    SListLink *link;
    for (link = node->m_children.m_next; link != &node->m_children; link = link->m_next)
        sum = _mm_add_ps(sum, NodeOfLink(link)->m_sphere.v);
    float scratch = g_k3B168C[0] / (float)node->m_numChildren;
    sum = _mm_mul_ps(sum, _mm_load1_ps(&scratch));
    centre.v = sum;
    float radius = 0.0f;
    for (link = node->m_children.m_next; link != &node->m_children; link = link->m_next) {
        SSphereNode *child = NodeOfLink(link);
        __m128 delta = _mm_sub_ps(sum, child->m_sphere.v);
        __m128 sq = _mm_mul_ps(delta, delta);
        __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
        __m128 len = _mm_add_ss(sq, yzwx);
        __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
        len = _mm_add_ss(len, zwxy);
        len = _mm_sqrt_ss(len);
        _mm_store_ss(&scratch, len);
        float reach = child->m_sphere.w + m_levelRadius[0] + scratch;
        if (reach > radius) {
            radius = reach;
            if (reach > node->m_sphere.w)
                return;
        }
    }
    SSphereNode *parent = node->m_parent;
    if (parent) {
        CVec4 newSphere;
        newSphere.x = centre.x;
        newSphere.y = centre.y;
        newSphere.z = centre.z;
        newSphere.w = radius;
        if (SphereClassify(newSphere, parent->m_sphere) != 2)
            return;
        if (parent->m_dirtyLink.m_next == NULL) {
            SListLink *dirtyHead = &m_dirty;
            parent->m_dirtyLink.m_next = dirtyHead->m_next;
            parent->m_dirtyLink.m_prev = dirtyHead;
            dirtyHead->m_next->m_prev = &parent->m_dirtyLink;
            dirtyHead->m_next = &parent->m_dirtyLink;
        }
    }
    node->m_sphere.x = centre.x;
    node->m_sphere.y = centre.y;
    node->m_sphere.z = centre.z;
    node->m_sphere.w = radius;
    for (link = node->m_children.m_next; link != &node->m_children; link = link->m_next) {
        SSphereNode *child = NodeOfLink(link);
        float slack = child->m_parent->m_sphere.w - child->m_sphere.w;
        child->m_slackSq = slack * slack;
    }
}

// ---- from render2d_001.cpp (tools/filemerge.py --move) ----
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
