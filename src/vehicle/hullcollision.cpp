// Collision of convex hulls: two hulls against each other (CollideHulls) and a hull against a set of triangles
// (BuildContactManifold), giving the contact point, normal and how far to push apart (0x10A9D0-0x10C3B0).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"

const float krClipEpsilon   = 1e-07f;
const float krMinHullLength = 0.005f;

#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/defs.h"
#include "core/conv.h"
#include "core/rdataconst.h"
#include "vehicle/collisionhull.h"
#include "cg1/intersection.h"
#include "core/maths.h"

// The file's own constant.
const float krMinNormalSq = 0.0225f;

// Keeps the constant in the file.
inline float UnplacedConstants367(float r) { return r * krClipEpsilon; }

void TransformPointsSSE(const CMatrix *m, CVec4 *dst, const CVec4 *src, int count);   // 0x00038C00 (render/trailend)

#if defined(_M_IX86)
// HAND-ASM: Criterion's SSE point transform (the body of TransformPointsSSE 0x38C00). It must stand in the body of
// CollideHulls itself, so it is a macro.
#define TRANSFORM_POINTS_ASM(m_, dst_, src_, count_, lbl_) \
    __asm { \
        __asm mov     esi, m_ \
        __asm movaps  xmm4, [esi] \
        __asm movaps  xmm5, [esi + 0x10] \
        __asm movaps  xmm6, [esi + 0x20] \
        __asm movaps  xmm7, [esi + 0x30] \
        __asm mov     esi, src_ \
        __asm mov     edi, dst_ \
        __asm mov     ecx, count_ \
        __asm lbl_: \
        __asm movss   xmm0, [esi] \
        __asm shufps  xmm0, xmm0, 0 \
        __asm mulps   xmm0, xmm4 \
        __asm addps   xmm0, xmm7 \
        __asm movss   xmm1, [esi + 4] \
        __asm shufps  xmm1, xmm1, 0 \
        __asm mulps   xmm1, xmm5 \
        __asm addps   xmm0, xmm1 \
        __asm movss   xmm1, [esi + 8] \
        __asm shufps  xmm1, xmm1, 0 \
        __asm mulps   xmm1, xmm6 \
        __asm addps   xmm0, xmm1 \
        __asm movaps  [edi], xmm0 \
        __asm add     edi, 0x10 \
        __asm add     esi, 0x10 \
        __asm dec     ecx \
        __asm jnz     lbl_ \
    }
#else
#define TRANSFORM_POINTS_ASM(m_, dst_, src_, count_, lbl_) TransformPointsSSE(m_, dst_, src_, count_)
#endif
bool CollideHulls(CCollisionPair *pair);                                    // 0x0010AC20
bool BuildContactManifold(CCollisionPair *pair, CVec4 *scratch);           // 0x0010B500
#include "core/anglebetween.h"      // AngleBetween 0x000FF160
extern CVec4 g_contactScratch[0x139];                                       // 0x005A62D0 (a CManifoldWork)

#include "core/vec4init.h"

// FUNCTION: 0x0010a9d0
// Fills a pair from two bodies and tests them. The callers read how far the test has moved the two matrices from the bodies' own
// and push the bodies apart by that. CONV_ALIGN16_OBJ stands for an unused vector of the original.
bool SetupPair(CCollisionPair *pair, bool flag, CCollisionBody *a, CCollisionBody *b)
{
    CONV_STACK(pair); CONV_STACK(flag);
    CONV_ALIGN16_OBJ();
    pair->touching = 0;
    pair->flag = flag;
    pair->hullA = a->hull;
    pair->matrixA = *a->matrix;
    pair->invMatrixA = a->invMatrix;
    pair->hullB = b->hull;
    pair->matrixB = *b->matrix;
    pair->invMatrixB = b->invMatrix;
    return GenerateContacts(pair);
}

// FUNCTION: 0x0010aad0
// A body's hull against the world: `hullB` gets the list of triangles near the body (its m_contacts), which is no CHull but a
// CFaceSet (below). `axis` is the way to push if the triangles' normals cancel out: straight back, or the same axis again while
// they go on doing so (body->fixedAxis is what the last test found).
bool SetupPairFromBody(CCollisionPair *pair, CCollisionBody *body)
{
    pair->hullA = body->hull;
    pair->matrixA = *body->matrix;
    pair->invMatrixA = body->invMatrix;
    pair->dataB = body->shapeData;
    pair->hullB = (CHull *)body->shape;
    if (!body->fixedAxis)
        pair->axis = -body->matrix->row[2];
    else
        pair->axis = body->axis;
    pair->fixedAxis = body->fixedAxis;
    return BuildContactManifold(pair, g_contactScratch);
}

// FUNCTION: 0x0010abc0
// Tests the two hulls, unless they are at nearly the same place (3 cm): then there is no direction to push them apart.
bool GenerateContacts(CCollisionPair *pair)
{
    CVec4 d = Vec4Sub(pair->matrixA.row[3], pair->matrixB.row[3]);
    if (LengthSq(d) < 0.0009f)
        return false;
    return CollideHulls(pair);
}
void HullPointsCentre(CVec4 *centre, const CVec4 *pts, int count);
void HullEdgesOnPositiveSide(int *count, const CVec4 *axis, CVec4 *out, const CHull *hull, const CVec4 *xv);
unsigned char FindClosestPlane(const CVec4 *planes, const CVec4 *pos, unsigned char count);

// The locals must keep their order and scopes; each matrix product must go through a named local.
// FUNCTION: 0x0010ac20
// Hull-vs-hull contact search: clips the edges of each hull that lie towards the other hull against that one's planes. The
// middle of what is left is the contact point; the normal (from A to B) comes from the planes of both hulls nearest to it.
// Then moves the matrices' translation rows apart by the penetration.
bool CollideHulls(CCollisionPair *pair)
{
    CVec4 *vertsA = pair->hullA->verts;
    CVec4 *planesA = pair->hullA->planes;
    MATCH_VOLATILE int headA = pair->hullA->pad00;   // MATCH_VOLATILE: read and never used (0x10AC57 / 0x10AC70)
    CVec4 *vertsB = pair->hullB->verts;
    CVec4 *planesB = pair->hullB->planes;
    MATCH_VOLATILE int headB = pair->hullB->pad00;
    CMatrix relA;
    CMatrix relB;
    {
        CMatrix t = pair->matrixA * pair->invMatrixB;
        relA = t;
    }
    CMatrix *matB = &pair->matrixB;
    {
        CMatrix t = *matB * pair->invMatrixA;
        relB = t;
    }
    CVec4 aInB;                 // where each hull is as the other sees it
    CVec4 bInA;
    aInB = TransformPoint(pair->invMatrixB, pair->matrixA.row[3]);
    bInA = TransformPoint(pair->invMatrixA, pair->matrixB.row[3]);     // pair+0x150 (0x10AD2A)

    // Must be plain floats, not arrays of CVec4 (their constructor would be called).
    __declspec(align(16)) float xvABuf[22 * 4];
    __declspec(align(16)) float xvBBuf[22 * 4];
    __declspec(align(16)) float clippedBuf[64 * 4];
    __declspec(align(16)) float edgesBuf[120 * 4];
    CVec4 *xvB = (CVec4 *)xvBBuf;
    CVec4 *xvA = (CVec4 *)xvABuf;
    CVec4 *edges = (CVec4 *)edgesBuf;
    CVec4 *clipped = (CVec4 *)clippedBuf;
    {
        int cntA = pair->hullA->numVerts;
        CVec4 *dstA = xvA;
        const CMatrix *mA = &relA;
        TRANSFORM_POINTS_ASM(mA, dstA, vertsA, cntA, nextA)
    }
    {
        int cntB = pair->hullB->numVerts;
        CVec4 *dstB = xvB;
        const CMatrix *mB = &relB;
        TRANSFORM_POINTS_ASM(mB, dstB, vertsB, cntB, nextB)
    }

    int count;
    CVec4 axis;                 // the direction to the other hull
    axis = bInA;
    axis.Normalise();
    HullEdgesOnPositiveSide(&count, &axis, edges, pair->hullA, xvA);
    unsigned int total = ClipSegmentsToPlanes(edges, count, clipped, planesB, pair->hullB->numPlanes);
    axis = aInB;
    axis.Normalise();
    HullEdgesOnPositiveSide(&count, &axis, edges, pair->hullB, xvB);
    unsigned int fromA = total;     // how many of the points come from hull A's edges (they are in B's space)
    total += ClipSegmentsToPlanes(edges, count, clipped + fromA, planesA, pair->hullA->numPlanes);
    if (total <= 1)
        return false;
    if (fromA > 0)
        TransformPointsSSE(matB, clipped, clipped, fromA);
    if (total - fromA > 0)
        TransformPointsSSE(&pair->matrixA, clipped + fromA, clipped + fromA, total - fromA);

    CVec4 centre;
    HullPointsCentre(&centre, clipped, total);
    CVec4 posA;                 // the contact centre in each hull's space
    posA = TransformPoint(pair->invMatrixA, centre);
    CVec4 posB;
    posB = TransformPoint(pair->invMatrixB, centre);

    CVec4 tmpA;
    CVec4 tmpB;
    CVec4 normal;
    CVec4 worldDirA;
    tmpA = posA;
    int nearA = FindClosestPlane(planesA, &tmpA, pair->hullA->numPlanes);
    tmpA = planesA[nearA];
    worldDirA = TransformDirection(pair->matrixA, tmpA);
    tmpB = posB;
    int nearB = FindClosestPlane(planesB, &tmpB, pair->hullB->numPlanes);
    tmpB = planesB[nearB];
    normal = Vec4Sub(worldDirA, TransformDirection(*matB, tmpB));
    float lenSq = LengthSq(normal);
    if (lenSq < 2.3283064e-10f)
        return false;
    normal.Normalise();
    pair->contactPoint = centre;
    pair->contactNormal = normal;

    // How deep the contact point lies in each hull, seen towards the other one.
    int exitB;                  // the plane where the way to the other hull leaves this one
    int exitA;
    ClipRayToPlanes(&exitA, &posA, &bInA, pair->hullA->numPlanes, planesA);
    ClipRayToPlanes(&exitB, &posB, &aInB, pair->hullB->numPlanes, planesB);
    float dotA = posA.Dot(planesA[exitA]);
    float dotB = posB.Dot(planesB[exitB]);
    float depthA = pair->hullA->planes[exitA].w - dotA;
    float depthB = pair->hullB->planes[exitB].w - dotB;
    if (0.0f > depthA)
        depthA = 0.0f;
    if (0.0f > depthB)
        depthB = 0.0f;
    CVec4 moveA = planesA[exitA] * (0.0f - depthA);
    CVec4 moveB = planesB[exitB] * (0.0f - depthB);
    moveA = TransformDirection(pair->matrixA, moveA);
    CVec4 worldB;
    worldB = TransformDirection(*matB, moveB);
    pair->matrixA.row[3] += moveA;
    pair->matrixB.row[3] += worldB;   // 0x1121F0 reads this back
    pair->touching = 1;
    return true;
}

// FUNCTION: 0x0010b210
// Collects the edges of `hull` with both ends on the positive side of `axis`, as pairs of points from `xv` (its corners
// in the other hull's space). A hull has at most 22 corners.
void HullEdgesOnPositiveSide(int *count, const CVec4 *axis, CVec4 *out, const CHull *hull, const CVec4 *xv)
{
    float depth[22];
    for (unsigned char i = 0; i < hull->numVerts; ++i)
        depth[i] = axis->Dot(hull->verts[i]);
    *count = 0;
    {
        unsigned char e = 0;
        while (e < hull->numEdges) {
            unsigned short edge = hull->edges[e];
            unsigned char a = (0xff & edge);
            unsigned char b = (edge >> 8);
            if (depth[a] >= 0.0f) {
                if (depth[b] >= 0.0f) {
                    out[(*count)++] = xv[a];
                    out[(*count)++] = xv[b];
                }
            }
            ++e;
        }
    }
}

// FUNCTION: 0x0010b310
void HullPointsCentre(CVec4 *centre, const CVec4 *pts, int count)
{
    CVec4 mx;
    CVec4 mn;
    mn.v = pts[0].v;
    mx.v = pts[0].v;
    for (int i = 1; i < count; i++) {
        mn = Vec4Min(mn, pts[i]);
        mx = Vec4Max(mx, pts[i]);
    }
    CVec4 sum = Vec4Add(mn, mx);
    *centre = sum;
    *centre = sum * 0.5f;
}

// FUNCTION: 0x0010b400
void HullPointsBounds(CVec4 *centre, CVec4 *mn, CVec4 *mx, const CVec4 *pts, int count)
{
    CVec4 lo;
    CVec4 hi;
    lo.v = pts[0].v;
    hi.v = lo.v;
    {
        for (int i = 1; i < count; i++) {
            lo = Vec4Min(lo, pts[i]);
            hi = Vec4Max(hi, pts[i]);
        }
    }
    mn->v = lo.v;
    mx->v = hi.v;
    CVec4 sum = Vec4Add(lo, hi);
    *centre = sum;
    *centre = sum * 0.5f;
}

// The contact-generation state at g_contactScratch (0x005A62D0): the pair under test and its first hull.
struct CManifoldWork
{
    char            pad0000[0x1360];
    int             m_1360;             // +0x1360 written, never read
    int             m_1364;             // +0x1364 written, never read
    CCollisionPair *m_worldPair;             // +0x1368
    char            pad136C[4];
    CCollisionPair *m_pair;             // +0x1370
    char            pad1374[4];
    CHull          *m_hull;             // +0x1378
    char            pad137C[4];
    int             m_1380;             // +0x1380 written, never read
    int             m_1384;             // +0x1384 written, never read
};
typedef char CheckSize_CManifoldWork[sizeof(CManifoldWork) <= sizeof(g_contactScratch) ? 1 : -1];

// What BuildContactManifold takes for hull B: not a CHull but the list of the world's triangles near the body, the head of a
// CContactStore (vehicle/contactstore.h).
struct CFaceSet
{
    int              count;             // +0x00
    CVec4          (*faces)[4];         // +0x04 each three corners and the normal
    unsigned short  *info;              // +0x08 the surface of each
};

// The results in the pair (CCollisionPair::point to faceInfo), seen through a type of its own.
struct CManifoldOut
{
    char    pad000[0xB0];
    CVec4   point;                      // +0xB0
    CVec4   worldNormal;                // +0xC0
    CVec4   push;                       // +0xD0
    unsigned short faceInfo;            // +0xE0
};
struct SFaceInfo { unsigned short word; };      // a face's surface word, as CSurfaceId (vehicle/collidingbody.h)

// dst[i] = src[i].xyz * m without the translation, the direction form of matrix.h's TransformPointsInline. Used once, by
// 0x10B500 (0x10B998, count 1).
// HAND-ASM: Criterion's inline asm.
inline void TransformDirectionsInline(const CMatrix *m, CVec4 *dst, const CVec4 *src, int count)
{
#if defined(_M_IX86)
    __asm {
        mov     esi, m
        movaps  xmm4, [esi]
        movaps  xmm5, [esi + 0x10]
        movaps  xmm6, [esi + 0x20]
        mov     esi, src
        mov     edi, dst
        mov     ecx, count
    next:
        movss   xmm0, [esi]
        shufps  xmm0, xmm0, 0
        mulps   xmm0, xmm4
        movss   xmm1, [esi + 4]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, xmm5
        addps   xmm0, xmm1
        movss   xmm1, [esi + 8]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, xmm6
        addps   xmm0, xmm1
        movaps  [edi], xmm0
        add     edi, 0x10
        add     esi, 0x10
        dec     ecx
        jnz     next
    }
#else
    for (int i = 0; i < count; i++)
        dst[i] = TransformDirection(*m, src[i]);
#endif
}

// The last scale of 0x10B500 must call CVec4::operator*= (0x115C0), not expand it: this wrapper does that.
#pragma inline_depth(0)
static __forceinline void ScaleOutOfLine(CVec4 &v, float s)
{
    v *= s;
}
#pragma inline_depth()
// The bounds before the first point: the upper ones start low and the lower ones high.
extern SVec4Init g_hullBoundsInitMaxData;  // 0x0040A740 (-1000, -1000, -1000, 0)
#define g_hullBoundsInitMax ((CVec4 &)g_hullBoundsInitMaxData)
extern SVec4Init g_hullBoundsInitMinData;  // 0x0040A750 (1000, 1000, 1000, 0)
#define g_hullBoundsInitMin ((CVec4 &)g_hullBoundsInitMinData)

// FUNCTION: 0x0010b500
// The contact of a body's hull (A) with the world's triangles near it (B): clips each triangle against the hull's planes. The
// means of the clipped pieces' middles, of their normals and of the ways out of the hull are the contact point, normal and push,
// all three in the world; the surface is that of the last triangle touched. The bounds of the clipped area, in the body's
// space, go to the first two rows of pair->matrixB. False if no triangle reaches into the hull.
// Most vectors must be declared at the top, and `used` must be cleared between the sums.
bool BuildContactManifold(CCollisionPair *pair, CVec4 *scratch)
{
    CVec4 boundsMin;
    CVec4 away;
    CVec4 boundsMax;
    CVec4 cmax;                     // the clipped polygon's bounds, with cmin. Both must keep their names.
    CVec4 sumNormal;                // in A's space
    CVec4 axisInA;
    CVec4 dir;
    CVec4 cmin;
    CVec4 scaled;
    CVec4 sumPoint;
    CVec4 sumPush;
    CMatrix xf;
    boundsMin = g_hullBoundsInitMin;
    boundsMax = g_hullBoundsInitMax;
    CManifoldWork *w = (CManifoldWork *)scratch;
    const CVec4 *planesA = pair->hullA->planes;
    w->m_1384 = -1;
    w->m_pair = pair;
    w->m_1360 = 0;
    w->m_1364 = 0;
    w->m_1380 = 0;
    w->m_hull = pair->hullA;
    w->m_worldPair = pair;
    ((CManifoldOut *)pair)->push.v = _mm_setzero_ps();
    CFaceSet *hullB = (CFaceSet *)w->m_worldPair->hullB;
    xf = w->m_pair->invMatrixA;
    sumPoint.v = _mm_setzero_ps();
    unsigned int used = 0;
    sumPush.v = _mm_setzero_ps();
    sumNormal.v = _mm_setzero_ps();
    SFaceInfo surface;              // of the last face it touches; must be a struct, not a plain unsigned short
    int plane;
    for (int face = 0; face < hullB->count; face++) {
        CVec4 clipped[0x20];
        CPlaneList list[4];         // only [0] is filled, but it must be 0x20 bytes long
        CVec4 corners[3];
        list[0].count = pair->hullA->numPlanes;
        list[0].planes = planesA;
        TransformPointsInline(&xf, corners, hullB->faces[face], 3);
        unsigned int n = ClipPolyToPlanes(corners, clipped, 3, list, 0);
        if (n > 0) {
            CVec4 centre;
            CVec4 normal;
            float depth;
            normal = TransformDirection(xf, hullB->faces[face][3]);
            HullPointsBounds(&centre, &cmin, &cmax, clipped, n);
            sumPoint += centre;
            sumNormal += normal;
            away = -normal;
            depth = ClipRayToHull(&plane, &away, w->m_hull, &centre);
            scaled = hullB->faces[face][3] * depth;
            sumPush += scaled;
            surface.word = hullB->info[face];
            used++;
            boundsMin = Vec4Min(boundsMin, cmin);
            boundsMax = Vec4Max(boundsMax, cmax);
        }
    }
    if (used != 0) {
    float inv = 1.0f / (float)used;
    sumPoint *= inv;
    sumNormal *= inv;
    if (LengthSq(sumNormal) < krMinNormalSq) {
        // The faces' normals cancel out, so the pair's own axis is used. The push is multiplied by `used` because it is
        // divided by it again below. (sic) The ray goes along the axis, not against it as with `away` above, and `sumNormal` is
        // now in the world, but is turned into it once more for `dir`.
        sumNormal = pair->axis;
        TransformDirectionsInline(&xf, &axisInA, &sumNormal, 1);
        pair->fixedAxis = true;
        ((CManifoldOut *)w->m_pair)->worldNormal = sumNormal;
        float depth = ClipRayToHull(&plane, &axisInA, w->m_hull, &sumPoint);
        sumPush = sumNormal * depth * (float)used;
    } else {
        pair->fixedAxis = false;
        sumNormal.Normalise();
        ((CManifoldOut *)w->m_pair)->worldNormal = TransformDirection(w->m_pair->matrixA, sumNormal);
    }
    if (sumPush.Length() > 0.2f && !(LengthSq(sumNormal) < kVec4ZeroLenSq)) {
        dir = TransformDirection(w->m_pair->matrixA, sumNormal);
        if (AngleBetween(&sumPush, &dir) > 60.0f) {
            float len = sumPush.Length();
            // The push points well away from the normal: turn it halfway towards it, at half its length.
            dir.Normalise();
            sumPush.Normalise();
            sumPush += dir;
            if (!IsNearZero(sumPush)) {
                sumPush.Normalise();
                ScaleOutOfLine(sumPush, len * 0.5f);
            }
        }
    }
    ((CManifoldOut *)w->m_pair)->point = TransformPoint(w->m_pair->matrixA, sumPoint);
    ((CManifoldOut *)w->m_pair)->faceInfo = surface.word;
    ((CManifoldOut *)w->m_pair)->push = sumPush * inv;
    pair->matrixB.row[0] = boundsMin;
    pair->matrixB.row[1] = boundsMax;
    return true;
    }
    pair->fixedAxis = false;
    return false;
}

// FUNCTION: 0x0010bcc0
// Clips the ray start -> start + dir * 100 against the planes of `hull`, writing the index of the
// last plane it crosses to *plane and returning the distance travelled inside (min 0.005, also for a start outside).
// `end` and `delta` must each be made in two statements. `depth` is only written, in the original too.
float ClipRayToHull(int *plane, const CVec4 *dir, const CHull *hull, const CVec4 *start)
{
    float depth[39];
    *plane = -1;
    CVec4 end = *dir * kHundred;
    end += *start;
    for (int i = 0; i < hull->numPlanes; i++) {
        const CVec4 &pl = hull->planes[i];
        float d = end.Dot(pl);
        depth[i] = d;
        if (d >= pl.w) {
            *plane = i;
            float ds = start->Dot(pl);
            if (ds >= pl.w)
                return krMinHullLength;
            if (Abs(d - ds) > 0.0001f) {
                float t = (pl.w - ds) / (d - ds);
                CVec4 delta = Vec4Sub(end, *start);
                delta *= t;
                end = Vec4Add(*start, delta);
            }
        }
    }
    if (*plane < 0) {
        *plane = 0;
        return krMinHullLength;
    }
    CVec4 span = Vec4Sub(*start, end);
    float len = span.Length();
    if (len < krMinHullLength)
        len = krMinHullLength;
    return len;
}

// FUNCTION: 0x0010be70
// ClipRayToHull with an array of planes in place of a hull.
float ClipRayToPlanes(int *plane, const CVec4 *start, const CVec4 *dir, unsigned char numPlanes, const CVec4 *planes)
{
    CONV_STACK(planes);
    float depth[39];
    *plane = -1;
    CVec4 end = *dir * kHundred;
    end += *start;
    for (int i = 0; i < numPlanes; i++) {
        const CVec4 &pl = planes[i];
        float d = end.Dot(pl);
        depth[i] = d;
        if (d >= pl.w) {
            *plane = i;
            float ds = start->Dot(pl);
            if (ds >= pl.w)
                return krMinHullLength;
            float diff = d - ds;
            if (Abs(diff) > 0.0001f) {
                float t = (pl.w - ds) / diff;
                CVec4 delta = Vec4Sub(end, *start);
                delta *= t;
                end = Vec4Add(*start, delta);
            }
        }
    }
    if (*plane < 0) {
        *plane = 0;
        return krMinHullLength;
    }
    CVec4 span = Vec4Sub(*start, end);
    float len = span.Length();
    if (len < krMinHullLength)
        len = krMinHullLength;
    return len;
}

// FUNCTION: 0x0010c000
// The plane of `planes` that `pos` lies closest to. `best` must be set before `closest`.
unsigned char FindClosestPlane(const CVec4 *planes, const CVec4 *pos, unsigned char count)
{
    float best = Abs(planes[0].Dot(*pos) - planes[0].w);
    unsigned char closest = 0;
    for (unsigned char i = 1; i < count; i++) {
        float d = Abs(planes[i].Dot(*pos) - planes[i].w);
        if (d < best) {
            best = d;
            closest = i;
        }
    }
    return closest;
}

// Two ping-pong buffers of 0x78 vertices each (0x005A53C0, 0x005A5B40).
extern CVec4 g_clipBuf[2][0x78];

// Componentwise |a| (the AbsVec helper of 0xFF090, expanded here).
// HAND-ASM: Criterion's inline asm; see AbsVec in net/networkplayer.cpp for the evidence.
static __forceinline CVec4 AbsOfV(const CVec4 &a)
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
int ClipSegmentsByPlane(CVec4 *dst, const CVec4 *src, const CVec4 *plane, int count);

// FUNCTION: 0x0010c0d0
// Clips the segment list `src` (count vertices) against the planes in turn, then copies the surviving
// vertices to `out`, dropping any within 1e-7 of one already kept. Returns how many were kept.
int ClipSegmentsToPlanes(const CVec4 *src, int count, CVec4 *out, const CVec4 *planes, unsigned int numPlanes)
{
    int cur = 0;
    unsigned int n = ClipSegmentsByPlane(g_clipBuf[0], src, planes, count);
    unsigned char i = 1;
    while (i < numPlanes && n > 1) {
        n = ClipSegmentsByPlane(g_clipBuf[1 - cur], g_clipBuf[cur], &planes[i], n);
        cur = 1 - cur;
        i++;
    }
    unsigned int kept = 0;
    for (unsigned int k = 0; k < n; k++) {
        const CVec4 *p = &g_clipBuf[cur][k];
        bool dup = false;
        for (unsigned int j = 0; j < kept; j++) {
            CVec4 d = Vec4Sub(*p, out[j]);
            float e = krClipEpsilon;
            d.v = _mm_sub_ps(AbsOfV(d).v, _mm_load1_ps(&e));
            if (d.x < 0.0f && d.y < 0.0f && d.z < 0.0f) {
                dup = true;
                break;
            }
        }
        if (!dup) {
            out[kept] = *p;
            kept++;
        }
    }
    return kept;
}
// FUNCTION: 0x0010c220
// Clips the segments of `src` (two points each) against one plane: keeps what is inside. Returns the number of points.
int ClipSegmentsByPlane(CVec4 *dst, const CVec4 *src, const CVec4 *plane, int count)
{
    CONV_STACK_ASM(dst);
    CONV_STACK_ASM(src);
    int n = 0;
    if (count == 0)
        return n;
    CVec4 pl;
    pl.v = plane->v;
    float w = plane->w;
    for (unsigned int i = 0; i < (unsigned int)count; i += 2) {
        CVec4 a = src[i];
        CVec4 b = src[i + 1];
        float da = pl.Dot(a);
        float db = pl.Dot(b);
        int insideA = da > w ? 0 : 1;
        int insideB = db > w ? 0 : 1;
        if (insideA != insideB) {
            CVec4 p = Lerp(a, b, (w - da) / (db - da));
            _mm_store_ps(&dst[n].x, p.v);
            n++;
        }
        if (insideA == 1)
            dst[n++] = a;
        if (insideB == 1)
            dst[n++] = b;
    }
    return n;
}

// ==== data this file owns ====
CVec4 g_contactScratch[0x139];                           // 0x005A62D0 (a CManifoldWork, 0x1390 bytes)
#include "core/vec4init.h"
SVec4Init g_hullBoundsInitMaxData(-1000.0f, -1000.0f, -1000.0f, 0.0f); // 0x0040A740
SVec4Init g_hullBoundsInitMinData(1000.0f, 1000.0f, 1000.0f, 0.0f); // 0x0040A750
CVec4 g_clipBuf[2][0x78];                                // 0x005A53C0
// ==== end of data ====
