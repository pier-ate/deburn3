// Hull-vs-hull contact generation helpers (config/tu_split.csv tu 372, 0x10A9D0-0x10C3B0).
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
#include "cg1/math_001.h"
#include "core/maths.h"

// The file's own constants, in the game's order (row 367 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krMinNormalSq = 0.0225f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants367(float r) { return r * krClipEpsilon; }

void TransformPointsSSE(const CMatrix *m, CVec4 *dst, const CVec4 *src, int count);   // 0x00038C00 (render_008)

#if defined(_M_IX86)
// HAND-ASM: Criterion's SSE point transform (render_008's TransformPointsSSE 0x38C00 body) written inline
// in CollideHulls: it names locals, which is what puts the function's pointers in an EBP frame.
// (w62a: core/matrix.h's TransformPointsInline in its place, plain or through a __forceinline wrapper, scores
// CollideHulls 0x10AC20 414 -> 855: the asm has to sit in the function body itself.)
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
#include "core/anglebetween.h"      // AngleBetween 0x000FF160 (a header inline, COMDAT; esc229)
extern CVec4 g_contactScratch[0x139];                                       // 0x005A62D0 (a CManifoldWork)

#include "core/vec4init.h"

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
bool SetupPairFromBody(CCollisionPair *pair, CCollisionBody *body)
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
    return BuildContactManifold(pair, g_contactScratch);
}

// FUNCTION: 0x0010abc0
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

// h9v 257 -> 186: the previous matrices and both row 3s read through `pair` (no pointer locals), `total` counts first and
// n1 is a copy of it, the contact centre in hull A's space goes back into `axis` (one slot, [ebp-0x40] in the game).
// Left: frame 0x1008 vs 0xff8; the game also stores each hull's first dword to a slot it never reads. A struct copy of
// the hull's head keeps the struct in memory (215-299).
// i1v 132 -> 115: both plane indices named (nearA, nearB) and hull B's count read in the call; either index alone is worse
// (156 / 128). Loading the hulls' first dword into pinned locals changes nothing (the loads are deleted).
// i7v 213 -> 48 (425 -> 426 insns, the game's frame): TransformPointsSSE as a COMDAT in the driver (213 -> 115: the caller spills across
// it; needs `extern inline` in render_008.cpp for the link), the two unused first dwords read into volatile locals (in this
// order), matB formed after the first product, the first world direction in a vector of its own. Left: stack slots only (the
// unused pair + planesB, vertsB against planesA, tmpA / tmpB / centre) and one `lea esi` a row early. Tried there without
// effect: about 1,700 builds of declaration order, names, scopes, copy-init, operand forms.
// m8v (36 unchanged, 40 forms): `tmpB = pair->hullB->planes[nearB]` puts the planesB / vertsB+iA / iB slots right but adds a reload (38);
// `matB->row[3]` at both places puts the matB / heads pair right (53); tmpA / tmpB split 62-137, one head variable 116.
// FUNCTION: 0x0010ac20 (MATCH, m11v 36 -> 0: a variable with two jobs split (`axis` / `posA`, they share one slot anyway) and tmpB at function
// scope, both at once. History: m5v unchanged, 24 forms:declaration order of the hull pointers, vectors and head
// words does not move a slot (36), pointer copies for the transform loops 126-213, tmpA in a block 96. i8p 48 -> 36: callees without pins, tmpB in a block of its own; only stack slots differ. 213 with the real TransformPointsSSE in the driver (i5v), the same as in the whole-program link;
// the 115 below was measured against a stand-in. Climbed from 213 for 1,800 s: 200 at best, noise edits, not kept; h10v 186 -> 132: the first world direction is named, matrix A has no pointer local; older: h7v 414 -> 257: declaration order of the hull / matrix pointers (vertsA, prevA, planesB, vertsB, matB, matA, planesA, prevB), of the point buffers and of the asm operands (count, dst, matrix), both products through the matrix pointers, tmpA / tmpB in blocks of their own with the plane index not named, `> 0` tests. Left: stack slots and register homes; about 740 climb builds. Older: structure and ops agree (4 asm-named locals, out-of-line CMatrix*, TransformPoint, Normalise, ClipSegmentsToPlanes, 2x TransformPointsSSE, ClipRayToPlanes x2) but our frame is 0xfd8 vs 0xff8, the hull/matrix pointer locals are loaded in a different order and CMatrix products land directly in relA/relB where the game builds a temp at [ebp-0x130] and copies it with 4 movaps; tried: inline_depth(0) (calls CVec4 ctor/operator= out of line, wrong), copy-init vs assign for matrices, raw float buffers for the arrays, asm loops as __forceinline helper (not inlined) vs in-body asm; esc444 487 -> 473: each product through a block-scoped named `CMatrix t = a * b; relA = t;` gives the game's temp + 4-movaps copy (plain `relA = a * b` assignment 488, same with `{}`); but the frame is now 0x1018 (+__chkstk) vs the game's 0xff8: every array sits 0x20 lower, so two more CVec4 locals than the game somewhere in the small-local area (game uses -0x10..-0x1b0); the game also loads both hulls' +0x00 (tris) into a dead slot [ebp-0x2c] (unused `int trisA = hullA->pad00` locals are deleted in ours); w22c: tmpA/tmpB are real in the game (copies at [ebp-0x70]/[ebp-0xa0] before FindClosestPlane, then the plane copy; passing &r1/&r2 and the plane directly gives frame 0xfe8 = 0x10 short, score unchanged 473), so the 0x20 excess is not there; the game's arrays are edges -0xff0, clipped -0x870, xvA -0x470, xvB -0x310, ours sit 0x20 lower)
// w49c: 473 -> 414: the hull pointers are no longer locals (`pair->hullA->numPlanes` at each use; the game keeps only
// the planes/verts pointers in slots, loads verts before planes for hull A: 427 insns vs 426). Left: frame 0x1018 vs
// 0xff8 = 3 compiler temps (row 3 of A, row 3 of B, prevB: ours -0x94/-0x64/-0x44) sit in the vector area where the
// game has one (-0x74) and keeps the other two in its scalar area (-0x2c, -0x30; the dead pad00 stores share -0x2c).
// Tried: named `CVec4 *posA = &matA->row[3]` locals (422, same frame).
// w59b (414 unchanged): the large arrays sit 0x20 lower in ours (edges -0x1010 vs the game's -0xff0, xvA -0x490 vs -0x470, xvB
// -0x330 vs -0x310, clipped -0x890 vs -0x870); the game's small area holds the pointers hullA/hullB tris/planes/verts
// (-0x2c dead pad00 shared with the later row pointers, -0x18/-0xc/-0x1c/-0x14), and its row-3 pointer temps
// pair+0x160 -> [ebp-4], pair+0x150 -> [ebp-0x2c] (shared slot), pair+0x60 -> [ebp-0x74] (the only one in the vector
// area), where ours has -0x44/-0x64/-0x94 all three. Not tried again: named row pointers (422, w49c).
// Hull-vs-hull contact search: clips each hull's silhouette edges against the other's planes, then picks
// the closest planes of both hulls and moves the matrices' translation rows apart by the penetration.
// The two point-transform loops are Criterion's inline-asm TransformPointsSSE expanded in place.
bool CollideHulls(CCollisionPair *pair)
{
    CVec4 *vertsA = pair->hullA->verts;
    CVec4 *planesA = pair->hullA->planes;
    MATCH_VOLATILE int headA = pair->hullA->pad00;   // read and stored, never used (0x10AC57 / 0x10AC70)
    CVec4 *vertsB = pair->hullB->verts;
    CVec4 *planesB = pair->hullB->planes;
    MATCH_VOLATILE int headB = pair->hullB->pad00;
    CMatrix relA;
    CMatrix relB;
    {
        CMatrix t = pair->matrixA * pair->prevMatrixB;
        relA = t;
    }
    CMatrix *matB = &pair->matrixB;
    {
        CMatrix t = *matB * pair->prevMatrixA;
        relB = t;
    }
    CVec4 c1;
    CVec4 c2;
    c1 = TransformPoint(pair->prevMatrixB, pair->matrixA.row[3]);
    c2 = TransformPoint(pair->prevMatrixA, pair->matrixB.row[3]);     // pair+0x150 (0x10AD2A lea eax,[esi+0x150]); was prevB's row 3 (mvploop88)

    // Raw aligned storage: CVec4's empty constructor would be called per element under inline_depth(0).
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
    CVec4 axis;                 // the silhouette direction
    axis = c2;
    axis.Normalise();
    HullEdgesOnPositiveSide(&count, &axis, edges, pair->hullA, xvA);
    unsigned int total = ClipSegmentsToPlanes(edges, count, clipped, planesB, pair->hullB->numPlanes);
    axis = c1;
    axis.Normalise();
    HullEdgesOnPositiveSide(&count, &axis, edges, pair->hullB, xvB);
    unsigned int n1 = total;
    total += ClipSegmentsToPlanes(edges, count, clipped + n1, planesA, pair->hullA->numPlanes);
    if (total <= 1)
        return false;
    if (n1 > 0)
        TransformPointsSSE(matB, clipped, clipped, n1);
    if (total - n1 > 0)
        TransformPointsSSE(&pair->matrixA, clipped + n1, clipped + n1, total - n1);

    CVec4 centre;
    HullPointsCentre(&centre, clipped, total);
    CVec4 posA;                 // the contact centre in each hull's space
    posA = TransformPoint(pair->prevMatrixA, centre);
    CVec4 posB;
    posB = TransformPoint(pair->prevMatrixB, centre);

    CVec4 tmpA;
    CVec4 tmpB;
    CVec4 dirA;
    CVec4 worldDirA;
    tmpA = posA;
    int nearA = FindClosestPlane(planesA, &tmpA, pair->hullA->numPlanes);
    tmpA = planesA[nearA];
    worldDirA = TransformDirection(pair->matrixA, tmpA);
    tmpB = posB;
    int nearB = FindClosestPlane(planesB, &tmpB, pair->hullB->numPlanes);
    tmpB = planesB[nearB];
    dirA = Vec4Sub(worldDirA, TransformDirection(*matB, tmpB));
    float lenSq = LengthSq(dirA);
    if (lenSq < 2.3283064e-10f)
        return false;
    dirA.Normalise();
    pair->contactPoint = centre;
    pair->contactNormal = dirA;

    int iB;
    int iA;
    ClipRayToPlanes(&iA, &posA, &c2, pair->hullA->numPlanes, planesA);
    ClipRayToPlanes(&iB, &posB, &c1, pair->hullB->numPlanes, planesB);
    float dotA = posA.Dot(planesA[iA]);
    float dotB = posB.Dot(planesB[iB]);
    float depthA = pair->hullA->planes[iA].w - dotA;
    float depthB = pair->hullB->planes[iB].w - dotB;
    if (0.0f > depthA)
        depthA = 0.0f;
    if (0.0f > depthB)
        depthB = 0.0f;
    CVec4 moveA = planesA[iA] * (0.0f - depthA);
    CVec4 moveB = planesB[iB] * (0.0f - depthB);
    moveA = TransformDirection(pair->matrixA, moveA);
    CVec4 worldB;
    worldB = TransformDirection(*matB, moveB);
    pair->matrixA.row[3] += moveA;
    pair->matrixB.row[3] += worldB;   // the game adds to pair+0x150 (matrixB's row 3), which 0x1121F0 reads back (mvploop88; was prevB)
    pair->f1E4 = 1;
    return true;
}

// FUNCTION: 0x0010b210
// depth[] is 22 floats: the game's frame is sub esp,0x68 (depth at frame+0x10..+0x68); 25 floats gave 0x78 (match_m28).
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
// i8p: outputs first, no pins. CONV_STACK(centre) made BuildContactManifold's vectors escape (0x10B500 112 -> 6).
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
typedef char CheckSize_CManifoldWork[sizeof(CManifoldWork) <= sizeof(g_contactScratch) ? 1 : -1];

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
struct SFaceInfo { unsigned short word; };      // a face's surface word, as CSurfaceId (vehicle/vtcar.h)

// dst[i] = src[i].xyz * m without the translation, the direction form of matrix.h's TransformPointsInline (rows in
// XMM4-XMM6, `dec ecx; jnz` loop): inlined once in 0x10B500 (0x10B998, count 1).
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

// esc468: the game calls CVec4::operator*= (0x115C0) out of line for the last scale of 0x10B500 only; the helper
// is compiled with inline_depth(0) so its own call stays a call while the helper itself inlines.
#pragma inline_depth(0)
static __forceinline void ScaleOutOfLine(CVec4 &v, float s)
{
    v *= s;
}
#pragma inline_depth()
extern SVec4Init g_hullBoundsInitMaxData;  // 0x0040A740 (-1000 x4)
#define g_hullBoundsInitMax ((CVec4 &)g_hullBoundsInitMaxData)
extern SVec4Init g_hullBoundsInitMinData;  // 0x0040A750 (1000 x4)
#define g_hullBoundsInitMin ((CVec4 &)g_hullBoundsInitMinData)

// FUNCTION: 0x0010b500
// i8p 114 -> MATCH: the face word in a one-member struct (97), the push direction apart from the ray (`dir`, `d2`), HullPointsBounds
// without pins and with its outputs first (6), ClipPolyToPlanes (src, dst, ..) (4), the bounds named cmin / cmax (0).
// Older notes: (114; h10v 119 -> 114: `used` cleared between the sums; older: h7v 417 -> 125: the plane list is an array of 4 (0x20 bytes: a large object, which gives the game's frame 0x3e8), hull A's planes read once before the scratch stores, no count local, one d2 for the ray and the push direction, most vectors declared at function level. Left: stack slots only (one lea pair and two moved rows apart). Older: esc463 874 -> 456: rewritten from the game's disassembly as its vector code (TransformPointsInline with literal 3, matrix.h asm TransformDirection/TransformPoint, operator- asm, Vec4Min/Vec4Max asm, operator+=/*= by value, a count-1 TransformDirectionsInline for the fixed axis, `unsigned n > 0` = jbe, `!(LengthSq < K)` = ja, `d2 = TransformDirection(..)` assigned, info kept in a local and stored at the end, used==0 sharing the count<=0 tail) and the real ClipPolyToPlanes/ClipPolyPlane bodies linked (harness vehicle_004.clip.cpp; the stand-in had src in ECX); left: frame 0x3c8 vs 0x3e8 (the game gives each inlined asm result its own slot: TD r -0x190, neg r -0x180, min r -0x160, max r -0x100), ours hoists `list.planes = planesA` out of the loop (the game stores it from [ebp-0x104] every iteration; list at function scope: same), the last `sumPush *= len*0.5f` is inlined in ours, a call to 0x115C0 in the game (tsweep: T56 best, 40/48/64/80 all worse); behaviour of the old draft checked: same; best score 456; esc468 456 -> 439: the last scale goes through ScaleOutOfLine, a forceinline helper compiled under inline_depth(0), so operator*= is called (0x115C0, eax = return slot, ecx = sumPush) as the game; tried: `d2.v = TD(..).v` (439, frame 0x3b8 either way: ours now 0x30 SMALLER than the game's 0x3e8, the game keeps TD's temp -0xF0 apart from d2 -0x100), aggregate-initialised list (439, planes still hoisted))
// w18a: re-examined at 439 (478 insns vs the game's 482), no change kept: the rows left are the 0x30 frame gap
// (-0x3e8 vs -0x3b8) and the per-iteration `list.planes` store; the frame temporaries' slot numbers all shift with it.
// w49c: 439 -> 423: `list.planes = pair->hullA->planes;` per face (a hoisted `planesA` local made ours store the
// planes once before the loop; the game stores both list fields every face, from a spilled [ebp-0x104] copy of the
// planes pointer, and places `list` at -0x1e0 right above `clipped`; ours puts it at -0xfc). Left: frame 0x3b8 vs
// 0x3e8 and every slot after it. `T x; x = TransformDirection()` / `away = -normal` (declare, then assign): no change.
// w59b: 423 -> 417: `list` as `__declspec(align(16)) CPlaneList` (frame 0x3b8 -> 0x3c8, corners at -0x1c0 as the game). The
// game's list sits in the large-object area at -0x1e0 between `clipped` (-0x3e0) and corners (-0x1c0), a 0x20-byte slot;
// ours keeps the 8-byte struct in the small area (-0x110). A 32-byte padded struct (`CPlaneList` + a CVec4 member) puts it
// there (frame 0x3d8) but scores 422: the game's remaining 0x10 is one more vector slot in the small area (it has
// -0x100/-0xf0/-0xe0/-0xd0/-0xc0 where ours has -0xf0/-0xe0/-0xd0/-0xb0). Not found: what makes the game's list a large object.
// Builds the contact manifold of a pair: walks the faces of hull B, clips each against hull A's planes and sums the
// clipped centres, face normals and penetration depths into the contact point, normal and push vector.
// pair and scratch on the stack, caller-pop; the frame is realigned by hand (ebx holds the entry esp).
bool BuildContactManifold(CCollisionPair *pair, CVec4 *scratch)
{
    CVec4 boundsMin;
    CVec4 away;
    CVec4 boundsMax;
    CVec4 cmax;                     // the clipped polygon's bounds; the names decide a tie between two slots
    CVec4 sumNormal;
    CVec4 d2;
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
    w->m_1368 = pair;
    ((CManifoldOut *)pair)->push.v = _mm_setzero_ps();
    CFaceSet *hullB = (CFaceSet *)w->m_1368->hullB;
    xf = w->m_pair->prevMatrixA;
    sumPoint.v = _mm_setzero_ps();
    unsigned int used = 0;
    sumPush.v = _mm_setzero_ps();
    sumNormal.v = _mm_setzero_ps();
    SFaceInfo k;                    // a one-member struct: a plain unsigned short lands in another slot
    int plane;
    for (int face = 0; face < hullB->count; face++) {
        CVec4 clipped[0x20];
        CPlaneList list[4];         // only [0] is filled; the game's frame has 0x20 bytes for it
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
            k.word = hullB->info[face];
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
        // mvp_loop67: the ray starts at the mean contact point and the push is axis * depth * used
        // (0x10BA18..0x10BA4F; the push below divides by used again).
        sumNormal = pair->axis;
        TransformDirectionsInline(&xf, &d2, &sumNormal, 1);
        pair->fixedAxis = true;
        ((CManifoldOut *)w->m_pair)->normalLocal = sumNormal;
        float depth = ClipRayToHull(&plane, &d2, w->m_hull, &sumPoint);
        sumPush = sumNormal * depth * (float)used;
    } else {
        pair->fixedAxis = false;
        sumNormal.Normalise();
        ((CManifoldOut *)w->m_pair)->normalLocal = TransformDirection(w->m_pair->matrixA, sumNormal);
    }
    if (sumPush.Length() > 0.2f && !(LengthSq(sumNormal) < kVec4ZeroLenSq)) {
        dir = TransformDirection(w->m_pair->matrixA, sumNormal);
        if (AngleBetween(&sumPush, &dir) > 60.0f) {
            float len = sumPush.Length();
            // mvp_loop67: both are normalised in place, the sum is scaled by half the push length
            // (0x10BB83..0x10BBDE).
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
    ((CManifoldOut *)w->m_pair)->faceInfo = k.word;
    ((CManifoldOut *)w->m_pair)->push = sumPush * inv;
    pair->matrixB.row[0] = boundsMin;
    pair->matrixB.row[1] = boundsMax;
    return true;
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
int ClipSegmentsByPlane(CVec4 *dst, const CVec4 *src, const CVec4 *plane, int count);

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

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
CVec4 g_contactScratch[0x139];                           // 0x005A62D0 (q34x: a CManifoldWork, 0x1390 bytes up to the next object; it was one vector, and the manifold wrote over 5 KB behind it)
// ==== end datadefs ====

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/vec4init.h"
SVec4Init g_hullBoundsInitMaxData(-1000.0f, -1000.0f, -1000.0f, 0.0f); // 0x0040A740
SVec4Init g_hullBoundsInitMinData(1000.0f, 1000.0f, 1000.0f, 0.0f); // 0x0040A750
CVec4 g_clipBuf[2][0x78];                                // 0x005A53C0
// ==== end of data ====
