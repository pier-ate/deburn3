// The damage solver of a car: how a hit dents the body and bends its parts (src/physics/partdamage.cpp, 0x127340-0x1319C0).
// One object per car, SCarPartFx in physics/cardamage.h; here are the functions and types that are not its members.
//
// Three sets of numbers, which the names do not tell apart:
// - Bones 0..7 of the body: SCarDamage::partInput (where they are now) and partResult (what they do to the vertices).
//   4, 5 the front corners, 1, 2 the rear corners, 3 the middle in front, 0 the middle at the rear, 7, 6 the roof's front and
//   rear. g_boneMirror gives a bone's partner: for a corner the one on the other side, for a bone of the middle or the roof the
//   one at the other end of the car.
// - Points 0..6 that a hit can push ("part" in most methods of SCarPartFx, nearestPartA/B): 0, 1 the front corners, 2, 3 the
//   two sides, 4, 5 the rear corners, 6 the roof. g_pointBone gives the bone; both sides belong to bone 3.
// - The car's parts, by number (partState, partWear, partBase) or type (partType): 0 and 1 the doors, 2 the front bumper,
//   3 and 6 parts across the rear, 4 the bonnet, 5 a large part at the rear, probably the boot. Each is drawn in two pieces.
#ifndef PHYSICS_PARTFX_H
#define PHYSICS_PARTFX_H

#include "core/matrix.h"
#include "audio/trackaudio.h"
#include "physics/cardamage.h"

extern int g_pointBone[];           // 0x003EBFAC (point -> bone)
extern int g_boneMirror[];           // 0x003EBF8C (bone -> its partner, see above)

// 0x1293D0 (part=EDX, ECX unused, fx and v on the stack, ret 8): turns bone `part` towards v.
void __stdcall AimPartAt(int part, SCarPartFx *fx, const CVec4 *v);

// The hull itself: its points are at +8.
struct SPointArray { char pad00[8]; CVec4 *pts; };
// The hull of a car part that is being built (g_partVerts seen another way): +4 is the hull.
// 0x1280C0 IsPointInFront: this=EDI, planeA=ECX, planeB=EDX, planeC and point on the stack, ret 8.
struct CPartHull
{
    char          pad00[4];
    SPointArray  *m_arr;                // +0x04
    bool IsPointInFront(int planeC, int point, int planeB, int planeA);   // register params declared last
};

// 0x14ECB0 is CTrackAudio::PlaySmallPartDeform (audio/trackaudio.h): this=EAX, pos=EBX, t=XMM0.

// 0x128FE0 (this=EDI, part=ESI, caller-pop): for bone `part`, partResult = the model's partRest * partInput.
void PosePart(SCarPartFx *fx, int part);

// SCarPartFx::weightClass: how heavy the car counts in a hit, the divisor of the hit's strength (0x12FA40).
enum EHitWeight
{
    HIT_WEIGHT_CAR    = 0,
    HIT_WEIGHT_LONG   = 1,              // longer than 5.5, or one of five cars named by id
    HIT_WEIGHT_2      = 2,              // one car named by id
    HIT_WEIGHT_3      = 3               // a traffic vehicle of the types 6 to 10 (trains, tram, monorail)
};

// 0x12F9B0 (dir=EDI, hits=ESI, pos and t on the stack, ret 8): free function, as `this` would not take ESI.
void __stdcall AddHit(const float *dir, SCarPartFx *hits, const CVec4 *pos, float t);

// 0x12D280 (a=EAX, b=ECX, c=EDX, ret 8): *out = dot(b-a, normalise(c-a)) over y,z; *outNeg = |c-a| - *out.
void __stdcall EdgeDots(const CVec4 *a, const CVec4 *b, const CVec4 *c, float *out, float *outNeg);

// 0x1292B0 (result slot=EAX, args on the stack, caller-pop): v clamped to bounds[0] (upper) / bounds[1] (lower).
CVec4 ClampToBounds(const CVec4 *v, const CVec4 *bounds);

// 0x1295B0 (m=EAX, origin=ECX, slot and b on the stack, ret 8): (m with its translation moved by -origin) * b, translation + origin.
// The parameter order is the original's and must stay (0x12E07D).
CMatrix __stdcall RotateAbout(const CMatrix *m, const CMatrix *b, const CVec4 *origin);

// 0x12D310 (a=EAX, b on the stack, angle=EDI, return slot=ESI, ret 4): axis and signed angle from a to b.
CVec4 __stdcall AxisAngleBetween(const CVec4 *a, float *angle, const CVec4 *b);

// 0x1309F0 / 0x130B40 / 0x130700: closest-point queries on the mesh of a car's hull.
struct SPartMesh                        // the mesh block the queries walk
{
    const unsigned char *tris;          // +0x00 three vertex indices per triangle
    const CVec4         *normals;       // +0x04 one plane normal per triangle
    char                 pad08[8];
    const unsigned char *vertexBones;         // +0x10 no edges: twelve bytes per vertex; bytes 8 and 9 are the bones it follows
    char                 pad14[4];
    unsigned char        vertCount;     // +0x18 the number of vertices
    unsigned char        triCount;      // +0x19
};
// The eight corners of the car's box, for FindPointNearestTo in 0x131780 (.data): seven CVec4 from 0x40B050, and one at 0x4A38F0.
#include "core/vec4init.h"
extern CVec4F g_partProbeT[7];          // 0x0040B050
#include "core/vec4init.h"
extern CVec4F g_partProbeTZero;         // 0x004A38F0
struct SPartMeshVerts { char pad00[8]; const CVec4 *verts; };   // SPartMesh +0x08 is the vertex array
// 0x131780 (probe=EDI, out=EBX, mesh=ESI, caller-pop): the height of the mesh at the four corners of the car, at least 0.05;
// (sic) all four get the height at the first corner.
// Must take (mesh, probe, out) in this order.
void PartProbeExtents(const SPartMesh *mesh, SCarPartFx *probe, float *out);
// 0x1309F0 (mesh=EAX, three stack args, caller-pop): distance from p to the nearest point of the mesh's
// surface; *out = that point. FLT_MAX for a mesh without triangles.
float MeshClosest(const SPartMesh *mesh, const CVec4 *verts, const CVec4 *p, CVec4 *out);
// 0x130700 (n=EAX, v2=EDX, v1=ESI, out=EDI, p/v0/maxSq on the stack, caller-pop; src/physics/partdamage.cpp):
// *out = the point of triangle (v0,v1,v2) with normal n nearest to p; false when p is further than sqrt(maxSq) from its plane.
// n must come after v0.
bool TriProject(const CVec4 *v1, const CVec4 *v2, const CVec4 *p, const CVec4 *v0, const CVec4 *n, CVec4 *out, float maxSq);

// 0x129640 (m=EAX, angle=XMM0, return slot/axis/k on the stack, ret 0xC; src/physics/partdamage.cpp): the
// matrix m rotated by `angle` degrees about `axis`, turning about the point k along m's row 2.
CMatrix __stdcall RotateMatrixAbout(const CMatrix *m, float angle, const CVec4 *axis, float k);

// ---- the car's hull of twelve points, made from sixteen points of the deformed mesh (PartMeshRefit) ----
struct SPartVert { CVec4 pos; CVec4 aux; };                 // 0x20 bytes
struct SPartVertRef { const SPartVert *verts; };            // the global at 0x478A48 starts with the vertex pointer
struct SPartBoxPts { CVec4 c[12]; };                           // 8 corners, then the 4 of the roof
// 0x127CC0 (box=EAX, src=EDX, caller-pop; returns box): the roof's four points.
SPartBoxPts *PartBoxFromVerts(const SPartVertRef *src, SPartBoxPts *box);

// 0x128180 (hull=EAX, src=EDX, caller-pop): fills the twelve-point hull block at hull->m_arr.
void BuildPartHull(CPartHull *hull, const CVec4 *src);

extern CVec4F g_partProbeAxis[4];       // 0x0040AFA0

// 0x478A48 as 0x1314D0 writes it: the vertex array of the box fit, then the mesh the fit belongs to.
struct SPartVertRefEx : SPartVertRef { const void *mesh; };
extern SPartVertRefEx g_partVerts;      // 0x00478A48
// 0x127340 (box=EAX, ref=ECX, probe floats on the stack, ret 4): the hull's lower eight
// points, from the sixteen that `ref` points at.
void __stdcall PartBoxFit(SPartVertRefEx *ref, SPartBoxPts *box, const float *heights);
struct SPartRefitHull                   // the mesh block 0x1314D0 rebuilds (collision hull layout)
{
    const unsigned char *tris;          // +0x00 three vertex indices per triangle
    CVec4               *planes;        // +0x04 one per triangle, w = plane distance
    CVec4               *verts;         // +0x08
    char                 pad0c[0x18 - 0x0C];
    unsigned char        numVerts;      // +0x18
    unsigned char        numTris;       // +0x19
};
// 0x1314D0 (hull=ESI, probe and src on the stack, ret 8; caller 0x12E4D0).
void __stdcall PartMeshRefit(SCarPartFx *probe, SPartRefitHull *hull, const CVec4 *src);

#endif
