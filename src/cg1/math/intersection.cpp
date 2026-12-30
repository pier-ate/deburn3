// Collision geometry with SSE: line segments, spheres and boxes against triangle meshes, the kd-tree that holds the
// world's meshes, polygon clipping and the frustum tests.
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
#include "cg1/intersection.h"
#include "core/rdataconst.h"
#include "cg1/spheretree.h"
#include "vehicle/collisionhull.h"
#include "core/conv.h"
#include <string.h>
#include "core/maths.h"
#include "score/scoregate.h"          // CMoveSegment, SegmentHitsSphere
#include "world/trafficaxle.h"        // IntersectSegmentTriangle
#include "camera/cameratuning.h"      // RecipExtent
#include "core/normaliseone.h"

// A kd-tree of triangle meshes (the world's collision geometry, CCollMesh). A child is
// either an inner node (KDCHILD_NODE; index = the 16-byte node holding its two children) or a leaf (index = the
// mesh in m_leaves). A node's axis is stored in its first child.
enum { KDCHILD_NODE = 0xFF };           // SKdChild::kind
struct SKdChild
{
    float          split;               // +0x00
    unsigned short index;               // +0x04
    unsigned char  axis;                // +0x06 (of the node, in its first child)
    unsigned char  kind;                // +0x07
};
// An inner node cuts its triangles in two along one axis.
struct SKdNode
{
    SKdChild child[2];
};
// A ray's search: a branch still to visit, and the part of the ray that runs through it.
struct SKdEntry
{
    const SKdChild *child;
    float           tA;
    float           tB;
};

// The search with a box or a sphere: a branch still to visit. A bit of the mask is set for each side of the branch that sticks out
// of the shape; with none left everything in the branch is close enough, and the splits need no more tests.
struct SKdWalkEntry
{
    const SKdChild *child;
    unsigned int    mask;
};

// One coordinate passed by value: the game copies `to` through a stack slot in front of each SlabClip call.
struct SAxisValue { float f; };
static __forceinline const SAxisValue &AxisValue(const float &v)
{
    return *(const SAxisValue *)&v;
}
static __forceinline bool ClipAxis(float *tMin, float *tMax, SAxisValue to, float from, float lo, float hi)
{
    float end = to.f;
    return SlabClip(tMin, tMax, end, from, lo, hi);
}

// The component of `v` at byte offset `offset` (axis * 4).
static __forceinline float AxisAt(const CVec4 &v, int offset)
{
    return *(const float *)((const char *)&v + offset);
}

// FUNCTION: 0x001af980 ?Query@CCollMesh@@QAEHPBXPAX@Z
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
    if (!ClipAxis(&tMin, &tMax, AxisValue(seg->to.x), seg->from.x, m_box.lower.x, m_box.upper.x))
        break;
    if (!ClipAxis(&tMin, &tMax, AxisValue(seg->to.y), seg->from.y, m_box.lower.y, m_box.upper.y))
        break;
    if (!ClipAxis(&tMin, &tMax, AxisValue(seg->to.z), seg->from.z, m_box.lower.z, m_box.upper.z))
        break;
    SKdChild root;
    root.index = 0;
    if (m_numNodes == 0)
        root.kind = (unsigned char)m_numLeaves;
    else
        root.kind = KDCHILD_NODE;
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
        if (e->child->kind == KDCHILD_NODE) {
            const SKdNode *nodes = (const SKdNode *)m_nodes;
            do {
                int n = e->child->index;
                int ax = nodes[n].child[0].axis * 4;    // byte offset into the vectors
                const SKdNode *node = &nodes[n];        // after the axis: the game reads it as [nodes + n*16 + 6]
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
            } while (e->child->kind == KDCHILD_NODE);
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

// FUNCTION: 0x001afc90 ?Cast@CShotTree@@QAEXPBUCVec4@@P6A_NPAUCShotPick@@PAM@Z2@Z
// The callback twin of CCollMesh::Query: walks the kd-tree along the segment (clipped to the tree's box first)
// and hands every leaf mesh the segment crosses to CastSegmentMesh / CastSegmentFloatMesh with cb and the
// caller's `range` as the user pointer.
void CShotTree::Cast(const CVec4 *segArg, bool (*cbArg)(CShotPick *, float *), float *range)
{
    const CCollMesh *tree = (const CCollMesh *)this;
    const CMoveSegment *seg = (const CMoveSegment *)segArg;
    PFN_MeshHit cb = (PFN_MeshHit)cbArg;
    float tMin = 0.0f;
    float tMax = 1.0f;
    if (!ClipAxis(&tMin, &tMax, AxisValue(seg->to.x), seg->from.x, tree->m_box.lower.x, tree->m_box.upper.x)
        || !ClipAxis(&tMin, &tMax, AxisValue(seg->to.y), seg->from.y, tree->m_box.lower.y, tree->m_box.upper.y)
        || !ClipAxis(&tMin, &tMax, AxisValue(seg->to.z), seg->from.z, tree->m_box.lower.z, tree->m_box.upper.z))
        return;
    SKdChild root;
    root.index = 0;
    if (tree->m_numNodes == 0)
        root.kind = (unsigned char)tree->m_numLeaves;
    else
        root.kind = KDCHILD_NODE;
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
        if (e->child->kind == KDCHILD_NODE) {
            const SKdNode *nodes = (const SKdNode *)tree->m_nodes;
            do {
                int n = e->child->index;
                int ax = nodes[n].child[0].axis * 4;    // byte offset into the vectors
                const SKdNode *node = &nodes[n];        // after the axis: the game reads it as [nodes + n*16 + 6]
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
            } while (e->child->kind == KDCHILD_NODE);
        }
        unsigned short leaf = e->child->index;
        if (tree->m_quant)
            CastSegmentMesh(seg, (const SQuantMesh *)(tree->m_leaves + (leaf << 4)), cb, range);
        else
            CastSegmentFloatMesh(seg, (const SFloatMesh *)(tree->m_leaves + (leaf << 4)), cb, range);
    } while (e > stack);
}

// FUNCTION: 0x001aff70
// Calls cb for every triangle of every leaf mesh of the kd-tree that the sphere (xyz centre, w radius)
// can touch. The flags word of a stack entry tells which sides of the branch stick out of a small box round the centre;
// with none left, the whole leaf range below an inner node is walked without testing the splits.
// Two mistakes of the game, probably: that box should be 0.577 * radius large, not 0.577 / radius; and the start sets the bits
// 1 << 2 * axis and 2 << 2 * axis, while the walk clears 1 << axis and 2 << axis. The result is only that more or fewer splits are tested.
void __stdcall WalkMesh(int meshArg, void *posArg, void *fnArg, void *ctxArg)
{
    const CCollMesh *mesh = (const CCollMesh *)meshArg;
    const CVec4 *sphere = (const CVec4 *)posArg;
    PFN_MeshHit cb = (PFN_MeshHit)fnArg;
    if (!SphereTouchesBox(&mesh->m_box, sphere))
        return;
    CVec4 q[4];                         // the sphere's box: upper, lower corner, then those of the box 0.577 / radius round its centre
    CVec4 &hi = q[0], &lo = q[1], &smallHi = q[2], &smallLo = q[3];
    CVec4 centre;
    centre = *sphere;
    float radius = sphere->w;
    lo.v = _mm_sub_ps(centre.v, _mm_load1_ps(&radius));
    hi = centre + sphere->w;
    float smallHalf = (1.0f / sphere->w) * 0.577f;
    float smallHalfCopy = smallHalf;
    smallLo.v = _mm_sub_ps(centre.v, _mm_load1_ps(&smallHalfCopy));
    smallHi = centre + smallHalf;
    if (!(hi.x >= mesh->m_box.lower.x) || !(hi.y >= mesh->m_box.lower.y) || !(hi.z >= mesh->m_box.lower.z))
        return;
    if (!(mesh->m_box.upper.x >= lo.x) || !(mesh->m_box.upper.y >= lo.y) || !(mesh->m_box.upper.z >= lo.z))
        return;
    SKdChild root;
    root.index = 0;
    if (mesh->m_numNodes == 0)
        root.kind = (unsigned char)mesh->m_numLeaves;
    else
        root.kind = KDCHILD_NODE;
    SKdWalkEntry stack[64];
    stack[0].child = &root;
    unsigned int flags = (smallLo.x > mesh->m_box.lower.x ? 1 : 0) | (smallLo.y > mesh->m_box.lower.y ? 4 : 0) |
                         (smallLo.z > mesh->m_box.lower.z ? 0x10 : 0) | (mesh->m_box.upper.x > smallHi.x ? 2 : 0) |
                         (mesh->m_box.upper.y > smallHi.y ? 8 : 0) | (mesh->m_box.upper.z > smallHi.z ? 0x20 : 0);
    stack[0].mask = flags;
    SKdWalkEntry *e = stack + 1;
    do {
        e--;
        const SKdChild *child = e->child;
        unsigned int mask = e->mask;
        unsigned short first;
        unsigned short n;
        for (;;) {
            if (child->kind != KDCHILD_NODE) {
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
                        if (node->child[1].split >= (&smallLo.x)[ax])
                            e->mask = e->mask & ~(1 << ax);
                        e++;
                        e->child = &node->child[0];
                        e->mask = mask;
                        if ((&smallHi.x)[ax] >= node->child[0].split)
                            e->mask = mask & ~(2 << ax);
                    }
                }
                child = e->child;
                mask = e->mask;
            } else {
                const SKdNode *node = (const SKdNode *)(mesh->m_nodes + (child->index << 4));
                const SKdChild *left = &node->child[0];
                while (left->kind == KDCHILD_NODE)
                    left = &((const SKdNode *)(mesh->m_nodes + (left->index << 4)))->child[0];
                const SKdChild *right = &node->child[1];
                while (right->kind == KDCHILD_NODE)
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
                WalkMeshSphere((const SFloatMesh *)(mesh->m_leaves + ((unsigned short)leafNo << 4)), (const CVec4 *)sphere, cb, ctxArg);
            leafNo++;
            count--;
        } while (count != 0);
    } while (e > stack);
}

// FUNCTION: 0x001b02b0
// Turns the stored offsets into pointers: the two of the head, and the two of each mesh.
void CCollMesh::Fixup()
{
    if (m_nodes)
        m_nodes += (int)this;
    if (m_leaves)
        m_leaves += (int)this;
    unsigned short i = 0;
    if (m_quant != 0) {
        if (i < m_numLeaves) {
            do {
                CFixupRecord *r = &((CFixupRecord *)m_leaves)[i];
                r->a += (int)r;
                i++;
                r->b += (int)r;
            } while (i < m_numLeaves);
        }
        return;
    }
    if (m_numLeaves > 0) {
        do {
            CFixupRecord *r = &((CFixupRecord *)m_leaves)[i];
            r->a += (int)r;
            i++;
            r->b += (int)r;
        } while (i < m_numLeaves);
    }
}

// Componentwise |a| in inline asm (the same helper as AbsVec 0xFF090, expanded here).
// HAND-ASM: the AbsVec helper (net/networkplayer.cpp 0xFF090) expanded; see AbsVec for the evidence.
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
// Narrows tMin..tMax to the part of the segment between the two planes of a box on one axis; false when nothing is
// left. The result must go through `hit`, and the function must not be `inline`.
__declspec(noinline) bool __stdcall SlabClip(float *tMin, float *tMax, float p1, float p0, float lo, float hi)
{
    float delta = p1 - p0;
    if (IsNearZero(delta)) {
        // parallel to the slab: inside or out for the whole segment
        if (p0 >= lo && hi >= p0)
            return true;
    } else {
        float inv = 1.0f / delta;
        float nearPlane, farPlane;
        if (inv > 0.0f) {
            nearPlane = lo;
            farPlane = hi;
        } else {
            nearPlane = hi;
            farPlane = lo;
        }
        float t1 = (farPlane - p0) * inv;
        float t0 = (nearPlane - p0) * inv;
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
    CVec4 half = Vec4Sub(box->upper, box->lower) * 0.5f;
    CVec4 centre = Vec4Add(box->lower, half);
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
// Segment against sphere (xyz = centre, w = radius): SPHERETEST_INSIDE with both ends inside.
// `nearest` must be built with the intrinsics themselves, not with the vector helpers.
int SegmentHitsSphere(const CMoveSegment *seg, const CVec4 *sphere)
{
    CVec4 centre, from, to;
    centre.v = sphere->v;
    float radiusSq = sphere->w;
    to.v = seg->to.v;
    from.v = seg->from.v;
    float toDistSq = LengthSq(Vec4Sub(centre, to));
    CVec4 fromToCentre = Vec4Sub(centre, from);
    radiusSq *= radiusSq;
    float fromDistSq = LengthSq(fromToCentre);
    if (toDistSq <= radiusSq) {
        if (fromDistSq <= radiusSq)
            return SPHERETEST_INSIDE;
        return SPHERETEST_CROSSING;
    }
    if (fromDistSq <= radiusSq)
        return SPHERETEST_CROSSING;
    CVec4 dir = Vec4Sub(to, from);
    float t = fromToCentre.Dot(dir) / LengthSq(dir);
    if (!(t >= 0.0f) || !(t <= 1.0f))
        return SPHERETEST_OUTSIDE;
    CVec4 nearest;                      // the segment's nearest point to the centre, then its distance from there
    float tCopy = t;
    nearest.v = _mm_add_ps(from.v, _mm_mul_ps(dir.v, _mm_load1_ps(&tCopy)));
    nearest.v = _mm_sub_ps(nearest.v, centre.v);
    const CVec4 &offset = nearest;      // one address for both Dot operands (mov ecx,eax)
    if (offset.Dot(offset) <= radiusSq)
        return SPHERETEST_CROSSING;
    return SPHERETEST_OUTSIDE;
}

// FUNCTION: 0x001b0650
// outer.w must be read through a copy of the pointer.
int SphereClassify(const CVec4 &inner, const CVec4 &outer)
{
    CVec4 d = Vec4Sub(inner, outer);
    float distSq = LengthSq(d);
    const CVec4 *op = &outer;
    float sum = inner.w + op->w;
    if (distSq > sum * sum)
        return SPHERETEST_OUTSIDE;
    float diff = outer.w - inner.w;
    if (diff < 0.0f || !(diff * diff > distSq))
        return SPHERETEST_CROSSING;
    return SPHERETEST_INSIDE;
}

// FUNCTION: 0x001b06e0
int SphereInFrustum(const CVec4 *sphere, const CFrustumPlanes *frustum)
{
    CVec4 c;
    c = *sphere;
    float r = sphere->w;
    float negR = 0.0f - r;
    int result = SPHERETEST_INSIDE;
    int i = 0;
    const SPlane *plane = &frustum->m_far;
    for (; i < 2; i++, plane++) {
        float dist = c.Dot(*(const CVec4 *)plane) - plane->d;
        if (dist > r)
            return SPHERETEST_OUTSIDE;
        if (dist > negR)
            result = SPHERETEST_CROSSING;
    }
    CVec4 d = Vec4Sub(Vec4Add(Vec4Add(*(const CVec4 *)frustum->m_nx * c.x, *(const CVec4 *)frustum->m_ny * c.y),
                              *(const CVec4 *)frustum->m_nz * c.z),
                      *(const CVec4 *)frustum->m_d);
    if (d.x > r || d.y > r || d.z > r || d.w > r)
        return SPHERETEST_OUTSIDE;
    if (d.x > negR || d.y > negR || d.z > negR || d.w > negR)
        return SPHERETEST_CROSSING;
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
    float larger = a > b ? a : b;
    return larger > c ? larger : c;
#endif
}

// FUNCTION: 0x001b0820
// Classifies a node's bounding sphere against six frustum planes (query[0..1] as xyz.w planes, then
// the other four as the transposed rows nx, ny, nz, d).
// For a sphere that crosses one of the four side planes out->c.x receives the penetration (radius - the largest signed distance
// to them); one that crosses only the first two planes leaves it as it was.
// There must be one shared `return result`.
int SphereTest(SSphereNode *node, const CVec4 *query, SSphereHit *out)
{
    CVec4 c;
    c.v = node->m_sphere.v;
    float r = node->m_sphere.w;
    float negR = 0.0f - r;
    int result = SPHERETEST_INSIDE;
    for (int i = 0; i < 2; i++) {
        float dist = c.Dot(query[i]) - query[i].w;
        if (dist > r)
            return SPHERETEST_OUTSIDE;
        if (dist > negR)
            result = SPHERETEST_CROSSING;
    }
    c = Vec4Sub(Vec4Add(Vec4Add(query[2] * c.x, query[3] * c.y), query[4] * c.z), query[5]);
    if (c.x > r || c.y > r || c.z > r || c.w > r)
        return SPHERETEST_OUTSIDE;
    if (c.x > negR || c.y > negR || c.z > negR || c.w > negR) {
        result = SPHERETEST_CROSSING;
        float zw = MaxF(c.z, c.w);
        float largest = MaxF3(c.x, c.y, zw);
        out->c.x = r - largest;
    }
    return result;
}

// Where a coordinate lies to the slab lo..hi: 0 = inside, 1 = below lo, 2 = above hi.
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
// dst must be indexed by the count, and the count declared before lastCoord.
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
    int n = ClipPolyAxis(out, tri, 3, 0, box->lower.x, box->upper.x);
    if (n < 3)
        return 0;
    n = ClipPolyAxis(tmp, out, n, 2, box->lower.z, box->upper.z);
    if (n < 3)
        return 0;
    n = ClipPolyAxis(out, tmp, n, 1, box->lower.y, box->upper.y);
    if (n < 3)
        return 0;
    return n;
}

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
// Clips the polygon src (n corners) against the plane (xyz normal, w offset); keeps dot(p) <= w. The loop must index src and dst, and the order in
// which inPrev, dPrev and prev are carried over must stay.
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
    __m128 base0 = box->origin.v;
    __m128 base1 = _mm_add_ps(box->edge[2].v, base0);
    __m128 base2 = _mm_add_ps(box->edge[0].v, base1);
    __m128 base3 = _mm_add_ps(box->edge[0].v, base0);
    corner[0].v = base0;
    corner[1].v = base1;
    corner[2].v = base2;
    corner[3].v = base3;
    __m128 edge1 = box->edge[1].v;
    corner[4].v = _mm_add_ps(base0, edge1);
    corner[5].v = _mm_add_ps(base1, edge1);
    corner[6].v = _mm_add_ps(base2, edge1);
    corner[7].v = _mm_add_ps(base3, edge1);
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
    CVec4 shift = origin * 500.0f;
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
// The unit normal of the triangle a b c. Must stay `extern inline`.
extern inline __declspec(noinline) CVec4 TriangleNormal(const CVec4 *a, const CVec4 *b, const CVec4 *c)
{
    // inline_depth(0) also stops the header's Vec4Sub/Vec4Cross inlining: written out here
    __m128 edgeB = _mm_sub_ps(b->v, a->v);
    __m128 edgeC = _mm_sub_ps(c->v, a->v);
    __m128 yzxOfB = _mm_shuffle_ps(edgeB, edgeB, 0xC9);
    __m128 zxyOfC = _mm_shuffle_ps(edgeC, edgeC, 0xD2);
    __m128 zxyOfB = _mm_shuffle_ps(yzxOfB, yzxOfB, 0xC9);
    __m128 yzxOfC = _mm_shuffle_ps(zxyOfC, zxyOfC, 0xD2);
    CVec4 normal;
    normal.v = _mm_sub_ps(_mm_mul_ps(yzxOfB, zxyOfC), _mm_mul_ps(zxyOfB, yzxOfC));
    normal.Normalise();
    return normal;
}
#pragma inline_depth()

// A copy of vec4.h's LengthSq that is always expanded, as TriangleSphereTest needs it.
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
// Sphere (xyz centre, w radius) against the triangle (a, b, c): writes the triangle's normal to
// out and returns whether the sphere touches it. (Ericson's TestSphereTriangle, with the nearest vertex
// picked by comparing the squared distances and the three edge tests done on lane vectors.)
bool TriangleSphereTest(const CVec4 *sphere, const CVec4 *c, const CVec4 *b, const CVec4 *a, CVec4 *out)
{
    CONV_STACK(c);          // none for out: it would change the callers (0x1073E0)
    CVec4 toC, toB, toA;                // from the sphere's centre to the corners
    toC.v = _mm_sub_ps(c->v, sphere->v);
    toB.v = _mm_sub_ps(b->v, sphere->v);
    toA.v = _mm_sub_ps(a->v, sphere->v);
    CVec4 normal;
    normal = TriangleNormal(c, b, a);
    float radiusSq = sphere->w * sphere->w;
    out->v = normal.v;
    float planeDist = toC.Dot(normal);
    if (planeDist * planeDist > radiusSq)
        return false;
    float cc = LengthSqInl(toC);
    if (cc <= radiusSq)
        return true;
    float bb = LengthSqInl(toB);
    if (bb <= radiusSq)
        return true;
    float aa = LengthSqInl(toA);
    if (aa <= radiusSq)
        return true;
    float cb = toC.Dot(toB);
    float ba = toB.Dot(toA);
    float ac = toA.Dot(toC);
    if (cc <= bb) {
        if (aa <= cc) {
            if (ac > aa && ba > aa)
                return false;
        } else {
            if (cb > cc && ac > cc)
                return false;
        }
    } else {
        if (bb <= aa) {
            if (cb > bb && ba > bb)
                return false;
        } else {
            if (ac > aa && ba > aa)
                return false;
        }
    }
    // The three edges in the lanes: c to b, b to a, a to c.
    CVec4 startSq, endSq, startEnd, endThird, startThird;
    startSq.x = cc; startSq.y = bb; startSq.z = aa;
    endSq.x = bb; endSq.y = aa; endSq.z = cc;
    startEnd.x = cb; startEnd.y = ba; startEnd.z = ac;
    endThird.x = ba; endThird.y = ac; endThird.z = cb;
    startThird.x = ac; startThird.y = cb; startThird.z = ba;
    CVec4 startPart = Vec4Sub(startSq, startEnd);
    CVec4 endPart = Vec4Sub(endSq, startEnd);
    CVec4 distSq = Vec4Sub(startSq * endSq, startEnd * startEnd);           // of the edge's line, times the edge's length squared
    CVec4 thirdSide = Vec4Add(startThird * endPart, endThird * startPart);  // is the third corner behind the plane through the nearest point?
    CVec4 limit = Vec4Add(startPart * radiusSq, endPart * radiusSq);        // the radius squared, times the same
    if (distSq.x > limit.x && thirdSide.x >= distSq.x)
        return false;
    if (distSq.y > limit.y && thirdSide.y >= distSq.y)
        return false;
    if (distSq.z > limit.z && thirdSide.z >= distSq.z)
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
// the asm (as hud/stylisedtext2d.cpp's LerpDirect): vec4.h's version takes one more stack slot.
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
// Casts the segment against every triangle of a float-vertex mesh (a quad's second triangle is p2 p1 p3) and
// keeps this mesh's nearest hit (it does not look at the hit that `out` already holds): out receives the point,
// the normal, t/u/v, the index record, whether it is the second triangle and the vertex array.
// The vectors must be declared in the blocks that use them, and the order of the statements must stay.
int CastSegmentFloatMeshNearest(const CMoveSegment *seg, const SFloatMesh *mesh, SMeshHit *out)
{
    float bestT = 3.402823466e+38f;
    const unsigned char *bestIndices = 0;
    const unsigned char *indices = mesh->m_indices;
    int stride = mesh->m_stride;
    const float *verts = mesh->m_verts;
    const unsigned char *end = indices + mesh->m_count * stride;
    int bestSecond;
    float bestU;
    float bestV;
    float t;
    float u;
    float v;
    while (indices < end) {
        CVec4 tri2, tri0, tri1;
        const float *vert2 = verts + indices[2] * 3;
        SetVec3(&tri2, vert2);
        const float *vert1 = verts + indices[1] * 3;
        SetVec3(&tri1, vert1);
        SetVec3(&tri0, verts + indices[0] * 3);
        if (IntersectSegmentTriangle(&seg->from, &tri0, &tri1, &tri2, &t, &u, &v) && t < bestT) {
            bestT = t;
            bestU = u;
            bestIndices = indices;
            bestSecond = 0;
            bestV = v;
        }
        if (indices[3] < 0xFF) {
            CVec4 quad3, quad1, quad2;
            SetVec3(&quad3, verts + indices[3] * 3);
            SetVec3(&quad1, vert1);
            SetVec3(&quad2, vert2);
            if (IntersectSegmentTriangle(&seg->from, &quad2, &quad1, &quad3, &t, &u, &v) && t < bestT) {
                bestT = t;
                bestU = u;
                bestIndices = indices;
                bestSecond = 1;
                bestV = v;
            }
        }
        indices += stride;
    }
    if (!bestIndices)
        return 0;
    float lerpT = bestT;
    CVec4 point = LerpDirect(seg->from, seg->to, lerpT);
    out->point = point;
    if (!bestSecond) {
        CVec4 first, second, third;
        SetVec3(&third, verts + bestIndices[2] * 3);
        SetVec3(&second, verts + bestIndices[1] * 3);
        SetVec3(&first, verts + bestIndices[0] * 3);
        out->normal = TriangleNormal(&first, &second, &third);
    } else {
        CVec4 first, second, third;
        SetVec3(&third, verts + bestIndices[3] * 3);
        SetVec3(&second, verts + bestIndices[1] * 3);
        SetVec3(&first, verts + bestIndices[2] * 3);
        out->normal = TriangleNormal(&first, &second, &third);
    }
    out->t = bestT;
    out->u = bestU;
    out->indices = bestIndices;
    out->verts = verts;
    out->triIndex = bestSecond;
    out->v = bestV;
    return 1;
}

// A copy of TriangleNormal for CastSegmentFloatMesh, which expands it and its Normalise in both arms (0x1B19B2,
// 0x1B1C6A).
static __forceinline CVec4 TriangleNormalInline(const CVec4 *a, const CVec4 *b, const CVec4 *c)
{
    __m128 edgeB = _mm_sub_ps(b->v, a->v);
    __m128 edgeC = _mm_sub_ps(c->v, a->v);
    __m128 yzxOfB = _mm_shuffle_ps(edgeB, edgeB, 0xC9);
    __m128 zxyOfC = _mm_shuffle_ps(edgeC, edgeC, 0xD2);
    __m128 zxyOfB = _mm_shuffle_ps(yzxOfB, yzxOfB, 0xC9);
    __m128 yzxOfC = _mm_shuffle_ps(zxyOfC, zxyOfC, 0xD2);
    CVec4 normal;
    normal.v = _mm_sub_ps(_mm_mul_ps(yzxOfB, zxyOfC), _mm_mul_ps(zxyOfB, yzxOfC));
    {
        // CVec4::Normalise 0x11640 written out: a call would not be expanded here.
        __m128 sq = _mm_mul_ps(normal.v, normal.v);
        __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
        __m128 len = _mm_add_ss(sq, yzwx);
        __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
        len = _mm_add_ss(len, zwxy);
        len = _mm_sqrt_ss(len);
        __m128 inv = _mm_div_ss(NormaliseOne(), len);
        normal.v = _mm_mul_ps(normal.v, _mm_shuffle_ps(inv, inv, 0));
    }
    return normal;
}

// FUNCTION: 0x001b1780
// Casts the segment against a float-vertex mesh, calling cb for every triangle hit (CShotTree_Cast's leaf walk).
int CastSegmentFloatMesh(const CMoveSegment *seg, const SFloatMesh *mesh, PFN_MeshHit cb, void *user)
{
    int hit = 0;
    const unsigned char *p = mesh->m_indices;
    const float *verts = mesh->m_verts;
    int stride = mesh->m_stride;
    const unsigned char *end = p + mesh->m_count * stride;
    SMeshHit found;
    // The corners of the record's two triangles, once for the test (tri, quad) and once more for the normal.
    CVec4 tri0, quad1, quad2, triFirst, quadFirst, triThird, quadSecond, tri2, quadThird, quad3, tri1, triSecond;
    for (; p < end; p += stride) {
        SetVec3(&tri2, verts + p[2] * 3);
        SetVec3(&tri1, verts + p[1] * 3);
        SetVec3(&tri0, verts + p[0] * 3);
        if (IntersectSegmentTriangle(&seg->from, &tri0, &tri1, &tri2, &found.t, &found.u, &found.v)) {
            float lerpT = found.t;
            found.point = LerpDirect(seg->from, seg->to, lerpT);
            SetVec3(&triThird, verts + p[2] * 3);
            SetVec3(&triSecond, verts + p[1] * 3);
            SetVec3(&triFirst, verts + p[0] * 3);
            found.normal = TriangleNormalInline(&triFirst, &triSecond, &triThird);
            found.indices = p;
            found.triIndex = 0;
            if (!cb(&found, user))
                return 0;
            hit = 1;
        }
        if (p[3] < 0xFF) {
            SetVec3(&quad3, verts + p[3] * 3);
            SetVec3(&quad1, verts + p[1] * 3);
            SetVec3(&quad2, verts + p[2] * 3);
            if (IntersectSegmentTriangle(&seg->from, &quad2, &quad1, &quad3, &found.t, &found.u, &found.v)) {
                float lerpT = found.t;
                found.point = LerpDirect(seg->from, seg->to, lerpT);
                SetVec3(&quadThird, verts + p[3] * 3);
                SetVec3(&quadSecond, verts + p[1] * 3);
                SetVec3(&quadFirst, verts + p[2] * 3);
                found.normal = TriangleNormalInline(&quadFirst, &quadSecond, &quadThird);
                found.indices = p;
                found.triIndex = 1;
                if (!cb(&found, user))
                    return 0;
                hit = 1;
            }
        }
    }
    return hit;
}

// FUNCTION: 0x001b1d40
// Walks the index records of a float-vertex mesh; a record of three indices is one triangle, a fourth
// index below 0xFF makes it a quad (second triangle p2 p1 p3). Calls cb for every triangle that touches the sphere
// (xyz centre, w radius).
int WalkMeshSphere(const SFloatMesh *mesh, const CVec4 *sphere, PFN_MeshHit cb, void *user)
{
    int hit = 0;
    const CVec4 *ball = sphere;
    const unsigned char *p = mesh->m_indices;
    const float *verts = mesh->m_verts;
    unsigned int stride = mesh->m_stride;
    const unsigned char *end = p + mesh->m_count * stride;
    for (; p < end; p += stride) {
        SMeshHit found;
        CVec4 tri2, tri1, tri0;
        tri2.x = verts[p[2] * 3];
        tri2.y = verts[p[2] * 3 + 1];
        tri2.z = verts[p[2] * 3 + 2];
        tri1.x = verts[p[1] * 3];
        tri1.y = verts[p[1] * 3 + 1];
        tri1.z = verts[p[1] * 3 + 2];
        tri0.x = verts[p[0] * 3];
        tri0.y = verts[p[0] * 3 + 1];
        tri0.z = verts[p[0] * 3 + 2];
        CVec4 normal;
        if (TriangleSphereTest(ball, &tri0, &tri1, &tri2, &normal)) {
            found.indices = p;
            found.verts = verts;
            found.triIndex = 0;
            found.normal = normal;
            if (!cb(&found, user))
                return 0;
            hit = 1;
        }
        if (p[3] < 0xFF) {
            CVec4 quad3;
            quad3.x = verts[p[3] * 3];
            quad3.y = verts[p[3] * 3 + 1];
            quad3.z = verts[p[3] * 3 + 2];
            CVec4 quad1, quad2;
            quad1.x = verts[p[1] * 3];
            quad1.y = verts[p[1] * 3 + 1];
            quad1.z = verts[p[1] * 3 + 2];
            quad2.x = verts[p[2] * 3];
            quad2.y = verts[p[2] * 3 + 1];
            quad2.z = verts[p[2] * 3 + 2];
            if (TriangleSphereTest(ball, &quad2, &quad1, &quad3, &normal)) {
                found.indices = p;
                found.verts = verts;
                found.triIndex = 1;
                found.normal = normal;
                if (!cb(&found, user))
                    return 0;
                hit = 1;
            }
        }
    }
    return hit;
}

// FUNCTION: 0x001b1f90
// Sphere (xyz centre, w radius) against a box: SPHERETEST_INSIDE when the sphere lies fully in the box. (The only caller is
// CB3CrashPickup::Update 0x17C170.) The box distance is the squared per-axis overshoot, built with the 0/1 step trick
// (|x| * FLT_MAX clamped to 1) of the inline asm helpers. The factors of the squares must be read into the small arrays first.
int SphereBoxClass(const CVec4 *sphere, const CAabb *box)
{
    CVec4 one;
    one.x = 1.0f;
    one.y = 1.0f;
    one.z = 1.0f;
    CVec4 zero;
    zero.v = _mm_setzero_ps();
    CVec4 fromUpper = Vec4Sub(*sphere, box->upper);
    CVec4 fromLower = Vec4Sub(*sphere, box->lower);
    CVec4 upper[2], lower[2];
    upper[0].v = fromUpper.v;
    upper[1].v = fromUpper.v;
    lower[0].v = fromLower.v;
    lower[1].v = fromLower.v;
    const float big = 3.4028235e38f;
    CVec4 belowStep = AbsVec4(Vec4Min(fromLower, zero));    // 1 on the axes where the centre is below box->lower
    CVec4 above = Vec4Max(fromUpper, zero);
    belowStep = belowStep * big;
    CVec4 aboveBig = above * big;
    belowStep = Vec4Min(belowStep, one);
    CVec4 aboveStep = Vec4Min(aboveBig, one);           // 1 on the axes where it is above box->upper
    CVec4 sum;
    sum.v = _mm_setzero_ps();
    sum += lower[1] * lower[0] * belowStep;
    sum += upper[1] * upper[0] * aboveStep;
    float distSq = sum.x + sum.y + sum.z;
    if (distSq < sphere->w * sphere->w) {
        CVec4 e = fromUpper + sphere->w;
        CVec4 f;
        float r = sphere->w;
        f.v = _mm_sub_ps(fromLower.v, _mm_load1_ps(&r));
        if (e.x < 0.0f && e.y < 0.0f && e.z < 0.0f && f.x > 0.0f && f.y > 0.0f && f.z > 0.0f)
            return SPHERETEST_INSIDE;
        return SPHERETEST_CROSSING;
    }
    return SPHERETEST_OUTSIDE;
}

// The game calls the out-of-line CVec4::Dot (0x13C60) for the last product only; the other three
// dot products are expanded inline. This wrapper makes that one call.
#pragma inline_depth(0)
static __forceinline float SegDotOutOfLine(const CVec4 &a, const CVec4 &b) { return a.Dot(b); }
#pragma inline_depth()

// FUNCTION: 0x001b2230
// Moller-Trumbore: the segment seg[0]..seg[1] against the triangle corner0 corner1 corner2. When they meet, `along` is the
// fraction along the segment (t in the paper), and the point is corner0 + share1 * edge1 + share2 * edge2 (its u and v).
bool IntersectSegmentTriangle(const CVec4 *seg, const CVec4 *corner0, const CVec4 *corner1, const CVec4 *corner2,
                              float *along, float *share1, float *share2)
{
    CVec4 edge1 = Vec4Sub(*corner1, *corner0);
    CVec4 edge2 = Vec4Sub(*corner2, *corner0);
    CVec4 dir = Vec4Sub(seg[1], seg[0]);
    CVec4 dirXEdge2 = Vec4Cross(dir, edge2);
    float det = edge1.Dot(dirXEdge2);
    if (1e-8f >= det)
        return false;
    float lo = det * -1e-5f;
    float hi = det * 1.00001f;
    CVec4 fromCorner0 = Vec4Sub(seg[0], *corner0);
    float scaledShare1 = fromCorner0.Dot(dirXEdge2);          // scaled..: times det
    if (lo >= scaledShare1 || scaledShare1 > hi)
        return false;
    CVec4 fromXEdge1 = Vec4Cross(fromCorner0, edge1);
    float scaledShare2 = dir.Dot(fromXEdge1);
    if (lo >= scaledShare2 || scaledShare2 + scaledShare1 > hi)
        return false;
    float scaledAlong = SegDotOutOfLine(edge2, fromXEdge1);
    if (lo >= scaledAlong || scaledAlong > hi)
        return false;
    float inv = 1.0f / det;
    *along = inv * scaledAlong;
    *share1 = inv * scaledShare1;
    *share2 = inv * scaledShare2;
    return true;
}

#if defined(_M_IX86)
// FUNCTION: 0x001b23f0
// A frustum (CFrustumPlanes) against eight corners: first the four side planes (+0x20..+0x50, stored by component), then the
// far and the near plane (+0x00, +0x10; brought to the same order, each twice). Hand-written SSE assembly in the original (not LTCG).
// Returns 0 when fully outside, 1 when partly inside, 2 when fully inside.
// HAND-ASM: the original's `mov reg,0`, `cmovne` and byte loop counters are not what this compiler makes from C++.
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

// FUNCTION: 0x001b24a0
// Casts the segment against every triangle of a quantised mesh and keeps the nearest hit closer than
// out->t (the caller's initial limit): out receives the point, the normal, t/u/v, the triangle's index
// record, whether it is the quad's second triangle and the vertex array. verts and the stride must be read first.
int CastSegmentMeshNearest(const CMoveSegment *seg, const SQuantMesh *mesh, SMeshHit *out)
{
    const unsigned short *verts = mesh->m_verts;
    int stride = mesh->m_stride;
    const unsigned char *p = mesh->m_indices;
    const unsigned char *bestIndices = 0;
    int bestSecond = 0;
    float bestU;
    float bestV;
    CVec4 tri[3];
    CVec4 best[3];
    const unsigned char *end = p + mesh->m_count * stride;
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
            int next = mesh->m_stride;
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
// Casts the segment against every triangle of a quantised mesh (a quad's second triangle is p2 p1 p3,
// reusing the vertices of the first); calls cb for every hit with the hit point and the unit normal.
// The point must be copied with memcpy right after the Lerp, and `hit` declared before p.
int CastSegmentMesh(const CMoveSegment *seg, const SQuantMesh *mesh, PFN_MeshHit cb, void *user)
{
    int hit = 0;
    const unsigned char *p = mesh->m_indices;
    unsigned int stride = mesh->m_stride;
    const unsigned char *end = p + mesh->m_count * stride;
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
// Walks the leaf's index records (m_count records of m_stride bytes): each is a triangle (i0 i1 i2) and, unless i3 is
// 0xFF, a second one (i2 i1 i3). Every triangle that touches the sphere is reported to cb
// with its normal and index record.
int WalkQuantMeshSphere(const CVec4 *sphere, const SQuantMesh *mesh, PFN_MeshHit cb, void *user)
{
    int any = 0;
    const unsigned char *rec = mesh->m_indices;
    const unsigned short *verts = mesh->m_verts;
    int stride = mesh->m_stride;
    const unsigned char *end = rec + mesh->m_count * stride;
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
        if (TriangleSphereTest(sphere, &hit.a, &hit.b, &hit.c, &n)) {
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
// Clips a polygon against every plane of the list in turn; returns the number of corners left (0 when fewer than 3)
// and, when asked, the unit sum of the planes' normals. The two buffers are chosen so that the result ends in dst.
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

// ==== data this file owns (values and order from the XBE) ====
CVec4F g_zeroVec4(0.0f, 0.0f, 0.0f, 0.0f);               // 0x004A4240
// ==== end of data ====
