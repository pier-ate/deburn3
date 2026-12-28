// Collision geometry: boxes, clipping of polygons, and spheres, boxes and segments against triangle meshes
// (src/cg1/math/intersection.cpp).
#ifndef CG1_INTERSECTION_H
#define CG1_INTERSECTION_H

#include "core/vec4.h"
#include "cg1/frustum.h"
#include "score/scoregate.h"          // CMoveSegment

// A box given by three edge vectors and an origin (a parallelepiped).
struct CBoxBasis
{
    CVec4 edge[3];                      // +0x00, +0x10, +0x20
    CVec4 origin;                       // +0x30
};

// The eight corners of such a box.
struct CBoxCorners
{
    CVec4 corner[8];
    void Build(const CBoxBasis *box);   // 0x001B0EA0 (this=ECX, box on the stack, ret 4)
};

// 0x001B0FE0 (a=EAX, b=ECX, c on the stack, return slot ESI): unit normal of the triangle abc.
CVec4 TriangleNormal(const CVec4 *a, const CVec4 *b, const CVec4 *c);

// An axis-aligned box. The clipper takes the slab bounds (lo, hi) = (b, a) per axis, so +0x10 is
// the lower bound and +0x00 the upper one.
struct CAabb
{
    CVec4 a;                            // +0x00
    CVec4 b;                            // +0x10
};

// The surfaces that cars can touch in one section of the track: a kd-tree of small triangle meshes. It is loaded and thrown
// away with the section. In the file the pointers are offsets from the start of this head; Fixup runs once after loading.
struct CCollMesh
{
    CAabb                m_box;         // +0x00 upper corner, +0x10 lower corner
    const unsigned char *m_nodes;       // +0x20 the tree's inner nodes, 16 bytes each (SKdNode)
    const unsigned char *m_leaves;      // +0x24 the meshes, 16 bytes each (SQuantMesh or SFloatMesh)
    unsigned short       m_numLeaves;   // +0x28 without inner nodes its low byte serves as the kind of the root
    unsigned short       m_numNodes;    // +0x2A one less than m_numLeaves
    int                  m_quant;       // +0x2C the meshes are SQuantMesh, else SFloatMesh
    void Fixup();                       // 0x001B02B0 (this=ECX)
    int Query(const void *a, void *b);  // 0x001AF980 (this=EDI, ret 8)
};
typedef char CheckSize_CCollMesh[sizeof(CCollMesh) == 0x30 ? 1 : -1];
// A mesh in the file, as Fixup sees it: two offsets from the start of the mesh.
struct CFixupRecord
{
    int a;                              // +0x00
    int b;                              // +0x04
    int c;
    int d;
};

// 0x001B09C0 (lo=XMM6, hi=XMM7, the rest on the stack): clips the polygon src
// of n corners against the slab lo <= p[axis] <= hi into dst; returns the new corner count.
int ClipPolyAxis(CVec4 *dst, const CVec4 *src, int n, int axis, float lo, float hi);

// 0x001B0C00 (tri=EAX, out=EDI, box=ESI): clips a triangle against the box on the x, z and y
// axes in turn; returns the corner count of the result in `out`, 0 when less than a triangle is
// left. Must keep `out` as the first parameter, for its caller 0x11AC30.
int ClipTriangleAabb(CVec4 *out, const CVec4 *tri, const CAabb *box);

// 0x001B23F0 (cdecl, hand-written asm): frustum (g_graphicsManager+0x680) vs eight corners.
int FrustumTest(void *frustum, const void *corners);

// 0x004A4240: a zero vector in .data (the lower clamp of the sphere-box distance below).
#include "core/vec4init.h"
extern CVec4F g_zeroVec4;

// 0x001B0420 (box=ECX, sphere=EAX): true when the sphere (xyz centre, w radius) reaches the box.
bool SphereTouchesBox(const CAabb *box, const CVec4 *sphere);
// 0x001B1F90 (sphere=EAX, box=ECX): 0 apart, 1 touching, 2 sphere fully inside the box.
int SphereBoxClass(const CVec4 *sphere, const CAabb *box);

// A quantised mesh header (callers 0x1B24A0, 0x1B26F0, 0x1B2940): vertices are
// three 16-bit components scaled by 1000/65536 and offset by the signed-byte origin at +0x0A times 500.
struct SQuantMesh
{
    unsigned char  *m_indices;          // +0x00
    unsigned short *m_verts;            // +0x04 six bytes per vertex
    char            m_pad08[2];
    signed char     m_origin[3];        // +0x0A
    unsigned char   m_stride;             // +0x0D bytes per index record (SFloatMesh::m_stride)
    unsigned char   m_count;             // +0x0E number of index records (SFloatMesh::m_count)
};

// 0x001B0F00 (return slot=EAX, index=EDX, mesh on the stack, ret 4): the vertex `index` in model space.
CVec4 __stdcall DequantVertex(int index, const SQuantMesh *mesh);

// 0x001B0330 (tMax=ECX, tMin=EDX, p1=XMM0, p0=XMM3, lo/hi on the stack, ret 8): clips the parameter
// range [*tMin, *tMax] of the segment p0 -> p1 against the slab lo..hi on one axis; false when nothing is left.
bool __stdcall SlabClip(float *tMin, float *tMax, float p1, float p0, float lo, float hi);


// A set of clip planes: `count` plane vectors (xyz normal, w offset).
struct CPlaneList
{
    int          count;                 // +0x00
    const CVec4 *planes;                // +0x04
};

// 0x001B0C80 (plane=EAX, n=ECX, src and dst on the stack, caller-pop): clips the
// polygon src of n corners against one plane into dst; returns the new corner count.
int ClipPolyPlane(const CVec4 *plane, int n, const CVec4 *src, CVec4 *dst);

// 0x001B2A90 (dst=EAX, src=EDX, the rest on the stack, caller-pop): clips the polygon src of n corners
// against every plane of the list in turn, ping-ponging through a local buffer so the result lands in dst;
// outSum (optional) receives the normalised sum of the planes. Returns the corner count, 0 when less than a
// triangle is left.
int ClipPolyToPlanes(const CVec4 *src, CVec4 *dst, int n, const CPlaneList *list, CVec4 *outSum);

// 0x001B06E0 (sphere=EAX, frustum=ESI): the sphere (xyz centre, w radius)
// against the frustum at g_graphicsManager+0x680 (callers 0x314F0, 0x1A4710). Returns 0 when fully
// outside, 1 when it crosses a plane, 2 when fully inside.
int SphereInFrustum(const CVec4 *sphere, const CFrustumPlanes *frustum);

// A triangle hit: what the segment casts that keep the nearest hit fill in, and what the others and the sphere walks hand to
// their callback. No function writes all of it.
struct SMeshHit
{
    CVec4                point;         // +0x00 (segment casts only)
    CVec4                normal;        // +0x10
    CVec4                a;             // +0x20 the triangle (only by the two that call back for quantised meshes)
    CVec4                b;             // +0x30
    CVec4                c;             // +0x40
    float                t;             // +0x50 the segment's fraction and barycentrics (segment casts only)
    float                u;             // +0x54
    float                v;             // +0x58
    char                 m_pad5C[4];
    const unsigned char *indices;       // +0x60 the index record of the triangle
    int                  triIndex;      // +0x64 0, or 1 for the second triangle of a quad (always 0 where a, b, c are written)
    const void          *verts;         // +0x68 the vertex array (not by the segment casts with a callback)
};
typedef char CheckSize_SMeshHit[sizeof(SMeshHit) == 0x70 ? 1 : -1];
typedef bool (*PFN_MeshHit)(const SMeshHit *hit, void *user);

// A mesh of float vertices (0x1B1D40's `mesh`): index records of `stride` bytes
// (three or four vertex indices), `count` records.
struct SFloatMesh
{
    const unsigned char *m_indices;     // +0x00
    const float         *m_verts;       // +0x04 three floats per vertex
    char                 m_pad08[4];
    unsigned char        m_stride;      // +0x0C
    unsigned char        m_count;       // +0x0D
};

// 0x001B1050 (b=ECX, a=EDX, box=EDI, c and out on the stack, caller-pop): does the
// triangle (a, b, c) touch the sphere (`box` really is one: centre xyz, radius w); out receives its normal.
// Must keep the order of the parameters, for its caller 0x1073E0.
bool TriangleSphereTest(const CAabb *box, const CVec4 *c, const CVec4 *b, const CVec4 *a, CVec4 *out);

// 0x001B1780 (mesh=EAX, seg, cb and user on the stack, caller-pop): casts the segment against a
// float-vertex mesh, calling cb for every triangle hit (a quad's second triangle is p2 p1 p3); stops (0) when cb
// returns false, else returns whether any was hit.
int CastSegmentFloatMesh(const CMoveSegment *seg, const SFloatMesh *mesh, PFN_MeshHit cb, void *user);

// 0x001B1D40 (mesh=EAX, sphere=ECX, cb and user on the stack, caller-pop): calls cb for every triangle of
// the mesh that touches the sphere (centre and radius: the first vector of the CAabb); stops (0) when cb returns false, else returns whether any was hit.
int WalkMeshSphere(const SFloatMesh *mesh, const CAabb *sphere, PFN_MeshHit cb, void *user);

// 0x001B2940 (sphere=EAX, mesh, cb and user on the stack, caller-pop): the
// quantised-mesh counterpart of WalkMeshSphere: calls cb for every triangle that touches the sphere (xyz centre, w radius).
int WalkQuantMeshSphere(const CVec4 *sphere, const SQuantMesh *mesh, PFN_MeshHit cb, void *user);

// 0x001B26F0 (all four on the stack, caller-pop): casts the segment against the quantised mesh,
// calling cb for every triangle hit; stops (0) when cb returns false, else returns whether any was hit.
int CastSegmentMesh(const CMoveSegment *seg, const SQuantMesh *mesh, PFN_MeshHit cb, void *user);

// 0x001B24A0 (mesh=EAX, seg and out on the stack, caller-pop): casts the segment
// against the quantised mesh and keeps the nearest triangle hit closer than out->t in `out`; returns whether
// one was found.
int CastSegmentMeshNearest(const CMoveSegment *seg, const SQuantMesh *mesh, SMeshHit *out);

// 0x001B1370 (mesh=ECX, seg and out on the stack, caller-pop): the SFloatMesh counterpart
// of CastSegmentMeshNearest, but it does not look at out->t: it keeps this mesh's nearest hit.
int CastSegmentFloatMeshNearest(const CMoveSegment *seg, const SFloatMesh *mesh, SMeshHit *out);

#endif
