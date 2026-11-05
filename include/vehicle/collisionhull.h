// Convex collision hulls and the hull-vs-hull contact generator (vehicle_004, 0x10A9D0-0x10C3B0).
// Placeholder names: the hull layout is the one the debug drawers also read (assets/skeldebug.h's
// CSkeleton, vehicle/debugdisplay.h's CDebugHull).
#ifndef VEHICLE_COLLISIONHULL_H
#define VEHICLE_COLLISIONHULL_H

#include "core/vec4.h"
#include "core/matrix.h"

struct CHull
{
    int             pad00;
    CVec4          *planes;             // +0x04 numPlanes planes: xyz = normal, w = distance
    CVec4          *verts;              // +0x08 numVerts vertices
    unsigned short *edges;              // +0x0C numEdges edges: low byte = vertex a, high byte = vertex b
    char            pad10[0x18 - 0x10];
    unsigned char   numVerts;           // +0x18
    unsigned char   numPlanes;          // +0x19
    unsigned char   numEdges;           // +0x1A
    // p255_veh: 0x00156510 (assets/hull.h declares the full box builder on its own view of this struct)
    void MakeBox(const struct CHullVec &mn, const struct CHullVec &mx);
};

// A rigid body as the contact generator sees it (placeholder; only the fields it reads).
struct CCollisionBody
{
    char           pad000[0x70];
    CMatrix        prevMatrix;          // +0x070 (second matrix copied into the pair)
    char           pad0B0[0x140 - 0xB0];
    CVec4          axis;                // +0x140 contact axis when `fixedAxis` is set
    char           pad150[0x1D0 - 0x150];
    char           shapeData[0x30];     // +0x1D0 (the pair keeps its address)
    void          *shape;               // +0x200
    CMatrix       *matrix;              // +0x204 world matrix
    CHull         *hull;                // +0x208
    char           pad20C[0x214 - 0x20C];
    bool           fixedAxis;           // +0x214
};

// The two hulls under test plus their matrices, filled by SetupPair/SetupPairFromBody (0x1E8 bytes
// at least).
struct CCollisionPair
{
    CHull         *hullA;               // +0x000
    char           pad004[0x30 - 0x04];
    CMatrix        matrixA;             // +0x030
    CMatrix        prevMatrixA;         // +0x070
    char           pad0B0[0xF0 - 0xB0];
    CHull         *hullB;               // +0x0F0
    void          *dataB;               // +0x0F4
    char           pad0F8[0x100 - 0xF8];
    CVec4          axis;                // +0x100
    char           pad110[0x111 - 0x110];
    bool           fixedAxis;           // +0x111
    char           pad112[0x120 - 0x112];
    CMatrix        matrixB;             // +0x120
    CMatrix        prevMatrixB;         // +0x160
    char           pad1A0[0x1E0 - 0x1A0];
    int            flag;                // +0x1E0
    int            f1E4;                // +0x1E4 set to 1 once a contact was found
    char           pad1E8[0x1F0 - 0x1E8];
    CVec4          contactNormal;       // +0x1F0 (written by CollideHulls 0x10AC20)
    CVec4          contactPoint;        // +0x200
};

// Clips a list of line segments (consecutive vertex pairs) against a plane, keeping the part with
// dot(plane.xyz, p) <= plane.w. 0x0010C220: plane in ECX, vertex count in EDX, dst and src on the
// stack (caller-pop). Returns the number of vertices written.
// 0x10C220: plane=ECX, count=EDX, dst/src on the stack (caller-pop). esc224: declared with the register
// params after the stack ones; the caller ClipSegmentsToPlanes 0x10C0D0 113 -> 59 (orders with count or
// plane after dst/src all 59; (plane, count, dst, src) and (count, plane, dst, src) 113). The callee
// itself still takes plane=EAX/count=ECX (its n=0 result is not yet in EAX at entry): 160 either way.
int ClipSegmentsByPlane(CVec4 *dst, const CVec4 *src, const CVec4 *plane, int count);

// 0x0010C0D0: src in EAX, count in EDX, out, planes and numPlanes on the stack (caller-pop). Returns the number kept.
int ClipSegmentsToPlanes(const CVec4 *src, int count, CVec4 *out, const CVec4 *planes, unsigned int numPlanes);

// 0x0010BE70: plane out in EDI, dir in ECX, start in ESI, numPlanes in DL, planes on the stack (caller-pop).
float ClipRayToPlanes(int *plane, const CVec4 *start, const CVec4 *dir, unsigned char numPlanes, const CVec4 *planes);

// 0x0010BCC0: hull in EDX, start in EDI, plane index out and direction on the stack (caller-pop).
float ClipRayToHull(int *plane, const CVec4 *dir, const CHull *hull, const CVec4 *start);

// Squared distance below which two bodies at the same place don't generate contacts (0.0009).
// 0x0010ABC0: pair in EAX. Returns whether contact generation (0x0010AC20) ran and found a contact.
bool GenerateContacts(CCollisionPair *pair);
// 0x0010A9D0: pair and flag on the stack, body A in EDX, body B in ECX.
bool SetupPair(CCollisionPair *pair, bool flag, CCollisionBody *a, CCollisionBody *b);
// 0x0010AAD0: pair in EAX, body in ECX. Returns BuildContactManifold's hit flag (AL; 0x109EA0 stores it
// at car +0x212, esc466).
bool SetupPairFromBody(CCollisionPair *pair, CCollisionBody *body);

// Appends the edges of `hull` whose endpoints both lie on the positive side of `axis` (using the
// transformed vertices `xv`) to `out` (0x0010B210: axis in EAX, count in ESI, 3 stack arguments).
void HullEdgesOnPositiveSide(const CVec4 *axis, int *count, CVec4 *out, const CHull *hull, const CVec4 *xv);

// The plane of `planes` that `pos` is closest to (0x0010C000: planes in EDX, pos in ESI, count on the stack).
unsigned char FindClosestPlane(const CVec4 *planes, const CVec4 *pos, unsigned char count);

// Squared distance below which two bodies at the same place don't generate contacts (0.0009).
// Bounds-centre of `count` points (0x0010B310: points in EAX, count in ECX, result on the stack).
void HullPointsCentre(const CVec4 *pts, int count, CVec4 *centre);
// Min, max and centre of `count` points (0x0010B400: points in EAX, count in ECX, 3 outputs on the stack).
void HullPointsBounds(const CVec4 *pts, int count, CVec4 *centre, CVec4 *mn, CVec4 *mx);

// Componentwise min/max in inline asm; the operand addresses are spilled and reloaded into ESI/EDI
// (the same shape as core/vec4.h's Lerp), and the result goes through a stack slot.
inline CVec4 Vec4Min(const CVec4 &a, const CVec4 &b)
{
#if defined(_M_IX86)
    const CVec4 *pb = &b;
    const CVec4 *pa = &a;
    CVec4 r;
    __asm
    {
        mov     esi, pa
        mov     edi, pb
        movaps  xmm0, [esi]
        minps   xmm0, [edi]
        movaps  r, xmm0
    }
    return r;
#else
    CVec4 r;
    r.v = _mm_min_ps(a.v, b.v);
    return r;
#endif
}

inline CVec4 Vec4Max(const CVec4 &a, const CVec4 &b)
{
#if defined(_M_IX86)
    const CVec4 *pb = &b;
    const CVec4 *pa = &a;
    CVec4 r;
    __asm
    {
        mov     esi, pa
        mov     edi, pb
        movaps  xmm0, [esi]
        maxps   xmm0, [edi]
        movaps  r, xmm0
    }
    return r;
#else
    CVec4 r;
    r.v = _mm_max_ps(a.v, b.v);
    return r;
#endif
}

#endif
