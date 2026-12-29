// How a hit dents a car: it moves the bones of the body, the parts (doors, bonnet, boot, bumpers ...) bend and come loose,
// and the collision hull is fitted to the new shape. The start is ImpactVehicleDeform, the main step WorkInHit.
// "Part" means two things in this file: seven points of the body that hits push about (0..6), and the car's parts with
// their types. Bones, points and types are listed at the head of include/physics/partfx.h.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/twentyfive.h"

const float krPartTornOffWear = 1000.0f;                                // no angle: the wear of a part that is torn off

#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include <string.h>
#include "core/vec4.h"
#include "core/rdataconst.h"
#include "core/conv.h"
#include "core/deadlocals.h"            // DEAD_LOCALS_64
#include "core/assign.h"
#include "physics/partfx.h"
#include "audio/trackaudio.h"
#include "audio/carscrape.h"
#include "gamemodes/carparts.h"
#include "core/maths.h"
#include "world/entitymgr.h"
#include "core/random.h"
#include "vehicle/crashdirector.h"
#include "fx/fxtypes.h"
#include "camera/pathcamera.h"
#include "physics/physicsdebug.h"
#include "vehicle/collisionhull.h"
#include "game/b3game.h"
#include "traffic/carview.h"
#include "render/viewrender.h"

// The file's own constants. Must stay in the game's order; the names of the two derived ones decide their addresses.
const float krPartSwingAngle    = 20.0f;
const float krPartBendAngle     = 20.0f;
const float krShortCarLength   = 5.5f;
const float krPartHitSwing      = 0.06f;
const float krPartStillDistance = 0.01f;
const float krPartShortLink     = 0.8f;
const float krPartReachScale    = 1.2f;
const float krPartTurnAngle     = 20.0f;
const float krPartSwingScale    = 2.0f;
const float krPartSquash        = 0.9f;
const float krPartValue80       = 80.0f;
const float krPartFullOpen      = 1.0f;
const float krHitStrengthScale  = 0.0125f;                              // 1 / 80
const float krWearToBendMost     = 0.1f;
const float krPartHalf          = 0.5f;
const float krWearToHangMost     = 0.17f;
const float krPartCloseDistance = 0.5f;
const float krPartWearHigh      = 0.25f;                                // wear at which an ordinary car (HIT_WEIGHT_CAR) looks its worst
const float krPartWearLow       = 0.1f;                                 // and at which it looks worn
const float krPartHitTurn       = 0.25f;
const float krPartWearShare      = 0.25f;
const float krPartWornShare     = 0.2f;                                 // for all other weight classes a fifth of the two
const float krPartRandomRange   = 0.3f;
const float krFrontAnchorShare     = 0.4f;
const float krPartNarrowShare   = 0.5f;
const float krWearToTearScale     = 0.2f;
const float krRacerFrontShiftLow      = -0.55f;
const float krRacerFrontShiftHigh     = 0.45f;
const float krRacerRearShiftLow      = -0.3f;
const float krRacerRearShiftHigh     = 0.2f;
const float krPartPushScale     = 0.01f;

const float krPartWornHigh = krPartWearHigh * krPartWornShare;          // 0x005A8284 0.05
const float krPartWornLow = krPartWearLow * krPartWornShare;            // 0x005A82A4 0.02

// Constants the game's file also has. This function only keeps them in the file; some of the values stand as numbers
// in the code below, where the name would change the order of the instructions.
inline float UnplacedConstants380(float r) { return r * krPartTurnAngle + r * krPartValue80 + r * krPartHitTurn + r * krPartNarrowShare + r * krRacerFrontShiftLow + r * krRacerRearShiftLow + r * krPartPushScale; }

// Index of the part with the given type id, or -1.
static inline int FindPartId(const SCarPartModel *m, int id)
{
    for (int i = 0; i < m->numParts; i++) {
        if (id == m->partType[i])
            return i;
    }
    return -1;
}

// Signed x distance from p to the edge from `start` to `end` at p's z (the edge's x there minus p's x).
static __forceinline float EdgeDistX(const CVec4 *p, const CVec4 *start, const CVec4 *end)
{
    float t = (p->z - start->z) / (end->z - start->z);
    return t * (end->x - start->x) + (start->x - p->x);
}

#include "core/vec4init.h"

#if 1
#include "traffic/carbody.h"
#include "assets/skin.h"
// Tables of a car's skin, with pointers into themselves that Init sets; only their size matters here.
struct CVehicleTables { char data[0x4F8]; void Init(); };   // assets/vehiclelist.cpp (0x157190)
void SidewaysDeformation(SCarPartFx *fx);               // 0x12D640 (the hinge solve)
void __stdcall MovePartsWithBones(SCarPartFx *solver);  // 0x12B390
extern CVec4 g_partSkinPoints[22];              // 0x005A8120 skinned point buffer (0x12EB2D, 0x12EB69)
#endif

// PartBoxFit's vertex i; must be returned by value and read again at every use.
static __forceinline CVec4 BoxFitVert(const SPartVertRefEx *ref, int i)
{
    return ref->verts[i].pos;
}

// A floor corner of the part box (w is left as it is).
static __forceinline void BoxFitCorner(CVec4 *v, float x, float y, float z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

// How far p lies outside the side a-b along x: the side's x at p's z, less p's x.
static __forceinline float BoxFitSideDist(const CVec4 *p, const CVec4 *a, const CVec4 *b)
{
    return (p->z - a->z) / (b->z - a->z) * (b->x - a->x) + (a->x - p->x);
}

// FUNCTION: 0x00127340 PartBoxFit
// The lower eight of the twelve points of a car's collision hull (PartMeshRefit), from the sixteen points of GetHullPoints:
// - 0..3, the corners of the floor at the lowest y of the points 0/2/4/6/8/10: front +x (points 0, 1), rear +x (8, 9, 14),
//   front -x (2, 3), rear -x (10, 11, 15), each at the outermost x and z of its points; then the +x side is pushed out to
//   take in point 4 and the -x side to take in point 6;
// - 4..7, the same corners at the heights of the points 0, 8, 2, 10 plus heights[0..3], at least 0.05 above the floor.
// The w of push is never set, in the game too.
void __stdcall PartBoxFit(SPartVertRefEx *ref, SPartBoxPts *box, const float *heights)
{
    float heightFrontPlus = BoxFitVert(ref, 0).y + heights[0];
    float heightRearPlus = heights[1] + BoxFitVert(ref, 8).y;
    float heightFrontMinus = heights[2] + BoxFitVert(ref, 2).y;
    float heightRearMinus = heights[3] + BoxFitVert(ref, 10).y;
    CVec4 push;
    push.x = 1.0f;
    push.y = 0.0f;
    push.z = 0.0f;
    float minY = MinF(BoxFitVert(ref, 0).y, BoxFitVert(ref, 2).y);
    minY = MinF(minY, BoxFitVert(ref, 4).y);
    minY = MinF(minY, BoxFitVert(ref, 6).y);
    minY = MinF(minY, BoxFitVert(ref, 8).y);
    minY = MinF(minY, BoxFitVert(ref, 10).y);
    float frontPlusX = MaxF(BoxFitVert(ref, 0).x, BoxFitVert(ref, 1).x);
    float frontPlusZ = MaxF(BoxFitVert(ref, 0).z, BoxFitVert(ref, 1).z);
    float frontMinusX = MinF(BoxFitVert(ref, 2).x, BoxFitVert(ref, 3).x);
    float frontMinusZ = MaxF(BoxFitVert(ref, 2).z, BoxFitVert(ref, 3).z);
    float rearPlusX = MaxF(BoxFitVert(ref, 8).x, BoxFitVert(ref, 9).x);
    rearPlusX = MaxF(rearPlusX, BoxFitVert(ref, 14).x);
    float rearPlusZ = MinF(BoxFitVert(ref, 8).z, BoxFitVert(ref, 9).z);
    rearPlusZ = MinF(rearPlusZ, BoxFitVert(ref, 14).z);
    float rearMinusX = MinF(BoxFitVert(ref, 10).x, BoxFitVert(ref, 11).x);
    rearMinusX = MinF(rearMinusX, BoxFitVert(ref, 15).x);
    float rearMinusZ = MinF(BoxFitVert(ref, 10).z, BoxFitVert(ref, 11).z);
    rearMinusZ = MinF(rearMinusZ, BoxFitVert(ref, 15).z);
    CVec4 *c = box->c;
    BoxFitCorner(&c[0], frontPlusX, minY, frontPlusZ);
    BoxFitCorner(&c[1], rearPlusX, minY, rearPlusZ);
    BoxFitCorner(&c[2], frontMinusX, minY, frontMinusZ);
    BoxFitCorner(&c[3], rearMinusX, minY, rearMinusZ);
    CVec4 sidePoint = BoxFitVert(ref, 4);
    float outside = MinF(0.0f, BoxFitSideDist(&sidePoint, &c[0], &c[1]));
    c[0] -= push * outside;
    c[1] -= push * outside;
    sidePoint = BoxFitVert(ref, 6);
    outside = MaxF(0.0f, BoxFitSideDist(&sidePoint, &c[2], &c[3]));
    c[2] -= push * outside;
    c[3] -= push * outside;
    c[4] = c[0];
    c[5] = c[1];
    c[6] = c[2];
    c[7] = c[3];
    c[4].y = heightFrontPlus;
    c[5].y = heightRearPlus;
    c[6].y = heightFrontMinus;
    c[7].y = heightRearMinus;
    for (int i = 4; i < 8; i++)
        c[i].y = MaxF(c[i].y - c[i - 4].y, kTwentieth) + box->c[i - 4].y;
}

// FUNCTION: 0x00127cc0 PartBoxFromVerts
// The last four of the hull's twelve points, the corners of the roof: the points 12..15, all raised to the highest y of the
// sixteen points and the first eight corners, and kept over the floor: z at least 0.1 inside the floor's corners, x put on
// the floor's side edge at that z. EdgeDistX must return the distance and leave the store to this function.
SPartBoxPts *PartBoxFromVerts(const SPartVertRef *src, SPartBoxPts *box)
{
    float top = -3.402823466e+38f;
    for (int i = 0; i < 16; i++) {
        CVec4 v = src->verts[i].pos;
        top = MaxF(top, v.y);
    }
    for (int i = 0; i < 8; i++)
        top = MaxF(top, box->c[i].y);
    CVec4 frontPlus = src->verts[12].pos;
    box->c[8] = frontPlus;
    CVec4 frontMinus = src->verts[13].pos;
    box->c[10] = frontMinus;
    CVec4 rearPlus = src->verts[14].pos;
    box->c[9] = rearPlus;
    CVec4 rearMinus = src->verts[15].pos;
    box->c[11] = rearMinus;
    box->c[8].z = MinF(box->c[8].z, box->c[0].z - 0.1f);
    box->c[10].z = MinF(box->c[10].z, box->c[2].z - 0.1f);
    box->c[9].z = MaxF(box->c[9].z, box->c[1].z + 0.1f);
    box->c[11].z = MaxF(box->c[11].z, box->c[3].z + 0.1f);
    box->c[8].y = top;
    box->c[9].y = top;
    box->c[10].y = top;
    box->c[11].y = top;
    box->c[8].x += EdgeDistX(&box->c[8], &box->c[0], &box->c[1]);
    box->c[9].x += EdgeDistX(&box->c[9], &box->c[0], &box->c[1]);
    CVec4 frontMinusAgain = src->verts[13].pos;
    box->c[10].x = EdgeDistX(&box->c[10], &box->c[2], &box->c[3]) + frontMinusAgain.x;
    CVec4 rearMinusAgain = src->verts[15].pos;
    box->c[11].x = EdgeDistX(&box->c[11], &box->c[2], &box->c[3]) + rearMinusAgain.x;
    return box;
}

// FUNCTION: 0x001280c0
// True when `point` is on the non-negative side of the plane through a, b and c (all numbers of the hull's points): the
// scalar triple product (a - point) x (b - point) . (c - point) is >= 0. The cross product must stay written out, with
// its first two shuffles before c - point.
bool CPartHull::IsPointInFront(int planeC, int point, int planeB, int planeA)
{
    CONV_STACK(planeC);
    CONV_STACK(point);
    CVec4 toA = Vec4Sub(m_arr->pts[planeA], m_arr->pts[point]);
    CVec4 toB = Vec4Sub(m_arr->pts[planeB], m_arr->pts[point]);
    __m128 aYzx = _mm_shuffle_ps(toA.v, toA.v, 0xC9);
    __m128 bZxy = _mm_shuffle_ps(toB.v, toB.v, 0xD2);
    __m128 at = m_arr->pts[point].v;
    CVec4 toC;
    toC.v = _mm_sub_ps(m_arr->pts[planeC].v, at);
    __m128 aZxy = _mm_shuffle_ps(aYzx, aYzx, 0xC9);
    __m128 bYzx = _mm_shuffle_ps(bZxy, bZxy, 0xD2);
    CVec4 normal;
    normal.v = _mm_sub_ps(_mm_mul_ps(aYzx, bZxy), _mm_mul_ps(aZxy, bYzx));
    float t = normal.Dot(toC);
    if (t >= 0.0f)
        return true;
    return false;
}

// The block CPartHull::m_arr points at, as 0x128180 fills it: twelve points, twenty triangles (byte
// indices), their planes and a list of edge index pairs.
struct SHullBlock
{
    unsigned char *idx;                     // +0x00: triangle corner indices (3 per triangle)
    CVec4         *planes;                  // +0x04: normal xyz, plane distance in w
    CVec4         *pts;                     // +0x08
    unsigned char *edges;                   // +0x0C: index pairs, low index first
    char           pad10[4];                // +0x10
    int            flags;                    // +0x14 no reader found
    char           count;                   // +0x18: points in use
    unsigned char  numTris;                 // +0x19
    char           m_numEdges;                    // +0x1A
};
#define HULL_BLK ((SHullBlock *)hull->m_arr)
// One triangle: the three corner indices at byte offset `base` of the index list.
#define HULL_TRI(base, a, b, c) { t = HULL_BLK->idx; t += base; t[0] = a; t[1] = b; t[2] = c; }

// FUNCTION: 0x00128180 ?BuildPartHull@@YAXPAUCPartHull@@PBUCVec4@@@Z
// Makes the car's hull of twelve points (0..7 the lower and upper corners, 8..11 the roof): copies them, writes the
// corners of the twenty triangles (two pairs depend on which diagonal of a quad is convex, tested with
// CPartHull::IsPointInFront), then the plane of each triangle and its edge list. The triangle writes must stay
// as they are, also the corners written in both arms.
void BuildPartHull(CPartHull *hull, const CVec4 *src)
{
    for (int i = 0; i < 12; i++)
        HULL_BLK->pts[i] = src[i];
    HULL_BLK->count = 12;
    HULL_BLK->numTris = (char)((HULL_BLK->count - 2) * 2);
    HULL_BLK->m_numEdges = (char)((HULL_BLK->count - 2) * 3);
    HULL_BLK->flags = 0;
    unsigned char *t;
    HULL_TRI(0, 0, 1, 2);
    { t = HULL_BLK->idx; t += 3; t[0] = 8; t[2] = 9; t[1] = 10; }
    HULL_TRI(6, 0, 2, 4);
    HULL_TRI(9, 1, 5, 3);
    HULL_TRI(12, 0, 4, 8);
    HULL_TRI(15, 2, 10, 6);
    HULL_TRI(18, 1, 3, 2);
    HULL_TRI(21, 4, 2, 6);
    HULL_TRI(24, 3, 5, 7);
    HULL_TRI(27, 9, 10, 11);
    if (hull->IsPointInFront(6, 10, 8, 4)) {
        HULL_TRI(30, 4, 6, 8);
        t = HULL_BLK->idx; t += 33; t[1] = 6; t[0] = 8; t[2] = 10;
    } else {
        HULL_TRI(30, 4, 6, 10);
        t = HULL_BLK->idx; t += 33; t[1] = 4; t[0] = 8; t[2] = 10;
    }
    if (hull->IsPointInFront(7, 5, 9, 11)) {
        HULL_TRI(36, 5, 9, 7);
        t = HULL_BLK->idx; t += 39; t[1] = 9;
    } else {
        HULL_TRI(36, 5, 9, 11);
        t = HULL_BLK->idx; t += 39; t[1] = 5;
    }
    t[0] = 7;
    t[2] = 11;
    HULL_TRI(42, 0, 8, 1);
    HULL_TRI(45, 1, 8, 9);
    HULL_TRI(48, 1, 9, 5);
    HULL_TRI(51, 2, 3, 10);
    HULL_TRI(54, 3, 11, 10);
    HULL_TRI(57, 3, 7, 11);
    // The plane of each triangle, and its edges: each edge once, from the triangle that has its lower index first.
    int numEdges = 0;                       // written so far
    SHullBlock *blk;
    int i = 0;
    for (; i < (blk = HULL_BLK)->numTris; i++) {
        int corner1 = HULL_BLK->idx[i * 3 + 1];
        int corner0 = HULL_BLK->idx[i * 3];
        int corner2 = HULL_BLK->idx[i * 3 + 2];
        CVec4 side1 = Vec4Sub(HULL_BLK->pts[corner1], HULL_BLK->pts[corner0]);
        CVec4 side2 = Vec4Sub(HULL_BLK->pts[corner2], HULL_BLK->pts[corner0]);
        CVec4 n;
        n = Vec4Cross(side2, side1);
        if (!(2.3283064e-10f > n.Dot(n)))
            n.Normalise();
        CVec4 *pl = &blk->planes[i];
        pl->x = n.x;
        pl->y = n.y;
        pl->z = n.z;
        SHullBlock *block = HULL_BLK;
        block->planes[i].w = n.Dot(block->pts[corner0]);
        int end0 = HULL_BLK->idx[i * 3];
        int end1 = HULL_BLK->idx[i * 3 + 1];
        int end2 = HULL_BLK->idx[i * 3 + 2];
        if (end0 < end1) {
            HULL_BLK->edges[numEdges * 2] = end0;
            HULL_BLK->edges[numEdges * 2 + 1] = end1;
            numEdges++;
        }
        if (end1 < end2) {
            HULL_BLK->edges[numEdges * 2] = end1;
            HULL_BLK->edges[numEdges * 2 + 1] = end2;
            numEdges++;
        }
        if (end2 < end0) {
            HULL_BLK->edges[numEdges * 2] = end2;
            HULL_BLK->edges[numEdges * 2 + 1] = end0;
            numEdges++;
        }
    }
}

#pragma inline_depth(0)                 // the game calls CVec4::Normalise (0x11640) out of line here; the rest is expanded by hand
// FUNCTION: 0x00128680
// The matrix of one of the seven points in the undamaged model. The two sides (2 and 3) have no bone of their own: their
// place is on the line between the rear and the front corner of that side, level with bone 3. The others are bones.
CMatrix *SCarPartFx::ModelPartMatrix(CMatrix *out, int part)
{
    CMatrix m;
    switch (part) {
    case POINT_SIDE_PLUS_X:
    {
        CVec4 dir;
        dir.v = _mm_sub_ps(model->inputRest[BONE_REAR_PLUS_X].row[3].v, model->inputRest[BONE_FRONT_PLUS_X].row[3].v);
        dir.Normalise();
        __m128 sq = _mm_mul_ps(_mm_sub_ps(model->inputRest[BONE_FRONT].row[3].v, model->inputRest[BONE_FRONT_PLUS_X].row[3].v), dir.v);
        __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
        __m128 len = _mm_add_ss(sq, yzwx);
        __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
        len = _mm_add_ss(len, zwxy);
        float d;
        _mm_store_ss(&d, len);
        m.row[0].v = g_vecX.v;
        m.row[1].v = g_vecY.v;
        m.row[2].v = g_vecZ.v;
        float t = d;
        m.row[3].v = _mm_add_ps(model->inputRest[BONE_FRONT_PLUS_X].row[3].v, _mm_mul_ps(dir.v, _mm_load1_ps(&t)));
        memcpy(out, &m, sizeof(CMatrix));
        return out;
    }
    case POINT_SIDE_MINUS_X:
    {
        CVec4 dir;
        dir.v = _mm_sub_ps(model->inputRest[BONE_REAR_MINUS_X].row[3].v, model->inputRest[BONE_FRONT_MINUS_X].row[3].v);
        dir.Normalise();
        __m128 sq = _mm_mul_ps(_mm_sub_ps(model->inputRest[BONE_FRONT].row[3].v, model->inputRest[BONE_FRONT_MINUS_X].row[3].v), dir.v);
        __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
        __m128 len = _mm_add_ss(sq, yzwx);
        __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
        len = _mm_add_ss(len, zwxy);
        float d;
        _mm_store_ss(&d, len);
        m.row[0].v = g_vecX.v;
        m.row[1].v = g_vecY.v;
        m.row[2].v = g_vecZ.v;
        float t = d;
        m.row[3].v = _mm_add_ps(model->inputRest[BONE_FRONT_MINUS_X].row[3].v, _mm_mul_ps(dir.v, _mm_load1_ps(&t)));
        memcpy(out, &m, sizeof(CMatrix));
        return out;
    }
    default:
        memcpy(out, &model->inputRest[g_pointBone[part]], sizeof(CMatrix));
        return out;
    }
}
#pragma inline_depth()

// FUNCTION: 0x00128830
// Marks the part of the given type as bent: it is then drawn with the matrices of its pieces (partPairA).
void SCarPartFx::MarkPart(int id)
{
    int idx = FindPartId(model, id);
    if (idx >= 0)
        damage->partFlags[idx] = 1;
}

#pragma inline_depth(0)                 // the game calls CVec4::Length (0x13C10) out of line here
// FUNCTION: 0x00128860
// The matrix of one of the seven points as the car is now. The two sides (2 and 3) follow bone 3: its shift in x, and its
// width (the length of its row 0). The others are bones.
CMatrix SCarPartFx::PointMatrix(int part)
{
    CMatrix m;
    switch (part) {
    case POINT_SIDE_PLUS_X:
    {
        m.row[0].v = g_vecX.v;
        m.row[1].v = g_vecY.v;
        m.row[2].v = g_vecZ.v;
        memcpy(&m.row[3], &sidePlusRest, sizeof(CVec4));
        float len = damage->partInput[BONE_FRONT].row[0].Length();
        float ref = model->inputRest[BONE_FRONT].row[3].x;
        // Must be a reference: it keeps the calls of PointMatrix whose result SidewaysDeformation does not use.
        float &x = m.row[3].x;
        x = (1.0f - len) * (ref - x) + (damage->partInput[BONE_FRONT].row[3].x + x);
        return m;
    }
    case POINT_SIDE_MINUS_X:
    {
        m.row[0].v = g_vecX.v;
        m.row[1].v = g_vecY.v;
        m.row[2].v = g_vecZ.v;
        memcpy(&m.row[3], &sideMinusRest, sizeof(CVec4));
        float len = damage->partInput[BONE_FRONT].row[0].Length();
        float ref = model->inputRest[BONE_FRONT].row[3].x;
        float &x = m.row[3].x;
        x = (1.0f - len) * (ref - x) + (damage->partInput[BONE_FRONT].row[3].x + x);
        return m;
    }
    default:
        return damage->partInput[g_pointBone[part]];
    }
}
#pragma inline_depth()

// FUNCTION: 0x001289b0
// Where one of the seven points is on the undamaged car.
CVec4 SCarPartFx::PointPos(int part)
{
    CONV_STACK_THIS();
    switch (part) {
    case POINT_SIDE_PLUS_X:
        return sidePlusRest;
    case POINT_SIDE_MINUS_X:
        return sideMinusRest;
    default:
        return model->inputRest[g_pointBone[part]].row[3];
    }
}

// CVec4::NormaliseLength 0x2C0D0's body, which the game expands inline in NearestParts.
#include "core/normaliseone.h"
static __forceinline float NormaliseLengthInl(CVec4 *d)
{
    __m128 sq = _mm_mul_ps(d->v, d->v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    len = _mm_sqrt_ss(len);
    float length;
    _mm_store_ss(&length, len);
    __m128 inv = _mm_div_ss(NormaliseLengthOne(), len);
    d->v = _mm_mul_ps(d->v, _mm_shuffle_ps(inv, inv, 0));
    return length;
}

// FUNCTION: 0x00128a20
// Finds the two of the points 0..5 (not the roof, 6) that are nearest to pos, and the share of the nearest in a hit at pos
// (*t): 1 when pos lies beyond it, 0 beyond the second, in between by the place on the line that joins them.
// The two points and their distances must stay arrays.
void SCarPartFx::NearestParts(CVec4 *pos, signed char *nearA, signed char *nearB, float *t)
{
    CONV_STACK(pos);
    int nearest[2] = {7, 7};
    float distSq[2] = {3.402823466e+38f, 3.402823466e+38f};
    for (int i = 0; i < 7; i++) {
        if (i != POINT_ROOF) {
            CVec4 diff = Vec4Sub(PointMatrix(i).row[3], *pos);
            float d = LengthSq(diff);
            if (distSq[0] > d) {
                nearest[1] = nearest[0];
                distSq[1] = distSq[0];
                nearest[0] = i;
                distSq[0] = d;
            } else if (d < distSq[1]) {
                nearest[1] = i;
                distSq[1] = d;
            }
        }
    }
    *nearA = (signed char)nearest[0];
    *nearB = (signed char)nearest[1];
    CVec4 pa;
    CVec4 pb;
    CVec4 dir;
    // MATCH_VOLATILE: *nearB must be read again after the first PointMatrix call. Must stay one comma expression.
    pa = PointMatrix(*nearA).row[3], pb = PointMatrix(*(MATCH_VOLATILE signed char *)nearB).row[3], dir.v = _mm_sub_ps(pa.v, pb.v);
    float len = NormaliseLengthInl(&dir);
    float pastA = Vec4Sub(*pos, pa).Dot(dir);
    float pastB = Vec4Sub(*pos, pb).Dot(dir);
    if (pastA < 0.0f && pastB > 0.0f)
        *t = pastB / len;
    else if (pastA > 0.0f)
        *t = 1.0f;
    else
        *t = 0.0f;
}

// FUNCTION: 0x00128c30
// Where the crushable end of the car begins: the point partScale away from bone 3 (`atFront`, the front end) or bone 0 (the rear
// end) along the bone's row 2, raised by a share of the height between that bone and the roof's (7 or 6).
// fromModel: on the undamaged car, else as the car is now.
// model and damage must be read at every use, without locals, and the y offset must stay one `+=` of a ternary.
CVec4 SCarPartFx::PartAnchor(bool atFront, unsigned char fromModel)
{
    int idx, other;
    if (atFront) {
        other = BONE_ROOF_FRONT;
        idx = BONE_FRONT;
    } else {
        other = BONE_ROOF_REAR;
        idx = BONE_REAR;
    }
    CVec4 v;
    if (fromModel) {
        CVec4 t = model->inputRest[idx].row[2] * model->partScale[idx];
        v.v = _mm_add_ps(model->inputRest[idx].row[3].v, t.v);
    } else {
        CVec4 t = damage->partInput[idx].row[2] * model->partScale[idx];
        v.v = _mm_add_ps(damage->partInput[idx].row[3].v, t.v);
    }
    float d = model->inputRest[other].row[3].y - model->inputRest[idx].row[3].y;
    v.y += atFront ? d * krFrontAnchorShare : d * krPartHalf;
    return v;
}
extern CVec4F g_boxScaleDefault;  // 0x0040AEE0 (0.2, 2, 0.5)
extern CVec4F g_boxScale6;  // 0x0040AEF0 (0, 0.5, 0)
extern CVec4F g_boxScale45;  // 0x0040AF00 (0.75, 2, 0.6)
extern CVec4F g_boxScale23;  // 0x0040AF10 (0.75, 1, 1)
extern CVec4F g_boxScaleB;  // 0x0040AF20 (0.9, 0.9, 0.9)
extern CVec4F g_boxScaleB6;  // 0x0040AF30 (0, 0.7, 0)
extern CVec4F g_boxScaleOne;  // 0x0040AF90 (1, ...)

// SCarPartFx::PartAnchor(atFront, true) again; GetBox must use this copy.
static __forceinline CVec4 ModelAnchor(SCarPartFx *e, bool atFront, unsigned char fromModel = 1)
{
    int idx, other;
    if (atFront) {
        other = BONE_ROOF_FRONT;
        idx = BONE_FRONT;
    } else {
        other = BONE_ROOF_REAR;
        idx = BONE_REAR;
    }
    CVec4 v;
    if (fromModel) {
        CVec4 t = e->model->inputRest[idx].row[2] * e->model->partScale[idx];
        v.v = _mm_add_ps(e->model->inputRest[idx].row[3].v, t.v);
    } else {
        CVec4 t = e->damage->partInput[idx].row[2] * e->model->partScale[idx];
        v.v = _mm_add_ps(e->damage->partInput[idx].row[3].v, t.v);
    }
    float d = e->model->inputRest[other].row[3].y - e->model->inputRest[idx].row[3].y;
    v.y += atFront ? d * krFrontAnchorShare : d * krPartHalf;
    return v;
}

// The scale for the inner corner of a point's box, for cars of the weight classes 0 and 2.
static __forceinline __m128 PartBoxScale(int part)
{
    if (part == POINT_REAR_PLUS_X || part == POINT_REAR_MINUS_X)
        return g_boxScale45.v;
    if (part == POINT_SIDE_PLUS_X || part == POINT_SIDE_MINUS_X)
        return g_boxScale23.v;
    if (part == POINT_ROOF)
        return g_boxScale6.v;
    return g_boxScaleDefault.v;
}

// How far one of the seven points can be pushed: the box between a place outside its rest place (`anchor`) and a copy of
// the rest place scaled per axis. The scale depends on the point and on the weight class (weightClass). Most scales bring the
// place nearer the middle of the car, but g_boxScaleDefault doubles the height of a front corner. The corners of an end can go as
// far in as where that end begins (ModelAnchor), and the height of a rear corner follows from that way, not from the scale.
// In the result .max holds the greater coordinates and .min the smaller.
// For weight class 3 the scale is 1: the corners can still go in to where the end begins, the other points cannot move.
// Used by GetBox and with `Split` by DentBody, UpdatePartStates and UpdateWearLevel. The weight classes 0 and 2 must each have
// their own arm.
template <bool Split>
static __forceinline void GetBoxFrom(SCarPartFx *self, int part, const CVec4 &anchor, CDebugBox *out)
{
    CVec4 pos;
    pos = anchor;
    __m128 scale;
    switch (self->weightClass) {
    case HIT_WEIGHT_CAR:
        scale = PartBoxScale(part);
        break;
    case HIT_WEIGHT_LONG:
        if (part == POINT_ROOF)
            scale = g_boxScaleB6.v;
        else
            scale = g_boxScaleB.v;
        break;
    case HIT_WEIGHT_2:
        scale = PartBoxScale(part);
        break;
    default:
        scale = g_boxScaleOne.v;
        break;
    }
    CVec4 ext;
    ext.v = _mm_mul_ps(pos.v, scale);
    SCarPartFx *e = self;
    // A corner goes in to where its end of the car begins, whatever the scale says.
    switch (part) {
    case POINT_FRONT_PLUS_X:
    case POINT_FRONT_MINUS_X:
    {
        CVec4 a = ModelAnchor(e, true);
        ext.z = a.z;
        break;
    }
    case POINT_REAR_PLUS_X:
    case POINT_REAR_MINUS_X:
    {
        CVec4 a = ModelAnchor(e, false);
        ext.z = a.z;
        ext.y = (pos.z - a.z) * krPartHalf + pos.y;
        break;
    }
    }
    // The other side of the box lies outside the rest place: by 1.4 times the way in x, by half the way in y.
    pos.x = (pos.x - ext.x) * 1.4f + pos.x;
    if (part != POINT_ROOF)
        pos.y = (pos.y - ext.y) * krPartHalf + pos.y;
    out->max = pos;
    out->min = ext;
    // HAND-ASM: the min/max of the two corners (0x128EDC); the sorted corners swap places.
#if defined(_M_IX86)
    CVec4 lo, hi;
    if (Split) {
        // The form for 0x12EBA0: each asm block must have its own scope with its own pb and pa, pb first.
        {
            const CDebugBox *pb = out;
            const CVec4 *pa = &out->min;
            __asm
            {
                mov     esi, pa
                mov     edi, pb
                movaps  xmm0, [esi]
                minps   xmm0, [edi]
                movaps  lo, xmm0
            }
        }
        {
            const CDebugBox *pb = out;
            const CVec4 *pa = &out->min;
            __asm
            {
                mov     esi, pa
                mov     edi, pb
                movaps  xmm0, [esi]
                maxps   xmm0, [edi]
                movaps  hi, xmm0
            }
        }
    } else {
        const CVec4 *pa = &out->min;
        __asm
        {
            mov     esi, pa
            mov     edi, out
            movaps  xmm0, [esi]
            minps   xmm0, [edi]
            movaps  lo, xmm0
        }
        pa = &out->min;
        __asm
        {
            mov     esi, pa
            mov     edi, out
            movaps  xmm0, [esi]
            maxps   xmm0, [edi]
            movaps  hi, xmm0
        }
    }
    out->min = lo;
    out->max = hi;
#else
    CVec4 lo, hi;
    lo.v = _mm_min_ps(out->min.v, out->max.v);
    hi.v = _mm_max_ps(out->min.v, out->max.v);
    out->min = lo;
    out->max = hi;
#endif
}

// FUNCTION: 0x00128D40
// The box in which one of the seven points can move (see GetBoxFrom).
void SCarPartFx::GetBox(int part, CDebugBox *out)
{
    CVec4 p;
    p = PointPos(part);
    GetBoxFrom<false>(this, part, p, out);
}

// FUNCTION: 0x00128fe0
// Works out the matrix of bone `part` that deforms the car's vertices, after the bone has moved.
void PosePart(SCarPartFx *fx, int part)
{
    CMatrix m = fx->model->partRest[part] * fx->damage->partInput[part];
    fx->damage->partResult[part] = m;
}

#pragma inline_depth(0)                 // the game calls CVec4::Normalise / operator*= out of line here
// FUNCTION: 0x00129040
// Moves one of the points 0..5. A corner is a bone and gets the matrix; the roof (6) is ignored. When a side (2 or 3) moves,
// the cabin between the two sides gets another width and centre: its four bones (3, 0, 7, 6) are set in x midway between
// the sides, their row 0 is scaled by the new width against the old, and their matrices are worked out again.
void SCarPartFx::SetPointMatrix(int part, const CMatrix *m)
{
    CONV_STACK_THIS();
    switch (part) {
    case POINT_FRONT_PLUS_X:
    case POINT_FRONT_MINUS_X:
    case POINT_REAR_PLUS_X:
    case POINT_REAR_MINUS_X:
        {
            CMatrix *dst = &damage->partInput[g_pointBone[part]];
            dst->row[0].v = m->row[0].v;
            dst->row[1].v = m->row[1].v;
            dst->row[2].v = m->row[2].v;
            dst->row[3].v = m->row[3].v;
        }
        return;
    case POINT_SIDE_PLUS_X:
    case POINT_SIDE_MINUS_X:
    {
        // The width of the cabin now against that of the undamaged car.
        CVec4 sidePlus = sidePlusRest;
        CVec4 otherSide = sideMinusRest;         // must be one variable for this and for the present place of the other side
        float restWidth = sidePlus.x - otherSide.x;
        float otherX, width;
        if (part == POINT_SIDE_PLUS_X) {
#if defined(_M_IX86) && _MSC_VER < 1400
            const CVec4 *pp = &PointMatrix(POINT_SIDE_MINUS_X).row[3];
#else
            const CMatrix &ppRef = PointMatrix(POINT_SIDE_MINUS_X);       // a reference keeps the temporary alive
            const CVec4 *pp = &ppRef.row[3];
#endif
            otherSide.v = pp->v;
            otherX = otherSide.x;
            width = m->row[3].x - otherX;
        } else {
#if defined(_M_IX86) && _MSC_VER < 1400
            const CVec4 *pp = &PointMatrix(POINT_SIDE_PLUS_X).row[3];
#else
            const CMatrix &ppRef = PointMatrix(POINT_SIDE_PLUS_X);
            const CVec4 *pp = &ppRef.row[3];
#endif
            otherSide.v = pp->v;
            otherX = otherSide.x;
            width = otherX - m->row[3].x;
        }
        float middle = (otherX + m->row[3].x) * krPartHalf;
        float widthScale = width / restWidth;
        // The bones of the cabin go to its new middle and are made as wide.
        damage->partInput[BONE_FRONT].row[3].x = middle;
        damage->partInput[BONE_REAR].row[3].x = middle;
        damage->partInput[BONE_ROOF_FRONT].row[3].x = middle;
        damage->partInput[BONE_ROOF_REAR].row[3].x = middle;
        {
            SCarDamage *pose = damage;
            CVec4 v;
            v.v = pose->partInput[BONE_FRONT].row[0].v;
            v.Normalise();
            v *= widthScale;
            pose->partInput[BONE_FRONT].row[0].v = v.v;
        }
        {
            SCarDamage *pose = damage;
            CVec4 v;
            v.v = pose->partInput[BONE_REAR].row[0].v;
            v.Normalise();
            v *= widthScale;
            pose->partInput[BONE_REAR].row[0].v = v.v;
        }
        {
            SCarDamage *pose = damage;
            CVec4 v;
            v.v = pose->partInput[BONE_ROOF_FRONT].row[0].v;
            v.Normalise();
            v *= widthScale;
            pose->partInput[BONE_ROOF_FRONT].row[0].v = v.v;
        }
        {
            SCarDamage *pose = damage;
            CVec4 v;
            v.v = pose->partInput[BONE_ROOF_REAR].row[0].v;
            v.Normalise();
            v *= widthScale;
            pose->partInput[BONE_ROOF_REAR].row[0].v = v.v;
        }
        PosePart(this, BONE_FRONT);
        PosePart(this, BONE_REAR);
        PosePart(this, BONE_ROOF_FRONT);
        PosePart(this, BONE_ROOF_REAR);
        break;
    }
    }
}
#pragma inline_depth()

// FUNCTION: 0x001292b0
// v clamped between bounds[1] (lower) and bounds[0] (upper).
// HAND-ASM: 0x1292C1; must stay written out, not Vec4Max / Vec4Min of collisionhull.h.
CVec4 ClampToBounds(const CVec4 *v, const CVec4 *bounds)
{
#if defined(_M_IX86)
    const CVec4 *lower = bounds + 1;
    CVec4 raised;                       // no lower than the lower bound
    __asm
    {
        mov     esi, lower
        mov     edi, v
        movaps  xmm0, [esi]
        maxps   xmm0, [edi]
        movaps  raised, xmm0
    }
    CVec4 copy = raised;
    const CVec4 *copyPtr = &copy;
    CVec4 clamped;
    __asm
    {
        mov     esi, bounds
        mov     edi, copyPtr
        movaps  xmm0, [esi]
        minps   xmm0, [edi]
        movaps  clamped, xmm0
    }
    return clamped;
#else
    CVec4 clamped;
    clamped.v = _mm_min_ps(bounds[0].v, _mm_max_ps(bounds[1].v, v->v));
    return clamped;
#endif
}

// FUNCTION: 0x00129340 MovePointClamped
// Moves one of the points by dir * t, but not out of its box (`bounds`).
// The reference to the translation row must stay.
void SCarPartFx::MovePointClamped(int part, const CVec4 *dir, float t, const CVec4 *bounds)
{
    CMatrix m;
    m = PointMatrix(part);
    CVec4 &p = m.row[3];
    p += *dir * t;
    p = ClampToBounds(&p, bounds);
    SetPointMatrix(part, &m);
}

// FUNCTION: 0x001293d0 ?AimPartAt@@YGXHPAUSCarPartFx@@PBUCVec4@@@Z
// Turns bone `part` so that its row 2 points from its place at v, with the same up row and the same lengths of the rows.
// origin must be read before up.
void __stdcall AimPartAt(int part, SCarPartFx *fx, const CVec4 *v)
{
    CONV_STACK(fx); CONV_STACK(v);
    SCarDamage *pose = fx->damage;
    CVec4 origin;
    origin.v = pose->partInput[part].row[3].v;
    CVec4 up;
    up.v = pose->partInput[part].row[1].v;
    CVec4 dir;
    dir.v = _mm_sub_ps(v->v, origin.v);
    float len0 = pose->partInput[part].row[0].Length();
    float len2 = pose->partInput[part].row[2].Length();
    float len1 = up.NormaliseLength();
    dir.Normalise();
    CMatrix m = LookBasisCall(dir, up);
    m.row[3].v = origin.v;
    CMatrix tmp = m;
    pose->partInput[part] = tmp;
    fx->damage->partInput[part].row[0] *= len0;
    fx->damage->partInput[part].row[1] *= len1;
    fx->damage->partInput[part].row[2] *= len2;
}

// FUNCTION: 0x001295b0 RotateAbout
// b applied to m about origin: the translation row is taken relative to origin first, then put back.
CMatrix __stdcall RotateAbout(const CMatrix *m, const CMatrix *b, const CVec4 *origin)
{
    CMatrix a;
    a = *m;
    CVec4 *c0 = a.row;
    c0[3].v = _mm_sub_ps(c0[3].v, origin->v);
    a = a * *b;
    c0[3].v = _mm_add_ps(c0[3].v, origin->v);
    return a;
}

// FUNCTION: 0x00129640 ?RotateMatrixAbout@@YG?AUCMatrix@@PBU1@MPBUCVec4@@M@Z
// m's rotation part times Rotation(axis, angle); the translation is m's, moved by k along m's row 2 and back by
// k along the result's row 2 (a turn about the point k ahead on row 2). The callers pass k = 0.
CMatrix __stdcall RotateMatrixAbout(const CMatrix *m, float angle, const CVec4 *axis, float k)
{
    CMatrix rot;
    rot = CMatrix::Rotation(*axis, angle);
    CVec4 off = m->row[2] * k;
    CVec4 pos;
    pos.v = m->row[3].v;
    CMatrix r;
    r.row[0] = m->row[0];
    r.row[1] = m->row[1];
    r.row[2] = m->row[2];
    r.row[3].v = _mm_setzero_ps();
    CMatrix t = r * rot;
    r = t;
    CVec4 back = r.row[2];
    back *= k;
    r.row[3].v = _mm_sub_ps(_mm_add_ps(pos.v, off.v), back.v);
    return r;
}

extern CVec4F g_hingeAxisY;  // 0x0040AF70 (0, 1, 0, 0) (.data)
static __forceinline float AbsInline(float x) { return Abs(x); }   // inline asm in the game even where Length is a call

extern CVec4F g_hingeAxisZ;  // 0x0040AF80 (.data; second axis vector after g_hingeAxisY)

// SCarPartFx::PointPos (0x1289B0) again, for IsRoofDown.
static __forceinline CVec4 RoofPointPos(SCarPartFx *dyn, int part)
{
    SCarPartFx *fx = dyn;
    if (part == POINT_SIDE_PLUS_X)
        return fx->sidePlusRest;
    if (part == POINT_SIDE_MINUS_X)
        return fx->sideMinusRest;
    return fx->model->inputRest[g_pointBone[part]].row[3];
}

// The box in which the roof (point 6) can move, as GetBox (0x128D40) builds it: box[0] the high corner, box[1] the low one.
static __forceinline void RoofBox(SCarPartFx *dyn, const CVec4 &pos, CVec4 *box)
{
    CVec4 p;
    p = pos;
    __m128 scale;
    switch (dyn->weightClass) {
    case HIT_WEIGHT_CAR:
    case HIT_WEIGHT_2:
        scale = g_boxScale6.v;
        break;
    case HIT_WEIGHT_LONG:
        scale = g_boxScaleB6.v;
        break;
    default:
        scale = g_boxScaleOne.v;
        break;
    }
    CVec4 e;
    e.v = _mm_mul_ps(pos.v, scale);
    p.x = (p.x - e.x) * kOnePoint4 + p.x;
    box[0] = p;
    box[1] = e;
    CVec4 lo = Vec4Min(box[1], box[0]);
    CVec4 hi = Vec4Max(box[1], box[0]);
    box[1] = lo;
    box[0] = hi;
}
extern CVec4F g_hingeAxisY;  // 0x0040AF70
extern CVec4F g_hingeAxisZ;  // 0x0040AF80

// FUNCTION: 0x00129770 ?IsRoofDown@SCarPartFx@@QAE_NXZ
// True when the roof has been pressed down as far as it goes.
bool SCarPartFx::IsRoofDown()
{
    CVec4 box[2];
    RoofBox(this, RoofPointPos(this, POINT_ROOF), box);
    CMatrix pose = damage->partInput[g_pointBone[POINT_ROOF]];
    CVec4 position;
    position = pose.row[3];
    if (position.y > box[1].y)
        return false;
    return true;
}

// The index of the first part with type id `id`, or -1 (0x129FF0, 0x1298B0).
static inline int FindPartIdN(const SCarPartModel *model, int count, int id)
{
    for (int i = 0; i < count; i++) {
        if (model->partType[i] == id)
            return i;
    }
    return -1;
}

static __forceinline CVec4 SlotPos(SCarPartFx *fx, int part)
{
    return fx->model->inputRest[g_pointBone[part]].row[3];
}

// The height of the roof's two bones; must be a helper.
static inline void SetRoofHeight(SCarPartFx *fx, float y)
{
    fx->damage->partInput[BONE_ROOF_FRONT].row[3].y = y;
    fx->damage->partInput[BONE_ROOF_REAR].row[3].y = y;
}

// The second of a part's two matrices in an array with a pair for each part.
// ONLY-MATCHING: `off` is the pair's place in bytes; with an index the operands of the address change places.
#define OUTER_PIECE(pairs, off) ((CMatrix *)((char *)(pairs) + (off)) + 1)

// The height of a part's outer piece; must be a helper.
static inline void SetPartH(SCarDamage *pose, int off, float h)
{
    OUTER_PIECE(pose->partPairB, off)->row[3].y = h;
}

// FUNCTION: 0x001298b0 ?DeformRoof@SCarPartFx@@QAEXM@Z
// Presses the roof down by t metres (0..1), but not below its box. The upper pieces of the two doors (types 0 and 1), if
// the doors are still in place, sink in proportion. Adds a quarter of t to the car's wear, with the sound of the windscreen
// and of a large part.
void SCarPartFx::DeformRoof(float t)
{
    CONV_STACK_THIS();
    float amount = ClampF(t, 0.0f, krPartFullOpen);
    float press = ClampF(t, 0.0f, krPartFullOpen);
    damage->deformed = 1;
    CVec4 box[2];
    RoofBox(this, SlotPos(this, POINT_ROOF), box);
    damage->wear = press * 0.25f + damage->wear;
    float y = MaxF(damage->partInput[BONE_ROOF_FRONT].row[3].y - press, box[1].y);
    SetRoofHeight(this, y);
    // The upper piece of each door that is still in its place sinks with the roof.
    int i, k, off;
    float ratio;
    {
        SCarPartModel *undamaged = model;
        SCarDamage *pose = damage;
        ratio = pose->partInput[BONE_ROOF_FRONT].row[3].y / undamaged->inputRest[BONE_ROOF_FRONT].row[3].y;
        i = -1;
        for (k = 0; k < undamaged->numParts; k++) {
            if (undamaged->partType[k] == PARTTYPE_DOOR_PLUS_X) {
                i = k;
                break;
            }
        }
        if (i >= 0) {
            unsigned char state = damage->partState[i];
            if (state == PART_ATTACHED || state == PART_LOOSE) {
                off = i * sizeof(CMatrix[2]);
                SetPartH(damage, off, OUTER_PIECE(model->pairRest, off)->row[3].y * ratio);
                CMatrix r = *OUTER_PIECE(model->partRest + 8, off) * damage->partPairB[i * 2 + 1];
                CMatrix &d = damage->partPairA[i * 2 + 1];
                d.row[0] = r.row[0];
                d.row[1] = r.row[1];
                d.row[2] = r.row[2];
                d.row[3] = r.row[3];
                int j = FindPartIdN(model, model->numParts, PARTTYPE_DOOR_PLUS_X);
                // ONLY-MATCHING: `&r` is always true; the test must stay for the match.
                if (j >= 0 && &r)
                    damage->partFlags[j] = 1;
            }
        }
    }
    {
        SCarPartModel *undamaged = model;
        i = -1;
        for (k = 0; k < undamaged->numParts; k++) {
            if (undamaged->partType[k] == PARTTYPE_DOOR_MINUS_X) {
                i = k;
                break;
            }
        }
        if (i >= 0) {
            SCarDamage *pose = damage;
            unsigned char state = pose->partState[i];
            if (state == PART_ATTACHED || state == PART_LOOSE) {
                off = i * sizeof(CMatrix[2]);
                OUTER_PIECE(pose->partPairB, off)->row[3].y = OUTER_PIECE(undamaged->pairRest, off)->row[3].y * ratio;
                CMatrix r = *OUTER_PIECE(model->partRest + 8, off) * damage->partPairB[i * 2 + 1];
                CMatrix &d = damage->partPairA[i * 2 + 1];
                d.row[0] = r.row[0];
                d.row[1] = r.row[1];
                d.row[2] = r.row[2];
                d.row[3] = r.row[3];
                int j = FindPartIdN(model, model->numParts, PARTTYPE_DOOR_MINUS_X);
                if (j >= 0)
                    damage->partFlags[j] = 1;
            }
        }
    }
    PosePart(this, BONE_ROOF_FRONT);
    PosePart(this, BONE_ROOF_REAR);
    // The sound: the windscreen breaks if it was strong enough.
    if (amount > 0.0f) {
        const CVec4 *pos = &def->m.row[3];
        float level = amount * 40.0f;
        if (g_ambientBank) {
            if (level > g_trackAudio.m_glassWindscreenMin)
                g_trackAudio.PlayGlassWindscreen(pos, *(void **)&level, false);
            g_trackAudio.PlayLargePartDeform(pos, level);
        }
    }
}

// A matrix copy; must go row by row through CVec4::operator=.
static __forceinline void CopyMatrixRows(CMatrix *dst, const CMatrix &src)
{
    dst->row[0] = src.row[0];
    dst->row[1] = src.row[1];
    dst->row[2] = src.row[2];
    dst->row[3] = src.row[3];
}

#ifndef PF_ROWS
#define PF_ROWS(dst, src) { const CVec4 *s_ = (const CVec4 *)(src); CVec4 *d_ = (CVec4 *)(dst);     d_[0].v = s_[0].v; d_[1].v = s_[1].v; d_[2].v = s_[2].v; d_[3].v = s_[3].v; }
#endif

// FUNCTION: 0x00129d00
// Bends a door (type 0 or 1, one on each side) in the middle: its two pieces, one above the other, turn against each other
// about z. Each call bends them by 40 * intensity degrees more than they are (`angle`, measured from the upright), up to 20 each.
// Adds to the door's wear. The sound is that of the side windows and of a large part; none for a loudness of 0.
void SCarPartFx::DeformDoor(int type, float loudness, float intensity)
{
    CONV_STACK(type);
    CONV_STACK(loudness);
    float sideAngle;
    if (type == PARTTYPE_DOOR_PLUS_X)
        sideAngle = -krPartSwingAngle;
    else if (type == PARTTYPE_DOOR_MINUS_X)
        sideAngle = kTwenty;
    else
        return;
    float amount = sideAngle * intensity * krPartSwingScale;
    int i = FindPartId(model, type);
    if (i == -1)
        return;
    float *wear = &damage->partWear[i];
    *wear = intensity * 0.25f + *wear;
    float angle = SignedAngleAbout(&g_hingeAxisY, &damage->partPairB[i * 2].row[2], &g_hingeAxisZ);
    if (angle > 180.0f)
        angle -= 360.0f;
    float missing = amount - angle;
    float lim = ClampF(missing, -krPartSwingAngle, kTwenty);
#define PF_ROWS(dst, src) { const CVec4 *s_ = (const CVec4 *)(src); CVec4 *d_ = (CVec4 *)(dst);     d_[0].v = s_[0].v; d_[1].v = s_[1].v; d_[2].v = s_[2].v; d_[3].v = s_[3].v; }
    CVec4 keep0;
    keep0.v = damage->partPairB[i * 2].row[3].v;
    CopyMatrixRows(&damage->partPairB[i * 2],
                   RotateMatrixAbout(&model->pairRest[i * 2], -lim, &g_hingeAxisZ, 0));
    damage->partPairB[i * 2].row[3].v = keep0.v;
    CVec4 keep1;
    keep1.v = damage->partPairB[i * 2 + 1].row[3].v;
    CopyMatrixRows(&damage->partPairB[i * 2 + 1],
                   RotateMatrixAbout(&model->pairRest[i * 2 + 1], lim, &g_hingeAxisZ, 0));
    damage->partPairB[i * 2 + 1].row[3].v = keep1.v;
    {
        CMatrix move0 = model->partRest[8 + i * 2] * damage->partPairB[i * 2];
        PF_ROWS(&damage->partPairA[i * 2], &move0);
    }
    {
        CMatrix move1 = model->partRest[8 + i * 2 + 1] * damage->partPairB[i * 2 + 1];
        PF_ROWS(&damage->partPairA[i * 2 + 1], &move1);
    }
    MarkPart(type);
    if (loudness > 0.0f) {
        const CVec4 *pos = &def->m.row[3];
        if (g_ambientBank) {
            if (loudness > g_trackAudio.m_glassSidesMin)
                g_trackAudio.PlayGlassSides(pos, *(void **)&loudness, false);
            g_trackAudio.PlayLargePartDeform(pos, loudness);
        }
    }
}

// FUNCTION: 0x00129FF0
// How the bonnet (type 4) must fold because the front bumper (type 2) has been pushed back. Compares the distance from the
// bonnet's hinge to the middle of the bumper with that on the undamaged car: returns the new length of the bonnet
// (`scale` is the old one), zOut how much less far forward the bumper is, angleOut the angle about the vertical by
// which the bumper has turned, in degrees. `squash`: counts the distance forward as a tenth shorter. 0 when the car has
// not both parts or the bonnet is gone.
float SCarPartFx::GetBonnetFold(float scale, unsigned char squash, float *zOut, float *angleOut)
{
    CONV_STACK_THIS();
    SCarPartModel *undamaged = model;
    int count = undamaged->numParts;
    int idxA = FindPartIdN(undamaged, count, PARTTYPE_BONNET);
    int idxB = FindPartIdN(undamaged, count, PARTTYPE_FRONT_BUMPER);
    if (idxA < 0 || idxB < 0)
        return 0.0f;
    SCarDamage *pose = damage;
    if (pose->partState[idxA] == PART_FLYING)
        return 0.0f;
    *angleOut = SignedAngleAbout(&undamaged->partBase[idxB].row[0], &pose->partBase[idxB].row[0], &g_hingeAxisY);
    CVec4 posePt = Vec4Add(damage->partPairB[idxB * 2].row[3], damage->partPairB[idxB * 2 + 1].row[3]) * kHalf;
    CVec4 modelPt = Vec4Add(model->pairRest[idxB * 2].row[3], model->pairRest[idxB * 2 + 1].row[3]) * kHalf;
    posePt.v = TransformPoint(damage->partBase[idxB], posePt).v;
    modelPt.v = TransformPoint(model->partBase[idxB], modelPt).v;
    const CVec4 &pivot = damage->partBase[idxA].row[3];
    posePt -= pivot;
    modelPt -= pivot;
    if (squash)
        posePt.z *= krPartSquash;
    *zOut = modelPt.z - posePt.z;
    float modelLen = modelPt.Length();
    if (Abs(modelLen) <= kNearZero)
        return 0.0f;
    return posePt.Length() * (scale / modelLen);
}

static __forceinline CVec4 ScaleVec(const CVec4 &a, float s)
{
    float t = s;
    CVec4 r;
    r.v = _mm_mul_ps(a.v, _mm_load1_ps(&t));
    return r;
}

// The two angles (degrees) at the base of the triangle with the sides a and b, a on the left; false if there is no such triangle.
static __forceinline bool TriangleAngles(float a, float b, float base, float *angA, float *angB)
{
    if (base <= 0.0f)
        return false;
    float x = ((a * a - b * b) / base + base) * 0.5f;      // must be a number, not krPartHalf
    float heightSq = a * a - x * x;
    if (heightSq < 0.0f)
        return false;
    float height = Sqrt(heightSq);
    *angA = ATan2(height, x) * 57.29578f;
    *angB = ATan2(height, base - x) * 57.29578f;
    return true;
}

// start + step * scale; must stay one expression.
static __forceinline CVec4 AddScaled(const CVec4 &start, const CVec4 &step, float scale)
{
    float factor = scale;
    CVec4 sum;
    sum.v = _mm_add_ps(start.v, _mm_mul_ps(step.v, _mm_load1_ps(&factor)));
    return sum;
}
static __forceinline void AddScaled(CMatrix &d, const CMatrix &s, float w)
{
    d.row[0] += s.row[0] * w;
    d.row[1] += s.row[1] * w;
    d.row[2] += s.row[2] * w;
    d.row[3] += s.row[3] * w;
}

// FUNCTION: 0x0012a210
// Folds the bonnet (type 4), which is made of two pieces, one behind the other. Its ends must fit into the length that
// GetBonnetFold gives, so the pieces rise in the middle: the angles come from the triangle with the pieces' lengths and that
// length as its sides. The front piece also turns with the bumper, by at most 25 degrees. Adds to the bonnet's wear.
// No sound for a loudness of 0. `squash` as in GetBonnetFold.
void SCarPartFx::FoldBonnet(float intensity, float loudness, int squash)
{
    CONV_STACK(intensity);
    CONV_STACK(loudness);
    CONV_STACK(squash);
    int i = FindPartId(model, PARTTYPE_BONNET);
    if (i < 0)
        return;
    damage->partWear[i] += intensity * 0.25f;
    float length0 = damage->pairLength[i * 2];          // of the two pieces
    float length1 = damage->pairLength[i * 2 + 1];
    const CVec4 *poseA = &damage->partPairB[i * 2].row[3];
    CVec4 poseSpan;
    poseSpan.v = _mm_sub_ps(damage->partPairB[i * 2 + 1].row[3].v, poseA->v);
    float poseLen = poseSpan.Length();
    float modelLen = Sqrt(LengthSq(Vec4Sub(model->pairRest[i * 2 + 1].row[3], model->pairRest[i * 2].row[3])));
    if (poseLen > 0.0f) {
        // The angles of the undamaged bonnet, then the length into which it must fold now.
        float restAngle0, restAngle1;
        if (!TriangleAngles(length0, length1, modelLen, &restAngle0, &restAngle1))
            return;
        float shift;
        float angle;
        float len = GetBonnetFold(modelLen, (unsigned char)squash, &shift, &angle);
        if (len <= 0.0f) {
            len = (1.0f - intensity * 0.25f) * poseLen;
            float shortest = modelLen * krPartShortLink;
            if (len < shortest)
                len = shortest;
            angle = 0.0f;
        } else {
            if (angle > 180.0f)
                angle -= 360.0f;
        }
        float clamped = ClampF(angle, -25.0f, 25.0f);
        length0 = damage->pairLength[i * 2];
        length1 = damage->pairLength[i * 2 + 1];
        float angA, angB;
        if (!TriangleAngles(length0, length1, len, &angA, &angB))
            return;
        damage->pairLength[i * 2] = length0;
        damage->pairLength[i * 2 + 1] = length1;
        float cosine = ((modelLen * modelLen + len * len) - shift * shift) / (modelLen * len * 2.0f);
        cosine = ClampF(cosine, -1.0f, 1.0f);
        float acosDeg = ACosDeg(cosine);
        // Turns both pieces, the front one with the bumper too, and puts the front one where the rear one ends.
        CVec4 axis;
        axis.x = -1.0f;
        axis.y = 0.0f;
        axis.z = 0.0f;
        CVec4 keep0;
        keep0.v = damage->partPairB[i * 2].row[3].v;
        CopyMatrixRows(&damage->partPairB[i * 2],
                       RotateMatrixAbout(&model->pairRest[i * 2], angA - restAngle0 - acosDeg, &axis, 0));
        CopyMatrixRows(&damage->partPairB[i * 2 + 1],
                       RotateMatrixAbout(&model->pairRest[i * 2 + 1], restAngle1 - angB - acosDeg, &axis, 0));
        CopyMatrixRows(&damage->partPairB[i * 2 + 1],
                       RotateMatrixAbout(&damage->partPairB[i * 2 + 1], clamped, &g_hingeAxisY, 0));
        damage->partPairB[i * 2].row[3].v = keep0.v;
        CVec4 end;
        end = Vec4Sub(AddScaled(keep0, damage->partPairB[i * 2].row[2], length0),
                      ScaleVec(damage->partPairB[i * 2 + 1].row[2], length1));
        CVec4 out = end;                                // this extra copy must stay
        damage->partPairB[i * 2 + 1].row[3] = out;
    }
    CMatrix move0 = model->partRest[8 + i * 2] * damage->partPairB[i * 2];
    damage->partPairA[i * 2] = move0;
    CMatrix move1 = model->partRest[8 + i * 2 + 1] * damage->partPairB[i * 2 + 1];
    damage->partPairA[i * 2 + 1] = move1;
    MarkPart(PARTTYPE_BONNET);
    if (loudness > 0.0f)
        g_trackAudio.PlayBodyDeform(&def->m.row[3], loudness);
}

static __forceinline CVec4 CopyVec(const CVec4 &a)
{
    CVec4 r;
    r.v = a.v;
    return r;
}

static __forceinline float LengthOutOfLine(const CVec4 &v)
{
    float len;
#pragma inline_depth(0)                 // the game calls CVec4::Length (0x13C10) here
    len = v.Length();
#pragma inline_depth()
    return len;
}

// FUNCTION: 0x0012a8b0
// Bends the part of type `id` that lies across one end of the car, between the corner points cornerPlus and cornerMinus,
// after a hit of `strength` near corner `part`: turns both its pieces about the vertical, by 100 degrees a second in
// the direction that belongs to the corner, to at most 20 degrees; moves the pieces together as far as the two corners have
// come together; marks the part as bent. A quarter of `strength` is added to the part's wear.
void SCarPartFx::BendCrossPart(int id, int part, int cornerPlus, int cornerMinus, float strength)
{
    CONV_STACK(id); CONV_STACK(part); CONV_STACK(cornerPlus); CONV_STACK(cornerMinus); CONV_STACK(strength);
    CVec4 axis;
    axis.x = 0.0f;
    axis.y = 1.0f;
    axis.z = 0.0f;
    int i = FindPartId(model, id);
    if (i < 0)
        return;
    if (damage->partState[i] == PART_FLYING)
        return;
    damage->partWear[i] += strength * krPartWearShare;

    CVec4 d = Vec4Sub(PointMatrix(cornerMinus).row[3], CopyVec(PointMatrix(cornerPlus).row[3]));
    CVec4 span;
#if defined(_M_IX86) && _MSC_VER < 1400     // not for other compilers, which may reuse the first temporary's memory
    // ONLY-MATCHING: takes the addresses of the two temporary results, so that *posA is read first.
    const CVec4 *posA = &PointPos(cornerPlus);
    const CVec4 *posB = &PointPos(cornerMinus);
    span = Vec4Sub(*posB, *posA);
#else
    span = Vec4Sub(PointPos(cornerMinus), PointPos(cornerPlus));
#endif
    float t = ClampF(LengthOutOfLine(d) / LengthOutOfLine(span), 0.0f, 1.0f);

    // The two pieces: pairAngle[] holds their angles, partPairB[] their matrices.
    for (int k = 0; k < 2; k++) {
        float angle = damage->pairAngle[i * 2 + k];
        float step = g_frameTime * 100.0f;
        if (part == cornerPlus)
            angle -= step;
        else
            angle = step + angle;
        float lim = ClampF(angle, -krPartBendAngle, kTwenty);
        CopyMatrixRows(&damage->partPairB[i * 2 + k],
                       RotateMatrixAbout(&model->pairRest[i * 2 + k], lim, &axis, 0));
        damage->pairAngle[i * 2 + k] = lim;
    }
    {
        float f = t;
        CVec4 step = Vec4Sub(damage->partPairB[i * 2 + 1].row[3], damage->partPairB[i * 2].row[3]);
        step.v = _mm_mul_ps(step.v, _mm_load1_ps(&f));
        damage->partPairB[i * 2 + 1].row[3] = Vec4Add(damage->partPairB[i * 2].row[3], step);
    }
    for (int k = 0; k < 2; k++) {
        CMatrix r = model->partRest[8 + i * 2 + k] * damage->partPairB[i * 2 + k];
        damage->partPairA[i * 2 + k] = r;
    }
    int j = FindPartId(model, id);
    if (j >= 0)
        damage->partFlags[j] = 1;
}

// The next four bend the parts of types 5, 6, 3 (across the rear) and 2 (the front bumper) by a hit of `strength` near
// corner `part`, with a sound of `loudness`.
// FUNCTION: 0x0012ac00
void SCarPartFx::BendBoot(int part, float strength, float loudness)
{
    CONV_STACK(strength);
    CONV_STACK(loudness);
    BendCrossPart(PARTTYPE_BOOT, part, POINT_REAR_PLUS_X, POINT_REAR_MINUS_X, strength);
    if (loudness > 0.0f) {
        const CVec4 *pos = &def->m.row[3];
        if (g_ambientBank) {
            if (loudness > g_trackAudio.m_glassFrontMin)
                g_trackAudio.PlayGlassFront(pos, loudness, 0);
            g_trackAudio.PlayLargePartDeform(pos, loudness);
        }
    }
}

// FUNCTION: 0x0012ac70
void SCarPartFx::BendRear6(int part, float strength, float loudness)
{
    CONV_STACK(strength);
    CONV_STACK(loudness);
    BendCrossPart(PARTTYPE_REAR_6, part, POINT_REAR_PLUS_X, POINT_REAR_MINUS_X, strength);
    if (loudness > 0.0f && g_ambientBank)
        g_trackAudio.PlaySmallPartDeform(&def->m.row[3], loudness);
}

// FUNCTION: 0x0012acc0
// Unlike its siblings this one passes the strength, not the loudness, to the track audio; so does the original (0x12ACEC).
void SCarPartFx::BendRear3(int part, float strength, float loudness)
{
    CONV_STACK(strength);
    CONV_STACK(loudness);
    BendCrossPart(PARTTYPE_REAR_3, part, POINT_REAR_PLUS_X, POINT_REAR_MINUS_X, strength);
    if (loudness > 0.0f && g_ambientBank)
        g_trackAudio.PlaySmallPartDeform(&def->m.row[3], strength);
}

// FUNCTION: 0x0012ad10
void SCarPartFx::BendFrontBumper(int part, float strength, float loudness)
{
    CONV_STACK(strength);
    CONV_STACK(loudness);
    BendCrossPart(PARTTYPE_FRONT_BUMPER, part, POINT_FRONT_PLUS_X, POINT_FRONT_MINUS_X, strength);
    if (loudness > 0.0f && g_ambientBank)
        g_trackAudio.PlaySmallPartDeform(&def->m.row[3], loudness);
}

#pragma inline_depth(0)                 // the game calls CVec4::operator= (0x116A0) out of line here
static __forceinline void PeAssignOutOfLine(CVec4 &d, const CVec4 &s) { d = s; }
#pragma inline_depth()

// The rest position of a part in the model (PointPos's default case).
static __forceinline CVec4 ModelPartPos(const SCarPartFx *fx, int part)
{
    return fx->model->inputRest[g_pointBone[part]].row[3];
}

// FUNCTION: 0x0012ad60 ?DentBody@SCarPartFx@@QAEXPAUCCarEntity@@_KMM@Z
// Damage that a game mode does to the car by itself, without a hit (gamemodes/gamemode.cpp, when parts come off): presses the
// roof down a little and pushes the two rear corners forward. `duration` is not used.
void SCarPartFx::DentBody(CCarEntity *car, CgsID id, float intensity, float duration)
{
    CONV_STACK(id);
    CONV_STACK(intensity);
    CONV_STACK(duration);
    this->car = car;
    if (!car)
        return;
    damage = CarDamage(car);
    if (!damage)
        return;
    def = CarDef(car);
    if (!def)
        return;
    model = def->model;
    if (!model)
        return;
    if (intensity <= 0.0f)
        return;
    SCarPartFx *fx = this;
    SCarPartFx *parts = this;           // the same object
    fx->carId = id;
    fx->roofCrushed = 1;
    fx->damage->deformed = 1;
    parts->DeformRoof(intensity * krPartHitSwing);
    fx->hitStrength = intensity;
    PeAssignOutOfLine(fx->hitPos, Vec4Add(ModelPartPos(parts, POINT_REAR_PLUS_X), ModelPartPos(parts, POINT_REAR_MINUS_X)) * krPartHalf);
    CVec4 *dir = (CVec4 *)fx->hitDir;
    dir->x = 0.0f;
    dir->y = 0.0f;
    dir->z = 1.0f;
    {
        CDebugBox box4;
        GetBoxFrom<true>(this, POINT_REAR_PLUS_X, ModelPartPos(parts, POINT_REAR_PLUS_X), &box4);
        parts->MovePointClamped(POINT_REAR_PLUS_X, dir, fx->hitStrength * 0.012f, &box4.max);
        CDebugBox box5;
        GetBoxFrom<true>(this, POINT_REAR_MINUS_X, ModelPartPos(parts, POINT_REAR_MINUS_X), &box5);
        parts->MovePointClamped(POINT_REAR_MINUS_X, dir, fx->hitStrength * 0.012f, &box5.max);
    }
    PosePart(parts, BONE_REAR_PLUS_X);
    PosePart(parts, BONE_REAR_MINUS_X);
}

// FUNCTION: 0x0012b280
// Bends part number `part` of the car by the function for its type, eight times in a row. Used by the road rages
// (gamemodes/gamemode.cpp) on the local player's car before a part comes off; they pass a time for the loudness, 0.5.
void SCarPartFx::BendPart(CCarEntity *car, int part, float intensity, float loudness)
{
    CONV_STACK(part);
    CONV_STACK(intensity);
    CONV_STACK(loudness);
    this->car = car;
    if (!car)
        return;
    // Each pointer must be stored and then read from its member.
    damage = CarDamage(car);
    if (!damage)
        return;
    def = CarDef(car);
    if (!def)
        return;
    model = def->model;
    if (!model)
        return;
    if (intensity <= 0.0f)
        return;
    {
        damage->partFlags[part] = 1;
        for (int n = 8; n; n--) {
            switch (model->partType[part]) {
            case PARTTYPE_DOOR_PLUS_X:
            case PARTTYPE_DOOR_MINUS_X:
                DeformDoor(model->partType[part], loudness, intensity);
                break;
            case PARTTYPE_FRONT_BUMPER:
                BendFrontBumper(POINT_FRONT_PLUS_X, intensity, loudness);
                break;
            case PARTTYPE_REAR_3:
                BendRear3(POINT_REAR_PLUS_X, intensity, loudness);
                break;
            case PARTTYPE_BONNET:
                FoldBonnet(intensity, loudness, 1);
                break;
            case PARTTYPE_BOOT:
                BendBoot(POINT_REAR_PLUS_X, intensity, loudness);
                break;
            case PARTTYPE_REAR_6:
                BendRear6(POINT_REAR_PLUS_X, intensity, loudness);
                break;
            }
        }
    }
}

// ---- the parts and wheels follow the bones (0x12B390) ----------------------------------------------------------
// After a hit has moved the bones (partResult[]), every part gets its new place (partBase[i].row[3]) from up to two of them,
// with the model's bone[i] and weight[i]; what is left of the weight stays with the undamaged car. The parts that lie across
// the car (types 2, 3 and 6) and hang on their +x end also turn: the same place on the other side of the car is moved by
// the mirrored bones (g_boneMirror), and the line between the two gives the part's direction.
// Unless the roof is crushed the six wheels follow too, with wheelWeight[] and wheelBone[]: wheelMatrix[k].row[3] moves in x and
// z, and the change in y goes to the rest height of the car's wheel k.

// The part's rest position mirrored in x, through `m`. Must be a function of its own.
static __forceinline CVec4 MirroredPoint(const CMatrix &m, const CVec4 &at)
{
    CVec4 p;
    p.v = at.v;
    float x = p.x;
    p.x = -x;
    return TransformPoint(m, p);
}

// FUNCTION: 0x0012b390 ?MovePartsWithBones@@YGXPAUSCarPartFx@@@Z
// Moves the parts and wheels with the bones, as described above; no vertex of a skin is touched.
void __stdcall MovePartsWithBones(SCarPartFx *solver)
{
    SCarPartFx *fx = solver;
    if (!fx->model || !fx->model->canDeform)
        return;
    CMatrix axes;                               // the rest basis; must be one object
    CVec4 pos;                                  // pos and w must serve both loops
    float w;
    float sum;
    struct { CMatrix own, mirrored; } blend;    // the blended matrix and its mirror; must be one object, used by both loops
    axes.row[0] = g_vecX;
    axes.row[1] = g_vecY;
    axes.row[2] = g_vecZ;
    axes.row[3] = g_vecOrigin;
    // The parts: each follows its two bones, what is left of the weight stays at rest.
    for (int i = 0; i < fx->def->model->numParts; i++) {   // numParts must be read in the loop test
        if (fx->damage->partState[i] == PART_FLYING)
            continue;
        bool mirror = false;
        blend.own.row[0].v = _mm_setzero_ps();
        blend.own.row[1].v = _mm_setzero_ps();
        blend.own.row[2].v = _mm_setzero_ps();
        blend.own.row[3].v = _mm_setzero_ps();
        int type = fx->model->partType[i];
        if ((type == PARTTYPE_FRONT_BUMPER || type == PARTTYPE_REAR_3 || type == PARTTYPE_REAR_6) && fx->model->partBase[i].row[3].x > 0.1f) {
            blend.mirrored.row[0].v = _mm_setzero_ps();
            blend.mirrored.row[1].v = _mm_setzero_ps();
            blend.mirrored.row[2].v = _mm_setzero_ps();
            blend.mirrored.row[3].v = _mm_setzero_ps();
            mirror = true;
        }
        sum = 0.0f;
        for (int j = 0; j < 2; j++) {
            w = fx->model->weight[i][j];
            int idx = fx->model->bone[i][j];
            if (w == 0.0f)
                break;
            sum += w;
            CMatrix R;                          // must be copied whole, one local for both sides
            R = fx->damage->partResult[idx];
            AddScaled(blend.own, R, w);
            if (mirror) {
                R = fx->damage->partResult[g_boneMirror[idx]];
                AddScaled(blend.mirrored, R, w);
            }
        }
        float rest = 1.0f - sum;
        // Each scaled axis must be a vector of its own, scaled in place.
        { CVec4 t = axes.row[0]; t *= rest; blend.own.row[0] += t; }
        { CVec4 t = axes.row[1]; t *= rest; blend.own.row[1] += t; }
        { CVec4 t = axes.row[2]; t *= rest; blend.own.row[2] += t; }
        { CVec4 t = axes.row[3]; t *= rest; blend.own.row[3] += t; }
        if (mirror) {
            { CVec4 t = axes.row[0]; t *= rest; blend.mirrored.row[0] += t; }
            { CVec4 t = axes.row[1]; t *= rest; blend.mirrored.row[1] += t; }
            { CVec4 t = axes.row[2]; t *= rest; blend.mirrored.row[2] += t; }
            { CVec4 t = axes.row[3]; t *= rest; blend.mirrored.row[3] += t; }
        }
        pos.v = fx->model->partBase[i].row[3].v;
        fx->damage->partBase[i].row[3] = TransformPoint(blend.own, pos);
        if (!mirror)
            continue;
        // A part across the car: the line from its other end to this one gives its direction now.
        CVec4 moved = MirroredPoint(blend.mirrored, fx->model->partBase[i].row[3]);  // must come first
        // dmg must be a reference to the pointer, and the two basis calls below must read fx->damage again.
        SCarDamage *&dmg = fx->damage;
        CVec4 dir = Vec4Sub(dmg->partBase[i].row[3], moved);
        if (2.3283064e-10f > LengthSq(dir)) {
            dir.x = 1.0f;
            dir.y = 0.0f;
            dir.z = 0.0f;
        }
        dir.Normalise();
        if (fx->model->partType[i] == PARTTYPE_REAR_6) {          // must read the type again
            if (fx->model->partKind[i] != HINGE_X)
                continue;
            CMatrix r = MakeBasisCall(dir, fx->damage->partBase[i].row[1]);
            r.row[3].v = fx->damage->partBase[i].row[3].v;
            CMatrix rc = r;            // this extra copy must stay
            dmg->partBase[i] = rc;
        } else {
            if (fx->model->partKind[i] != HINGE_Z)
                continue;
            CVec4 side = Vec4Cross(dir, dmg->partBase[i].row[1]);
            side.Normalise();
            CMatrix r = LookBasisCall(side, fx->damage->partBase[i].row[1]);
            r.row[3].v = fx->damage->partBase[i].row[3].v;
            CMatrix rc = r;
            dmg->partBase[i] = rc;
        }
    }
    if (fx->roofCrushed)
        return;
    // The wheels, in the same way; what they move up or down goes to the height at which the car's wheel is attached.
    for (int k = 0; k < 6; k++) {
        if (fx->damage->wheelState[k] == PART_FLYING)
            continue;
        float sum = 0.0f;                       // must be a variable of its own
        blend.own.row[0].v = _mm_setzero_ps();
        blend.own.row[1].v = _mm_setzero_ps();
        blend.own.row[2].v = _mm_setzero_ps();
        blend.own.row[3].v = _mm_setzero_ps();
        const float *wt;
        int j;
        for (j = 0, wt = fx->model->wheelWeight[k]; j < 2; j++, wt++) {
            w = *wt;
            if (w == 0.0f)
                break;
            sum += w;
            int idx = fx->model->wheelBone[k][j];
            CMatrix R;
            R = fx->damage->partResult[idx];
            AddScaled(blend.own, R, w);
        }
        float rest = 1.0f - sum;
        AddScaled(blend.own, axes, rest);
        pos.v = fx->model->wheelRest[k].row[3].v;
        float oldY = fx->damage->wheelMatrix[k].row[3].y;
        fx->damage->wheelMatrix[k].row[3] = TransformPoint(blend.own, pos);
        float &y = fx->damage->wheelMatrix[k].row[3].y;
        float delta = y - pos.y;
        y = oldY;
        CCarEntity *&car = fx->car;     // must be a reference
        if (car) {
            float base = k < 2 ? car->m_attachHeightFront : car->m_attachHeightRear;
            car->m_wheels[k].m_restHeight = base + delta;
        }
    }
}

struct SPartBox { CVec4 max, min; };    // SCarPartModel::partBox[i]: the greatest and the smallest corner

// True when two points (a wheel's place and its rest place) are more than krPartCloseDistance apart. Must be a helper: 0x12BEB0 itself must
// not hold any CVec4 or CDebugBox local, or the callees' calling conventions change.
static __forceinline bool PartMoved(const CVec4 *a, const CVec4 *b)
{
    CVec4 d;
    d.v = _mm_sub_ps(a->v, b->v);
    return d.Length() > krPartCloseDistance;
}

// The number of the car's bonnet (type 4), or -1.
static __forceinline int PartIndexOf4(SCarPartFx *d)
{
    SCarPartModel *model = d->model;
    for (int i = 0; i < d->model->numParts; i++) {
        if (model->partType[i] == PARTTYPE_BONNET)
            return i;
    }
    return -1;
}

// FUNCTION: 0x0012beb0 ?BendPartsAtHit@SCarPartFx@@QAEXMM@Z
// Bends the car's parts that lie at the two points nearest to the hit, each by its point's share (nearestShare), with their
// sounds: at the front the front bumper (type 2) and the bonnet, which comes to hang loose in one step of ten if the nearest
// point is in front; at the rear the parts of types 6, 5 and 3; at a side, if that is the nearest point, its door. Wheels
// that were moved too far come off.
// `strength` is that of this step, `whole` that of the whole hit in its first step and 0 later: only the first step has a sound.
// (sic) A car without a bonnet is not left out: number -1 then reads the state of the sixth wheel instead, and one step in ten
// writes that wheel's wear (partWear[-1] is wheelWear[5]), so that a lorry with six wheels can lose it.
void SCarPartFx::BendPartsAtHit(float strength, float whole)
{
    char bonnetState;    // must be declared here (see where it is read below)
    SCarPartFx *fx = this;
    struct { float f[8]; } box0, box1;  // CDebugBox layout without its alignment (see PartMoved)
    GetBox(nearestPointA, (CDebugBox *)&box0);
    GetBox(nearestPointB, (CDebugBox *)&box1);
    // The front: bumper and bonnet, by the share of the second nearest point if only that is in front.
    if ((nearestPointA != POINT_FRONT_PLUS_X) && (nearestPointA != POINT_FRONT_MINUS_X)) {
        if (nearestPointB == POINT_FRONT_PLUS_X || nearestPointB == POINT_FRONT_MINUS_X) {
            fx->BendFrontBumper(nearestPointB, (1.0f - nearestShare) * strength, (1.0f - nearestShare) * whole);
            float tmp0 = strength;
            float tmp1 = (1.0f - nearestShare);
            fx->FoldBonnet(tmp1 * tmp0, (1.0f - nearestShare) * whole, 1);
        }
    } else {
        float loudness = whole * nearestShare;
        fx->BendCrossPart(PARTTYPE_FRONT_BUMPER, nearestPointA, POINT_FRONT_PLUS_X, POINT_FRONT_MINUS_X, strength * nearestShare);
        if (loudness > 0.0f) {
            if (g_ambientBank) {
                g_trackAudio.PlaySmallPartDeform(&fx->def->m.row[3], loudness);
            }
        }
        // ONLY-MATCHING: idx must be unsigned, bonnetState a char of the whole function.
        unsigned int idx = PartIndexOf4(this);
        bonnetState = idx[damage->partState];
        if (bonnetState == PART_ATTACHED || bonnetState == PART_LOOSE) {
            fx->FoldBonnet(strength * nearestShare, whole * nearestShare, 1);
            float r = ((CRandom *)this)->Int();
            r *= g_breakerRandScale;
            if (r < 0.1f)
                damage->partWear[idx] = damage->wearToHang[idx] + 1.0f;
        }
    }
    {   // ONLY-MATCHING: the locals tmp0, tmp1 and lastStrength and the doubled tests below must stay as they are.
        // A wheel that a hit has moved too far from its rest place comes off.
        for (int i = 0; i < def->model->numWheels; i++) {
            SCarDamage *pose = damage;
            if (pose->wheelWear[i] < 1.0f) {
                SCarPartModel *src = def->model;
                if (PartMoved(&pose->wheelMatrix[i].row[3], &src->wheelRest[i].row[3]))
                    pose->wheelWear[i] = 1.0f;
            }
        }
    }
    // The rear, in the same way: the parts of types 6, 5 and 3.
    if (nearestPointA == POINT_REAR_PLUS_X || nearestPointA == POINT_REAR_MINUS_X) {
        float loudness = whole * nearestShare;
        fx->BendCrossPart(PARTTYPE_REAR_6, nearestPointA, POINT_REAR_PLUS_X, POINT_REAR_MINUS_X, strength * nearestShare);
        if (loudness > 0.0f) {
            if (g_ambientBank)
                g_trackAudio.PlaySmallPartDeform(&fx->def->m.row[3], loudness);
        }
        float bootLoudness = whole * nearestShare;
        fx->BendCrossPart(PARTTYPE_BOOT, nearestPointA, POINT_REAR_PLUS_X, POINT_REAR_MINUS_X, strength * nearestShare);
        if (bootLoudness > 0.0f) {
            const CVec4 *pos = &fx->def->m.row[3];
            if (g_ambientBank) {
                if (bootLoudness > g_trackAudio.m_glassFrontMin)
                    g_trackAudio.PlayGlassFront(pos, bootLoudness, false);
                g_trackAudio.PlayLargePartDeform(pos, bootLoudness);
            }
        }
        float lastStrength = strength * nearestShare;
        float lastLoudness = whole * nearestShare;
        fx->BendCrossPart(PARTTYPE_REAR_3, nearestPointA, POINT_REAR_PLUS_X, POINT_REAR_MINUS_X, lastStrength);
        if (lastLoudness > 0.0f && g_ambientBank)
            if (g_ambientBank)
                g_trackAudio.PlaySmallPartDeform(&fx->def->m.row[3], lastStrength);
    } else {
        if (nearestPointB == POINT_REAR_PLUS_X || nearestPointB == POINT_REAR_MINUS_X) {
            float loudness = (1.0f - nearestShare) * whole;
            fx->BendCrossPart(PARTTYPE_REAR_6, nearestPointB, POINT_REAR_PLUS_X, POINT_REAR_MINUS_X, strength * (1.0f - nearestShare));
            if (loudness > 0.0f) {
                if (g_ambientBank)
                    g_trackAudio.PlaySmallPartDeform(&fx->def->m.row[3], loudness);
            }
            fx->BendBoot(nearestPointB, (1.0f - nearestShare) * strength, (1.0f - nearestShare) * whole);
            float lastLoudness = (1.0f - nearestShare) * whole;
            float lastStrength = (1.0f - nearestShare) * strength;
            fx->BendCrossPart(PARTTYPE_REAR_3, nearestPointB, POINT_REAR_PLUS_X, POINT_REAR_MINUS_X, lastStrength);
            if (lastLoudness > 0.0f && g_ambientBank)
                if (g_ambientBank)
                    g_trackAudio.PlaySmallPartDeform(&fx->def->m.row[3], lastStrength);
        }
    }
    // The door on the side that was hit.
    if (nearestPointA == POINT_SIDE_PLUS_X)
        fx->DeformDoor(PARTTYPE_DOOR_PLUS_X, whole * nearestShare, strength * nearestShare);
    else if (nearestPointA == POINT_SIDE_MINUS_X)
        fx->DeformDoor(PARTTYPE_DOOR_MINUS_X, whole * nearestShare, strength * nearestShare);
}


// FUNCTION: 0x0012c3f0
// Index of the part whose middle (of its box, at its present place) is nearest to v; -1 for a car without parts.
// src must be set in the loop test, and p must be declared before the loop and serve for both the centre and the difference.
int SCarPartFx::GetClosestBitToPoint(const CVec4 *v)
{
    CONV_STACK(v);
    int best = -1;
    float bestD = 3.4028235e+38f;
    SCarPartModel *src;
    CVec4 p;
    for (int i = 0; i < (src = def->model)->numParts; i++) {
        const SPartBox *box = (const SPartBox *)src->partBox + i;
        p = Vec4Add(box->min, box->max) * krPartHalf;
        CVec4 world = TransformPoint(damage->partBase[i], p);
        p = Vec4Sub(world, *v);
        float d = LengthSq(p);
        if (d < bestD) {
            bestD = d;
            best = i;
        }
    }
    return best;
}

// FUNCTION: 0x0012c530
// Advances the car's wear by (random + 1) * t and raises its level (healthy, worn, worst; with the last the glass breaks)
// when it crosses the thresholds, which are five times lower for all but the ordinary cars (weight class 0).
void SCarPartFx::AddWear(float t)
{
    CRandom *rng = (CRandom *)this;
    float r = (float)(unsigned)rng->Int() * g_breakerRandScale;
    SCarDamage *pose = damage;
    pose->wear += (r + 1.0f) * t;
    // Must stay two ternaries, each reading weightClass, with the default first.
    float lo = !weightClass ? krPartWearLow : krPartWornLow;
    float hi = !weightClass ? krPartWearHigh : krPartWornHigh;
    pose = damage;
    if (pose->wear > hi && pose->level != DAMAGELEVEL_WORST) {
        pose->level = DAMAGELEVEL_WORST;
        pose->pending |= DAMAGEFX_GLASS;
    } else if (pose->wear > lo && pose->level == DAMAGELEVEL_HEALTHY) {
        pose->level = DAMAGELEVEL_WORN;
    }
}

// FUNCTION: 0x0012c5f0
// Sets the bits of the steam points when the part nearest to the point (0x12C3F0) has more than 0.3 of wear. The game
// never steps to the next point, so all bits follow the first one.
void SCarPartFx::LatchBrokenPoints()
{
    SCarPartModel *src = def->model;
    unsigned char n = src->pointCounts[CAR_POINTS_STEAM];
    SCarFxPoint *p = src->pointLists[CAR_POINTS_STEAM];
    unsigned char bit = 1;
    const float thresh = 0.3f;
    if (n) {
        unsigned left = n;
        do {
            if (!(damage->pointMask & bit)) {
                CVec4 v;
                v = p->pos;
                unsigned char idx = GetClosestBitToPoint(&v);
                if (thresh < damage->partWear[idx])
                    damage->pointMask |= bit;
            }
            bit <<= 1;
        } while (--left);
    }
}

// FUNCTION: 0x0012c670
// Wears the parts on the side of the car that a hit of strength `a` came from (up to 0.1 each), and, if the hit was in
// the car's lower half, the wheels on that side by a random share.
void SCarPartFx::WearByHit(float a)
{
    // ONLY-MATCHING: d2 out here, `src` read again in the first loop, the guarded do-while and `r = r`. Without them the sum
    // of the wheels' wear is added the other way round.
    float d2;
    SCarPartModel *src = def->model;
    for (int i = 0; i < src->numParts; i++) {
        float d = ((CVec4 *)hitDir)->Dot(damage->partBase[i].row[3]);
        if (d < 0.0f)
            damage->partWear[i] += MinF(a * 0.002f, 0.1f);
        src = def->model;
    }
    if ((def->model->boxMin.y + def->model->boxMax.y) * krPartHalf > hitPos.y) {
        int i = 0;
        if (i < def->model->numWheels) {
            do {
                d2 = ((CVec4 *)hitDir)->Dot(damage->wheelMatrix[i].row[3]);
                if (d2 < 0.0f) {
                    CRandom *rng = (CRandom *)this;
                    float r = g_breakerRandScale * rng->Int();
                    r = r;
                    damage->wheelWear[i] = damage->wheelWear[i] + MinF(((r + 1.0f) * krPartHalf) * a * 0.02f, 0.5f);
                }
                i++;
            } while (i < def->model->numWheels);
        }
    }
}

// ---- 0x12C860 ----
extern CVec4F g_hingeAxisX;  // 0x0040AF60
static __forceinline float PartSign(float v)
{
    union { float f; unsigned u; } c;
    c.f = v;
    c.u = (c.u & 0xBF800000u) | 0x3F800000u;
    return c.f;
}

// The factor on the wear that tears a part off (wearToTear). 0.5 for a racer's car that a rival has just taken down, 0 for the
// cars HSPCCAR24 and HSPCCAR25, which lose a part at the least wear, 0.3 for a traffic car in a crash event, otherwise 1.
static __forceinline float TearWearScale(SCarPartFx *dyn)
{
    // The car pointer must be read from the member at each use.
    if (dyn->car && (dyn->car->m_driverKind == DRIVERKIND_LOCAL || dyn->car->m_driverKind == DRIVERKIND_AI || dyn->car->m_driverKind == DRIVERKIND_NETWORK) &&
        dyn->car->m_racer->progress.takenDown)
        return 0.5f;
    if (dyn->car) {
        unsigned __int64 id = dyn->carId;
        if (id == 0x790798FBA1192600ui64 || id == 0x790798FBA11A2000ui64)
            return 0.0f;
    }
    if (!g_game.IsCrashMode() || !dyn->car)
        return 1.0f;
    char kind = dyn->car->m_driverKind;
    if (kind == DRIVERKIND_LOCAL || kind == DRIVERKIND_AI || kind == DRIVERKIND_NETWORK)
        return 1.0f;
    return 0.3f;
}

// FUNCTION: 0x0012c860 ?UpdatePartStates@SCarPartFx@@QAEXXZ
// What the wear does to the parts after a hit. A part that took more than wearToTear in this hit gets a wear of
// krPartTornOffWear, which is above every limit; one above wearToHang gets a wear 1 above it, to hang loose. The
// code that moves the parts takes them off or lets them hang (0x123000). Above wearToBend an undamaged part goes to
// state 1 and stands 5 degrees open; the bonnet (type 4) hangs loose at once in half of the cases.
// The last block is to let the bonnet hang loose when the front corners are too high, but it reads and writes entry i, which
// the loop has left at the part count, not idx, and takes bone number idx for the height; so does the original.
void SCarPartFx::UpdatePartStates()
{
    float f = TearWearScale(this);
    // ONLY-MATCHING: unused locals, no code (core/deadlocals.h).
    DEAD_LOCALS_64();
    DEAD_LOCALS_64();
    DEAD_LOCALS_64();
    DEAD_LOCALS_64();
    int i = 0;
    // Every access must go through damage again.
    for (; i < def->model->numParts; i++) {
        if (damage->partWear[i] - wearBefore[i] > damage->wearToTear[i] * f) {
            damage->partWear[i] = krPartTornOffWear;
        } else {
            if (damage->partWear[i] > damage->wearToHang[i]) {
                unsigned char state = damage->partState[i];
                if (state == PART_ATTACHED || state == PART_LOOSE)
                    damage->partWear[i] = damage->wearToHang[i] + 1.0f;
            } else if (damage->partWear[i] > damage->wearToBend[i] && damage->partState[i] == PART_ATTACHED) {
                if (def->model->partType[i] == PARTTYPE_BONNET && ((CRandom *)this)->Float() < 0.5f) {
                    damage->partWear[i] = damage->wearToHang[i] + 1.0f;
                } else {
                    damage->partState[i] = PART_LOOSE;
                    unsigned char kind = def->model->partKind[i];
                    CVec4 axis;
                    switch (kind) {
                    case HINGE_X: axis = g_hingeAxisX; break;
                    case HINGE_Y: axis = g_hingeAxisY; break;
                    default: axis = g_hingeAxisZ; break;
                    }
                    // PartSign must stand inside the argument.
                    damage->partBase[i] = RotateMatrixAbout(&damage->partBase[i],
                                                            PartSign(def->model->hingeLimit[i]) * -5.0f, &axis, 0);
                }
            }
        }
    }
    // The bonnet and the height of the front corners (wrong in the original, see above).
    SCarPartModel *undamaged = model;
    int idx = -1;
    for (int k = 0; k < undamaged->numParts; k++) {
        if (undamaged->partType[k] == PARTTYPE_BONNET) {
            idx = k;
            break;
        }
    }
    SCarDamage *pose = damage;
    if (idx >= 0 && pose->partState[i] == PART_ATTACHED) {
        // The boxes in which the two points can move.
        CDebugBox boxPlus, boxMinus;
        SCarPartFx *dbg = this;
        { CVec4 r = model->inputRest[g_pointBone[POINT_FRONT_PLUS_X]].row[3]; GetBoxFrom<true>(dbg, POINT_FRONT_PLUS_X, r, &boxPlus); }
        { CVec4 r = model->inputRest[g_pointBone[POINT_FRONT_MINUS_X]].row[3]; GetBoxFrom<true>(dbg, POINT_FRONT_MINUS_X, r, &boxMinus); }
        float heightPlus = 0.0f, heightMinus = 0.0f;
        if (boxPlus.max.y - boxPlus.min.y > 0.0f)
            heightPlus = (damage->partInput[idx].row[3].y - boxPlus.min.y) / (boxPlus.max.y - boxPlus.min.y);
        if (boxMinus.max.y - boxMinus.min.y > 0.0f)
            heightMinus = (damage->partInput[idx].row[3].y - boxMinus.min.y) / (boxMinus.max.y - boxMinus.min.y);
        if (heightPlus > 0.3f || heightMinus > 0.3f) {
            float *wear = &damage->partWear[i];
            *wear = damage->wearToHang[i] + 1.0f;
        }
    }
}

// FUNCTION: 0x0012cef0
// Turns the two corner bones of one end of the car (4 and 5 for `atFront`, the front; else 1 and 2) to the crushed shape: row 0,
// which lies along the car, points along the line between the corner and the place where the end begins (PartAnchor), seen from
// the side and without the slope that the line has on the undamaged car. Its length is that of the line against the undamaged
// car's, and there the distance to the side counts too, so an unhurt corner comes out below 1. Rows 1 and 2 are set at right
// angles to it.
void SCarPartFx::AimLinkParts(bool atFront)
{
    int n = atFront ? BONE_FRONT_PLUS_X : BONE_REAR_PLUS_X;
    CVec4 pos;
    pos = PartAnchor(atFront, 0);
    for (int j = 0; j < 2; j++) {
        const int &part = n;                    // must be a reference, used exactly in the places below
        CVec4 d;
        float gap;
        if ((atFront && j == 0) || (!atFront && j == 1)) {
            d.v = _mm_sub_ps(damage->partInput[part].row[3].v, pos.v);
            gap = PartAnchor(atFront, 1).y - model->inputRest[n].row[3].y;
        } else {
            d.v = _mm_sub_ps(pos.v, damage->partInput[part].row[3].v);
            // MATCH_VOLATILE: the model's y must be read before the call; a plain read moves behind it.
            float ey = *(MATCH_VOLATILE float *)&model->inputRest[n].row[3].y;
            gap = ey - PartAnchor(atFront, 1).y;
        }
        d.y += gap;
        d.x = 0.0f;
        float len = d.Length();
        if (Abs(len) <= kNearZero)
            return;
        CVec4 e;
        e.v = _mm_sub_ps(model->inputRest[n].row[3].v, PartAnchor(atFront, 1).v);
        float ratio = len / e.Length();
        d.Normalise();
        CVec4 axis = d * ratio;
        if (ratio > 0.2f)
            damage->partInput[part].row[0] = axis;
        damage->partInput[n].row[1] = Vec4Cross(damage->partInput[n].row[2], damage->partInput[n].row[0]);
        damage->partInput[part].row[1].Normalise();
        damage->partInput[n].row[2] = Vec4Cross(damage->partInput[n].row[0], damage->partInput[n].row[1]);
        damage->partInput[part].row[2].Normalise();
        PosePart(this, n);
        n = g_boneMirror[n];
    }
}

// FUNCTION: 0x0012d280
// How far `point` lies along the edge start-end, seen from the side (x ignored): *fromStart from its start, *fromEnd from its end.
void __stdcall EdgeDots(const CVec4 *start, const CVec4 *point, const CVec4 *end, float *fromStart, float *fromEnd)
{
    CVec4 toPoint = Vec4Sub(*point, *start);
    CVec4 edge = Vec4Sub(*end, *start);
    toPoint.x = 0.0f;
    edge.x = 0.0f;
    float len = edge.NormaliseLength();
    float along = toPoint.Dot(edge);
    *fromStart = along;
    *fromEnd = len - along;
}

#pragma inline_depth(0)                 // the game calls IsNearZero and Normalise out of line here
// FUNCTION: 0x0012d310 AxisAngleBetween
// The axis and signed angle (-180..180 degrees, stored to *angle) that turn direction a onto b; a
// degenerate pair gives the Y axis and no angle. The degenerate arm must keep its own return.
CVec4 __stdcall AxisAngleBetween(const CVec4 *a, float *angle, const CVec4 *b)
{
    CVec4 axis;
    // IsNearZero(*a), which must stay written out here
    __m128 sq = _mm_mul_ps(a->v, a->v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    float lenSq;
    _mm_store_ss(&lenSq, len);
    if (lenSq < kVec4ZeroLenSq || IsNearZero(*b)) {
        axis.x = 0.0f;
        axis.y = 1.0f;
        axis.z = 0.0f;
        *angle = 0.0f;
        return axis;
    } else {
        CVec4 from;
        from.v = a->v;
        CVec4 to;
        to.v = b->v;
        from.Normalise();
        to.Normalise();
        __m128 fromYzx = _mm_shuffle_ps(from.v, from.v, 0xC9);
        __m128 toZxy = _mm_shuffle_ps(to.v, to.v, 0xD2);
        __m128 fromZxy = _mm_shuffle_ps(fromYzx, fromYzx, 0xC9);
        __m128 toYzx = _mm_shuffle_ps(toZxy, toZxy, 0xD2);
        axis.v = _mm_sub_ps(_mm_mul_ps(fromYzx, toZxy), _mm_mul_ps(fromZxy, toYzx));
        if (IsNearZero(axis)) {
            axis.x = 0.0f;
            axis.y = 1.0f;
            axis.z = 0.0f;
        }
        axis.Normalise();
        float deg = SignedAngleAbout(&from, &to, &axis);
        *angle = deg;
        if (deg >= 180.0f)
            *angle = deg - 360.0f;
    }
    return axis;
}
#pragma inline_depth()


// FUNCTION: 0x0012d460
// The point about which a corner of the car (`edge` = point 0, 1, 4 or 5) turns in SidewaysDeformation: the place level with
// bone 3 on the line between the two corners of that side, shifted and scaled in x with bone 3; then its offset from bone 3
// plus half of PartAnchor.
// Must stay: `unsigned int corner`, the order of the stores in each case, tmp0 for the first read only, and the
// result returned through diff.
CVec4 SCarPartFx::EdgeAnchor(int edge)
{
    int otherEnd;
    unsigned int corner;
    bool atFront;
    switch (edge) {
    case POINT_FRONT_PLUS_X:
        corner = BONE_FRONT_PLUS_X;
        atFront = true;
        otherEnd = BONE_REAR_PLUS_X;
        break;
    case POINT_REAR_PLUS_X:
        corner = BONE_REAR_PLUS_X;
        otherEnd = BONE_FRONT_PLUS_X;
        atFront = false;
        break;
    case POINT_FRONT_MINUS_X:
        corner = BONE_FRONT_MINUS_X;
        otherEnd = BONE_REAR_MINUS_X;
        atFront = true;
        break;
    case POINT_REAR_MINUS_X:
        corner = BONE_REAR_MINUS_X;
        otherEnd = BONE_FRONT_MINUS_X;
        atFront = false;
        break;
    }
    CVec4 d = Vec4Sub(model->inputRest[otherEnd].row[3], model->inputRest[corner].row[3]);
    d.x = 0.0f;
    CVec4 diff;
    d.Normalise();
    diff.v = _mm_sub_ps(model->inputRest[BONE_FRONT].row[3].v, model->inputRest[corner].row[3].v);
    float t = diff.Dot(d);
    CVec4 along = d * t;
    d.v = _mm_add_ps(model->inputRest[corner].row[3].v, along.v);
    CVec4 *tmp0 = damage->partInput[BONE_FRONT].row;
    d.x = ((d.x - tmp0[3].x) * damage->partInput[BONE_FRONT].row[0].Length()) + damage->partInput[BONE_FRONT].row[3].x;
    CVec4 half = PartAnchor(atFront, false) * krPartHalf;
    diff.v = _mm_add_ps(_mm_sub_ps(d.v, (*(damage->partInput[BONE_FRONT].row + 3)).v), half.v);
    return diff;
}

// A random number in [0, 1) from the effects object's generator (its first two dwords).
static __forceinline float PartFxRand(SCarPartFx *fx)
{
    // The new seed must be copied out with memcpy.
    CRandom *rng = (CRandom *)fx;
    rng->a = (rng->a << 16) + ((rng->a >> 16) + rng->b);
    int s;
    memcpy(&s, &rng->a, sizeof(s));
    rng->b += s;
    return (float)(unsigned)rng->a * g_breakerRandScale;
}

// ---- an end of the car pushed aside (0x12D640) ------------------------------------------------------------------
// Finds the part of a type, or -1.
static inline int FindPartType(SCarPartFx *fx, int type)
{
    // fx->model must be read at each use
    for (int i = 0; i < fx->model->numParts; i++) {
        if (fx->model->partType[i] == type)
            return i;
    }
    return -1;
}

// Turns the corner that was hit (fx->nearestPointA) and the other corner of the same end (`link`) by rotFull about `anchor`, their
// places then also by rotHalf about the car's origin, and keeps each in its box.
// r and the two boxes must be locals of the caller, shared by all the moves.
static __forceinline void HingeApply(SCarPartFx *fx, int link, const CMatrix &ma, const CMatrix &mc,
                                     const CVec4 &anchor, const CMatrix &rotFull, const CMatrix &rotHalf, CMatrix &r,
                                     CDebugBox &boxA, CDebugBox &boxLink)
{
    SCarPartFx *pf = fx;                // the same object
    SCarPartFx *dbg = fx;
    r = RotateAbout(&ma, &rotFull, &anchor);
    r.row[3] = TransformDirection(rotHalf, r.row[3]);
    dbg->GetBox(fx->nearestPointA, &boxA);
    r.row[3] = ClampToBounds(&r.row[3], &boxA.max);
    pf->SetPointMatrix(fx->nearestPointA, &r);
    r = RotateAbout(&mc, &rotFull, &anchor);
    r.row[3] = TransformDirection(rotHalf, r.row[3]);
    dbg->GetBox(link, &boxLink);
    r.row[3] = ClampToBounds(&r.row[3], &boxLink.max);
    pf->SetPointMatrix(link, &r);
}

// FindPartType for entry k of a list of types.
static __forceinline int FindListedPart(SCarPartFx *fx, const int *types, int k)
{
    for (int i = 0; i < fx->model->numParts; i++) {
        if (types[k] == fx->model->partType[i])
            return i;
    }
    return -1;
}

// The main step of a hit on the body (called by WorkInHit):
// - pushes the point nearest to the hit (fx->nearestPointA) in the direction of the hit; for a side (2, 3) that is all, and the
//   roof never comes here (NearestParts leaves it out);
// - keeps only a random part, at most 0.3, of the hit's direction up or down for all that follows;
// - for a corner, pushes the other corner of the same end too, by a random share, if it is the second nearest (fx->nearestPointB);
// - turns that whole end of the car: both corners by the angle that the push has given the hit corner about its EdgeAnchor;
//   then the turn is made anew, from the same places, by the smaller of the angles that the two corners have made;
// - turns with it, by half the angle, bone 3 and the roof's front (or bone 0 and the roof's rear), the bonnet (or the part of
//   type 5) and, at the front, the doors; the wheels of that end by the whole angle.
// The variables below are declared once and reused for both turns; this must stay.
// FUNCTION: 0x0012d640 ?SidewaysDeformation@@YAXPAUSCarPartFx@@@Z
void SidewaysDeformation(SCarPartFx *fx)
{
    SCarPartFx *pf = fx;                // the same object
    SCarPartFx *ends = fx;
    SCarPartFx *dbg = fx;
    CVec4 posA1;
    // atFront = the front end; other = the other corner of the end; then the end's middle bone and its roof bone.
    // They must stay unset for the other points (bypass); nearestPointA and damage must be read at every use.
    bool atFront;
    bool bypass = false;
    int other, middle, roof;
    switch (fx->nearestPointA) {
    case POINT_FRONT_PLUS_X: atFront = true; other = POINT_FRONT_MINUS_X; middle = BONE_FRONT; roof = BONE_ROOF_FRONT; break;
    case POINT_REAR_PLUS_X: atFront = false; other = POINT_REAR_MINUS_X; middle = BONE_REAR; roof = BONE_ROOF_REAR; break;
    case POINT_FRONT_MINUS_X: atFront = true; other = POINT_FRONT_PLUS_X; middle = BONE_FRONT; roof = BONE_ROOF_FRONT; break;
    case POINT_REAR_MINUS_X: atFront = false; other = POINT_REAR_PLUS_X; middle = BONE_REAR; roof = BONE_ROOF_REAR; break;
    default: bypass = true; break;
    }
    CVec4 posA0, posC0;
    CMatrix otherMatrix, hitMatrix;                     // of the other corner and of the one that was hit
    if (!bypass) {
        // Read here and again after the move below, as in the game.
        posA0 = pf->PointMatrix(fx->nearestPointA).row[3];
        posC0 = pf->PointMatrix(other).row[3];           // not used; the game makes the call too (0x12D6D4)
        hitMatrix = pf->PointMatrix(fx->nearestPointA);
        otherMatrix = pf->PointMatrix(other);
    }
    // Pushes the point that was hit, and the other corner if that is the second nearest.
    CDebugBox box0;                                    // the box of nearestPointA, here and in both swings
    CDebugBox boxLink;                                  // the box of the other corner
    dbg->GetBox(fx->nearestPointA, &box0);
    pf->MovePointClamped(fx->nearestPointA, (const CVec4 *)fx->hitDir, fx->hitStrength * fx->nearestShare * krPartReachScale, &box0.max);
    float wobble = PartFxRand(fx);                      // must be a local
    fx->hitDir[1] = wobble * fx->hitDir[1] * 0.3f;
    CDebugBox box1;
    dbg->GetBox(fx->nearestPointB, &box1);
    PartFxRand(fx);                                     // only the step; the seed is read again below
    if (bypass)
        return;
    int pairB = fx->nearestPointB;
    if (pairB == other) {
        float r = (float)(unsigned)fx->rngSeed * g_breakerRandScale;
        pf->MovePointClamped(pairB, (const CVec4 *)fx->hitDir, (1.0f - fx->nearestShare) * r * fx->hitStrength * krPartReachScale, &box1.max);
    }
    // The angle by which the push has turned the hit corner about its anchor.
    // Every PointMatrix / EdgeAnchor result here must be assigned, not initialised.
    CVec4 anchorA;
    anchorA = ends->EdgeAnchor(fx->nearestPointA);
    CVec4 anchorB;
    anchorB = ends->EdgeAnchor(other);                  // the other corner, not nearestPointB (0x12d89b)
    posA1 = pf->PointMatrix(fx->nearestPointA).row[3];
    posC0 = pf->PointMatrix(other).row[3];               // not used again, but the game makes the call (0x12D8DE)
    CVec4 after, before;                                // from the anchor to a corner, before and after a move
    before = Vec4Sub(posA0, anchorA);
    after = Vec4Sub(posA1, anchorA);
    if (fx->weightClass) {
        before.y = before.y * 0.75f;
        after.y = after.y * 0.75f;
    }
    float angle;
    CVec4 axis;
    axis = AxisAngleBetween(&before, &angle, &after);
    // Where both corners are before the turn; then turns the whole end.
    posA0 = pf->PointMatrix(fx->nearestPointA).row[3];           // must reuse this variable
    CVec4 posC1;
    posC1 = pf->PointMatrix(other).row[3];
    hitMatrix = pf->PointMatrix(fx->nearestPointA);
    otherMatrix = pf->PointMatrix(other);
    CMatrix swung;
    CMatrix rotHalfC, rotHalf, rotFull;                 // used for both turns (the first rotHalfC has no use)
    rotFull = CMatrix::Rotation(axis, angle);
    float half = angle * krPartHalf;
    rotHalf = CMatrix::Rotation(axis, half);
    rotHalfC = CMatrix::Rotation(axis, half);
    HingeApply(fx, other, hitMatrix, otherMatrix, anchorA, rotFull, rotHalf, swung, box0, boxLink);
    // The angles by which the two corners have turned now; the turn is made again, from the same places, by the smaller one.
    posA1 = pf->PointMatrix(fx->nearestPointA).row[3];
    CVec4 posC3;
    posC3 = pf->PointMatrix(other).row[3];
    before = Vec4Sub(posA0, anchorA);
    after = Vec4Sub(posA1, anchorA);
    if (fx->weightClass) {
        before.y = before.y * 0.75f;
        after.y = after.y * 0.75f;
    }
    float angleOther, angleHit;
    CVec4 axisOther, axisHit;
    axisHit = AxisAngleBetween(&before, &angleHit, &after);
    before = Vec4Sub(posC1, anchorB);
    after = Vec4Sub(posC3, anchorB);
    if (fx->weightClass) {
        before.y = before.y * 0.75f;
        after.y = after.y * 0.75f;
    }
    axisOther = AxisAngleBetween(&before, &angleOther, &after);
    if (angleHit > angleOther) {
        angle = angleOther;
        axis = axisOther;
    } else {
        angle = angleHit;
        axis = axisHit;
    }
    rotFull = CMatrix::Rotation(axis, angle);
    half = angle * krPartHalf;
    rotHalf = CMatrix::Rotation(axis, half);
    rotHalfC = CMatrix::Rotation(axis, half);
    HingeApply(fx, other, hitMatrix, otherMatrix, anchorA, rotFull, rotHalf, swung, box0, boxLink);
    // The middle bone of the end and its roof bone follow by half the angle, each about its own place.
    CopyMatrixRows(&fx->damage->partInput[middle], RotateAbout(&fx->damage->partInput[middle], &rotHalf, &fx->damage->partInput[middle].row[3]));
    CopyMatrixRows(&fx->damage->partInput[roof], RotateAbout(&fx->damage->partInput[roof], &rotHalf, &fx->damage->partInput[roof].row[3]));
    // So does the bonnet (type 4) or, at the rear, the part of type 5, unless it has come off.
    int i;
    if (atFront)
        i = FindPartType(fx, PARTTYPE_BONNET);
    else
        i = FindPartType(fx, PARTTYPE_BOOT);
    if (i >= 0 && fx->damage->partState[i] != PART_FLYING && fx->damage->partState[i] != PART_GONE) {
        CopyMatrixRows(&fx->damage->partBase[i], RotateAbout(&fx->damage->partBase[i], &rotHalf, &fx->damage->partBase[i].row[3]));
        fx->damage->partBase[i].row[3] = TransformDirection(rotHalf, fx->damage->partBase[i].row[3]);
    }
    // The wheels of the end: the first two at the front, all others at the rear.
    int first, count;
    if (atFront) {
        first = 0;
        count = 2;
    } else {
        first = 2;
        if (fx->car)
            count = fx->car->m_numWheels - 2;
        else
            count = 2;
    }
    for (int k = 0; k < count; k++, first++) {
        if (fx->damage->wheelState[first] == PART_ATTACHED)
            CopyMatrixRows(&fx->damage->wheelMatrix[first], RotateAbout(&fx->damage->wheelMatrix[first], &rotFull, &fx->damage->wheelMatrix[first].row[3]));
    }
    if (atFront) {
        int types[2] = {PARTTYPE_DOOR_PLUS_X, PARTTYPE_DOOR_MINUS_X};
        for (int k = 0; k < 2; k++) {
            int j = FindListedPart(fx, types, k);
            if (j >= 0) {
                // ONLY-MATCHING: the same as fx->damage->partState[j].
                unsigned char *states = (unsigned char *)fx->damage->partState;
                int at = j ? j : j;
                unsigned char *state = states ? states : states;
                if (state[at] != PART_FLYING && state[at] != PART_GONE)
                    fx->damage->partBase[j] = RotateAbout(&fx->damage->partBase[j], &rotHalfC, &fx->damage->partBase[j].row[3]);
            }
        }
    }
}

// FUNCTION: 0x0012e3a0
// Turns a bone towards its partner on the other side of the car (g_boneMirror): it is aimed at the partner's place with
// the share along the bone's own row 0 taken out.
void SCarPartFx::AimAtPartner(int part)
{
    SCarDamage *pose = damage;
    CVec4 n;
    n = pose->partInput[part].row[0];
    n.Normalise();
    CVec4 diff;
    diff = Vec4Sub(pose->partInput[g_boneMirror[part]].row[3], pose->partInput[part].row[3]);
    float d = diff.Dot(n);
    n = Vec4Sub(pose->partInput[g_boneMirror[part]].row[3], n * d);
    AimPartAt(part, this, &n);
}

// FUNCTION: 0x0012e450
// True for a hit that presses the roof down: the roof is not all the way down yet (IsRoofDown), the hit's direction points
// down (y below -0.5) and it lies in the middle half of the length between the rear and the front corners.
bool SCarPartFx::IsRoofHit()
{
    // Must stay two separate returns.
    if (IsRoofDown())
        return false;
    else if (hitDir[1] >= -0.5f)
        return false;
    const SCarPartModel *undamaged = model;
    // This term must be a local of its own.
    float quarter = undamaged->inputRest[BONE_REAR_PLUS_X].row[3].z * 0.25f;
    if (hitPos.z > undamaged->inputRest[BONE_FRONT_PLUS_X].row[3].z * 0.75f + quarter)
        return false;
    if (0.75f * undamaged->inputRest[BONE_REAR_PLUS_X].row[3].z + undamaged->inputRest[BONE_FRONT_PLUS_X].row[3].z * 0.25f > hitPos.z)
        return false;
    return true;
}
void __stdcall UpdateWearLevel(SCarPartFx *fx);

#if 1
// WorkInHit must make these calls through wrappers, or the callees' calling conventions change.
static __forceinline void HitPartLoad(SCarPartFx *d, float a, float b) { d->BendPartsAtHit(a, b); }
static __forceinline void SolveHitHinge(SCarPartFx *fx) { SidewaysDeformation(fx); }
static __forceinline void PairPart(SCarPartFx *fx, int part) { fx->AimAtPartner(part); }
static __forceinline void MarkParts(SCarPartFx *dyn) { dyn->UpdatePartStates(); }
static __forceinline void HitEdgeDots(const CVec4 *start, const CVec4 *point, const CVec4 *end, float *fromStart, float *fromEnd)
{
    EdgeDots(start, point, end, fromStart, fromEnd);
}
static __forceinline void SkinPoints(CSkinData *skin, const CMatrix *bones) { skin->Skin(g_partSkinPoints, bones); }
// FUNCTION: 0x0012e4d0 ?WorkInHit@SCarPartFx@@QAEXXZ
// Works the present step of a hit (hitPos, hitDir, hitStrength) into the car:
// - a car whose model cannot deform only gains wear (AddWear), and that is all;
// - a hit from above (IsRoofHit) presses the roof down (DeformRoof);
// - any other hit moves the corners or sides nearest to it (NearestParts, SidewaysDeformation);
// - `fragile` cars (no place that sets the flag was found): the middle bone of the end that was hit, 3 or 0, is tilted so that
//   the distances from the corners to the place where the end begins, and from there to the bone, stay as on the undamaged
//   car; the front end also lifts the roof with it;
// - the corner bones of that end are turned to the new shape (AimAtPartner, AimLinkParts), all bones that moved get their
//   matrices (PosePart), and the wheels and parts follow (MovePartsWithBones) and bend (BendPartsAtHit);
// - if the model's hull has a skin, the car's own hull is made again from the moved points (PartMeshRefit);
// - the wear shows: steam, loose parts, the damage level, wheels (LatchBrokenPoints, UpdatePartStates, UpdateWearLevel).
// ONLY-MATCHING: `fx` must be `this` itself at every use, not a local pointer.
#define fx this
void SCarPartFx::WorkInHit()
{
    if (0.0002f > fx->hitStrength)
        return;
    if (!fx->model->canDeform) {
        AddWear(fx->hitStrength);
        return;
    }
    if (fx->hitStrength > 0.0f) {
        if (IsRoofHit()) {
            fx->DeformRoof(0.0f - fx->hitDir[1] * fx->hitStrength);
            MovePartsWithBones(fx);
        } else {
            fx->damage->deformed = 1;
            fx->NearestParts(&fx->hitPos, &fx->nearestPointA, &fx->nearestPointB, &fx->nearestShare);
            int boneA = g_pointBone[fx->nearestPointA];
            int boneB = g_pointBone[fx->nearestPointB];
            // The middle bone of the end that was hit, and the roof's bone at that end and at the other; none for a side.
            int middle, roofNear, roofFar;
            bool atFront;                 // atFront and the two lengths are only set (and read) when there is a middle
            float cornerLength, middleLength;
            if (boneA == BONE_FRONT_PLUS_X || boneA == BONE_FRONT_MINUS_X) {
                middle = BONE_FRONT; roofNear = BONE_ROOF_FRONT; roofFar = BONE_ROOF_REAR; atFront = true;
            } else if (boneA == BONE_REAR_PLUS_X || boneA == BONE_REAR_MINUS_X) {
                middle = BONE_REAR; roofNear = BONE_ROOF_REAR; roofFar = BONE_ROOF_FRONT; atFront = false;
            } else {
                middle = BONE_NONE; roofNear = BONE_NONE; roofFar = BONE_NONE;
            }
            // On the undamaged car: the distances from the corners to the place where the end begins and from there to
            // the middle bone, each the mean of the two corners.
            if (middle != BONE_NONE) {
                CVec4 endStart;
#pragma inline_depth(0)                 // the game calls CVec4::operator= (0x116A0) here
                endStart = fx->PartAnchor(atFront, 1);
#pragma inline_depth()
                SCarPartModel *model = fx->model;
                float otherCorner, otherMiddle;
                HitEdgeDots(&model->inputRest[boneA].row[3], &endStart, &model->inputRest[middle].row[3], &cornerLength, &middleLength);
                HitEdgeDots(&model->inputRest[g_boneMirror[boneA]].row[3], &endStart, &model->inputRest[middle].row[3], &otherCorner, &otherMiddle);
                cornerLength = (otherCorner + cornerLength) * krPartHalf;
                middleLength = (otherMiddle + middleLength) * krPartHalf;
            }
            SolveHitHinge(fx);
            // A fragile car: tilts the middle bone so that the two lengths stay, and lifts the roof with it.
            if (fx->fragile && middle != BONE_NONE) {
                // The pragmas below keep operator=, operator+=, unary - and Normalise as calls (0x116A0, 0x13BD0,
                // 0x11570, 0x11640).
                CVec4 inward = Vec4Sub(fx->damage->partInput[middle].row[3],
                                  Vec4Add(fx->damage->partInput[boneA].row[3],
                                          fx->damage->partInput[g_boneMirror[boneA]].row[3]) * krPartHalf);
                inward.x = 0.0f;
                float len = inward.NormaliseLength();
                CVec4 back;
                back.x = 0.0f; back.y = 0.0f; back.z = -1.0f;
                if (middle == BONE_REAR) {
#pragma inline_depth(0)
                    inward = -inward;
#pragma inline_depth()
                }
                CVec4 axis;
                axis.x = 1.0f; axis.y = 0.0f; axis.z = 0.0f;
                float ang = AngleBetween(&inward, &back);
                if (middle == BONE_REAR)
                    ang = 0.0f - ang;
                if (!(0.0f >= len)) {
                    // The triangle with the two lengths over the line from the corners to the middle bone.
                    float x = ((cornerLength * cornerLength - middleLength * middleLength) / len + len) * krPartHalf;
                    float heightSq = cornerLength * cornerLength - x * x;
                    if (!(0.0f > heightSq)) {
                        float height = Sqrt(heightSq);
                        CVec4 perp;
                        perp.x = 0.0f; perp.y = 0.0f - inward.z; perp.z = inward.y;
                        CVec4 mid = Vec4Add(fx->damage->partInput[boneA].row[3],
                                            fx->damage->partInput[g_boneMirror[boneA]].row[3]) * krPartHalf;
                        perp = Vec4Add(inward * x, perp * height);
#pragma inline_depth(0)
                        mid += perp;
#pragma inline_depth()
                        CVec4 v = Vec4Sub(mid, fx->damage->partInput[middle].row[3]);
                        CMatrix rot;
                        rot = CMatrix::Rotation(axis, ang);
#pragma inline_depth(0)
                        v = TransformDirection(rot, v);
                        v.Normalise();
                        fx->damage->partInput[middle].row[2] = v;
#pragma inline_depth()
                        if (middle == BONE_FRONT) {
#pragma inline_depth(0)
                            fx->damage->partInput[roofNear].row[2] = v;
#pragma inline_depth()
                            float ahead = fx->damage->partInput[roofNear].row[3].z - fx->damage->partInput[BONE_FRONT].row[3].z;
                            if (ahead > 0.0f) {
                                fx->damage->partInput[roofNear].row[3].y = v.y * ahead + fx->model->inputRest[roofNear].row[3].y;
                                fx->damage->partInput[roofFar].row[3].y = v.y * ahead + fx->model->inputRest[roofFar].row[3].y;
                            }
                        }
                    }
                }
            }
            // Gives all bones that moved their matrices; the corners are turned to the new shape of the end first.
            if (middle != BONE_NONE) {
                PosePart(fx, middle);
                PosePart(fx, roofNear);
                PosePart(fx, roofFar);
            }
            if (boneA == BONE_FRONT_PLUS_X || boneA == BONE_FRONT_MINUS_X || boneA == BONE_REAR_PLUS_X || boneA == BONE_REAR_MINUS_X) {
                PairPart(fx, boneA);
                PairPart(fx, g_boneMirror[boneA]);
            }
            if (middle != BONE_NONE)
                fx->AimLinkParts(atFront);
            PosePart(fx, boneA);
            PosePart(fx, boneB);
            PosePart(fx, g_boneMirror[boneA]);
            PosePart(fx, g_boneMirror[boneB]);
            MovePartsWithBones(fx);
            HitPartLoad(this, fx->hitStrength, fx->fullHitStrength);
        }
        // The collision hull is made again if the model's hull has a skin (CSkinData::flags bit 1, tested as a byte after the shift).
        if ((unsigned char)(*(unsigned int *)&fx->def->model->hull[0x14] >> 1) & 1) {
#define OWN_HULL (((CB3VehiclePhysics *)fx->car)->OwnHull())  // the car's own hull
            fx->hullRefitted = 1;
            SkinPoints((CSkinData *)fx->def->model->hull, fx->damage->partResult);
            CCarHull *owner = OWN_HULL;
            CopyCarHull(owner, (const CCarHull *)fx->def->model->hull);
            ((CVehicleTables *)OWN_HULL)->Init();
            PartMeshRefit(fx, (SPartMesh *)OWN_HULL, g_partSkinPoints);
#undef OWN_HULL
        }
    }
    LatchBrokenPoints();
    MarkParts(this);
    UpdateWearLevel(fx);
}
#undef fx
#endif

// ---- the wear level of the car damage (0x12EBA0) -------------------------------------------------------------
// How far each corner has been pushed lengthways, and the roof down, as a share of the way it can go in its box (WearFrac).
// The weighted sum is totalWear, at most 1. The roof's and the front corners' shares also raise the damage level. A corner
// pushed in by more than half, or too far to one side (a share of the car's width), loses its wheels. For the rear corners
// the share comes out as 0, so only the shift to one side counts there.
static inline float WearFrac(float outer, float inner, float now)
{
    float way = outer - inner;
    float share = 0.0f;
    if (way > 0.0f)
        share = Abs(outer - now) / way;
    return share;
}

// FUNCTION: 0x0012eba0 ?UpdateWearLevel@@YGXPAUSCarPartFx@@@Z
// The wear level described above.
void __stdcall UpdateWearLevel(SCarPartFx *fx)
{
    // The boxes in which the points can move: A = 0, the front corner at +x; E = 1, the front corner at -x; B = 4 and D = 5,
    // the rear corners at +x and -x; C = 6, the roof. Do not rename them: their names decide their places on the stack.
    // fx->model, fx->damage and fx->weightClass must be read at every use.
    CDebugBox boxA, boxE, boxB, boxD, boxC;
    SCarPartFx *dbg = fx;               // the same object
    { CVec4 r = fx->model->inputRest[g_pointBone[POINT_FRONT_PLUS_X]].row[3]; GetBoxFrom<true>(dbg, POINT_FRONT_PLUS_X, r, &boxA); }
    { CVec4 r = fx->model->inputRest[g_pointBone[POINT_FRONT_MINUS_X]].row[3]; GetBoxFrom<true>(dbg, POINT_FRONT_MINUS_X, r, &boxE); }
    { CVec4 r = fx->model->inputRest[g_pointBone[POINT_REAR_PLUS_X]].row[3]; GetBoxFrom<true>(dbg, POINT_REAR_PLUS_X, r, &boxB); }
    { CVec4 r = fx->model->inputRest[g_pointBone[POINT_REAR_MINUS_X]].row[3]; GetBoxFrom<true>(dbg, POINT_REAR_MINUS_X, r, &boxD); }
    { CVec4 r = fx->model->inputRest[g_pointBone[POINT_ROOF]].row[3]; GetBoxFrom<true>(dbg, POINT_ROOF, r, &boxC); }
    // How far each corner is pushed in and the roof down, 0..1.
    // The original takes (min - max) for the rear corners, so their two shares are always 0.
    float frontPlusPush = WearFrac(boxA.max.z, boxA.min.z, fx->damage->partInput[BONE_FRONT_PLUS_X].row[3].z);
    float frontMinusPush = WearFrac(boxE.max.z, boxE.min.z, fx->damage->partInput[BONE_FRONT_MINUS_X].row[3].z);
    float rearPlusPush = WearFrac(boxB.min.z, boxB.max.z, fx->damage->partInput[BONE_REAR_PLUS_X].row[3].z);
    float rearMinusPush = WearFrac(boxD.min.z, boxD.max.z, fx->damage->partInput[BONE_REAR_MINUS_X].row[3].z);
    float roofPush = WearFrac(boxC.max.y, boxC.min.y, fx->damage->partInput[BONE_ROOF_FRONT].row[3].y);
    // How far each corner has gone sideways, as a share of the car's width.
    float inv = 1.0f / Abs(fx->model->inputRest[BONE_FRONT_PLUS_X].row[3].x - fx->model->inputRest[BONE_FRONT_MINUS_X].row[3].x);
    float frontPlusShift = (fx->damage->partInput[BONE_FRONT_PLUS_X].row[3].x - fx->model->inputRest[BONE_FRONT_PLUS_X].row[3].x) * inv;
    float frontMinusShift = (fx->damage->partInput[BONE_FRONT_MINUS_X].row[3].x - fx->model->inputRest[BONE_FRONT_MINUS_X].row[3].x) * inv;
    float inv2 = 1.0f / Abs(fx->model->inputRest[BONE_FRONT_PLUS_X].row[3].x - fx->model->inputRest[BONE_FRONT_MINUS_X].row[3].x);
    float rearPlusShift = (fx->damage->partInput[BONE_REAR_PLUS_X].row[3].x - fx->model->inputRest[BONE_REAR_PLUS_X].row[3].x) * inv2;
    float rearMinusShift = (fx->damage->partInput[BONE_REAR_MINUS_X].row[3].x - fx->model->inputRest[BONE_REAR_MINUS_X].row[3].x) * inv2;
    // The wear of the whole car.
    float total = roofPush * krPartHalf;
    total = total + rearMinusPush * 0.35f;
    total = total + rearPlusPush * 0.35f;
    total = total + frontMinusPush * 0.35f;
    total = total + frontPlusPush * 0.35f;
    fx->totalWear = total;
    fx->totalWear = MinF(total, 1.0f);
    // The damage level that the player sees on the car: the roof counts most.
    SCarDamage *damage = fx->damage;
    if (damage->level != DAMAGELEVEL_WORST) {
        float v = roofPush * 3.0f + frontMinusPush + frontPlusPush;
        float hi = !fx->weightClass ? krPartWearHigh : krPartWornHigh;
        if (v > hi) {
            damage->level = DAMAGELEVEL_WORST;
            damage->pending |= DAMAGEFX_GLASS;
        } else {
            float lo = !fx->weightClass ? krPartWearLow : krPartWornLow;
            if (v > lo)
                damage->level = DAMAGELEVEL_WORN;
        }
    }
    // How far to one side a corner may go before its wheels come off, at the front and at the rear. No limit for traffic.
    float frontLow = -3.4028235e+38f, frontHigh = 3.4028235e+38f, rearLow = -3.4028235e+38f, rearHigh = 3.4028235e+38f;
    CCarEntity *car = fx->car;
    if (car) {
        char kind = car->m_driverKind;
        if (kind == DRIVERKIND_LOCAL || kind == DRIVERKIND_AI || kind == DRIVERKIND_NETWORK) {
            frontLow = krRacerFrontShiftLow; frontHigh = krRacerFrontShiftHigh; rearLow = -0.3f; rearHigh = krRacerRearShiftHigh;
        }
    }
    if (frontMinusPush > 0.5f || frontMinusShift > frontHigh || frontLow > frontMinusShift) {
        if (fx->def->model->numWheels > 0)
            fx->damage->wheelWear[0] = 1.0f;
    }
    if (frontPlusPush > 0.5f || frontPlusShift > frontHigh || frontLow > frontPlusShift) {
        if (fx->def->model->numWheels > 1)
            fx->damage->wheelWear[1] = 1.0f;
    }
    if (rearMinusPush > 0.5f || rearMinusShift > rearHigh || rearLow > rearMinusShift) {
        if (fx->def->model->numWheels > 2)
            fx->damage->wheelWear[2] = 1.0f;
        if (fx->def->model->numWheels > 4)
            fx->damage->wheelWear[4] = 1.0f;
    }
    if (rearPlusPush > 0.5f || rearPlusShift > rearHigh || rearLow > rearPlusShift) {
        if (fx->def->model->numWheels > 3)
            fx->damage->wheelWear[3] = 1.0f;
        if (fx->def->model->numWheels > 5)
            fx->damage->wheelWear[5] = 1.0f;
    }
}

// Update must call the hit step through this wrapper.
static __forceinline void RunHitStep(SCarPartFx *dyn) { dyn->WorkInHit(); }

// FUNCTION: 0x0012f820
// Works in the rest of the strong hits, which are spread over several frames: from each of the four waiting hits it takes a
// strength of up to 20 a second (dirTime.w holds what is left) and gives it to WorkInHit, without a sound.
void SCarPartFx::Update()
{
    float step = g_frameTime * kTwenty;
    for (int i = 0; i < 4; i++) {
        SCarPartHit *h = &hits[i];
        if (h->dirTime.w > 0.0f) {
            hitStrength = MinF(step, h->dirTime.w);
            *(CVec4 *)hitDir = h->dirTime;
            hitPos = h->pos;
            fullHitStrength = 0.0f;
            h->dirTime.w -= step;
            RunHitStep(this);
            h->framesLeft--;
        }
    }
}

static __forceinline float UnitSign(float x)
{
    union { float f; unsigned int u; } s;
    s.f = x;
    s.u = (s.u & 0xbf800000) | 0x3f800000;
    return s.f;
}

// FUNCTION: 0x0012f8e0
// Keeps a corner that has been pushed to one side from being pushed back: if point `type` is a corner, has moved sideways
// by krPartStillDistance or more, and the hit points to the other side, the hit's direction is set to 0. True then.
// MATCH_VOLATILE: must be one volatile union, reused for both signs.
bool SCarPartFx::ClearOpposedHit(int type)
{
    if (type == POINT_FRONT_PLUS_X || type == POINT_FRONT_MINUS_X || type == POINT_REAR_PLUS_X || type == POINT_REAR_MINUS_X) {
        int slot = g_pointBone[type];
        float d = damage->partInput[slot].row[3].x - model->inputRest[slot].row[3].x;
        if (krPartStillDistance > Abs(d))
            return false;
        MATCH_VOLATILE union { float f; unsigned int u; } s;
        s.f = d;
        s.u = (s.u & 0xbf800000) | 0x3f800000;
        float sd = s.f;
        s.f = hitDir[0];
        s.u = (s.u & 0xbf800000) | 0x3f800000;
        if (!(sd == s.f)) {
            ((CVec4 *)hitDir)->v = _mm_setzero_ps();
            return true;
        }
    }
    return false;
}

// FUNCTION: 0x0012f9b0 AddHit
// Keeps a hit for the next frames (SCarPartFx::Update), with the strength t that is still to be worked in: in the first free
// place, else in that of the weakest.
void __stdcall AddHit(const float *dir, SCarPartFx *obj, const CVec4 *pos, float t)
{
    CONV_STACK(pos);
    CONV_STACK(t);
    int i;
    int idx = 0;
    float best = 3.4028235e38f;
    for (i = 0; i < 4; i++) {
        if (obj->hits[i].dirTime.w <= 0.0f) {
            idx = i;
            break;
        }
        if (obj->hits[i].dirTime.w < best) {
            best = obj->hits[i].dirTime.w;
            idx = i;
        }
    }
    SCarPartHit *h = &obj->hits[idx];
    h->pos = *pos;
    CVec4 *d = &obj->hits[idx].dirTime;
    d->x = dir[0];
    d->y = dir[1];
    d->z = dir[2];
    obj->hits[idx].dirTime.w = t;
    obj->hits[idx].framesLeft = 3;
}

#pragma inline_depth(0)                 // the game calls Normalise, Length, IsNearZero, TransformPoint/Direction, operator*= out of line here
// The scale per axis of a hit that is not on the roof (0x40AF40, and 0x40AF50 for a `fragile` car).
#include "core/vec4init.h"
extern CVec4F g_dentScaleA;           // 0x0040AF40
extern CVec4F g_dentScaleB;           // 0x0040AF50

// FUNCTION: 0x0012fa40 ?ImpactVehicleDeform@@YGXPAUSCarDamage@@HPAUSCarPartFx@@PAUCCarView@@PAUSCarDefinition@@_KHHPBUCVec4@@5M_N@Z
// One hit on a car dents its body. pos and dir are in the world, block is the damage solver of the car (SCarDamage::fx),
// trafficType that of a traffic car (1 or 12 for others), slotType the ESlotType of this car, damageCause an EDamageCause.
// - a weak hit (below 1500) that points almost straight up counts only with its sideways part;
// - the weight class (3 for the types 6..10, else by the model's size along z, with a few cars fixed by id) sets how much
//   of the strength counts;
// - a hit on the roof keeps its direction; any other is scaled per axis, and does not push a corner back (ClearOpposedHit);
// - unless atOnce is set, a strong hit is spread over time: this frame takes a limited share, AddHit keeps the rest;
// - WorkInHit (0x12E4D0) then bends the car.
void __stdcall ImpactVehicleDeform(SCarDamage *damage, int trafficType, SCarPartFx *block, CCarView *car, SCarDefinition *def,
                                CgsID owner, int slotType, int damageCause, const CVec4 *pos, const CVec4 *dir,
                                float dist, bool atOnce)
{
    CONV_STACK(block); CONV_STACK(car); CONV_STACK(def); CONV_STACK(owner); CONV_STACK(slotType);
    // `dir` must have no CONV_STACK: it would change the caller HitAtBoxPoint.
    CONV_STACK(damageCause); CONV_STACK(pos); CONV_STACK(dist); CONV_STACK(atOnce);
    SCarPartFx *fx = block;
    SCarPartFx *dyn = block;
    fx->damage = damage;
    if (!damage)
        return;
    fx->def = def;
    if (!def)
        return;
    fx->model = fx->def->model;
    if (!fx->model)
        return;
    if (0.0f >= dist)
        return;
    if (fx->fragile && damageCause == DAMAGECAUSE_LANDING)
        return;
    // A weak hit that points up: only its sideways part.
    CVec4 d;
    d.v = dir->v;                       // must be copied through `.v`
    d.Normalise();
    if (dist < 1500.0f && d.y > 0.9f) {
        d *= dist;
        d.y = 0.0f;
        dist = d.Length();
        if (IsNearZero(dist))
            return;
        d.Normalise();
    }
    const SCarDefinition *dd = def;
    float length = dd->model->boxMax.z - dd->model->boxMin.z;   // must be read through def
    // How heavy the car counts.
    if (trafficType >= 6 && trafficType <= 10) {
        fx->weightClass = HIT_WEIGHT_3;
    } else {
        if (length > krShortCarLength)
            fx->weightClass = HIT_WEIGHT_LONG;
        else
            fx->weightClass = HIT_WEIGHT_CAR;
        // HEVYCAR7, 8, 9 and 10 and HSPCCAR36; then HEVYCAR29.
        if (owner == 0x7704283867D5A000ULL || owner == 0x7704283867FCB000ULL || owner == 0x770428386823C000ULL ||
            owner == 0x7704283866EE2E00ULL || owner == 0x790798FBA1422A00ULL)
            fx->weightClass = HIT_WEIGHT_LONG;
        else if (owner == 0x77042838671E0800ULL)
            fx->weightClass = HIT_WEIGHT_2;
    }
    // Notes the hit and gives it the strength that belongs to the weight class.
    fx->ownSlotType = slotType;
    fx->damageCause = damageCause;
    fx->hitStrength = dist;
    fx->car = (CCarEntity *)car;
    fx->carId = owner;                // must be set here
    fx->m_188 = 0;
    switch (fx->weightClass) {
    case HIT_WEIGHT_CAR:
        fx->hitStrength = dist * 0.0003125f;
        break;
    case HIT_WEIGHT_2:
        fx->hitStrength = dist * 0.000208333338f;   // 1/4800 (0x3B1E74)
        break;
    case HIT_WEIGHT_LONG:                           // must stay a case of its own
        fx->hitStrength = dist * 0.00015625f;
        break;
    default:
        fx->hitStrength = dist * 0.00015625f;
        break;
    }
    if (fx->fragile)
        fx->hitStrength = fx->hitStrength * 1.5f;
    CMatrix mat;                        // from the world to the car; must be copied row by row
    const CMatrix *src = &fx->def->m;
    mat.row[0].v = src->row[0].v;
    mat.row[1].v = src->row[1].v;
    mat.row[2].v = src->row[2].v;
    mat.row[3].v = src->row[3].v;
    InvertRigid(&mat);
    *(CVec4 *)&fx->hitPos = TransformPoint(mat, *pos);
    *(CVec4 *)fx->hitDir = TransformDirection(mat, d);
    // The wear of the parts before the hit, for UpdatePartStates.
    for (int i = 0; i < fx->def->model->numParts; i++)
        fx->wearBefore[i] = fx->damage->partWear[i];
    if (fx->hitStrength > 5.0f)
        dyn->WearByHit(fx->hitStrength);
    // The direction: kept for the roof, scaled for the body.
    CVec4 *v = (CVec4 *)fx->hitDir;
    if (dyn->IsRoofHit()) {
        fx->hitStrength = fx->damageScale * fx->hitStrength;
    } else {
        float t = fx->hitStrength;
        v->v = _mm_mul_ps(v->v, _mm_load1_ps(&t));
        if (fx->fragile)
            *v *= g_dentScaleB;
        else
            *v *= g_dentScaleA;
        if (damageCause != DAMAGECAUSE_LANDING) {   // which keeps its strength as it is
            fx->hitStrength = v->Length() * fx->damageScale;
            fx->hitDir[1] = fx->hitDir[1] / fx->damageScale;
        }
        if (fx->hitStrength < 1.52587891e-05f)
            return;
        if (IsNearZero(*v))
            return;
        v->Normalise();
        if (fx->model->canDeform) {
            fx->NearestParts(&fx->hitPos, &fx->nearestPointA, &fx->nearestPointB, &fx->nearestShare);
            dyn->ClearOpposedHit(fx->nearestPointA);
            dyn->ClearOpposedHit(fx->nearestPointB);
        }
    }
    if (1.0f >= fx->damageScale)
        fx->damageScale = 3.0f;
    fx->hitStrength = fx->hitStrength * krHitStrengthScale;
    // Do not name this local after a register (`cl`): the asm below would then write the register.
    float clamped;
#if defined(_M_IX86)
    // HAND-ASM: ClampF (core/maths.h) written out, because inline_depth(0) keeps the helper out of line.
    {
        float hi = 1.0f, lo = 0.0f, x = fx->hitStrength;
        __asm movss xmm0, x
        __asm maxss xmm0, lo
        __asm minss xmm0, hi
        __asm movss clamped, xmm0
    }
#else
    clamped = fx->hitStrength < 0.0f ? 0.0f : (fx->hitStrength > 1.0f ? 1.0f : fx->hitStrength);
#endif
    fx->hitStrength = clamped;
    fx->fullHitStrength = clamped;
    if (!atOnce) {
        float lim = g_frameTime * kTwenty;
        if (clamped > lim) {
            AddHit(fx->hitDir, dyn, &fx->hitPos, clamped - lim);
            fx->hitStrength = lim;
        }
    }
    dyn->WorkInHit();                 // must not go through RunHitStep
}
#pragma inline_depth()
static __forceinline void PartSetIdentity(CMatrix *m)
{
    m->row[0].v = g_vecX.v;
    m->row[1].v = g_vecY.v;
    m->row[2].v = g_vecZ.v;
    m->row[3].v = g_vecOrigin.v;
}

// FUNCTION: 0x0012fee0
// Makes the car whole again: bones, parts and wheels at the model's places, no wear, all states and flags cleared. Each part
// gets new random limits for bending, hanging loose and tearing off.
void SCarPartFx::Reset(SCarDefinition *def_, SCarDamage *damage_)
{
    CONV_STACK(def_); CONV_STACK(damage_);
    SCarPartFx *fx = this;
    SCarDamage *damage = damage_;
    SCarDefinition *def = def_;
    CRandom *rng = (CRandom *)fx;
    fx->hullRefitted = 0;
    fx->fragile = 0;
    fx->damageScale = 1.0f;
    fx->m_18c = 0;
    // How much wear each part stands this time.
    for (int i = 0; i < def->model->numParts; i++) {
        float r;
        r = ((float)rng->Int() * g_breakerRandScale + 1.0f) * krPartHalf;
        damage->wearToBend[i] = r * krWearToBendMost;
        r = ((float)rng->Int() * g_breakerRandScale + 1.0f) * krPartHalf;
        damage->wearToHang[i] = r * krWearToHangMost;
        damage->wearToTear[i] = ((float)rng->Int() * g_breakerRandScale * krPartRandomRange + 0.7f) * krWearToTearScale;
    }
    // The bones, the parts with their pieces, and the wheels go back to the model's places.
    for (int i = 0; i < 8; i++) {
        PartSetIdentity(&damage->partResult[i]);
        const SCarPartModel *model = def->model;    // must be a local here, but not in the next loop
        if (model)
            damage->partInput[i] = model->inputRest[i];
    }
#if defined(_M_IX86) && defined(_MSC_VER) && _MSC_VER < 1400
    // ONLY-MATCHING: unused locals, no code (0x130230); their number is fitted, see core/deadlocals.h.
    DEAD_LOCALS_64()
    DEAD_LOCALS_64()
    DEAD_LOCALS_8()
    DEAD_LOCALS_8()
    DEAD_LOCALS_8()
    DEAD_LOCALS_8()
    DEAD_LOCALS_8()
#endif
    for (int i = 0; i < def->model->numParts; i++) {
        if (def->model)
            damage->partBase[i] = def->model->partBase[i];
        for (int j = 0; j < 2; j++) {
            damage->pairAngle[i * 2 + j] = 0.0f;
            PartSetIdentity(&damage->partPairA[i * 2 + j]);
            if (def->model) {
                damage->partPairB[i * 2 + j] = def->model->pairRest[i * 2 + j];
                *(int *)&damage->pairLength[i * 2 + j] = *(const int *)&def->model->pairLength[i * 2 + j];    // copied as an int
            }
        }
    }
    int i;
    for (i = 0; i < 6; i++)
        if (def->model)
            damage->wheelMatrix[i] = def->model->wheelRest[i];
    // No damage, no wear.
    damage->deformed = 0;
    for (i = 0; i < def->model->numParts; i++)
        damage->partFlags[i] = 0;
    damage->level = DAMAGELEVEL_HEALTHY;
    damage->wear = 0.0f;
    damage->pending = 0;
    damage->pointMask = 0;
    for (i = 0; i < 6; i++) {
        damage->wheelState[i] = PART_ATTACHED;
        float *wear = &damage->wheelWear[i];
        *wear = 0.0f;
        float *timer = &damage->wheelTimer[i];
        *timer = 0.0f;
    }
    for (i = 0; i < def->model->numParts; i++) {
        damage->partState[i] = PART_ATTACHED;
        damage->partWear[i] = 0.0f;
    }
    // The solver: no car, no hit, nothing waiting.
    fx->car = 0;
    fx->carId = 0;
    fx->def = 0;
    fx->damage = 0;
    fx->model = 0;
    fx->weightClass = HIT_WEIGHT_CAR;
    fx->wreckOnWorld = 0;
    fx->totalWear = 0.0f;
    fx->ownSlotType = 8;
    fx->damageCause = DAMAGECAUSE_NONE;
    fx->hullRefitted = 0;
    for (i = 0; i < 6; i++)
        fx->wearBefore[i] = 0.0f;
    fx->nearestShare = 0.0f;
    fx->nearestPointA = POINT_REAR_PLUS_X;
    fx->nearestPointB = POINT_REAR_PLUS_X;
    fx->hitStrength = 0.0f;
    fx->fullHitStrength = 0.0f;
    fx->hitPos.v = _mm_setzero_ps();
    ((CVec4 *)fx->hitDir)->v = _mm_setzero_ps();
    for (i = 0; i < 4; i++) {
        AssignRef(fx->hits[i].dirTime.x, 0.0f);
        AssignRef(fx->hits[i].dirTime.y, 0.0f);
        AssignRef(fx->hits[i].dirTime.z, 0.0f);
        AssignRef(fx->hits[i].dirTime.w, 0.0f);
        fx->hits[i].pos.x = 0.0f;
        fx->hits[i].pos.y = 0.0f;
        fx->hits[i].pos.z = 0.0f;
    }
}

// CVec4::Normalise (0x11640) as a call; TriProject must use it (0x130979).
#pragma inline_depth(0)
static __forceinline void TriNormaliseOutOfLine(CVec4 &v) { v.Normalise(); }
#pragma inline_depth()

// FUNCTION: 0x00130700 TriProject
// Projects p onto the plane of triangle (v0,v1,v2) with normal n (written to *out); false when p is
// further than sqrt(maxSq) from the plane, otherwise moves *out onto the nearest point of the triangle.
// The order of the parameters, the shared `aside`, and fromCentre assigned after its declaration must stay.
bool TriProject(const CVec4 *v1, const CVec4 *v2, const CVec4 *p, const CVec4 *v0, const CVec4 *n, CVec4 *out, float maxSq)
{
    CONV_STACK(p);
    CONV_STACK(v0);
    CONV_STACK(maxSq);
    CVec4 centre = Vec4Add(Vec4Add(*v0, *v1), *v2) * 0.33333334f;
    CVec4 fromCentre;
    fromCentre = Vec4Sub(*p, centre);
    float dist = fromCentre.Dot(*n);
    if (dist * dist > maxSq)
        return false;
    CVec4 onPlane = Vec4Sub(*p, *n * dist);
    *out = onPlane;
    // The edge on whose side of the centre the point lies.
    CVec4 planeFromCentre = Vec4Sub(onPlane, centre);
    CVec4 start, end, aside;
    aside = Vec4Cross(Vec4Sub(*v0, centre), *n);
    if (aside.Dot(planeFromCentre) > 0.0f) {
        aside = Vec4Cross(Vec4Sub(*v1, centre), *n);
        if (0.0f >= aside.Dot(planeFromCentre)) {
            start = *v0;
            end = *v1;
        } else {
            start = *v1;
            end = *v2;
        }
    } else {
        aside = Vec4Cross(Vec4Sub(*v2, centre), *n);
        if (aside.Dot(planeFromCentre) > 0.0f) {
            start = *v2;
            end = *v0;
        } else {
            start = *v1;
            end = *v2;
        }
    }
    // Beyond an end of it that corner is the nearest; else, if the point lies outside, its place on the edge.
    CVec4 fromStart = Vec4Sub(onPlane, start);
    CVec4 edge = Vec4Sub(end, start);
    if (0.0f >= fromStart.Dot(edge)) {
        *out = start;
        return true;
    }
    if (Vec4Sub(onPlane, end).Dot(edge) >= 0.0f) {
        *out = end;
        return true;
    }
    CVec4 outward = Vec4Cross(*n, edge);
    TriNormaliseOutOfLine(outward);
    float outside = fromStart.Dot(outward);
    if (outside > 0.0f)
        *out -= outward * outside;
    return true;
}

// FUNCTION: 0x001309f0
// The point of a mesh's surface nearest to `point` (*out) and its distance; FLT_MAX for a mesh without triangles.
float MeshClosest(const SPartMesh *mesh, const CVec4 *verts, const CVec4 *point, CVec4 *out)
{
    float bestSq = 3.4028235e38f;
    CVec4 bestPt;
    const unsigned char *tri = mesh->tris;
    const CVec4 *normal = mesh->normals;
    for (int i = mesh->triCount; i > 0; i--) {
        CVec4 triNormal, corner0, corner1, corner2;
        triNormal = *normal;
        corner0 = verts[tri[0]];
        corner1 = verts[tri[1]];
        corner2 = verts[tri[2]];
        CVec4 hit;
        if (TriProject(&corner1, &corner2, point, &corner0, &triNormal, &hit, bestSq)) {
            CVec4 toPoint = Vec4Sub(*point, hit);
            float distSq = LengthSq(toPoint);
            if (bestSq > distSq) {
                bestSq = distSq;
                bestPt = hit;
            }
        }
        tri += 3;                       // must come before normal++
        normal++;
    }
    if (bestSq < 3.4028235e38f) {
        *out = bestPt;
        return Sqrt(bestSq);
    }
    return 3.4028235e38f;
}

// FUNCTION: 0x00130b40
// Finds the mesh point for a place in the car's box (t runs 0..1 along each axis of the box): the nearest vertex that
// follows bone `type` (bytes +8/+9 of its record), or for type 8, or a bone without vertices, the nearest surface point.
void SCarPartFx::FindPointNearestTo(const CVec4 *t, const SPartMesh *mesh, const CVec4 *verts, int type, CVec4 *out)
{
    CVec4 pt;
    pt.v = _mm_add_ps(def->model->boxMin.v,
                      _mm_mul_ps(t->v, _mm_sub_ps(def->model->boxMax.v, def->model->boxMin.v)));
    if (type == BONE_NONE) {
        MeshClosest(mesh, verts, &pt, out);
        return;
    }
    int best = -1;
    float bestD = 3.4028235e38f;
    for (int i = 0; i < mesh->vertCount; i++) {
        const unsigned char *skin = mesh->vertexBones + i * 12;
        if (skin[8] == type || skin[9] == type) {
            float d = Vec4Sub(verts[i], pt).Length();
            if (bestD > d) {
                bestD = d;
                best = i;
            }
        }
    }
    if (best < 0) {
        MeshClosest(mesh, verts, &pt, out);
        return;
    }
    *out = verts[best];
}

static __forceinline CVec4 ProbeEdgePoint(const CVec4 &o, const CVec4 &d, float s, float dy)
{
    CVec4 r = Vec4Add(o, d * s);
    r.y += dy;
    return r;
}

// Half of z as a share of the car's length dz, from the rear. The division must be made here.
static __forceinline float ProbeUnitZ(const SCarDefinition *owner, float z, float dz)
{
    return (z * krPartHalf - owner->model->boxMin.z) * (1.0f / dz);
}

// a - b; must stay one expression, without a named result as in Vec4Sub.
static __forceinline CVec4 SubDirect(const CVec4 &a, const CVec4 &b)
{
    return CVec4(_mm_sub_ps(a.v, b.v));
}

// The distance between two corners of the roof, for the test below.
// ONLY-MATCHING: the choice between two equal values and the parameter `used`.
static __forceinline float EndWidth(const CVec4 &a, const CVec4 &b, const void *used)
{
    CVec4 to;
    to = b;
    return Vec4Sub(a, used ? to : to).Length();
}

// FUNCTION: 0x00130c80 ?GetHullPoints@SCarPartFx@@QAEXPAUCVec4@@000000000000000PBUSPartMesh@@PBU2@@Z
// The sixteen points from which the car's hull is fitted, as the car is now:
// - the four corners of the body, each at its lower and upper edge (meshExtents apart);
// - the middle of the +x side, low and high, and of the -x side, on the mesh;
// - the corners of the roof, front (vertices of bone 7) and rear (bone 6), or anywhere on the mesh at the height of
//   the car's box if an end has no width; if a long edge of the roof is shorter than 0.2 both are made anew, 0.1 long on
//   the +x side and 0.2 on the -x side;
// - the upper points of the sides, unless they lie ahead of both ends of the roof's edge, are put between the lower point
//   and the roof.
void SCarPartFx::GetHullPoints(CVec4 *frontPlusLow, CVec4 *frontPlusHigh, CVec4 *frontMinusLow, CVec4 *frontMinusHigh,
                                CVec4 *sidePlusLow, CVec4 *sidePlusHigh, CVec4 *sideMinusLow, CVec4 *sideMinusHigh,
                                CVec4 *rearPlusLow, CVec4 *rearPlusHigh, CVec4 *rearMinusLow, CVec4 *rearMinusHigh,
                                CVec4 *roofFrontPlus, CVec4 *roofFrontMinus, CVec4 *roofRearPlus, CVec4 *roofRearMinus,
                                const SPartMesh *mesh, const CVec4 *verts)
{
    // The corners: the bone lies half way up, both along its own up direction.
    *frontPlusLow = damage->partInput[BONE_FRONT_PLUS_X].row[3];
    *rearPlusLow = damage->partInput[BONE_REAR_PLUS_X].row[3];
    *frontMinusLow = damage->partInput[BONE_FRONT_MINUS_X].row[3];
    *rearMinusLow = damage->partInput[BONE_REAR_MINUS_X].row[3];
    *frontPlusHigh = *frontPlusLow;
    *rearPlusHigh = *rearPlusLow;
    *frontMinusHigh = *frontMinusLow;
    *rearMinusHigh = *rearMinusLow;
    CVec4 p;
    p = Vec4Sub(*frontPlusLow, damage->partInput[BONE_FRONT_PLUS_X].row[1] * krPartHalf * meshExtents[0]);
    float frontPlusY = p.GetY();
    p = Vec4Sub(*rearPlusLow, damage->partInput[BONE_REAR_PLUS_X].row[1] * krPartHalf * meshExtents[1]);
    float rearPlusY = p.GetY();
    p = Vec4Sub(*frontMinusLow, damage->partInput[BONE_FRONT_MINUS_X].row[1] * krPartHalf * meshExtents[2]);
    float frontMinusY = p.GetY();
    p = Vec4Sub(*rearMinusLow, damage->partInput[BONE_REAR_MINUS_X].row[1] * krPartHalf * meshExtents[3]);
    float rearMinusY = p.GetY();
    frontPlusLow->SetY(frontPlusY);
    rearPlusLow->SetY(rearPlusY);
    frontMinusLow->SetY(frontMinusY);
    rearMinusLow->SetY(rearMinusY);
    frontPlusHigh->SetY(frontPlusY + meshExtents[0]);
    rearPlusHigh->SetY(rearPlusY + meshExtents[1]);
    frontMinusHigh->SetY(frontMinusY + meshExtents[2]);
    rearMinusHigh->SetY(rearMinusY + meshExtents[3]);

    // The middles of the two sides; the lower points no higher than the front bone.
    SCarPartFx *probe = this;
    probe->FindPointNearestTo(&g_partProbeAxis[0], mesh, verts, BONE_NONE, sidePlusLow);
    probe->FindPointNearestTo(&g_partProbeAxis[1], mesh, verts, BONE_NONE, sidePlusHigh);
    probe->FindPointNearestTo(&g_partProbeAxis[2], mesh, verts, BONE_NONE, sideMinusLow);
    probe->FindPointNearestTo(&g_partProbeAxis[3], mesh, verts, BONE_NONE, sideMinusHigh);
    float cap = damage->partInput[BONE_FRONT].row[3].y;
    sidePlusLow->y = MinF(cap, sidePlusLow->y);
    sideMinusLow->y = MinF(cap, sideMinusLow->y);

    // Where the roof begins and ends, as shares of the car's length; then its corners.
    float dz = def->model->boxMax.z - def->model->boxMin.z;
    SCarPartModel *undamaged = model;
    const SCarDamage *pose = damage;
    // front's height difference must go through the member, not through the local.
    CVec4 front;
    front = ProbeEdgePoint(pose->partInput[BONE_FRONT].row[3], pose->partInput[BONE_FRONT].row[2], undamaged->partScale[BONE_FRONT],
                           (model->inputRest[BONE_ROOF_FRONT].row[3].y - model->inputRest[BONE_FRONT].row[3].y) * 0.4f);
    float roofStart = ProbeUnitZ(def, front.z, dz);
    CVec4 rear;
    rear = ProbeEdgePoint(pose->partInput[BONE_REAR].row[3], pose->partInput[BONE_REAR].row[2], undamaged->partScale[BONE_REAR],
                          (model->inputRest[BONE_ROOF_REAR].row[3].y - model->inputRest[BONE_REAR].row[3].y) * krPartHalf);
    float roofEnd = ProbeUnitZ(def, rear.z, dz);
    CVec4 atFrontPlus, atFrontMinus, atRearPlus, atRearMinus;
    atFrontPlus.x = 1.0f; atFrontPlus.y = 1.0f; atFrontPlus.z = roofStart;
    atFrontMinus.x = 0.0f; atFrontMinus.y = 1.0f; atFrontMinus.z = roofStart;
    atRearPlus.x = 1.0f; atRearPlus.y = 1.0f; atRearPlus.z = roofEnd;
    atRearMinus.x = 0.0f; atRearMinus.y = 1.0f; atRearMinus.z = roofEnd;
    probe->FindPointNearestTo(&atFrontPlus, mesh, verts, BONE_ROOF_FRONT, roofFrontPlus);
    probe->FindPointNearestTo(&atFrontMinus, mesh, verts, BONE_ROOF_FRONT, roofFrontMinus);
    probe->FindPointNearestTo(&atRearPlus, mesh, verts, BONE_ROOF_REAR, roofRearPlus);
    probe->FindPointNearestTo(&atRearMinus, mesh, verts, BONE_ROOF_REAR, roofRearMinus);

    // A roof without width at one end: takes any points of the mesh there.
    if (Vec4Sub(*roofFrontPlus, *roofFrontMinus).Length() < kTwentieth || EndWidth(*roofRearPlus, *roofRearMinus, verts) < kTwentieth) {
        probe->FindPointNearestTo(&atFrontPlus, mesh, verts, BONE_NONE, roofFrontPlus);
        probe->FindPointNearestTo(&atFrontMinus, mesh, verts, BONE_NONE, roofFrontMinus);
        probe->FindPointNearestTo(&atRearPlus, mesh, verts, BONE_NONE, roofRearPlus);
        probe->FindPointNearestTo(&atRearMinus, mesh, verts, BONE_NONE, roofRearMinus);
        float y = def->model->boxMax.y;
        roofFrontPlus->y = y;
        roofFrontMinus->y = y;
        roofRearPlus->y = y;
        roofRearMinus->y = y;
    }
    // The roof's two long edges; one too short is made longer.
    CVec4 rearCorner;
    rearCorner = *roofRearPlus;
    CVec4 frontCorner;
    frontCorner = *roofFrontPlus;
    CVec4 edgePlus = Vec4Sub(frontCorner, rearCorner);
    CVec4 edgeMinus = Vec4Sub(*roofFrontMinus, *roofRearMinus);
    if (edgePlus.Length() < 0.2f || edgeMinus.Length() < 0.2f) {
        roofFrontPlus->z = roofFrontPlus->z + 0.1f;
        roofRearPlus->z = roofFrontPlus->z - 0.1f;
        roofFrontMinus->z = roofFrontPlus->z + 0.1f;
        roofRearMinus->z = roofFrontPlus->z - 0.1f;
        rearCorner = *roofRearPlus;
        frontCorner = *roofFrontPlus;
        edgePlus = Vec4Sub(frontCorner, rearCorner);
        edgeMinus = Vec4Sub(*roofFrontMinus, *roofRearMinus);
    }
    // The upper points of the sides. For the -x side the original tests once with the direction of the +x edge.
    edgePlus.Normalise();
    if (edgePlus.Dot(SubDirect(*sidePlusHigh, frontCorner)) < kTwentieth || edgePlus.Dot(SubDirect(*sidePlusHigh, rearCorner)) < kTwentieth) {
        *sidePlusHigh = *sidePlusLow;
        sidePlusHigh->y = roofFrontPlus->y * 0.6f + sidePlusLow->y * 0.4f;
    }
    edgeMinus.Normalise();
    if (edgePlus.Dot(SubDirect(*sideMinusHigh, *roofFrontMinus)) < kTwentieth || edgeMinus.Dot(SubDirect(*sideMinusHigh, *roofRearMinus)) < kTwentieth) {
        *sideMinusHigh = *sideMinusLow;
        sideMinusHigh->y = roofFrontMinus->y * 0.6f + sideMinusLow->y * 0.4f;
    }
}

// FUNCTION: 0x001314d0 ?PartMeshRefit@@YGXPAUSCarPartFx@@PAUSPartMesh@@PBUCVec4@@@Z
// Makes the car's collision hull anew from its deformed points `src`: copies them in and works out every triangle's plane
// (unit normal, w = -n.v0; (0,0,1) for a degenerate one). Then takes the sixteen points of GetHullPoints from that mesh and
// makes the simpler hull of twelve points from them, in the same `hull`: BuildPartHull writes over the first one, and its
// planes have w = +n.v0. g_partVerts points at the sixteen points and at the hull meanwhile.
void __stdcall PartMeshRefit(SCarPartFx *probe, SPartMesh *hull, const CVec4 *src)
{
    for (int i = 0; i < hull->vertCount; i++)
        hull->verts[i] = src[i];
    for (int i = 0; i < hull->triCount; i++) {
        int a = hull->tris[i * 3];
        CVec4 n = Vec4Cross(Vec4Sub(hull->verts[hull->tris[i * 3 + 2]], hull->verts[a]),
                            Vec4Sub(hull->verts[hull->tris[i * 3 + 1]], hull->verts[a]));
        if (LengthSq(n) < kVec4ZeroLenSq) {
            n.x = 0.0f;
            n.y = 0.0f;
            n.z = 1.0f;
        } else {
            n.Normalise();
        }
        CVec4 *pl = &hull->normals[i];
        pl->x = n.x;
        pl->y = n.y;
        pl->z = n.z;
        hull->normals[i].w = 0.0f - n.Dot(hull->verts[a]);
    }
    SPartVert recs[16];
    SPartBoxPts box;
    probe->GetHullPoints(&recs[0].pos, &recs[1].pos, &recs[2].pos, &recs[3].pos, &recs[4].pos, &recs[5].pos,
                       &recs[6].pos, &recs[7].pos, &recs[8].pos, &recs[9].pos, &recs[10].pos, &recs[11].pos,
                       &recs[12].pos, &recs[13].pos, &recs[14].pos, &recs[15].pos, hull, src);
    g_partVerts.verts = recs;
    g_partVerts.mesh = hull;
    PartBoxFit(&g_partVerts, &box, probe->meshExtents);
    SPartBoxPts *r = PartBoxFromVerts(&g_partVerts, &box);
    BuildPartHull((CPartHull *)&g_partVerts, (const CVec4 *)r);
}

// ==== data this file owns, in the original's order ====
#include "core/startvalue.h"
#include "core/vec4init.h"
int g_boneMirror[8] = { 3, 2, 1, 0, 5, 4, 7, 6 };     // 0x003EBF8C
int g_pointBone[7] = { 4, 5, 3, 3, 1, 2, 7 };        // 0x003EBFAC
CVec4F g_boxScaleDefault(0.2f, 2.0f, 0.5f, 0.0f);        // 0x0040AEE0
CVec4F g_boxScale6(0.0f, 0.5f, 0.0f, 0.0f);              // 0x0040AEF0
CVec4F g_boxScale45(0.75f, 2.0f, 0.6f, 0.0f);            // 0x0040AF00
CVec4F g_boxScale23(0.75f, 1.0f, 1.0f, 0.0f);            // 0x0040AF10
CVec4F g_boxScaleB(0.9f, 0.9f, 0.9f, 0.0f);              // 0x0040AF20
CVec4F g_boxScaleB6(0.0f, 0.7f, 0.0f, 0.0f);             // 0x0040AF30
CVec4F g_dentScaleA(1.0f, 4.0f, 1.0f, 0.0f);           // 0x0040AF40
CVec4F g_dentScaleB(1.0f, 0.0f, 1.0f, 0.0f);           // 0x0040AF50
CVec4F g_hingeAxisX(1.0f, 0.0f, 0.0f, 0.0f);         // 0x0040AF60
CVec4F g_hingeAxisY(0.0f, 1.0f, 0.0f, 0.0f);          // 0x0040AF70
CVec4F g_hingeAxisZ(0.0f, 0.0f, 1.0f, 0.0f);         // 0x0040AF80
CVec4F g_boxScaleOne(1.0f, 1.0f, 1.0f, 0.0f);            // 0x0040AF90
CVec4F g_partProbeAxis[4] = {                            // 0x0040AFA0
    CVec4F(1.0f, 0.0f, 0.5f, 0.0f), CVec4F(1.0f, 1.0f, 0.5f, 0.0f), CVec4F(0.0f, 0.0f, 0.5f, 0.0f), CVec4F(0.0f, 1.0f, 0.5f, 0.0f),
};
SPartVertRefEx g_partVerts;                              // 0x00478A48
CVec4 g_partSkinPoints[22];                              // 0x005A8120
// ==== end of data ====
