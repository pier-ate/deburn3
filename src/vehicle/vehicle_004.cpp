// Hull-vs-hull contact generation helpers (config/tu_split.csv tu 372, 0x10A9D0-0x10C3B0).
#include "core/defs.h"
#include "core/conv.h"
#include "core/rdataconst.h"
#include "vehicle/collisionhull.h"
#include "cg1/math_001.h"
#include "core/maths.h"

void TransformPointsSSE(const CMatrix *m, CVec4 *dst, const CVec4 *src, int count);   // 0x00038C00 (render_008)
bool CollideHulls(CCollisionPair *pair);                                    // 0x0010AC20
bool BuildContactManifold(CCollisionPair *pair, CVec4 *scratch);           // 0x0010B500
#include "core/anglebetween.h"      // AngleBetween 0x000FF160 (a header inline, COMDAT; esc229)
extern CVec4 g_contactScratch;                                              // 0x005A62D0

#if defined(_M_IX86)
// HAND-ASM: Criterion's SSE point transform (render_008's TransformPointsSSE 0x38C00 body) written inline
// in CollideHulls: it names locals, which is what puts the function's pointers in an EBP frame.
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

// FUNCTION: 0x0010b310
void HullPointsCentre(const CVec4 *pts, int count, CVec4 *centre)
{
    CONV_STACK(centre);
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
void HullPointsBounds(const CVec4 *pts, int count, CVec4 *centre, CVec4 *mn, CVec4 *mx)
{
    CONV_STACK(centre);
    CVec4 *tmp11 = mn;
    CONV_STACK(tmp11);
    CVec4 *tmp0 = mx;
    CONV_STACK(tmp0);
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

// FUNCTION: 0x0010b210
// depth[] is 22 floats: the game's frame is sub esp,0x68 (depth at frame+0x10..+0x68); 25 floats gave 0x78 (match_m28).
void HullEdgesOnPositiveSide(const CVec4 *axis, int *count, CVec4 *out, const CHull *hull, const CVec4 *xv)
{
    CONV_STACK(out); CONV_STACK(hull); CONV_STACK(xv);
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

// FUNCTION: 0x0010c000
// The plane of `planes` that `pos` lies closest to. planes in EDX, pos in ESI, count on the stack.
// `best` is stored before `closest`: the other order gives a 12-byte frame (the game's is 8: the dot result
// and the fabs temp share a slot); found by the permuter (match_m23).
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

// FUNCTION: 0x0010a9d0
// The game realigns (`and esp,-16`) with no local: a deleted CVec4 temporary, reproduced by CONV_ALIGN16_OBJ
// (it also keeps the GenerateContacts call non-tail).
bool SetupPair(CCollisionPair *pair, bool flag, CCollisionBody *a, CCollisionBody *b)
{
    CONV_STACK(pair); CONV_STACK(flag);
    CONV_ALIGN16_OBJ();
    pair->f1E4 = 0;
    pair->flag = flag;
    pair->hullA = a->hull;
    pair->matrixA = *a->matrix;
    pair->prevMatrixA = a->prevMatrix;
    pair->hullB = b->hull;
    pair->matrixB = *b->matrix;
    pair->prevMatrixB = b->prevMatrix;
    return GenerateContacts(pair);
}

// FUNCTION: 0x0010aad0
void SetupPairFromBody(CCollisionPair *pair, CCollisionBody *body)
{
    pair->hullA = body->hull;
    pair->matrixA = *body->matrix;
    pair->prevMatrixA = body->prevMatrix;
    pair->dataB = body->shapeData;
    pair->hullB = (CHull *)body->shape;
    if (!body->fixedAxis)
        pair->axis = -body->matrix->row[2];
    else
        pair->axis = body->axis;
    pair->fixedAxis = body->fixedAxis;
    BuildContactManifold(pair, &g_contactScratch);
}

// FUNCTION: 0x0010abc0
bool GenerateContacts(CCollisionPair *pair)
{
    CVec4 d = Vec4Sub(pair->matrixA.row[3], pair->matrixB.row[3]);
    if (LengthSq(d) < 0.0009f)
        return false;
    return CollideHulls(pair);
}

// FUNCTION: 0x0010ac20 (NONMATCHING structure and ops agree (4 asm-named locals, out-of-line CMatrix*, TransformPoint, Normalise, ClipSegmentsToPlanes, 2x TransformPointsSSE, ClipRayToPlanes x2) but our frame is 0xfd8 vs 0xff8, the hull/matrix pointer locals are loaded in a different order and CMatrix products land directly in relA/relB where the game builds a temp at [ebp-0x130] and copies it with 4 movaps; tried: inline_depth(0) (calls CVec4 ctor/operator= out of line, wrong), copy-init vs assign for matrices, raw float buffers for the arrays, asm loops as __forceinline helper (not inlined) vs in-body asm; esc444 487 -> 473: each product through a block-scoped named `CMatrix t = a * b; relA = t;` gives the game's temp + 4-movaps copy (plain `relA = a * b` assignment 488, same with `{}`); but the frame is now 0x1018 (+__chkstk) vs the game's 0xff8: every array sits 0x20 lower, so two more CVec4 locals than the game somewhere in the small-local area (game uses -0x10..-0x1b0); the game also loads both hulls' +0x00 (tris) into a dead slot [ebp-0x2c] (unused `int trisA = hullA->pad00` locals are deleted in ours))
// Hull-vs-hull contact search: clips each hull's silhouette edges against the other's planes, then picks
// the closest planes of both hulls and moves the matrices' translation rows apart by the penetration.
// The two point-transform loops are Criterion's inline-asm TransformPointsSSE expanded in place.
bool CollideHulls(CCollisionPair *pair)
{
    CHull *hullA = pair->hullA;
    CHull *hullB = pair->hullB;
    CVec4 *planesA = hullA->planes;
    CVec4 *vertsA = hullA->verts;
    CVec4 *planesB = hullB->planes;
    CVec4 *vertsB = hullB->verts;
    CMatrix *matA = &pair->matrixA;
    CMatrix *matB = &pair->matrixB;
    CMatrix *prevA = &pair->prevMatrixA;
    CMatrix *prevB = &pair->prevMatrixB;

    CMatrix relA;
    CMatrix relB;
    {
        CMatrix t = pair->matrixA * pair->prevMatrixB;
        relA = t;
    }
    {
        CMatrix t = pair->matrixB * pair->prevMatrixA;
        relB = t;
    }
    CVec4 c1;
    CVec4 c2;
    c1 = TransformPoint(*prevB, matA->row[3]);
    c2 = TransformPoint(*prevA, matB->row[3]);     // pair+0x150 (0x10AD2A lea eax,[esi+0x150]); was prevB's row 3 (mvploop88)

    // Raw aligned storage: CVec4's empty constructor would be called per element under inline_depth(0).
    __declspec(align(16)) float xvABuf[22 * 4];
    __declspec(align(16)) float xvBBuf[22 * 4];
    __declspec(align(16)) float edgesBuf[120 * 4];
    __declspec(align(16)) float clippedBuf[64 * 4];
    CVec4 *xvA = (CVec4 *)xvABuf;
    CVec4 *xvB = (CVec4 *)xvBBuf;
    CVec4 *edges = (CVec4 *)edgesBuf;
    CVec4 *clipped = (CVec4 *)clippedBuf;
    {
        const CMatrix *mA = &relA;
        CVec4 *dstA = xvA;
        int cntA = hullA->numVerts;
        TRANSFORM_POINTS_ASM(mA, dstA, vertsA, cntA, nextA)
    }
    {
        const CMatrix *mB = &relB;
        CVec4 *dstB = xvB;
        int cntB = hullB->numVerts;
        TRANSFORM_POINTS_ASM(mB, dstB, vertsB, cntB, nextB)
    }

    CVec4 axis;
    axis = c2;
    axis.Normalise();
    int count;
    HullEdgesOnPositiveSide(&axis, &count, edges, hullA, xvA);
    unsigned int n1 = ClipSegmentsToPlanes(edges, count, clipped, planesB, hullB->numPlanes);
    axis = c1;
    axis.Normalise();
    HullEdgesOnPositiveSide(&axis, &count, edges, hullB, xvB);
    unsigned int n2 = ClipSegmentsToPlanes(edges, count, clipped + n1, planesA, hullA->numPlanes);
    unsigned int total = n1 + n2;
    if (total <= 1)
        return false;
    if (n1)
        TransformPointsSSE(matB, clipped, clipped, n1);
    if (total - n1)
        TransformPointsSSE(matA, clipped + n1, clipped + n1, total - n1);

    CVec4 centre;
    HullPointsCentre(clipped, total, &centre);
    CVec4 r1;
    CVec4 r2;
    r1 = TransformPoint(*prevA, centre);
    r2 = TransformPoint(*prevB, centre);

    CVec4 tmpA;
    tmpA = r1;
    unsigned char planeA = FindClosestPlane(planesA, &tmpA, hullA->numPlanes);
    tmpA = planesA[planeA];
    CVec4 dirA;
    dirA = TransformDirection(*matA, tmpA);
    CVec4 tmpB;
    tmpB = r2;
    unsigned char planeB = FindClosestPlane(planesB, &tmpB, hullB->numPlanes);
    tmpB = planesB[planeB];
    dirA = Vec4Sub(dirA, TransformDirection(*matB, tmpB));
    float lenSq = LengthSq(dirA);
    if (lenSq < 2.3283064e-10f)
        return false;
    dirA.Normalise();
    pair->contactPoint = centre;
    pair->contactNormal = dirA;

    int iA;
    int iB;
    ClipRayToPlanes(&iA, &r1, &c2, hullA->numPlanes, planesA);
    ClipRayToPlanes(&iB, &r2, &c1, hullB->numPlanes, planesB);
    float dotA = r1.Dot(planesA[iA]);
    float dotB = r2.Dot(planesB[iB]);
    float depthA = hullA->planes[iA].w - dotA;
    float depthB = hullB->planes[iB].w - dotB;
    if (0.0f > depthA)
        depthA = 0.0f;
    if (0.0f > depthB)
        depthB = 0.0f;
    CVec4 moveA;
    CVec4 moveB;
    moveA = planesA[iA] * (0.0f - depthA);
    moveB = planesB[iB] * (0.0f - depthB);
    moveA = TransformDirection(*matA, moveA);
    CVec4 worldB;
    worldB = TransformDirection(*matB, moveB);
    matA->row[3] += moveA;
    matB->row[3] += worldB;     // the game adds to pair+0x150 (matrixB's row 3), which 0x1121F0 reads back (mvploop88; was prevB)
    pair->f1E4 = 1;
    return true;
}
// FUNCTION: 0x0010c220
// (esc244, ddc body: CONV_STACK_ASM on dst/src instead of CONV_STACK, an indexed i += 2 loop and dst[n++] stores;
// that gives the game's plane=ECX, count=EDX. Earlier: CONV_STACK homed plane in EAX, 160 in five decl orders.)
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

// The contact-generation state at g_contactScratch (0x005A62D0): the pair under test and its first hull (placeholder names).
struct CManifoldWork
{
    char            pad0000[0x1360];
    int             m_1360;             // +0x1360
    int             m_1364;             // +0x1364
    CCollisionPair *m_1368;             // +0x1368
    char            pad136C[4];
    CCollisionPair *m_pair;             // +0x1370
    char            pad1374[4];
    CHull          *m_hull;             // +0x1378
    char            pad137C[4];
    int             m_1380;             // +0x1380
    int             m_1384;             // +0x1384
};

// Hull B as the manifold builder walks it: 'count' faces of 0x40 bytes (three corners and the face plane), and the
// per-face info words at +8 (the same hull layout CHull describes for the vertex/plane view).
struct CFaceSet
{
    int              count;             // +0x00
    CVec4          (*faces)[4];         // +0x04
    unsigned short  *info;              // +0x08
};

// The fields of the pair 0x10B500 writes besides the ones CCollisionPair names.
struct CManifoldOut
{
    char    pad000[0xB0];
    CVec4   point;                      // +0xB0
    CVec4   normalLocal;                // +0xC0
    CVec4   push;                       // +0xD0
    unsigned short faceInfo;            // +0xE0
};

extern CVec4 g_hullBoundsInitMax;                                       // 0x0040A740 (-1000 x4)
extern CVec4 g_hullBoundsInitMin;                                       // 0x0040A750 (1000 x4)

// FUNCTION: 0x0010b500 (NONMATCHING frame 0x3f8 vs 0x3e8 and ~570 differing lines: the game keeps hullA/hullB/planes/xf-row pointers in different locals and slots, copies the 4-row matrix through rows at [ebp-0x150], and the min/max accumulators are initialised from 0x40A750/0x40A740 into [ebp-0x60/-0x50]; the semantics (face loop, clip, bounds, sums, push vector) are decoded from the pseudo-C but the tail (angle > 60 block, fixedAxis branch) is approximate; tried: set1 constants vs data globals, rep-movsd vs row copies of the matrix, clipped[0x40] vs [0x22] (frame), planes hoisted)
// Builds the contact manifold of a pair: walks the faces of hull B, clips each against hull A's planes and sums the
// clipped centres, face normals and penetration depths into the contact point, normal and push vector.
// pair and scratch on the stack, caller-pop; the frame is realigned by hand (ebx holds the entry esp).
bool BuildContactManifold(CCollisionPair *pair, CVec4 *scratch)
{
    CManifoldWork *w = (CManifoldWork *)scratch;
    CVec4 boundsMin;
    CVec4 boundsMax;
    boundsMin = g_hullBoundsInitMin;
    boundsMax = g_hullBoundsInitMax;
    CHull *hullA = pair->hullA;
    CVec4 *planesA = hullA->planes;
    w->m_1384 = -1;
    w->m_pair = pair;
    w->m_1360 = 0;
    w->m_1364 = 0;
    w->m_1380 = 0;
    w->m_hull = hullA;
    w->m_1368 = pair;
    CManifoldOut *out = (CManifoldOut *)pair;
    out->push.v = _mm_setzero_ps();
    CFaceSet *hullB = (CFaceSet *)w->m_1368->hullB;
    CMatrix xf;
    xf.row[0].v = w->m_pair->prevMatrixA.row[0].v;
    xf.row[1].v = w->m_pair->prevMatrixA.row[1].v;
    xf.row[2].v = w->m_pair->prevMatrixA.row[2].v;
    xf.row[3].v = w->m_pair->prevMatrixA.row[3].v;
    CVec4 sumPoint;
    CVec4 sumNormal;
    CVec4 sumPush;
    sumPoint.v = _mm_setzero_ps();
    sumNormal.v = _mm_setzero_ps();
    sumPush.v = _mm_setzero_ps();
    int used = 0;
    if (hullB->count > 0) {
        CVec4 corners[3];
        CVec4 clipped[0x22];
        int face = 0;
        do {
            CPlaneList list;
            list.count = hullA->numPlanes;
            list.planes = planesA;
            CVec4 (*f)[4] = &hullB->faces[face];
            const CMatrix *xfp = &xf;
            CVec4 *dstp = corners;
            const CVec4 *srcp = &(*f)[0];
            int cnt3 = 3;
            TRANSFORM_POINTS_ASM(xfp, dstp, srcp, cnt3, mfLoop);
            int n = ClipPolyToPlanes(clipped, corners, 3, &list, 0);
            if (n != 0) {
                CVec4 normal = TransformDirection(xf, (*f)[3]);
                CVec4 centre, mn, mx;
                HullPointsBounds(clipped, n, &centre, &mn, &mx);
                sumPoint = Vec4Add(sumPoint, centre);
                sumNormal = Vec4Add(sumNormal, normal);
                CVec4 away = -normal;
                int plane;
                float depth = ClipRayToHull(&plane, &away, w->m_hull, &centre);
                used++;
                CVec4 scaled = (*f)[3] * depth;
                sumPush = Vec4Add(sumPush, scaled);
                out->faceInfo = hullB->info[face];
                boundsMin = Vec4Min(boundsMin, mn);
                boundsMax = Vec4Max(boundsMax, mx);
            }
            face++;
        } while (face < hullB->count);
        if (used != 0) {
            float inv = 1.0f / (float)(unsigned int)used;
            sumPoint *= inv;
            sumNormal *= inv;
            CVec4 dir;
            float lenSq = sumNormal.x * sumNormal.x + sumNormal.y * sumNormal.y + sumNormal.z * sumNormal.z;
            if (lenSq >= 0.0225f) {
                pair->fixedAxis = false;
                sumNormal.Normalise();
                dir = TransformDirection(w->m_pair->matrixA, sumNormal);
                out->normalLocal = dir;
            } else {
                CVec4 axis = pair->axis;
                pair->fixedAxis = true;
                out->normalLocal = axis;
                sumNormal = axis;
                dir = TransformDirection(xf, sumNormal);
                int plane;
                // mvp_loop67: the ray starts at the mean contact point and the push is axis * depth * used
                // (0x10BA18..0x10BA4F; out->push below divides by used again).
                float depth = ClipRayToHull(&plane, &dir, w->m_hull, &sumPoint);
                sumPush = axis * (depth * (float)(unsigned int)used);
            }
            float push = Sqrt(sumPush.x * sumPush.x + sumPush.y * sumPush.y + sumPush.z * sumPush.z);
            if (push > 0.2f && LengthSq(sumNormal) >= 2.3283064e-10f) {
                CVec4 d2 = TransformDirection(w->m_pair->matrixA, sumNormal);
                float angle = AngleBetween(&d2, &sumPush);
                if (angle > 60.0f) {
                    float len = sumPush.Length();
                    // mvp_loop67: both are normalised in place, the sum is scaled by half the push length
                    // (0x10BB83..0x10BBDE).
                    CVec4 a = d2;
                    a.Normalise();
                    sumPush.Normalise();
                    sumPush = Vec4Add(sumPush, a);
                    if (!IsNearZero(sumPush)) {
                        sumPush.Normalise();
                        sumPush *= len * 0.5f;
                    }
                }
            }
            const CMatrix &m = w->m_pair->matrixA;
            out->point = TransformPoint(m, sumPoint);
            out->push = sumPush * inv;
            pair->matrixB.row[0] = boundsMin;
            pair->matrixB.row[1] = boundsMax;
            return true;
        }
    }
    pair->fixedAxis = false;
    return false;
}

// FUNCTION: 0x0010bcc0
// match_m27: `end = dir * 100; end += start` (compound add, start loaded before the splat) and the
// lerp step as `delta *= t` then `start + delta` (named vector scaled in place) give the game's XMM roles.
// Clips the ray start -> start + dir * 100 against the planes of `hull`, writing the index of the
// last plane it crosses to *plane and returning the distance travelled inside (min 0.005).
// hull in EDX, start in EDI, plane and dir on the stack.
float ClipRayToHull(int *plane, const CVec4 *dir, const CHull *hull, const CVec4 *start)
{
    float depth[39];
    *plane = -1;
    CVec4 end = *dir * g_k3A2928;
    end += *start;
    for (int i = 0; i < hull->numPlanes; i++) {
        const CVec4 &pl = hull->planes[i];
        float d = end.Dot(pl);
        depth[i] = d;
        if (d >= pl.w) {
            *plane = i;
            float ds = start->Dot(pl);
            if (ds >= pl.w)
                return 0.005f;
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
        return 0.005f;
    }
    CVec4 span = Vec4Sub(*start, end);
    float len = span.Length();
    if (len < 0.005f)
        len = 0.005f;
    return len;
}

// ---- p170_veh: 0x10C0D0 ----
// Two ping-pong buffers of 0x78 vertices each (0x005A53C0, 0x005A5B40).
extern CVec4 g_clipBuf[2][0x78];

// Componentwise |a| (the AbsVec helper of 0xFF090, expanded here).
// HAND-ASM: Criterion's inline asm; see AbsVec in net/C_vt_003AC6E8.cpp for the evidence.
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

// FUNCTION: 0x0010c0d0
// (esc244: matches once its callee ClipSegmentsByPlane takes plane=ECX/count=EDX; ddc's while loop and out[kept].)
// Clips the segment list `src` (count vertices) against the planes in turn, then copies the surviving
// vertices to `out`, dropping any within 1e-7 of one already kept. Returns how many were kept.
// src in EAX, count in EDX; out, planes and numPlanes on the stack (caller-pop).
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
            float e = 1e-7f;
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

// ---- p170_veh: 0x10BE70 ----
// FUNCTION: 0x0010be70
// match_m27: same two forms as ClipRayToHull 0x10BCC0 (`end = dir * 100; end += start`, `delta *= t`).
// ClipRayToHull's body over an explicit plane array: plane out in EDI, dir in ECX, start in ESI,
// numPlanes in DL, planes on the stack (caller-pop).
float ClipRayToPlanes(int *plane, const CVec4 *start, const CVec4 *dir, unsigned char numPlanes, const CVec4 *planes)
{
    CONV_STACK(planes);
    float depth[39];
    *plane = -1;
    CVec4 end = *dir * g_k3A2928;
    end += *start;
    for (int i = 0; i < numPlanes; i++) {
        const CVec4 &pl = planes[i];
        float d = end.Dot(pl);
        depth[i] = d;
        if (d >= pl.w) {
            *plane = i;
            float ds = start->Dot(pl);
            if (ds >= pl.w)
                return 0.005f;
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
        return 0.005f;
    }
    CVec4 span = Vec4Sub(*start, end);
    float len = span.Length();
    if (len < 0.005f)
        len = 0.005f;
    return len;
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
CVec4 g_contactScratch;                                  // 0x005a62d0
// ==== end datadefs ====
