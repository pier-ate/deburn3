// Math library 2 (SSE geometry), config/tu_split.csv tu 521 (0x1AF980-0x1B2B90). Only the small
// functions are decompiled so far.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/oldnames.h"
#include "cg1/math_001.h"
#include "core/rdataconst.h"          // g_k3A2808
#include "cg1/spheretree.h"
#include "vehicle/collisionhull.h"
#include "core/conv.h"
#include <string.h>
#include "core/maths.h"
#include "score/scoregate.h"          // CMoveSegment, SegmentHitsSphere
#include "world/trafficaxle.h"        // IntersectSegmentTriangle
#include "camera/cameratuning.h"      // RecipExtent

// A kd-tree of triangle meshes (the world's collision geometry; p292_cg1, placeholder names). A child is
// either an inner node (kind 0xFF; index = the 16-byte node holding its two children) or a leaf (index = the
// mesh in m_leaves). A node's axis is stored in its first child.
struct SKdChild
{
    float          split;               // +0x00
    unsigned short index;               // +0x04
    unsigned char  axis;                // +0x06 (of the node, in its first child)
    unsigned char  kind;                // +0x07
};
struct SKdNode
{
    SKdChild child[2];
};
struct SKdEntry
{
    const SKdChild *child;
    float           tA;
    float           tB;
};

struct SKdWalkEntry
{
    const SKdChild *child;
    unsigned int    mask;
};

struct CCollMesh
{
    CAabb                m_box;         // +0x00 upper corner, +0x10 lower corner
    const unsigned char *m_nodes;       // +0x20
    const unsigned char *m_leaves;      // +0x24 16-byte meshes
    unsigned char        m_rootKind;    // +0x28 the root's kind when it is a leaf
    char                 m_pad29;
    unsigned short       m_rootInner;   // +0x2A non-zero when the root is an inner node
    int                  m_quant;       // +0x2C leaves are quantised (SQuantMesh), else SFloatMesh
    int Query(const void *a, void *b);  // 0x001AF980 (this=EDI, ret 8)
};
typedef char CheckSize_CCollMesh[sizeof(CCollMesh) == 0x30 ? 1 : -1];

// One coordinate passed by value: the game copies `to` through a stack slot in front of each SlabClip call.
struct SAxisValue { float f; };
static __forceinline const SAxisValue &AxisValue(const float &v)
{
    return *(const SAxisValue *)&v;
}
static __forceinline bool ClipAxis(float *tMin, float *tMax, SAxisValue to, float from, float hi, float lo)
{
    float end = to.f;
    return SlabClip(tMin, tMax, end, from, hi, lo);
}

// The component of `v` at byte offset `offset` (axis * 4).
static __forceinline float AxisAt(const CVec4 &v, int offset)
{
    return *(const float *)((const char *)&v + offset);
}

// FUNCTION: 0x001af980 ?Query@CCollMesh@@QAEHPBXPAX@Z (t3x 15 -> 0: SlabClip a plain function, RecipExtent 0x162350 the inline copy; history: m9v unchanged, 14 forms: volatile dead copies per axis in ClipAxis 74-126. m5v unchanged, 14 forms: volatile reads of single
// ClipAxis operands and box references 15, the box values in locals 63-71, tMax before tMin 43. h15a 50 -> 15: `result |= call` in each arm instead of
// one `int r` (the slots of result / tMin / from / dir are then the game's), the early exits leave a `do { } while (0)` by `break` (the
// game's `mov eax,esi`; `return result` 23, goto 44), the leaf casts take (seg, mesh, out), as CastSegmentMesh 0x1B26F0 does (the game
// adds up the mesh address before it pushes seg), `to` read into a local in ClipAxis. Left: the order of the three copies in the first
// two ClipAxis blocks (~500 climbed forms of the helper). h9a 90 -> 50: the axis is read as `nodes[n].child[0].axis` from an
// int index BEFORE the node pointer is taken, which gives the nodes their EBX home and lets `start` = from[ax] be a named float
// (XMM3); the stack's first entry is filled through `e`, then `e++`. Left: the slots of the clip copies and of from / dir
// (~430 climbed forms of the front, 100 parameter orders of ClipAxis: 49 at best). h8a 261 -> 90, frame 0x358 = the game's: `to` by value
// as a one-float struct and from / hi / lo as float params of an inlined ClipAxis (the game's three int copies per axis);
// one condition with one `return result` for the three axes; the axis scaled once to a byte offset (`shl ecx,2`); `from` copied before
// the subtraction; the pushed entry's times assigned memory to memory (`e->tA = e[-1].tA`) after its child. Left: the order
// of the three copies and the stack slots of the front locals (they follow the reference counts), from[ax] kept in XMM3
// (a named float loses the EBX home of the nodes: 146). Older: w51i 302 -> 261: the leaf index is read ONCE into an `unsigned short leaf` before the m_quant branch (the game: `mov ax, word [eax+4]` before the `je`, `movzx eax, ax` in each arm); with it the by-value ClipAxisX wrapper reaches the game's frame 0x358 and the back half's slots (+0xd9..) but scores 282 (`to` still straight from seg), so the direct SlabClip calls stay; `float f = from[ax]` 265 (the game's `shl ecx,2` pre-shifted index for dir/from/invDir is still missing: `unsigned ax` the same); older notes: the kd walk (pop, node descent, split push, leaf dispatch, result |=) is in the game's shape, but (before esc134 matched SlabClip 0x1B0330: 319 -> 304, re-check) the SlabClip callee had tMax/tMin in EAX/ECX (game ECX/EDX), so the three clip call sites, the frame (0x348 vs 0x358) and every slot differ; the game also keeps `result` in ESI for the early returns and passes lo/hi through int moves; tried: nothing beyond the first build (callee convention blocks it; fix SlabClip first); esc436 (304, SlabClip conv SAME now): the game stores seg->to.c, box.a.c and box.b.c to three stack slots with int moves before each SlabClip call and loads XMM0 (p1) from the copy (from.c straight into XMM3), slots shuffled between axis 1 and axes 2/3; block-scoped float locals to/lo/hi per axis give the game's frame 0x358 but score 310 (lo/hi copied, `to` still loaded straight from seg); an inline ClipAxis(float *, float *, float to, const float &from / float from, float lo, float hi) wrapper 311/313; `float f = from[ax]` in the walk 312 (the game loads from[ax] once into XMM3 and indexes with a pre-shifted `shl ecx,2`); w49k (302, unchanged): a `__forceinline` by-value wrapper `ClipAxisX(tMin, tMax, to, from, lo, hi)` (any parameter order; `const float &` params; a LdF(const float &) float-returning helper on to/lo/hi) reproduces the game's lo/hi copies (`mov [slot],reg` + push from the register), the frame 0x358 and 218 insns (game 222), but `to` still loads straight from seg (`movss xmm0,[ebx+0x10]`): the game loads it as an int, stores it to a slot and reloads XMM0 from the slot like lo/hi, while `from` goes straight to XMM3; the three slots (P+0x10/0x18/0x1c) are shared between the axes; every variant scored 322-324 (worse), reverted; CShotTree::Cast 0x1AFC90 has the same three-call shape))
// Casts the segment against the kd-tree, visiting the cells it crosses in order, and keeps the nearest hit
// in out (out->t starts at 1). Returns whether any leaf mesh was hit.
int CCollMesh::Query(const void *a, void *b)
{
    const CMoveSegment *seg = (const CMoveSegment *)a;
    SMeshHit *out = (SMeshHit *)b;
    out->t = 1.0f;
    float tMin = 0.0f;
    float tMax = 1.0f;
    int result = 0;
    do {    // left by `break`: the game returns the register that holds `result` when an axis misses
    if (!ClipAxis(&tMin, &tMax, AxisValue(seg->to.x), seg->from.x, m_box.b.x, m_box.a.x))
        break;
    if (!ClipAxis(&tMin, &tMax, AxisValue(seg->to.y), seg->from.y, m_box.b.y, m_box.a.y))
        break;
    if (!ClipAxis(&tMin, &tMax, AxisValue(seg->to.z), seg->from.z, m_box.b.z, m_box.a.z))
        break;
    SKdChild root;
    root.index = 0;
    if (m_rootInner == 0)
        root.kind = m_rootKind;
    else
        root.kind = 0xFF;
    CVec4 dir, from, invDir;
    from = seg->from;
    dir = Vec4Sub(seg->to, from);
    invDir = seg->RecipExtent();
    const float eps = 1e-05f;
    SKdEntry stack[64];
    SKdEntry *e = stack;
    e->child = &root;
    e->tA = tMin - eps;
    e->tB = tMax + eps;
    e++;
    do {
        e--;
        if (e->child->kind == 0xFF) {
            const SKdNode *nodes = (const SKdNode *)m_nodes;
            do {
                int n = e->child->index;
                int ax = nodes[n].child[0].axis * 4;    // byte offset into the vectors
                const SKdNode *node = &nodes[n];        // after the axis: the game reads it as [nodes + n*8 + 6]
                float d = AxisAt(dir, ax);
                float tA = e->tA;
                float tB = e->tB;
                float start = AxisAt(from, ax);
                float pB = tB * d + start;
                float pA = tA * d + start;
                if (d > 0.0f) {
                    if (node->child[1].split > pB) {
                        e->child = &node->child[0];
                    } else if (pA > node->child[0].split) {
                        e->child = &node->child[1];
                    } else {
                        float inv = AxisAt(invDir, ax);
                        e++;
                        e->child = &node->child[0];
                        e->tA = e[-1].tA;
                        e->tB = e[-1].tB;
                        if (pB > node->child[0].split)
                            e->tB = (node->child[0].split - pB) * inv + e->tB + eps;
                        e[-1].child = &node->child[1];
                        if (node->child[1].split > pA)
                            e[-1].tA = (node->child[1].split - pA) * inv - eps + e[-1].tA;
                    }
                } else {
                    if (pB > node->child[0].split) {
                        e->child = &node->child[1];
                    } else if (node->child[1].split > pA) {
                        e->child = &node->child[0];
                    } else {
                        float inv = AxisAt(invDir, ax);
                        e++;
                        e->child = &node->child[1];
                        e->tA = e[-1].tA;
                        e->tB = e[-1].tB;
                        if (node->child[1].split > pB)
                            e->tB = (node->child[1].split - pB) * inv + e->tB + eps;
                        e[-1].child = &node->child[0];
                        if (pA > node->child[0].split)
                            e[-1].tA = (node->child[0].split - pA) * inv - eps + e[-1].tA;
                    }
                }
            } while (e->child->kind == 0xFF);
        }
        unsigned short leaf = e->child->index;
        if (m_quant)
            result |= CastSegmentMeshNearest(seg, (const SQuantMesh *)(m_leaves + (leaf << 4)), out);
        else
            result |= CastSegmentFloatMeshNearest(seg, (const SFloatMesh *)(m_leaves + (leaf << 4)), out);
    } while (e > stack);
    } while (0);
    return result;
}

// FUNCTION: 0x001afc90 ?Cast@CShotTree@@QAEXPBUCVec4@@P6A_NPAUCShotPick@@PAM@Z2@Z (t3x 10 -> 0, as 0x1AF980; history: m16v: 10 parameter orders of SlabClip change nothing here or in 0x1AF980; m9v unchanged, 22 forms: blocks, declarations, equal arms and a box reference 10, `end` as a reference 12, `to` in equal arms 40-102. m6v unchanged, 24 forms: own locals, by-value structs, references and equal arms for one box value of the
// first or third ClipAxis 10-148. h15a 30 -> 10: CastSegmentFloatMesh takes (seg, mesh, cb, user) like
// CastSegmentMesh (30 -> 12), `to` read into a local in ClipAxis (12 -> 10). h9a 68 -> 30: the changes of Query
// 0x1AF980 above; left: the copy order of the first and third ClipAxis. h8a 220 -> 68: the changes of Query 0x1AF980
// above, frame 0x358. Left: `from` and `dir` in each other's slot and from[ax] kept in XMM3: a named float for it gives both
// but then the nodes lose EBX (72-101 over ~1000 generated forms). Older: w51i 274 -> 220: `unsigned short leaf = e->child->index` read once before the m_quant branch, as in Query)
// Walk logic copied from CCollMesh::Query (same kd-tree shape). First build only: frame 0x348 vs 0x358, the
// three SlabClip calls pass their args differently (game: stack copies + SlabClip's EAX/ECX/EDX convention,
// which the NONMATCHING SlabClip 0x1B0330 callee blocks), XMM constants hoisted differently (game xmm4 = eps
// loaded after RecipExtent, ours xmm5/xmm6). tried: nothing beyond the first build (callee blocks it).
// esc429 (284): SlabClip's convention is SAME now (esc134), so the callee no longer blocks; the game copies
// seg->to and the two box values of each axis into four stack floats with int moves (frame 0x10 bigger) and
// loads XMM0 from the copy, seg->from straight into XMM3; float locals sTo/sFrom/hi/lo reassigned per axis
// scored 289 (reverted).
// The callback twin of CCollMesh::Query: walks the kd-tree along the segment (clipped to the tree's box first)
// and hands every leaf mesh the segment crosses to CastSegmentMesh / CastSegmentFloatMesh with cb and the
// caller's `range` as the user pointer (this=EDI, seg/cb/range on the stack, ret 0xC).
void CShotTree::Cast(const CVec4 *segArg, bool (*cbArg)(CShotPick *, float *), float *range)
{
    const CCollMesh *tree = (const CCollMesh *)this;
    const CMoveSegment *seg = (const CMoveSegment *)segArg;
    PFN_MeshHit cb = (PFN_MeshHit)cbArg;
    float tMin = 0.0f;
    float tMax = 1.0f;
    if (!ClipAxis(&tMin, &tMax, AxisValue(seg->to.x), seg->from.x, tree->m_box.b.x, tree->m_box.a.x)
        || !ClipAxis(&tMin, &tMax, AxisValue(seg->to.y), seg->from.y, tree->m_box.b.y, tree->m_box.a.y)
        || !ClipAxis(&tMin, &tMax, AxisValue(seg->to.z), seg->from.z, tree->m_box.b.z, tree->m_box.a.z))
        return;
    SKdChild root;
    root.index = 0;
    if (tree->m_rootInner == 0)
        root.kind = tree->m_rootKind;
    else
        root.kind = 0xFF;
    CVec4 dir, from, invDir;
    from = seg->from;
    dir = Vec4Sub(seg->to, from);
    invDir = seg->RecipExtent();
    const float eps = 1e-05f;
    SKdEntry stack[64];
    SKdEntry *e = stack;
    e->child = &root;
    e->tA = tMin - eps;
    e->tB = tMax + eps;
    e++;
    do {
        e--;
        if (e->child->kind == 0xFF) {
            const SKdNode *nodes = (const SKdNode *)tree->m_nodes;
            do {
                int n = e->child->index;
                int ax = nodes[n].child[0].axis * 4;    // byte offset into the vectors
                const SKdNode *node = &nodes[n];        // after the axis: the game reads it as [nodes + n*8 + 6]
                float d = AxisAt(dir, ax);
                float tA = e->tA;
                float tB = e->tB;
                float start = AxisAt(from, ax);
                float pB = tB * d + start;
                float pA = tA * d + start;
                if (d > 0.0f) {
                    if (node->child[1].split > pB) {
                        e->child = &node->child[0];
                    } else if (pA > node->child[0].split) {
                        e->child = &node->child[1];
                    } else {
                        float inv = AxisAt(invDir, ax);
                        e++;
                        e->child = &node->child[0];
                        e->tA = e[-1].tA;
                        e->tB = e[-1].tB;
                        if (pB > node->child[0].split)
                            e->tB = (node->child[0].split - pB) * inv + e->tB + eps;
                        e[-1].child = &node->child[1];
                        if (node->child[1].split > pA)
                            e[-1].tA = (node->child[1].split - pA) * inv - eps + e[-1].tA;
                    }
                } else {
                    if (pB > node->child[0].split) {
                        e->child = &node->child[1];
                    } else if (node->child[1].split > pA) {
                        e->child = &node->child[0];
                    } else {
                        float inv = AxisAt(invDir, ax);
                        e++;
                        e->child = &node->child[1];
                        e->tA = e[-1].tA;
                        e->tB = e[-1].tB;
                        if (node->child[1].split > pB)
                            e->tB = (node->child[1].split - pB) * inv + e->tB + eps;
                        e[-1].child = &node->child[0];
                        if (pA > node->child[0].split)
                            e[-1].tA = (node->child[0].split - pA) * inv - eps + e[-1].tA;
                    }
                }
            } while (e->child->kind == 0xFF);
        }
        unsigned short leaf = e->child->index;
        if (tree->m_quant)
            CastSegmentMesh(seg, (const SQuantMesh *)(tree->m_leaves + (leaf << 4)), cb, range);
        else
            CastSegmentFloatMesh(seg, (const SFloatMesh *)(tree->m_leaves + (leaf << 4)), cb, range);
    } while (e > stack);
}

// FUNCTION: 0x001aff70 (MATCH w26d 328 -> 0: no goto: `for (;;)` with the leaf (`first = child->index; n = 1`) and walk-all (`n = right->index - first + 1`) arms each `break`ing to ONE walk loop; first/n are `unsigned short` (the game keeps them in ax/cx), the loop copies them (`unsigned short leafNo = first; int count = n`: `mov edi,eax`, count spilled) and calls with the leaf address written in each arm; the guard is `if (n <= 0) continue` (jbe; `== 0` gives je); `unsigned char ax` (byte load, movzx at use); `a >= b` for the split tests (comiss a,b / jb); `e = stack + 1` after `stack[0].mask` (frees ESI for a flag))
// Calls cb for every triangle of every leaf mesh of the kd-tree that the sphere (xyz centre, w radius)
// can touch. The flags word of a stack entry tells which sides of the sphere's box are still undecided;
// with none left, the whole leaf range below an inner node is walked without testing the splits.
void __stdcall WalkMesh(int meshArg, void *posArg, void *fnArg, void *ctxArg)
{
    const CCollMesh *mesh = (const CCollMesh *)meshArg;
    const CVec4 *sphere = (const CVec4 *)posArg;
    PFN_MeshHit cb = (PFN_MeshHit)fnArg;
    if (!SphereTouchesBox(&mesh->m_box, sphere))
        return;
    CVec4 q[4];                         // the sphere's box: upper, lower, then the two 0.577-radius corners
    CVec4 &hi = q[0], &lo = q[1], &inner = q[2], &outer = q[3];
    CVec4 c;
    c = *sphere;
    float t = sphere->w;
    lo.v = _mm_sub_ps(c.v, _mm_load1_ps(&t));
    hi = c + sphere->w;
    float s = (1.0f / sphere->w) * 0.577f;
    float u = s;
    outer.v = _mm_sub_ps(c.v, _mm_load1_ps(&u));
    inner = c + s;
    if (!(hi.x >= mesh->m_box.b.x) || !(hi.y >= mesh->m_box.b.y) || !(hi.z >= mesh->m_box.b.z))
        return;
    if (!(mesh->m_box.a.x >= lo.x) || !(mesh->m_box.a.y >= lo.y) || !(mesh->m_box.a.z >= lo.z))
        return;
    SKdChild root;
    root.index = 0;
    if (mesh->m_rootInner == 0)
        root.kind = mesh->m_rootKind;
    else
        root.kind = 0xFF;
    SKdWalkEntry stack[64];
    stack[0].child = &root;
    unsigned int flags = (outer.x > mesh->m_box.b.x ? 1 : 0) | (outer.y > mesh->m_box.b.y ? 4 : 0) |
                         (outer.z > mesh->m_box.b.z ? 0x10 : 0) | (mesh->m_box.a.x > inner.x ? 2 : 0) |
                         (mesh->m_box.a.y > inner.y ? 8 : 0) | (mesh->m_box.a.z > inner.z ? 0x20 : 0);
    stack[0].mask = flags;
    SKdWalkEntry *e = stack + 1;
    do {
        e--;
        const SKdChild *child = e->child;
        unsigned int mask = e->mask;
        unsigned short first;
        unsigned short n;
        for (;;) {
            if (child->kind != 0xFF) {
                first = child->index;
                n = 1;
                break;
            }
            if (e->mask != 0) {
                const SKdNode *node = (const SKdNode *)(mesh->m_nodes + (child->index << 4));
                unsigned char ax = node->child[0].axis;
                if (node->child[1].split > (&hi.x)[ax]) {
                    e->child = &node->child[0];
                } else {
                    e->child = &node->child[1];
                    if (node->child[0].split >= (&lo.x)[ax]) {
                        if (node->child[1].split >= (&outer.x)[ax])
                            e->mask = e->mask & ~(1 << ax);
                        e++;
                        e->child = &node->child[0];
                        e->mask = mask;
                        if ((&inner.x)[ax] >= node->child[0].split)
                            e->mask = mask & ~(2 << ax);
                    }
                }
                child = e->child;
                mask = e->mask;
            } else {
                const SKdNode *node = (const SKdNode *)(mesh->m_nodes + (child->index << 4));
                const SKdChild *left = &node->child[0];
                while (left->kind == 0xFF)
                    left = &((const SKdNode *)(mesh->m_nodes + (left->index << 4)))->child[0];
                const SKdChild *right = &node->child[1];
                while (right->kind == 0xFF)
                    right = &((const SKdNode *)(mesh->m_nodes + (right->index << 4)))->child[1];
                first = left->index;
                n = right->index - first + 1;
                break;
            }
        }
        if (n <= 0)
            continue;
        unsigned short leafNo = first;
        int count = n;
        do {
            if (mesh->m_quant)
                WalkQuantMeshSphere(sphere, (const SQuantMesh *)(mesh->m_leaves + ((unsigned short)leafNo << 4)), cb, ctxArg);
            else
                WalkMeshBox((const SFloatMesh *)(mesh->m_leaves + ((unsigned short)leafNo << 4)), (const CAabb *)sphere, cb, ctxArg);
            leafNo++;
            count--;
        } while (count != 0);
    } while (e > stack);
}

// FUNCTION: 0x001b02b0
// Turns the header's stored offsets into pointers.
void CFixupHeader::Fixup()
{
    if (m_20)
        m_20 += (int)this;
    if (m_24)
        m_24 = (CFixupRecord *)((int)m_24 + (int)this);
    unsigned short i = 0;
    if (m_2C != 0) {
        if (i < m_count) {
            do {
                CFixupRecord *r = &m_24[i];
                r->a += (int)r;
                i++;
                r->b += (int)r;
            } while (i < m_count);
        }
        return;
    }
    if (m_count > 0) {
        do {
            CFixupRecord *r = &m_24[i];
            r->a += (int)r;
            i++;
            r->b += (int)r;
        } while (i < m_count);
    }
}

// Componentwise |a| in inline asm (the same helper as AbsVec 0xFF090, expanded here).
// HAND-ASM: the AbsVec helper (net/C_vt_003AC6E8.cpp 0xFF090) expanded; see AbsVec for the evidence.
inline CVec4 AbsVec4(const CVec4 &a)
{
#if defined(_M_IX86)
    int mask = 0x7fffffff;
    CVec4 r;
    __asm {
        mov     esi, a
        movss   xmm0, mask
        shufps  xmm0, xmm0, 0
        andps   xmm0, [esi]
        movaps  r, xmm0
    }
    return r;
#else
    CVec4 r;
    r.v = _mm_andnot_ps(_mm_set1_ps(-0.0f), a.v);
    return r;
#endif
}

// Componentwise max(a, 0) against the zero vector in .data, in inline asm.
// HAND-ASM: `mov edi, offset g_zeroVec4; maxps xmm0,[edi]` (0x1B0420); the compiler would use the
// global as a direct memory operand.
inline CVec4 MaxZeroVec4(const CVec4 &a)
{
#if defined(_M_IX86)
    const CVec4 *pa = &a;
    CVec4 r;
    __asm {
        mov     esi, pa
        mov     edi, offset g_zeroVec4
        movaps  xmm0, [esi]
        maxps   xmm0, [edi]
        movaps  r, xmm0
    }
    return r;
#else
    CVec4 r;
    r.v = _mm_max_ps(a.v, g_zeroVec4.v);
    return r;
#endif
}

// FUNCTION: 0x001b0330 ?SlabClip@@YG_NPAM0MMMM@Z
// esc134: declared (tMin, tMax) and the result held in `bool hit = <test>; if (hit) {...} return hit;`: the
// live result keeps EAX out of the parameter set (tMax=ECX, tMin=EDX as in the game) and sets AL before the stores.
// t3x: not `inline`: its callers know that it keeps EDX (the place of the box copies in 0x1AF980 / 0x1AFC90).
__declspec(noinline) bool __stdcall SlabClip(float *tMin, float *tMax, float p1, float p0, float lo, float hi)
{
    float d = p1 - p0;
    if (IsNearZero(d)) {
        // parallel to the slab: inside or out for the whole segment
        if (p0 >= lo && hi >= p0)
            return true;
    } else {
        float inv = 1.0f / d;
        float a, b;
        if (inv > 0.0f) {
            a = lo;
            b = hi;
        } else {
            a = hi;
            b = lo;
        }
        float t1 = (b - p0) * inv;
        float t0 = (a - p0) * inv;
        bool hit = t1 >= *tMin && *tMax >= t0;
        if (hit) {
            *tMin = MaxF(*tMin, t0);
            *tMax = MinF(*tMax, t1);
        }
        return hit;
    }
    return false;
}

// FUNCTION: 0x001b0420
bool SphereTouchesBox(const CAabb *box, const CVec4 *sphere)
{
    CVec4 half = Vec4Sub(box->a, box->b) * 0.5f;
    CVec4 centre = Vec4Add(box->b, half);
    CVec4 d = Vec4Sub(*sphere, centre);
    d = AbsVec4(d);
    d = Vec4Sub(d, half);
    d = MaxZeroVec4(d);
    float distSq = LengthSq(d);
    if (sphere->w * sphere->w > distSq)
        return true;
    return false;
}

// FUNCTION: 0x001b0500
// p is built with open-coded intrinsics (from + dir * splat t, then - c); the Vec4Add/Vec4Sub/operator* temporaries
// swapped the to/from XMM registers.
// Segment against sphere (xyz = centre, w = radius): 0 = misses, 1 = crosses, 2 = both ends inside.
// sphere=EAX, segment=ECX (declared segment first).
int SegmentHitsSphere(const CMoveSegment *seg, const CVec4 *sphere)
{
    CVec4 c, from, to;
    c.v = sphere->v;
    float r2 = sphere->w;
    to.v = seg->to.v;
    from.v = seg->from.v;
    float dTo = LengthSq(Vec4Sub(c, to));
    CVec4 cf = Vec4Sub(c, from);
    r2 *= r2;
    float dFrom = LengthSq(cf);
    if (dTo <= r2) {
        if (dFrom <= r2)
            return 2;
        return 1;
    }
    if (dFrom <= r2)
        return 1;
    CVec4 dir = Vec4Sub(to, from);
    float t = cf.Dot(dir) / LengthSq(dir);
    if (!(t >= 0.0f) || !(t <= 1.0f))
        return 0;
    CVec4 p;
    float s = t;
    p.v = _mm_add_ps(from.v, _mm_mul_ps(dir.v, _mm_load1_ps(&s)));
    p.v = _mm_sub_ps(p.v, c.v);
    const CVec4 &q = p;                 // one address for both Dot operands (mov ecx,eax)
    if (q.Dot(q) <= r2)
        return 1;
    return 0;
}

// FUNCTION: 0x001b0650
// Declared (inner, outer) (the game has outer=EAX, inner=ECX); outer.w read through a copy pointer so the sum loads inner.w first (m_match35).
int SphereClassify(const CVec4 &inner, const CVec4 &outer)
{
    CVec4 d = Vec4Sub(inner, outer);
    float distSq = LengthSq(d);
    const CVec4 *op = &outer;
    float sum = inner.w + op->w;
    if (distSq > sum * sum)
        return 0;
    float diff = outer.w - inner.w;
    if (diff < 0.0f || !(diff * diff > distSq))
        return 1;
    return 2;
}

// FUNCTION: 0x001b06e0
int SphereInFrustum(const CVec4 *sphere, const CFrustumPlanes *frustum)
{
    CVec4 c;
    c = *sphere;
    float r = sphere->w;
    float negR = 0.0f - r;
    int result = 2;
    int i = 0;
    const SPlane *plane = &frustum->m_far;
    for (; i < 2; i++, plane++) {
        float dist = c.Dot(*(const CVec4 *)plane) - plane->d;
        if (dist > r)
            return 0;
        if (dist > negR)
            result = 1;
    }
    CVec4 d = Vec4Sub(Vec4Add(Vec4Add(*(const CVec4 *)frustum->m_nx * c.x, *(const CVec4 *)frustum->m_ny * c.y),
                              *(const CVec4 *)frustum->m_nz * c.z),
                      *(const CVec4 *)frustum->m_d);
    if (d.x > r || d.y > r || d.z > r || d.w > r)
        return 0;
    if (d.x > negR || d.y > negR || d.z > negR || d.w > negR)
        return 1;
    return result;
}

// HAND-ASM: the three-operand sibling of core/maths.h's MaxF (one asm block, `maxss` twice), as the
// original's SphereTest expands it.
static __forceinline float MaxF3(float a, float b, float c)
{
#if defined(_M_IX86)
    float r;
    __asm movss xmm0, a
    __asm maxss xmm0, b
    __asm maxss xmm0, c
    __asm movss r, xmm0
    return r;
#else
    float m = a > b ? a : b;
    return m > c ? m : c;
#endif
}

// FUNCTION: 0x001b0820
// esc48_constsched: the crossing block is an `if` that sets result = 1 and falls into the one shared
// `return result;` (result is then a merged value, so `mov eax,1` stays at the head of the block, before the
// asm max); an early `return result` for the inside case let the 1 propagate to the return and sink.
// Classifies a node's bounding sphere against six frustum planes (query[0..1] as xyz.w planes, then
// the other four as the transposed rows nx, ny, nz, d): 0 = outside, 1 = crossing, 2 = inside.
// For a crossing sphere out->c.x receives the penetration (radius - the largest signed distance).
// node=EAX, query=ESI, out on the stack.
int SphereTest(SSphereNode *node, const CVec4 *query, SSphereHit *out)
{
    CVec4 c;
    c.v = node->m_sphere.v;
    float r = node->m_sphere.w;
    float nr = 0.0f - r;
    int result = 2;
    for (int i = 0; i < 2; i++) {
        float d = c.Dot(query[i]) - query[i].w;
        if (d > r)
            return 0;
        if (d > nr)
            result = 1;
    }
    c = Vec4Sub(Vec4Add(Vec4Add(query[2] * c.x, query[3] * c.y), query[4] * c.z), query[5]);
    if (c.x > r || c.y > r || c.z > r || c.w > r)
        return 0;
    if (c.x > nr || c.y > nr || c.z > nr || c.w > nr) {
        result = 1;
        float zw = MaxF(c.z, c.w);
        float m = MaxF3(c.x, c.y, zw);
        out->c.x = r - m;
    }
    return result;
}

// Sutherland-Hodgman step: clips the polygon src (n corners) against the slab lo <= p[axis] <= hi.
// Side 0 = inside, 1 = below lo, 2 = above hi.
static __forceinline int SlabSide(float v, float lo, float hi)
{
    if (lo > v)
        return 1;
    if (v > hi)
        return 2;
    return 0;
}

static __forceinline CVec4 SlabCross(const CVec4 &prev, const CVec4 &cur, float bound, float prevVal, float inv)
{
    float u = (bound - prevVal) * inv;
    float a = 1.0f - u;
    float b = u;
    CVec4 pa = prev * a;
    CVec4 cb = cur * b;
    CVec4 r;
    r.v = _mm_add_ps(cb.v, pa.v);
    return r;
}

// FUNCTION: 0x001b09c0
// Clips a polygon against the slab lo..hi on one axis (Sutherland-Hodgman); returns the output vertex count.
// (esc245, ddc's form: dst indexed by the count instead of walked, the count declared before lastCoord.)
int ClipPolyAxis(CVec4 *dst, const CVec4 *src, int vertexCount, int axis, float lo, float hi)
{
    CONV_STACK(dst);
    CONV_STACK(src);
    CONV_STACK(axis);
    const float *coords = (const float *)src;
    register int outCount = 0;
    const float *lastCoord = &((const float *)&src[vertexCount - 1])[axis];
    long prevSide;
    if (lo > *lastCoord)
        prevSide = 1;
    else if (*lastCoord > hi)
        prevSide = 2;
    else
        prevSide = 0;
    for (int i = 0; i < vertexCount; i++) {
        const CVec4 *cur = &src[i];
        float val = coords[i * 4 + axis];
        int side = SlabSide(val, lo, hi);
        if (prevSide != side) {
            unsigned long prevIdx;
            if (i != 0)
                prevIdx = i - 1;
            else
                prevIdx = vertexCount - 1;
            const CVec4 *prevVert = &src[prevIdx];
            register float prevVal = coords[prevIdx * 4 + axis];
            float inv = 1.0f / (val - prevVal);
            if (prevSide == 1) {
                dst[outCount++] = SlabCross(*prevVert, *cur, lo, prevVal, inv);
            } else if (prevSide == 2) {
                dst[outCount++] = SlabCross(*prevVert, *cur, hi, prevVal, inv);
            }
            if (side == 1) {
                dst[outCount++] = SlabCross(*prevVert, *cur, lo, prevVal, inv);
            } else if (side == 2) {
                dst[outCount++] = SlabCross(*prevVert, *cur, hi, prevVal, inv);
            }
        }
        if (side == 0) {
            dst[outCount++] = *cur;
        }
        prevSide = side;
    }
    return outCount;
}

// FUNCTION: 0x001b0c00
int ClipTriangleAabb(CVec4 *out, const CVec4 *tri, const CAabb *box)
{
    CVec4 tmp[15];
    int n = ClipPolyAxis(out, tri, 3, 0, box->b.x, box->a.x);
    if (n < 3)
        return 0;
    n = ClipPolyAxis(tmp, out, n, 2, box->b.z, box->a.z);
    if (n < 3)
        return 0;
    n = ClipPolyAxis(out, tmp, n, 1, box->b.y, box->a.y);
    if (n < 3)
        return 0;
    return n;
}

// Clips the polygon src (n corners) against the plane (xyz normal, w offset); keeps dot(p) <= w.
// One polygon edge prev -> cur: the crossing point (if the edge crosses the plane), then cur if it is inside.
static __forceinline void ClipEdge(CVec4 *dst, int &count, const CVec4 &prev, const CVec4 &cur, float dPrev, float dCur,
                                   float w, int inPrev, int inCur)
{
    if (inPrev != inCur) {
        float t = (w - dPrev) / (dCur - dPrev);
        dst[count++] = Lerp(prev, cur, t);
    }
    if (inCur == 1) {
        dst[count++] = cur;
    }
}

// FUNCTION: 0x001b0c80
// (f42b 51 -> MATCH: the loop is indexed, `cur = src[i]` and `dst[count++] = ..`, not walked by explicit pointers:
// the game's walk registers are the compiler's own strength-reduced induction variables, set up in the loop
// preheader AFTER the `n - 1 > 0` guard (`mov edx,[ebp+0xc]` behind the jle), which an explicit `out = dst` /
// `s = src` before the loop can never give (51 -> 6); then the carry statements in the game's order inPrev, dPrev,
// prev (6 -> 0). History: esc394 123 -> 51: the tail reads src[i] with the loop's own i (the game falls into it with i = 0 from `xor edx,edx` when n <= 1 and reloads n-1 from [esp+0x2c] otherwise), written out with dst[count++] instead of a second ClipEdge; inside/outside as `(d > w) ? 0 : 1` (the game's fallthrough is the 0 arm); src walked by an explicit `s++` pointer (76 -> 51); left: the walk pointer and inLast swap slots ([esp+0x10]/[esp+0x14]), ours spills the walk pointer before the jle and reloads it at the loop top (the game keeps EDI in the loop and spills at the bottom), i-exit EDI vs the game's EDX; tried esc394: inLast declared before dLast (76), s declared before out (81); earlier: plain loop with dst[count++], ClipEdge returning count, pl copy of plane, cur declared outside the loop, pointer walking loop, tail with dst[count++])
int ClipPolyPlane(const CVec4 *plane, int n, const CVec4 *src, CVec4 *dst)
{
    float w = plane->w;
    CVec4 pl;
    pl = *plane;
    CVec4 prev;
    prev = src[n - 1];
    float dLast = pl.Dot(prev);
    int inLast = (dLast > w) ? 0 : 1;
    float dPrev = dLast;
    int inPrev = inLast;
    int count = 0;
    CVec4 cur;
    int i;
    for (i = 0; i < n - 1; i++) {
        cur = src[i];
        float dCur = pl.Dot(cur);
        int inCur = (dCur > w) ? 0 : 1;
        ClipEdge(dst, count, prev, cur, dPrev, dCur, w, inPrev, inCur);
        inPrev = inCur;
        dPrev = dCur;
        prev = cur;
    }
    cur = src[i];
    if (inPrev != inLast) {
        float t = (w - dPrev) / (dLast - dPrev);
        dst[count++] = Lerp(prev, cur, t);
    }
    if (inLast == 1)
        dst[count++] = cur;
    return count;
}

// FUNCTION: 0x001b0ea0
void CBoxCorners::Build(const CBoxBasis *box)
{
#if defined(_M_IX86)
    // HAND-ASM: the original is Criterion's inline asm (this spilled to a slot and read back
    // into EDI, box in ESI, hand-scheduled SSE; EAX/EDX unused).
    __asm
    {
        mov     esi, box
        mov     edi, this
        movaps  xmm0, [esi+0x30]
        movaps  xmm1, [esi+0x20]
        addps   xmm1, xmm0
        movaps  xmm2, [esi]
        movaps  xmm3, xmm2
        addps   xmm2, xmm1
        addps   xmm3, xmm0
        movaps  [edi], xmm0
        movaps  [edi+0x10], xmm1
        movaps  [edi+0x20], xmm2
        movaps  [edi+0x30], xmm3
        movaps  xmm4, [esi+0x10]
        addps   xmm0, xmm4
        movaps  [edi+0x40], xmm0
        addps   xmm1, xmm4
        movaps  [edi+0x50], xmm1
        addps   xmm2, xmm4
        movaps  [edi+0x60], xmm2
        addps   xmm3, xmm4
        movaps  [edi+0x70], xmm3
    }
#else
    __m128 c0 = box->origin.v;
    __m128 c1 = _mm_add_ps(box->edge[2].v, c0);
    __m128 c2 = _mm_add_ps(box->edge[0].v, c1);
    __m128 c3 = _mm_add_ps(box->edge[0].v, c0);
    corner[0].v = c0;
    corner[1].v = c1;
    corner[2].v = c2;
    corner[3].v = c3;
    __m128 e1 = box->edge[1].v;
    corner[4].v = _mm_add_ps(c0, e1);
    corner[5].v = _mm_add_ps(c1, e1);
    corner[6].v = _mm_add_ps(c2, e1);
    corner[7].v = _mm_add_ps(c3, e1);
#endif
}

// FUNCTION: 0x001b0f00
CVec4 __stdcall DequantVertex(int index, const SQuantMesh *mesh)
{
    CONV_STACK(mesh);
    CVec4 origin;
    origin.x = (float)mesh->m_origin[0];
    origin.y = (float)mesh->m_origin[1];
    origin.z = (float)mesh->m_origin[2];
    CVec4 shift = origin * g_k3A2808;
    const unsigned short *p = mesh->m_verts + index * 3;
    CVec4 v;
    v.x = (float)p[0];
    v.y = (float)p[1];
    v.z = (float)p[2];
    float range = 65536.0f;
    v.v = _mm_div_ps(v.v, _mm_load1_ps(&range));
    v = v * 1000.0f;
    CVec4 r;
    r.v = _mm_add_ps(v.v, shift.v);
    return r;
}

// The game calls the out-of-line Normalise (0x11640).
#pragma inline_depth(0)
// FUNCTION: 0x001b0fe0
// esc516: `extern inline` (COMDAT): callers spill across it (2 of 3 sites); neutral in the harness.
extern inline __declspec(noinline) CVec4 TriangleNormal(const CVec4 *a, const CVec4 *b, const CVec4 *c)
{
    // inline_depth(0) also stops the header's Vec4Sub/Vec4Cross inlining: written out here
    __m128 u = _mm_sub_ps(b->v, a->v);
    __m128 w = _mm_sub_ps(c->v, a->v);
    __m128 u1 = _mm_shuffle_ps(u, u, 0xC9);
    __m128 w1 = _mm_shuffle_ps(w, w, 0xD2);
    __m128 u2 = _mm_shuffle_ps(u1, u1, 0xC9);
    __m128 w2 = _mm_shuffle_ps(w1, w1, 0xD2);
    CVec4 n;
    n.v = _mm_sub_ps(_mm_mul_ps(u1, w1), _mm_mul_ps(u2, w2));
    n.Normalise();
    return n;
}
#pragma inline_depth()

// esc678: vec4.h's LengthSq as a TU-local __forceinline copy. The game expands all three uses in
// TriangleBoxTest; with the header `inline` the whole-program link called the out-of-line copy 0x38BC0 for one
// of them (the harness expanded all three).
static __forceinline float LengthSqInl(const CVec4 &v)
{
    __m128 sq = _mm_mul_ps(v.v, v.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    float lenSq;
    _mm_store_ss(&lenSq, len);
    return lenSq;
}

// FUNCTION: 0x001b1050
// Sphere (xyz centre, w radius = box->a) against the triangle (a, b, c): writes the triangle's normal to
// out and returns whether the sphere touches it. (Ericson's TestSphereTriangle, with the nearest vertex
// picked by comparing the squared distances and the three edge tests done on lane vectors.)
bool TriangleBoxTest(const CAabb *box, const CVec4 *c, const CVec4 *b, const CVec4 *a, CVec4 *out)
{
    CONV_STACK(c);          // no pin on out: it made the callers' normal escape (h4e: 0x1073E0)
    CVec4 p, q, r;
    p.v = _mm_sub_ps(c->v, box->a.v);
    q.v = _mm_sub_ps(b->v, box->a.v);
    r.v = _mm_sub_ps(a->v, box->a.v);
    CVec4 n;
    n = TriangleNormal(c, b, a);
    float rr = box->a.w * box->a.w;
    out->v = n.v;
    float d = p.Dot(n);
    if (d * d > rr)
        return false;
    float aa = LengthSqInl(p);
    if (aa <= rr)
        return true;
    float bb = LengthSqInl(q);
    if (bb <= rr)
        return true;
    float cc = LengthSqInl(r);
    if (cc <= rr)
        return true;
    float ab = p.Dot(q);
    float bc = q.Dot(r);
    float ac = r.Dot(p);
    if (aa <= bb) {
        if (cc <= aa) {
            if (ac > cc && bc > cc)
                return false;
        } else {
            if (ab > aa && ac > aa)
                return false;
        }
    } else {
        if (bb <= cc) {
            if (ab > bb && bc > bb)
                return false;
        } else {
            if (ac > cc && bc > cc)
                return false;
        }
    }
    CVec4 x, y, z, z2, z3;
    x.x = aa; x.y = bb; x.z = cc;
    y.x = bb; y.y = cc; y.z = aa;
    z.x = ab; z.y = bc; z.z = ac;
    z2.x = bc; z2.y = ac; z2.z = ab;
    z3.x = ac; z3.y = ab; z3.z = bc;
    CVec4 dd = Vec4Sub(x, z);
    CVec4 ee = Vec4Sub(y, z);
    CVec4 qq = Vec4Sub(x * y, z * z);
    CVec4 tt = Vec4Add(z3 * ee, z2 * dd);
    CVec4 lim = Vec4Add(dd * rr, ee * rr);
    if (qq.x > lim.x && tt.x >= qq.x)
        return false;
    if (qq.y > lim.y && tt.y >= qq.y)
        return false;
    if (qq.z > lim.z && tt.z >= qq.z)
        return false;
    return true;
}

// Copies the xyz of a float vertex (w stays unset, as in the original's stack triangles).
static __forceinline void SetVec3(CVec4 *d, const float *v)
{
    d->x = v[0];
    d->y = v[1];
    d->z = v[2];
}

// HAND-ASM: the same a + (b - a) * t as core/vec4.h's Lerp, with the reference parameters named directly in
// the asm (as game/game_010.cpp's LerpDirect). esc379: CastSegmentMesh reads `a` (seg->from, offset 0) from
// seg's own parameter slot ([ebp+8]) and spills only b's address; vec4.h's pointer-local Lerp spills both,
// one more dword slot that pushed the aligned frame from 0xe4 to 0xf4.
static __forceinline CVec4 LerpDirect(const CVec4 &a, const CVec4 &b, float t)
{
#if defined(_M_IX86)
    CVec4 r;
    __asm
    {
        mov     esi, a
        mov     edi, b
        movaps  xmm0, [edi]
        subps   xmm0, [esi]
        movss   xmm1, t
        shufps  xmm1, xmm1, 0
        mulps   xmm0, xmm1
        addps   xmm0, [esi]
        movaps  r, xmm0
    }
    return r;
#else
    return Lerp(a, b, t);
#endif
}

// FUNCTION: 0x001b1370
// f13c MATCH (190 -> 0, harness). The "slot layout" was block scope: the triangle vectors are declared where
// they are used (tri0-2 in the loop body, q0-2 in the quad `if`, na/nb/nc in EACH normal arm), so VC packs the
// three sets on the same slots and every scalar sits below the vectors (190 -> 163 with the normal arms written
// out, each with its own TriangleNormal call, as the game's `lea; push` of &nc inside each arm shows; -> 38
// with the block scopes). Then statement order: bestT / bestIndices initialised before the mesh reads,
// `bestV = v` last in both hit blocks, the out stores as indices, verts, triIndex, v (0x1B24A0's order).
// History (esc379, esc424): LerpDirect, declaration orders at function scope, memcpy for out->point.
// Casts the segment against every triangle of a float-vertex mesh (a quad's second triangle is p2 p1 p3) and
// keeps the nearest hit closer than the best so far: out receives the point, the normal, t/u/v, the index
// record, whether it is the second triangle and the vertex array. mesh=ECX, seg and out on the stack.
int CastSegmentFloatMeshNearest(const CMoveSegment *seg, const SFloatMesh *mesh, SMeshHit *out)
{
    float bestT = 3.402823466e+38f;
    const unsigned char *bestIndices = 0;
    const unsigned char *p = mesh->m_indices;
    int stride = mesh->m_stride;
    const float *verts = mesh->m_verts;
    const unsigned char *end = p + mesh->m_count * stride;
    int bestSecond;
    float bestU;
    float bestV;
    float t;
    float u;
    float v;
    while (p < end) {
        CVec4 tri2, tri0, tri1;
        const float *v2 = verts + p[2] * 3;
        SetVec3(&tri2, v2);
        const float *v1 = verts + p[1] * 3;
        SetVec3(&tri1, v1);
        SetVec3(&tri0, verts + p[0] * 3);
        if (IntersectSegmentTriangle(&seg->from, &tri0, &tri1, &tri2, &t, &u, &v) && t < bestT) {
            bestT = t;
            bestU = u;
            bestIndices = p;
            bestSecond = 0;
            bestV = v;
        }
        if (p[3] < 0xFF) {
            CVec4 q0, q1, q2;
            SetVec3(&q0, verts + p[3] * 3);
            SetVec3(&q1, v1);
            SetVec3(&q2, v2);
            if (IntersectSegmentTriangle(&seg->from, &q2, &q1, &q0, &t, &u, &v) && t < bestT) {
                bestT = t;
                bestU = u;
                bestIndices = p;
                bestSecond = 1;
                bestV = v;
            }
        }
        p += stride;
    }
    if (!bestIndices)
        return 0;
    float lerpT = bestT;
    CVec4 point = LerpDirect(seg->from, seg->to, lerpT);
    out->point = point;
    if (!bestSecond) {
        CVec4 na, nb, nc;
        SetVec3(&nc, verts + bestIndices[2] * 3);
        SetVec3(&nb, verts + bestIndices[1] * 3);
        SetVec3(&na, verts + bestIndices[0] * 3);
        out->normal = TriangleNormal(&na, &nb, &nc);
    } else {
        CVec4 na, nb, nc;
        SetVec3(&nc, verts + bestIndices[3] * 3);
        SetVec3(&nb, verts + bestIndices[1] * 3);
        SetVec3(&na, verts + bestIndices[2] * 3);
        out->normal = TriangleNormal(&na, &nb, &nc);
    }
    out->t = bestT;
    out->u = bestU;
    out->indices = bestIndices;
    out->verts = verts;
    out->triIndex = bestSecond;
    out->v = bestV;
    return 1;
}

// esc484: CastSegmentFloatMesh expands TriangleNormal (and its Normalise) in both arms (0x1B19B2, 0x1B1C6A: no
// call to 0x1B0FE0 or 0x11640), while the out-of-line copy calls Normalise: a local forceinline copy.
static __forceinline CVec4 TriangleNormalInline(const CVec4 *a, const CVec4 *b, const CVec4 *c)
{
    __m128 u = _mm_sub_ps(b->v, a->v);
    __m128 w = _mm_sub_ps(c->v, a->v);
    __m128 u1 = _mm_shuffle_ps(u, u, 0xC9);
    __m128 w1 = _mm_shuffle_ps(w, w, 0xD2);
    __m128 u2 = _mm_shuffle_ps(u1, u1, 0xC9);
    __m128 w2 = _mm_shuffle_ps(w1, w1, 0xD2);
    CVec4 n;
    n.v = _mm_sub_ps(_mm_mul_ps(u1, w1), _mm_mul_ps(u2, w2));
    {
        // CVec4::Normalise 0x11640 written out (esc678: as `n.Normalise()` the whole-program link called the
        // out-of-line copy here; the harness expanded it).
        __m128 sq = _mm_mul_ps(n.v, n.v);
        __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
        __m128 len = _mm_add_ss(sq, yzwx);
        __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
        len = _mm_add_ss(len, zwxy);
        len = _mm_sqrt_ss(len);
        __m128 inv = _mm_div_ss(_mm_load1_ps(&kVec4One), len);
        n.v = _mm_mul_ps(n.v, _mm_shuffle_ps(inv, inv, 0));
    }
    return n;
}

// FUNCTION: 0x001b1780
// esc484 459 -> MATCH: TriangleNormal expanded through TriangleNormalInline (the frame/slot "layout problem" of
// esc379 was the missing inline code), then stride declared after verts (slots [esp+0x1c]/[esp+0x20]).
// Casts the segment against a float-vertex mesh, calling cb for every triangle hit (CShotTree_Cast's leaf walk).
int CastSegmentFloatMesh(const CMoveSegment *seg, const SFloatMesh *mesh, PFN_MeshHit cb, void *user)
{
    int hit = 0;
    const unsigned char *p = mesh->m_indices;
    const float *verts = mesh->m_verts;
    int stride = mesh->m_stride;
    const unsigned char *end = p + mesh->m_count * stride;
    SMeshHit h;
    CVec4 tri0, q1, q2, na, na2, nc, nb2, tri2, nc2, q0, tri1, nb;
    for (; p < end; p += stride) {
        SetVec3(&tri2, verts + p[2] * 3);
        SetVec3(&tri1, verts + p[1] * 3);
        SetVec3(&tri0, verts + p[0] * 3);
        if (IntersectSegmentTriangle(&seg->from, &tri0, &tri1, &tri2, &h.t, &h.u, &h.v)) {
            float lerpT = h.t;
            h.point = LerpDirect(seg->from, seg->to, lerpT);
            SetVec3(&nc, verts + p[2] * 3);
            SetVec3(&nb, verts + p[1] * 3);
            SetVec3(&na, verts + p[0] * 3);
            h.normal = TriangleNormalInline(&na, &nb, &nc);
            h.indices = p;
            h.triIndex = 0;
            if (!cb(&h, user))
                return 0;
            hit = 1;
        }
        if (p[3] < 0xFF) {
            SetVec3(&q0, verts + p[3] * 3);
            SetVec3(&q1, verts + p[1] * 3);
            SetVec3(&q2, verts + p[2] * 3);
            if (IntersectSegmentTriangle(&seg->from, &q2, &q1, &q0, &h.t, &h.u, &h.v)) {
                float lerpT = h.t;
                h.point = LerpDirect(seg->from, seg->to, lerpT);
                SetVec3(&nc2, verts + p[3] * 3);
                SetVec3(&nb2, verts + p[1] * 3);
                SetVec3(&na2, verts + p[2] * 3);
                h.normal = TriangleNormalInline(&na2, &nb2, &nc2);
                h.indices = p;
                h.triIndex = 1;
                if (!cb(&h, user))
                    return 0;
                hit = 1;
            }
        }
    }
    return hit;
}

// FUNCTION: 0x001b1d40
// Walks the index records of a float-vertex mesh; a record of three indices is one triangle, a fourth
// index below 0xFF makes it a quad (second triangle p1 p2 p3). Calls cb for every triangle that touches the box.
int WalkMeshBox(const SFloatMesh *mesh, const CAabb *box, PFN_MeshHit cb, void *user)
{
    int hit = 0;
    const CAabb *bx = box;
    const unsigned char *p = mesh->m_indices;
    const float *verts = mesh->m_verts;
    unsigned int stride = mesh->m_stride;
    const unsigned char *end = p + mesh->m_count * stride;
    for (; p < end; p += stride) {
        SMeshHit h;
        CVec4 a, b, c;
        a.x = verts[p[2] * 3];
        a.y = verts[p[2] * 3 + 1];
        a.z = verts[p[2] * 3 + 2];
        b.x = verts[p[1] * 3];
        b.y = verts[p[1] * 3 + 1];
        b.z = verts[p[1] * 3 + 2];
        c.x = verts[p[0] * 3];
        c.y = verts[p[0] * 3 + 1];
        c.z = verts[p[0] * 3 + 2];
        CVec4 normal;
        if (TriangleBoxTest(bx, &c, &b, &a, &normal)) {
            h.indices = p;
            h.verts = verts;
            h.triIndex = 0;
            h.normal = normal;
            if (!cb(&h, user))
                return 0;
            hit = 1;
        }
        if (p[3] < 0xFF) {
            CVec4 d;
            d.x = verts[p[3] * 3];
            d.y = verts[p[3] * 3 + 1];
            d.z = verts[p[3] * 3 + 2];
            CVec4 b2, c2;
            b2.x = verts[p[1] * 3];
            b2.y = verts[p[1] * 3 + 1];
            b2.z = verts[p[1] * 3 + 2];
            c2.x = verts[p[2] * 3];
            c2.y = verts[p[2] * 3 + 1];
            c2.z = verts[p[2] * 3 + 2];
            if (TriangleBoxTest(bx, &c2, &b2, &d, &normal)) {
                h.indices = p;
                h.verts = verts;
                h.triIndex = 1;
                h.normal = normal;
                if (!cb(&h, user))
                    return 0;
                hit = 1;
            }
        }
    }
    return hit;
}

// FUNCTION: 0x001b1f90
// h1g MATCH (108 -> 0): the two factors of each square are read into small CVec4 arrays before the asm helpers.
// VC does not copy-propagate through array elements, so the game's four register copies (XMM2-5) stay; named copies
// are propagated away (108) and squares of the locals reload them from the stack (139-163). Then `sum += q1 * q0 *
// step` (second element first: 15 -> 6) and the last test as `distSq < w * w` instead of `r * r > distSq` with a
// named r (6 -> 0).
// Sphere (xyz centre, w radius) against a box: 0 when they don't touch, 2 when the sphere lies fully inside,
// 1 otherwise. (sphere=EAX, box=ECX; the only caller is CEnvSlot::Update 0x17C170.) The box distance is
// the squared per-axis overshoot, built with the 0/1 step trick (|x| * FLT_MAX clamped to 1) of the inline asm helpers.
int SphereBoxClass(const CVec4 *sphere, const CAabb *box)
{
    CVec4 one;
    one.x = 1.0f;
    one.y = 1.0f;
    one.z = 1.0f;
    CVec4 zero;
    zero.v = _mm_setzero_ps();
    CVec4 fromMin = Vec4Sub(*sphere, box->a);
    CVec4 fromMax = Vec4Sub(*sphere, box->b);
    CVec4 lo[2], hi[2];
    lo[0].v = fromMin.v;
    lo[1].v = fromMin.v;
    hi[0].v = fromMax.v;
    hi[1].v = fromMax.v;
    const float big = 3.4028235e38f;
    CVec4 hiStep = AbsVec4(Vec4Min(fromMax, zero));     // 1 on the axes where the centre is below box->b
    CVec4 above = Vec4Max(fromMin, zero);
    hiStep = hiStep * big;
    CVec4 aboveBig = above * big;
    hiStep = Vec4Min(hiStep, one);
    CVec4 loStep = Vec4Min(aboveBig, one);              // 1 on the axes where it is above box->a
    CVec4 sum;
    sum.v = _mm_setzero_ps();
    sum += hi[1] * hi[0] * hiStep;
    sum += lo[1] * lo[0] * loStep;
    float distSq = sum.x + sum.y + sum.z;
    if (distSq < sphere->w * sphere->w) {
        CVec4 e = fromMin + sphere->w;
        CVec4 f;
        float r = sphere->w;
        f.v = _mm_sub_ps(fromMax.v, _mm_load1_ps(&r));
        if (e.x < 0.0f && e.y < 0.0f && e.z < 0.0f && f.x > 0.0f && f.y > 0.0f && f.z > 0.0f)
            return 2;
        return 1;
    }
    return 0;
}

// The game calls the out-of-line CVec4::Dot (0x13C60) for the last product only; the other three
// dot products are expanded inline. esc548: only the forwarding wrapper of the last product sits under
// inline_depth(0); the function uses CVec4::Dot and Vec4Cross (core/vec4.h) normally.
#pragma inline_depth(0)
static __forceinline float SegDotOutOfLine(const CVec4 &a, const CVec4 &b) { return a.Dot(b); }
#pragma inline_depth()

// FUNCTION: 0x001b2230
// esc548 34 -> MATCH: the function-wide inline_depth(0) (with SEG_DOT/SEG_CROSS macros written out by hand) is
// replaced by a forwarding wrapper of the last, out-of-line Dot; CVec4::Dot / Vec4Cross / Vec4Sub are used normally
// (34 -> 9), and e1 is computed before e2 (9 -> 0). Earlier tries under depth 0 (best 34): e1 before the d/cross,
// v1/a2 load order, inline v1->v/v2->v operands, lo/hi order, eps local, split compares.
// Moller-Trumbore: the segment seg[0]..seg[1] against the triangle v0 v1 v2; *t, *u, *v are the
// fractions along the segment and the barycentric coordinates. seg=EAX, v0=ECX, the rest on the stack.
bool IntersectSegmentTriangle(const CVec4 *seg, const CVec4 *v0, const CVec4 *v1, const CVec4 *v2,
                              float *t, float *u, float *v)
{
    CVec4 e1 = Vec4Sub(*v1, *v0);
    CVec4 e2 = Vec4Sub(*v2, *v0);
    CVec4 d = Vec4Sub(seg[1], seg[0]);
    CVec4 p = Vec4Cross(d, e2);
    float det = e1.Dot(p);
    if (1e-8f >= det)
        return false;
    float lo = det * -1e-5f;
    float hi = det * 1.00001f;
    CVec4 s = Vec4Sub(seg[0], *v0);
    float su = s.Dot(p);
    if (lo >= su || su > hi)
        return false;
    CVec4 q = Vec4Cross(s, e1);
    float sv = d.Dot(q);
    if (lo >= sv || sv + su > hi)
        return false;
    float st = SegDotOutOfLine(e2, q);
    if (lo >= st || st > hi)
        return false;
    float inv = 1.0f / det;
    *t = inv * st;
    *u = inv * su;
    *v = inv * sv;
    return true;
}

#if defined(_M_IX86)
// FUNCTION: 0x001b23f0
// Frustum (four plane rows at +0x20..+0x50, and a 4x4 at +0x00 used to re-derive the planes for a
// second pass) against eight corners. Hand-written SSE assembly in the original (not LTCG).
// Returns 0 when fully outside, 1 when partly inside, 2 when fully inside.
// HAND-ASM: `mov ebx,0` / `mov edx,0` / `mov eax,0` (the compiler emits xor), an EBP frame with no
// locals, CH/CL byte loop counters, `cmp eax,0xf; cmovne ebx,ecx` (VC 7.1 never emits cmov) and
// `cmp bl,0; cmovne` at 0x1B23F0. Kept as naked asm on x86.
__declspec(naked) int FrustumTest(void *frustum, const void *corners)
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push esi
        push edi
        mov ebx, 0
        mov ch, 2
        mov esi, [ebp+8]
        movaps xmm4, [esi+0x20]
        movaps xmm5, [esi+0x30]
        movaps xmm6, [esi+0x40]
        movaps xmm7, [esi+0x50]
    pass:
        mov edx, 0
        mov edi, [ebp+0xc]
        mov cl, 8
    corner:
        movaps xmm0, [edi]
        movaps xmm1, xmm0
        shufps xmm1, xmm1, 0
        mulps xmm1, xmm4
        movaps xmm2, xmm0
        shufps xmm2, xmm2, 0x55
        mulps xmm2, xmm5
        movaps xmm3, xmm0
        shufps xmm3, xmm3, 0xaa
        mulps xmm3, xmm6
        addps xmm1, xmm2
        addps xmm1, xmm3
        subps xmm1, xmm7
        movmskps eax, xmm1
        cmp eax, 0xf
        cmovne ebx, ecx
        or edx, eax
        add edi, 0x10
        dec cl
        jne corner
        mov eax, 0
        cmp edx, 0xf
        jne done
        dec ch
        je inside
        movaps xmm0, [esi]
        movaps xmm1, [esi+0x10]
        movaps xmm4, xmm0
        shufps xmm4, xmm1, 0
        movaps xmm5, xmm0
        shufps xmm5, xmm1, 0x55
        movaps xmm6, xmm0
        shufps xmm6, xmm1, 0xaa
        movaps xmm7, xmm0
        shufps xmm7, xmm1, 0xff
        jmp pass
    inside:
        mov eax, 2
        mov ecx, 1
        cmp bl, 0
        cmovne eax, ecx
    done:
        pop edi
        pop esi
        pop ebx
        pop ebp
        ret
    }
}
#else
// Portable version for non-x86 builds (not matched): same tests in scalar C. A movmskps sign bit
// is taken as `< 0.0f` (the asm also counts -0.0 and negative NaNs).
int FrustumTest(void *frustum, const void *corners)
{
    const float *f = (const float *)frustum;
    const float (*c)[4] = (const float (*)[4])corners;
    float px[4], py[4], pz[4], pw[4];
    for (int k = 0; k < 4; k++) {
        px[k] = f[8 + k];
        py[k] = f[12 + k];
        pz[k] = f[16 + k];
        pw[k] = f[20 + k];
    }
    int partial = 0;
    for (int pass = 0; pass < 2; pass++) {
        int any = 0;
        for (int i = 0; i < 8; i++) {
            int mask = 0;
            for (int k = 0; k < 4; k++)
                if (c[i][0] * px[k] + c[i][1] * py[k] + c[i][2] * pz[k] - pw[k] < 0.0f)
                    mask |= 1 << k;
            if (mask != 0xF)
                partial = 1;
            any |= mask;
        }
        if (any != 0xF)
            return 0;
        // second pass: lanes 0-1 from row 0 of the 4x4, lanes 2-3 from row 1 (shufps xmm0,xmm1,..)
        for (int k = 0; k < 4; k++) {
            const float *r = f + (k < 2 ? 0 : 4);
            px[k] = r[0];
            py[k] = r[1];
            pz[k] = r[2];
            pw[k] = r[3];
        }
    }
    return partial ? 1 : 2;
}
#endif

// FUNCTION: 0x001b24a0 (MATCH m6v 46 -> 0: verts, then the stride in a local, both in front of everything else (46 -> 20: loads, stores and
// slots right), and the step to the next quad through a local used as `n ? n : n`, which takes that load out of the EAX/ECX/EDX rotation.
// Older notes: h15a: parameters (seg, mesh, out), same code; 1080 more climbed declaration orders 46; h7a 82 -> 46: end / t / u / v / second / bestT declared after the vectors, tail stores t, indices, verts, triIndex, u, v; left: the game loads m_verts first and stores it at once (verts declared first 84) and the EAX/ECX/EDX rotation behind it, 2158 climbed forms; h1g (82 unchanged, about 155 forms): verts / count / end order, 0x1B1370's order, vectors declared first, a for loop, block-scoped tri[], CONV_EXPOSE on second / bestIndices / bestSecond / verts / bestT / bestU / bestV and pairs (82-98), AssignRef on every subset of up to 3 initial stores, extra reads of verts; left: verts in slot 0x34 (game 0x30), m_verts loaded first and out->t after the zero stores, and the EAX/ECX/EDX rotation behind it; f11c 94 -> 82: the game stores bestV last in the update block (after bestIndices / bestSecond) and out->verts before out->triIndex with out->v last in the tail; written in that order the bestV slot is the game's 0x3c and both store runs agree. Left: verts' slot (game 0x30 below bestU 0x34, ours 0x34 above bestU 0x30: by w6a the game's verts has one more reference or an earlier last use), the prologue (the game loads m_verts first and out->t after the zero stores; verts / end / count+stride declaration orders: 84) and the EAX/ECX/EDX rotation of the IntersectSegmentTriangle pushes that follows from it; `out->verts = mesh->m_verts` up front: 144; verts first in the tail: 83-87. esc537: `end` declared after bestT (the game computes end after the zero stores and the out->t load) builds the same (94); esc386: ours loads out->t (seg+0x50 slot) above the pushes, the game after the zero stores; tried (esc386): verts declared first / after bestV (96), t/u/v declared before bestU/bestV (94), bestT initialised just before the loop (94), verts first + bestT late (96). esc379 105 -> 94 with LerpDirect; memcpy for out->point no change. Older note: instruction stream and vertex slots match; only the scalar spill-slot layout differs (game: second 0x18, bestT 0x1c, v 0x20, u 0x24, bestIdx 0x28, bestSecond 0x2c, verts 0x30, bestU 0x34, t 0x38, bestV 0x3c) plus resulting store/load order and the prologue schedule; tried: separate a/b/c locals vs arrays, stride local vs mesh->m_dimA re-read, bestT init order)
// Casts the segment against every triangle of a quantised mesh and keeps the nearest hit closer than
// out->t (the caller's initial limit): out receives the point, the normal, t/u/v, the triangle's index
// record, whether it is the quad's second triangle and the vertex array. mesh=EAX, seg and out on the stack.
int CastSegmentMeshNearest(const CMoveSegment *seg, const SQuantMesh *mesh, SMeshHit *out)
{
    const unsigned short *verts = mesh->m_verts;
    int stride = mesh->m_dimA;
    const unsigned char *p = mesh->m_indices;
    const unsigned char *bestIndices = 0;
    int bestSecond = 0;
    float bestU;
    float bestV;
    CVec4 tri[3];
    CVec4 best[3];
    const unsigned char *end = p + mesh->m_dimB * stride;
    float t;
    float u;
    float v;
    int second = 0;
    float bestT = out->t;
    while (p < end) {
        if (!second) {
            tri[0] = DequantVertex(p[0], mesh);
            tri[1] = DequantVertex(p[1], mesh);
            tri[2] = DequantVertex(p[2], mesh);
        } else {
            tri[0] = tri[2];
            tri[2] = DequantVertex(p[3], mesh);
        }
        if (IntersectSegmentTriangle(&seg->from, &tri[0], &tri[1], &tri[2], &t, &u, &v) && t < bestT) {
            best[0] = tri[0];
            best[1] = tri[1];
            best[2] = tri[2];
            bestT = t;
            bestU = u;
            bestIndices = p;
            bestSecond = second;
            bestV = v;
        }
        if (p[3] < 0xFF && !second) {
            second = 1;
        } else {
            // matching: the equal arms emit no instruction, but take this load out of the EAX / ECX / EDX rotation
            int next = mesh->m_dimA;
            p += next ? next : next;
            second = 0;
        }
    }
    if (!bestIndices)
        return 0;
    float lerpT = bestT;
    CVec4 point = LerpDirect(seg->from, seg->to, lerpT);
    out->point = point;
    out->normal = TriangleNormal(&best[0], &best[1], &best[2]);
    out->t = bestT;
    out->indices = bestIndices;
    out->verts = verts;
    out->triIndex = bestSecond;
    out->u = bestU;
    out->v = bestV;
    return 1;
}

// FUNCTION: 0x001b26f0
// esc379: Lerp with the operands named in the asm (LerpDirect: frame 0xe4, a read from seg's slot) and the point
// copied into the hit block with memcpy (the game's four dword moves). esc530 55 -> MATCH: the memcpy right after
// the Lerp (before the cross product: the dword loads interleave with it), the two edges as named locals, and
// `hit` declared above p (the game zeroes ECX before the stride/end spills).
// Casts the segment against every triangle of a quantised mesh (a quad's second triangle is p2 p1 p3,
// reusing the vertices of the first); calls cb for every hit with the hit point and the unit normal.
int CastSegmentMesh(const CMoveSegment *seg, const SQuantMesh *mesh, PFN_MeshHit cb, void *user)
{
    int hit = 0;
    const unsigned char *p = mesh->m_indices;
    unsigned int stride = mesh->m_dimA;
    const unsigned char *end = p + mesh->m_dimB * stride;
    int second = 0;
    CVec4 point;
    SMeshHit h;
    while (p < end) {
        if (!second) {
            h.a = DequantVertex(p[0], mesh);
            h.b = DequantVertex(p[1], mesh);
            h.c = DequantVertex(p[2], mesh);
        } else {
            h.a = h.c;
            h.c = DequantVertex(p[3], mesh);
        }
        if (IntersectSegmentTriangle(&seg->from, &h.a, &h.b, &h.c, &h.t, &h.u, &h.v)) {
            point = LerpDirect(seg->from, seg->to, h.t);
            memcpy(&h.point, &point, sizeof(CVec4));
            CVec4 e1 = Vec4Sub(h.b, h.a);
            CVec4 e2 = Vec4Sub(h.c, h.a);
            CVec4 normal = Vec4Cross(e1, e2);
            normal.Normalise();
            h.normal = normal;
            h.indices = p;
            h.triIndex = 0;
            if (!cb(&h, user))
                return 0;
            hit = 1;
        }
        if (p[3] < 0xFF && !second) {
            second = 1;
        } else {
            p += stride;
            second = 0;
        }
    }
    return hit;
}

// FUNCTION: 0x001b2940
// Walks the leaf's index records (m_dimB records of m_dimA bytes): each is a triangle (i0 i1 i2) and, unless i3 is
// 0xFF, a second one (i2' = previous i2 -> i0, i1, i3). Every triangle that touches the sphere is reported to cb
// with its normal and index record.
int WalkQuantMeshSphere(const CVec4 *sphere, const SQuantMesh *mesh, PFN_MeshHit cb, void *user)
{
    int any = 0;
    const unsigned char *rec = mesh->m_indices;
    const unsigned short *verts = mesh->m_verts;
    int stride = mesh->m_dimA;
    const unsigned char *end = rec + mesh->m_dimB * stride;
    int second = 0;
    // The triangle lives in the hit record's a/b/c; the contact callback (AddContactTri 0x10A8E0)
    // copies it from there.
    SMeshHit hit;
    while (rec < end) {
        if (!second) {
            hit.a = DequantVertex(rec[0], mesh);
            hit.b = DequantVertex(rec[1], mesh);
            hit.c = DequantVertex(rec[2], mesh);
        } else {
            hit.a = hit.c;
            hit.c = DequantVertex(rec[3], mesh);
        }
        CVec4 n;
        if (TriangleBoxTest((const CAabb *)sphere, &hit.a, &hit.b, &hit.c, &n)) {
            hit.indices = rec;
            hit.verts = verts;
            hit.triIndex = 0;
            hit.normal = n;
            if (!cb(&hit, user))
                return 0;
            any = 1;
        }
        if (rec[3] < 0xFF && !second) {
            second = 1;
        } else {
            rec += stride;
            second = 0;
        }
    }
    return any;
}

#pragma inline_depth(0)                 // the game calls CVec4::Normalise (0x11640) out of line here
// FUNCTION: 0x001b2a90
int ClipPolyToPlanes(const CVec4 *src, CVec4 *dst, int n, const CPlaneList *list, CVec4 *outSum)
{
    __declspec(align(16)) char localStorage[32 * sizeof(CVec4)];   // no constructors run
    CVec4 *local = (CVec4 *)localStorage;
    CVec4 *buf[2];
    if (list->count & 1) {
        buf[0] = local;
        buf[1] = dst;
    } else {
        buf[0] = dst;
        buf[1] = local;
    }
    int cnt = ClipPolyPlane(list->planes, n, src, buf[1]);
    if (cnt < 3)
        return 0;
    CVec4 acc;
    acc.v = list->planes[0].v;
    int cur = 1;
    for (int i = 1; i < list->count; i++) {
        cnt = ClipPolyPlane(&list->planes[i], cnt, buf[cur], buf[1 - cur]);
        if (cnt < 3)
            return 0;
        acc.v = _mm_add_ps(acc.v, list->planes[i].v);
        cur = 1 - cur;
    }
    if (outSum) {
        acc.Normalise();
        outSum->v = acc.v;
    }
    return cnt;
}
#pragma inline_depth()

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
CVec4 g_zeroVec4;                                        // 0x004A4240
// ==== end of data ====
