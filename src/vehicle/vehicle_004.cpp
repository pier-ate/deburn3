// Hull-vs-hull contact generation helpers (config/tu_split.csv tu 372, 0x10A9D0-0x10C3B0).
#include "core/defs.h"
#include "core/conv.h"
#include "vehicle/collisionhull.h"

bool CollideHulls(CCollisionPair *pair);                                    // 0x0010AC20
void BuildContactManifold(CCollisionPair *pair, CVec4 *scratch);           // 0x0010B500
extern CVec4 g_contactScratch;                                              // 0x005A62D0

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

// FUNCTION: 0x0010b400  (NONMATCHING: orig initialises lo/hi with movaps xmm1,xmm0 (copy) and keeps lo at [esp+0x20]; ours stores xmm0 twice with lo at [esp+0x30]; tried: decl orders, ctor/.v/= init, hi=lo copy)
void HullPointsBounds(const CVec4 *pts, int count, CVec4 *centre, CVec4 *mn, CVec4 *mx)
{
    CONV_STACK(centre); CONV_STACK(mn); CONV_STACK(mx);
    CVec4 lo;
    CVec4 hi;
    lo.v = pts[0].v;
    hi.v = lo.v;
    for (int i = 1; i < count; i++) {
        lo = Vec4Min(lo, pts[i]);
        hi = Vec4Max(hi, pts[i]);
    }
    mn->v = lo.v;
    mx->v = hi.v;
    CVec4 sum = Vec4Add(lo, hi);
    *centre = sum;
    *centre = sum * 0.5f;
}

// FUNCTION: 0x0010b210  (NONMATCHING: orig keeps axis in EAX and runs the depth loop as a do-while with a pointer-walked, memory-spilled counter; ours puts axis in EDX or on the stack; tried: index loop, pointer loop, param orders)
void HullEdgesOnPositiveSide(const CVec4 *axis, int *count, CVec4 *out, const CHull *hull, const CVec4 *xv)
{
    CONV_STACK(out); CONV_STACK(hull); CONV_STACK(xv);
    float depth[25];
    for (int i = 0; i < hull->numVerts; i++)
        depth[i] = axis->Dot(hull->verts[i]);
    *count = 0;
    for (unsigned char e = 0; e < hull->numEdges; e++) {
        unsigned short edge = hull->edges[e];
        unsigned char a = (unsigned char)(edge & 0xff);
        unsigned char b = (unsigned char)(edge >> 8);
        if (depth[a] >= 0.0f && depth[b] >= 0.0f) {
            out[(*count)++] = xv[a];
            out[(*count)++] = xv[b];
        }
    }
}

// FUNCTION: 0x0010c000  (NONMATCHING: identical code but the game's frame is 8 bytes (dot result and fabs temp share a slot), ours 12; tried: loop shapes)
// The plane of `planes` that `pos` lies closest to. planes in EDX, pos in ESI, count on the stack.
unsigned char FindClosestPlane(const CVec4 *planes, const CVec4 *pos, unsigned char count)
{
    float best = Abs(planes[0].Dot(*pos) - planes[0].w);
    unsigned char closest = 0;
    for (unsigned char i = 1; i < count; i++) {
        float d = Abs(planes[i].Dot(*pos) - planes[i].w);
        if (d < best) {
            closest = i;
            best = d;
        }
    }
    return closest;
}

// FUNCTION: 0x0010a9d0  (NONMATCHING: body identical but the game has an aligned frame (and esp,-16; sub esp,0xc); ours is frameless; not found what local causes it)
bool SetupPair(CCollisionPair *pair, bool flag, CCollisionBody *a, CCollisionBody *b)
{
    CONV_STACK(pair); CONV_STACK(flag);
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

// FUNCTION: 0x0010c220  (NONMATCHING: body matches; the game takes plane in ECX and count in EDX (EAX is taken by the result at entry) with the plane vector held in XMM3; ours homes plane in EAX then copies it; tried: CONV_STACK on dst/src, local plane copy)
int ClipSegmentsByPlane(const CVec4 *plane, int count, CVec4 *dst, const CVec4 *src)
{
    CONV_STACK(dst); CONV_STACK(src);
    int n = 0;
    if (count == 0)
        return n;
    CVec4 pl;
    pl.v = plane->v;
    float w = plane->w;
    for (unsigned int k = ((unsigned int)count - 1 >> 1) + 1; k; k--) {
        CVec4 a = src[0];
        CVec4 b = src[1];
        float da = pl.Dot(a);
        float db = pl.Dot(b);
        int insideA = da > w ? 0 : 1;
        int insideB = db > w ? 0 : 1;
        if (insideA != insideB) {
            float t = (w - da) / (db - da);
            *dst = Lerp(a, b, t);
            n++;
            dst++;
        }
        if (insideA == 1) {
            *dst = a;
            n++;
            dst++;
        }
        if (insideB == 1) {
            *dst = b;
            n++;
            dst++;
        }
        src += 2;
    }
    return n;
}

// FUNCTION: 0x0010bcc0  (NONMATCHING: same instruction mix, frame now equal (depth[39]), but SSE register assignment/scheduling differs (xmm0/xmm1 roles in the dot products); tried: temps vs inline Vec4 expressions, Lerp helper)
// Clips the ray start -> start + dir * 100 against the planes of `hull`, writing the index of the
// last plane it crosses to *plane and returning the distance travelled inside (min 0.005).
// hull in EDX, start in EDI, plane and dir on the stack.
float ClipRayToHull(int *plane, const CVec4 *dir, const CHull *hull, const CVec4 *start)
{
    float depth[39];
    *plane = -1;
    CVec4 end = Vec4Add(*dir * 100.0f, *start);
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
                end = Vec4Add(*start, delta * t);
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

// FUNCTION: 0x0010c0d0 (NONMATCHING register homes only: ours calls ClipSegmentsByPlane with plane in EAX/count in ECX (that callee is itself NONMATCHING; the game passes plane ECX, count EDX and keeps count in EDX), so n/numPlanes/loop counters land in other registers; body shape (ping-pong, dedupe loop, AbsOfV asm) agrees; tried: int vs unsigned n)
// Clips the segment list `src` (count vertices) against the planes in turn, then copies the surviving
// vertices to `out`, dropping any within 1e-7 of one already kept. Returns how many were kept.
// src in EAX, count in EDX; out, planes and numPlanes on the stack (caller-pop).
int ClipSegmentsToPlanes(const CVec4 *src, int count, CVec4 *out, const CVec4 *planes, unsigned int numPlanes)
{
    unsigned int n = ClipSegmentsByPlane(planes, count, g_clipBuf[0], src);
    int cur = 0;
    for (unsigned char i = 1; i < numPlanes && n > 1; i++) {
        n = ClipSegmentsByPlane(&planes[i], n, g_clipBuf[1 - cur], g_clipBuf[cur]);
        cur = 1 - cur;
    }
    unsigned int kept = 0;
    CVec4 *dst = out;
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
            *dst = *p;
            kept++;
            dst++;
        }
    }
    return kept;
}

// ---- p170_veh: 0x10BE70 ----
// FUNCTION: 0x0010be70 (NONMATCHING only SSE register roles, same as ClipRayToHull 0x10BCC0: the game loads `start` into XMM1 before the splat and holds end in XMM3, ours loads it into XMM0 after; instruction mix and frame (0xCC) agree; tried: diff local, intrinsic form with start hoisted; permuter candidate)
// ClipRayToHull's body over an explicit plane array: plane out in EDI, dir in ECX, start in ESI,
// numPlanes in DL, planes on the stack (caller-pop).
float ClipRayToPlanes(int *plane, const CVec4 *dir, const CVec4 *start, unsigned char numPlanes, const CVec4 *planes)
{
    CONV_STACK(planes);
    float depth[39];
    *plane = -1;
    CVec4 end = Vec4Add(*dir * 100.0f, *start);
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
                end = Vec4Add(*start, delta * t);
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
