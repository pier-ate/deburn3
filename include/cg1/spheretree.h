// Bounding-sphere hierarchy and fixed-size pools, src/cg1/online/online_010.cpp
// (config/tu_split.csv tu 542, 0x1BEEF0-0x1BF590). Despite the file's place among the online
// TUs, nothing here is online code: the pool is used by the 2D and audio libraries (callers
// 0x1C188E, 0x1C66AB, 0x1C9B6A, 0x1CBE32) and the sphere tree by the traffic code (0x163EC5,
// 0x1650B0).
#ifndef CG1_SPHERETREE_H
#define CG1_SPHERETREE_H

#include "core/vec4.h"

// Intrusive circular doubly-linked list link.
struct SListLink
{
    SListLink *m_next;
    SListLink *m_prev;

    void InitHead() { m_next = this; m_prev = this; }
    void Unlink()
    {
        m_prev->m_next = m_next;
        m_next->m_prev = m_prev;
    }
    void InsertAfter(SListLink *head)
    {
        m_next = head->m_next;
        m_prev = head;
        head->m_next->m_prev = this;
        head->m_next = this;
    }
};

// A table stored with offsets instead of pointers (file images): +0x0C entries, +0x08 count.
struct SPackedEntry
{
    int   m_00, m_04;
    char *m_data;                   // +0x08 offset from the table until fixed up
    int   m_0C;
};
struct CPackedTable
{
    int           m_00, m_04;
    int           m_count;          // +0x08
    SPackedEntry *m_entries;        // +0x0C
    void Fixup();                   // 0x1BEEF0 (this=EAX)
};

// Fixed-size pool: elements of `stride` bytes, each preceded by an 8-byte node header.
struct SPoolNode
{
    SPoolNode *m_next;
    SPoolNode *m_prev;              // 1 marks a free node while rebuilding
};
struct CPool
{
    SPoolNode *m_block;             // +0x00 first node
    int        m_stride;            // +0x04
    int        m_count;             // +0x08
    int        m_align;             // +0x0C
    SPoolNode *m_free;              // +0x10

    void Init(int align, int size, int count, const void *init, void *memory);  // 0x1BEF30 (align=EAX, size=EBX, this=ESI; ret 0xc)
    void RebuildFreeList();         // 0x1BEFF0 (this=ESI)
};

// A sphere-tree node (0x40 bytes). Leaves (the objects) use the same layout.
struct __declspec(align(16)) SSphereNode
{
    CVec4        m_sphere;          // +0x00 centre xyz, radius in w
    SSphereNode *m_parent;          // +0x10
    SListLink    m_link;            // +0x14 in the parent's children (or a tree list)
    SListLink    m_dirtyLink;       // +0x1C in the tree's dirty list
    int          m_numChildren;     // +0x24
    SListLink    m_children;        // +0x28
    float        m_slackSq;         // +0x30 (parent radius - radius)^2
    char         m_pad34[0x0C];

    void Recompute(class CSphereTree *tree);    // 0x1BF410 (this=EDI, ret 4): refit around the children
};

class CSphereTree
{
public:
    bool Init();                                        // 0x1BF040 (this=ECX)
    void Update();                                      // 0x1BF0B0 (this=EBX)
    void Insert(SListLink *list, SSphereNode *parent, SSphereNode *leaf, int level);   // 0x1BF130 (this=EDI, list=EAX, parent=ECX; ret 8)

    SListLink    m_roots;           // +0x00
    SListLink    m_pending;         // +0x08 leaves waiting to be inserted
    SListLink    m_dirty;           // +0x10 nodes whose bounds need recomputing
    SListLink    m_free;            // +0x18 free nodes
    float        m_levelRadius[5];  // +0x20 [0] = padding added to every radius
    int          m_numLevels;       // +0x34
    int          m_numNodes;        // +0x38
    int          m_numFree;         // +0x3C
    SSphereNode *m_nodes;           // +0x40
};

// math_001 0x1B0650 (outer=EAX, inner=ECX): 0 apart, 1 overlapping, 2 inner inside outer.
int SphereClassify(const CVec4 &outer, const CVec4 &inner);

#endif
