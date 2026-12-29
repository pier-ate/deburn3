// Bounding-sphere hierarchy (src/cg1/math/spheretree.cpp) and fixed-size pools (src/core/pool.cpp).
// Nothing here is online code: the pool is used by the 2D and audio libraries (callers
// 0x1C188E, 0x1C66AB, 0x1C9B6A, 0x1CBE32). The game's one sphere tree holds the crashed cars for the crash camera
// (CB3CrashAnalyser, include/race/flowrecord.h); race/movetreeleaf.cpp moves the cars in it.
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
    int   m_pad00, m_pad04;
    char *m_data;                   // +0x08 offset from the table until fixed up
    int   m_pad0C;
};
// A file of several blocks as it is loaded, such as the front end's textures: a table of entries that point into it.
struct CPackedTable
{
    int           m_pad00, m_pad04;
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
// The memory belongs to the owner of the pool. An element is taken from the free list and put back there; nothing is ever moved.
struct CPool
{
    SPoolNode *m_block;             // +0x00 first node
    int        m_stride;            // +0x04
    int        m_count;             // +0x08
    int        m_align;             // +0x0C
    SPoolNode *m_free;              // +0x10

    // 0x1BEF30 (align=EAX, size=EBX, this=ESI; ret 0xc). Must keep size before align, for the callers (0x1C9B6A, 0x1CBE32).
    void Init(int size, int align, int count, const void *init, void *memory, int memoryBytes = 0);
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
};

// Finds things near a place: leaves with a position and a radius, grouped under nodes whose sphere holds them all.
class CSphereTree
{
public:
    bool Init();                                        // 0x1BF040 (this=ECX)
    void Update();                                      // 0x1BF0B0 (this=EBX)
    void RefitNode(SSphereNode *node);  // 0x1BF410 (this on the stack, node=EDI, ret 4): refit node around its children
    void Insert(SSphereNode *parent, SListLink *list, SSphereNode *leaf, int level);   // 0x1BF130 (this=EDI, list=EAX, parent=ECX; ret 8); must keep parent as the first parameter
    void RemoveChild(SSphereNode *node);                // 0x1BF590 (this=ECX, ret 4): detaches `node` from its parent; an emptied parent goes to the free list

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

// What the tests of cg1/math/intersection.cpp answer: how a sphere lies to a box, to planes or to another sphere, or a segment to a sphere.
enum ESphereTest
{
    SPHERETEST_OUTSIDE  = 0,
    SPHERETEST_CROSSING = 1,
    SPHERETEST_INSIDE   = 2
};

// math/intersection 0x1B0650 (outer=EAX, inner=ECX): returns SPHERETEST_, how `inner` lies to `outer`.
// Must keep the order (inner, outer).
int SphereClassify(const CVec4 &inner, const CVec4 &outer);

// Query callback (cg1/math/spherequery.cpp, 0x1BF640): called (cdecl) for every leaf whose
// sphere is at least partly between the query's six planes. result is SPHERETEST_CROSSING or SPHERETEST_INSIDE; box
// is what the test wrote.
struct SSphereHit { CVec4 a, b, c; };   // SphereTest scratch output (48 bytes, 16-aligned, on the callers' frames)
typedef void (*SphereQueryFn)(SSphereNode *node, int result, SSphereHit *box, void *ctx);

// 0x001B0820 (node=EAX, query=ESI, out on the stack; caller-pop): classifies a node's sphere
// against the query's six planes (two planes, then four transposed) and fills `out`; returns SPHERETEST_.
int SphereTest(SSphereNode *node, const CVec4 *query, SSphereHit *out);

// The tree as a query uses it: +0x4C.. holds what Query was asked, while it walks the tree.
class CSphereQueryTree : public CSphereTree
{
public:
    // 0x001BF640 (this=EDI, query=EAX, fn=ECX, ctx=EDX): walks the roots, then the pending leaves.
    void Query(const CVec4 *query, SphereQueryFn fn, void *ctx);
    // 0x001BF6E0 (this=ECX, ret 8): parentResult is the parent's SPHERETEST_. With CROSSING the node is tested first, otherwise it is
    // passed down as the result.
    void Visit(SSphereNode *node, int parentResult);

    int             m_pad44, m_pad48;
    const CVec4    *m_query;        // +0x4C
    int             m_pad50;
    SphereQueryFn   m_callback;     // +0x54
    void           *m_ctx;          // +0x58
};

#endif
