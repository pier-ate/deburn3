// The damage solver of a car: how a hit dents the body and bends its parts (src/physics/partdamage.cpp, 0x127340-0x1319C0).
// One object per car, SCarPartFx in physics/cardamage.h, seen here through several views; also CPartEffects
// (gamemodes/carparts.h) and CPhysicsDebug (physics/physicsdebug.h).
//
// Three sets of numbers, which the names do not tell apart:
// - Bones 0..7 of the body: SCarDamage::partInput (where they are now) and partResult (what they do to the vertices).
//   4, 5 the front corners, 1, 2 the rear corners, 3 the middle in front, 0 the middle at the rear, 7, 6 the roof's front and
//   rear. g_partPairTable gives the bone on the other side.
// - Points 0..6 that a hit can push ("part" in most methods of CPartFx, m_nearestPartA/B): 0, 1 the front corners, 2, 3 the
//   two sides, 4, 5 the rear corners, 6 the roof. g_partSlotTable gives the bone; both sides belong to bone 3.
// - The car's parts, by number (partState, partWear, partBase) or type (partType): 0 and 1 the doors, 2 the front bumper,
//   3 and 6 parts across the rear, 4 the bonnet, 5 a large part at the rear, probably the boot. Each is drawn in two pieces.
#ifndef PHYSICS_PARTFX_H
#define PHYSICS_PARTFX_H

#include "core/matrix.h"
#include "audio/trackaudio.h"
// The full layouts: the object itself is SCarPartFx (damage+0x300).
#include "physics/cardamage.h"

extern int g_partSlotTable[];           // 0x003EBFAC (point -> bone)

// The main view: moves the points and bends the parts.
struct CPartFx
{
    char        pad00[0x10];
    SCarDefinition *m_def;              // +0x10 (m.row[3] = the car's position)
    SCarDamage     *m_pose;             // +0x14
    SCarPartModel  *m_model;            // +0x18
    char        pad1C[0x50 - 0x1C];
    CVec4       m_part2Pos;                   // +0x50 where the two sides (points 2 and 3) are on the undamaged car
    CVec4       m_part3Pos;                   // +0x60

    void  MarkPart(int id);                                     // 0x128830 (this=ESI, id=EDI)
    CMatrix *ModelPartMatrix(CMatrix *out, int part);           // 0x128680 (this=EAX, part=ECX, out=EBX, returns out)
    CMatrix PartMatrix(int part);                               // 0x128860 (this=EAX, part=ECX, slot on the stack, ret 4)
    void  SetPartMatrix(int part, const CMatrix *m);            // 0x129040 (part=EAX, m=ECX, this on the stack, ret 4)
    void  MovePartClamped(int part, const CVec4 *dir, float t, const CVec4 *bounds);   // 0x129340 (this=EDI, part=ESI, ret 0xC)
    CVec4 PartPos(int part);                                    // 0x1289B0 (out=EAX, part=EDX, this on the stack, ret 4)
    void  SwingType5(int part, float strength, float loudness);              // this=EAX, part=ECX, ret 8
    void  SwingType6(int part, float strength, float loudness);              // this=EAX, part=ECX, ret 8
    void  SwingType3(int part, float strength, float loudness);              // this=EAX, part=ECX, ret 8
    void  SwingType2(int part, float strength, float loudness);              // this=EAX, part=ECX, ret 8
    // 0x12A8B0 (this=ESI, ret 0x14): bends the part of type id, which lies across an end of the car, for a hit at corner part.
    void  DeformBumperLikeThing(int id, int part, int cornerPlus, int cornerMinus, float strength);
    // 0x129D00 (this=EAX, ret 8, intensity in XMM1): `loudness` is that of the sound, here and below.
    void  DeformDoor(int type, float loudness, float intensity);
    // 0x12A210 (this=EAX, ret 0xC): folds the bonnet.
    void  SolvePairBend(float intensity, float loudness, int squash);
    // 0x12E3A0 (this=EBX, part=ESI, caller-pop): turns bone `part` towards the one on the other side.
    void  AimAtPartner(int part);
    // 0x128A20 (this=EDI, ret 0x10): the two points nearest pos and the share of the nearest.
    void  NearestParts(CVec4 *pos, char *nearA, char *nearB, float *t);
    // 0x129FF0 (this on the stack, ret 0x14): how the bonnet must fold: its new length, angle (angleOut) and shift (zOut).
    float GetPairAngle(float scale, unsigned char squash, float *zOut, float *angleOut);
    // 0x1298B0 (this on the stack, t=XMM3, ret 4): presses the roof down by t.
    void DeformRoof(float t);
};

extern int g_partPairTable[];           // 0x003EBF8C (bone -> the bone on the other side)

// 0x1293D0 (part=EDX, ECX unused, fx and v on the stack, ret 8): turns bone `part` towards v.
void __stdcall AimPartAt(int part, CPartFx *fx, const CVec4 *v);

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
void PosePart(CPartFx *fx, int part);

// ---- the same object as the code that works the hits in sees it (0x12C5F0, 0x12E450, 0x12F9B0..) ----

// How heavy the car counts in a hit: the divisor of the hit's strength (0x12FA40).
enum EHitWeight
{
    HIT_WEIGHT_CAR    = 0,
    HIT_WEIGHT_LONG   = 1,              // longer than 5.5, or one of five cars named by id
    HIT_WEIGHT_2      = 2,              // one car named by id
    HIT_WEIGHT_3      = 3
};

struct CPartDyn                         // SCarPartFx (physics/cardamage.h)
{
    char           pad00[8];
    unsigned __int64 m_carId;           // +0x08
    SCarDefinition *m_owner;            // +0x10
    SCarDamage    *m_pose;              // +0x14
    SCarPartModel *m_model;             // +0x18
    struct CVehicle *m_car;             // +0x1C
    char           pad20[4];
    float          m_damageScale;       // +0x24
    char           pad28[0x38 - 0x28];
    int            m_weightClass;       // +0x38 EHitWeight
    int            m_hitterType, m_hitKind;          // +0x3C see SCarPartFx: not the hitter's type but that of this car
    char           pad44[2];
    char           m_fragile;                // +0x46 set: hits count one and a half times
    char           pad47[0x80 - 0x47];
    SCarPartHit    m_hits[4];           // +0x80
    CVec4          m_hitPos;               // +0x140 (z = +0x148)
    float          m_hitDir[3];            // +0x150 (y = +0x154)

    bool          IsRoofDown();                                        // this=ECX
    bool          IsRoofHit();                                        // 0x12E450 (this=ESI)
    void          LatchBrokenPoints();                                        // 0x12C5F0 (this=ESI)
    int GetClosestBitToPoint(const CVec4 *v);                                    // this=EAX, ret 4 (src/physics/partdamage.cpp)
    void          Update();                                        // 0x12F820 (this=EDI)
    void          WorkInHit();                                        // 0x12E4D0 (this=EAX)
    void          AddWear(float t);                                 // 0x12C530 (this=EAX, t on the stack, ret 4)
    bool          ClearOpposedHit(int type);                                // 0x12F8E0 (type=EAX, this=ECX)
    void          WearByHit(float a);                                 // 0x12C670 (this=EAX, a on the stack, ret 4)
    // 0x12BEB0 (this=EAX, both on the stack, ret 8): bends the parts at the two points nearest to the hit.
    void          UpdateFlyingBitsBones(float strength, float whole);
    // 0x12C860 (this=EAX): which parts come loose or off by their wear.
    void          UpdatePartStates();
    char           pad15C[0x160 - 0x15C];
    float          m_wearBefore[6];            // +0x160 partWear before this hit
    float          m_nearestDist;               // +0x178 no distance: the share of the nearest point in the hit, 0..1
    float          m_hitStrength;               // +0x17C what is worked in this frame
    float          m_fullHitStrength;               // +0x180 the whole hit, 0 in its later frames: the loudness of the sounds
    signed char    m_nearestPartA;               // +0x184 the point nearest to the hit
    signed char    m_nearestPartB;               // +0x185 the second nearest
    char           pad186[2];
    int            m_188;               // +0x188 no reader found
};

// 0x12F9B0 (dir=EDI, hits=ESI, pos and t on the stack, ret 8): free function, as `this` would not take ESI.
void __stdcall AddHit(const float *dir, CPartDyn *hits, const CVec4 *pos, float t);

// 0x12D280 (a=EAX, b=ECX, c=EDX, ret 8): *out = dot(b-a, normalise(c-a)) over y,z; *outNeg = |c-a| - *out.
void __stdcall EdgeDots(const CVec4 *a, const CVec4 *b, const CVec4 *c, float *out, float *outNeg);

// 0x1292B0 (result slot=EAX, args on the stack, caller-pop): v clamped to bounds[0] (upper) / bounds[1] (lower).
CVec4 ClampToBounds(const CVec4 *v, const CVec4 *bounds);

// 0x1295B0 (m=EAX, origin=ECX, slot and b on the stack, ret 8): (m with its translation moved by -origin) * b, translation + origin.
// The parameter order is the original's and must stay (0x12E07D).
CMatrix __stdcall RotateAbout(const CMatrix *m, const CMatrix *b, const CVec4 *origin);

// ---- the two ends of the car, front (`atFront`) and rear (0x128C30, 0x12D460) ----
struct CPartFxEnd
{
    char           pad00[0x14];
    SCarDamage    *m_pose;              // +0x14
    SCarPartModel *m_model;             // +0x18
    // 0x128C30 (this=EDX, fromModel=EAX, atFront on the stack, return slot on the stack, ret 8).
    CVec4 PartAnchor(bool atFront, unsigned char fromModel);
    // 0x12D460 (partdamage.cpp; edge=EAX, this=ESI, return slot on the stack, ret 4).
    CVec4 EdgeAnchor(int edge);
    // 0x12CEF0 (this=EAX, atFront on the stack, ret 4): turns the end's two corner bones to its new shape.
    void AimLinkParts(bool atFront);
};

// 0x12D310 (a=EAX, b on the stack, angle=EDI, return slot=ESI, ret 4): axis and signed angle from a to b.
CVec4 __stdcall AxisAngleBetween(const CVec4 *a, float *angle, const CVec4 *b);

// 0x1309F0 / 0x130B40 / 0x130700: closest-point queries on the mesh of a car's hull.
struct SPartMesh                        // the mesh block the queries walk
{
    const unsigned char *tris;          // +0x00 three vertex indices per triangle
    const CVec4         *normals;       // +0x04 one plane normal per triangle
    char                 pad08[8];
    const unsigned char *edges;         // +0x10 no edges: twelve bytes per vertex; bytes 8 and 9 are the bones it follows
    char                 pad14[4];
    unsigned char        edgeCount;     // +0x18 the number of vertices
    unsigned char        triCount;      // +0x19
};
// The view for the closest-point queries. Places are given as shares (0..1) of the car's box, from boxMin to boxMax.
struct CPartProbe
{
    char              pad00[0x10];
    SCarDefinition   *m_owner;          // +0x10
    // 0x130B40 (this=EDX, five stack dwords, ret 0x14): the vertex of `verts` nearest to the place t, among those that
    // follow bone `type` (falls back to the triangle query).
    void FindPointNearestTo(const CVec4 *t, const SPartMesh *mesh, const CVec4 *verts, int type, CVec4 *out);
};
// The eight corners of the car's box, for FindPointNearestTo in 0x131780 (.data): seven CVec4 from 0x40B050, and one at 0x4A38F0.
#include "core/vec4init.h"
extern CVec4F g_partProbeT[7];          // 0x0040B050
#include "core/vec4init.h"
extern CVec4F g_partProbeTZero;         // 0x004A38F0
struct SPartMeshVerts { char pad00[8]; const CVec4 *verts; };   // SPartMesh +0x08 is the vertex array
// 0x131780 (probe=EDI, out=EBX, mesh=ESI, caller-pop): the height of the mesh at the four corners of the car, at least 0.05.
// Must take (mesh, probe, out) in this order.
void PartProbeExtents(const SPartMesh *mesh, CPartProbe *probe, float *out);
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

// The view for the hull. GetHullPoints (0x130C80, this=EDX, eighteen stack pointers, ret 0x48) gives the sixteen points.
struct CPartBoxProbe
{
    char              pad00[0x10];
    SCarDefinition   *m_owner;          // +0x10
    SCarDamage       *m_pose;           // +0x14
    SCarPartModel    *m_model;          // +0x18
    char              pad1c[0x28 - 0x1C];
    float             m_s[4];           // +0x28..+0x34 the height of the body at its four corners
    void GetHullPoints(CVec4 *frontPlusLow, CVec4 *frontPlusHigh, CVec4 *frontMinusLow, CVec4 *frontMinusHigh,
                       CVec4 *sidePlusLow, CVec4 *sidePlusHigh, CVec4 *sideMinusLow, CVec4 *sideMinusHigh,
                       CVec4 *rearPlusLow, CVec4 *rearPlusHigh, CVec4 *rearMinusLow, CVec4 *rearMinusHigh,
                       CVec4 *roofFrontPlus, CVec4 *roofFrontMinus, CVec4 *roofRearPlus, CVec4 *roofRearMinus,
                       const SPartMesh *mesh, const CVec4 *verts);
};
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
void __stdcall PartMeshRefit(CPartBoxProbe *probe, SPartRefitHull *hull, const CVec4 *src);

#endif
