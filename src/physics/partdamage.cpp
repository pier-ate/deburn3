// The movable parts of a damaged car (doors, bonnet, boot, bumpers ...): their pose, their boxes, how a hit bends or
// tears them off, and the car's collision hull rebuilt from them. See include/physics/partfx.h.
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

const float krPartHiddenAngle = 1000.0f;                                // bent past any limit: the part is gone

#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include <string.h>
#include "core/vec4.h"
#include "core/rdataconst.h"            // g_k3A7950 g_k3A69BC
#include "core/conv.h"
#include "core/deadlocals.h"            // DEAD_LOCALS_64
#include "core/assign.h"
#include "physics/partfx.h"
#include "audio/trackaudio.h"
#include "audio/ambientaudio.h"
#include "gamemodes/carparts.h"
#include "core/maths.h"
#include "debug/entitymgr.h"
#include "core/random.h"
#include "vehicle/crashprops.h"
#include "fx/fxtypes.h"
#include "camera/pathcamera.h"
#include "physics/physicsdebug.h"
#include "vehicle/collisionhull.h"
#include "game/raceobj.h"
#include "traffic/carview.h"
#include "render/water.h"

// The file's own constants. Must stay in the game's order; the names of the two derived ones decide their addresses.
const float krPartSwingAngle    = 20.0f;
const float krPartBendAngle     = 20.0f;
const float krDebrisMaxHeight   = 5.5f;
const float krPartHitSwing      = 0.06f;
const float krPartStillDistance = 0.01f;
const float krPartShortLink     = 0.8f;
const float krPartReachScale    = 1.2f;
const float krPartTurnAngle     = 20.0f;
const float krPartSwingScale    = 2.0f;
const float krPartSquash        = 0.9f;
const float krPartValue80       = 80.0f;
const float krPartFullOpen      = 1.0f;
const float krDebrisSpeedScale  = 0.0125f;                              // 1 / 80
const float krPartJitterF90     = 0.1f;
const float krPartHalf          = 0.5f;
const float krPartJitterFC0     = 0.17f;
const float krPartCloseDistance = 0.5f;
const float krPartWearHigh      = 0.25f;                                // of an undamaged part
const float krPartWearLow       = 0.1f;
const float krPartHitTurn       = 0.25f;
const float krPartTimeTurn      = 0.25f;
const float krPartWornShare     = 0.2f;                                 // a damaged part keeps a fifth of the two
const float krPartRandomRange   = 0.3f;
const float krPartWideShare     = 0.4f;
const float krPartNarrowShare   = 0.5f;
const float krPartJitterFD8     = 0.2f;
const float krPartDoorLow1      = -0.55f;
const float krPartDoorHigh1     = 0.45f;
const float krPartDoorLow2      = -0.3f;
const float krPartDoorHigh2     = 0.2f;
const float krPartPushScale     = 0.01f;

const float krPartWornHigh = krPartWearHigh * krPartWornShare;          // 0x005A8284 0.05
const float krPartWornLow = krPartWearLow * krPartWornShare;            // 0x005A82A4 0.02

// Constants the game's file also has. This function only keeps them in the file; some of the values stand as numbers
// in the code below, where the name would change the order of the instructions.
inline float UnplacedConstants380(float r) { return r * krPartTurnAngle + r * krPartValue80 + r * krPartHitTurn + r * krPartNarrowShare + r * krPartDoorLow1 + r * krPartDoorLow2 + r * krPartPushScale; }

// A field of the car's damage (SCarDamage) or of its part model (SCarPartModel), `off` bytes further on: the game steps through
// the matrices of the parts in bytes, 0x40 for one a part, 0x80 for two. Must be written so.
#define DAMAGE_AT(T, p, off, field) (*(T *)((char *)(p) + (off) + offsetof(SCarDamage, field)))
#define MODEL_AT(T, p, off, field)  (*(const T *)((char *)(p) + (off) + offsetof(SCarPartModel, field)))

// Index of the part with the given type id, or -1.
static inline int FindPartId(const SPartModel *m, int id)
{
    for (int i = 0; i < m->count; i++) {
        if (id == m->ids[i])
            return i;
    }
    return -1;
}

// Signed x distance from p to the edge c0-c1 at p's z (the edge's x there minus p's x).
static __forceinline float EdgeDistX(const CVec4 *p, const CVec4 *c0, const CVec4 *c1)
{
    float t = (p->z - c0->z) / (c1->z - c0->z);
    return t * (c1->x - c0->x) + (c0->x - p->x);
}

// Per-part-type scale vectors of GetBox (0x0040AEE0..0x0040AF90).
#include "core/vec4init.h"

#if 1
#include "traffic/carbody.h"
#include "assets/skin.h"
struct CVehicleTables { char data[0x4F8]; void Init(); };   // assets_006.cpp (0x157190)
void SidewaysDeformation(SCarPartFx *fx);               // 0x12D640 (the hinge solve)
void __stdcall BlendPartSkin(void *record);        // 0x12B390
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
// The lower eight points of the part box from the sixteen fitted vertex records: the four floor corners at the
// lowest y of records 0/2/4/6/8/10 (c0 = max x / max z of 0-1, c1 = max x / min z of 8, 9, 14; c2 = min x /
// max z of 2-3, c3 = min x / min z of 10, 11, 15), the +x side pushed out to take in record 4 and the -x side
// to take in record 6 (x of the side line at the record's z), then the roof corners c4..c7 = the floor corners
// at the heights of records 0, 8, 2, 10 plus scale[0..3], at least 0.05 above the floor. The w of push is never
// set, in the game too. PartMeshRefit 0x1314D0 builds the car's collision hull (car+0x220) from these points.
void __stdcall PartBoxFit(SPartVertRefEx *ref, SPartBoxPts *box, const float *scale)
{
    float h0 = BoxFitVert(ref, 0).y + scale[0];
    float h1 = scale[1] + BoxFitVert(ref, 8).y;
    float h2 = scale[2] + BoxFitVert(ref, 2).y;
    float h3 = scale[3] + BoxFitVert(ref, 10).y;
    CVec4 push;
    push.x = 1.0f;
    push.y = 0.0f;
    push.z = 0.0f;
    float minY = MinF(BoxFitVert(ref, 0).y, BoxFitVert(ref, 2).y);
    minY = MinF(minY, BoxFitVert(ref, 4).y);
    minY = MinF(minY, BoxFitVert(ref, 6).y);
    minY = MinF(minY, BoxFitVert(ref, 8).y);
    minY = MinF(minY, BoxFitVert(ref, 10).y);
    float x0 = MaxF(BoxFitVert(ref, 0).x, BoxFitVert(ref, 1).x);
    float z0 = MaxF(BoxFitVert(ref, 0).z, BoxFitVert(ref, 1).z);
    float x2 = MinF(BoxFitVert(ref, 2).x, BoxFitVert(ref, 3).x);
    float z2 = MaxF(BoxFitVert(ref, 2).z, BoxFitVert(ref, 3).z);
    float x1 = MaxF(BoxFitVert(ref, 8).x, BoxFitVert(ref, 9).x);
    x1 = MaxF(x1, BoxFitVert(ref, 14).x);
    float z1 = MinF(BoxFitVert(ref, 8).z, BoxFitVert(ref, 9).z);
    z1 = MinF(z1, BoxFitVert(ref, 14).z);
    float x3 = MinF(BoxFitVert(ref, 10).x, BoxFitVert(ref, 11).x);
    x3 = MinF(x3, BoxFitVert(ref, 15).x);
    float z3 = MinF(BoxFitVert(ref, 10).z, BoxFitVert(ref, 11).z);
    z3 = MinF(z3, BoxFitVert(ref, 15).z);
    CVec4 *c = box->c;
    BoxFitCorner(&c[0], x0, minY, z0);
    BoxFitCorner(&c[1], x1, minY, z1);
    BoxFitCorner(&c[2], x2, minY, z2);
    BoxFitCorner(&c[3], x3, minY, z3);
    CVec4 p = BoxFitVert(ref, 4);
    float s = MinF(0.0f, BoxFitSideDist(&p, &c[0], &c[1]));
    c[0] -= push * s;
    c[1] -= push * s;
    p = BoxFitVert(ref, 6);
    s = MaxF(0.0f, BoxFitSideDist(&p, &c[2], &c[3]));
    c[2] -= push * s;
    c[3] -= push * s;
    c[4] = c[0];
    c[5] = c[1];
    c[6] = c[2];
    c[7] = c[3];
    c[4].y = h0;
    c[5].y = h1;
    c[6].y = h2;
    c[7].y = h3;
    for (int i = 4; i < 8; i++)
        c[i].y = MaxF(c[i].y - c[i - 4].y, g_k3A69BC) + box->c[i - 4].y;
}

// FUNCTION: 0x00127cc0 PartBoxFromVerts
// Fits the twelve-point box of a part from sixteen vertices (stride 0x20): the box's top is the highest
// y of the vertices and of the first eight corners; the last four points are the vertices 12..15 pulled
// inside the corner pairs (z clamped 0.1 clear of the corners, x moved onto the corner edge). EdgeDistX must return
// the distance and leave the store to this function.
SPartBoxPts *PartBoxFromVerts(const SPartVertRef *src, SPartBoxPts *box)
{
    float top = -3.402823466e+38f;
    for (int i = 0; i < 16; i++) {
        CVec4 v = src->verts[i].pos;
        top = MaxF(top, v.y);
    }
    for (int i = 0; i < 8; i++)
        top = MaxF(top, box->c[i].y);
    CVec4 t0 = src->verts[12].pos;
    box->c[8] = t0;
    CVec4 t1 = src->verts[13].pos;
    box->c[10] = t1;
    CVec4 t2 = src->verts[14].pos;
    box->c[9] = t2;
    CVec4 t3 = src->verts[15].pos;
    box->c[11] = t3;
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
    CVec4 u = src->verts[13].pos;
    box->c[10].x = EdgeDistX(&box->c[10], &box->c[2], &box->c[3]) + u.x;
    CVec4 w = src->verts[15].pos;
    box->c[11].x = EdgeDistX(&box->c[11], &box->c[2], &box->c[3]) + w.x;
    return box;
}

// FUNCTION: 0x001280c0
// True when point d is on the non-negative side of the plane through a, b and c: the scalar
// triple product (a-d) x (b-d) . (c-d) is >= 0. The cross product must stay written out, with its first
// two shuffles before c-d.
bool CPartHull::IsPointInFront(int c, int d, int b, int a)
{
    CONV_STACK(c);
    CONV_STACK(d);
    CVec4 v0 = Vec4Sub(m_arr->pts[a], m_arr->pts[d]);
    CVec4 v1 = Vec4Sub(m_arr->pts[b], m_arr->pts[d]);
    __m128 a1 = _mm_shuffle_ps(v0.v, v0.v, 0xC9);
    __m128 b1 = _mm_shuffle_ps(v1.v, v1.v, 0xD2);
    __m128 pd = m_arr->pts[d].v;
    CVec4 v2;
    v2.v = _mm_sub_ps(m_arr->pts[c].v, pd);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    CVec4 n;
    n.v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    float t = n.Dot(v2);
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
    int            m_14;                    // +0x14
    char           count;                   // +0x18: points in use
    unsigned char  numTris;                 // +0x19
    char           m_numEdges;                    // +0x1A
};
#define HULL_BLK ((SHullBlock *)hull->m_arr)
// One triangle: the three corner indices at byte offset `base` of the index list.
#define HULL_TRI(base, a, b, c) { t = HULL_BLK->idx; t += base; t[0] = a; t[1] = b; t[2] = c; }

// FUNCTION: 0x00128180 ?BuildPartHull@@YAXPAUCPartHull@@PBUCVec4@@@Z
// Builds the twelve-point hull from the source points: copies them, writes the twenty triangle
// corner triples (two pairs depend on which diagonal of a quad is convex, tested with
// CPartHull::IsPointInFront), then the plane of each triangle and its edge list. The triangle writes must stay
// as they are, also the corners written in both arms.
void BuildPartHull(CPartHull *hull, const CVec4 *src)
{
    for (int i = 0; i < 12; i++)
        HULL_BLK->pts[i] = src[i];
    HULL_BLK->count = 12;
    HULL_BLK->numTris = (char)((HULL_BLK->count - 2) * 2);
    HULL_BLK->m_numEdges = (char)((HULL_BLK->count - 2) * 3);
    HULL_BLK->m_14 = 0;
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
    int e = 0;                              // edges written so far
    SHullBlock *blk;
    int i = 0;
    for (; i < (blk = HULL_BLK)->numTris; i++) {
        int b = HULL_BLK->idx[i * 3 + 1];
        int a = HULL_BLK->idx[i * 3];
        int c = HULL_BLK->idx[i * 3 + 2];
        CVec4 v0 = Vec4Sub(HULL_BLK->pts[b], HULL_BLK->pts[a]);
        CVec4 v1 = Vec4Sub(HULL_BLK->pts[c], HULL_BLK->pts[a]);
        CVec4 n;
        n = Vec4Cross(v1, v0);
        if (!(2.3283064e-10f > n.Dot(n)))
            n.Normalise();
        CVec4 *pl = &blk->planes[i];
        pl->x = n.x;
        pl->y = n.y;
        pl->z = n.z;
        SHullBlock *bw = HULL_BLK;
        bw->planes[i].w = n.Dot(bw->pts[a]);
        int ea = HULL_BLK->idx[i * 3];
        int eb = HULL_BLK->idx[i * 3 + 1];
        int ec = HULL_BLK->idx[i * 3 + 2];
        if (ea < eb) {
            HULL_BLK->edges[e * 2] = ea;
            HULL_BLK->edges[e * 2 + 1] = eb;
            e++;
        }
        if (eb < ec) {
            HULL_BLK->edges[e * 2] = eb;
            HULL_BLK->edges[e * 2 + 1] = ec;
            e++;
        }
        if (ec < ea) {
            HULL_BLK->edges[e * 2] = ec;
            HULL_BLK->edges[e * 2 + 1] = ea;
            e++;
        }
    }
}

#pragma inline_depth(0)                 // the game calls CVec4::Normalise (0x11640) out of line here; the rest is expanded by hand
// FUNCTION: 0x00128680
// The rest-pose matrix of a part type from the model: types 2 and 3 are an identity basis at a model
// point pushed along the (normalised) axis between two others by the projection of a third; the rest
// are the model's slot matrices.
CMatrix *CPartFx::ModelPartMatrix(CMatrix *out, int part)
{
    CMatrix m;
    switch (part) {
    case 2:
    {
        CVec4 dir;
        dir.v = _mm_sub_ps(m_model->slot[1].pos.v, m_model->slot[4].pos.v);
        dir.Normalise();
        __m128 sq = _mm_mul_ps(_mm_sub_ps(m_model->slot[3].pos.v, m_model->slot[4].pos.v), dir.v);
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
        m.row[3].v = _mm_add_ps(m_model->slot[4].pos.v, _mm_mul_ps(dir.v, _mm_load1_ps(&t)));
        memcpy(out, &m, sizeof(CMatrix));
        return out;
    }
    case 3:
    {
        CVec4 dir;
        dir.v = _mm_sub_ps(m_model->slot[2].pos.v, m_model->slot[5].pos.v);
        dir.Normalise();
        __m128 sq = _mm_mul_ps(_mm_sub_ps(m_model->slot[3].pos.v, m_model->slot[5].pos.v), dir.v);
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
        m.row[3].v = _mm_add_ps(m_model->slot[5].pos.v, _mm_mul_ps(dir.v, _mm_load1_ps(&t)));
        memcpy(out, &m, sizeof(CMatrix));
        return out;
    }
    default:
        // the slot matrices sit 0x70 + 0x40 * index into the model
        memcpy(out, (const char *)m_model + 0x70 + g_partSlotTable[part] * 0x40, sizeof(CMatrix));
        return out;
    }
}
#pragma inline_depth()

// FUNCTION: 0x00128830
// Marks the part of the given type id as present.
void CPartFx::MarkPart(int id)
{
    int idx = FindPartId(m_model, id);
    if (idx >= 0)
        m_pose->flags[idx] = 1;
}

#pragma inline_depth(0)                 // the game calls CVec4::Length (0x13C10) out of line here
// FUNCTION: 0x00128860
// The pose matrix of a part type: types 2 and 3 are an identity basis at the anchor (m_part2Pos / m_part3Pos) with
// its x pulled towards the model's reference point by the pose's scale; the rest are pose slots.
CMatrix CPartFx::PartMatrix(int part)
{
    CMatrix m;
    switch (part) {
    case 2:
    {
        m.row[0].v = g_vecX.v;
        m.row[1].v = g_vecY.v;
        m.row[2].v = g_vecZ.v;
        memcpy(&m.row[3], &m_part2Pos, sizeof(CVec4));
        float len = m_pose->mats[0x1F].row[0].Length();
        float ref = m_model->slot[3].pos.x;
        // Must be a reference: it keeps the calls of PartMatrix whose result SidewaysDeformation does not use.
        float &x = m.row[3].x;
        x = (1.0f - len) * (ref - x) + (m_pose->mats[0x1F].row[3].x + x);
        return m;
    }
    case 3:
    {
        m.row[0].v = g_vecX.v;
        m.row[1].v = g_vecY.v;
        m.row[2].v = g_vecZ.v;
        memcpy(&m.row[3], &m_part3Pos, sizeof(CVec4));
        float len = m_pose->mats[0x1F].row[0].Length();
        float ref = m_model->slot[3].pos.x;
        float &x = m.row[3].x;
        x = (1.0f - len) * (ref - x) + (m_pose->mats[0x1F].row[3].x + x);
        return m;
    }
    default:
        return m_pose->mats[g_partSlotTable[part] + 0x1C];
    }
}
#pragma inline_depth()

// FUNCTION: 0x001289b0
// The anchor point of a part type: types 2 and 3 have their own, the rest come from the model's slots.
CVec4 CPartFx::PartPos(int part)
{
    CONV_STACK_THIS();
    switch (part) {
    case 2:
        return m_part2Pos;
    case 3:
        return m_part3Pos;
    default:
        return m_model->slot[g_partSlotTable[part]].pos;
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
// Finds the two of parts 0..5 (6 is skipped) whose anchors are nearest pos, and where pos projects
// onto the segment between them: *t = 1 past the nearest, 0 before the second, else the distance
// along the segment. The two parts and their distances must stay arrays.
void CPartFx::NearestParts(CVec4 *pos, char *nearA, char *nearB, float *t)
{
    CONV_STACK(pos);
    int nearest[2] = {7, 7};
    float distSq[2] = {3.402823466e+38f, 3.402823466e+38f};
    for (int i = 0; i < 7; i++) {
        if (i != 6) {
            CVec4 diff = Vec4Sub(PartMatrix(i).row[3], *pos);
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
    *nearA = (char)nearest[0];
    *nearB = (char)nearest[1];
    CVec4 pa;
    CVec4 pb;
    CVec4 dir;
    // MATCH_VOLATILE: *nearB must be read again after the first PartMatrix call. Must stay one comma expression.
    pa = PartMatrix(*nearA).row[3], pb = PartMatrix(*(MATCH_VOLATILE char *)nearB).row[3], dir.v = _mm_sub_ps(pa.v, pb.v);
    float len = NormaliseLengthInl(&dir);
    float ta = Vec4Sub(*pos, pa).Dot(dir);
    float tb = Vec4Sub(*pos, pb).Dot(dir);
    if (ta < 0.0f && tb > 0.0f)
        *t = tb / len;
    else if (ta > 0.0f)
        *t = 1.0f;
    else
        *t = 0.0f;
}

// FUNCTION: 0x00128c30
// The anchor point of one end of the part chain (index 0 or 3, paired with part 6 or 7): the
// pose (rows 2/3 of matrix 0x1C+idx: pose+0x720/0x730) or model row blended by the model's scale,
// with y moved by a fraction of the pair's y gap.
// m_model and m_pose must be read at every use, without locals, and the y offset must stay one `+=` of a ternary.
CVec4 CPartFxEnd::PartAnchor(bool wide, unsigned char fromModel)
{
    int idx, other;
    if (wide) {
        other = 7;
        idx = 3;
    } else {
        other = 6;
        idx = 0;
    }
    CVec4 v;
    if (fromModel) {
        CVec4 t = m_model->ent[idx].a * m_model->scale[idx];
        v.v = _mm_add_ps(m_model->ent[idx].b.v, t.v);
    } else {
        CVec4 t = m_pose->mats[0x1C + idx].row[2] * m_model->scale[idx];
        v.v = _mm_add_ps(m_pose->mats[0x1C + idx].row[3].v, t.v);
    }
    float d = m_model->ent[other].b.y - m_model->ent[idx].b.y;
    v.y += wide ? d * krPartWideShare : d * krPartHalf;
    return v;
}
extern CVec4F g_boxScaleDefault;  // 0x0040AEE0 (0.2, 2, 0.5)
extern CVec4F g_boxScale6;  // 0x0040AEF0 (0, 0.5, 0)
extern CVec4F g_boxScale45;  // 0x0040AF00 (0.75, 2, 0.6)
extern CVec4F g_boxScale23;  // 0x0040AF10 (0.75, 1, 1)
extern CVec4F g_boxScaleB;  // 0x0040AF20 (0.9, 0.9, 0.9)
extern CVec4F g_boxScaleB6;  // 0x0040AF30 (0, 0.7, 0)
extern CVec4F g_boxScaleOne;  // 0x0040AF90 (1, ...)

// CPartFxEnd::PartAnchor(wide, true) again; GetBox must use this copy.
static __forceinline CVec4 ModelAnchor(CPartFxEnd *e, bool wide, unsigned char fromModel = 1)
{
    int idx, other;
    if (wide) {
        other = 7;
        idx = 3;
    } else {
        other = 6;
        idx = 0;
    }
    CVec4 v;
    if (fromModel) {
        CVec4 t = e->m_model->ent[idx].a * e->m_model->scale[idx];
        v.v = _mm_add_ps(e->m_model->ent[idx].b.v, t.v);
    } else {
        CVec4 t = e->m_pose->mats[0x1C + idx].row[2] * e->m_model->scale[idx];
        v.v = _mm_add_ps(e->m_pose->mats[0x1C + idx].row[3].v, t.v);
    }
    float d = e->m_model->ent[other].b.y - e->m_model->ent[idx].b.y;
    v.y += wide ? d * krPartWideShare : d * krPartHalf;
    return v;
}

// The box scale of a part on models of type 0 and 2.
static __forceinline __m128 PartBoxScale(int part)
{
    if (part == 4 || part == 5)
        return g_boxScale45.v;
    if (part == 2 || part == 3)
        return g_boxScale23.v;
    if (part == 6)
        return g_boxScale6.v;
    return g_boxScaleDefault.v;
}

// The box of a part as (min, max): centred on the part's anchor, with half sizes scaled per part and
// model type (the front and rear parts take theirs from the model's end anchors).
// Used by GetBox and five times by the wear level 0x12EBA0. Types 0 and 2 must each have their own arm.
template <bool Split>
static __forceinline void GetBoxFrom(CPhysicsDebug *self, int part, const CVec4 &anchor, CDebugBox *out)
{
    CVec4 pos;
    pos = anchor;
    __m128 scale;
    switch (self->m_type) {
    case 0:
        scale = PartBoxScale(part);
        break;
    case 1:
        if (part == 6)
            scale = g_boxScaleB6.v;
        else
            scale = g_boxScaleB.v;
        break;
    case 2:
        scale = PartBoxScale(part);
        break;
    default:
        scale = g_boxScaleOne.v;
        break;
    }
    CVec4 ext;
    ext.v = _mm_mul_ps(pos.v, scale);
    CPartFxEnd *e = (CPartFxEnd *)self;
    switch (part) {
    case 0:
    case 1:
    {
        CVec4 a = ModelAnchor(e, true);
        ext.z = a.z;
        break;
    }
    case 4:
    case 5:
    {
        CVec4 a = ModelAnchor(e, false);
        ext.z = a.z;
        ext.y = (pos.z - a.z) * krPartHalf + pos.y;
        break;
    }
    }
    pos.x = (pos.x - ext.x) * 1.4f + pos.x;
    if (part != 6)
        pos.y = (pos.y - ext.y) * krPartHalf + pos.y;
    out->min = pos;
    out->max = ext;
    // HAND-ASM: the min/max of the two corners (0x128EDC); the sorted corners swap places.
#if defined(_M_IX86)
    CVec4 lo, hi;
    if (Split) {
        // The form for 0x12EBA0: each asm block must have its own scope with its own pb and pa, pb first.
        {
            const CDebugBox *pb = out;
            const CVec4 *pa = &out->max;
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
            const CVec4 *pa = &out->max;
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
        const CVec4 *pa = &out->max;
        __asm
        {
            mov     esi, pa
            mov     edi, out
            movaps  xmm0, [esi]
            minps   xmm0, [edi]
            movaps  lo, xmm0
        }
        pa = &out->max;
        __asm
        {
            mov     esi, pa
            mov     edi, out
            movaps  xmm0, [esi]
            maxps   xmm0, [edi]
            movaps  hi, xmm0
        }
    }
    out->max = lo;
    out->min = hi;
#else
    CVec4 lo, hi;
    lo.v = _mm_min_ps(out->max.v, out->min.v);
    hi.v = _mm_max_ps(out->max.v, out->min.v);
    out->max = lo;
    out->min = hi;
#endif
}

// FUNCTION: 0x00128D40
// The box of a part (see GetBoxFrom).
void CPhysicsDebug::GetBox(int part, CDebugBox *out)
{
    CVec4 p;
    p = ((CPartFx *)this)->PartPos(part);
    GetBoxFrom<false>(this, part, p, out);
}

// FUNCTION: 0x00128fe0
void PosePart(CPartFx *fx, int part)
{
    CMatrix m = fx->m_model->mats[part] * fx->m_pose->mats[part + 0x1C];
    fx->m_pose->mats[part + 0x14] = m;
}

#pragma inline_depth(0)                 // the game calls CVec4::Normalise / operator*= out of line here
// FUNCTION: 0x00129040
// Stores a part's pose matrix. The head and tail parts (2, 3) are not stored: their two translations are
// re-centred on the pair's midpoint, the adjoining pose axes are rescaled by the pair's distance ratio
// and the four dependent part poses rebuilt (0x128FE0).
void CPartFx::SetPartMatrix(int part, const CMatrix *m)
{
    CONV_STACK_THIS();
    switch (part) {
    case 0:
    case 1:
    case 4:
    case 5:
        {
            CMatrix *dst = &m_pose->mats[g_partSlotTable[part] + 0x1C];
            dst->row[0].v = m->row[0].v;
            dst->row[1].v = m->row[1].v;
            dst->row[2].v = m->row[2].v;
            dst->row[3].v = m->row[3].v;
        }
        return;
    case 2:
    case 3:
    {
        CVec4 a = m_part2Pos;
        CVec4 b = m_part3Pos;                 // must be reused for the other end's position below
        float d = a.x - b.x;
        float other, num;
        if (part == 2) {
#if defined(_M_IX86) && _MSC_VER < 1400
            const CVec4 *pp = &PartMatrix(3).row[3];
#else
            const CMatrix &ppRef = PartMatrix(3);       // a reference keeps the temporary alive
            const CVec4 *pp = &ppRef.row[3];
#endif
            b.v = pp->v;
            other = b.x;
            num = m->row[3].x - other;
        } else {
#if defined(_M_IX86) && _MSC_VER < 1400
            const CVec4 *pp = &PartMatrix(2).row[3];
#else
            const CMatrix &ppRef = PartMatrix(2);
            const CVec4 *pp = &ppRef.row[3];
#endif
            b.v = pp->v;
            other = b.x;
            num = other - m->row[3].x;
        }
        float mid = (other + m->row[3].x) * krPartHalf;
        float r = num / d;
        m_pose->mats[31].row[3].x = mid;
        m_pose->mats[28].row[3].x = mid;
        m_pose->mats[35].row[3].x = mid;
        m_pose->mats[34].row[3].x = mid;
        {
            SPartPose *p = m_pose;
            CVec4 v;
            v.v = p->mats[31].row[0].v;
            v.Normalise();
            v *= r;
            p->mats[31].row[0].v = v.v;
        }
        {
            SPartPose *p = m_pose;
            CVec4 v;
            v.v = p->mats[28].row[0].v;
            v.Normalise();
            v *= r;
            p->mats[28].row[0].v = v.v;
        }
        {
            SPartPose *p = m_pose;
            CVec4 v;
            v.v = p->mats[35].row[0].v;
            v.Normalise();
            v *= r;
            p->mats[35].row[0].v = v.v;
        }
        {
            SPartPose *p = m_pose;
            CVec4 v;
            v.v = p->mats[34].row[0].v;
            v.Normalise();
            v *= r;
            p->mats[34].row[0].v = v.v;
        }
        PosePart(this, 3);
        PosePart(this, 0);
        PosePart(this, 7);
        PosePart(this, 6);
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
    const CVec4 *pa = bounds + 1;
    CVec4 r1;
    __asm
    {
        mov     esi, pa
        mov     edi, v
        movaps  xmm0, [esi]
        maxps   xmm0, [edi]
        movaps  r1, xmm0
    }
    CVec4 t = r1;
    const CVec4 *pt = &t;
    CVec4 r2;
    __asm
    {
        mov     esi, bounds
        mov     edi, pt
        movaps  xmm0, [esi]
        minps   xmm0, [edi]
        movaps  r2, xmm0
    }
    return r2;
#else
    CVec4 r;
    r.v = _mm_min_ps(bounds[0].v, _mm_max_ps(bounds[1].v, v->v));
    return r;
#endif
}

// FUNCTION: 0x00129340 MovePartClamped
// Moves a part's pose translation by dir * t, clamped to bounds, and stores the matrix back.
// The reference to the translation row must stay.
void CPartFx::MovePartClamped(int part, const CVec4 *dir, float t, const CVec4 *bounds)
{
    CMatrix m;
    m = PartMatrix(part);
    CVec4 &p = m.row[3];
    p += *dir * t;
    p = ClampToBounds(&p, bounds);
    SetPartMatrix(part, &m);
}

// FUNCTION: 0x001293d0 ?AimPartAt@@YGXHPAUCPartFx@@PBUCVec4@@@Z
// Re-aims part `part`'s pose matrix (mats[0x1C + part]) so its row 2 points from the part's origin
// (row 3) at v, keeping the up row (row 1) and the original row lengths. origin must be read before up.
void __stdcall AimPartAt(int part, CPartFx *fx, const CVec4 *v)
{
    CONV_STACK(fx); CONV_STACK(v);
    char *pose = (char *)fx->m_pose;
    int o1 = part << 6;                 // mats[part] byte offset; the pose block starts at mats[0x1C] (+0x700)
    CVec4 origin;
    origin.v = ((CVec4 *)(pose + o1 + 0x730))->v;
    CVec4 up;
    up.v = ((CVec4 *)(pose + o1 + 0x710))->v;
    CVec4 dir;
    dir.v = _mm_sub_ps(v->v, origin.v);
    int o0 = (part + 0x1C) << 6;
    float len0 = ((CVec4 *)(pose + o0))->Length();
    float len2 = ((CVec4 *)(pose + o1 + 0x720))->Length();
    float len1 = up.NormaliseLength();
    dir.Normalise();
    CMatrix m = LookBasisCall(dir, up);
    m.row[3].v = origin.v;
    CMatrix tmp = m;
    *(CMatrix *)(pose + o0) = tmp;
    *(CVec4 *)((char *)fx->m_pose + o0) *= len0;
    DAMAGE_AT(CVec4, fx->m_pose, o1, partInput[0].row[1]) *= len1;
    DAMAGE_AT(CVec4, fx->m_pose, o1, partInput[0].row[2]) *= len2;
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

extern CVec4F g_partAngleAxis;  // 0x0040AF70 (0, 1, 0, 0) (.data)
static __forceinline float AbsInline(float x) { return Abs(x); }   // inline asm in the game even where Length is a call

extern CVec4F g_partAngleAxis2;  // 0x0040AF80 (.data; second axis vector after g_partAngleAxis)

#pragma inline_depth(0)                 // the game calls CMatrix::operator* (0x116e0) out of line here
// PartFlap, expanded by hand (inline_depth(0)): the pose of flap part `id` follows `ratio`.
#define PART_FLAP(ID, RATIO)                                                                                   \
    {                                                                                                          \
        int i_ = -1;                                                                                           \
        for (int k_ = 0; k_ < m_model->count; k_++) {                                                          \
            if ((ID) == m_model->ids[k_]) {                                                                    \
                i_ = k_;                                                                                       \
                break;                                                                                         \
            }                                                                                                  \
        }                                                                                                      \
        if (i_ >= 0) {                                                                                         \
            unsigned char st_ = ((unsigned char *)m_pose)[0x4B2 + i_];                                         \
            if (st_ == 0 || st_ == 1) {                                                                        \
                int off_ = i_ << 7;                                                                            \
                DAMAGE_AT(float, m_pose, off_, partPairB[1].row[3].y) = MODEL_AT(float, m_model, off_, pairRest[1].row[3].y) * (RATIO); \
                CMatrix r_ = MODEL_AT(CMatrix, m_model, off_, partRest[9]) * DAMAGE_AT(const CMatrix, m_pose, off_, partPairB[1]); \
                CVec4 *d_ = &DAMAGE_AT(CVec4, m_pose, off_, partPairA[1]);                                     \
                d_[0].v = r_.row[0].v;                                                                         \
                d_[1].v = r_.row[1].v;                                                                         \
                d_[2].v = r_.row[2].v;                                                                         \
                d_[3].v = r_.row[3].v;                                                                         \
                int j_ = -1;                                                                                   \
                for (int k_ = 0; k_ < m_model->count; k_++) {                                                  \
                    if ((ID) == m_model->ids[k_]) {                                                            \
                        j_ = k_;                                                                               \
                        break;                                                                                 \
                    }                                                                                          \
                }                                                                                              \
                if (j_ >= 0)                                                                                   \
                    ((unsigned char *)m_pose)[0x101C + j_] = 1;                                                \
            }                                                                                                  \
        }                                                                                                      \
    }

#pragma inline_depth()
// CPartFx::PartPos (0x1289B0) again, for IsRoofDown.
static __forceinline CVec4 WheelPartPos(CPartDyn *dyn, int part)
{
    CPartFx *fx = (CPartFx *)dyn;
    if (part == 2)
        return fx->m_part2Pos;
    if (part == 3)
        return fx->m_part3Pos;
    return fx->m_model->slot[g_partSlotTable[part]].pos;
}

// The part-6 box as GetBox (0x128D40) builds it from the part's position: box[0] the high corner, box[1]
// the low one.
static __forceinline void PartBox6(CPartDyn *dyn, const CVec4 &pos, CVec4 *box)
{
    CVec4 p;
    p = pos;
    __m128 scale;
    switch (((SCarPartFx *)dyn)->weightClass) {
    case 0:
    case 2:
        scale = g_boxScale6.v;
        break;
    case 1:
        scale = g_boxScaleB6.v;
        break;
    default:
        scale = g_boxScaleOne.v;
        break;
    }
    CVec4 e;
    e.v = _mm_mul_ps(pos.v, scale);
    p.x = (p.x - e.x) * g_k3925A4 + p.x;
    box[0] = p;
    box[1] = e;
    CVec4 lo = Vec4Min(box[1], box[0]);
    CVec4 hi = Vec4Max(box[1], box[0]);
    box[1] = lo;
    box[0] = hi;
}
extern CVec4F g_partAngleAxis;  // 0x0040AF70
extern CVec4F g_partAngleAxis2;  // 0x0040AF80

// FUNCTION: 0x00129770 ?IsRoofDown@CPartDyn@@QAE_NXZ
// True when part 6 (its pose matrix) is no higher than the lower corner of its box (GetBox's maths for part 6).
bool CPartDyn::IsRoofDown()
{
    CVec4 box[2];
    PartBox6(this, WheelPartPos(this, 6), box);
    CMatrix pose = *(const CMatrix *)(64 * (g_partSlotTable[6] + 0x1C) + (char *)m_pose);
    CVec4 position;
    position = pose.row[3];
    if (position.y > box[1].y)
        return false;
    return true;
}

// The index of the first part with type id `id`, or -1 (0x129FF0, 0x1298B0).
static inline int FindPartIdN(const SPartModel *model, int count, int id)
{
    for (int i = 0; i < count; i++) {
        if (model->ids[i] == id)
            return i;
    }
    return -1;
}

static __forceinline CVec4 SlotPos(CPartFx *fx, int part)
{
    return fx->m_model->slot[g_partSlotTable[part]].pos;
}

// The height of parts 7 and 6; must be a helper.
static inline void SetFlapY(CPartFx *fx, float y)
{
    fx->m_pose->mats[35].row[3].y = y;
    fx->m_pose->mats[34].row[3].y = y;
}

// The flap part's height; must be a helper.
static inline void SetPartH(SPartPose *pose, int off, float h)
{
    DAMAGE_AT(float, pose, off, partPairB[1].row[3].y) = h;
}
#pragma inline_depth(0)

#if 0   // an earlier draft of 0x1298B0; not used
// Opens the car's bonnet/boot-style part effect by `t` (0..1): the part-6 box (GetBox's maths) bounds
// how far the pose offsets move, the two flap parts 0 and 1 get their pose rebuilt, parts 7 and 6 are
// reposed, and the effect is heard when t is positive.
void CPartFx::DeformRoof(float t)
{
    CONV_STACK_THIS();
    float c, c2;
#if defined(_M_IX86)
    // HAND-ASM: ClampF (core/maths.h) expanded because inline_depth(0) keeps the helper out of line.
    {
        float hi = 1.0f, lo = 0.0f, x = t;
        __asm movss xmm0, x
        __asm maxss xmm0, lo
        __asm minss xmm0, hi
        __asm movss c, xmm0
    }
    {
        float hi = 1.0f, lo = 0.0f, x = t;
        __asm movss xmm0, x
        __asm maxss xmm0, lo
        __asm minss xmm0, hi
        __asm movss c2, xmm0
    }
#else
    c = c2 = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
#endif
    ((unsigned char *)m_pose)[0x101B] = 1;
    CVec4 r = m_model->slot[g_partSlotTable[6]].pos;
    CVec4 pos;
    pos = r;
    __m128 scale;
    switch (((SCarPartFx *)this)->weightClass) {
    case 0:
    case 2:
        scale = g_boxScale6.v;
        break;
    case 1:
        scale = g_boxScaleB6.v;
        break;
    default:
        scale = g_boxScaleOne.v;
        break;
    }
    CVec4 ext;
    ext.v = _mm_mul_ps(pos.v, scale);
    pos.x = (pos.x - ext.x) * 1.4f + pos.x;
    CVec4 lo4, hi4;
#if defined(_M_IX86)
    // HAND-ASM: Vec4Min / Vec4Max (vehicle/collisionhull.h) expanded because inline_depth(0) keeps them out of line.
    {
        const CVec4 *pb = &pos;
        const CVec4 *pa = &ext;
        __asm
        {
            mov     esi, pa
            mov     edi, pb
            movaps  xmm0, [esi]
            minps   xmm0, [edi]
            movaps  lo4, xmm0
        }
    }
    {
        const CVec4 *pb = &pos;
        const CVec4 *pa = &ext;
        __asm
        {
            mov     esi, pa
            mov     edi, pb
            movaps  xmm0, [esi]
            maxps   xmm0, [edi]
            movaps  hi4, xmm0
        }
    }
#else
    lo4.v = _mm_min_ps(ext.v, pos.v);
    hi4.v = _mm_max_ps(ext.v, pos.v);
#endif
    ext = lo4;
    pos = hi4;
    float *pf = &((SCarDamage *)m_pose)->wear;
    *pf = c2 * 0.25f + *pf;
    float m;
#if defined(_M_IX86)
    {
        float a = m_pose->mats[35].row[3].y - c2, b = ext.y;
        __asm movss xmm0, a
        __asm maxss xmm0, b
        __asm movss m, xmm0
    }
#else
    m = m_pose->mats[35].row[3].y - c2;
    if (m < ext.y)
        m = ext.y;
#endif
    m_pose->mats[35].row[3].y = m;
    m_pose->mats[34].row[3].y = m;
    float ratio = m_pose->mats[35].row[3].y / ((SCarPartModel *)m_model)->inputs()[7].row[3].y;
    PART_FLAP(0, ratio)
    PART_FLAP(1, ratio)
    PosePart(this, 7);
    PosePart(this, 6);
    if (c > 0.0f) {
        const CVec4 *p = &m_matrix->row[3];
        float level = c * 40.0f;
        if (g_ambientBank) {
            if (level > g_trackAudio.m_glassWindscreenMin) {
                union { float f; void *p; } bits;
                bits.f = level;
                g_trackAudio.PlayGlassWindscreen(p, bits.p, false);
            }
            g_trackAudio.PlayLargePartDeform(p, level);
        }
    }
}
#endif
#undef PART_FLAP
#pragma inline_depth()

// FUNCTION: 0x001298b0 ?DeformRoof@CPartFx@@QAEXM@Z
// Opens the flap parts by t (0..1): parts 7 and 6 drop by t down to the part-6 box's lower corner, the flap
// parts with type ids 0 and 1 follow by the ratio of that height, parts 7 and 6 are reposed, and the creak is
// heard when t is positive.
void CPartFx::DeformRoof(float t)
{
    CONV_STACK_THIS();
    float amount = ClampF(t, 0.0f, krPartFullOpen);
    float open = ClampF(t, 0.0f, krPartFullOpen);
    ((SCarDamage *)m_pose)->deformed = 1;
    CVec4 box[2];
    PartBox6((CPartDyn *)this, SlotPos(this, 6), box);
    ((SCarDamage *)m_pose)->wear = open * 0.25f + ((SCarDamage *)m_pose)->wear;
    float y = MaxF(m_pose->mats[35].row[3].y - open, box[1].y);
    SetFlapY(this, y);
    int i, k, off;
    float ratio;
    {
        SPartModel *model = m_model;
        SPartPose *pose = m_pose;
        ratio = pose->mats[35].row[3].y / ((SCarPartModel *)model)->inputs()[7].row[3].y;
        i = -1;
        for (k = 0; k < model->count; k++) {
            if (model->ids[k] == 0) {
                i = k;
                break;
            }
        }
        if (i >= 0) {
            unsigned char state = ((unsigned char *)m_pose)[0x4B2 + i];
            if (state == 0 || state == 1) {
                off = i << 7;
                SetPartH(m_pose, off, MODEL_AT(float, m_model, off, pairRest[1].row[3].y) * ratio);
                CMatrix r = MODEL_AT(CMatrix, m_model, off, partRest[9]) * DAMAGE_AT(const CMatrix, m_pose, off, partPairB[1]);
                CMatrix &d = DAMAGE_AT(CMatrix, m_pose, off, partPairA[1]);
                d.row[0] = r.row[0];
                d.row[1] = r.row[1];
                d.row[2] = r.row[2];
                d.row[3] = r.row[3];
                int j = FindPartIdN(m_model, m_model->count, 0);
                // ONLY-MATCHING: `&r` is always true; the test must stay for the match.
                if (j >= 0 && &r)
                    m_pose->flags[j] = 1;
            }
        }
    }
    {
        SPartModel *model = m_model;
        i = -1;
        for (k = 0; k < model->count; k++) {
            if (model->ids[k] == 1) {
                i = k;
                break;
            }
        }
        if (i >= 0) {
            SPartPose *pose = m_pose;
            unsigned char state = ((unsigned char *)pose)[0x4B2 + i];
            if (state == 0 || state == 1) {
                off = i << 7;
                DAMAGE_AT(float, pose, off, partPairB[1].row[3].y) = MODEL_AT(float, model, off, pairRest[1].row[3].y) * ratio;
                CMatrix r = MODEL_AT(CMatrix, m_model, off, partRest[9]) * DAMAGE_AT(const CMatrix, m_pose, off, partPairB[1]);
                CMatrix &d = DAMAGE_AT(CMatrix, m_pose, off, partPairA[1]);
                d.row[0] = r.row[0];
                d.row[1] = r.row[1];
                d.row[2] = r.row[2];
                d.row[3] = r.row[3];
                int j = FindPartIdN(m_model, m_model->count, 1);
                if (j >= 0)
                    m_pose->flags[j] = 1;
            }
        }
    }
    PosePart(this, 7);
    PosePart(this, 6);
    if (amount > 0.0f) {
        const CVec4 *pos = &m_matrix->row[3];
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
// Rocks the hinge part of the given type (0: bonnet, 1: boot) by `intensity`: accumulates the swing
// into the pose, re-derives the part's two rotated matrices clamped to +-20 degrees, rebuilds the two
// dependent pose matrices and plays the creak when `duration` is positive.
void CPartFx::DeformDoor(int type, float duration, float intensity)
{
    CONV_STACK(type);
    CONV_STACK(duration);
    float dir;
    if (type == 0)
        dir = -krPartSwingAngle;
    else if (type == 1)
        dir = g_k3A7950;
    else
        return;
    float amount = dir * intensity * krPartSwingScale;
    int i = FindPartId(m_model, type);
    if (i == -1)
        return;
    float *swing = &((SCarDamage *)m_pose)->partWear[i];
    *swing = intensity * 0.25f + *swing;
    int off = i << 7;
    float angle = SignedAngleAbout(&g_partAngleAxis, &DAMAGE_AT(const CVec4, m_pose, off, partPairB[0].row[2]), &g_partAngleAxis2);
    if (angle > 180.0f)
        angle -= 360.0f;
    float d = amount - angle;
    float lim = ClampF(d, -krPartSwingAngle, g_k3A7950);
#define PF_ROWS(dst, src) { const CVec4 *s_ = (const CVec4 *)(src); CVec4 *d_ = (CVec4 *)(dst);     d_[0].v = s_[0].v; d_[1].v = s_[1].v; d_[2].v = s_[2].v; d_[3].v = s_[3].v; }
    CVec4 keep0;
    keep0.v = DAMAGE_AT(CVec4, m_pose, off, partPairB[0].row[3]).v;
    CopyMatrixRows((CMatrix *)((char *)m_pose + ((i + 0x18) << 7)),             // partPairB[2 * i]
                   RotateMatrixAbout(&MODEL_AT(CMatrix, m_model, off, pairRest[0]), -lim, &g_partAngleAxis2, 0));
    DAMAGE_AT(CVec4, m_pose, off, partPairB[0].row[3]).v = keep0.v;
    CVec4 keep1;
    keep1.v = DAMAGE_AT(CVec4, m_pose, off, partPairB[1].row[3]).v;
    CopyMatrixRows(&DAMAGE_AT(CMatrix, m_pose, off, partPairB[1]),
                   RotateMatrixAbout(&MODEL_AT(CMatrix, m_model, off, pairRest[1]), lim, &g_partAngleAxis2, 0));
    DAMAGE_AT(CVec4, m_pose, off, partPairB[1].row[3]).v = keep1.v;
    {
        CMatrix r2 = MODEL_AT(CMatrix, m_model, off, partRest[8]) * *(const CMatrix *)((char *)m_pose + ((i + 0x18) << 7));
        PF_ROWS((char *)m_pose + ((i + 0x12) << 7), &r2);                       // partPairA[2 * i]
    }
    {
        CMatrix r3 = MODEL_AT(CMatrix, m_model, off, partRest[9]) * DAMAGE_AT(const CMatrix, m_pose, off, partPairB[1]);
        PF_ROWS(&DAMAGE_AT(CMatrix, m_pose, off, partPairA[1]), &r3);
    }
    MarkPart(type);
    if (duration > 0.0f) {
        const CVec4 *pos = &m_matrix->row[3];
        if (g_ambientBank) {
            if (duration > g_trackAudio.m_glassSidesMin)
                g_trackAudio.PlayGlassSides(pos, *(void **)&duration, false);
            g_trackAudio.PlayLargePartDeform(pos, duration);
        }
    }
}

// FUNCTION: 0x00129FF0
// For the pair of parts (type 4 and type 2): the angle of the model's anchor about the vertical (angleOut),
// the vertical gap between the two part midpoints, taken through their pose matrices relative to the
// part's rest offset (zOut, with the head's scaled by 0.9 when flag), and the pair's length ratio.
float CPartFx::GetPairAngle(float scale, unsigned char squash, float *zOut, float *angleOut)
{
    CONV_STACK_THIS();
    SPartModel *model = m_model;
    int count = model->count;
    int idxA = FindPartIdN(model, count, 4);
    int idxB = FindPartIdN(model, count, 2);
    if (idxA < 0 || idxB < 0)
        return 0.0f;
    SPartPose *pose = m_pose;
    if (((unsigned char *)pose)[0x4B2 + idxA] == 3)
        return 0.0f;
    int poseOff = (idxB + 6) * 0x40;
    int modelOff = (idxB + 0x34) * 0x40;
    *angleOut = SignedAngleAbout((const CVec4 *)((char *)model + modelOff), (const CVec4 *)((char *)pose + poseOff),
                                 &g_partAngleAxis);
    int pairOff = idxB * 0x80;
    CVec4 posePt = Vec4Add(DAMAGE_AT(const CVec4, m_pose, pairOff, partPairB[0].row[3]),
                           DAMAGE_AT(const CVec4, m_pose, pairOff, partPairB[1].row[3])) * g_k3B1684;
    CVec4 modelPt = Vec4Add(MODEL_AT(CVec4, m_model, pairOff, pairRest[0].row[3]),
                            MODEL_AT(CVec4, m_model, pairOff, pairRest[1].row[3])) * g_k3B1684;
    posePt.v = TransformPoint(*(const CMatrix *)((char *)m_pose + poseOff), posePt).v;
    modelPt.v = TransformPoint(*(const CMatrix *)((char *)m_model + modelOff), modelPt).v;
    const CVec4 &pivot = DAMAGE_AT(const CVec4, m_pose, idxA * 0x40, partBase[0].row[3]);
    posePt -= pivot;
    modelPt -= pivot;
    if (squash)
        posePt.z *= krPartSquash;
    *zOut = modelPt.z - posePt.z;
    float modelLen = modelPt.Length();
    if (Abs(modelLen) <= g_k384208)
        return 0.0f;
    return posePt.Length() * (scale / modelLen);
}
// The real types behind CPartFx's two pointers (physics/cardamage.h). Must be macros, not inline functions.
#define PF_DAMAGE ((SCarDamage *)m_pose)
#define PF_MODEL ((SCarPartModel *)m_model)

static __forceinline CVec4 ScaleVec(const CVec4 &a, float s)
{
    float t = s;
    CVec4 r;
    r.v = _mm_mul_ps(a.v, _mm_load1_ps(&t));
    return r;
}

// The two angles (degrees) at the base c of the triangle with sides a, b, c; false if there is no such triangle.
static __forceinline bool TriangleAngles(float a, float b, float c, float *angA, float *angB)
{
    if (c <= 0.0f)
        return false;
    float x = ((a * a - b * b) / c + c) * 0.5f;      // must be a number, not krPartHalf
    float h2 = a * a - x * x;
    if (h2 < 0.0f)
        return false;
    float h = Sqrt(h2);
    *angA = ATan2(h, x) * 57.29578f;
    *angB = ATan2(h, c - x) * 57.29578f;
    return true;
}

// a + b * s; must stay one expression.
static __forceinline CVec4 AddScaled(const CVec4 &a, const CVec4 &b, float s)
{
    float t = s;
    CVec4 r;
    r.v = _mm_add_ps(a.v, _mm_mul_ps(b.v, _mm_load1_ps(&t)));
    return r;
}
static __forceinline void AddScaled(CMatrix &d, const CMatrix &s, float w)
{
    d.row[0] += s.row[0] * w;
    d.row[1] += s.row[1] * w;
    d.row[2] += s.row[2] * w;
    d.row[3] += s.row[3] * w;
}

// FUNCTION: 0x0012a210
// Two-bone solve for the type-4 part: the swing is accumulated into the pose, the part's two segment
// matrices are re-derived from the triangle formed by the pair's rest length and the pose's lengths
// (law of cosines; the pair angle and gap from 0x129FF0), the angle clamped to +-25 degrees, and the
// dependent pose matrices rebuilt; the creak is played when `duration` is positive.
void CPartFx::SolvePairBend(float intensity, float duration, int flag)
{
    CONV_STACK(intensity);
    CONV_STACK(duration);
    CONV_STACK(flag);
    int i = FindPartId(m_model, 4);
    if (i < 0)
        return;
    PF_DAMAGE->partWear[i] += intensity * 0.25f;
    float r0 = ((float *)PF_DAMAGE->pairLength)[i * 2];
    float r1 = ((float *)PF_DAMAGE->pairLength)[i * 2 + 1];
    const CVec4 *poseA = &PF_DAMAGE->partPairB[i * 2].row[3];
    CVec4 poseSpan;
    poseSpan.v = _mm_sub_ps(PF_DAMAGE->partPairB[i * 2 + 1].row[3].v, poseA->v);
    float poseLen = poseSpan.Length();
    float modelLen = Sqrt(LengthSq(Vec4Sub(PF_MODEL->pairRest[i * 2 + 1].row[3], PF_MODEL->pairRest[i * 2].row[3])));
    if (poseLen > 0.0f) {
        float ang1, ang2;
        if (!TriangleAngles(r0, r1, modelLen, &ang1, &ang2))
            return;
        float z;
        float angle;
        float len = GetPairAngle(modelLen, (unsigned char)flag, &z, &angle);
        if (len <= 0.0f) {
            len = (1.0f - intensity * 0.25f) * poseLen;
            float lo = modelLen * krPartShortLink;
            if (len < lo)
                len = lo;
            angle = 0.0f;
        } else {
            if (angle > 180.0f)
                angle -= 360.0f;
        }
        float clamped = ClampF(angle, -25.0f, 25.0f);
        r0 = ((float *)PF_DAMAGE->pairLength)[i * 2];
        r1 = ((float *)PF_DAMAGE->pairLength)[i * 2 + 1];
        float angA, angB;
        if (!TriangleAngles(r0, r1, len, &angA, &angB))
            return;
        ((float *)PF_DAMAGE->pairLength)[i * 2] = r0;
        ((float *)PF_DAMAGE->pairLength)[i * 2 + 1] = r1;
        float c = ((modelLen * modelLen + len * len) - z * z) / (modelLen * len * 2.0f);
        c = ClampF(c, -1.0f, 1.0f);
        float acosDeg = ACosDeg(c);
        CVec4 axis;
        axis.x = -1.0f;
        axis.y = 0.0f;
        axis.z = 0.0f;
        CVec4 keep0;
        keep0.v = PF_DAMAGE->partPairB[i * 2].row[3].v;
        CopyMatrixRows(&PF_DAMAGE->partPairB[i * 2],
                       RotateMatrixAbout(&PF_MODEL->pairRest[i * 2], angA - ang1 - acosDeg, &axis, 0));
        CopyMatrixRows(&PF_DAMAGE->partPairB[i * 2 + 1],
                       RotateMatrixAbout(&PF_MODEL->pairRest[i * 2 + 1], ang2 - angB - acosDeg, &axis, 0));
        CopyMatrixRows(&PF_DAMAGE->partPairB[i * 2 + 1],
                       RotateMatrixAbout(&PF_DAMAGE->partPairB[i * 2 + 1], clamped, &g_partAngleAxis, 0));
        PF_DAMAGE->partPairB[i * 2].row[3].v = keep0.v;
        CVec4 end;
        end = Vec4Sub(AddScaled(keep0, PF_DAMAGE->partPairB[i * 2].row[2], r0),
                      ScaleVec(PF_DAMAGE->partPairB[i * 2 + 1].row[2], r1));
        CVec4 out = end;                                // this extra copy must stay
        PF_DAMAGE->partPairB[i * 2 + 1].row[3] = out;
    }
    CMatrix r2 = PF_MODEL->partRest[8 + i * 2] * PF_DAMAGE->partPairB[i * 2];
    PF_DAMAGE->partPairA[i * 2] = r2;
    CMatrix r3 = PF_MODEL->partRest[8 + i * 2 + 1] * PF_DAMAGE->partPairB[i * 2 + 1];
    PF_DAMAGE->partPairA[i * 2 + 1] = r3;
    MarkPart(4);
    if (duration > 0.0f)
        g_trackAudio.PlayBodyDeform(&m_matrix->row[3], duration);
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
// Swings the hinge part with type id `id` between parts a and b: accumulates `dt` into its swing, moves the two
// rotation angles (+-20 degrees, by +-dt*100 depending on whether part == a), rebuilds its rotated matrices,
// blends the second one's position towards the first by the parts' distance ratio, recomputes the two dependent
// pose matrices and marks the part.
void CPartFx::DeformBumperLikeThing(int id, int part, int a, int b, float dt)
{
    CONV_STACK(id); CONV_STACK(part); CONV_STACK(a); CONV_STACK(b); CONV_STACK(dt);
    CVec4 axis;
    axis.x = 0.0f;
    axis.y = 1.0f;
    axis.z = 0.0f;
    int i = FindPartId(m_model, id);
    if (i < 0)
        return;
    if (PF_DAMAGE->partState[i] == 3)
        return;
    PF_DAMAGE->partWear[i] += dt * krPartTimeTurn;

    CVec4 d = Vec4Sub(PartMatrix(b).row[3], CopyVec(PartMatrix(a).row[3]));
    CVec4 span;
#if defined(_M_IX86) && _MSC_VER < 1400     // not for other compilers, which may reuse the first temporary's memory
    // ONLY-MATCHING: takes the addresses of the two temporary results, so that *posA is read first.
    const CVec4 *posA = &PartPos(a);
    const CVec4 *posB = &PartPos(b);
    span = Vec4Sub(*posB, *posA);
#else
    span = Vec4Sub(PartPos(b), PartPos(a));
#endif
    float t = ClampF(LengthOutOfLine(d) / LengthOutOfLine(span), 0.0f, 1.0f);

    // two segments per hinge part: pairFlag[] holds their angles (floats), partPairB[] the rotated rest matrices
    for (int k = 0; k < 2; k++) {
        float angle = ((float *)PF_DAMAGE->pairFlag)[i * 2 + k];
        float step = g_frameTime * 100.0f;
        if (part == a)
            angle -= step;
        else
            angle = step + angle;
        float lim = ClampF(angle, -krPartBendAngle, g_k3A7950);
        CopyMatrixRows(&PF_DAMAGE->partPairB[i * 2 + k],
                       RotateMatrixAbout(&PF_MODEL->pairRest[i * 2 + k], lim, &axis, 0));
        ((float *)PF_DAMAGE->pairFlag)[i * 2 + k] = lim;
    }
    {
        float f = t;
        CVec4 step = Vec4Sub(PF_DAMAGE->partPairB[i * 2 + 1].row[3], PF_DAMAGE->partPairB[i * 2].row[3]);
        step.v = _mm_mul_ps(step.v, _mm_load1_ps(&f));
        PF_DAMAGE->partPairB[i * 2 + 1].row[3] = Vec4Add(PF_DAMAGE->partPairB[i * 2].row[3], step);
    }
    for (int k = 0; k < 2; k++) {
        CMatrix r = PF_MODEL->partRest[8 + i * 2 + k] * PF_DAMAGE->partPairB[i * 2 + k];
        PF_DAMAGE->partPairA[i * 2 + k] = r;
    }
    int j = FindPartId(m_model, id);
    if (j >= 0)
        PF_DAMAGE->partFlags[j] = 1;
}

// The next four swing the hinge parts of types 5, 6, 3 and 2 (0x12A8B0) by `a` and play a creak of level `t`.
// FUNCTION: 0x0012ac00
void CPartFx::SwingType5(int part, float a, float t)
{
    CONV_STACK(a);
    CONV_STACK(t);
    DeformBumperLikeThing(5, part, 4, 5, a);
    if (t > 0.0f) {
        const CVec4 *pos = &m_matrix->row[3];
        if (g_ambientBank) {
            if (t > g_trackAudio.m_glassFrontMin)
                g_trackAudio.PlayGlassFront(pos, t, 0);
            g_trackAudio.PlayLargePartDeform(pos, t);
        }
    }
}

// FUNCTION: 0x0012ac70
void CPartFx::SwingType6(int part, float a, float t)
{
    CONV_STACK(a);
    CONV_STACK(t);
    DeformBumperLikeThing(6, part, 4, 5, a);
    if (t > 0.0f && g_ambientBank)
        g_trackAudio.PlaySmallPartDeform(&m_matrix->row[3], t);
}

// FUNCTION: 0x0012acc0
// Unlike its siblings this one passes `a`, not `t`, to the track audio; so does the original (0x12ACEC).
void CPartFx::SwingType3(int part, float a, float t)
{
    CONV_STACK(a);
    CONV_STACK(t);
    DeformBumperLikeThing(3, part, 4, 5, a);
    if (t > 0.0f && g_ambientBank)
        g_trackAudio.PlaySmallPartDeform(&m_matrix->row[3], a);
}

// FUNCTION: 0x0012ad10
void CPartFx::SwingType2(int part, float a, float t)
{
    CONV_STACK(a);
    CONV_STACK(t);
    DeformBumperLikeThing(2, part, 0, 1, a);
    if (t > 0.0f && g_ambientBank)
        g_trackAudio.PlaySmallPartDeform(&m_matrix->row[3], t);
}

#pragma inline_depth(0)                 // the game calls CVec4::operator= (0x116A0) out of line here
static __forceinline void PeAssignOutOfLine(CVec4 &d, const CVec4 &s) { d = s; }
#pragma inline_depth()

// The rest position of a part in the model (PartPos's default case).
static __forceinline CVec4 ModelPartPos(const CPartFx *fx, int part)
{
    return fx->m_model->slot[g_partSlotTable[part]].pos;
}

// FUNCTION: 0x0012ad60 ?PlayEffect@CPartEffects@@QAEXPAUCCarEntity@@_KMM@Z
// Plays the part-closing effect for the car: binds to its parts, opens the flaps by the intensity
// and pushes the two end parts of the layout inwards between their box corners.
void CPartEffects::PlayEffect(CCarEntity *car, CgsID id, float intensity, float duration)
{
    CONV_STACK(id);
    CONV_STACK(intensity);
    CONV_STACK(duration);
    m_car = car;
    if (!car)
        return;
    m_b = CarDamage(car);
    if (!m_b)
        return;
    m_a = CarDef(car);
    if (!m_a)
        return;
    m_c = ((CCarDef *)m_a)->m_layout;
    if (!m_c)
        return;
    if (intensity <= 0.0f)
        return;
    SCarPartFx *fx = (SCarPartFx *)this;
    CPartFx *parts = (CPartFx *)this;   // the same object
    *(CgsID *)&fx->m_owner = id;
    fx->roofCrushed = 1;
    fx->damage->deformed = 1;
    parts->DeformRoof(intensity * krPartHitSwing);
    fx->hitStrength = intensity;
    PeAssignOutOfLine(fx->hitPos, Vec4Add(ModelPartPos(parts, 4), ModelPartPos(parts, 5)) * krPartHalf);
    CVec4 *dir = (CVec4 *)fx->hitDir;
    dir->x = 0.0f;
    dir->y = 0.0f;
    dir->z = 1.0f;
    {
        CDebugBox box4;
        GetBoxFrom<true>((CPhysicsDebug *)this, 4, ModelPartPos(parts, 4), &box4);
        parts->MovePartClamped(4, dir, fx->hitStrength * 0.012f, &box4.min);
        CDebugBox box5;
        GetBoxFrom<true>((CPhysicsDebug *)this, 5, ModelPartPos(parts, 5), &box5);
        parts->MovePartClamped(5, dir, fx->hitStrength * 0.012f, &box5.min);
    }
    PosePart(parts, 1);
    PosePart(parts, 2);
}

// FUNCTION: 0x0012b280
// Flashes a part of the car: binds the effects to the car's parts, marks the part and fires
// the effect its layout type selects (eight times in a row, as the game does).
void CPartEffects::FlashPart(CCarEntity *car, int part, float intensity, float duration)
{
    CONV_STACK(part);
    CONV_STACK(intensity);
    CONV_STACK(duration);
    m_car = car;
    if (!car)
        return;
    // Each pointer must be stored and then read from its member.
    m_b = CarDamage(car);
    if (!m_b)
        return;
    m_a = CarDef(car);
    if (!m_a)
        return;
    m_c = ((CCarDef *)m_a)->m_layout;
    if (!m_c)
        return;
    if (intensity <= 0.0f)
        return;
    {
        ((SCarDamage *)m_b)->partFlags[part] = 1;
        for (int n = 8; n; n--) {
            switch (((CPartLayout *)m_c)->m_partType[part]) {
            case 0:
            case 1:
                ((CPartFx *)this)->DeformDoor(((CPartLayout *)m_c)->m_partType[part], duration, intensity);
                break;
            case 2:
                ((CPartFx *)this)->SwingType2(0, intensity, duration);
                break;
            case 3:
                ((CPartFx *)this)->SwingType3(4, intensity, duration);
                break;
            case 4:
                ((CPartFx *)this)->SolvePairBend(intensity, duration, 1);
                break;
            case 5:
                ((CPartFx *)this)->SwingType5(4, intensity, duration);
                break;
            case 6:
                ((CPartFx *)this)->SwingType6(4, intensity, duration);
                break;
            }
        }
    }
}

// ---- the part skin blend (0x12B390) ---------------------------------------------------------------------------
struct SSkinModel                       // the skin tables of the part model (SCarPartModel, physics/cardamage.h)
{
    char          pad000[0xAE2];
    unsigned char bone[6][2];           // +0xAE2 two bones per part
    unsigned char wheelBone[6][2];      // +0xAEE two bones per wheel
    char          padAFA[0xB14 - 0xAFA];
    float         weight[6][2];         // +0xB14
    float         wheelWeight[6][2];    // +0xB44
};

// After a hit has moved the part matrices (damage partResult[], +0x500), every part blends its rest basis through
// up to two of them (bone indices at model +0xAE2 + 2i, weights at +0xB14 + 8i; the remainder weight keeps the
// rest axes) and moves the part's position in the damage block (partBase[i].row[3], +0x1B0). Parts whose type is
// 2/3/6 and whose rest x (model +0xD30 + 0x40i) exceeds 0.1 are mirrored: the mirrored position (x negated,
// through the pair bones g_partPairTable) is compared with the blended one, and the difference direction becomes
// the part's basis (type 6: MakeBasis 0x121C00 with the old up row; kind 2: LookBasis about the cross product).
// Unless the effects object is flagged (+0x47) the six wheels do the same from wheelRest[] (model +0xBB0) with the
// weights at +0xB44 and the bones at +0xAEE, move body[k].row[3] (keeping y) and write the travel offset of
// wheel k (car +0x894 + 0xC0k, the front pair adding car+0xCA0, the rear pair car+0xCB0).

// The part's rest position mirrored in x, through `m`. Must be a function of its own.
static __forceinline CVec4 MirroredPoint(const CMatrix &m, const CVec4 &at)
{
    CVec4 p;
    p.v = at.v;
    float x = p.x;
    p.x = -x;
    return TransformPoint(m, p);
}

// FUNCTION: 0x0012b390 ?BlendPartSkin@@YGXPAX@Z
// The part skin blend described above.
void __stdcall BlendPartSkin(void *record)
{
    SCarPartFx *fx = (SCarPartFx *)record;
    if (!fx->model || !fx->model->canDeform)
        return;
    CMatrix axes;                               // the rest basis; must be one object
    CVec4 pos;                                  // pos and w must serve both loops
    float w;
    float sum;
    struct { CMatrix a, b; } ab;                // the blended matrix and its mirror; must be one object, used by both loops
    axes.row[0] = g_vecX;
    axes.row[1] = g_vecY;
    axes.row[2] = g_vecZ;
    axes.row[3] = g_vecOrigin;
    for (int i = 0; i < ((SCarPartModel *)fx->def->model)->numParts; i++) {   // numParts must be read in the loop test
        if (fx->damage->partState[i] == 3)
            continue;
        bool mirror = false;
        ab.a.row[0].v = _mm_setzero_ps();
        ab.a.row[1].v = _mm_setzero_ps();
        ab.a.row[2].v = _mm_setzero_ps();
        ab.a.row[3].v = _mm_setzero_ps();
        int type = fx->model->partType[i];
        if ((type == 2 || type == 3 || type == 6) && fx->model->partBase[i].row[3].x > 0.1f) {
            ab.b.row[0].v = _mm_setzero_ps();
            ab.b.row[1].v = _mm_setzero_ps();
            ab.b.row[2].v = _mm_setzero_ps();
            ab.b.row[3].v = _mm_setzero_ps();
            mirror = true;
        }
        sum = 0.0f;
        for (int j = 0; j < 2; j++) {
            w = ((SSkinModel *)fx->model)->weight[i][j];
            int idx = ((SSkinModel *)fx->model)->bone[i][j];
            if (w == 0.0f)
                break;
            sum += w;
            CMatrix R;                          // must be copied whole, one local for both sides
            R = fx->damage->partResult[idx];
            AddScaled(ab.a, R, w);
            if (mirror) {
                R = fx->damage->partResult[g_partPairTable[idx]];
                AddScaled(ab.b, R, w);
            }
        }
        float rest = 1.0f - sum;
        // Each scaled axis must be a vector of its own, scaled in place.
        { CVec4 t = axes.row[0]; t *= rest; ab.a.row[0] += t; }
        { CVec4 t = axes.row[1]; t *= rest; ab.a.row[1] += t; }
        { CVec4 t = axes.row[2]; t *= rest; ab.a.row[2] += t; }
        { CVec4 t = axes.row[3]; t *= rest; ab.a.row[3] += t; }
        if (mirror) {
            { CVec4 t = axes.row[0]; t *= rest; ab.b.row[0] += t; }
            { CVec4 t = axes.row[1]; t *= rest; ab.b.row[1] += t; }
            { CVec4 t = axes.row[2]; t *= rest; ab.b.row[2] += t; }
            { CVec4 t = axes.row[3]; t *= rest; ab.b.row[3] += t; }
        }
        pos.v = fx->model->partBase[i].row[3].v;
        fx->damage->partBase[i].row[3] = TransformPoint(ab.a, pos);
        if (!mirror)
            continue;
        CVec4 moved = MirroredPoint(ab.b, fx->model->partBase[i].row[3]);  // must come first
        // dmg must be a reference to the pointer, and the two basis calls below must read fx->damage again.
        SCarDamage *&dmg = fx->damage;
        CVec4 dir = Vec4Sub(dmg->partBase[i].row[3], moved);
        if (2.3283064e-10f > LengthSq(dir)) {
            dir.x = 1.0f;
            dir.y = 0.0f;
            dir.z = 0.0f;
        }
        dir.Normalise();
        if (fx->model->partType[i] == 6) {          // must read the type again
            if (fx->model->partKind[i] != 0)
                continue;
            CMatrix r = MakeBasisCall(dir, fx->damage->partBase[i].row[1]);
            r.row[3].v = fx->damage->partBase[i].row[3].v;
            CMatrix rc = r;            // this extra copy must stay
            dmg->partBase[i] = rc;
        } else {
            if (fx->model->partKind[i] != 2)
                continue;
            CVec4 c = Vec4Cross(dir, dmg->partBase[i].row[1]);
            c.Normalise();
            CMatrix r = LookBasisCall(c, fx->damage->partBase[i].row[1]);
            r.row[3].v = fx->damage->partBase[i].row[3].v;
            CMatrix rc = r;
            dmg->partBase[i] = rc;
        }
    }
    if (fx->roofCrushed)
        return;
    for (int k = 0; k < 6; k++) {
        if (fx->damage->wheelState[k] == 3)
            continue;
        float sum = 0.0f;                       // must be a variable of its own
        ab.a.row[0].v = _mm_setzero_ps();
        ab.a.row[1].v = _mm_setzero_ps();
        ab.a.row[2].v = _mm_setzero_ps();
        ab.a.row[3].v = _mm_setzero_ps();
        const float *wt;
        int j;
        for (j = 0, wt = ((SSkinModel *)fx->model)->wheelWeight[k]; j < 2; j++, wt++) {
            w = *wt;
            if (w == 0.0f)
                break;
            sum += w;
            int idx = ((SSkinModel *)fx->model)->wheelBone[k][j];
            CMatrix R;
            R = fx->damage->partResult[idx];
            AddScaled(ab.a, R, w);
        }
        float rest = 1.0f - sum;
        AddScaled(ab.a, axes, rest);
        pos.v = fx->model->wheelRest[k].row[3].v;
        float oldY = fx->damage->wheelMatrix[k].row[3].y;
        fx->damage->wheelMatrix[k].row[3] = TransformPoint(ab.a, pos);
        float &y = fx->damage->wheelMatrix[k].row[3].y;
        float delta = y - pos.y;
        y = oldY;
        SCarBody *&car = (SCarBody *&)fx->car;    // must be a reference
        if (car) {
            float base = k < 2 ? car->wheelFront[0] : car->wheelRear[0];
            car->wheels[k].audioParam = base + delta;
        }
    }
}

struct SPartBox { CVec4 lo, hi; };      // +0x00, +0x10 corners; 0x20 bytes each, at source +0xEA0

// ---- 0x12BEB0 ----
struct SPartSndSrc { char pad00[0xD]; signed char count; char pad0E[0xBB0 - 0xE]; SPartSlot pts[7]; };   // owner->m_40
struct SPartSndPose { char pad00[0x30]; SPartSlot slot[7]; char pad1F0[0x4B2 - 0x1F0]; unsigned char state[16]; char pad4C2[0xF78 - 0x4C2]; float f78[6]; float f90[12]; float fc0[8]; };

// True when a part is further than krPartCloseDistance from its rest position. Must be a helper: 0x12BEB0 itself must
// not hold any CVec4 or CDebugBox local, or the callees' calling conventions change.
static __forceinline bool PartMoved(const CVec4 *a, const CVec4 *b)
{
    CVec4 d;
    d.v = _mm_sub_ps(a->v, b->v);
    return d.Length() > krPartCloseDistance;
}

static __forceinline int PartIndexOf4(CPartDyn *d)
{
    SPartModel *model = (SPartModel *)d->m_model;
    for (int i = 0; i < ((SPartModel *)d->m_model)->count; i++) {
        if (model->ids[i] == 4)
            return i;
    }
    return -1;
}

// FUNCTION: 0x0012beb0 ?UpdateFlyingBitsBones@CPartDyn@@QAEXMM@Z
// Per-part effect update: starts the sound/effect pair for the parts at +0x184/+0x185 (scaled by
// the blend at +0x178), re-arms the 0xF78 timers of parts that moved, and plays the follow-ups.
void CPartDyn::UpdateFlyingBitsBones(float a, float b)
{
    char st;    // must be declared here (see the state read below)
    CPartFx *fx = (CPartFx *)this;
    struct { float f[8]; } box0, box1;  // CDebugBox layout without its alignment (see PartMoved)
    ((CPhysicsDebug *)this)->GetBox(m_nearestPartA, (CDebugBox *)&box0);
    ((CPhysicsDebug *)this)->GetBox(m_nearestPartB, (CDebugBox *)&box1);
    if ((m_nearestPartA != 0) && (m_nearestPartA != 1)) {
        if (m_nearestPartB == 0 || m_nearestPartB == 1) {
            fx->SwingType2(m_nearestPartB, (1.0f - m_nearestDist) * a, (1.0f - m_nearestDist) * b);
            float tmp0 = a;
            float tmp1 = (1.0f - m_nearestDist);
            fx->SolvePairBend(tmp1 * tmp0, (1.0f - m_nearestDist) * b, 1);
        }
    } else {
        float bw = b * m_nearestDist;
        fx->DeformBumperLikeThing(2, m_nearestPartA, 0, 1, a * m_nearestDist);
        if (bw > 0.0f) {
            if (g_ambientBank) {
                g_trackAudio.PlaySmallPartDeform(&fx->m_matrix->row[3], bw);
            }
        }
        // ONLY-MATCHING: idx must be unsigned, st a char of the whole function.
        unsigned int idx = PartIndexOf4(this);
        st = idx[((SPartSndPose *)m_pose)->state];
        if (st == 0 || st == 1) {
            fx->SolvePairBend(a * m_nearestDist, b * m_nearestDist, 1);
            float r = ((CRandom *)this)->Int();
            r *= g_breakerRandScale;
            if (r < 0.1f)
                ((SPartSndPose *)m_pose)->f90[idx] = ((SPartSndPose *)m_pose)->fc0[idx] + 1.0f;
        }
    }
    {   // ONLY-MATCHING: the locals tmp0, tmp1 and bw2_0 and the doubled tests below must stay as they are.
        for (int i = 0; i < ((SPartSndSrc *)((SPartOwner *)m_owner)->m_model)->count; i++) {
            SPartSndPose *pose = (SPartSndPose *)m_pose;
            if (pose->f78[i] < 1.0f) {
                SPartSndSrc *src = (SPartSndSrc *)((SPartOwner *)m_owner)->m_model;
                if (PartMoved(&pose->slot[i].pos, &src->pts[i].pos))
                    pose->f78[i] = 1.0f;
            }
        }
    }
    if (m_nearestPartA == 4 || m_nearestPartA == 5) {
        float bw = b * m_nearestDist;
        fx->DeformBumperLikeThing(6, m_nearestPartA, 4, 5, a * m_nearestDist);
        if (bw > 0.0f) {
            if (g_ambientBank)
                g_trackAudio.PlaySmallPartDeform(&fx->m_matrix->row[3], bw);
        }
        float bw2 = b * m_nearestDist;
        fx->DeformBumperLikeThing(5, m_nearestPartA, 4, 5, a * m_nearestDist);
        if (bw2 > 0.0f) {
            const CVec4 *pos = &fx->m_matrix->row[3];
            if (g_ambientBank) {
                if (bw2 > g_trackAudio.m_glassFrontMin)
                    g_trackAudio.PlayGlassFront(pos, bw2, false);
                g_trackAudio.PlayLargePartDeform(pos, bw2);
            }
        }
        float bw2_0 = a * m_nearestDist;
        float bw3 = b * m_nearestDist;
        fx->DeformBumperLikeThing(3, m_nearestPartA, 4, 5, bw2_0);
        if (bw3 > 0.0f && g_ambientBank)
            if (g_ambientBank)
                g_trackAudio.PlaySmallPartDeform(&fx->m_matrix->row[3], bw2_0);
    } else {
        if (m_nearestPartB == 4 || m_nearestPartB == 5) {
            float b1 = (1.0f - m_nearestDist) * b;
            fx->DeformBumperLikeThing(6, m_nearestPartB, 4, 5, a * (1.0f - m_nearestDist));
            if (b1 > 0.0f) {
                if (g_ambientBank)
                    g_trackAudio.PlaySmallPartDeform(&fx->m_matrix->row[3], b1);
            }
            fx->SwingType5(m_nearestPartB, (1.0f - m_nearestDist) * a, (1.0f - m_nearestDist) * b);
            float b2 = (1.0f - m_nearestDist) * b;
            float a2 = (1.0f - m_nearestDist) * a;
            fx->DeformBumperLikeThing(3, m_nearestPartB, 4, 5, a2);
            if (b2 > 0.0f && g_ambientBank)
                if (g_ambientBank)
                    g_trackAudio.PlaySmallPartDeform(&fx->m_matrix->row[3], a2);
        }
    }
    if (m_nearestPartA == 2)
        fx->DeformDoor(0, b * m_nearestDist, a * m_nearestDist);
    else if (m_nearestPartA == 3)
        fx->DeformDoor(1, b * m_nearestDist, a * m_nearestDist);
}


// FUNCTION: 0x0012c3f0
// Index of the part whose box centre, taken through that part's pose matrix, is nearest to v
// (-1 when the source has no parts). src must be set in the loop test, and p must be declared before the loop
// and serve for both the centre and the difference.
int CPartDyn::GetClosestBitToPoint(const CVec4 *v)
{
    CONV_STACK(v);
    int best = -1;
    float bestD = 3.4028235e+38f;
    SCarPartModel *src;
    CVec4 p;
    for (int i = 0; i < (src = (SCarPartModel *)m_owner->m_model)->numParts; i++) {
        const SPartBox *box = (const SPartBox *)src->partBox + i;
        p = Vec4Add(box->hi, box->lo) * krPartHalf;
        CVec4 world = TransformPoint(((SCarDamage *)m_pose)->partBase[i], p);
        p = Vec4Sub(world, *v);
        float d = LengthSq(p);
        if (d < bestD) {
            bestD = d;
            best = i;
        }
    }
    return best;
}

// The wear fields of the pose (damage) record.
struct SPartPoseState { char pad00[0x1010]; float m_wear; unsigned char m_level; unsigned char m_flags; };

// FUNCTION: 0x0012c530
// Advances the part's wear by (random + 1) * t and raises the level byte (0 -> 1 -> 2, setting a
// change flag on 2) when it crosses the thresholds; the thresholds depend on the +0x38 field.
void CPartDyn::AddWear(float t)
{
    CRandom *rng = (CRandom *)this;
    float r = (float)(unsigned)rng->Int() * g_breakerRandScale;
    SPartPoseState *pose = (SPartPoseState *)m_pose;
    pose->m_wear += (r + 1.0f) * t;
    // Must stay two ternaries, each reading m_weightClass, with the default first.
    float lo = !m_weightClass ? krPartWearLow : krPartWornLow;
    float hi = !m_weightClass ? krPartWearHigh : krPartWornHigh;
    pose = (SPartPoseState *)m_pose;
    if (pose->m_wear > hi && pose->m_level != 2) {
        pose->m_level = 2;
        pose->m_flags |= 1;
    } else if (pose->m_wear > lo && pose->m_level == 0) {
        pose->m_level = 1;
    }
}

// FUNCTION: 0x0012c5f0
// Latches the bit of every source point whose lookup (0x12C3F0) is above 0.3 into the pose's flags.
void CPartDyn::LatchBrokenPoints()
{
    SPartSrc *src = m_owner->m_model;
    unsigned char n = src->m_numSteamPoints;
    CVec4 *p = src->m_steamPoints;
    unsigned char bit = 1;
    const float thresh = 0.3f;
    if (n) {
        unsigned left = n;
        do {
            if (!(m_pose->m_pointMask & bit)) {
                CVec4 v;
                v = *p;
                unsigned char idx = GetClosestBitToPoint(&v);
                if (thresh < m_pose->m_partWear[idx])
                    m_pose->m_pointMask |= bit;
            }
            bit <<= 1;
        } while (--left);
    }
}

// FUNCTION: 0x0012c670
// Wears the part pose: every slot whose face (pose row dot the +0x150 direction) points against it
// gets a clamped bump from the impact strength a, and once the strength passes the model's mean
// threshold the second set of slots gets a randomised bump.
void CPartDyn::WearByHit(float a)
{
    // ONLY-MATCHING: the index forms `(i << 1) * 2 * 16` and `(i << 6)`, the guarded do-while, d2 at the top, `r = r`
    // and `0xf78 + pose` on the right. Without them the match is lost; it is not known which ones are needed.
    float d2;
    char *src = (char *)m_owner->m_model;     // the owner's part table (+0x0C/+0x0D slot counts, +0xE84/+0xE94 limits)
    {
        {
            {
                int i = 0;
                while (i < ((SCarPartModel *)src)->numParts) {
                    {
                        float d = ((CVec4 *)((char *)this + 0x150))->Dot(*(CVec4 *)((int)m_pose + (i << 1) * 2 * 16 + 0x1b0));
                        if (d < 0.0f)
                            m_pose->m_partWear[i] += MinF(a * 0.002f, 0.1f);
                    }
                    src = (char *)m_owner->m_model;
                    i++;
                }
            }
        }
        if ((((SCarPartModel *)m_owner->m_model)->anchorB.y + ((SCarPartModel *)m_owner->m_model)->anchorA.y) * krPartHalf > *(float *)((char *)this + 0x144)) {
            {
                int i = 0;
                if (i < ((SCarPartModel *)m_owner->m_model)->numWheels) {
                    do {
                        d2 = ((CVec4 *)((char *)this + 0x150))->Dot(*(CVec4 *)((char *)m_pose + (i << 6) + 0x30));
                        if (d2 < 0.0f) {
                            CRandom *rng = (CRandom *)this;
                            float r = g_breakerRandScale * rng->Int();
                            r = r;  // ONLY-MATCHING
                            {
                                ((float *)((char *)m_pose + 0xf78))[i] = ((float *)(0xf78 + (char *)m_pose))[i] + MinF(((r + 1.0f) * krPartHalf) * a * 0.02f, 0.5f);
                            }
                        }
                        i++;
                    } while (i < ((SCarPartModel *)m_owner->m_model)->numWheels);
                }
            }
        }
    }
}

// ---- 0x12C860 ----
extern CVec4F g_partAngleAxis0;  // 0x0040AF60
struct SPartCarRef { char pad00[0x215]; char kind; };   // +0x215
struct SPartKindSrc { char pad00[0xC]; signed char count; char pad0D[0xAC4 - 0xD]; int ids[8]; };
static __forceinline float PartSign(float v)
{
    union { float f; unsigned u; } c;
    c.f = v;
    c.u = (c.u & 0xBF800000u) | 0x3F800000u;
    return c.f;
}

// The rate at which the wear timers advance: 0.5 for a car of kind 1-3 whose +0x13F4 record has the +0x15D6 flag,
// 0 for the two special models (ids 0xA1192600 / 0xA11A2000, 0x790798FB), otherwise 1 (0.3 in a replay for the
// other kinds).
static __forceinline float PartTimeScale(CPartDyn *dyn)
{
    // The car pointer must be read from the member at each use.
#define PART_CAR (*(SPartCarRef **)&dyn->m_car)
    if (PART_CAR && (PART_CAR->kind == 1 || PART_CAR->kind == 2 || PART_CAR->kind == 3) &&
        *(char *)(*(char **)((char *)PART_CAR + 0x13F4) + 0x15D6))
        return 0.5f;
    if (PART_CAR) {
        unsigned __int64 id = dyn->m_carId;
        if (id == 0x790798FBA1192600ui64 || id == 0x790798FBA11A2000ui64)
            return 0.0f;
    }
    if (!g_game.IsCrashMode() || !PART_CAR)
        return 1.0f;
    char c = PART_CAR->kind;
#undef PART_CAR
    if (c == 1 || c == 2 || c == 3)
        return 1.0f;
    return 0.3f;
}

// FUNCTION: 0x0012c860 ?UpdatePartStates@CPartDyn@@QAEXXZ
// Per-part wear/flip update: advances each part's timer from its blend factor (by car kind), rotates
// parts that pass their thresholds, and marks the 0xF90 slot when the tracked part leaves its box.
// The last block reads and writes entry i, which the loop has left at the part count, not idx; so does the original.
void CPartDyn::UpdatePartStates()
{
    float f = PartTimeScale(this);
    // ONLY-MATCHING: unused locals, no code (core/deadlocals.h).
    DEAD_LOCALS_64();
    DEAD_LOCALS_64();
    DEAD_LOCALS_64();
    DEAD_LOCALS_64();
    int i = 0;
    {
        {
            for (; i < ((SPartKindSrc *)((SPartOwner *)m_owner)->m_model)->count; i++) {
                // Every access must go through m_pose again.
#define POSE ((SCarDamage *)m_pose)
#define OWN_MODEL ((SCarPartModel *)((SPartOwner *)m_owner)->m_model)
                if (POSE->partWear[i] - m_wearBefore[i] > POSE->wearToTear[i] * f) {
                    POSE->partWear[i] = krPartHiddenAngle;
                } else {
                    if (POSE->partWear[i] > POSE->wearToHang[i]) {
                        unsigned char st = POSE->partState[i];
                        if (st == 0 || st == 1)
                            POSE->partWear[i] = POSE->wearToHang[i] + 1.0f;
                    } else if (POSE->partWear[i] > POSE->wearToBend[i] && POSE->partState[i] == 0) {
                        if (((SPartKindSrc *)((SPartOwner *)m_owner)->m_model)->ids[i] == 4 && ((CRandom *)this)->Float() < 0.5f) {
                            POSE->partWear[i] = POSE->wearToHang[i] + 1.0f;
                        } else {
                            POSE->partState[i] = 1;
                            unsigned char kind = OWN_MODEL->partKind[i];
                            CVec4 axis;
                            switch (kind) {
                            case 0: axis = g_partAngleAxis0; break;
                            case 1: axis = g_partAngleAxis; break;
                            default: axis = g_partAngleAxis2; break;
                            }
                            // PartSign must stand inside the argument.
                            POSE->partBase[i] =
                                RotateMatrixAbout(&POSE->partBase[i],
                                            PartSign(OWN_MODEL->hingeLimit[i]) * -5.0f,
                                            &axis, 0);
                        }
                    }
                }
            }
#undef OWN_MODEL
        }
    }
    SPartModel *model = (SPartModel *)m_model;
    int idx = -1;
    for (int k = 0; k < model->count; k++) {
        if (model->ids[k] == 4) {
            idx = k;
            break;
        }
    }
    SCarDamage *pose = POSE;
    if (idx >= 0 && pose->partState[i] == 0) {
        // The boxes of parts 0 and 1; GetBox leaves the minima in .max and the maxima in .min.
        CDebugBox b0, b1;
        CPhysicsDebug *dbg = (CPhysicsDebug *)this;
        { CVec4 r = ((SCarPartModel *)m_model)->anchors[g_partSlotTable[0]].b; GetBoxFrom<true>(dbg, 0, r, &b0); }
        { CVec4 r = ((SCarPartModel *)m_model)->anchors[g_partSlotTable[1]].b; GetBoxFrom<true>(dbg, 1, r, &b1); }
        float fr1 = 0.0f, fr2 = 0.0f;
        if (b0.min.y - b0.max.y > 0.0f)
            fr1 = (POSE->partInput[idx].row[3].y - b0.max.y) / (b0.min.y - b0.max.y);
        if (b1.min.y - b1.max.y > 0.0f)
            fr2 = (POSE->partInput[idx].row[3].y - b1.max.y) / (b1.min.y - b1.max.y);
        if (fr1 > 0.3f || fr2 > 0.3f) {
            float *wear = &POSE->partWear[i];
            *wear = POSE->wearToHang[i] + 1.0f;
        }
    }
#undef POSE
}

// FUNCTION: 0x0012cef0
// Re-aims the two link parts of the chain end (index 1 or 4, then its pair): the part's row 0 is
// pointed along the vector between the old anchor and the pose anchor (scaled by the stretch against
// the model's own anchor), rows 1 and 2 are rebuilt orthogonal to it, then the part is re-posed.
void CPartFxEnd::AimLinkParts(bool wide)
{
    int n = wide ? 4 : 1;
    CVec4 pos;
    pos = PartAnchor(wide, 0);
    for (int j = 0; j < 2; j++) {
        const int &part = n;                    // must be a reference, used exactly in the places below
        CVec4 d;
        float gap;
        if ((wide && j == 0) || (!wide && j == 1)) {
            d.v = _mm_sub_ps(m_pose->mats[0x1C + part].row[3].v, pos.v);
            gap = PartAnchor(wide, 1).y - m_model->ent[n].b.y;
        } else {
            d.v = _mm_sub_ps(pos.v, m_pose->mats[0x1C + part].row[3].v);
            // MATCH_VOLATILE: the model's y must be read before the call; a plain read moves behind it.
            float ey = *(MATCH_VOLATILE float *)&m_model->ent[n].b.y;
            gap = ey - PartAnchor(wide, 1).y;
        }
        d.y += gap;
        d.x = 0.0f;
        float len = d.Length();
        if (Abs(len) <= g_k384208)
            return;
        CVec4 e;
        e.v = _mm_sub_ps(m_model->ent[n].b.v, PartAnchor(wide, 1).v);
        float ratio = len / e.Length();
        d.Normalise();
        CVec4 axis = d * ratio;
        if (ratio > 0.2f)
            m_pose->mats[0x1C + part].row[0] = axis;
        m_pose->mats[0x1C + n].row[1] = Vec4Cross(m_pose->mats[0x1C + n].row[2], m_pose->mats[0x1C + n].row[0]);
        m_pose->mats[0x1C + part].row[1].Normalise();
        m_pose->mats[0x1C + n].row[2] = Vec4Cross(m_pose->mats[0x1C + n].row[0], m_pose->mats[0x1C + n].row[1]);
        m_pose->mats[0x1C + part].row[2].Normalise();
        PosePart((CPartFx *)this, n);
        n = g_partPairTable[n];
    }
}

// FUNCTION: 0x0012d280
// How far b lies along the edge a-c, seen from the side (x ignored): *out from a, *outNeg from c.
void __stdcall EdgeDots(const CVec4 *a, const CVec4 *b, const CVec4 *c, float *out, float *outNeg)
{
    CVec4 v1 = Vec4Sub(*b, *a);
    CVec4 v2 = Vec4Sub(*c, *a);
    v1.x = 0.0f;
    v2.x = 0.0f;
    float len = v2.NormaliseLength();
    float d = v1.Dot(v2);
    *out = d;
    *outNeg = len - d;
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
        CVec4 na;
        na.v = a->v;
        CVec4 nb;
        nb.v = b->v;
        na.Normalise();
        nb.Normalise();
        __m128 a1 = _mm_shuffle_ps(na.v, na.v, 0xC9);
        __m128 b1 = _mm_shuffle_ps(nb.v, nb.v, 0xD2);
        __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
        __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
        axis.v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
        if (IsNearZero(axis)) {
            axis.x = 0.0f;
            axis.y = 1.0f;
            axis.z = 0.0f;
        }
        axis.Normalise();
        float deg = SignedAngleAbout(&na, &nb, &axis);
        *angle = deg;
        if (deg >= 180.0f)
            *angle = deg - 360.0f;
    }
    return axis;
}
#pragma inline_depth()


// FUNCTION: 0x0012d460
// The point of the part chain's edge (a, b) nearest to the model's reference point (ent[3]),
// with x blended by the pose's length scale, then moved by the end anchor: (p - pose origin) + anchor / 2.
// Must stay: `unsigned int a`, the order of the stores in each case, tmp0 for the first read only, and the
// result returned through diff.
CVec4 CPartFxEnd::EdgeAnchor(int edge)
{
    int b;
    unsigned int a;
    bool wide;
    switch (edge) {
    case 0:
        a = 4;
        wide = true;
        b = 1;
        break;
    case 4:
        a = 1;
        b = 4;
        wide = false;
        break;
    case 1:
        a = 5;
        b = 2;
        wide = true;
        break;
    case 5:
        a = 2;
        b = 5;
        wide = false;
        break;
    }
    CVec4 d = Vec4Sub(m_model->ent[b].b, m_model->ent[a].b);
    d.x = 0.0f;
    CVec4 diff;
    d.Normalise();
    diff.v = _mm_sub_ps(m_model->ent[3].b.v, m_model->ent[a].b.v);
    float t = diff.Dot(d);
    CVec4 s = d * t;
    d.v = _mm_add_ps(m_model->ent[a].b.v, s.v);
    CVec4 *tmp0 = m_pose->mats[0x1F].row;
    d.x = ((d.x - tmp0[3].x) * m_pose->mats[0x1F].row[0].Length()) + m_pose->mats[0x1F].row[3].x;
    CVec4 half = PartAnchor(wide, false) * krPartHalf;
    diff.v = _mm_add_ps(_mm_sub_ps(d.v, (*(m_pose->mats[0x1F].row + 3)).v), half.v);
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

// ---- the hinge solve (0x12D640) ---------------------------------------------------------------------------------
// Finds the part of a type (the part model's partType[], +0xAC4), or -1.
static inline int FindPartType(SCarPartFx *fx, int type)
{
    // fx->model must be read at each use
    for (int i = 0; i < fx->model->numParts; i++) {
        if (fx->model->partType[i] == type)
            return i;
    }
    return -1;
}

// Rotates part `part`'s pose matrix (and the chain part `link`) about the hit anchor by rot, the translation by
// the half rotation, and clamps it to the part's box.
// r and the two boxes must be locals of the caller, shared by all the moves.
static __forceinline void HingeApply(SCarPartFx *fx, int link, const CMatrix &ma, const CMatrix &mc,
                                     const CVec4 &anchor, const CMatrix &rotFull, const CMatrix &rotHalf, CMatrix &r,
                                     CDebugBox &boxA, CDebugBox &boxLink)
{
    CPartFx *pf = (CPartFx *)fx;
    CPhysicsDebug *dbg = (CPhysicsDebug *)fx;
    r = RotateAbout(&ma, &rotFull, &anchor);
    r.row[3] = TransformDirection(rotHalf, r.row[3]);
    dbg->GetBox(fx->pairA, &boxA);
    r.row[3] = ClampToBounds(&r.row[3], &boxA.min);
    pf->SetPartMatrix(fx->pairA, &r);
    r = RotateAbout(&mc, &rotFull, &anchor);
    r.row[3] = TransformDirection(rotHalf, r.row[3]);
    dbg->GetBox(link, &boxLink);
    r.row[3] = ClampToBounds(&r.row[3], &boxLink.min);
    pf->SetPartMatrix(link, &r);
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

// The hinge solve of one hit (called by the hit step 0x12E4D0). Moves the pair of
// parts nearest the hit (fx->pairA / pairB) along the hit direction with a random wobble, then, for the hinged
// parts (bonnet / boot: pairA 0, 1 wide; 4, 5 narrow), swings pairA and its link part about the anchor of the
// hit edge by the signed angle the move produced (the smaller of the two measured at the two edges), and drags
// the dependent pose matrices (the hinge input rows, the lamp/flap parts of the type, the free wheels) with half
// that rotation.
// The variables below are declared once and reused for both swings; this must stay.
// FUNCTION: 0x0012d640 ?SidewaysDeformation@@YAXPAUSCarPartFx@@@Z
void SidewaysDeformation(SCarPartFx *fx)
{
    CPartFx *pf = (CPartFx *)fx;
    CPartFxEnd *pe = (CPartFxEnd *)fx;
    CPhysicsDebug *dbg = (CPhysicsDebug *)fx;
    CVec4 posA1;
    // wide, c, s and t must stay unset for the other parts (bypass); pairA and damage must be read at every use.
    bool wide;
    bool bypass = false;
    int c, s, t;
    switch (fx->pairA) {
    case 0: wide = true; c = 1; s = 3; t = 7; break;
    case 4: wide = false; c = 5; s = 0; t = 6; break;
    case 1: wide = true; c = 0; s = 3; t = 7; break;
    case 5: wide = false; c = 4; s = 0; t = 6; break;
    default: bypass = true; break;
    }
    CVec4 posA0, posC0;
    CMatrix mc, ma;
    if (!bypass) {
        // Read here and again after the move below, as in the game.
        posA0 = pf->PartMatrix(fx->pairA).row[3];
        posC0 = pf->PartMatrix(c).row[3];               // not used; the game makes the call too (0x12D6D4)
        ma = pf->PartMatrix(fx->pairA);
        mc = pf->PartMatrix(c);
    }
    CDebugBox box0;                                     // the box of pairA, here and in both swings
    CDebugBox boxLink;                                  // the box of the link part
    dbg->GetBox(fx->pairA, &box0);
    pf->MovePartClamped(fx->pairA, (const CVec4 *)fx->hitDir, fx->hitStrength * fx->nearestDist * krPartReachScale, &box0.min);
    float wobble = PartFxRand(fx);                      // must be a local
    fx->hitDir[1] = wobble * fx->hitDir[1] * 0.3f;
    CDebugBox box1;
    dbg->GetBox(fx->pairB, &box1);
    PartFxRand(fx);                                     // only the step; the seed is read again below
    if (bypass)
        return;
    int pairB = fx->pairB;
    if (pairB == c) {
        float r = (float)(unsigned)fx->rngSeed * g_breakerRandScale;
        pf->MovePartClamped(pairB, (const CVec4 *)fx->hitDir, (1.0f - fx->nearestDist) * r * fx->hitStrength * krPartReachScale, &box1.min);
    }
    // Every PartMatrix / EdgeAnchor result here must be assigned, not initialised.
    CVec4 anchorA;
    anchorA = pe->EdgeAnchor(fx->pairA);
    CVec4 anchorB;
    anchorB = pe->EdgeAnchor(c);                       // the link part, not pairB (0x12d89b)
    posA1 = pf->PartMatrix(fx->pairA).row[3];
    posC0 = pf->PartMatrix(c).row[3];                   // not used again, but the game makes the call (0x12D8DE)
    CVec4 d2, d1;
    d1 = Vec4Sub(posA0, anchorA);
    d2 = Vec4Sub(posA1, anchorA);
    if (fx->weightClass) {
        d1.y = d1.y * 0.75f;
        d2.y = d2.y * 0.75f;
    }
    float angle;
    CVec4 axis;
    axis = AxisAngleBetween(&d1, &angle, &d2);
    // The pose of the pair and its link before the swing.
    posA0 = pf->PartMatrix(fx->pairA).row[3];           // must reuse this variable
    CVec4 posC1;
    posC1 = pf->PartMatrix(c).row[3];
    ma = pf->PartMatrix(fx->pairA);
    mc = pf->PartMatrix(c);
    CMatrix swung;
    CMatrix rotHalfC, rotHalf, rotFull;                 // used for both swings (the first rotHalfC has no use)
    rotFull = CMatrix::Rotation(axis, angle);
    float half = angle * krPartHalf;
    rotHalf = CMatrix::Rotation(axis, half);
    rotHalfC = CMatrix::Rotation(axis, half);
    HingeApply(fx, c, ma, mc, anchorA, rotFull, rotHalf, swung, box0, boxLink);
    // Re-measure the swing at both hinge edges from the moved poses and keep the smaller angle.
    posA1 = pf->PartMatrix(fx->pairA).row[3];
    CVec4 posC3;
    posC3 = pf->PartMatrix(c).row[3];
    d1 = Vec4Sub(posA0, anchorA);
    d2 = Vec4Sub(posA1, anchorA);
    if (fx->weightClass) {
        d1.y = d1.y * 0.75f;
        d2.y = d2.y * 0.75f;
    }
    float angle3, angle2;
    CVec4 axis3, axis2;
    axis2 = AxisAngleBetween(&d1, &angle2, &d2);
    d1 = Vec4Sub(posC1, anchorB);
    d2 = Vec4Sub(posC3, anchorB);
    if (fx->weightClass) {
        d1.y = d1.y * 0.75f;
        d2.y = d2.y * 0.75f;
    }
    axis3 = AxisAngleBetween(&d1, &angle3, &d2);
    if (angle2 > angle3) {
        angle = angle3;
        axis = axis3;
    } else {
        angle = angle2;
        axis = axis2;
    }
    rotFull = CMatrix::Rotation(axis, angle);
    half = angle * krPartHalf;
    rotHalf = CMatrix::Rotation(axis, half);
    rotHalfC = CMatrix::Rotation(axis, half);
    HingeApply(fx, c, ma, mc, anchorA, rotFull, rotHalf, swung, box0, boxLink);
    // The hinge input rows follow with half the swing.
    CopyMatrixRows(&fx->damage->partInput[s], RotateAbout(&fx->damage->partInput[s], &rotHalf, &fx->damage->partInput[s].row[3]));
    CopyMatrixRows(&fx->damage->partInput[t], RotateAbout(&fx->damage->partInput[t], &rotHalf, &fx->damage->partInput[t].row[3]));
    // The linked part of the type (4 wide / 5 narrow) swings with it.
    int i;
    if (wide)
        i = FindPartType(fx, 4);
    else
        i = FindPartType(fx, 5);
    if (i >= 0 && fx->damage->partState[i] != 3 && fx->damage->partState[i] != 4) {
        CopyMatrixRows(&fx->damage->partBase[i], RotateAbout(&fx->damage->partBase[i], &rotHalf, &fx->damage->partBase[i].row[3]));
        fx->damage->partBase[i].row[3] = TransformDirection(rotHalf, fx->damage->partBase[i].row[3]);
    }
    // The wheels on the swinging end: the front pair for the wide hinge, the rest for the narrow one.
    int first, count;
    if (wide) {
        first = 0;
        count = 2;
    } else {
        first = 2;
        if (fx->car)
            count = ((CCarView *)fx->car)->m_numWheels - 2;
        else
            count = 2;
    }
    for (int k = 0; k < count; k++, first++) {
        if (fx->damage->wheelState[first] == 0)
            CopyMatrixRows(&fx->damage->wheelMatrix[first], RotateAbout(&fx->damage->wheelMatrix[first], &rotFull, &fx->damage->wheelMatrix[first].row[3]));
    }
    if (wide) {
        int types[2] = {0, 1};
        for (int k = 0; k < 2; k++) {
            int j = FindListedPart(fx, types, k);
            if (j >= 0) {
                // ONLY-MATCHING: the same as fx->damage->partState[j].
                unsigned char *st = (unsigned char *)fx->damage->partState;
                int at = j ? j : j;
                unsigned char *state = st ? st : st;
                if (state[at] != 3 && state[at] != 4)
                    fx->damage->partBase[j] = RotateAbout(&fx->damage->partBase[j], &rotHalfC, &fx->damage->partBase[j].row[3]);
            }
        }
    }
}

// FUNCTION: 0x0012e3a0
// Turns a part towards its partner on the other side (g_partPairTable): it is aimed at the partner's position with
// the share along the part's own row 0 taken out.
void CPartFx::AimAtPartner(int part)
{
    SPartPose *pose = m_pose;
    CVec4 n;
    n = pose->mats[part + 0x1C].row[0];
    n.Normalise();
    CVec4 diff;
    diff = Vec4Sub(pose->mats[g_partPairTable[part] + 0x1C].row[3], pose->mats[part + 0x1C].row[3]);
    float d = diff.Dot(n);
    n = Vec4Sub(pose->mats[g_partPairTable[part] + 0x1C].row[3], n * d);
    AimPartAt(part, this, &n);
}

// FUNCTION: 0x0012e450
// True for a hit from above on the middle of the car: part 6 is still up (0x129770), the hit's direction points down
// (y below -0.5) and its z (m_hitPos.z) lies between the 25/75 mixes of the z of anchors 1 and 4.
bool CPartDyn::IsRoofHit()
{
    // Must stay two separate returns.
    if (IsRoofDown())
        return false;
    else if (m_hitDir[1] >= -0.5f)
        return false;
    const SCarPartModel *model = (const SCarPartModel *)m_model;
    // This term must be a local of its own.
    float quarter = model->anchors[1].b.z * 0.25f;
    if (m_hitPos.z > model->anchors[4].b.z * 0.75f + quarter)
        return false;
    if (0.75f * model->anchors[1].b.z + model->anchors[4].b.z * 0.25f > m_hitPos.z)
        return false;
    return true;
}
void __stdcall PartMeshRefit(CPartBoxProbe *probe, SPartRefitHull *hull, const CVec4 *src);
void __stdcall UpdateWearLevel(SCarPartFx *fx);

#if 1
// WorkInHit must make these calls through wrappers, or the callees' calling conventions change.
static __forceinline void HitPartLoad(CPartDyn *d, float a, float b) { d->UpdateFlyingBitsBones(a, b); }
static __forceinline void SolveHitHinge(SCarPartFx *fx) { SidewaysDeformation(fx); }
static __forceinline void PairPart(CPartFx *fx, int part) { fx->AimAtPartner(part); }
static __forceinline void MarkParts(CPartDyn *dyn) { dyn->UpdatePartStates(); }
static __forceinline void HitEdgeDots(const CVec4 *a, const CVec4 *b, const CVec4 *c, float *o, float *n)
{
    EdgeDots(a, b, c, o, n);
}
static __forceinline void SkinPoints(CSkinData *skin, const CMatrix *bones) { skin->Skin(g_partSkinPoints, bones); }
// FUNCTION: 0x0012e4d0 ?WorkInHit@CPartDyn@@QAEXXZ
// One hit on the car body: below 0.0002 nothing; a model without hinge data (+0xAC0) only gains wear
// (0x12C530). Otherwise, unless the hit comes from above (0x12E450: the flaps open, 0x1298B0), the two parts
// nearest the hit point (NearestParts) pick a chain: kinds 4/5 -> hinge part 3 with the links 7/6 (wide), 1/2 ->
// part 0 with 6/7; the edge distances of the hit anchor give two radii, the hinge solve 0x12D640 runs, and (+0x46)
// the hinged part's row 2 is re-aimed at the circle intersection, rotated about X by the angle to (0,0,-1)
// (part 3 also lifts its links). Then the pair projections 0x12E3A0, the chain end 0x12CEF0, the four poses
// (PosePart), 0x12B390 and the part-load accumulation 0x12BEB0 (damage +0xF90, the part state 2 test of
// 0x123000). Skinned models re-skin their point set and refit the hull; always the flag latch 0x12C5F0, the
// part marks 0x12C860 and the wear level 0x12EBA0.
// ONLY-MATCHING: `this` must be cast at every use, not kept in a local pointer.
#define fx ((SCarPartFx *)this)
void CPartDyn::WorkInHit()
{
    if (0.0002f > fx->hitStrength)
        return;
    if (!fx->model->canDeform) {
        AddWear(fx->hitStrength);
        return;
    }
    if (fx->hitStrength > 0.0f) {
        if (IsRoofHit()) {
            ((CPartFx *)fx)->DeformRoof(0.0f - fx->hitDir[1] * fx->hitStrength);
            BlendPartSkin(fx);
        } else {
            fx->damage->deformed = 1;
            ((CPartFx *)fx)->NearestParts(&fx->hitPos, (char *)&fx->pairA, (char *)&fx->pairB, &fx->nearestDist);
            int ka = g_partSlotTable[fx->pairA];
            int kb = g_partSlotTable[fx->pairB];
            int s, sa, sb;
            bool wide;                  // wide, r1 and r2 are only set (and read) when s is not 8
            float r1, r2;
            if (ka == 4 || ka == 5) {
                s = 3; sa = 7; sb = 6; wide = true;
            } else if (ka == 1 || ka == 2) {
                s = 0; sa = 6; sb = 7; wide = false;
            } else {
                s = 8; sa = 8; sb = 8;
            }
            if (s != 8) {
                CVec4 p;
#pragma inline_depth(0)                 // the game calls CVec4::operator= (0x116A0) here
                p = ((CPartFxEnd *)fx)->PartAnchor(wide, 1);
#pragma inline_depth()
                SCarPartModel *model = fx->model;
                float o2, n2;
                HitEdgeDots(&model->anchors[ka].b, &p, &model->anchors[s].b, &r1, &r2);
                HitEdgeDots(&model->anchors[g_partPairTable[ka]].b, &p, &model->anchors[s].b, &o2, &n2);
                r1 = (o2 + r1) * krPartHalf;
                r2 = (n2 + r2) * krPartHalf;
            }
            SolveHitHinge(fx);
            if (fx->fragile && s != 8) {
                // The pragmas below keep operator=, operator+=, unary - and Normalise as calls (0x116A0, 0x13BD0,
                // 0x11570, 0x11640).
                CVec4 d = Vec4Sub(fx->damage->partInput[s].row[3],
                                  Vec4Add(fx->damage->partInput[ka].row[3],
                                          fx->damage->partInput[g_partPairTable[ka]].row[3]) * krPartHalf);
                d.x = 0.0f;
                float len = d.NormaliseLength();
                CVec4 down;
                down.x = 0.0f; down.y = 0.0f; down.z = -1.0f;
                if (s == 0) {
#pragma inline_depth(0)
                    d = -d;
#pragma inline_depth()
                }
                CVec4 axis;
                axis.x = 1.0f; axis.y = 0.0f; axis.z = 0.0f;
                float ang = AngleBetween(&d, &down);
                if (s == 0)
                    ang = 0.0f - ang;
                if (!(0.0f >= len)) {
                    float x = ((r1 * r1 - r2 * r2) / len + len) * krPartHalf;
                    float h2 = r1 * r1 - x * x;
                    if (!(0.0f > h2)) {
                        float h = Sqrt(h2);
                        CVec4 perp;
                        perp.x = 0.0f; perp.y = 0.0f - d.z; perp.z = d.y;
                        CVec4 mid = Vec4Add(fx->damage->partInput[ka].row[3],
                                            fx->damage->partInput[g_partPairTable[ka]].row[3]) * krPartHalf;
                        perp = Vec4Add(d * x, perp * h);
#pragma inline_depth(0)
                        mid += perp;
#pragma inline_depth()
                        CVec4 v = Vec4Sub(mid, fx->damage->partInput[s].row[3]);
                        CMatrix rot;
                        rot = CMatrix::Rotation(axis, ang);
#pragma inline_depth(0)
                        v = TransformDirection(rot, v);
                        v.Normalise();
                        fx->damage->partInput[s].row[2] = v;
#pragma inline_depth()
                        if (s == 3) {
#pragma inline_depth(0)
                            fx->damage->partInput[sa].row[2] = v;
#pragma inline_depth()
                            float f = fx->damage->partInput[sa].row[3].z - fx->damage->partInput[3].row[3].z;
                            if (f > 0.0f) {
                                fx->damage->partInput[sa].row[3].y = v.y * f + fx->model->anchors[sa].b.y;
                                fx->damage->partInput[sb].row[3].y = v.y * f + fx->model->anchors[sb].b.y;
                            }
                        }
                    }
                }
            }
            if (s != 8) {
                PosePart((CPartFx *)fx, s);
                PosePart((CPartFx *)fx, sa);
                PosePart((CPartFx *)fx, sb);
            }
            if (ka == 4 || ka == 5 || ka == 1 || ka == 2) {
                PairPart((CPartFx *)fx, ka);
                PairPart((CPartFx *)fx, g_partPairTable[ka]);
            }
            if (s != 8)
                ((CPartFxEnd *)fx)->AimLinkParts(wide);
            PosePart((CPartFx *)fx, ka);
            PosePart((CPartFx *)fx, kb);
            PosePart((CPartFx *)fx, g_partPairTable[ka]);
            PosePart((CPartFx *)fx, g_partPairTable[kb]);
            BlendPartSkin(fx);
            HitPartLoad(this, fx->hitStrength, fx->fullHitStrength);
        }
        // CSkinData::flags bit 1, tested as a byte after the shift
        if ((unsigned char)(*(unsigned int *)&fx->def->model->hull[0x14] >> 1) & 1) {
#define OWN_HULL (((CB3VehiclePhysics *)fx->car)->Trail())  // the car's own hull
            fx->hullRefitted = 1;
            SkinPoints((CSkinData *)fx->def->model->hull, fx->damage->partResult);
            CTrailState *owner = OWN_HULL;
            CopyTrailState(owner, (const CTrailState *)fx->def->model->hull);
            ((CVehicleTables *)OWN_HULL)->Init();
            PartMeshRefit((CPartBoxProbe *)fx, (SPartRefitHull *)OWN_HULL, g_partSkinPoints);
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
// Five boxes of the part model's anchors (each: a rest anchor and a scaled copy, min/max over one lane) give how
// far the matching deformed part has moved from the rest position as a fraction of its travel; the weighted sum is
// the wear (fx+0x70, capped at 1) and picks the damage level; any fraction over 0.5 (or a hinge value outside the
// slot's limits) sets the part's detach flag (damage +0xF78..+0xF8C, 1.0f), which is what shatters the glass.
static inline float WearFrac(float a, float b, float ref)
{
    float d = a - b;
    float r = 0.0f;
    if (d > 0.0f)
        r = Abs(a - ref) / d;
    return r;
}

static __forceinline float DamageF(const SCarPartFx *fx, int off)
{
    return *(const float *)((const char *)fx->damage + off);
}

static __forceinline void DamageSetF(const SCarPartFx *fx, int off, float v)
{
    *(float *)((char *)fx->damage + off) = v;
}

// FUNCTION: 0x0012eba0 ?UpdateWearLevel@@YGXPAUSCarPartFx@@@Z
// The wear level described above.
void __stdcall UpdateWearLevel(SCarPartFx *fx)
{
    // The boxes of parts 0 (A), 1 (E), 4 (B), 5 (D) and 6 (C). GetBox leaves the minima in .max and the maxima in
    // .min. The names must stay as they are; fx->model, fx->damage and fx->weightClass must be read at every use.
    CDebugBox boxA, boxE, boxB, boxD, boxC;
    CPhysicsDebug *dbg = (CPhysicsDebug *)fx;
    { CVec4 r = fx->model->anchors[g_partSlotTable[0]].b; GetBoxFrom<true>(dbg, 0, r, &boxA); }
    { CVec4 r = fx->model->anchors[g_partSlotTable[1]].b; GetBoxFrom<true>(dbg, 1, r, &boxE); }
    { CVec4 r = fx->model->anchors[g_partSlotTable[4]].b; GetBoxFrom<true>(dbg, 4, r, &boxB); }
    { CVec4 r = fx->model->anchors[g_partSlotTable[5]].b; GetBoxFrom<true>(dbg, 5, r, &boxD); }
    { CVec4 r = fx->model->anchors[g_partSlotTable[6]].b; GetBoxFrom<true>(dbg, 6, r, &boxC); }
    // The original takes (min - max) for parts 4 and 5 (z lane), so those two fractions are always 0.
    float f1 = WearFrac(boxA.min.z, boxA.max.z, DamageF(fx, 0x838));
    float f2 = WearFrac(boxE.min.z, boxE.max.z, DamageF(fx, 0x878));
    float f3 = WearFrac(boxB.max.z, boxB.min.z, DamageF(fx, 0x778));
    float f4 = WearFrac(boxD.max.z, boxD.min.z, DamageF(fx, 0x7B8));
    float f5 = WearFrac(boxC.min.y, boxC.max.y, DamageF(fx, 0x8F4));
    float inv = 1.0f / Abs(fx->model->anchors[4].b.x - fx->model->anchors[5].b.x);   // +0x1A0, +0x1E0
    float n4 = (DamageF(fx, 0x830) - fx->model->anchors[4].b.x) * inv;
    float n5 = (DamageF(fx, 0x870) - fx->model->anchors[5].b.x) * inv;
    float inv2 = 1.0f / Abs(fx->model->anchors[4].b.x - fx->model->anchors[5].b.x);
    float n1 = (DamageF(fx, 0x770) - fx->model->anchors[1].b.x) * inv2;          // +0xE0
    float n2 = (DamageF(fx, 0x7B0) - fx->model->anchors[2].b.x) * inv2;          // +0x120
    float w = f5 * krPartHalf;
    w = w + f4 * 0.35f;
    w = w + f3 * 0.35f;
    w = w + f2 * 0.35f;
    w = w + f1 * 0.35f;
    fx->totalWear = w;
    fx->totalWear = MinF(w, 1.0f);
    SCarDamage *dm = fx->damage;
    if (dm->level != 2) {
        float v = f5 * 3.0f + f2 + f1;
        float hi = !fx->weightClass ? krPartWearHigh : krPartWornHigh;
        if (v > hi) {
            dm->level = 2;
            dm->pending |= 1;
        } else {
            float lo = !fx->weightClass ? krPartWearLow : krPartWornLow;
            if (v > lo)
                dm->level = 1;
        }
    }
    float lo1x = -3.4028235e+38f, hi1x = 3.4028235e+38f, lo2x = -3.4028235e+38f, hi2x = 3.4028235e+38f;
    char *car = (char *)fx->car;
    if (car) {
        char st = car[0x215];
        if (st == 1 || st == 2 || st == 3) {
            lo1x = krPartDoorLow1; hi1x = krPartDoorHigh1; lo2x = -0.3f; hi2x = krPartDoorHigh2;
        }
    }
    if (f2 > 0.5f || n5 > hi1x || lo1x > n5) {
        if (fx->def->model->numWheels > 0) DamageSetF(fx, 0xF78, 1.0f);
    }
    if (f1 > 0.5f || n4 > hi1x || lo1x > n4) {
        if (fx->def->model->numWheels > 1) DamageSetF(fx, 0xF7C, 1.0f);
    }
    if (f4 > 0.5f || n2 > hi2x || lo2x > n2) {
        if (fx->def->model->numWheels > 2) DamageSetF(fx, 0xF80, 1.0f);
        if (fx->def->model->numWheels > 4) DamageSetF(fx, 0xF88, 1.0f);
    }
    if (f3 > 0.5f || n1 > hi2x || lo2x > n1) {
        if (fx->def->model->numWheels > 3) DamageSetF(fx, 0xF84, 1.0f);
        if (fx->def->model->numWheels > 5) DamageSetF(fx, 0xF8C, 1.0f);
    }
}

// Update must call the hit step through this wrapper.
static __forceinline void RunHitStep(CPartDyn *dyn) { dyn->WorkInHit(); }

// FUNCTION: 0x0012f820
// Ages the four hit slots: each live one (time > 0) is latched into the current-hit fields
// (+0x140 pos, +0x150 direction, +0x17C time capped at the step, +0x180 cleared), its time
// reduced by the step (20 x the frame time), 0x12E4D0 run and its kind count decremented.
void CPartDyn::Update()
{
    float step = g_frameTime * g_k3A7950;
    for (int i = 0; i < 4; i++) {
        SPartHitSlot *h = &m_hits[i];
        if (h->dirTime.w > 0.0f) {
            m_hitStrength = MinF(step, h->dirTime.w);
            *(CVec4 *)m_hitDir = h->dirTime;
            m_hitPos = h->pos;
            m_fullHitStrength = 0.0f;
            h->dirTime.w -= step;
            RunHitStep(this);
            h->kind--;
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
// For the four part types with a pose/model slot: when the slot's pose-vs-model offset is at
// least 0.01 and its sign differs from the sign of the current direction (+0x150), the direction
// block is cleared. True when it was cleared.
// MATCH_VOLATILE: must be one volatile union, reused for both signs.
bool CPartDyn::ClearOpposedHit(int type)
{
    if (type == 0 || type == 1 || type == 4 || type == 5) {
        int off = g_partSlotTable[type] << 6;
        float d = DAMAGE_AT(float, m_pose, off, partInput[0].row[3]) - MODEL_AT(float, m_model, off, anchors[0].b);
        if (krPartStillDistance > Abs(d))
            return false;
        MATCH_VOLATILE union { float f; unsigned int u; } s;
        s.f = d;
        s.u = (s.u & 0xbf800000) | 0x3f800000;
        float sd = s.f;
        s.f = m_hitDir[0];
        s.u = (s.u & 0xbf800000) | 0x3f800000;
        if (!(sd == s.f)) {
            ((CVec4 *)m_hitDir)->v = _mm_setzero_ps();
            return true;
        }
    }
    return false;
}

// FUNCTION: 0x0012f9b0 AddHit
// Records an impact in the first free hit slot (time <= 0), else the one with the least time left.
void __stdcall AddHit(const float *dir, CPartDyn *obj, const CVec4 *pos, float t)
{
    CONV_STACK(pos);
    CONV_STACK(t);
    int i;
    int idx = 0;
    float best = 3.4028235e38f;
    for (i = 0; i < 4; i++) {
        if (obj->m_hits[i].dirTime.w <= 0.0f) {
            idx = i;
            break;
        }
        if (obj->m_hits[i].dirTime.w < best) {
            best = obj->m_hits[i].dirTime.w;
            idx = i;
        }
    }
    SPartHitSlot *h = &obj->m_hits[idx];
    h->pos = *pos;
    float *d = (float *)obj + (idx * 3 + 9) * 4;
    d[0] = dir[0];
    d[1] = dir[1];
    d[2] = dir[2];
    obj->m_hits[idx].dirTime.w = t;
    obj->m_hits[idx].kind = 3;
}

#pragma inline_depth(0)                 // the game calls Normalise, Length, IsNearZero, TransformPoint/Direction, operator*= out of line here
// Scale vectors of the speed step below (0x40AF40 / 0x40AF50).
#include "core/vec4init.h"
extern CVec4F g_debrisScaleA;           // 0x0040AF40
extern CVec4F g_debrisScaleB;           // 0x0040AF50

// FUNCTION: 0x0012fa40 ?ImpactVehicleDeform@@YGXPAUCCarDamageView@@HPAXPAUCCarView@@PAUCCarDef@@_KHHPBUCVec4@@5M_N@Z
// Starts one flying debris piece in the part-effects slot `block`: binds it to the car's damage block,
// definition and model, normalises the launch direction (flattened when it is mostly vertical and the
// piece is close), picks the size class (3 for part types 6..10, else 1 for tall models, with a few
// special car ids), scales the speed by the class, takes the part matrix and the world position and
// direction, copies the per-part values, then fast-tracks it (airborne) or finds the nearest parts and
// splits part of the speed off as a hit (AddHit) before updating (0x12E4D0).
void __stdcall ImpactVehicleDeform(CCarDamageView *damage, int c, void *block, CCarView *car, CCarDef *def,
                                CgsID owner, int two, int one, const CVec4 *pos, const CVec4 *dir,
                                float dist, bool one2)
{
    CONV_STACK(block); CONV_STACK(car); CONV_STACK(def); CONV_STACK(owner); CONV_STACK(two);
    // `dir` must have no CONV_STACK: it would change the caller HitAtBoxPoint.
    CONV_STACK(one); CONV_STACK(pos); CONV_STACK(dist); CONV_STACK(one2);
    SCarPartFx *fx = (SCarPartFx *)block;
    CPartDyn *dyn = (CPartDyn *)block;
    fx->damage = (SCarDamage *)damage;
    if (!damage)
        return;
    fx->def = (SCarDefinition *)def;
    if (!def)
        return;
    fx->model = fx->def->model;
    if (!fx->model)
        return;
    if (0.0f >= dist)
        return;
    if (fx->fragile && one == 2)
        return;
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
    const SCarDefinition *dd = (const SCarDefinition *)def;
    float height = dd->model->anchorA.z - dd->model->anchorB.z;   // +0xE88/+0xE98; must be read through def
    if (c >= 6 && c <= 10) {
        fx->weightClass = 3;
    } else {
        if (height > krDebrisMaxHeight)
            fx->weightClass = 1;
        else
            fx->weightClass = 0;
        if (owner == 0x7704283867D5A000ULL || owner == 0x7704283867FCB000ULL || owner == 0x770428386823C000ULL ||
            owner == 0x7704283866EE2E00ULL || owner == 0x790798FBA1422A00ULL)
            fx->weightClass = 1;
        else if (owner == 0x77042838671E0800ULL)
            fx->weightClass = 2;
    }
    fx->hitterType = two;
    fx->hitKind = one;
    fx->hitStrength = dist;
    fx->car = (int)car;
    fx->m_owner = owner;                // must be set here
    ((CPartDyn *)fx)->m_188 = 0;
    switch (fx->weightClass) {
    case 0:
        fx->hitStrength = dist * 0.0003125f;
        break;
    case 2:
        fx->hitStrength = dist * 0.000208333338f;   // 1/4800 (0x3B1E74)
        break;
    case 1:                             // must stay a case of its own
        fx->hitStrength = dist * 0.00015625f;
        break;
    default:
        fx->hitStrength = dist * 0.00015625f;
        break;
    }
    if (fx->fragile)
        fx->hitStrength = fx->hitStrength * 1.5f;
    CMatrix mat;                        // must be copied row by row
    const CMatrix *src = &fx->def->m;
    mat.row[0].v = src->row[0].v;
    mat.row[1].v = src->row[1].v;
    mat.row[2].v = src->row[2].v;
    mat.row[3].v = src->row[3].v;
    NormaliseLook(&mat);
    *(CVec4 *)&fx->hitPos = TransformPoint(mat, *pos);
    *(CVec4 *)fx->hitDir = TransformDirection(mat, d);
    for (int i = 0; i < fx->def->model->numParts; i++)
        fx->wearBefore[i] = fx->damage->partWear[i];
    if (fx->hitStrength > 5.0f)
        dyn->WearByHit(fx->hitStrength);
    CVec4 *v = (CVec4 *)fx->hitDir;
    if (dyn->IsRoofHit()) {
        fx->hitStrength = fx->damageScale * fx->hitStrength;
    } else {
        float t = fx->hitStrength;
        v->v = _mm_mul_ps(v->v, _mm_load1_ps(&t));
        if (fx->fragile)
            *v *= g_debrisScaleB;
        else
            *v *= g_debrisScaleA;
        if (one != 2) {
            fx->hitStrength = v->Length() * fx->damageScale;
            fx->hitDir[1] = fx->hitDir[1] / fx->damageScale;
        }
        if (fx->hitStrength < 1.52587891e-05f)
            return;
        if (IsNearZero(*v))
            return;
        v->Normalise();
        if (fx->model->canDeform) {
            ((CPartFx *)fx)->NearestParts(&fx->hitPos, (char *)&fx->pairA, (char *)&fx->pairB, &fx->nearestDist);
            dyn->ClearOpposedHit(fx->pairA);
            dyn->ClearOpposedHit(fx->pairB);
        }
    }
    if (1.0f >= fx->damageScale)
        fx->damageScale = 3.0f;
    fx->hitStrength = fx->hitStrength * krDebrisSpeedScale;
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
    if (!one2) {
        float lim = g_frameTime * g_k3A7950;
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
// Resets the part-effects object and the damage state it belongs to: random per-part wobble factors,
// identity pose matrices, the model's rest matrices copied into the damage block, all timers and flags cleared.
void CPartEffects::Reset(CCarDef *def_, CCarDamage *damage_)
{
    CONV_STACK(def_); CONV_STACK(damage_);
    SCarPartFx *fx = (SCarPartFx *)this;
    SCarDamage *damage = (SCarDamage *)damage_;
    SCarDefinition *def = (SCarDefinition *)def_;
    CRandom *rng = (CRandom *)fx;
    fx->hullRefitted = 0;
    fx->fragile = 0;
    fx->damageScale = 1.0f;
    fx->m_18c = 0;
    for (int i = 0; i < def->model->numParts; i++) {
        float r;
        r = ((float)rng->Int() * g_breakerRandScale + 1.0f) * krPartHalf;
        damage->wearToBend[i] = r * krPartJitterF90;
        r = ((float)rng->Int() * g_breakerRandScale + 1.0f) * krPartHalf;
        damage->wearToHang[i] = r * krPartJitterFC0;
        damage->wearToTear[i] = ((float)rng->Int() * g_breakerRandScale * krPartRandomRange + 0.7f) * krPartJitterFD8;
    }
    for (int i = 0; i < 8; i++) {
        PartSetIdentity(&damage->partResult[i]);
        const SCarPartModel *model = def->model;    // must be a local here, but not in the next loop
        if (model)
            damage->partInput[i] = model->inputs()[i];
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
            *(float *)&damage->pairFlag[i * 2 + j] = 0.0f;
            PartSetIdentity(&damage->partPairA[i * 2 + j]);
            if (def->model) {
                damage->partPairB[i * 2 + j] = def->model->pairRest[i * 2 + j];
                damage->pairLength[i * 2 + j] = def->model->pairLength[i * 2 + j];
            }
        }
    }
    int i;
    for (i = 0; i < 6; i++)
        if (def->model)
            damage->wheelMatrix[i] = def->model->wheelRest[i];
    damage->deformed = 0;
    for (i = 0; i < def->model->numParts; i++)
        damage->partFlags[i] = 0;
    damage->level = 0;
    damage->wear = 0.0f;
    damage->pending = 0;
    damage->pointMask = 0;
    for (i = 0; i < 6; i++) {
        damage->wheelState[i] = 0;
        float *wear = &damage->wheelWear[i];
        *wear = 0.0f;
        float *timer = (float *)&damage->wheelTimer[i];
        *timer = 0.0f;
    }
    for (i = 0; i < def->model->numParts; i++) {
        damage->partState[i] = 0;
        damage->partWear[i] = 0.0f;
    }
    fx->car = 0;
    fx->m_owner = 0;
    fx->def = 0;
    fx->damage = 0;
    fx->model = 0;
    fx->weightClass = 0;
    fx->wreckOnWall = 0;
    fx->totalWear = 0.0f;
    fx->hitterType = 8;
    fx->hitKind = 4;
    fx->hullRefitted = 0;
    for (i = 0; i < 6; i++)
        fx->wearBefore[i] = 0.0f;
    fx->nearestDist = 0.0f;
    fx->pairA = 4;
    fx->pairB = 4;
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
// The order of the parameters, the shared cr, and pc assigned after its declaration must stay.
bool TriProject(const CVec4 *v1, const CVec4 *v2, const CVec4 *p, const CVec4 *v0, const CVec4 *n, CVec4 *out, float maxSq)
{
    CONV_STACK(p);
    CONV_STACK(v0);
    CONV_STACK(maxSq);
    CVec4 c = Vec4Add(Vec4Add(*v0, *v1), *v2) * 0.33333334f;
    CVec4 pc;
    pc = Vec4Sub(*p, c);
    float dist = pc.Dot(*n);
    if (dist * dist > maxSq)
        return false;
    CVec4 q = Vec4Sub(*p, *n * dist);
    *out = q;
    CVec4 qc = Vec4Sub(q, c);
    CVec4 a, b, cr;
    cr = Vec4Cross(Vec4Sub(*v0, c), *n);
    if (cr.Dot(qc) > 0.0f) {
        cr = Vec4Cross(Vec4Sub(*v1, c), *n);
        if (0.0f >= cr.Dot(qc)) {
            a = *v0;
            b = *v1;
        } else {
            a = *v1;
            b = *v2;
        }
    } else {
        cr = Vec4Cross(Vec4Sub(*v2, c), *n);
        if (cr.Dot(qc) > 0.0f) {
            a = *v2;
            b = *v0;
        } else {
            a = *v1;
            b = *v2;
        }
    }
    CVec4 qa = Vec4Sub(q, a);
    CVec4 e = Vec4Sub(b, a);
    if (0.0f >= qa.Dot(e)) {
        *out = a;
        return true;
    }
    if (Vec4Sub(q, b).Dot(e) >= 0.0f) {
        *out = b;
        return true;
    }
    CVec4 m = Vec4Cross(*n, e);
    TriNormaliseOutOfLine(m);
    float d = qa.Dot(m);
    if (d > 0.0f)
        *out -= m * d;
    return true;
}

// FUNCTION: 0x001309f0
// The point of a mesh's surface nearest to p (*out) and its distance; FLT_MAX for a mesh without triangles.
float MeshClosest(const SPartMesh *mesh, const CVec4 *verts, const CVec4 *p, CVec4 *out)
{
    float bestSq = 3.4028235e38f;
    CVec4 bestPt;
    const unsigned char *tri = mesh->tris;
    const CVec4 *normal = mesh->normals;
    for (int i = mesh->triCount; i > 0; i--) {
        CVec4 n, v0, v1, v2;
        n = *normal;
        v0 = verts[tri[0]];
        v1 = verts[tri[1]];
        v2 = verts[tri[2]];
        CVec4 hit;
        if (TriProject(&v1, &v2, p, &v0, &n, &hit, bestSq)) {
            CVec4 d = Vec4Sub(*p, hit);
            float dSq = LengthSq(d);
            if (bestSq > dSq) {
                bestSq = dSq;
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
// Finds the mesh point for a place in the car's box (t runs 0..1 along each axis of the box): the nearest vertex of the
// given group (bytes +8/+9 of its record), or for type 8, or a group without vertices, the nearest surface point.
void CPartProbe::FindPointNearestTo(const CVec4 *t, const SPartMesh *mesh, const CVec4 *verts, int type, CVec4 *out)
{
    CVec4 pt;
    pt.v = _mm_add_ps(m_owner->m_model->b.v, _mm_mul_ps(t->v, _mm_sub_ps(m_owner->m_model->a.v, m_owner->m_model->b.v)));
    if (type == 8) {
        MeshClosest(mesh, verts, &pt, out);
        return;
    }
    int best = -1;
    float bestD = 3.4028235e38f;
    for (int i = 0; i < mesh->edgeCount; i++) {
        const unsigned char *e = mesh->edges + i * 12;
        if (e[8] == type || e[9] == type) {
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

// z of an edge point as a fraction of the anchor segment, whose z extent is dz. The division must be made here.
static __forceinline float ProbeUnitZ(const SPartAnchorOwner *owner, float z, float dz)
{
    return (z * krPartHalf - owner->m_model->b.z) * (1.0f / dz);
}

// a - b; must stay one expression, without a named result as in Vec4Sub.
static __forceinline CVec4 SubDirect(const CVec4 &a, const CVec4 &b)
{
    return CVec4(_mm_sub_ps(a.v, b.v));
}

// Width of one end of the part for the test below.
// ONLY-MATCHING: the choice between two equal values and the parameter `used`.
static __forceinline float EndWidth(const CVec4 &a, const CVec4 &b, const void *used)
{
    CVec4 to;
    to = b;
    return Vec4Sub(a, used ? to : to).Length();
}

// FUNCTION: 0x00130c80 ?GetHullPoints@CPartBoxProbe@@QAEXPAUCVec4@@000000000000000PBUSPartMesh@@PBU2@@Z
// Snaps the four corners of a part's box to the collision mesh: copies the box rows out, probes the mesh at
// fixed fractions along the part's axes (types 8, then 7 and 6), then keeps the two edge vectors apart by at
// least 0.2 and pulls the two extra points onto their edges when they fall behind.
void CPartBoxProbe::GetHullPoints(CVec4 *o1, CVec4 *o2, CVec4 *o3, CVec4 *o4, CVec4 *e1, CVec4 *e2, CVec4 *e3, CVec4 *e4,
                                CVec4 *o5, CVec4 *o6, CVec4 *o7, CVec4 *o8, CVec4 *c1, CVec4 *c2, CVec4 *c3, CVec4 *c4,
                                const SPartMesh *mesh, const CVec4 *verts)
{
    *o1 = m_box->v830;
    *o5 = m_box->v770;
    *o3 = m_box->v870;
    *o7 = m_box->v7b0;
    *o2 = *o1;
    *o6 = *o5;
    *o4 = *o3;
    *o8 = *o7;
    CVec4 p;
    p = Vec4Sub(*o1, m_box->v810 * krPartHalf * m_s[0]);
    float y1 = p.GetY();
    p = Vec4Sub(*o5, m_box->v750 * krPartHalf * m_s[1]);
    float y2 = p.GetY();
    p = Vec4Sub(*o3, m_box->v850 * krPartHalf * m_s[2]);
    float y3 = p.GetY();
    p = Vec4Sub(*o7, m_box->v790 * krPartHalf * m_s[3]);
    float y4 = p.GetY();
    o1->SetY(y1);
    o5->SetY(y2);
    o3->SetY(y3);
    o7->SetY(y4);
    o2->SetY(y1 + m_s[0]);
    o6->SetY(y2 + m_s[1]);
    o4->SetY(y3 + m_s[2]);
    o8->SetY(y4 + m_s[3]);

    CPartProbe *probe = (CPartProbe *)this;
    probe->FindPointNearestTo(&g_partProbeAxis[0], mesh, verts, 8, e1);
    probe->FindPointNearestTo(&g_partProbeAxis[1], mesh, verts, 8, e2);
    probe->FindPointNearestTo(&g_partProbeAxis[2], mesh, verts, 8, e3);
    probe->FindPointNearestTo(&g_partProbeAxis[3], mesh, verts, 8, e4);
    float cap = m_box->v7f0.y;
    e1->y = MinF(cap, e1->y);
    e3->y = MinF(cap, e3->y);

    float dz = m_owner->m_model->a.z - m_owner->m_model->b.z;
    SPartBoxState *c = m_state;
    const SPartBoxCorners *box = m_box;
    // front's height difference must go through m_state, not through c.
    CVec4 front;
    front = ProbeEdgePoint(box->v7f0, box->v7e0, c->fa7c, (m_state->f264 - m_state->f164) * 0.4f);
    float z0 = ProbeUnitZ(m_owner, front.z, dz);
    CVec4 rear;
    rear = ProbeEdgePoint(box->v730, box->v720, c->fa70, (m_state->f224 - m_state->f0a4) * krPartHalf);
    float z1 = ProbeUnitZ(m_owner, rear.z, dz);
    CVec4 q, q2, r, s;
    q.x = 1.0f; q.y = 1.0f; q.z = z0;
    q2.x = 0.0f; q2.y = 1.0f; q2.z = z0;
    r.x = 1.0f; r.y = 1.0f; r.z = z1;
    s.x = 0.0f; s.y = 1.0f; s.z = z1;
    probe->FindPointNearestTo(&q, mesh, verts, 7, c1);
    probe->FindPointNearestTo(&q2, mesh, verts, 7, c2);
    probe->FindPointNearestTo(&r, mesh, verts, 6, c3);
    probe->FindPointNearestTo(&s, mesh, verts, 6, c4);

    if (Vec4Sub(*c1, *c2).Length() < g_k3A69BC || EndWidth(*c3, *c4, verts) < g_k3A69BC) {
        probe->FindPointNearestTo(&q, mesh, verts, 8, c1);
        probe->FindPointNearestTo(&q2, mesh, verts, 8, c2);
        probe->FindPointNearestTo(&r, mesh, verts, 8, c3);
        probe->FindPointNearestTo(&s, mesh, verts, 8, c4);
        float y = m_owner->m_model->a.y;
        c1->y = y;
        c2->y = y;
        c3->y = y;
        c4->y = y;
    }
    CVec4 B0;
    B0 = *c3;
    CVec4 A0;
    A0 = *c1;
    CVec4 d1v = Vec4Sub(A0, B0);
    CVec4 d2v = Vec4Sub(*c2, *c4);
    if (d1v.Length() < 0.2f || d2v.Length() < 0.2f) {
        c1->z = c1->z + 0.1f;
        c3->z = c1->z - 0.1f;
        c2->z = c1->z + 0.1f;
        c4->z = c1->z - 0.1f;
        B0 = *c3;
        A0 = *c1;
        d1v = Vec4Sub(A0, B0);
        d2v = Vec4Sub(*c2, *c4);
    }
    d1v.Normalise();
    if (d1v.Dot(SubDirect(*e2, A0)) < g_k3A69BC || d1v.Dot(SubDirect(*e2, B0)) < g_k3A69BC) {
        *e2 = *e1;
        e2->y = c1->y * 0.6f + e1->y * 0.4f;
    }
    d2v.Normalise();
    if (d1v.Dot(SubDirect(*e4, *c2)) < g_k3A69BC || d2v.Dot(SubDirect(*e4, *c4)) < g_k3A69BC) {
        *e4 = *e3;
        e4->y = c2->y * 0.6f + e3->y * 0.4f;
    }
}

// FUNCTION: 0x001314d0 ?PartMeshRefit@@YGXPAUCPartBoxProbe@@PAUSPartRefitHull@@PBUCVec4@@@Z
// Rebuilds a part's collision hull from fresh vertices: copies them in, recomputes every triangle's plane
// (unit normal, w = -n.v0; (0,0,1) for a degenerate one), lets the probe fit sixteen corner records to
// the mesh (0x130C80), then derives the part box and the twelve-point hull from them (the sixteen records
// are the vertex array the shared global 0x478A48 points at while the box is fitted).
void __stdcall PartMeshRefit(CPartBoxProbe *probe, SPartRefitHull *hull, const CVec4 *src)
{
    for (int i = 0; i < hull->numVerts; i++)
        hull->verts[i] = src[i];
    for (int i = 0; i < hull->numTris; i++) {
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
        CVec4 *pl = &hull->planes[i];
        pl->x = n.x;
        pl->y = n.y;
        pl->z = n.z;
        hull->planes[i].w = 0.0f - n.Dot(hull->verts[a]);
    }
    SPartVert recs[16];
    SPartBoxPts box;
    probe->GetHullPoints(&recs[0].pos, &recs[1].pos, &recs[2].pos, &recs[3].pos, &recs[4].pos, &recs[5].pos,
                       &recs[6].pos, &recs[7].pos, &recs[8].pos, &recs[9].pos, &recs[10].pos, &recs[11].pos,
                       &recs[12].pos, &recs[13].pos, &recs[14].pos, &recs[15].pos, (const SPartMesh *)hull, src);
    g_partVerts.verts = recs;
    g_partVerts.mesh = hull;
    PartBoxFit(&g_partVerts, &box, probe->m_s);
    SPartBoxPts *r = PartBoxFromVerts(&g_partVerts, &box);
    BuildPartHull((CPartHull *)&g_partVerts, (const CVec4 *)r);
}

// ==== data this file owns, in the original's order ====
#include "core/startvalue.h"
#include "core/vec4init.h"
int g_partPairTable[8] = { 3, 2, 1, 0, 5, 4, 7, 6 };     // 0x003EBF8C
int g_partSlotTable[7] = { 4, 5, 3, 3, 1, 2, 7 };        // 0x003EBFAC
CVec4F g_boxScaleDefault(0.2f, 2.0f, 0.5f, 0.0f);        // 0x0040AEE0
CVec4F g_boxScale6(0.0f, 0.5f, 0.0f, 0.0f);              // 0x0040AEF0
CVec4F g_boxScale45(0.75f, 2.0f, 0.6f, 0.0f);            // 0x0040AF00
CVec4F g_boxScale23(0.75f, 1.0f, 1.0f, 0.0f);            // 0x0040AF10
CVec4F g_boxScaleB(0.9f, 0.9f, 0.9f, 0.0f);              // 0x0040AF20
CVec4F g_boxScaleB6(0.0f, 0.7f, 0.0f, 0.0f);             // 0x0040AF30
CVec4F g_debrisScaleA(1.0f, 4.0f, 1.0f, 0.0f);           // 0x0040AF40
CVec4F g_debrisScaleB(1.0f, 0.0f, 1.0f, 0.0f);           // 0x0040AF50
CVec4F g_partAngleAxis0(1.0f, 0.0f, 0.0f, 0.0f);         // 0x0040AF60
CVec4F g_partAngleAxis(0.0f, 1.0f, 0.0f, 0.0f);          // 0x0040AF70
CVec4F g_partAngleAxis2(0.0f, 0.0f, 1.0f, 0.0f);         // 0x0040AF80
CVec4F g_boxScaleOne(1.0f, 1.0f, 1.0f, 0.0f);            // 0x0040AF90
CVec4F g_partProbeAxis[4] = {                            // 0x0040AFA0
    CVec4F(1.0f, 0.0f, 0.5f, 0.0f), CVec4F(1.0f, 1.0f, 0.5f, 0.0f), CVec4F(0.0f, 0.0f, 0.5f, 0.0f), CVec4F(0.0f, 1.0f, 0.5f, 0.0f),
};
SPartVertRefEx g_partVerts;                              // 0x00478A48
CVec4 g_partSkinPoints[22];                              // 0x005A8120
// ==== end of data ====
