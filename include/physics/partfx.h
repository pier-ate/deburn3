// The loose and damaged parts of a car (bonnet, doors, bumpers, ...): how they bend, swing and follow the body
// (src/physics/partdamage.cpp, 0x127340-0x1319C0). One object per car, SCarPartFx in physics/cardamage.h, seen
// here through several views; also CPartEffects (gamemodes/carparts.h) and CPhysicsDebug (physics/physicsdebug.h):
// +0x10 the car's matrix (+0x30 = position), +0x14 the per-part pose/state block, +0x18 the part model.
#ifndef PHYSICS_PARTFX_H
#define PHYSICS_PARTFX_H

#include "core/matrix.h"
#include "audio/trackaudio.h"
// The full layouts: the object itself is SCarPartFx (damage+0x300).
#include "physics/cardamage.h"

extern int g_partSlotTable[];           // 0x003EBFAC (part type -> index of its matrix in partInput / inputRest)

// The main view: places and bends the parts.
struct CPartFx
{
    char        pad00[0x10];
    SCarDefinition *m_def;              // +0x10 (m.row[3] = the car's position)
    SCarDamage     *m_pose;             // +0x14
    SCarPartModel  *m_model;            // +0x18
    char        pad1C[0x50 - 0x1C];
    CVec4       m_part2Pos;                   // +0x50
    CVec4       m_part3Pos;                   // +0x60

    void  MarkPart(int id);                                     // 0x128830 (this=ESI, id=EDI)
    CMatrix *ModelPartMatrix(CMatrix *out, int part);           // 0x128680 (this=EAX, part=ECX, out=EBX, returns out)
    CMatrix PartMatrix(int part);                               // 0x128860 (this=EAX, part=ECX, slot on the stack, ret 4)
    void  SetPartMatrix(int part, const CMatrix *m);            // 0x129040 (part=EAX, m=ECX, this on the stack, ret 4)
    void  MovePartClamped(int part, const CVec4 *dir, float t, const CVec4 *bounds);   // 0x129340 (this=EDI, part=ESI, ret 0xC)
    CVec4 PartPos(int part);                                    // 0x1289B0 (out=EAX, part=EDX, this on the stack, ret 4)
    void  SwingType5(int part, float a, float t);              // this=EAX, part=ECX, ret 8
    void  SwingType6(int part, float a, float t);              // this=EAX, part=ECX, ret 8
    void  SwingType3(int part, float a, float t);              // this=EAX, part=ECX, ret 8
    void  SwingType2(int part, float a, float t);              // this=EAX, part=ECX, ret 8
    // 0x12A8B0 (this=ESI, ret 0x14).
    void  DeformBumperLikeThing(int a, int b, int c, int d, float e);
    // 0x129D00 (this=EAX, ret 8, intensity in XMM1).
    void  DeformDoor(int type, float duration, float intensity);
    // 0x12A210 (this=EAX, ret 0xC).
    void  SolvePairBend(float intensity, float duration, int flag);
    // 0x12E3A0 (this=EBX, part=ESI, caller-pop): projects the paired part's position off the part's
    // normalised +0x1C0.. row 0 and hands the result to 0x1293D0.
    void  AimAtPartner(int part);
    // 0x128A20 (this=EDI, ret 0x10): the two parts nearest pos and the position along their segment.
    void  NearestParts(CVec4 *pos, char *nearA, char *nearB, float *t);
    // 0x129FF0 (this on the stack, ret 0x14): pair-of-parts angle (angleOut), gap (zOut) and length ratio.
    float GetPairAngle(float f, unsigned char flag, float *zOut, float *angleOut);
    // 0x1298B0 (this on the stack, t=XMM3, ret 4): opens the flap parts by t (0..1) and plays the creak.
    void DeformRoof(float t);
};

extern int g_partPairTable[];           // 0x003EBF8C (part -> paired part)

// 0x1293D0 (part=EDX, ECX unused, fx and v on the stack, ret 8).
void __stdcall AimPartAt(int part, CPartFx *fx, const CVec4 *v);

// 0x1280C0 (this=EDI, a=ECX, b=EDX, c and d on the stack, ret 8): view of an object whose +4 holds
// a block with the point array at +8.
struct SPointArray { char pad00[8]; CVec4 *pts; };
struct CPartHull
{
    char          pad00[4];
    SPointArray  *m_arr;                // +0x04
    bool IsPointInFront(int c, int d, int b, int a);   // register params declared last (ECX = a, EDX = b)
};

// 0x14ECB0 is CTrackAudio::PlaySmallPartDeform (audio/trackaudio.h): this=EAX, pos=EBX, t=XMM0.

// 0x128FE0 (this=EDI, part=ESI, caller-pop): pose partResult[part] = model partRest[part] * pose partInput[part].
void PosePart(CPartFx *fx, int part);

// ---- the same object as the movement code sees it (0x12C5F0, 0x12E450, 0x12F9B0..) ----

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
    int            m_hitterType, m_hitKind;          // +0x3C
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
    // 0x12BEB0 (this=EAX, a/b on the stack, ret 8): per-part sound/effect update for the two parts at +0x184/+0x185.
    void          UpdateFlyingBitsBones(float a, float b);
    // 0x12C860 (this=EAX): marks/rotates parts according to the pose state.
    void          UpdatePartStates();
    char           pad15C[0x160 - 0x15C];
    float          m_wearBefore[6];            // +0x160
    float          m_nearestDist;               // +0x178
    float          m_hitStrength;               // +0x17C
    float          m_fullHitStrength;               // +0x180
    signed char    m_nearestPartA;               // +0x184 (part kind of the first pair member)
    signed char    m_nearestPartB;               // +0x185
    char           pad186[2];
    int            m_188;               // +0x188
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

// ---- the points where parts are attached (0x128C30, 0x12D460) ----
struct CPartFxEnd
{
    char           pad00[0x14];
    SCarDamage    *m_pose;              // +0x14
    SCarPartModel *m_model;             // +0x18
    // 0x128C30 (this=EDX, fromModel=EAX, wide on the stack, return slot on the stack, ret 8).
    CVec4 PartAnchor(bool wide, unsigned char fromModel);
    // 0x12D460 (partdamage.cpp; edge=EAX, this=ESI, return slot on the stack, ret 4).
    CVec4 EdgeAnchor(int edge);
    // 0x12CEF0 (this=EAX, wide on the stack, ret 4): re-aims the chain end's two link parts.
    void AimLinkParts(bool wide);
};

// 0x12D310 (a=EAX, b on the stack, angle=EDI, return slot=ESI, ret 4): axis and signed angle from a to b.
CVec4 __stdcall AxisAngleBetween(const CVec4 *a, float *angle, const CVec4 *b);

// 0x1309F0 / 0x130B40 / 0x130700: closest-point queries on a part's collision mesh.
struct SPartMesh                        // the mesh block the queries walk
{
    const unsigned char *tris;          // +0x00 three vertex indices per triangle
    const CVec4         *normals;       // +0x04 one plane normal per triangle
    char                 pad08[8];
    const unsigned char *edges;         // +0x10 twelve-byte records; bytes 8 and 9 are two type ids
    char                 pad14[4];
    unsigned char        edgeCount;     // +0x18
    unsigned char        triCount;      // +0x19
};
// The view for the closest-point queries. The probe segment runs between the model's anchorA and anchorB.
struct CPartProbe
{
    char              pad00[0x10];
    SCarDefinition   *m_owner;          // +0x10
    // 0x130B40 (this=EDX, five stack dwords, ret 0x14): the vertex of `verts` nearest a point on the probe
    // segment among those whose edge record carries `type` (falls back to the triangle query).
    void FindPointNearestTo(const CVec4 *t, const SPartMesh *mesh, const CVec4 *verts, int type, CVec4 *out);
};
// Probe fractions passed to FindPointNearestTo by 0x131780 (.data): seven CVec4 from 0x40B050, and one at 0x4A38F0.
#include "core/vec4init.h"
extern CVec4F g_partProbeT[7];          // 0x0040B050
#include "core/vec4init.h"
extern CVec4F g_partProbeTZero;         // 0x004A38F0
struct SPartMeshVerts { char pad00[8]; const CVec4 *verts; };   // SPartMesh +0x08 is the vertex array
// 0x131780 (probe=EDI, out=EBX, mesh=ESI, caller-pop): four extents of the mesh along the probe axes, at least 0.05.
// Must take (mesh, probe, out) in this order.
void PartProbeExtents(const SPartMesh *mesh, CPartProbe *probe, float *out);
// 0x1309F0 (mesh=EAX, three stack args, caller-pop): distance from p to the nearest triangle whose plane
// projection lands inside it; *out = that projected point. FLT_MAX when none.
float MeshClosest(const SPartMesh *mesh, const CVec4 *verts, const CVec4 *p, CVec4 *out);
// 0x130700 (n=EAX, v2=EDX, v1=ESI, out=EDI, p/v0/maxSq on the stack, caller-pop; src/physics/partdamage.cpp):
// projects p onto the plane of triangle (v0,v1,v2) with normal n; true when within maxSq of the plane and inside.
// n must come after v0.
bool TriProject(const CVec4 *v1, const CVec4 *v2, const CVec4 *p, const CVec4 *v0, const CVec4 *n, CVec4 *out, float maxSq);

// 0x129640 (m=EAX, angle=XMM0, return slot/axis/k on the stack, ret 0xC; src/physics/partdamage.cpp): the
// matrix m rotated by `angle` degrees about `axis`, turning about the point k along m's row 2.
CMatrix __stdcall RotateMatrixAbout(const CMatrix *m, float angle, const CVec4 *axis, float k);

// ---- fitting a box around a part's vertices ----
struct SPartVert { CVec4 pos; CVec4 aux; };                 // 0x20 bytes
struct SPartVertRef { const SPartVert *verts; };            // the global at 0x478A48 starts with the vertex pointer
struct SPartBoxPts { CVec4 c[12]; };                           // twelve points: 8 corners, then 4 fitted ones
// 0x127CC0 (box=EAX, src=EDX, caller-pop; returns box): fits the part box from sixteen vertices.
SPartBoxPts *PartBoxFromVerts(const SPartVertRef *src, SPartBoxPts *box);

// 0x128180 (hull=EAX, src=EDX, caller-pop): fills the twelve-point hull block at hull->m_arr.
void BuildPartHull(CPartHull *hull, const CVec4 *src);

// 0x130C80: probes the part box corners against the collision mesh (this=EDX, eighteen stack pointers, ret 0x48).
// The view for the box-against-mesh probe.
struct CPartBoxProbe
{
    char              pad00[0x10];
    SCarDefinition   *m_owner;          // +0x10
    SCarDamage       *m_pose;           // +0x14
    SCarPartModel    *m_model;          // +0x18
    char              pad1c[0x28 - 0x1C];
    float             m_s[4];           // +0x28..+0x34
    void GetHullPoints(CVec4 *o1, CVec4 *o2, CVec4 *o3, CVec4 *o4, CVec4 *e1, CVec4 *e2, CVec4 *e3, CVec4 *e4,
                     CVec4 *o5, CVec4 *o6, CVec4 *o7, CVec4 *o8, CVec4 *c1, CVec4 *c2, CVec4 *c3, CVec4 *c4,
                     const SPartMesh *mesh, const CVec4 *verts);
};
extern CVec4F g_partProbeAxis[4];       // 0x0040AFA0

// 0x478A48 as 0x1314D0 writes it: the vertex array of the box fit, then the mesh the fit belongs to.
struct SPartVertRefEx : SPartVertRef { const void *mesh; };
extern SPartVertRefEx g_partVerts;      // 0x00478A48
// 0x127340 (box=EAX, ref=ECX, probe floats on the stack, ret 4): fits the part box from
// the sixteen vertices `ref` points at.
void __stdcall PartBoxFit(SPartVertRefEx *ref, SPartBoxPts *box, const float *scale);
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
