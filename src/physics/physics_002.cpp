// physics_002 (config/tu_split.csv tu 384, 0x127340-0x1319C0): per-part car pose and effects
// (placeholder names). See include/physics/partfx.h. Not yet attempted: most of the range.
#include <string.h>
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/vec4.h"
#include "core/rdataconst.h"            // g_k3A7950 g_k3A69BC
#include "core/conv.h"
#include "core/deadlocals.h"            // DEAD_LOCALS_64 (t1x)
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
#include "camera/C_vt_003A93BC.h"
#include "physics/physicsdebug.h"
#include "vehicle/collisionhull.h"
#include "game/raceobj.h"
#include "traffic/carview.h"
#include "render/water.h"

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

// FUNCTION: 0x00127cc0 PartBoxFromVerts
// f5a MATCH (32 -> 0): the helper RETURNS the x distance to the corner edge and the caller adds it to the
// point's x (`c[8].x += EdgeDistX(..)`). With the store inside a void helper (FitBoxX(p, c0, c1, base):
// `p->x = lerp + (c0->x - p->x) + base`) VC evaluated every division's denominator first (xmm1), the game the
// numerator (xmm0); no form of the division itself moved that (num/den locals in both orders, t /= den,
// InvLerp / Div / Dz sub-helpers by value or reference, AssignRef / returning the stored value: all 32).
// Fits the twelve-point box of a part from sixteen vertices (stride 0x20): the box's top is the highest
// y of the vertices and of the first eight corners; the last four points are the vertices 12..15 pulled
// inside the corner pairs (z clamped 0.1 clear of the corners, x moved onto the corner edge).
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
// triple product (a-d) x (b-d) . (c-d) is >= 0. The cross product is written out with its first
// two shuffles before c-d, and c-d subtracts a loaded pts[d] (esc296: the Vec4Cross/Vec4Sub
// forms scheduled the third pts[d] load early and swapped xmm2/xmm3).
bool CPartHull::Func_1280C0(int c, int d, int b, int a)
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
    char           m_1a;                    // +0x1A
};
#define HULL_BLK ((SHullBlock *)hull->m_arr)
// One triangle: the three corner indices at byte offset `base` of the index list.
#define HULL_TRI(base, a, b, c) { t = HULL_BLK->idx; t += base; t[0] = a; t[1] = b; t[2] = c; }

// FUNCTION: 0x00128180 ?BuildHull128180@@YAXPAUCPartHull@@PBUCVec4@@@Z
// h9a 266 -> MATCH: every triangle advances the pointer first (the compiler's scheduler moves stores above the
// `add eax,base`, which is why some groups looked like indexed stores with a dead add: 266 -> 158 together with
// the shared corners 8 / 10 written in both arms), the edge pairs indexed as `e * 2` / `e * 2 + 1`, the block read
// in the loop test kept for the plane store. History (w49l 266 (no change): the byte-constant register is chosen by use count: ours promotes 2 (the two `count - 2` subs count as uses, `mov bl,2; sub cl,bl`), the game promotes 0xa (`mov ebx,0xa` at the second group, also the pushed int argument) and leaves both subs as `sub cl,2`; `(unsigned char)` casts on the subs: same 266; w23c 281 -> 266: `if (!(K > n.Dot(n)))` gives the game's `comiss xmm3,[d]; ja` (266), numTris `unsigned char` (the game's `test cl,cl; jbe`), ea/eb/ec `int` (signed jge compares); left: the byte-constant register (bl = 2 in ours from the two `count - 2`, 0xa full ebx in the game: it is also the pushed int argument; `(char)((count-2)*2)` form changes nothing), the dead `add eax,base`, the edge counter `e` and the loop's i / 3i / 16i slots on the stack in the game (ours keeps e in ECX), eax (hull->m_arr) kept across the cross-product block in the game; convention (hull=EAX, src=EDX, caller-pop), the 12-point copy loop (2 x 6 movaps) and the Func_1280C0 call set-up match up to the first triangle group; differs: the game keeps a real `add eax,base` of the triangle pointer (dead after the stores in most groups, live in the 0x1e/0x21 style groups) which our compiler deletes, and the byte constant register is 0xa in the game (bl, first loaded after the first add) but 2 in ours, so every later store differs; edge/plane loop untested past that point; tried: stores through one pointer per group, trailing/leading pointer advance, shared tails after the convex tests; esc429: a __forceinline HullSetTri(p, base, a, b, c) returning the unused `p + base` (int-typed values) is folded the same, 281; the second group's `t += 3; t[1] = 10` shows it best: ours folds it into [eax+4], the game keeps `add eax,3; mov [eax+1],bl`; esc558: HULL_TRI/HULL_TRI_ADV as __forceinline helpers taking `unsigned char *&t` 295 (adds still folded))
// Builds the twelve-point hull from the source points: copies them, writes the twenty triangle
// corner triples (two pairs depend on which diagonal of a quad is convex, tested with
// CPartHull::Func_1280C0), then the plane of each triangle and its edge list.
void BuildHull128180(CPartHull *hull, const CVec4 *src)
{
    for (int i = 0; i < 12; i++)
        HULL_BLK->pts[i] = src[i];
    HULL_BLK->count = 12;
    HULL_BLK->numTris = (char)((HULL_BLK->count - 2) * 2);
    HULL_BLK->m_1a = (char)((HULL_BLK->count - 2) * 3);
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
    if (hull->Func_1280C0(6, 10, 8, 4)) {
        HULL_TRI(30, 4, 6, 8);
        t = HULL_BLK->idx; t += 33; t[1] = 6; t[0] = 8; t[2] = 10;
    } else {
        HULL_TRI(30, 4, 6, 10);
        t = HULL_BLK->idx; t += 33; t[1] = 4; t[0] = 8; t[2] = 10;
    }
    if (hull->Func_1280C0(7, 5, 9, 11)) {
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
// (EBX `out` came from the harness: an extra driver caller copying CVec4 rows of the result re-homed it on the stack.)
// The rest-pose matrix of a part type from the model: types 2 and 3 are an identity basis at a model
// point pushed along the (normalised) axis between two others by the projection of a third; the rest
// are the model's slot matrices. (The game returns the matrix through a hidden slot in EBX; written as
// an out pointer that is returned.)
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
// The pose matrix of a part type: types 2 and 3 are an identity basis at the anchor (m_50 / m_60) with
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
        memcpy(&m.row[3], &m_50, sizeof(CVec4));
        float len = m_pose->mats[0x1F].row[0].Length();
        float ref = m_model->slot[3].pos.x;
        // h10a: x through a reference. The code is the same, but the callers then take PartMatrix as writing memory and
        // keep the calls whose result is not used (Func_12D640: 1021 -> 862, the game's 53 calls), also in the link.
        float &x = m.row[3].x;
        x = (1.0f - len) * (ref - x) + (m_pose->mats[0x1F].row[3].x + x);
        return m;
    }
    case 3:
    {
        m.row[0].v = g_vecX.v;
        m.row[1].v = g_vecY.v;
        m.row[2].v = g_vecZ.v;
        memcpy(&m.row[3], &m_60, sizeof(CVec4));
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
        return m_50;
    case 3:
        return m_60;
    default:
        return m_model->slot[g_partSlotTable[part]].pos;
    }
}

// CVec4::NormaliseLength 0x2C0D0's body, which the game expands inline in NearestParts.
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
    __m128 inv = _mm_div_ss(_mm_load1_ps(&kVec4One), len);
    d->v = _mm_mul_ps(d->v, _mm_shuffle_ps(inv, inv, 0));
    return length;
}

// FUNCTION: 0x00128a20 (h4e 26 -> MATCH: the two parts and the two distances as local arrays: an array of scalars shares
// its slot with pa / len, plain scalars never do (26 -> 4); the normalise is NormaliseLength's body, length stored before
// the division (0). History: h1e 70 -> 26: the *nearB re-read, and ta / tb as Vec4Sub(..).Dot(dir) with no
// ra / rb locals (the game multiplies in pos's register). No effect on the slots: blocks around the loop and /
// or the tail, the normalise as an inline helper or with __m128 locals, a DistSq helper, declaration orders. f43k: CONV_EXPOSE(rb) 70 -> 53 rejected: the game never stores the rb vector (`subps xmm3,xmm4` feeds `mulps` in a register, 0x128BA2); esc182: `CVec4 pa; pa = PartMatrix(*nearA).row[3];` reads row 3 through EAX and gives the game's dead `add eax,0x30`; esc50_slots: after the loop the game re-reads *nearA through ESI, copies row[3] straight from PartMatrix's result, and uses a second CMatrix temp at [esp+0x70] for PartMatrix(*nearB) (frame 0xa8 vs ours 0x68); tried: i!=6 loop, game-order `d1 <= d` branch (85/91), CMatrix temps in fn/block/loop scope (85/89/95), PartMatrix(a) without reload (98), nearB stored before nearA (75, kept), b declared first (75, kept); suspect: the second CMatrix temp and slot order of the loop; best score 75; esc533 75 -> 70: *nearA stored before *nearB (the game's a lives on the stack, b in EBX; `mov [eax],cl; mov [esi],bl`), both PartMatrix calls in ONE comma expression `pa = ..(*nearA).row[3], pb = ..(*nearB).row[3], dir = pa - pb` (two temps alive at once: the game's second CMatrix at [esp+0x70], frame 0xa8 now agrees; `_mm_sub_ps((pa = ..), (pb = ..))` calls nearB first, right-to-left), a/b declared before d1/d2; tried esc533: const CVec4 & / const CMatrix & bindings (88/85); left: the game re-reads *nearB after the first call (`movsx ecx,[esi]`, nearB in ESI) where ours forwards BL, and the loop scalar slots (game d 0xc, d1 0x10, d2 0x14, a 0x28))
// Finds the two of parts 0..5 (6 is skipped) whose anchors are nearest pos, and where pos projects
// onto the segment between them: *t = 1 past the nearest, 0 before the second, else the distance
// along the segment.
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
    // MATCH_VOLATILE: the game re-reads *nearB after the first PartMatrix call; a plain read is forwarded from the
    // store above (70 -> 44), as with const CVec4 & / const CMatrix & bindings (85-88)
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

// Per-part-type scale vectors of GetBox (.data 0x0040AEE0..0x0040AF90; placeholder names).
#include "core/vec4init.h"
extern SVec4Init g_boxScaleDefaultData;  // 0x0040AEE0 (0.2, 2, 0.5)
#define g_boxScaleDefault ((CVec4 &)g_boxScaleDefaultData)
extern SVec4Init g_boxScale6Data;  // 0x0040AEF0 (0, 0.5, 0)
#define g_boxScale6 ((CVec4 &)g_boxScale6Data)
extern SVec4Init g_boxScale45Data;  // 0x0040AF00 (0.75, 2, 0.6)
#define g_boxScale45 ((CVec4 &)g_boxScale45Data)
extern SVec4Init g_boxScale23Data;  // 0x0040AF10 (0.75, 1, 1)
#define g_boxScale23 ((CVec4 &)g_boxScale23Data)
extern SVec4Init g_boxScaleBData;  // 0x0040AF20 (0.9, 0.9, 0.9)
#define g_boxScaleB ((CVec4 &)g_boxScaleBData)
extern SVec4Init g_boxScaleB6Data;  // 0x0040AF30 (0, 0.7, 0)
#define g_boxScaleB6 ((CVec4 &)g_boxScaleB6Data)
extern SVec4Init g_boxScaleOneData;  // 0x0040AF90 (1, ...)
#define g_boxScaleOne ((CVec4 &)g_boxScaleOneData)

// CPartFxEnd::PartAnchor(wide, true) open-coded (the game expands it inside GetBox).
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
    v.y += wide ? d * 0.4f : d * 0.5f;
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
// (The wear level 0x12EBA0 expands this body five times; the helper is shared.)
// h7a: types 0 and 2 each have their own arm. VC merges the two copies, but only after it has counted the
// uses of `part`, which is what puts part in ESI and this in EDI (0x128D40 33 -> MATCH, 0x12EBA0 208 -> 68).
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
        ext.y = (pos.z - a.z) * 0.5f + pos.y;
        break;
    }
    }
    pos.x = (pos.x - ext.x) * 1.4f + pos.x;
    if (part != 6)
        pos.y = (pos.y - ext.y) * 0.5f + pos.y;
    out->min = pos;
    out->max = ext;
    // HAND-ASM: the game's min/max of the two corners: 0x128EDC `mov esi,[esp+0xc]; mov edi,[ebp+8]` (the
    // spilled &max and the out parameter in its stack home); the sorted corners swap places.
#if defined(_M_IX86)
    CVec4 lo, hi;
    if (Split) {
        // w8d: the five expansions in 0x12EBA0 re-store the out pointer (and &max) before each asm block
        // (`mov [esp+0x14],ecx; mov [esp+0x1c],edx` twice per box), which shares the stack home with the scale temp.
        // f39f: each asm block in its own scope with its own pb / pa (pb first, as collisionhull.h's Vec4Min):
        // block-scoped pointers share their two stack homes in the game's order and leave the caller's other
        // 4-byte slots where the game has them (0x12C860 34 -> 10, 0x12EBA0 243 -> 208). Function-scope o1 / o2
        // with one reassigned pa crossed the two homes.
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
// h7a 33 -> MATCH: GetBoxFrom's scale switch has one arm per model type (see there).
// (formerly NONMATCHING esc200: ModelAnchor in PartAnchor's matched shape (no model pointer local, ternary y offset) 67 -> 35, and `CVec4 p; p = PartPos(part);` assigned into a local then passed fixes the frame (0x54 -> 0x44) 35 -> 33; left: only homes, part=ESI/this=EDI in the game (ours swapped) and pos XMM1/scale XMM0 (ours swapped); tried (esc200): `CVec4 p = PartPos()` initialised (58), a `fx` local (35), GetBoxFrom(part, self, ..) parameter order, a part copy, a self copy (33); hk3_33: `int idx = part` copy (33), `CPhysicsDebug *self = this` local (33), `part + 0` (33), `temp_pos` GetBoxFrom(.., PartPos(part), ..) (35), `CDebugBox b` then `*out = b` (154); the game's part=ESI/this=EDI is the reverse of ours (ours this=ESI), so the ESI pick is by use count after the call, not by the copies; best score 33. Earlier note: instruction stream, branch layout and min/max asm match; register homes differ: the game loads pos into xmm1 and the selected scale into xmm0 (we swap them), and copies the model pointer into EDX/EDI around the anchor sums (mov edx,eax; mov edi,eax) where we reuse EAX, which also permutes the tmp.x/y/z integer-move registers; tried: CVec4 vs __m128 scale, pos assign vs construct, open-coded vs helper PartAnchor, Vec4Add, ModelAnchor as a full PartAnchor copy re-reading e->m_model (no change); suspect: frame 0x54 vs 0x44 = GetBoxFrom's const CVec4 &anchor keeps the PartPos temporary live, the game shares that return slot with the anchor CVec4 a at esp+0x40: try anchor by value or GetBox's own body with pos = PartPos(part); best score 67)
// f39f (33 holds, 12 more forms): the scale switch as an inline BoxScale helper (either parameter order, as a
// local or inside the product), scale declared before pos, the non-split min / max blocks each in its own scope
// with its own pa: 33; scoped blocks with a pb copy of out, or min / max through inline helpers with pb / pa
// locals 97 (the game reads `out` from its own parameter home); helpers that use their parameters directly 33.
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

extern SVec4Init g_partAngleAxisData;  // 0x0040AF70 (0, 1, 0, 0) (.data)
#define g_partAngleAxis ((CVec4 &)g_partAngleAxisData)
static __forceinline float AbsInline(float x) { return Abs(x); }   // inline asm in the game even where Length is a call

extern SVec4Init g_partAngleAxis2Data;  // 0x0040AF80 (.data; second axis vector after g_partAngleAxis)
#define g_partAngleAxis2 ((CVec4 &)g_partAngleAxis2Data)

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
                *(float *)((char *)m_pose + off_ + 0xC74) = *(float *)((char *)m_model + off_ + 0x2E4) * (RATIO); \
                CMatrix r_ = *(const CMatrix *)((char *)m_model + off_ + 0x7B0) * *(const CMatrix *)((char *)m_pose + off_ + 0xC40); \
                CVec4 *d_ = (CVec4 *)((char *)m_pose + off_ + 0x940);                                          \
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
// CPartFx::PartPos (0x1289B0) as LTCG inlines it here.
static __forceinline CVec4 WheelPartPos(CPartDyn *dyn, int part)
{
    CPartFx *fx = (CPartFx *)dyn;
    if (part == 2)
        return fx->m_50;
    if (part == 3)
        return fx->m_60;
    return fx->m_model->slot[g_partSlotTable[part]].pos;
}

// The part-6 box as GetBox (0x128D40) builds it from the part's position: box[0] the high corner, box[1]
// the low one.
static __forceinline void PartBox6(CPartDyn *dyn, const CVec4 &pos, CVec4 *box)
{
    CVec4 p;
    p = pos;
    __m128 scale;
    switch (*(int *)((char *)dyn + 0x38)) {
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

// FUNCTION: 0x00129770 ?Func_129770@CPartDyn@@QAE_NXZ
// True when the part-6 pose matrix's height is not above the part-6 box's sorted lower corner (GetBox's
// maths for part 6, scaled per model type): the car is not airborne-ish.
bool CPartDyn::Func_129770()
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

// esc249: decompdecomp's body for 0x1298B0, compiled outside inline_depth(0) (ClampF/MaxF/PartBox6 inline as
// in the game; LTCG still calls CMatrix::operator* out of line). The old hand-expanded draft is kept below
// under #if 0 for reference.
// The index of the first part with type id `id`, or -1 (0x129FF0, 0x1298B0; esc249 from decompdecomp).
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

// esc321: the two flap-height stores in an inline helper end an IR block, so the m_pose/m_model reloads after them
// are CSE'd into the pose/model registers (the SIB rule: a CSE'd field reload is the base, a named local the index).
static inline void SetFlapY(CPartFx *fx, float y)
{
    fx->m_pose->mats[35].row[3].y = y;
    fx->m_pose->mats[34].row[3].y = y;
}

// The flap part's height: the store sits in its own inline so the 0x2E4 read (the argument) is still CSE'd.
static inline void SetPartH(SPartPose *pose, int off, float h)
{
    *(float *)((char *)pose + off + 0xC74) = h;
}

// FUNCTION: 0x001298b0 ?Func_1298B0@CPartFx@@QAEXM@Z
// (esc560: 2 -> MATCH: permuter --gen mix found an always-true branch on the multiply result's address after the
// first block's matrix copy (`if (j >= 0 && &r)`); `if (&r) X else X` and `if (!&r) return;` also MATCH, while
// `(void)&r`, `if (true)`, `if (&d)`, `&r ? 1 : 1`, MarkPart(0) (called out of line: 164) or a forceinline
// MarkPart copy stay 2. History: esc249 ddc body outside inline_depth(0) 313 -> 87;
// esc253 87 -> 5: pass level's bits as *(void **)&level - the old union { float f; void *p; } temporary was an extra
// frame slot that shifted the whole layout (0x94 vs 0xa4). esc321 5 -> 2: first block's 0x4B2/0x2E4/0xC74 SIB order
// fixed by reading m_pose/m_model (CSE'd reloads) after the SetFlapY block boundary, the 0xC74 store in SetPartH.
// Was left (fixed by esc560): the 0x7B0 lea of both blocks, game [m_model + off], ours [off + m_model];
// tried: reference locals for either operand, MulM/MulM2 inline helpers, 0x7B0 + off, an mm local, (i << 7) and a
// CMatrix [i * 2] index (74: different allocation))
// Opens the flap parts by t (0..1): parts 7 and 6 drop by t down to the part-6 box's lower corner, the flap
// parts with type ids 0 and 1 follow by the ratio of that height, parts 7 and 6 are reposed, and the creak is
// heard when t is positive.
void CPartFx::Func_1298B0(float t)
{
    CONV_STACK_THIS();
    float amount = ClampF(t, 0.0f, 1.0f);
    float open = ClampF(t, 0.0f, 1.0f);
    ((unsigned char *)m_pose)[0x101B] = 1;
    CVec4 box[2];
    PartBox6((CPartDyn *)this, SlotPos(this, 6), box);
    *(float *)((char *)m_pose + 0x1010) = open * 0.25f +*(float *)((char *)m_pose + 0x1010);
    float y = MaxF(m_pose->mats[35].row[3].y - open, box[1].y);
    SetFlapY(this, y);
    int i, k, off;
    float ratio;
    {
        SPartModel *model = m_model;
        SPartPose *pose = m_pose;
        ratio = pose->mats[35].row[3].y / *(const float *)((char *)model + 0x264);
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
                SetPartH(m_pose, off, *(const float *)((char *)m_model + off + 0x2E4) * ratio);
                CMatrix r = *(const CMatrix *)((char *)m_model + off + 0x7B0) * *(const CMatrix *)((char *)m_pose + off + 0xC40);
                CMatrix &d = *(CMatrix *)((char *)m_pose + off + 0x940);
                d.row[0] = r.row[0];
                d.row[1] = r.row[1];
                d.row[2] = r.row[2];
                d.row[3] = r.row[3];
                int j = FindPartIdN(m_model, m_model->count, 0);
                // matching (esc560): `&r` is never null; the extra (always-true) test is folded away but its
                // CFG edge gives both blocks' `lea ecx,[model + off + 0x7B0]` the game's base/index order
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
                *(float *)((char *)pose + off + 0xC74) = *(const float *)((char *)model + off + 0x2E4) * ratio;
                CMatrix r = *(const CMatrix *)((char *)m_model + off + 0x7B0) * *(const CMatrix *)((char *)m_pose + off + 0xC40);
                CMatrix &d = *(CMatrix *)((char *)m_pose + off + 0x940);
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
            if (level > g_trackAudio.At<float>(0x59C))
                g_trackAudio.Func_14DB50(pos, *(void **)&level, false);
            g_trackAudio.Func_14EB00(pos, level);
        }
    }
}
#pragma inline_depth(0)

#if 0   // esc249: the earlier hand-expanded draft of 0x1298B0 (best 313), superseded by the body above
// (NONMATCHING float t arrives in XMM1 (game XMM3: the game keeps its 1.0 and 0.0 clamp constants in XMM1/XMM2 so the parameter lands in XMM3) and the frame is 0xb4 vs 0xa4 with different spill slots for the two clamp calls; everything else (flow, hand-expanded helpers, calls, the audio tail) follows the game; tried: out-of-line helpers (inline_depth(0) blocks forceinline), hand-expanded FindPartId/ClampF/MaxF/Vec4Min/Vec4Max, clamp local declaration order)
// Opens the car's bonnet/boot-style part effect by `t` (0..1): the part-6 box (GetBox's maths) bounds
// how far the pose offsets move, the two flap parts 0 and 1 get their pose rebuilt, parts 7 and 6 are
// reposed, and the effect is heard when t is positive.
void CPartFx::Func_1298B0(float t)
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
    switch (*(int *)((char *)this + 0x38)) {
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
    float *pf = (float *)((char *)m_pose + 0x1010);
    *pf = c2 * 0.25f + *pf;
    float m;
#if defined(_M_IX86)
    {
        float a = *(float *)((char *)m_pose + 0x8F4) - c2, b = ext.y;
        __asm movss xmm0, a
        __asm maxss xmm0, b
        __asm movss m, xmm0
    }
#else
    m = *(float *)((char *)m_pose + 0x8F4) - c2;
    if (m < ext.y)
        m = ext.y;
#endif
    *(float *)((char *)m_pose + 0x8F4) = m;
    *(float *)((char *)m_pose + 0x8B4) = m;
    float ratio = *(float *)((char *)m_pose + 0x8F4) / *(float *)((char *)m_model + 0x264);
    PART_FLAP(0, ratio)
    PART_FLAP(1, ratio)
    PosePart(this, 7);
    PosePart(this, 6);
    if (c > 0.0f) {
        const CVec4 *p = &m_matrix->row[3];
        float level = c * 40.0f;
        if (g_ambientBank) {
            if (level > g_trackAudio.At<float>(0x59C)) {
                union { float f; void *p; } bits;
                bits.f = level;
                g_trackAudio.Func_14DB50(p, bits.p, false);
            }
            g_trackAudio.Func_14EB00(p, level);
        }
    }
}
#endif
#undef PART_FLAP
#pragma inline_depth()

// esc548: 0x129D00 is at the normal depth, so FindPartId and ClampF expand; CMatrix::operator* (0x116E0),
// SignedAngleAbout, Func_129640 and MarkPart (0x128830) stay calls without any pragma. Forwarding wrappers for
// them were not neutral: wrapping SignedAngleAbout moved its argument `lea` after the push (37 -> 43).

// f4c: a matrix copy whose rows go through CVec4::operator= (which returns by value), not CMatrix::operator='s
// `.v =` stores: with it VC keeps the destination's base+index address form for the first two row stores and
// only then forms the pointer (`[ecx+edi]`, `[ecx+edi+0x10]`, `add ecx,edi`, `[ecx+0x20]`, `[ecx+0x30]`), as the
// game does at both rotation stores of 0x129D00. The destination is evaluated after the source (a call).
static __forceinline void CopyMatrixRows(CMatrix *dst, const CMatrix &src)
{
    dst->row[0] = src.row[0];
    dst->row[1] = src.row[1];
    dst->row[2] = src.row[2];
    dst->row[3] = src.row[3];
}

// FUNCTION: 0x00129d00
// f4c 20 -> MATCH: the two rotation stores copy their rows through CVec4::operator= (CopyMatrixRows), which gives
// the game's `[ecx+edi]`, `[ecx+edi+0x10]`, `add ecx,edi` address forms; a `const CMatrix &` or by-value local for
// the call result does not (91). (formerly not matching: esc548 37 -> 20: out of the function-wide inline_depth(0) (FindPartId/ClampF called normally: same 37), then the 14D8A0 argument as `*(void **)&duration` (the game pushes the param's own slot; the union copy took [esp+0x10] and shifted i and the clamp slots: 20); `*(CMatrix *)dst = Func_129640(..)` for the two rotations (same code as PF_ROWS); left: the row stores' `add ecx,edi` one movaps later in the game (two sites), branch offsets follow; esc200: PF_ROWS evaluates its source (the 0x129640 call) before the destination pointer, so m_pose is reloaded after the call as in the game: 116 -> 37; left: the i / clamp lo,hi,x spill slots in another order (block-local declaration orders: no change) and the game's row-store address form ([ecx+edi], [ecx+edi+0x10], then add ecx,edi); best score 37. Earlier: convention (this=EAX, type/duration on the stack, intensity XMM1, ret 8), flow, constants, calls (SignedAngleAbout, 0x129640 x2, operator* x2, MarkPart, 14D8A0, 14EB00) and the hand-asm clamp match; differs: the swing/amount spill slots are swapped ([esp+0xc]/[esp+0x10]), the clamp locals sit in a different slot order, and the game's pose pointer is reloaded after each 0x129640 call while we hoist it before the call (movaps copies then use EAX/ECX differently); tried: CMatrix assignment (calls operator= under inline_depth(0)), per-row copies from a local vs from the call result, local declaration orders, clamp local order)
// Rocks the hinge part of the given type (0: bonnet, 1: boot) by `intensity`: accumulates the swing
// into the pose, re-derives the part's two rotated matrices clamped to +-20 degrees, rebuilds the two
// dependent pose matrices and plays the creak when `duration` is positive.
void CPartFx::Func_129D00(int type, float duration, float intensity)
{
    CONV_STACK(type);
    CONV_STACK(duration);
    float dir;
    if (type == 0)
        dir = -20.0f;
    else if (type == 1)
        dir = g_k3A7950;
    else
        return;
    float amount = dir * intensity * 2.0f;
    int i = FindPartId(m_model, type);
    if (i == -1)
        return;
    float *swing = (float *)((char *)m_pose + 0xF90) + i;
    *swing = intensity * 0.25f + *swing;
    int off = i << 7;
    float angle = SignedAngleAbout(&g_partAngleAxis, (const CVec4 *)((char *)m_pose + off + 0xC20), &g_partAngleAxis2);
    if (angle > 180.0f)
        angle -= 360.0f;
    float d = amount - angle;
    float lim = ClampF(d, -20.0f, g_k3A7950);
#define PF_ROWS(dst, src) { const CVec4 *s_ = (const CVec4 *)(src); CVec4 *d_ = (CVec4 *)(dst);     d_[0].v = s_[0].v; d_[1].v = s_[1].v; d_[2].v = s_[2].v; d_[3].v = s_[3].v; }
    CVec4 keep0;
    keep0.v = ((CVec4 *)((char *)m_pose + off + 0xC30))->v;
    CopyMatrixRows((CMatrix *)((char *)m_pose + ((i + 0x18) << 7)),
                   Func_129640((const CMatrix *)((char *)m_model + off + 0x270), -lim, &g_partAngleAxis2, 0));
    ((CVec4 *)((char *)m_pose + off + 0xC30))->v = keep0.v;
    CVec4 keep1;
    keep1.v = ((CVec4 *)((char *)m_pose + off + 0xC70))->v;
    CopyMatrixRows((CMatrix *)((char *)m_pose + off + 0xC40),
                   Func_129640((const CMatrix *)((char *)m_model + off + 0x2B0), lim, &g_partAngleAxis2, 0));
    ((CVec4 *)((char *)m_pose + off + 0xC70))->v = keep1.v;
    {
        CMatrix r2 = *(const CMatrix *)((char *)m_model + off + 0x770) * *(const CMatrix *)((char *)m_pose + ((i + 0x18) << 7));
        PF_ROWS((char *)m_pose + ((i + 0x12) << 7), &r2);
    }
    {
        CMatrix r3 = *(const CMatrix *)((char *)m_model + off + 0x7B0) * *(const CMatrix *)((char *)m_pose + off + 0xC40);
        PF_ROWS((char *)m_pose + off + 0x940, &r3);
    }
    MarkPart(type);
    if (duration > 0.0f) {
        const CVec4 *pos = &m_matrix->row[3];
        if (g_ambientBank) {
            if (duration > *(float *)((char *)&g_trackAudio + 0x5A0))
                g_trackAudio.Func_14D8A0(pos, *(void **)&duration, false);
            g_trackAudio.Func_14EB00(pos, duration);
        }
    }
}

// FUNCTION: 0x00129FF0
// esc249: decompdecomp's live body (early returns, a 3-arg FindPartIdN, g_k3B1684 pool reads, `-=` of a pivot
// reference), compiled OUTSIDE the old inline_depth(0) region: the helper inlines while LTCG still calls
// TransformPoint/Length out of line (ddcb6 tried this body under inline_depth(0): 297).
// For the pair of parts (type 4 and type 2): the angle of the model's anchor about the vertical (angleOut),
// the vertical gap between the two part midpoints, taken through their pose matrices relative to the
// part's rest offset (zOut, with the head's scaled by 0.9 when flag), and the pair's length ratio.
float CPartFx::Func_129FF0(float scale, unsigned char squash, float *zOut, float *angleOut)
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
    CVec4 posePt = Vec4Add(*(const CVec4 *)((char *)m_pose + pairOff + 0xC30),
                           *(const CVec4 *)((char *)m_pose + pairOff + 0xC70)) * g_k3B1684;
    CVec4 modelPt = Vec4Add(*(const CVec4 *)((char *)m_model + pairOff + 0x2A0),
                            *(const CVec4 *)((char *)m_model + pairOff + 0x2E0)) * g_k3B1684;
    posePt.v = TransformPoint(*(const CMatrix *)((char *)m_pose + poseOff), posePt).v;
    modelPt.v = TransformPoint(*(const CMatrix *)((char *)m_model + modelOff), modelPt).v;
    const CVec4 &pivot = *(const CVec4 *)((char *)m_pose + idxA * 0x40 + 0x1B0);
    posePt -= pivot;
    modelPt -= pivot;
    if (squash)
        posePt.z *= 0.9f;
    *zOut = modelPt.z - posePt.z;
    float modelLen = modelPt.Length();
    if (Abs(modelLen) <= g_k384208)
        return 0.0f;
    return posePt.Length() * (scale / modelLen);
}

#ifndef PF_ROWS
#define PF_ROWS(dst, src) { const CVec4 *s_ = (const CVec4 *)(src); CVec4 *d_ = (CVec4 *)(dst);     d_[0].v = s_[0].v; d_[1].v = s_[1].v; d_[2].v = s_[2].v; d_[3].v = s_[3].v; }
#endif
// The canonical records behind CPartFx's two view pointers (physics/cardamage.h). Macros on purpose: an inline taking the
// CPartFx * moves 0x12A8B0's register homes (0 -> 176).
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
    float x = ((a * a - b * b) / c + c) * 0.5f;
    float h2 = a * a - x * x;
    if (h2 < 0.0f)
        return false;
    float h = Sqrt(h2);
    *angA = ATan2(h, x) * 57.29578f;
    *angB = ATan2(h, c - x) * 57.29578f;
    return true;
}

// a + b * s in one expression (t6x: the product must not be a named value; as a temporary it stays in b's register).
static __forceinline CVec4 AddScaled(const CVec4 &a, const CVec4 &b, float s)
{
    float t = s;
    CVec4 r;
    r.v = _mm_add_ps(a.v, _mm_mul_ps(b.v, _mm_load1_ps(&t)));
    return r;
}

// FUNCTION: 0x0012a210 (t6x 2 -> MATCH: AddScaled for the first product (57 alone: one XMM value fewer in the last block, which exchanges
// the constants 0 and 1.0 far in front) and `end` copied once more before it is stored (puts the value back). Older: m13l, m4p, m1p
// 6 -> 2: the first product with the splat first; about 100 forms: volatile factor 18-22, copy then multiply 6,
// accumulated sum 52-94, equal arms 2-141. Before: 6; h3e, 6 more forms of the last sum: CVec4 operators or keep0 assigned 6, the row
// re-read 28, a named upper matrix / an inline end helper 50, chained store 169; h2e 284 -> 6: rewritten with the indexed PF_DAMAGE / PF_MODEL arrays, and both
// triangle solves as one inline helper with out pointers (239 -> 141: it keeps the angle products at their definition and
// gives the frame and every slot), the pose span through a named pointer to its first end, `end` assigned.
// Left: keep0 in XMM3 and row 2 in XMM2 at the last sum (game XMM2 / XMM3); about 50 forms of that sum: 6, or
// 2 with the first product's factors exchanged (then mulps goes into the factor), others 30-166.
// Superseded notes: w58c 287 -> 284 (`swing` pointer declared before `q`; neutral: `*swing = *swing + q`, a named `sw` read, the swing re-read through m_pose (287); the second half's `angA`/`angB` as `x = ATan2(..); x *= K` (287): the game multiplies by K at the definition (K once in xmm6, products stored at +0x20/+0x2c) and subtracts the spilled products at the Func_129640 calls, ours keeps the raw fpatan results in their slots and multiplies at the call arguments (`mulss xmm0,[K]; subss xmm0,[ang1]` after the ACosDeg call): the 10 missing / 9 extra rows); w51e 337 -> 287: the type-0 branch written as `if (len <= 0.0f) { else-arm } else { angle > 180 fix }` (the game lays the len <= 0 arm out first, falling through; 337 -> 304) and the second half's pose radii read/written through `((float *)((char *)m_pose + 0xF30))[i * 2 (+ 1)]` per use instead of a named `radii` pointer (the game re-reads m_pose and stores `[eax+ebx*8+0xf30]` directly; 304 -> 287). Left: the game loads the swing slot AFTER q (`mulss; movss [esp+0xc],q; addss xmm0,[swing]`: ours hoists the swing load above the multiply; `*swing += q` and the hoisted `one` constant did not change it), the second half's angA/angB products are computed eagerly in the game (stored at +0x34a/+0x378, K=57.29578 kept in xmm6, 1.0 in xmm7 and 0 in xmm3 across the call) and sunk to their use in ours (a named `rem2 = len - a2` as in the first half: no change), pose addressing `[eax+edi+..]` vs ours `[edi+eax+..]` (SIB order), stack slots 0xc/0x14/0x1c/0x20 rotated; esc440 (385, no change): the game's three Func_129640 result temps sit at esp+0x50 / 0xa0 / 0xe0 (the first one shared with the later operator* results); tried: named `CMatrix m1/m2/m3 = Func_129640(..)` per call and `const CMatrix &mN = ..` (both 465, frame still 0xa4: the copies fold away); esc200: PF_ROWS source-before-destination (as 0x129D00) 461 -> 385. Earlier: convention (this=EAX, three stack dwords, ret 0xc), the maths, call order and constants follow the game, but only one compare run was spent (batch budget): frame 0xa4 vs 0x114 (the game keeps three separate CMatrix result slots for the three 0x129640 calls and the two operator* results share one; ours reuses one slot), the part-search loop keeps i in a stack slot where the game walks `int *p` with i<=n checked inside the loop and an `if (-1 < i)` test after, the swing store and the length/Length spills differ; tried: nothing beyond the first transcription; not tried: pointer-walk search loop, named CMatrix locals per call, inline_depth(0))
// Two-bone solve for the type-4 part: the swing is accumulated into the pose, the part's two segment
// matrices are re-derived from the triangle formed by the pair's rest length and the pose's lengths
// (law of cosines; the pair angle and gap from 0x129FF0), the angle clamped to +-25 degrees, and the
// dependent pose matrices rebuilt; the creak is played when `duration` is positive.
void CPartFx::Func_12A210(float intensity, float duration, int flag)
{
    CONV_STACK(intensity);
    CONV_STACK(duration);
    CONV_STACK(flag);
    int i = FindPartId(m_model, 4);
    if (i < 0)
        return;
    PF_DAMAGE->partF90[i] += intensity * 0.25f;
    float r0 = ((float *)PF_DAMAGE->pairData)[i * 2];
    float r1 = ((float *)PF_DAMAGE->pairData)[i * 2 + 1];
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
        float len = Func_129FF0(modelLen, (unsigned char)flag, &z, &angle);
        if (len <= 0.0f) {
            len = (1.0f - intensity * 0.25f) * poseLen;
            float lo = modelLen * 0.8f;
            if (len < lo)
                len = lo;
            angle = 0.0f;
        } else {
            if (angle > 180.0f)
                angle -= 360.0f;
        }
        float clamped = ClampF(angle, -25.0f, 25.0f);
        r0 = ((float *)PF_DAMAGE->pairData)[i * 2];
        r1 = ((float *)PF_DAMAGE->pairData)[i * 2 + 1];
        float angA, angB;
        if (!TriangleAngles(r0, r1, len, &angA, &angB))
            return;
        ((float *)PF_DAMAGE->pairData)[i * 2] = r0;
        ((float *)PF_DAMAGE->pairData)[i * 2 + 1] = r1;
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
                       Func_129640(&PF_MODEL->pairRest[i * 2], angA - ang1 - acosDeg, &axis, 0));
        CopyMatrixRows(&PF_DAMAGE->partPairB[i * 2 + 1],
                       Func_129640(&PF_MODEL->pairRest[i * 2 + 1], ang2 - angB - acosDeg, &axis, 0));
        CopyMatrixRows(&PF_DAMAGE->partPairB[i * 2 + 1],
                       Func_129640(&PF_DAMAGE->partPairB[i * 2 + 1], clamped, &g_partAngleAxis, 0));
        PF_DAMAGE->partPairB[i * 2].row[3].v = keep0.v;
        CVec4 end;
        end = Vec4Sub(AddScaled(keep0, PF_DAMAGE->partPairB[i * 2].row[2], r0),
                      ScaleVec(PF_DAMAGE->partPairB[i * 2 + 1].row[2], r1));
        CVec4 out = end;                                // t6x: the extra copy is needed for the match (see above)
        PF_DAMAGE->partPairB[i * 2 + 1].row[3] = out;
    }
    CMatrix r2 = PF_MODEL->partRest[8 + i * 2] * PF_DAMAGE->partPairB[i * 2];
    PF_DAMAGE->partPairA[i * 2] = r2;
    CMatrix r3 = PF_MODEL->partRest[8 + i * 2 + 1] * PF_DAMAGE->partPairB[i * 2 + 1];
    PF_DAMAGE->partPairA[i * 2 + 1] = r3;
    MarkPart(4);
    if (duration > 0.0f)
        g_trackAudio.Func_14EAC0(&m_matrix->row[3], duration);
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
// h2e 205 -> MATCH: rewritten at the normal inline depth (only Length is held out of line) with indexed
// PF_DAMAGE / PF_MODEL arrays instead of byte offsets: the strength-reduced walks of the angle loop then come out as in
// the game. The other pieces: g_frameTime escaped in the driver (the game reloads it per pass), CMatrix r as a named
// product, the first difference with a copied right operand (CopyVec), the blend factor through its own float.
// Superseded notes: w49ac (205, no change):the game's angle loop walks the POSE matrix offset itself, `edi = (i + 0x18) << 7` stepped by 0x40 (pose store [ecx+edi], model matrix at `lea eax,[edi+eax-0x990]`) and the angle as a byte offset in a stack slot (`[esp+0x18]`, += 4, pose re-read per pass); written as `o = (i + 0x18) << 7` with `m_model + o - 0x990` it scores 241 (206 insns), with the byte-offset angle too 226, byte-offset alone 215: the i/EDI-EBX homes then swap; the game also recomputes g_frameTime * 100 per pass, ours hoists it (g_frameTime is not defined by the TU's harness files: a driver `float g_frameTime;` is a duplicate symbol, so find where case5 defines it before escaping it); esc427 249 -> 205: each pair of PartMatrix/PartPos results in ONE full-expression `_mm_sub_ps(F(b).v, F(a).v)` (args evaluated right to left, so a is called first; the two return temps get their own slots: frame 0xa8 -> the game's 0xe8, 231 -> 210), the clamp's hi/lo declared (hi first) before the Length calls (the game stores 1.0/0.0 before them: 205); left: the swing add through a pointer (game: mov ecx,eax; addss; lea; store), PartPos(a) read first after the calls, the Length results' slots (game x 0x14, lo 0x18, hi 0x1c, t 0x20) and the i/a register homes; earlier: convention (this=ESI, five stack dwords, ret 0x14), frame (0xe8), callees and flow are as the game; differs: the game keeps the part index in EBX and param a in EDI (ours swapped), stores the (0,1,0) axis after the pushes (ours before the model load), and the first PartMatrix result's row3 is copied with movaps; ours is close but the index/a registers and the early scheduling differ; tried: PartMatrix(a).row[3] temporaries with Vec4Sub, named CMatrix m1/m2 with .v subs, axis before/after the search loop, Vec4Add/Vec4Sub/operator*(float) for the blend (out-of-line calls under inline_depth(0)); the game's blend takes t's address (spill + lea + movss + shufps = operator*(float) expanded) and reloads p0 for the add)
// Swings the hinge part with type id `id` between parts a and b: accumulates `dt` into its swing, moves the two
// rotation angles (+-20 degrees, by +-dt*100 depending on whether part == a), rebuilds its rotated matrices,
// blends the second one's position towards the first by the parts' distance ratio, recomputes the two dependent
// pose matrices and marks the part.
void CPartFx::Func_12A8B0(int id, int part, int a, int b, float dt)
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
    PF_DAMAGE->partF90[i] += dt * 0.25f;

    CVec4 d = Vec4Sub(PartMatrix(b).row[3], CopyVec(PartMatrix(a).row[3]));
    CVec4 span;
#if defined(_M_IX86) && _MSC_VER < 1400     // g6: not for other compilers, which may reuse the first temporary's slot
    // The call results' addresses taken in statements of their own (their return slots stay untouched until the read):
    // the only form found that loads *posA first; every one-expression form loads *posB first (score 2).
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
        float lim = ClampF(angle, -20.0f, g_k3A7950);
        CopyMatrixRows(&PF_DAMAGE->partPairB[i * 2 + k],
                       Func_129640(&PF_MODEL->pairRest[i * 2 + k], lim, &axis, 0));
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

// FUNCTION: 0x0012ac00
void CPartFx::Func_12AC00(int part, float a, float t)
{
    CONV_STACK(a);
    CONV_STACK(t);
    Func_12A8B0(5, part, 4, 5, a);
    if (t > 0.0f) {
        const CVec4 *pos = &m_matrix->row[3];
        if (g_ambientBank) {
            if (t > g_trackAudio.At<float>(0x598))
                g_trackAudio.Func_14D5F0(pos, t, 0);
            g_trackAudio.Func_14EB00(pos, t);
        }
    }
}

// FUNCTION: 0x0012ac70
void CPartFx::Func_12AC70(int part, float a, float t)
{
    CONV_STACK(a);
    CONV_STACK(t);
    Func_12A8B0(6, part, 4, 5, a);
    if (t > 0.0f && g_ambientBank)
        g_trackAudio.Func_14ECB0(&m_matrix->row[3], t);
}

// FUNCTION: 0x0012acc0
// Unlike its siblings this one passes `a`, not `t`, to the track audio (0x12ACEC reloads [esp+8]).
void CPartFx::Func_12ACC0(int part, float a, float t)
{
    CONV_STACK(a);
    CONV_STACK(t);
    Func_12A8B0(3, part, 4, 5, a);
    if (t > 0.0f && g_ambientBank)
        g_trackAudio.Func_14ECB0(&m_matrix->row[3], a);
}

// FUNCTION: 0x0012ad10
void CPartFx::Func_12AD10(int part, float a, float t)
{
    CONV_STACK(a);
    CONV_STACK(t);
    Func_12A8B0(2, part, 0, 1, a);
    if (t > 0.0f && g_ambientBank)
        g_trackAudio.Func_14ECB0(&m_matrix->row[3], t);
}

// FUNCTION: 0x0012e450
// True when the car is airborne-ish: not already handled (0x129770), sinking faster than -0.5 and
// m_148 inside the band between the 25/75 mixes of the two model heights.
// (permuter_tier2_1104 match, tidied by tools1104b; esc89/sv54/esc154 had the e8/1a8 loads swapped, best 16.)
bool CPartDyn::Func_12E450()
{
    // matching: two separate early returns; `Func_129770() || m_150[1] >= -0.5f` scores 12 (block layout)
    if (Func_129770())
        return false;
    else if (m_150[1] >= -0.5f)
        return false;
    const SCarPartModel *model = (const SCarPartModel *)m_model;
    // matching: the first mix's 0.25 term computed first, in its own local (written inline: 4, loads swapped)
    float quarter = model->anchors[1].b.z * 0.25f;
    if (m_140.z > model->anchors[4].b.z * 0.75f + quarter)
        return false;
    if (0.75f * model->anchors[1].b.z + model->anchors[4].b.z * 0.25f > m_140.z)
        return false;
    return true;
}

// FUNCTION: 0x0012c5f0
// Latches the bit of every source point whose lookup (0x12C3F0) is above 0.3 into the pose's flags.
void CPartDyn::Func_12C5F0()
{
    SPartSrc *src = m_owner->m_40;
    unsigned char n = src->m_16b6;
    CVec4 *p = src->m_168c;
    unsigned char bit = 1;
    const float thresh = 0.3f;
    if (n) {
        unsigned left = n;
        do {
            if (!(m_pose->m_1016 & bit)) {
                CVec4 v;
                v = *p;
                unsigned char idx = Func_12C3F0(&v);
                if (thresh < m_pose->m_f90[idx])
                    m_pose->m_1016 |= bit;
            }
            bit <<= 1;
        } while (--left);
    }
}

// l1v 8 -> MATCH: the pose indexed through `const int &part = n;` makes [pose + n*64] the game's base / index order, while the model
// and the Vec4Cross lines keep n (all through part 2; `int part = n` 11-13).
// FUNCTION: 0x0012cef0
// (matched; earlier notes: 8; h15a: a member array at +0x700 (`link[n]`), `(&mats[0x1C])[n]`, `(mats + n)[0x1C]`, unsigned n: 8,
// same code; h1e 111 -> 8: (1) the `d * ratio` product as a local before the ratio test
// (111 -> 56, also puts XMM3/XMM4 right); (2) the model's y read inside the else arm before the call (MATCH_VOLATILE
// below) and after the call in the first arm (56 -> 8). Left: 8 [pose + n*64] operands with base and index swapped
// (game [edx+esi+0x730], ours [esi+edx+0x730]); no change from getters, char / int / row addressing, 0x1C + n vs
// n + 0x1C, parentheses, loop shapes, test order; bool / != 0 arm test and an `int part = n` copy swap the model
// operands instead (11). Older notes: esc545 168 -> 111: `float ey` read once at the loop top, used by both arms,
// cannot be sunk into one arm past the call, so n=EBX and the frame 0x74 are right; left: the game loads ey inside the
// arm (after the arm test, before the call) where ours hoists it above `test al,al`, XMM3/XMM4 swapped, and the
// `ratio > 0.2f` product computed before the jbe in the game. Per-arm ey locals sink again (168). The probe below is
// selective in the game: EdgeAnchor 0x12D460 keeps m_model in EDI across PartAnchor (probe: 26 -> 40), so PartAnchor is
// not a whole-memory clobber there. esc543 lead: the cause is that PartAnchor 0x128C30 is memory-OPAQUE to this caller
// in the game (ey/m_model loads stay above the call) but memory-clean in ours (they sink past it, n spills): a probe
// volatile static store at PartAnchor's end gave 168 -> 70 with the frame and n=EBX right, but costs PartAnchor's
// MATCH; the game's opacity cause (memlab case 3?) is open, so not applied. esc412 (168 unchanged): the 0x10 frame difference is the spilled n (ours `mov ebx,ecx; mov [esp+0x28],ebx`, then EBX reused for m_model), which shifts every 16-aligned slot; PartAnchor (same TU, real body) leaves XMM2 alone in both builds (xmmclobber: no pair differs), so the game's ey-before-the-call is the allocator's choice, not a clobber set; tried esc412: gap computed before d in the else arm (186), `d.y += <expr>` without a gap local (176), n declared after pos (no change); earlier: branch layout, loop shape, vector maths and calls match; differs: the game keeps n in EBX and loads m_pose/m_model (and the model-side ent.y in XMM2) before the second PartAnchor call in the first arm where we load after it and spill n; frame 0x74 vs ours 0x84 (first PartAnchor result is copied into pos in the game, slot +0x40); tried: ?: vs &&/|| arm test (|| form matches the branches), CVec4 pos = vs pos =, merged temporaries (a/e/u), ey local before the call)
// Re-aims the two link parts of the chain end (index 1 or 4, then its pair): the part's row 0 is
// pointed along the vector between the old anchor and the pose anchor (scaled by the stretch against
// the model's own anchor), rows 1 and 2 are rebuilt orthogonal to it, then the part is re-posed.
void CPartFxEnd::Func_12CEF0(bool wide)
{
    int n = wide ? 4 : 1;
    CVec4 pos;
    pos = PartAnchor(wide, 0);
    for (int j = 0; j < 2; j++) {
        const int &part = n;                    // l1v: a reference, not a copy (see above)
        CVec4 d;
        float gap;
        if ((wide && j == 0) || (!wide && j == 1)) {
            d.v = _mm_sub_ps(m_pose->mats[0x1C + part].row[3].v, pos.v);
            gap = PartAnchor(wide, 1).y - m_model->ent[n].b.y;
        } else {
            d.v = _mm_sub_ps(pos.v, m_pose->mats[0x1C + part].row[3].v);
            // MATCH_VOLATILE: the game reads the model's y before the call and keeps it in XMM2 across it; a plain
            // read (local, helper argument, read-then-subtract, CVec4 copy) sinks below the call (127-219), one
            // shared read at the loop top is hoisted above the arm test (56)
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
// (formerly not matching: EdgeDots ( third register param c arrives on the stack in the harness build ([ebp+8], ret 0xc) where the game has EAX/ECX/EDX and ret 8; body otherwise as the game; tried: driver with runtime pointers, own noinline driver helper with no vector temps (m37, no change), __fastcall decl, v2-first, raw _mm_sub_ps, len-vs-0 fix)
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
// The CVec4 is returned by hidden pointer in ESI; the degenerate arm has its own return.
// The axis and signed angle (-180..180 degrees, stored to *angle) that turn direction a onto b; a
// degenerate pair gives the Y axis and no angle.
CVec4 __stdcall AxisAngleBetween(const CVec4 *a, float *angle, const CVec4 *b)
{
    CVec4 axis;
    // the first near-zero test is expanded in the game while the later ones are calls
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

#pragma inline_depth(0)                 // the game calls CVec4::Normalise / operator*= out of line here
// FUNCTION: 0x00129040
// (slots: one variable b holds the m_60 copy and then the other end's PartMatrix row, esc46 "one variable, two roles")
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
        CVec4 a = m_50;
        CVec4 b = m_60;
        float d = a.x - b.x;
        float other, num;
        if (part == 2) {
#if defined(_M_IX86) && _MSC_VER < 1400
            const CVec4 *pp = &PartMatrix(3).row[3];
#else
            const CMatrix &ppRef = PartMatrix(3);       // g6: a reference keeps the temporary alive
            const CVec4 *pp = &ppRef.row[3];
#endif
            b.v = pp->v;
            other = b.x;
            num = m->row[3].x - other;
        } else {
#if defined(_M_IX86) && _MSC_VER < 1400
            const CVec4 *pp = &PartMatrix(2).row[3];
#else
            const CMatrix &ppRef = PartMatrix(2);       // g6
            const CVec4 *pp = &ppRef.row[3];
#endif
            b.v = pp->v;
            other = b.x;
            num = other - m->row[3].x;
        }
        float mid = (other + m->row[3].x) * 0.5f;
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
// v clamped between bounds[1] (lower) and bounds[0] (upper), in SSE inline asm like the game's other
// vector helpers (core/vec4.h Lerp): the computed pointers are spilled to a stack slot, the
// parameters named in the asm stay in their stack homes.
// HAND-ASM: 0x1292C1 spills the computed pointer to [esp+0xC] and reloads it into ESI at once
// (`mov [esp+0xc],ecx; mov esi,[esp+0xc]`), then maxps/minps through [esi]/[edi].
// (w61c: Vec4Max / Vec4Min from collisionhull.h scored 0 -> 26 here, MovePartClamped 0 -> 19: the header
// helpers spill both operand pointers; the game's first block takes the bounds pointer from a computed value.)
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
// A reference to the translation row (not m.row[3] spelled out each time) gives the game's
// schedule: t and *dir loaded before the row copies.
void CPartFx::MovePartClamped(int part, const CVec4 *dir, float t, const CVec4 *bounds)
{
    CMatrix m;
    m = PartMatrix(part);
    CVec4 &p = m.row[3];
    p += *dir * t;
    p = ClampToBounds(&p, bounds);
    SetPartMatrix(part, &m);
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

// esc550: the game calls only CVec4::Normalise (0x11640) out of line here (one call, 0x130979); every other
// vector helper is expanded. Only this forwarding wrapper sits under inline_depth(0).
#pragma inline_depth(0)
static __forceinline void TriNormaliseOutOfLine(CVec4 &v) { v.Normalise(); }
#pragma inline_depth()

// FUNCTION: 0x00130700 TriProject
// esc550 78 -> MATCH: the function-wide inline_depth(0) and the TRI_DOT/TRI_CROSS/TRI_SCALE macro copies are gone;
// only the Normalise call goes through a wrapper, the rest uses CVec4::Dot / Vec4Cross / Vec4Sub / operator*(float)
// (78 -> 65), the three edge crosses go through one named `cr` (65 -> 25), and pc is declared before it is assigned
// (`CVec4 pc; pc = ...`, a copy-assignment instead of a copy-construction: the p load moves above the 1/3 scale,
// 25 -> 0). esc221: declared (v1, v2, p, v0, n, out, maxSq) so n arrives in EAX.
// Projects p onto the plane of triangle (v0,v1,v2) with normal n (written to *out); false when p is
// further than sqrt(maxSq) from the plane, otherwise moves *out onto the nearest point of the triangle.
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
// esc221: MATCH once TriProject was declared (v1, v2, p, v0, n, out, maxSq) (n now EAX: 4 -> 3) and the loop
// steps `tri += 3;` before `normal++;` (the next-normal reload then takes ECX, 3 -> 0).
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
        tri += 3;
        normal++;
    }
    if (bestSq < 3.4028235e38f) {
        *out = bestPt;
        return Sqrt(bestSq);
    }
    return 3.4028235e38f;
}

// FUNCTION: 0x00130b40
void CPartProbe::Func_130B40(const CVec4 *t, const SPartMesh *mesh, const CVec4 *verts, int type, CVec4 *out)
{
    CVec4 pt;
    pt.v = _mm_add_ps(m_owner->m_40->b.v, _mm_mul_ps(t->v, _mm_sub_ps(m_owner->m_40->a.v, m_owner->m_40->b.v)));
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

#pragma inline_depth(0)                 // the game calls CVec4::operator= (0x116A0) out of line here
static __forceinline void PeAssignOutOfLine(CVec4 &d, const CVec4 &s) { d = s; }
#pragma inline_depth()

// The rest position of a part in the model (PartPos's default case).
static __forceinline CVec4 ModelPartPos(const CPartFx *fx, int part)
{
    return fx->m_model->slot[g_partSlotTable[part]].pos;
}

// FUNCTION: 0x0012ad60 ?PlayEffect@CPartEffects@@QAEXPAUCCarEntity@@_KMM@Z
// h3e 310 -> MATCH: the two part boxes are GetBoxFrom<true> with the part a constant (156), each box a local of
// PlayEffect's own block instead of a helper's (31), and the push direction set through the pointer that is then
// passed to MovePartClamped (0; stores through fx->m_150[] and a second address expression: 31).
// Superseded notes: (w23c: unchanged 310; `sum *= 0.5f; Assign(.., sum)` calls CVec4::operator*= (0x115C0) out of line here (312, instruction count 302 = the game by accident); the game's order is s5 copy (table +0x14), s4 copy, addps, THEN the 0.5 load; esc550: the function-wide inline_depth(0) and its depth(1) islands lifted (only operator= through PeAssignOutOfLine), 310 -> 330; then the damage local dropped (`m_b = ..; if (!m_b)`, the 0x101B store through m_b: the game reloads [ebx+0x14]): car arrives in EAX as in the game (conv SAME), 330 -> 310; frame now 0x58 (game 0x88, was 0x28); left: the 0.5 constant is loaded before the s5/s4 copies and the add sinks to the mulps, s5/s4/half slots; tried: half by assignment / declared first, Vec4Add, sum declared first (310), s4/s5 by assignment (368); esc463 530 -> 310: PlayPart's bounds through collisionhull.h's asm Vec4Min/Vec4Max (bounds[0] = b, bounds[1] = q, mn/mx of (bounds[1], bounds[0]), stored back) puts `this` in EBX as the game has it (the asm takes ESI/EDI), and `CVec4 top = v` (the game copies v with integer moves and reads top.z); left: car arrives in ECX (game EAX: damage/def then swap EAX/ECX), s5/s4/half slots (game 0x10/0x30/0x20, ours 0x20/0x10/0x50), the game's slot-pos temp is a separate copy before `pp` (int copy then movaps load/store; `CVec4 slot = ..; pp.v = slot.v` is coalesced); older note: convention (car=EAX, four stack dwords, ret 0x10) and the body through the m_140 / m_150 setup, slot copies and the 0.06 / 0.012 constants are as the game in shape; differs: the game keeps this in EBX directly (ours arrives in ECX and is copied to EDI), keeps bounds/A/B/v in separate slots (frame 0x88 vs ours 0x28) and the CPartFx::MovePartClamped / PosePart call-site register set-up is unchecked past that; tried: CarDamage()/CarDef() written out (the inline_depth(0) pragma stops them inlining), CVec4 sum via intrinsics, forceinline PlayPart helper)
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
    fx->m_047 = 1;
    fx->damage->m_101b = 1;
    parts->Func_1298B0(intensity * 0.06f);
    fx->m_17c = intensity;
    PeAssignOutOfLine(fx->m_140, Vec4Add(ModelPartPos(parts, 4), ModelPartPos(parts, 5)) * 0.5f);
    CVec4 *dir = (CVec4 *)fx->m_150;
    dir->x = 0.0f;
    dir->y = 0.0f;
    dir->z = 1.0f;
    {
        CDebugBox box4;
        GetBoxFrom<true>((CPhysicsDebug *)this, 4, ModelPartPos(parts, 4), &box4);
        parts->MovePartClamped(4, dir, fx->m_17c * 0.012f, &box4.min);
        CDebugBox box5;
        GetBoxFrom<true>((CPhysicsDebug *)this, 5, ModelPartPos(parts, 5), &box5);
        parts->MovePartClamped(5, dir, fx->m_17c * 0.012f, &box5.min);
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
    // Each pointer is stored and then re-read from its member (the game's `mov eax,ecx` copy for
    // the 0x101C store is the forwarded m_b read, esc133).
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
        ((unsigned char *)m_b)[part + 0x101C] = 1;
        for (int n = 8; n; n--) {
            switch (((CPartLayout *)m_c)->m_partType[part]) {
            case 0:
            case 1:
                ((CPartFx *)this)->Func_129D00(((CPartLayout *)m_c)->m_partType[part], duration, intensity);
                break;
            case 2:
                ((CPartFx *)this)->Func_12AD10(0, intensity, duration);
                break;
            case 3:
                ((CPartFx *)this)->Func_12ACC0(4, intensity, duration);
                break;
            case 4:
                ((CPartFx *)this)->Func_12A210(intensity, duration, 1);
                break;
            case 5:
                ((CPartFx *)this)->Func_12AC00(4, intensity, duration);
                break;
            case 6:
                ((CPartFx *)this)->Func_12AC70(4, intensity, duration);
                break;
            }
        }
    }
}

// FUNCTION: 0x0012e3a0
// esc249: matched once 0x1293D0 became an unpinned `__stdcall (part, fx, v)` (LTCG gives part EDX from that
// body; the old pinned __fastcall with a dummy ECX made this caller emit `xor ecx,ecx`).
void CPartFx::Func_12E3A0(int part)
{
    SPartPose *pose = m_pose;
    CVec4 n;
    n = pose->mats[part + 0x1C].row[0];
    n.Normalise();
    CVec4 diff;
    diff = Vec4Sub(pose->mats[g_partPairTable[part] + 0x1C].row[3], pose->mats[part + 0x1C].row[3]);
    float d = diff.Dot(n);
    n = Vec4Sub(pose->mats[g_partPairTable[part] + 0x1C].row[3], n * d);
    Func_1293D0(part, this, &n);
}

// i4p: with Func_12D640 called through a wrapper (SolveHitHinge below), Func_12E4D0's `this` stays in EAX only if its own
// two callers use one as well (h18a).
static __forceinline void RunHitStep(CPartDyn *dyn) { dyn->Func_12E4D0(); }

// FUNCTION: 0x0012f820
// (formerly not matching:  body and loop match; this arrives in EAX and is copied to ESI (loop pointer in EDI) where the game has this=EDI direct and the slot pointer in ESI; tried: loop forms (for n--, do-while), pointer declared first)
// Ages the four hit slots: each live one (time > 0) is latched into the current-hit fields
// (+0x140 pos, +0x150 direction, +0x17C time capped at the step, +0x180 cleared), its time
// reduced by the step (20 x the frame time), 0x12E4D0 run and its kind count decremented.
void CPartDyn::Func_12F820()
{
    float step = g_frameTime * g_k3A7950;
    for (int i = 0; i < 4; i++) {
        SPartHitSlot *h = &m_hits[i];
        if (h->dirTime.w > 0.0f) {
            *(float *)((char *)this + 0x17C) = MinF(step, h->dirTime.w);
            *(CVec4 *)((char *)this + 0x150) = h->dirTime;
            m_140 = h->pos;
            *(float *)((char *)this + 0x180) = 0.0f;
            h->dirTime.w -= step;
            RunHitStep(this);
            h->kind--;
        }
    }
}

// Views over the dynamics object for the p103_phys functions (offsets from the code).
struct SPartPoseState { char pad00[0x1010]; float m_wear; unsigned char m_level; unsigned char m_flags; };
extern float g_partWearHi;              // 0x005A8284 (.data)
extern float g_partWearLo;              // 0x005A82A4 (.data)

// FUNCTION: 0x0012c530
// Advances the part's wear by (random + 1) * t and raises the level byte (0 -> 1 -> 2, setting a
// change flag on 2) when it crosses the thresholds; the thresholds depend on the +0x38 field.
void CPartDyn::Func_12C530(float t)
{
    CRandom *rng = (CRandom *)this;
    float r = (float)(unsigned)rng->Int() * g_breakerRandScale;
    SPartPoseState *pose = (SPartPoseState *)m_pose;
    pose->m_wear += (r + 1.0f) * t;
    // matching (esc580): two ternaries, each re-reading the +0x38 field, written with the default first (`!x ? 0.1 :
    // g_lo`): VC merges them into one branch whose default arm sits after the first return like the game's.
    float lo = !*(int *)((char *)this + 0x38) ? 0.1f : g_partWearLo;
    float hi = !*(int *)((char *)this + 0x38) ? 0.25f : g_partWearHi;
    pose = (SPartPoseState *)m_pose;
    if (pose->m_wear > hi && pose->m_level != 2) {
        pose->m_level = 2;
        pose->m_flags |= 1;
    } else if (pose->m_wear > lo && pose->m_level == 0) {
        pose->m_level = 1;
    }
}

// FUNCTION: 0x0012c670
// Wears the part pose: every slot whose face (pose row dot the +0x150 direction) points against it
// gets a clamped bump from the impact strength a, and once the strength passes the model's mean
// threshold the second set of slots gets a randomised bump.
void CPartDyn::Func_12C670(float a)
{
    // matching (permuter_near1103b, the SIB operand order of the pose reads; the plain form scored 9): loop 1 scales
    // the index as `(i << 1) * 2 * 16`, loop 2 is a guarded do-while with `(i << 6)` and its dot in the function-scope
    // d2, the random term keeps the `r = r` second definition and the bump add reads `0xf78 + pose` on the right.
    // tidy1104 removed them in two groups and lost the match both times; which are needed one by one is untested.
    float d2;
    char *src = (char *)m_owner->m_40;     // the owner's part table (+0x0C/+0x0D slot counts, +0xE84/+0xE94 limits)
    {
        {
            {
                int i = 0;
                while (i < *(signed char *)(src + 0xc)) {
                    {
                        float d = ((CVec4 *)((char *)this + 0x150))->Dot(*(CVec4 *)((int)m_pose + (i << 1) * 2 * 16 + 0x1b0));
                        if (d < 0.0f)
                            m_pose->m_f90[i] += MinF(a * 0.002f, 0.1f);
                    }
                    src = (char *)m_owner->m_40;
                    i++;
                }
            }
        }
        if ((*(float *)((char *)m_owner->m_40 + 0xe94) + *(float *)((char *)m_owner->m_40 + 0xe84)) * 0.5f > *(float *)((char *)this + 0x144)) {
            {
                int i = 0;
                if (i < *(signed char *)((char *)m_owner->m_40 + 0xd)) {
                    do {
                        d2 = ((CVec4 *)((char *)this + 0x150))->Dot(*(CVec4 *)((char *)m_pose + (i << 6) + 0x30));
                        if (d2 < 0.0f) {
                            CRandom *rng = (CRandom *)this;
                            float r = g_breakerRandScale * rng->Int();
                            r = r;  // matching: a second definition of r
                            {
                                ((float *)((char *)m_pose + 0xf78))[i] = ((float *)(0xf78 + (char *)m_pose))[i] + MinF(((r + 1.0f) * 0.5f) * a * 0.02f, 0.5f);
                            }
                        }
                        i++;
                    } while (i < *(signed char *)((char *)m_owner->m_40 + 0xd));
                }
            }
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
// MATCH_VOLATILE: the game runs both unit signs through one stack slot and compares register to
// register; only a volatile union reused for both values gives that (esc180; esc116 tried 8 plain forms).
bool CPartDyn::Func_12F8E0(int type)
{
    if (type == 0 || type == 1 || type == 4 || type == 5) {
        int off = g_partSlotTable[type] << 6;
        float d = *(float *)((char *)m_pose + off + 0x730) - *(float *)((char *)m_model + off + 0xA0);
        if (0.01f > Abs(d))
            return false;
        MATCH_VOLATILE union { float f; unsigned int u; } s;
        s.f = d;
        s.u = (s.u & 0xbf800000) | 0x3f800000;
        float sd = s.f;
        s.f = m_150[0];
        s.u = (s.u & 0xbf800000) | 0x3f800000;
        if (!(sd == s.f)) {
            ((CVec4 *)m_150)->v = _mm_setzero_ps();
            return true;
        }
    }
    return false;
}

// FUNCTION: 0x00128c30
// The anchor point of one end of the part chain (index 0 or 3, paired with part 6 or 7): the
// pose (rows 2/3 of matrix 0x1C+idx: pose+0x720/0x730) or model row blended by the model's scale,
// with y moved by a fraction of the pair's y gap.
// Matching shape (esc200): no model/matrix pointer locals (every m_model / m_pose access is its own
// expression from this, so the game's per-arm scale loads and post-join m_model reload appear), and the
// y offset as one `+=` of a ternary (an if/else on d put v.y in a register before the copy-out).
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
    v.y += wide ? d * 0.4f : d * 0.5f;
    return v;
}

struct SPartBox { CVec4 lo, hi; };      // +0x00, +0x10 corners; 0x20 bytes each, at source +0xEA0

// ---- p357_phys: 0x12BEB0 ----
struct SPartSndSrc { char pad00[0xD]; signed char count; char pad0E[0xBB0 - 0xE]; SPartSlot pts[7]; };   // owner->m_40
struct SPartSndPose { char pad00[0x30]; SPartSlot slot[7]; char pad1F0[0x4B2 - 0x1F0]; unsigned char state[16]; char pad4C2[0xF78 - 0x4C2]; float f78[6]; float f90[12]; float fc0[8]; };

// The boxes are plain 4-aligned slots and the moved-test CVec4 lives in this forceinline helper (calls nothing): with a
// CDebugBox / CVec4 object in 0x12BEB0's own body, LTCG re-homes 0x14ECB0's EBX pos on the stack for the matched
// 0x12AC70/0x12ACC0/0x12AD10 (esc43 rule 2, esc44).
static __forceinline bool PartMoved(const CVec4 *a, const CVec4 *b)
{
    CVec4 d;
    d.v = _mm_sub_ps(a->v, b->v);
    return d.Length() > 0.5f;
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

// FUNCTION: 0x0012beb0 ?Func_12BEB0@CPartDyn@@QAEXMM@Z
// Per-part effect update: starts the sound/effect pair for the parts at +0x184/+0x185 (scaled by
// the blend at +0x178), re-arms the 0xF78 timers of parts that moved, and plays the follow-ups.
void CPartDyn::Func_12BEB0(float a, float b)
{
    char st;    // matching: declared at the top (see the state read below)
    CPartFx *fx = (CPartFx *)this;
    struct { float f[8]; } box0, box1;  // CDebugBox layout, plain alignment (esc44)
    ((CPhysicsDebug *)this)->GetBox(m_184, (CDebugBox *)&box0);
    ((CPhysicsDebug *)this)->GetBox(m_185, (CDebugBox *)&box1);
    if ((m_184 != 0) && (m_184 != 1)) {
        if (m_185 == 0 || m_185 == 1) {
            fx->Func_12AD10(m_185, (1.0f - m_178) * a, (1.0f - m_178) * b);
            float tmp0 = a;
            float tmp1 = (1.0f - m_178);
            fx->Func_12A210(tmp1 * tmp0, (1.0f - m_178) * b, 1);
        }
    } else {
        float bw = b * m_178;
        fx->Func_12A8B0(2, m_184, 0, 1, a * m_178);
        if (bw > 0.0f) {
            if (g_ambientBank) {
                g_trackAudio.Func_14ECB0(&fx->m_matrix->row[3], bw);
            }
        }
        // matching: unsigned idx and the top-level `st` put m_pose in the SIB index of the state read
        // (`mov al,[edi+eax+0x4b2]`, game order); int idx / a local unsigned char st swap them
        unsigned int idx = PartIndexOf4(this);
        st = idx[((SPartSndPose *)m_pose)->state];
        if (st == 0 || st == 1) {
            fx->Func_12A210(a * m_178, b * m_178, 1);
            float r = ((CRandom *)this)->Int();
            r *= g_breakerRandScale;
            if (r < 0.1f)
                ((SPartSndPose *)m_pose)->f90[idx] = ((SPartSndPose *)m_pose)->fc0[idx] + 1.0f;
        }
    }
    {   // matching (tidy1104): this body is the permuter's text with only blocks/braces trimmed; renaming the locals
        // tmp0/tmp1/bw2_0 (with a few parens and braces) made it differ by 16 instructions, restoring them matched
        for (int i = 0; i < ((SPartSndSrc *)((SPartOwner *)m_owner)->m_40)->count; i++) {
            SPartSndPose *pose = (SPartSndPose *)m_pose;
            if (pose->f78[i] < 1.0f) {
                SPartSndSrc *src = (SPartSndSrc *)((SPartOwner *)m_owner)->m_40;
                if (PartMoved(&pose->slot[i].pos, &src->pts[i].pos))
                    pose->f78[i] = 1.0f;
            }
        }
    }
    if (m_184 == 4 || m_184 == 5) {
        float bw = b * m_178;
        fx->Func_12A8B0(6, m_184, 4, 5, a * m_178);
        if (bw > 0.0f) {
            if (g_ambientBank)
                g_trackAudio.Func_14ECB0(&fx->m_matrix->row[3], bw);
        }
        float bw2 = b * m_178;
        fx->Func_12A8B0(5, m_184, 4, 5, a * m_178);
        if (bw2 > 0.0f) {
            const CVec4 *pos = &fx->m_matrix->row[3];
            if (g_ambientBank) {
                if (bw2 > *(float *)((char *)&g_trackAudio + 0x598))
                    g_trackAudio.Func_14D5F0(pos, bw2, false);
                g_trackAudio.Func_14EB00(pos, bw2);
            }
        }
        float bw2_0 = a * m_178;
        float bw3 = b * m_178;
        fx->Func_12A8B0(3, m_184, 4, 5, bw2_0);
        if (bw3 > 0.0f && g_ambientBank)
            if (g_ambientBank)
                g_trackAudio.Func_14ECB0(&fx->m_matrix->row[3], bw2_0);
    } else {
        if (m_185 == 4 || m_185 == 5) {
            float b1 = (1.0f - m_178) * b;
            fx->Func_12A8B0(6, m_185, 4, 5, a * (1.0f - m_178));
            if (b1 > 0.0f) {
                if (g_ambientBank)
                    g_trackAudio.Func_14ECB0(&fx->m_matrix->row[3], b1);
            }
            fx->Func_12AC00(m_185, (1.0f - m_178) * a, (1.0f - m_178) * b);
            float b2 = (1.0f - m_178) * b;
            float a2 = (1.0f - m_178) * a;
            fx->Func_12A8B0(3, m_185, 4, 5, a2);
            if (b2 > 0.0f && g_ambientBank)
                if (g_ambientBank)
                    g_trackAudio.Func_14ECB0(&fx->m_matrix->row[3], a2);
        }
    }
    if (m_184 == 2)
        fx->Func_129D00(0, b * m_178, a * m_178);
    else if (m_184 == 3)
        fx->Func_129D00(1, b * m_178, a * m_178);
}


// FUNCTION: 0x0012c3f0
// Index of the part whose box centre, taken through that part's pose matrix, is nearest to v
// (-1 when the source has no parts). Matching shape (M6): the source pointer is assigned in the loop test
// (`src = m_owner->m_40`, so the body reuses the test's load and `this` stays in EAX with -1 in EDX); the
// box is a pointer local; one CVec4 `p` declared before the loop carries the centre into TransformPoint's
// asm and then the difference (both stores kept: its address is in the asm's pointer home); int result.
int CPartDyn::Func_12C3F0(const CVec4 *v)
{
    CONV_STACK(v);
    int best = -1;
    float bestD = 3.4028235e+38f;
    char *src;
    CVec4 p;
    for (int i = 0; i < *(signed char *)((src = (char *)m_owner->m_40) + 0xC); i++) {
        const SPartBox *box = (const SPartBox *)(src + 0xEA0) + i;
        p = Vec4Add(box->hi, box->lo) * 0.5f;
        CVec4 world = TransformPoint(*(const CMatrix *)((char *)m_pose + 0x180 + i * 0x40), p);
        p = Vec4Sub(world, *v);
        float d = LengthSq(p);
        if (d < bestD) {
            bestD = d;
            best = i;
        }
    }
    return best;
}

static __forceinline CVec4 ProbeEdgePoint(const CVec4 &o, const CVec4 &d, float s, float dy)
{
    CVec4 r = Vec4Add(o, d * s);
    r.y += dy;
    return r;
}

// z of an edge point as a fraction of the anchor segment, whose z extent is dz. Taking dz and dividing here keeps the
// game's division after both edge points (0x130C80 175 -> 164; `inv` before the points divides at once).
static __forceinline float ProbeUnitZ(const SPartAnchorOwner *owner, float z, float dz)
{
    return (z * 0.5f - owner->m_40->b.z) * (1.0f / dz);
}

// a - b built in one expression: the difference stays in the caller's expression tree and VC copies it there
// (`subps xmm0,..; movaps xmm1,xmm0`), which Vec4Sub's named result prevents.
static __forceinline CVec4 SubDirect(const CVec4 &a, const CVec4 &b)
{
    return CVec4(_mm_sub_ps(a.v, b.v));
}

// (m47x) Width of one end of the part for the test below. The equal choice leaves no code; it is there only for the match: it makes the
// load of `b` a value with two uses (regorder.py: six values instead of five in the second length's block, so that length's square,
// key 96, is coloured before the 0.05, key 88, which then takes XMM1 as in the game). A plain copy of `b` is not enough (22).
static __forceinline float EndWidth(const CVec4 &a, const CVec4 &b, const void *used)
{
    CVec4 to;
    to = b;
    return Vec4Sub(a, used ? to : to).Length();
}

// FUNCTION: 0x00130c80 ?Func_130C80@CPartBoxProbe@@QAEXPAUCVec4@@000000000000000PBUSPartMesh@@PBU2@@Z (MATCH; m47x 22 -> 0: EndWidth.
// About 90 older forms of the width test (m4p, m10l, t8x) were 22-582. Older history: i1p
// 80 -> 22:the corner heights through GetY() / SetY() (80 -> 32: the sums keep their written operand order), the dot arguments through
// SubDirect (32 -> 22). Left: the 0.05 of the width tests is loaded into XMM1 before the first length ends, ours into XMM0 after it (37
// comparison helpers and spellings: 22 or worse). Earlier notes: NONMATCHING 80; h8a no change, 154 more climbed forms;h7a no change: 356 climbed forms (sum order, compare direction, cap forms, q order, declarations); h4e no change: a hill climb over the operand / store order of the corner sums reaches only 75, MinF as a pointer / reference form 115, y sums in an array or in the fields 80-336; h2e 175 -> 80: ProbeUnitZ with 1 / dz inside (164), a box local plus m_state re-read for the front height difference (105), front / rear declared and then assigned (84), B0 before A0 (80). Not applied: the permuter reaches 32 with three meaningless aliases that only work together (a second pointer for e2 from the top, one for verts before the corner probes, and the index 3 in a local). Left: o8->y's sum goes into XMM1 (game XMM0) and shifts the pushes, the 0.05 of the width tests is loaded after the first length (game before it, XMM1), load order of *c1 / *c3; neutral: o8 sum order / parentheses / through y4, width test through inline helpers, a named width or 0.05f literal. Superseded notes: w49ai:the first 0x1F7 bytes match row for row; the game keeps dz = a.z - b.z in XMM0 (never written between +2D2 and the divss at +3D8) across V and W and divides just before the z0/z1 products, with the 1.0 load after V's store, while ours divides at once and reuses XMM0 as a temp: that shifts the registers of everything after +2DA (the 56 regalloc rows); w49ai tried: `dz` early + `pz0 = P.z` read right after V + `inv = 1/dz` after W (224, worse than the one-P form 175: the game reads V.z from its stack copy after W, rows +3DC), `o8->y = m_s[3] + y4` (no change: VC normalises the commutative add); esc433: 289 -> 206: A0/B0 are `CVec4 A0; A0.v = c1->v;` (the game copies with movaps; the copy-construct gave four dword moves through EBX, esc401). Convention SAME (this=EDX). Left: the game computes the inv denominator (a.z - b.z) early but the divss after W, and hoists W's v720 load and the 0.5 constant (xmm4/xmm5) above V; ours divides at once. Tried esc433: `o8->y = m_s[3] + y4` (no change), inv after W (213), `dz` early + `inv = 1/dz` after W (207); esc558 206 -> 175: V and W are ONE local P assigned twice with z0 computed between (the game's slot 0x30 holds V, then W, then q: VC packs struct fields per dword, V.z dies just before W.z is stored); tried esc558: `vz = P.z` + inv after W (216), dz early + inv between (226), z0/z1 unscaled then `*= inv` (243), V's dy through m_state (201); left: divss still early (the game's 1.0 load comes after V's store, divss after W), c in EAX (game ECX with a `mov edx,ecx` copy for f264/f164), o6/o4 y-sum operand order)
// Snaps the four corners of a part's box to the collision mesh: copies the box rows out, probes the mesh at
// fixed fractions along the part's axes (types 8, then 7 and 6), then keeps the two edge vectors apart by at
// least 0.2 and pulls the two extra points onto their edges when they fall behind.
void CPartBoxProbe::Func_130C80(CVec4 *o1, CVec4 *o2, CVec4 *o3, CVec4 *o4, CVec4 *e1, CVec4 *e2, CVec4 *e3, CVec4 *e4,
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
    p = Vec4Sub(*o1, m_box->v810 * 0.5f * m_s[0]);
    float y1 = p.GetY();
    p = Vec4Sub(*o5, m_box->v750 * 0.5f * m_s[1]);
    float y2 = p.GetY();
    p = Vec4Sub(*o3, m_box->v850 * 0.5f * m_s[2]);
    float y3 = p.GetY();
    p = Vec4Sub(*o7, m_box->v790 * 0.5f * m_s[3]);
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
    probe->Func_130B40(&g_partProbeAxis[0], mesh, verts, 8, e1);
    probe->Func_130B40(&g_partProbeAxis[1], mesh, verts, 8, e2);
    probe->Func_130B40(&g_partProbeAxis[2], mesh, verts, 8, e3);
    probe->Func_130B40(&g_partProbeAxis[3], mesh, verts, 8, e4);
    float cap = m_box->v7f0.y;
    e1->y = MinF(cap, e1->y);
    e3->y = MinF(cap, e3->y);

    float dz = m_owner->m_40->a.z - m_owner->m_40->b.z;
    SPartBoxState *c = m_state;
    const SPartBoxCorners *box = m_box;
    // front's height difference goes through m_state again: the game copies the pointer to a second register for it
    CVec4 front;
    front = ProbeEdgePoint(box->v7f0, box->v7e0, c->fa7c, (m_state->f264 - m_state->f164) * 0.4f);
    float z0 = ProbeUnitZ(m_owner, front.z, dz);
    CVec4 rear;
    rear = ProbeEdgePoint(box->v730, box->v720, c->fa70, (m_state->f224 - m_state->f0a4) * 0.5f);
    float z1 = ProbeUnitZ(m_owner, rear.z, dz);
    CVec4 q, q2, r, s;
    q.x = 1.0f; q.y = 1.0f; q.z = z0;
    q2.x = 0.0f; q2.y = 1.0f; q2.z = z0;
    r.x = 1.0f; r.y = 1.0f; r.z = z1;
    s.x = 0.0f; s.y = 1.0f; s.z = z1;
    probe->Func_130B40(&q, mesh, verts, 7, c1);
    probe->Func_130B40(&q2, mesh, verts, 7, c2);
    probe->Func_130B40(&r, mesh, verts, 6, c3);
    probe->Func_130B40(&s, mesh, verts, 6, c4);

    if (Vec4Sub(*c1, *c2).Length() < g_k3A69BC || EndWidth(*c3, *c4, verts) < g_k3A69BC) {
        probe->Func_130B40(&q, mesh, verts, 8, c1);
        probe->Func_130B40(&q2, mesh, verts, 8, c2);
        probe->Func_130B40(&r, mesh, verts, 8, c3);
        probe->Func_130B40(&s, mesh, verts, 8, c4);
        float y = m_owner->m_40->a.y;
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
// i7p: probe is the first parameter: the caller 0x12E4D0 completes the hull address before it pushes the probe.
// esc249: the call tail matched with PartBoxFit declared (ref, box, scale) and PartBoxFromVerts (src, box): the
// game sets box (EAX) before ref/src (ECX/EDX), i.e. the box is the later-declared argument (R9); both callees
// keep box=EAX from their bodies. Also needed 0x130C80's this=EDX (no `b = m_box` local there).
// Rebuilds a part's collision hull from fresh vertices: copies them in, recomputes every triangle's plane
// (unit normal, w = -n.v0; (0,0,1) for a degenerate one), lets the probe fit sixteen corner records to
// the mesh (0x130C80), then derives the part box and the twelve-point hull from them (the sixteen records
// are the vertex array the shared global 0x478A48 points at while the box is fitted).
// Xbox: `hull` arrives in ESI (LTCG), two stack dwords, callee-pop.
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
    probe->Func_130C80(&recs[0].pos, &recs[1].pos, &recs[2].pos, &recs[3].pos, &recs[4].pos, &recs[5].pos,
                       &recs[6].pos, &recs[7].pos, &recs[8].pos, &recs[9].pos, &recs[10].pos, &recs[11].pos,
                       &recs[12].pos, &recs[13].pos, &recs[14].pos, &recs[15].pos, (const SPartMesh *)hull, src);
    g_partVerts.verts = recs;
    g_partVerts.mesh = hull;
    PartBoxFit(&g_partVerts, &box, probe->m_s);
    SPartBoxPts *r = PartBoxFromVerts(&g_partVerts, &box);
    BuildHull128180((CPartHull *)&g_partVerts, (const CVec4 *)r);
}

#pragma inline_depth(0)                 // the game calls Normalise, Length, IsNearZero, TransformPoint/Direction, operator*= out of line here
// Scale vectors of the speed step below (.data 0x40AF40 / 0x40AF50; placeholder names).
extern CVec4 g_debrisScaleA;            // 0x0040AF40
extern CVec4 g_debrisScaleB;            // 0x0040AF50

// FUNCTION: 0x0012fa40 ?SpawnDebrisPiece@@YGXPAUCCarDamageView@@HPAXPAUCCarView@@PAUCCarDef@@_KHHPBUCVec4@@5M_N@Z (h1e 35 -> MATCH: the owner id is ONE 64-bit store after the car store, `*(CgsID *)fx->m_008 = owner`; two dword stores took the car's load early. History: f42j: `bool one2` in every declaration (37 -> 35); f42g: the last parameter is a bool in the game (`mov al,[ebp+0x30]; test al,al`; the 10 declarations in 5 TUs say int): testing it as `(char)one2` here scores 35 in the harness; not in, the type should change in all declarations together (the relink could not judge it: recompiling this TU into the f42 snapshot loses 0x12F9B0 with or without the change, relinks f42g_r1 / f42g_r2). The NormaliseLook stand-in is now the real 0xAB-byte body (ptrescape ESCAPES-OURS): neutral; for the car store no change or worse: an int-pointer slot 36, a block-scoped car local 35, AssignRef on m_01c 64, on m_17c 157, on both 201. Before: 58; f16a, no change:the whole diff hangs on the car copy: ours emits `mov eax,[car]; mov [esi+0x1c],eax` right after the +0xC store, while EAX is free; the game first loads the switch value (+0x38) into EAX, so the copy waits for EDX (after the +0x3C store) and every later EAX/ECX/EDX temp is one step on. Same code from: m_01c stored before m_17c, a `sizeClass = fx->m_038` local read before the stores. w9d 138 -> 58: (1) behaviour fix: `if (one != 2)` (was `c != 2`; the game's edi holds `one` there since 0x12FBBF and c is dead after the size-class test): 138 -> 125; (2) the height reads through the `def` parameter (`((const SCarDefinition *)def)->model`, the game's EBX = def until the height test), not fx->def: ours no longer parks def in ECX at entry, so c arrives in ECX and the entry convention is the game's regs[eax ecx] ret 0x2c (conv SAME): 125 -> 58; left: the car store loads `[ebp+0xc]` before the two/one stores (game after), the TransformPoint/Direction argument leas use ECX/EDX where the game uses EAX/ECX, one stack slot (+0x10 vs +0x14); a parameter reorder (esc224) leaves both register params on the stack, tried); esc231: height reads anchorA.z/anchorB.z (+0xE88/+0xE98, fieldcheck; was .y), 307 -> 305; esc224 order (ten stack params, then c, damage) puts damage on the stack too (no gain), reverted. Earlier: body flow matches; the game keeps c in ECX (copied to EDI at entry, ret 0x2c, fx=ESI, def=EBX, dist at [ebp+0x2c]) while ours puts c on the stack (ret 0x30) and preloads `one` into EDI, shifting every later offset and the ESI/EBX homes; tried: def stack pin, all ten tail params CONV_STACK. esc433: all three game sites pass ecx = 0xc (0x12de9, 0x12ec9, 0x1110e2); a second driver call site (12 again) and CONV_STACK_ASM(def) on top of CONV_STACK: no change (c stays at [ebp+8]; ours caches `one` in EDI at entry where the game loads it at 0x12fbbf, so no callee-saved home is left for c); esc450 305 -> 138: `d.v = dir->v` (operator= was a call under depth(0)), `if (0.0f >= dist) return`, switch case 1 as its own arm (the game's dec/je chain), the matrix copied row by row through a `src` pointer (4 movaps, was rep movsd), the scale push as if/else (the game's je/push/jmp/push), `if (1.0f >= fx->m_024)`; left: the convention (c=ECX->EDI) and the stores that follow from it)
// Starts one flying debris piece in the part-effects slot `block`: binds it to the car's damage block,
// definition and model, normalises the launch direction (flattened when it is mostly vertical and the
// piece is close), picks the size class (3 for part types 6..10, else 1 for tall models, with a few
// special car ids), scales the speed by the class, takes the part matrix and the world position and
// direction, copies the per-part values, then fast-tracks it (airborne) or finds the nearest parts and
// splits part of the speed off as a hit (AddHit) before updating (0x12E4D0).
void __stdcall SpawnDebrisPiece(CCarDamageView *damage, int c, void *block, CCarView *car, CCarDef *def,
                                CgsID owner, int two, int one, const CVec4 *pos, const CVec4 *dir,
                                float dist, bool one2)
{
    CONV_STACK(block); CONV_STACK(car); CONV_STACK(def); CONV_STACK(owner); CONV_STACK(two);
    // g17: no pin on `dir`. A pin on a pointer parameter (CONV_STACK or CONV_STACK_ASM) makes every caller treat
    // the pointee as escaped: Func_1270D0 0x1270D0 then gave its `d` a slot of its own (frame 0x4C for the
    // game's 0x3C) in the whole-program link. The game's body only reads *dir; `pos` does escape there.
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
    if (0.0f >= dist)                   // esc450: the game's `comiss 0,dist; jae` (esc449)
        return;
    if (fx->m_046 && one == 2)
        return;
    CVec4 d;
    d.v = dir->v;                       // esc450: movaps in the game; `d = *dir` called operator= under depth(0)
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
    float height = dd->model->anchorA.z - dd->model->anchorB.z;   // esc231: +0xE88/+0xE98 (was .y); w9d: through the `def` param (the game's EBX)
    if (c >= 6 && c <= 10) {
        fx->m_038 = 3;
    } else {
        if (height > 5.5f)
            fx->m_038 = 1;
        else
            fx->m_038 = 0;
        if (owner == 0x7704283867D5A000ULL || owner == 0x7704283867FCB000ULL || owner == 0x770428386823C000ULL ||
            owner == 0x7704283866EE2E00ULL || owner == 0x790798FBA1422A00ULL)
            fx->m_038 = 1;
        else if (owner == 0x77042838671E0800ULL)
            fx->m_038 = 2;
    }
    fx->m_03c = two;
    fx->m_040 = one;
    fx->m_17c = dist;
    fx->m_01c = (int)car;
    fx->m_owner = owner;                // h1e: one 64-bit store here (two dword stores: 35; elsewhere in the run: 6-38)
    *(int *)((char *)fx + 0x188) = 0;
    switch (fx->m_038) {
    case 0:
        fx->m_17c = dist * 0.0003125f;
        break;
    case 2:
        fx->m_17c = dist * 0.000208333338f;   // 1/4800 (0x395A740E at 0x3B1E74; esc208: was 0.00020833333f)
        break;
    case 1:                             // esc450: own arm (the game's test/dec/je/dec/je chain)
        fx->m_17c = dist * 0.00015625f;
        break;
    default:
        fx->m_17c = dist * 0.00015625f;
        break;
    }
    if (fx->m_046)
        fx->m_17c = fx->m_17c * 1.5f;
    CMatrix mat;                        // esc450: four movaps row copies (an aggregate copy is rep movsd)
    const CMatrix *src = &fx->def->m;
    mat.row[0].v = src->row[0].v;
    mat.row[1].v = src->row[1].v;
    mat.row[2].v = src->row[2].v;
    mat.row[3].v = src->row[3].v;
    NormaliseLook(&mat);
    *(CVec4 *)&fx->m_140 = TransformPoint(mat, *pos);
    *(CVec4 *)fx->m_150 = TransformDirection(mat, d);
    for (int i = 0; i < fx->def->model->numParts; i++)
        fx->m_160[i] = fx->damage->partF90[i];
    if (fx->m_17c > 5.0f)
        dyn->Func_12C670(fx->m_17c);
    CVec4 *v = (CVec4 *)fx->m_150;
    if (dyn->Func_12E450()) {
        fx->m_17c = fx->m_024 * fx->m_17c;
    } else {
        float t = fx->m_17c;
        v->v = _mm_mul_ps(v->v, _mm_load1_ps(&t));
        if (fx->m_046)
            *v *= g_debrisScaleB;
        else
            *v *= g_debrisScaleA;
        if (one != 2) {                 // w9d: the game compares the `one` stack param here (edi = [ebp+0x20] since 0x12FBBF), not the type
            fx->m_17c = v->Length() * fx->m_024;
            fx->m_150[1] = fx->m_150[1] / fx->m_024;
        }
        if (fx->m_17c < 1.52587891e-05f)
            return;
        if (IsNearZero(*v))
            return;
        v->Normalise();
        if (*(int *)((char *)fx->model + 0xAC0)) {
            ((CPartFx *)fx)->NearestParts(&fx->m_140, (char *)&fx->pairA, (char *)&fx->pairB, &fx->m_178);
            dyn->Func_12F8E0(fx->pairA);
            dyn->Func_12F8E0(fx->pairB);
        }
    }
    if (1.0f >= fx->m_024)
        fx->m_024 = 3.0f;
    fx->m_17c = fx->m_17c * 0.0125f;
    // BEHAVIOUR FIX (agent 22, 2026-11-25): this local was named `cl`, which inline asm reads as the register CL
    // (number 1): `movss cl, xmm0` assembled as `movss xmm1, xmm0` and the clamped value never reached the
    // variable, so m_17c / m_180 got a stale stack slot (0 on the PC) and every hit through here did no damage.
    float clamped;
#if defined(_M_IX86)
    // HAND-ASM: ClampF (core/maths.h) expanded because inline_depth(0) keeps the helper out of line
    // (w61c: the _mm_min_ss / _mm_max_ss intrinsic form scores 58 -> 154; w62a: a __forceinline ClampF wrapper 58 -> 158).
    {
        float hi = 1.0f, lo = 0.0f, x = fx->m_17c;
        __asm movss xmm0, x
        __asm maxss xmm0, lo
        __asm minss xmm0, hi
        __asm movss clamped, xmm0
    }
#else
    clamped = fx->m_17c < 0.0f ? 0.0f : (fx->m_17c > 1.0f ? 1.0f : fx->m_17c);
#endif
    fx->m_17c = clamped;
    fx->m_180 = clamped;
    if (!one2) {                        // f42g: the game tests the byte (`mov al,[ebp+0x30]; test al,al`): a bool parameter, see the note
        float lim = g_frameTime * g_k3A7950;
        if (clamped > lim) {
            AddHit(fx->m_150, dyn, &fx->m_140, clamped - lim);
            fx->m_17c = lim;
        }
    }
    RunHitStep(dyn);
}
#pragma inline_depth()

// FUNCTION: 0x00131780
void PartProbeExtents(const SPartMesh *mesh, CPartProbe *probe, float *out)
{
    CVec4 a, b, c, d, e, f, g, h;
    const SPartMeshVerts *m = (const SPartMeshVerts *)mesh;
    probe->Func_130B40(&g_partProbeT[0], mesh, m->verts, 8, &a);
    probe->Func_130B40(&g_partProbeT[1], mesh, m->verts, 8, &b);
    probe->Func_130B40(&g_partProbeT[2], mesh, m->verts, 8, &c);
    probe->Func_130B40(&g_partProbeT[3], mesh, m->verts, 8, &d);
    probe->Func_130B40(&g_partProbeT[4], mesh, m->verts, 8, &e);
    probe->Func_130B40(&g_partProbeT[5], mesh, m->verts, 8, &f);
    probe->Func_130B40(&g_partProbeTZero, mesh, m->verts, 8, &g);
    probe->Func_130B40(&g_partProbeT[6], mesh, m->verts, 8, &h);
    out[0] = b.y - a.y;
    out[1] = f.y - e.y;
    out[2] = d.y - c.y;
    out[3] = h.y - g.y;
    for (int i = 0; i < 4; i++)
        out[i] = MaxF(out[0], g_k3A69BC);
}

// ---- p357_phys: 0x12C860 ----
extern SVec4Init g_partAngleAxis0Data;  // 0x0040AF60
#define g_partAngleAxis0 ((CVec4 &)g_partAngleAxis0Data)
extern SVec4Init g_partAngleAxisData;  // 0x0040AF70
#define g_partAngleAxis ((CVec4 &)g_partAngleAxisData)
extern SVec4Init g_partAngleAxis2Data;  // 0x0040AF80
#define g_partAngleAxis2 ((CVec4 &)g_partAngleAxis2Data)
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
// other kinds). The game reaches the shared tail with a goto: early returns of an inlined helper.
static __forceinline float PartTimeScale(CPartDyn *dyn)
{
    // f32a: the car pointer is the member re-read at each use (the game keeps its second `test eax,eax; je` after
    // the kind test: a named local lets VC thread it away), and the model id is one 64-bit compare per value.
#define PART_CAR (*(SPartCarRef **)((char *)dyn + 0x1C))
    if (PART_CAR && (PART_CAR->kind == 1 || PART_CAR->kind == 2 || PART_CAR->kind == 3) &&
        *(char *)(*(char **)((char *)PART_CAR + 0x13F4) + 0x15D6))
        return 0.5f;
    if (PART_CAR) {
        unsigned __int64 id = *(unsigned __int64 *)((char *)dyn + 8);
        if (id == 0x790798FBA1192600ui64 || id == 0x790798FBA11A2000ui64)
            return 0.0f;
    }
    if (!g_game.IsShowingReplay() || !PART_CAR)
        return 1.0f;
    char c = PART_CAR->kind;
#undef PART_CAR
    if (c == 1 || c == 2 || c == 3)
        return 1.0f;
    return 0.3f;
}

// m4p (4): accessor helpers, index-first spellings and volatile reads, 19 forms, 4-47.
// m12l (4): 24 forms: a hand-stepped offset 109-202, a second counter 4-5, a self store 5-9, one reference per read 4-7.
// m10l (4): the counter through the reference in other accesses 4-9, copied out with memcpy 5-10; 13 forms.
// FUNCTION: 0x0012c860 ?Func_12C860@CPartDyn@@QAEXXZ (MATCH, t1x 4 -> 0: the order of base and index follows the number of
// symbols in front of the loop (core/deadlocals.h; 192 to 320 dead locals all give 0, 0 give 10), so the plain statements are right: a `for` over
// the owner's list, no named list pointer, no `const int &n`. Superseded notes: m2p 10 -> 4: `const int &n = i` as the index of the wear store in BOTH arms that
// write it (either arm alone: no change). Left: the four offsets read once per pass (0xFD8, 0xFA8, the model id, the kind byte) still come out [offset + pointer];
// 57 forms: the reference on those reads (4-6) or on the first compare (9-14), typed arrays, equal-arm ternaries (4-326). Before: 10; f39f 34 -> 10: all 24 stack-slot rows gone with GetBoxFrom's Split min / max blocks each in its own scope with its own `pb = out; pa = &out->max` (pb first); the function-scope o1 / o2 + reassigned pa crossed the two pointer homes AND swapped the loop's matrix-offset / sign slots (+0x14 / +0x1C); other forms: one o and one pa assigned once = the game's slots but no re-store before the max block (38), one o assigned twice 61, `mov edi, out` directly 111-135, scoped pa-then-pb 22, min / max as inline helpers (collisionhull.h's Vec4Min / Vec4Max, or TU-local ones taking pointers, six identifier sets) 118: pointer and loop slots right but `pos = anchor` is merged away and +0x20 / +0x30 swap; the same scoped blocks outside `if (Split)` also 118. Left: the 10 `[ecx+esi-0x48]` rows below. f32a 443 -> 34,insns 405 of 405: (i) every pose access re-reads m_pose (POSE_F / POSE_STATE; no `char *pose` + float pointers): the game's reload of [this+0x14] per block, its re-read of the wear value at each compare and the +0xFD8 induction offset (443 -> 378); (ii) PartTimeScale re-reads the car member at each use (the game's second `test eax,eax; je` survives) and compares the model id as one unsigned __int64 (378 -> 307); (iii) the model search is a plain `for` with a found index, `idx = -1` before it and `idx >= 0` after (307 -> 172); (iv) PartSign(..) sits inside Func_129640's argument, no `float s` local: the game's 0xB4 frame (172 -> 34). Left, 34: 10 rows `[ecx+esi-0x48]` (game: pose pointer, offset) vs `[esi+ecx-0x48]`, NOT 0x123000's answer (r1: a source `off` inside the guard is 145-197 here, the other `K + i * 4` users get their own temps and the single-use load comes out pointer first; the game's offset is compiler-made). r1 reproduced the game's exact pattern in a toy only as the THIRD of three loops with this body in one function: the order of a compiler-made offset against a pointer follows the optimiser's history of earlier strength-reduced loops, not the statement (docs/research/batches/r1.md, build/agent_r1/lab8.cpp R5); the game also has `[edi+ecx+0xadc]` (i, load) where ours has (load, i), six spellings of the kind read: same; 24 slot rows: the matrix offset's stack home is +0x14 in the game and +0x1C in ours, the sign temporary the reverse, and the two Split pointer slots +0x14/+0x18 are crossed (PartSign as a pointer cast / copy: same 34; `unsigned u` result: 106). Earlier, w43d 1017 -> 443: (1) `this` was on the stack in ours: its caller Func_12E4D0 is an aligned body, so the call goes through a `static __forceinline MarkParts(this)` wrapper (esc105): this=EAX copied to EBX as the game; (2) the final box block is parts 0 and 1's GetBox expanded as in 0x12EBA0 (`GetBoxFrom<true>(dbg, k, anchors[g_partSlotTable[k]].b, &bk)`, the game's inlined CVec4 model-anchor maths and the Split min/max asm: the draft's hand-written loop was 117 instructions short), ratios read the pose value at each use; (3) f = PartTimeScale helper (early returns = the game's goto), the loop as `if (a > b) *f90 = 1000 else { if (v > fc0) {state 0/1 -> wear} else if (v > fa8 && state == 0) {..} }` (the game's arm order and branch directions), the axis pick as `switch (kind) {0, 1, default}`; left: (a) the game keeps a redundant `test eax,eax; je` of the car pointer after the kind test and lays the `lo == 0xA11A2000` arm inline (ours drops the test and moves the arm to the loop head: tried `car && ..` / `if (car)` forms, same); (b) the loop's induction pointer is &pose->fd8[i] (esi = 0xFD8) in the game, &f90[i] (0xF90) in ours whatever the first-read order (fd8 first, `lim = fd8 * f` first, swapped compare: no change), which moves the loop's register homes (i in EDI/ECX, pose in ECX/ESI) and 53 slot rows; earlier: re-enabled esc44 (no MATCH lost); first-draft translation of the Ghidra flow, compiles but not diffed beyond the call set-ups; real extent is 0x12c860-0x12cee6 (the start list false-cuts it at 0x12cdc0); known: the final box block uses the leaked loop index i (state[count]) as in the game; tried: one compile)
// Per-part wear/flip update: advances each part's timer from its blend factor (by car kind), rotates
// parts that pass their thresholds, and marks the 0xF90 slot when the tracked part leaves its box.
void CPartDyn::Func_12C860()
{
    float f = PartTimeScale(this);
    // t1x: only for the match, no code (4 x 64; 3 and 5 match too): the original had about 750 more symbols in front of the loop.
    DEAD_LOCALS_64();
    DEAD_LOCALS_64();
    DEAD_LOCALS_64();
    DEAD_LOCALS_64();
    int i = 0;
    {
        {
            for (; i < ((SPartKindSrc *)((SPartOwner *)m_owner)->m_40)->count; i++) {
                // f32a: every access goes through m_pose again (the game reloads [this+0x14] per block and re-reads
                // the wear value at each compare); a `char *pose` local with four float pointers kept one pointer for
                // the whole iteration and made +0xF90 the induction offset (the game's is +0xFD8).
#define POSE_F(k) (*(float *)((char *)m_pose + (k) + i * 4))
#define POSE_STATE (*(unsigned char *)((char *)m_pose + 0x4B2 + i))
                if (POSE_F(0xF90) - m_160[i] > POSE_F(0xFD8) * f) {
                    POSE_F(0xF90) = 1000.0f;
                } else {
                    if (POSE_F(0xF90) > POSE_F(0xFC0)) {
                        unsigned char st = POSE_STATE;
                        if (st == 0 || st == 1)
                            POSE_F(0xF90) = POSE_F(0xFC0) + 1.0f;
                    } else if (POSE_F(0xF90) > POSE_F(0xFA8) && POSE_STATE == 0) {
                        if (((SPartKindSrc *)((SPartOwner *)m_owner)->m_40)->ids[i] == 4 && ((CRandom *)this)->Float() < 0.5f) {
                            POSE_F(0xF90) = POSE_F(0xFC0) + 1.0f;
                        } else {
                            POSE_STATE = 1;
                            unsigned char kind = *((unsigned char *)((SPartOwner *)m_owner)->m_40 + 0xADC + i);
                            CVec4 axis;
                            switch (kind) {
                            case 0: axis = g_partAngleAxis0; break;
                            case 1: axis = g_partAngleAxis; break;
                            default: axis = g_partAngleAxis2; break;
                            }
                            // f32a: the sign helper inside the argument (a named `float s` took its own slot and a
                            // 16-byte bigger frame; the game signs the value in the union's slot and multiplies).
                            *(CMatrix *)((char *)m_pose + 0x180 + i * 0x40) =
                                Func_129640((const CMatrix *)((char *)m_pose + 0x180 + i * 0x40),
                                            PartSign(*(float *)((char *)((SPartOwner *)m_owner)->m_40 + 0xAFC + i * 4)) * -5.0f,
                                            &axis, 0);
                        }
                    }
                }
            }
#undef POSE_STATE
#undef POSE_F
        }
    }
    SPartModel *model = (SPartModel *)m_model;
    // f32a: a plain search with a found index (-1 = none); the game threads the not-found exit to its own epilogue
    // and keeps `test idx; jl` on the found path. The draft's while-with-returns form lost 130 points.
    int idx = -1;
    for (int k = 0; k < model->count; k++) {
        if (model->ids[k] == 4) {
            idx = k;
            break;
        }
    }
    char *pose = (char *)m_pose;
    if (idx >= 0 &&*(unsigned char *)(pose + 0x4B2 + i) == 0) {
        // Parts 0 and 1's GetBox (0x128D40) expanded as in 0x12EBA0; GetBox leaves the lane minima in .max and
        // the maxima in .min.
        CDebugBox b0, b1;
        CPhysicsDebug *dbg = (CPhysicsDebug *)this;
        { CVec4 r = ((SCarPartModel *)m_model)->anchors[g_partSlotTable[0]].b; GetBoxFrom<true>(dbg, 0, r, &b0); }
        { CVec4 r = ((SCarPartModel *)m_model)->anchors[g_partSlotTable[1]].b; GetBoxFrom<true>(dbg, 1, r, &b1); }
        float fr1 = 0.0f, fr2 = 0.0f;
        if (b0.min.y - b0.max.y > 0.0f)
            fr1 = (*(float *)((char *)m_pose + 0x734 + idx * 0x40) - b0.max.y) / (b0.min.y - b0.max.y);
        if (b1.min.y - b1.max.y > 0.0f)
            fr2 = (*(float *)((char *)m_pose + 0x734 + idx * 0x40) - b1.max.y) / (b1.min.y - b1.max.y);
        if (fr1 > 0.3f || fr2 > 0.3f) {
            float *f90 = (float *)((char *)m_pose + 0xF90) + i;
            *f90 = *((float *)((char *)m_pose + 0xFC0) + i) + 1.0f;
        }
    }
}


// FUNCTION: 0x0012d460
// w1b MATCH (26 -> 0): a named row pointer `CVec4 *tmp0 = m_pose->mats[0x1F].row` used ONLY for the first
// origin read (`d.x - tmp0[3].x`; the later reads stay m_pose->mats[0x1F]...) gives the game's m_pose-in-EAX
// early and the late `mov edi,eax` copy; `unsigned int a` plus `wide = ..; b = ..` stored in that order in
// case 0 give the case-arm moves, the result is returned through `diff` (the permuter, 12d460 best 10, found
// the pointer and the case order; the pointer's use site was found by hand: using it for the later reads, or
// for both, scores 10 / 34). Earlier: esc314 37 -> 26 (reference args to Vec4Sub), esc182 (PartAnchor(...) * 0.5f read
// through EAX), esc200 (no `pose` local), tried: pose local before `s = d * t`, a CMatrix & to mats[0x1F], an origin-x local.
// The point of the part chain's edge (a, b) nearest to the model's reference point (ent[3]),
// with x blended by the pose's length scale, then moved by the end anchor: (p - pose origin) + anchor / 2.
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
    CVec4 half = PartAnchor(wide, false) * 0.5f;
    diff.v = _mm_add_ps(_mm_sub_ps(d.v, (*(m_pose->mats[0x1F].row + 3)).v), half.v);
    return diff;
}

// FUNCTION: 0x001293d0 ?Func_1293D0@@YGXHPAUCPartFx@@PBUCVec4@@@Z
// esc294: matched once the harness's LookBasis stand-in got the real body (the old stand-in was homed
// up=EAX, dir=ECX, the game dir=EAX), then origin read before up. esc232: LookBasis through the
// forwarding LookBasisCall (slot in EBX, frame = game).
// Re-aims part `part`'s pose matrix (mats[0x1C + part]) so its row 2 points from the part's origin
// (row 3) at v, keeping the up row (row 1) and the original row lengths.
void __stdcall Func_1293D0(int part, CPartFx *fx, const CVec4 *v)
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
    *(CVec4 *)((char *)fx->m_pose + o1 + 0x710) *= len1;
    *(CVec4 *)((char *)fx->m_pose + o1 + 0x720) *= len2;
}

// ---- p405_phys: 0x12FEE0, 0x1318F0 ----
// x87 step of the effects' random generator (the state is the first two dwords of the object).
static __forceinline float PartFxRand(SCarPartFx *fx)
{
    // m10l: the new seed is copied out with memcpy: VC does not know that it equals rng->a, so the sum goes into b's
    // register (`add ecx,eax`) and the conversion reads the field (`fild [ebx]`), as in the game (0x12D7AF, 0x12D801).
    CRandom *rng = (CRandom *)fx;
    rng->a = (rng->a << 16) + ((rng->a >> 16) + rng->b);
    int s;
    memcpy(&s, &rng->a, sizeof(s));
    rng->b += s;
    return (float)(unsigned)rng->a * g_breakerRandScale;
}
static __forceinline void PartSetIdentity(CMatrix *m)
{
    m->row[0].v = g_vecX.v;
    m->row[1].v = g_vecY.v;
    m->row[2].v = g_vecZ.v;
    m->row[3].v = g_vecOrigin.v;
}

// m4p (6): slot reference 278, equal arms 6-447, byte offsets 6-156, `const int &` index 6; 21 forms.
// m9l (6 unchanged, 14 forms): equal arms in the partBase loop on def / fx 6, on damage 75, on i 423-440; the source named 6-89.
// m12l (6): 8 forms: hand-stepped offsets or a walked destination 127-164, the source from a pointer difference 6.
// m10l (6 unchanged, 11 forms): index, model or damage pointer copied out with memcpy, CopyMatrixRows: the same code.
// FUNCTION: 0x0012fee0 (MATCH m39x 6 -> 0, computed from t1x's key: the second loop's model is a named local, the symbols behind it move by
// about 500 numbers, so `model` sorts in front of the third loop's two temporaries. History: f5a 22 -> 6:the four hits[i].dirTime stores through AssignRef (esc631: the inline's dead result tuple is still there when the block is scheduled) put `pop edi` / `pop esi` among the last hit's stores as in the game; on dirTime.w alone 14, on all seven or on pos only 15, CVec4 operator= for m_140 / m_150 22. Left, 6 register rows in the partBase copy of the third loop: the source address is model + (0xB60 - damage) + dst; the game adds the first two into ECX (model) and indexes with dst, ours adds delta + dst into EDI and indexes with model (the second loop's inputs() copy has ours' shape in the game too). 28 forms of the copy all 6: src / dst / both through pointer or reference locals, `*(partBase + i)`, row-by-row copies, a model local declared in the loop / at the top / assigned in the condition, the shared or an unsigned loop counter, (model + i * 64) + 0xD00. f6a, 17 more forms, all 6 with the same code (VC canonicalises the address before strength reduction, so the copy statement is not the lever): partBase as bodyRest[6 + i] / body[6 + i] on either or both sides, `*(i + partBase)`, a cast base `((const CMatrix *)((char *)model + 0xD00))[i]`, the same through `unsigned` arithmetic, the source from the destination's byte offset, a `const SCarPartModel *pm` local, __forceinline / inline copy helpers taking (def, i, out), (out&, def, i), (out, model, i), (model, out, i), (def, i, damage), base and element accessors; testing `def->model->partBase` instead of the model 30, row copies through a base pointer read before the test 123. The game's sum is (model + delta) + dst where ours is (delta + dst) + model; both sides are otherwise the same instructions, so what is left is the operand order VC gives the three addends. f14, 19 access-path forms (the lever that matched 0x19D100 / 0x1CCED0 / 0x6FDA0), none better: def or damage through the raw parameters in the third loop (damage 6, def 67: the model load is no longer shared with the loop test), block-scope `dmg` / `d` copies 6, a pointer to def->model 6, one function-scope `model` / `dstm` / `srcm` local assigned in the second and third loops or in one of them 6, the second loop through the raw parameters 67 / 6. Earlier, esc571 77 -> 22:the two wheel-timer float stores through named `float *` locals (esc569's punned-store form; one alone or the m_1010 store that way: 77); left: the tail's three pops are interleaved with the CVec4-row zero stores in the game (pop edi/esi early, ebx last) where ours pops after them, and the 64-byte copy loop's base register (ecx vs edi). Before: all stores, loops and constants agree in order; register homes differ: the game keeps damage in EBX and def in ESI (reloaded after the first loop) with zero in ECX/EDI per region, ours homes def in EDI and damage in EDX/ESI and one zero in EBX; the inner pair loop is rolled only with a char counter; tried: CONV_STACK pins, char j, separate-statement constants, local declaration order, k-loop form)
// w49f: a function-scope counter `int i` for the first three loops as well (f35a lever) scores 27: not kept. What the 6
// rows are: in the third loop the game's model pointer is the value the loop condition loaded (ECX, live-in at the
// head, CSE'd with the `if (def->model)` test) and the source address is ((model + delta) + dst); the second loop
// (count 8, no condition load: model loaded fresh into EDI) is (delta + dst) + model in the game as in ours. So the
// three-addend order may follow where the model value comes from (hypothesis: ours has the same live-in ECX model
// and still adds delta + dst first), not the copy statement.
// f37c (6, unchanged): values held in one-element arrays (the form that keeps a value out of the expression tree in
// 0x3A840) do not move the sum either: the model pointer, the source base `def->model->partBase`, the source
// element's address and the destination's address each give the same code. A by-value CMatrix local for the row
// 231; the model held in an array assigned in the loop condition 145.
// Resets the part-effects object and the damage state it belongs to: random per-part wobble factors,
// identity pose matrices, the model's rest matrices copied into the damage block, all timers and flags cleared.
void CPartEffects::Func_12FEE0(CCarDef *def_, CCarDamage *damage_)
{
    CONV_STACK(def_); CONV_STACK(damage_);
    SCarPartFx *fx = (SCarPartFx *)this;
    SCarDamage *damage = (SCarDamage *)damage_;
    SCarDefinition *def = (SCarDefinition *)def_;
    CRandom *rng = (CRandom *)fx;
    fx->m_045 = 0;
    fx->m_046 = 0;
    fx->m_024 = 1.0f;
    fx->m_18c = 0;
    for (int i = 0; i < def->model->numParts; i++) {
        float r;
        r = ((float)rng->Int() * g_breakerRandScale + 1.0f) * 0.5f;
        damage->partFA8[i] = r * 0.1f;
        r = ((float)rng->Int() * g_breakerRandScale + 1.0f) * 0.5f;
        damage->partFC0[i] = r * 0.17f;
        damage->partFD8[i] = ((float)rng->Int() * g_breakerRandScale * 0.3f + 0.7f) * 0.2f;
    }
    for (int i = 0; i < 8; i++) {
        PartSetIdentity(&damage->partResult[i]);
        const SCarPartModel *model = def->model;    // m39x: a name of its own (a low symbol number): added last here, first in the next loop
        if (model)
            damage->partInput[i] = model->inputs()[i];
    }
#if defined(_M_IX86) && defined(_MSC_VER) && _MSC_VER < 1400
    // m39x: only for the match. About 170 dead locals (160 to 176 give 0, 144 give 3, 184 give 2) shift the symbol numbers behind
    // this point, so the copy below adds (model + delta) + dst as at 0x130230. A fitted number: see core/deadlocals.h.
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
                damage->pairData[i * 2 + j] = def->model->m_a90[i * 2 + j];
            }
        }
    }
    int i;
    for (i = 0; i < 6; i++)
        if (def->model)
            damage->body[i] = def->model->bodyRest[i];
    damage->m_101b = 0;
    for (i = 0; i < def->model->numParts; i++)
        damage->partFlags[i] = 0;
    damage->level = 0;
    *(float *)&damage->m_1010 = 0.0f;
    damage->pending = 0;
    damage->pointMask = 0;
    for (i = 0; i < 6; i++) {
        damage->wheelState[i] = 0;
        float *timer2 = (float *)&damage->wheelTimer2[i];
        *timer2 = 0.0f;
        float *timer = (float *)&damage->wheelTimer[i];
        *timer = 0.0f;
    }
    for (i = 0; i < def->model->numParts; i++) {
        damage->partState[i] = 0;
        damage->partF90[i] = 0.0f;
    }
    fx->m_01c = 0;
    fx->m_owner = 0;
    fx->def = 0;
    fx->damage = 0;
    fx->model = 0;
    fx->m_038 = 0;
    fx->m_044 = 0;
    fx->m_070 = 0.0f;
    fx->m_03c = 8;
    fx->m_040 = 4;
    fx->m_045 = 0;
    for (i = 0; i < 6; i++)
        fx->m_160[i] = 0.0f;
    fx->m_178 = 0.0f;
    fx->pairA = 4;
    fx->pairB = 4;
    fx->m_17c = 0.0f;
    fx->m_180 = 0.0f;
    fx->m_140.v = _mm_setzero_ps();
    ((CVec4 *)fx->m_150)->v = _mm_setzero_ps();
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

// The part matrices come back through a plain 4-byte-aligned slot (RwMatrix layout, not the forced-alignment CMatrix)
// and the anchor row is copied in an inline helper: a forced-alignment object in this function's own body would
// re-home the EBX `out` parameter of PartProbeExtents (0x131780) and ModelPartMatrix (0x128680) to the stack (esc43).
struct SPartMatrixSlot { float m[4][4]; };
// The row is passed by reference (esc249): the reference forms &row[3] in EAX, which leaves the game's dead
// `add eax,0x30` after the movaps load (a `const CMatrix *` parameter reading m->row[3] did not).
static inline void CopyAnchorRow(CVec4 *dst, const CVec4 &row) { *dst = row; }

// FUNCTION: 0x001318f0 ?Func_1318F0@SCarPartFx@@
// esc560: 6 -> MATCH: PartProbeExtents declared (mesh, probe, out) instead of (out, probe, mesh). Arguments are
// evaluated right to left, so `out`'s lea now comes first and the scheduler hoists the mesh load above it (the
// game's load / lea / add); PartProbeExtents 0x131780 keeps its registers and MATCH.
// History (score 6 (esc323): only `lea ebx,[edi+0x28]` scheduled between the mesh load and its `add esi,0x1060` in the game; tried: mesh via inline helper, via a model local, an int* index, a 0x1060 member overlay, &m_028[0], an `ext` local, out as probe+0x28: all 6; class: esc281 load-use "ready" tie, skip; esc232 (by-value `CMatrix ModelPartMatrix(int)` tried 3 ways, all reverted): through a `return fx->ModelPartMatrix(part)` forwarder ModelPartMatrix keeps EBX and its MATCH but the rows are read from the slot ([esp+0x40]) and the two temporaries share one slot (24); `CVec4 f() { return ModelPartMatrix(part).row[3]; }` helper: EAX read + EBX, but PartProbeExtents 0x131780 loses MATCH (94); the same returning __m128: 33, PartProbeExtents lost; direct `*dst = ModelPartMatrix(part).row[3]` in a forceinline helper: slot pushed (44). The game keeps a dead `add eax,0x30` after each row[3] load from ModelPartMatrix and puts `lea ebx,[edi+0x28]` before `add esi,0x1060`; tried: a pointer-to-row copy helper (61); suspect: how ModelPartMatrix's row is addressed; best score 14)
// older: best score 14: our body = game except the game's dead `add eax,0x30` after each ModelPartMatrix row[3] load and `lea ebx,[edi+0x28]` scheduled before `add esi,0x1060`; tried: pointer-to-row copy helper, worse 61; suspect: the row copy was a CVec4 member operator returning a pointer/ref in the original; note tryfn's --show text for this VA prints Func_129640's diff, read --dump instead. Older note esc43: enabled; PartProbeExtents 0x131780 keeps EBX `out` and its MATCH, zero now in EAX as in the game; left: ModelPartMatrix 0x128680 still takes `out` on the stack (its own open problem: probably another caller of it in this harness holds a forced-alignment object, ltcg-conventions.md R11 / esc15) and the call set-up scheduling that follows from it
// Binds the effects object to a car definition: fits the part box extents from the model's mesh, takes the
// two anchor rows from part matrices 2 and 3, then resets everything (0x12FEE0).
bool SCarPartFx::Func_1318F0(SCarDefinition *def_, SCarDamage *damage_)
{
    SPartMatrixSlot m2, m3;
    CONV_STACK(def_); CONV_STACK(damage_);
    model = 0;
    m_044 = 0;
    damage = 0;
    hits[0].dirTime.w = 0.0f;
    hits[1].dirTime.w = 0.0f;
    hits[2].dirTime.w = 0.0f;
    hits[3].dirTime.w = 0.0f;
    rngStep = 0x2b9d6f8;
    rngSeed = 0xfd462907;
    def = def_;
    model = def_->model;
    PartProbeExtents((const SPartMesh *)((char *)def_->model + 0x1060), (CPartProbe *)this, m_028);
    CopyAnchorRow(&m_050, ((CPartFx *)this)->ModelPartMatrix((CMatrix *)&m2, 2)->row[3]);
    CopyAnchorRow(&m_060, ((CPartFx *)this)->ModelPartMatrix((CMatrix *)&m3, 3)->row[3]);
    def = 0;
    model = 0;
    m_047 = 0;
    ((CPartEffects *)this)->Func_12FEE0((CCarDef *)def_, (CCarDamage *)damage_);
    return true;
}

// FUNCTION: 0x00129640 ?Func_129640@@YG?AUCMatrix@@PBU1@MPBUCVec4@@M@Z
// (ddcb6: matched with `back = r.row[2]; back *= k;` and one sub(add()) statement)
// m's rotation part times Rotation(axis, angle); the translation is m's, moved by k along m's row 2 and back by
// k along the result's row 2 (a turn about the point k ahead on row 2). The src callers pass k = 0.
CMatrix __stdcall Func_129640(const CMatrix *m, float angle, const CVec4 *axis, float k)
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

// FUNCTION: 0x0012eba0 ?Func_12EBA0@@YGXPAUSCarPartFx@@@Z
// h7a 208 -> 68 with GetBoxFrom's one arm per model type, 68 -> MATCH with the boxes' names (their slots follow them).
// (formerly NONMATCHING 208; h3e no change, 21 forms: anchors via ModelPartPos / PartPos / GetBox copies, literal pool vs named 1.4f, commuted sums, stretch helpers, named sizes 208; boxes and fractions in an inner block 222; fraction order 270-465; `pos.x - (ext.x - pos.x) * 1.4f` 334. Left: the game keeps 1.4 / 0.5 in XMM2 / XMM3 with temps in XMM1, and the box slots; f39f 243 -> 208: GetBoxFrom's Split min / max blocks scoped with their own pb / pa, see 0x12C860; LEAD (f39f, not applied): the 35 stack-slot rows follow the IDENTIFIERS of the five boxes, not their declaration order (esc669: their addresses go to an inlined asm helper): `python tools/namesearch.py physics/physics_002 0x12EBA0 --locals b0,b1,b4,b5,b6 --full-tu --no-solve` reaches 145 with random names (b0=pb2 b1=b11 b4=dkh b5=p22 b6=b6Hi; 1886 builds, never lower); 67 readable sets scored one by one give 159-214 (aabb_0.. / bndA.. / dbA.. / pbA.. 159, p0..p6 and boxA..boxE 166, frontL/frontR/rearL/rearR/roof 188; build/agent_f39f/nsets1.txt, nsets2.log), declaration orders 208: a readable set that reaches 145 is wanted before renaming; earlier 243; f23a: the 89 regalloc rows are one XMM choice repeated in the five boxes: the game loads 1.4 and 0.5 into XMM2/XMM3 at the top of the first box block (0x12EC35, while XMM1 still holds the anchor product) and both size temps use XMM1 (x stored at 0x12ECC0 before y starts); ours gives 1.4 XMM1 once the product is dead, the two temps XMM2/XMM3 and 0.5 XMM2 after the first; tried in GetBoxFrom (GetBox 0x128D40 shares it): pos.x before the part switch (408), y before x or x through a named float (304), named 1.4 / 0.5 float locals and `+=` forms (243); docs/research/batches/f23a.md; w10b 299 -> 243: `SCarDamage *dm = fx->damage` for the level/pending block (a byte store to level made fx->damage reload before the pending store), `level = 2` before `pending |= 1` (tools/stmtsweep.py); left (w10b): the slot order of the f spills and boxes follows the IL order of the f computations: computing f5..f1 in that source order gives the game's frame 0x118 and f1 private above the boxes (box order b5,b1,b0,b6,b4 vs the game's b5,b0,b1,b6,b4) but moves the asm (393), so no source-order lever; tried (all no gain or worse): ternary WearFrac (257), declaring lo/hi in another order (284), f1+f2+f5*3 (243, same), f5 and f1 swapped statement orders (393, 345). w8d 957 -> 299: no m/d/an/kind locals (the game re-reads fx->model/damage/m_038), inv computed twice, weighted sum as separate statements, MinF(w,1) store, float 1.0f flag stores, per-asm-block out/&max copies in GetBoxFrom<true> (out home shares the scale temp's slot); left: frame 0x128 vs 0x118 (f1's spill slot lands below the boxes in ours, above in the game; f4 shares the 0x14 slot in the game), box order b5,b0,b1,b6,b4 in the game vs b1,b4,b5,b0,b6 (names do not move it), the game hoists 0.4/1.4/0.5 into xmm4/xmm2/xmm3 (ours xmm4/xmm1/xmm2); the earlier note: first draft from the disassembly: the five GetBox 0x128D40 boxes inline (shared GetBoxFrom), the fractions, level and flag stores follow the game; frame 0x104 vs 0x118 and every box block differs in scheduling (the game copies the part position through integer moves and a stack movaps, ours loads it into xmm directly); esc200: each anchor copied into a block-local `CVec4 r` before GetBoxFrom gives the game's integer-move copy (`lea edx,[..+0xa0]; mov esi,[edx]; mov [esp+0x4c],esi ..; movaps`), 1137 -> 957; iterated once)
void __stdcall Func_12EBA0(SCarPartFx *fx)
{
    // The five part boxes of GetBox 0x128D40 (parts 0, 1, 4, 5, 6), expanded inline. GetBox leaves the lane
    // minima in .max and the maxima in .min. The game re-reads fx->model / fx->damage / fx->m_038 at every use.
    // The letters are load-bearing: VC orders the boxes' stack slots by identifier (esc669), and this assignment is
    // one of two of the 120 that give the game's frame. Part 0 = A, 1 = E, 4 = B, 5 = D, 6 = C.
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
    float w = f5 * 0.5f;
    w = w + f4 * 0.35f;
    w = w + f3 * 0.35f;
    w = w + f2 * 0.35f;
    w = w + f1 * 0.35f;
    fx->m_070 = w;
    fx->m_070 = MinF(w, 1.0f);
    SCarDamage *dm = fx->damage;
    if (dm->level != 2) {
        float v = f5 * 3.0f + f2 + f1;
        float hi = !fx->m_038 ? 0.25f : g_partWearHi;
        if (v > hi) {
            dm->level = 2;
            dm->pending |= 1;
        } else {
            float lo = !fx->m_038 ? 0.1f : g_partWearLo;
            if (v > lo)
                dm->level = 1;
        }
    }
    float lo1x = -3.4028235e+38f, hi1x = 3.4028235e+38f, lo2x = -3.4028235e+38f, hi2x = 3.4028235e+38f;
    char *car = (char *)fx->m_01c;
    if (car) {
        char st = car[0x215];
        if (st == 1 || st == 2 || st == 3) {
            lo1x = -0.55f; hi1x = 0.45f; lo2x = -0.3f; hi2x = 0.2f;
        }
    }
    if (f2 > 0.5f || n5 > hi1x || lo1x > n5) {
        if (fx->def->model->m_00d > 0) DamageSetF(fx, 0xF78, 1.0f);
    }
    if (f1 > 0.5f || n4 > hi1x || lo1x > n4) {
        if (fx->def->model->m_00d > 1) DamageSetF(fx, 0xF7C, 1.0f);
    }
    if (f4 > 0.5f || n2 > hi2x || lo2x > n2) {
        if (fx->def->model->m_00d > 2) DamageSetF(fx, 0xF80, 1.0f);
        if (fx->def->model->m_00d > 4) DamageSetF(fx, 0xF88, 1.0f);
    }
    if (f3 > 0.5f || n1 > hi2x || lo2x > n1) {
        if (fx->def->model->m_00d > 3) DamageSetF(fx, 0xF84, 1.0f);
        if (fx->def->model->m_00d > 5) DamageSetF(fx, 0xF8C, 1.0f);
    }
}

// ---- the part skin blend (0x12B390) ---------------------------------------------------------------------------
struct SSkinModel                       // m27p: the skin tables of the part model (SCarPartModel, physics/cardamage.h)
{
    char          pad000[0xAE2];
    unsigned char bone[6][2];           // +0xAE2 two bones per part
    unsigned char wheelBone[6][2];      // +0xAEE two bones per wheel
    char          padAFA[0xB14 - 0xAFA];
    float         weight[6][2];         // +0xB14
    float         wheelWeight[6][2];    // +0xB44
};
static __forceinline void AddScaled(CMatrix &d, const CMatrix &s, float w)
{
    d.row[0] += s.row[0] * w;
    d.row[1] += s.row[1] * w;
    d.row[2] += s.row[2] * w;
    d.row[3] += s.row[3] * w;
}

// After a hit has moved the part matrices (damage partResult[], +0x500), every part blends its rest basis through
// up to two of them (bone indices at model +0xAE2 + 2i, weights at +0xB14 + 8i; the remainder weight keeps the
// rest axes) and moves the part's position in the damage block (partBase[i].row[3], +0x1B0). Parts whose type is
// 2/3/6 and whose rest x (model +0xD30 + 0x40i) exceeds 0.1 are mirrored: the mirrored position (x negated,
// through the pair bones g_partPairTable) is compared with the blended one, and the difference direction becomes
// the part's basis (type 6: MakeBasis 0x121C00 with the old up row; kind 2: LookBasis about the cross product).
// Unless the effects object is flagged (+0x47) the six wheels do the same from bodyRest[] (model +0xBB0) with the
// weights at +0xB44 and the bones at +0xAEE, move body[k].row[3] (keeping y) and write the travel offset of
// wheel k (car +0x894 + 0xC0k, the front pair adding car+0xCA0, the rear pair car+0xCB0).
// l1v 372 -> 337: the scaled axes as vectors of their own (`t = axisX; t *= rest; A.row[0] += t;`), a separate weight sum in the wheel
// loop, `wt` set after j. Lead, 243 with 9 masked rows, not kept because it is no match: the game loads fx->damage AFTER the mirrored
// TransformPoint and still reads fx->damage again in the MakeBasis / LookBasis arms. That comes out with
//     CVec4 tp = TransformPoint(B, mp);  SCarDamage *dmg = *(SCarDamage *MATCH_VOLATILE *)&fx->damage;  dir = Vec4Sub(dmg->.., tp);
// (plain: the arms reuse dmg and fx moves to EDX, 491), so something in the original between the two reads counts as a store to fx.
// With that form left: `addss sum,w` in the wheel loop adds in place, mp sits at 0x60 (game 0x110), the loop scalars below A.
// m11l 306 -> 269 (59 forms, 269-530): the mirrored point in a local before fx->damage is read, one `pos` per loop: the frame is the game's 0x294.
// Left: dmg in ESI (game ECX, spilled, with fx->damage read again in both arms), the slot order: A / B sit above the call temporaries (game below).
// m12l, scratch 241 (only 12 rows by mnemonic, not applied: needs a volatile read): the wheel loop uses the part loop's A (slot 0x80 in the
// game), dir and c declared where they are set, and both basis arms start from `pb = (const CMatrix *)(fx->damage read volatile) + i`,
// used as pb[6].row[1] and, behind the call, pb[6].row[3]. Without the volatile read each of these is worse (288-346). Left there: slot order
// (game: pos, 8 scalars, A, B, dir, mp, result, axes X Y Z O, ...), model / weight pointer in ESI / EDI exchanged in the wheel loop.
// m14l 269 -> 210, plain C++: axes as one CMatrix, part and mirror matrix in one struct, direction and mirrored point in one struct,
// r.row[3].v copies: every slot from 0x80 up is the game's except c / the Normalise temporary (0x170 / 0x180). Scratch 98 (14 rows with
// slots masked, 57 builds): the same with `CVec4 pm[2]` for dm and m12l's pb read through volatile. Left there: the order of the scalar
// slots 0x2c to 0x7c, `mov eax,[fx->damage]; lea esi,[eax+edx]` (ours add esi,edx), model / weight pointer ESI / EDI in the wheel loop.
// m27p 97 -> 70 (11 rows once slots are masked): the matrix read through a second reference, partBase[i] written out. The slots left are objects of
// EQUAL reference count: their order depends on the NUMBER of frame objects (one more, `CMatrix r;` in front of both arms, puts 0x2c-0x4c and
// 0x170 / 0x180 right, but copies r, 131; one less moves 0x60-0x7c). The object more is `dir`, apart from the mirrored point (s1x).
// Left at m27p besides (all solved by s1x): wt / model in EDI / ESI, `cmp type,6` two rows late, the base / index order of the last three stores.
// s1x: the part's rest position mirrored in x, through `m`. In a function of its own the point's lifetime ends here (6 counted
// references instead of 8), which gives the game's stack slots.
static __forceinline CVec4 MirroredPoint(const CMatrix &m, const CVec4 &at)
{
    CVec4 p;
    p.v = at.v;
    float x = p.x;
    p.x = -x;
    return TransformPoint(m, p);
}

// FUNCTION: 0x0012b390 ?Func_12B390@@YGXPAX@Z (s1x 70 -> MATCH, plain C++, slots read from the compiler with tools/slotorder.py: direction and
// mirrored point are two objects, not one (m14l), one `pos` and one `w` for both loops, `sum += w`, fx->damage read again in both arms. Older notes: m25p 194 -> 97: dmg a reference to fx->damage; left: slots of equal count (the scale temporaries), wt / model in EDI / ESI; m22p 210 -> 194: one part pointer per arm; m4p 334 -> 306: the part loop's A at function scope and the wheel loop's
// sum started from the weight read again (`addss` into the loaded sum, as in the game). Left: 16 bytes of frame, the slot order that
// follows from it, fx->damage loaded before the TransformPoint set-up (the point in a local first: 489). 25 forms. m3p: one `pos` for both loops, 337 -> 334; c in its arm 337, mp for pos 349, equal-arm ternaries on damage / model / mp with a `moved` local 379-542. i8p: four named vectors, 336 -> 372 in the harness but without the
// constructor-iterator call in the whole-program link; raw buffer, __m128, struct and CMatrix forms 375-384, scopes of the locals nothing. i7p: 508 in the whole-program link, which calls the
// vector constructor iterator for `CVec4 axes[4]` (the game does not); four named vectors `ax, ay, az, ao` assigned from the constants
// score 376 there but 372 here (a struct or a CMatrix 375, declaration order nothing): not applied. i4p 349 -> 336 (11 rows once stack offsets are
// masked, 26 before; ~700 forms): B at the top, the part position stored straight from TransformPoint, the wheel loop walks its weight
// pointer and adds to sum before it reads the bone, `float &y` for the wheel height. Left: frame 0x294 against 0x2a4, fx->damage is loaded
// just before the direction's subtraction in the game (before the TransformPoint set-up here), `sum` is added in place. i2p 372 -> 349: mp / dir / c declared at the top AND mp's x through GetX / SetX (either alone 372); h16a 389 -> 372: MakeBasis's real body in the driver, the old stand-in kept both argument pointers; h12a 389 unchanged, 13 forms: the basis as a CMatrix 427 (it removes the `??_H`
// vector-constructor call the whole-program link makes for `CVec4 axes[4]`), as __m128[4] 433, one position local 408; h11a 842 -> 389 (~900 climbed forms): the bone matrix copied into one
// local R for both sides (593 -> 494), the rest basis as one array, `sum` shared by both loops, the transformed point as a local
// (403 -> 388), the damage pointer kept from the direction to the stores; `CMatrix R = ..` 922. Left: fx in EDX (game EBX), slots; w48a 862 -> 842: the part loop is counted against the field (`i < fx->def->model->numParts`, re-read at the bottom with movsx; the entry test `mov al,[..+0xc]; test al,al; jle` is the rotated guard) and the type is re-read at `== 6` and the kind tests (no `type`/`kind` locals there); tried, not kept: `wt = (float*)(model+0xB14+i*8)` / `bone = model+0xAE2+i*2` locals before the j loop (the game's reload of fx->model after the mirror block, `lea edi,[eax+edi*8+0xb14]; add eax,ecx` then appears and the skeleton falls 289 -> 256, but fx moves to EDX, two pointers spill and the score rises 853 -> 876; `*wt++` 875; bone alone 880); left: the game keeps only A.row[0..1] in XMM6/7 (rows 2,3 and all of B read-modify-write through memory, R rows loaded up front) where ours keeps four A rows + B.row[3] in registers; frame 0x294 vs ours 0x2a4. w36c 1296 -> 862 (skeleton 375 -> 294, insns 660 -> 599 of 597): no `m` / `d` locals, the game re-reads fx->model and fx->damage at every use (1164 -> 862); the four basis constants and the pos / mp / p rows are loaded with `.v =` (movaps) instead of CVec4 copies (dword moves: 1296 -> 1164); left: regalloc / slot order of the blend rows, the MakeBasis / LookBasis arms' temp slots; esc452: basis result copy-constructed then assigned (game rep movsd + 4 movaps) 1309 -> 1296. esc232: MakeBasisCall/LookBasisCall (slot in EBX) 1348 -> 1311. Older: first draft from the disassembly (0xB15 bytes, ret 4): flow, loops, bone/weight offsets and callees (MakeBasis, LookBasis, Normalise) follow the game; frame 0x234 vs 0x294, the game loads vX/vY/vZ/vO with movaps from .data and keeps the four blend rows as separate stack vectors while ours copies the constants through integer moves and keeps a CMatrix; iterated once)
void __stdcall Func_12B390(void *record)
{
    SCarPartFx *fx = (SCarPartFx *)record;
    if (!fx->model || !*(int *)((char *)fx->model + 0xAC0))
        return;
    CMatrix axes;                               // m14l: the rest basis is one object (four slots in a row, 0x130 to 0x160)
    CVec4 pos;                                  // s1x: one position and one weight for both loops (slot order and registers of the game)
    float w;
    float sum;
    struct { CMatrix a, b; } ab;                // m14l: the blended matrix and its mirror are one object; the wheel loop uses ab.a again
    axes.row[0] = g_vecX;
    axes.row[1] = g_vecY;
    axes.row[2] = g_vecZ;
    axes.row[3] = g_vecOrigin;
    for (int i = 0; i < ((SCarPartModel *)fx->def->model)->numParts; i++) {   // w48a: the game re-reads def->model->numParts at the bottom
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
            CMatrix R;                          // h11a: the bone matrix is copied whole, one local for both sides
            R = fx->damage->partResult[idx];
            AddScaled(ab.a, R, w);
            if (mirror) {
                R = fx->damage->partResult[g_partPairTable[idx]];
                AddScaled(ab.b, R, w);
            }
        }
        float rest = 1.0f - sum;
        // l1v: each scaled axis is a vector of its own, scaled in place (the game copies the axis, then multiplies the copy).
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
        CVec4 moved = MirroredPoint(ab.b, fx->model->partBase[i].row[3]);  // m11l: first, as in the game (306 -> 283): fx->damage is loaded behind it and the frame is 0x294
        // m25p: a REFERENCE to the record's pointer: the stores below use one kept value of it, the two calls read it again,
        // as in the game (0x12B900 against 0x12B9FA / 0x12BACA). With the part's address below 194 -> 97.
        SCarDamage *&dmg = fx->damage;
        CVec4 dir = Vec4Sub(dmg->partBase[i].row[3], moved);
        if (2.3283064e-10f > LengthSq(dir)) {
            dir.x = 1.0f;
            dir.y = 0.0f;
            dir.z = 0.0f;
        }
        dir.Normalise();
        if (fx->model->partType[i] == 6) {          // w48a: the game re-reads the type here
            if (fx->model->partKind[i] != 0)
                continue;
            // m27p / s1x: fx->damage read again, partBase[i] written out in both reads (a pointer to the row 97)
            CMatrix r = MakeBasisCall(dir, fx->damage->partBase[i].row[1]);
            r.row[3].v = fx->damage->partBase[i].row[3].v;
            CMatrix rc = r;            // game: rep movsd copy-construct, then 4 movaps (esc452)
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
    if (fx->m_047)
        return;
    for (int k = 0; k < 6; k++) {
        if (fx->damage->wheelState[k] == 3)
            continue;
        float sum = 0.0f;                       // l1v: a sum of its own (another stack slot than the part loop's)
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
        AddScaled(ab.a, axes, rest);            // m25p: the same code as four Vec4Add
        pos.v = fx->model->bodyRest[k].row[3].v;
        float oldY = fx->damage->body[k].row[3].y;
        fx->damage->body[k].row[3] = TransformPoint(ab.a, pos);
        float &y = fx->damage->body[k].row[3].y;
        float delta = y - pos.y;
        y = oldY;
        SCarBody *&car = (SCarBody *&)fx->m_01c;    // s1x: a reference (the game's base / index order in the last store)
        if (car) {
            float base = k < 2 ? car->wheelFront[0] : car->wheelRear[0];
            car->wheels[k].audioParam = base + delta;
        }
    }
}

// ---- the hinge solve (0x12D640) ---------------------------------------------------------------------------------
// Finds the part of a type (the part model's partType[], +0xAC4), or -1.
static inline int FindPartType(SCarPartFx *fx, int type)
{
    // w36c: the game re-reads fx->model (and fx->damage at the uses) instead of keeping them in locals
    for (int i = 0; i < fx->model->numParts; i++) {
        if (*(int *)((char *)fx->model + 0xAC4 + i * 4) == type)
            return i;
    }
    return -1;
}

// Rotates part `part`'s pose matrix (and the chain part `link`) about the hit anchor by rot, the translation by
// the half rotation, and clamps it to the part's box (the game expands this twice).
// h10a: `r` is one matrix of the caller for all four moves, and the hinge part is read from fx at each use.
// l3v: so are the two boxes; boxA is also the box of the first move (one stack slot in the game).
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

// FindPartType for entry k of a list of types: the wanted type is read before the model's list (0x12E2E0).
static __forceinline int FindListedPart(SCarPartFx *fx, const int *types, int k)
{
    for (int i = 0; i < fx->model->numParts; i++) {
        if (types[k] == ((int *)((char *)fx->model + 0xAC4))[i])
            return i;
    }
    return -1;
}

// The hinge solve of one hit (called by the hit step 0x12E4D0 with the effects object in EBX). Moves the pair of
// parts nearest the hit (fx->pairA / pairB) along the hit direction with a random wobble, then, for the hinged
// parts (bonnet / boot: pairA 0, 1 wide; 4, 5 narrow), swings pairA and its link part about the anchor of the
// hit edge by the signed angle the move produced (the smaller of the two measured at the two edges), and drags
// the dependent pose matrices (the hinge input rows, the lamp/flap parts of the type, the free wheels) with half
// that rotation.
// m4p (70): 19 more forms of the two random steps (step in a local, field read back, reference, volatile, AssignRef) 70-131.
// FUNCTION: 0x0012d640 ?Func_12D640@@YAXPAUSCarPartFx@@@Z (MATCH since m17s, 1 -> 0: the last loop's index and base under second names; history: m10l 70 -> 1, plain C++: PartFxRand copies the new seed out with
// memcpy and makes both random steps, the four RotateAbout results are stored through CopyMatrixRows. Left: one base / index
// order, game `mov cl,[edi+eax+0x4b2]` at 0x12E30C (partState[j] of the last loop), ours [eax+edi]; about 90 forms of that loop, of j, of the
// damage pointer and of the blocks before it: 1 at best. m1p 126 -> 70:RotateAbout's parameter order is (m, b, origin);
// left: the first PartFxRand's `fild [ebx]`, `add ecx,eax` in the second step, three base / index orders; 23 forms. Before: 126; l3v 211 -> 126, frame and every named slot as in the game: the
// two hinge boxes are locals of this function, the first one being box0 (HingeApply's own box was the 0x20 missing from the frame),
// and the second unused PartMatrix(c) is assigned to posC0 like the first. Left, 38 rows: PartFxRand's `fild [ebx]` / `add ecx,eax`
// (ours converts from a temp), and &rotHalf is pushed after the origin's address in the partInput / partBase calls (ours before:
// ~20 forms with pointers, references and helpers, none). k3p 217 -> 211: PartFxRand's result in a local; no effect or worse: seed step forms, the row pointers of the partInput calls in a local, two boxes in HingeApply 342; i7p 257 -> 217, ~70 forms: PartFxRand steps a local seed (it
// tests the register's sign, the fmul comes at once), posA0 is assigned again for the second measurement (esp+0xc0 for both in the
// game), box0 is function-scope (frame 0x538, the game 0x558). Left: d1 / d2 still crossed (declaration order does nothing), HingeApply's
// second box apart (two locals: 363 to 424), the matrix block 0x20 low. A by-value measuring helper owning d1 / d2 411. i4p 508 -> 257 (28 rows once stack offsets are
// masked): AxisAngleBetween returns its axis by value (its result then shares the slot of the other hidden return values, esp+0x20 in the
// game), called through a wrapper so that fx is in EBX, anchorA assigned instead of initialised, the first box in a block of its own, one box
// for both halves of HingeApply, the wheel loop steps `first`, the last loop's FindListedPart reads types[k] first. ~1,300 forms. Left: frame
// 0x558 against 0x518; in the game posA0 / posA2 / axis2 share esp+0xc0 (one variable for posA0 and posA2: not better), HingeApply's two
// boxes are apart (0x160, 0x240: two locals score worse here), d1 is 0x30 and d2 0x40 (ours crossed), PartFxRand's `add ecx,eax`, and the
// two partInput calls compute the element address before pushing &rotHalf. h11a 513 -> 508: posA1 declared at the top, anchorA initialised (90 climbed
// forms); h10a 1021 -> 513 (383 with fx in EBX as in the
// game: here the aligned caller 0x12E4D0 puts fx on the stack; a __forceinline wrapper around that call restores EBX but
// loses 0x12F820 (4) and 0x12FA40 (11) and takes 0x12E4D0 241 -> 327): PartMatrix 0x128860 changes its x
// through a reference, so its unused calls stay (862); switch arms 0, 4, 1, 5, one d1 / d2 / posA1 for all measurements,
// row copies as CVec4 assignments (705); HingeApply writes one matrix of this function and reads pairA from fx (473);
// if (wide) FindPartType(4) else FindPartType(5) (383). Left: slot order, PartFxRand's seed update registers. Older:
// w36c 1303 -> 1021 (skeleton 429 -> 303): c / s / t / wide / posA0 uninitialised like the game (the default arm jumps past the pose reads), fx->pairA / fx->damage / fx->model re-read at every use (FindPartType takes fx), ONE rotFull / rotHalf / rotHalfC / axis / angle / half set of variables assigned in both swings (the first rotHalfC is dead but its copy stays), `if (angle2 > angle3) {..} else {..}`, the wheel first/count as an if/else, `int types[2] = {0, 1}` for the last loop; the two unused PartMatrix(c) calls are STILL dropped: an opaque Length in PartMatrix brings them back (1214 -> 1063 at that stage, calls 51 -> 53) but loses PartMatrix's own MATCH and the whole-program link (ltcgfull_g23) drops them too, so the game's PartMatrix is not seen as side-effect-free by its callers for a reason not found; tried if (wide) Find(4) else Find(5): worse (1116); w32c 1393 -> 1303 (skeleton 449 -> 429): the game copies ma/mc (PartMatrix pairA / c) and reads posC0 right after the switch (its calls 1-4), then again after the move; a third (dead) half rotation in the first group, a dead posC2 read after posA1; the call list is still 51 of 53 (our PartMatrix stand-in is pure, so the unused `posC0/posC2 = PartMatrix(c).row[3]` calls the game keeps are dropped; the third Rotation of the first group is the other), 730 of 787 insns; left: ~300 moved rows (matrix copy order), 123 slot rows. Earlier: first draft from the disassembly and the Ghidra flow, 0xD40 bytes; fx=EBX)
void Func_12D640(SCarPartFx *fx)
{
    CPartFx *pf = (CPartFx *)fx;
    CPartFxEnd *pe = (CPartFxEnd *)fx;
    CPhysicsDebug *dbg = (CPhysicsDebug *)fx;
    CVec4 posA1;
    // w36c: c / s / t / wide / posA0 are set only by the switch arms (the game does not initialise them; the default arm
    // jumps straight past the pose reads), pairA and damage are re-read at every use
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
        // w32c: the game reads these first (its calls 1-4: the matrices are copied again, after the move, below)
        posA0 = pf->PartMatrix(fx->pairA).row[3];
        posC0 = pf->PartMatrix(c).row[3];               // not used: the game makes the call too (0x12D6D4)
        ma = pf->PartMatrix(fx->pairA);
        mc = pf->PartMatrix(c);
    }
    CDebugBox box0;                                     // the box of pairA, here and in both swings
    CDebugBox boxLink;                                  // the box of the link part
    dbg->GetBox(fx->pairA, &box0);
    pf->MovePartClamped(fx->pairA, (const CVec4 *)fx->m_150, fx->m_17c * fx->m_178 * 1.2f, &box0.min);
    float wobble = PartFxRand(fx);                      // k3p: the range scale is multiplied before m_150[1] (217 -> 211)
    fx->m_150[1] = wobble * fx->m_150[1] * 0.3f;
    CDebugBox box1;
    dbg->GetBox(fx->pairB, &box1);
    PartFxRand(fx);                                     // only the step; the seed is read again below
    if (bypass)
        return;
    int pairB = fx->pairB;
    if (pairB == c) {
        float r = (float)(unsigned)fx->rngSeed * g_breakerRandScale;
        pf->MovePartClamped(pairB, (const CVec4 *)fx->m_150, (1.0f - fx->m_178) * r * fx->m_17c * 1.2f, &box1.min);
    }
    // esc182: every PartMatrix/EdgeAnchor result here is read through EAX in the game (assigned, not initialised)
    CVec4 anchorA;
    anchorA = pe->EdgeAnchor(fx->pairA);
    CVec4 anchorB;
    anchorB = pe->EdgeAnchor(c);                       // 0x12d89b: mov eax,[esp+0x10] = the link part, not pairB
    posA1 = pf->PartMatrix(fx->pairA).row[3];
    posC0 = pf->PartMatrix(c).row[3];                   // not used again, but the game makes the call (0x12D8DE)
    CVec4 d2, d1;
    d1 = Vec4Sub(posA0, anchorA);
    d2 = Vec4Sub(posA1, anchorA);
    if (fx->m_038) {
        d1.y = d1.y * 0.75f;
        d2.y = d2.y * 0.75f;
    }
    float angle;
    CVec4 axis;
    axis = AxisAngleBetween(&d1, &angle, &d2);
    // The pose of the pair and its link before the swing.
    posA0 = pf->PartMatrix(fx->pairA).row[3];           // i7p: the first measurement's variable again (esp+0xc0 for both in the game)
    CVec4 posC1;
    posC1 = pf->PartMatrix(c).row[3];
    ma = pf->PartMatrix(fx->pairA);
    mc = pf->PartMatrix(c);
    CMatrix swung;
    CMatrix rotHalfC, rotHalf, rotFull;                 // one set for both swings (the first rotHalfC is dead but kept)
    rotFull = CMatrix::Rotation(axis, angle);
    float half = angle * 0.5f;
    rotHalf = CMatrix::Rotation(axis, half);
    rotHalfC = CMatrix::Rotation(axis, half);
    HingeApply(fx, c, ma, mc, anchorA, rotFull, rotHalf, swung, box0, boxLink);
    // Re-measure the swing at both hinge edges from the moved poses and keep the smaller angle.
    posA1 = pf->PartMatrix(fx->pairA).row[3];
    CVec4 posC3;
    posC3 = pf->PartMatrix(c).row[3];
    d1 = Vec4Sub(posA0, anchorA);
    d2 = Vec4Sub(posA1, anchorA);
    if (fx->m_038) {
        d1.y = d1.y * 0.75f;
        d2.y = d2.y * 0.75f;
    }
    float angle3, angle2;
    CVec4 axis3, axis2;
    axis2 = AxisAngleBetween(&d1, &angle2, &d2);
    d1 = Vec4Sub(posC1, anchorB);
    d2 = Vec4Sub(posC3, anchorB);
    if (fx->m_038) {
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
    half = angle * 0.5f;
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
        if (fx->m_01c)
            count = *(signed char *)((char *)fx->m_01c + 0x1169) - 2;
        else
            count = 2;
    }
    for (int k = 0; k < count; k++, first++) {
        if (fx->damage->wheelState[first] == 0)
            CopyMatrixRows(&fx->damage->body[first], RotateAbout(&fx->damage->body[first], &rotFull, &fx->damage->body[first].row[3]));
    }
    if (wide) {
        int types[2] = {0, 1};
        for (int k = 0; k < 2; k++) {
            int j = FindListedPart(fx, types, k);
            if (j >= 0) {
                // matching (m17s): index and base each under a second name (equal arms), the base last: `[state + j]` as in the game.
                // No instruction comes out. Same as fx->damage->partState[j].
                unsigned char *st = (unsigned char *)fx->damage->partState;
                int at = j ? j : j;
                unsigned char *state = st ? st : st;
                if (state[at] != 3 && state[at] != 4)
                    fx->damage->partBase[j] = RotateAbout(&fx->damage->partBase[j], &rotHalfC, &fx->damage->partBase[j].row[3]);
            }
        }
    }
}

#if 1   // p569: harness-visible (was B3_MVP)
// mvp_loop64: the hit step of the car damage (the harness keeps the stand-in declaration; MVP links only).
// p557: harness-visible (stand-in removed, /FORCE:UNRESOLVED) Func_12E4D0 costs the three matched
// 0x12AC70/0x12ACC0/0x12AD10 their match (13/58 from 15/58): Func_14ECB0's pos stops being EBX; __declspec(noinline)
// on Func_12BEB0 and dropping the driver's own 0x12BEB0/0x12C860 calls changed nothing.
#include "traffic/c_vt_003b1188.h"
#include "assets/skin.h"
struct CVehicleTables { char data[0x4F8]; void Init(); };   // assets_006.cpp (0x157190, this=EAX)
void Func_12D640(SCarPartFx *fx);               // 0x12D640 (fx=EBX, 0xD40 bytes; not drafted: the hinge solve)
void __stdcall Func_12B390(void *record);        // 0x12B390 (stdcall; not drafted)
extern CVec4 g_partSkinPoints[22];              // 0x005A8120 skinned point buffer (0x12EB2D, 0x12EB69)
#endif // B3_MVP (the Func_12E4D0 support; PartBoxFit below is harness-visible, p568)

// PartBoxFit's vertex i, by value: the game re-reads ref->verts for every use and copies the record's
// four dwords to a stack CVec4 (esc249, ported from decompdecomp's matching body).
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
// box=EAX, ref=ECX, scale on the stack, ret 4; a leaf.
// The lower eight points of the part box from the sixteen fitted vertex records: the four floor corners at the
// lowest y of records 0/2/4/6/8/10 (c0 = max x / max z of 0-1, c1 = max x / min z of 8, 9, 14; c2 = min x /
// max z of 2-3, c3 = min x / min z of 10, 11, 15), the +x side pushed out to take in record 4 and the -x side
// to take in record 6 (x of the side line at the record's z), then the roof corners c4..c7 = the floor corners
// at the heights of records 0, 8, 2, 10 plus scale[0..3], at least 0.05 above the floor. The w lanes are not
// written (the game subtracts (1, 0, 0, uninitialised) * s). mvp_loop67: was a trap; PartMeshRefit 0x1314D0
// then built the car's collision hull (car+0x220) from uninitialised stack, so after the first damage hit the
// wreck's planes were NaN, BuildContactManifold never kept a face, +0x212 stayed 0 and no further hit came.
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

#if 1   // p569: harness-visible (was B3_MVP)
// p569 (esc58 group 2): this body keeps aligned locals; Func_12BEB0 reaches Func_12AD10 -> Func_14ECB0 (pos=EBX), so it is
// called through a wrapper that holds no aligned object (esc44) and the subtree keeps its register parameters.
static __forceinline void HitPartLoad(CPartDyn *d, float a, float b) { d->Func_12BEB0(a, b); }
// i4p: the same for Func_12D640 (fx=EBX in the game, on the stack when called straight from this aligned body).
static __forceinline void SolveHitHinge(SCarPartFx *fx) { Func_12D640(fx); }
// sv58_06: same for Func_12E3A0 (this=EBX direct in the game, re-homed on the stack when called from this body).
static __forceinline void PairPart(CPartFx *fx, int part) { fx->Func_12E3A0(part); }
// w43d: Func_12C860's `this` (EAX in the game) is re-homed on the stack when it is called straight from this
// aligned body (esc105); the wrapper holds no aligned object.
static __forceinline void MarkParts(CPartDyn *dyn) { dyn->Func_12C860(); }
// esc83: EdgeDots (a, b, c in EAX/ECX/EDX) called straight from this aligned body gets c on the stack (R11);
// the same wrapper form keeps its three register parameters (0x12D280).
static __forceinline void HitEdgeDots(const CVec4 *a, const CVec4 *b, const CVec4 *c, float *o, float *n)
{
    EdgeDots(a, b, c, o, n);
}
// i6p: the same for CSkinData::Skin 0x156AB0 (this=EBX in the game, pushed when called straight from this body).
static __forceinline void SkinPoints(CSkinData *skin, const CMatrix *bones) { skin->Skin(g_partSkinPoints, bones); }
// FUNCTION: 0x0012e4d0 ?Func_12E4D0@CPartDyn@@QAEXXZ
// i7p 26 -> MATCH: the first HitEdgeDots writes r1 / r2 themselves (26 -> 12, also fixes the slots of sa / sb), no local copy of
// `this` (12 -> 6), PartMeshRefit takes (probe, hull, src) (6 -> 0).
// i6p 315 -> 26: SkinPoints gives Skin its EBX parameter, which moves `this` to EDI, s to EBX and ka to ESI (the harness links
// Skin's real body; no stand-in took EBX).
// Older notes: i4p 235 -> 315, taken on purpose: the
// SolveHitHinge / RunHitStep wrappers give 0x12D640 its EBX parameter (508 -> 257) and put `this` in EBX here, where the game has EDI (s is
// EBX and ka ESI in the game; ours ESI and EDI: nearly every row left is this rotation). h18a lead: a __forceinline wrapper round the
// Func_12D640 call here plus one round both calls of this function (0x12F820, 0x12FA40; wrapping only one loses 0x12F820) gives
// 0x12D640 fx in EBX as in the game, 508 -> 444, with no match lost, but this function goes to 315 (305 with the twin part in a
// local): `this` then sits in EBX where the game has EDI. h11a 241 -> 235: no named anchor pointer for the two HitEdgeDots calls (125 climbed forms); h9a 248 -> 241: the skinned model read through fx->def at
// each use, no `m` local (the best of 165 one-step edits); h3e no change, 13 forms: the hinge call through a wrapper with fx or this, with or without a fx local: Func_12D640 gets EBX but `this` goes to the stack (329-333, and 0x12F820 / 0x12FA40 lose their MATCH); no fx local at all 244 (casts everywhere, not kept); CONV_EXPOSE(ka) 327, (kb) 248; the pair pointers named 248; h2e no change, 18 forms (248-350): named centre / along / across / pivot, one reused mid, one- and two-element local arrays, the perpendicular in its own scope. Frame 0x124 in the game, 0x114 ours: kb is spilled at esp+0x7c inside a 16-byte hole at 0x70, and p shares its slot (0x50) with down / perp (ours with d); ka is ESI, ours EBX. w49l 248 (no change): the game keeps ka in memory (one store at [esp+0x2c], four reloads) and kb as a spill in EBX at the end (stored once at [esp+0x7c], loaded once into EBX for PosePart(kb) and pair[kb]); ours keeps ka in EBX and reloads kb twice: the register pick follows NearestParts' &pairA/&pairB address registers (game ESI/EBX, ours EBX/ESI); a `static __forceinline SolveHinge(fx)` wrapper around Func_12D640 gives it fx=EBX like the game (conv SAME) but turns THIS function's `this` into a stack param (ret 4, score 333): not kept; esc449 654 -> 248: the hinge block in the game's vector-operator form (Vec4Add/Vec4Sub/operator*(float) expanded; operator=, operator+=, unary - and Normalise as out-of-line calls under statement-scoped inline_depth(0)), CMatrix rot assigned (Rotation temp + 4 movaps copy), fx->damage / fx->model re-read at each use, wide/r1/r2 uninitialised on the s == 8 path, `!(0.0f >= len)`; left: the game's frame is 0x10 bigger (kb spilled at esp+0x7c inside a 16-byte hole, every vector slot above v 0x10 higher), ka in EBX vs the game's ESI (NearestParts' pairA/pairB address registers swapped), Func_12D640 stand-in is stack cdecl vs the game's EBX. Earlier: MVP draft from the disassembly; this=EAX; tried: TransformDirection result read as `CVec4 r; r = f(); r.Normalise();` (kept, 666->654), direct store into partInput row then Normalise (707), copy-constructed temp then normalise (675); suspect: the body's block/local layout around the transform (game copies to esp+0x64 and normalises esp+0x60) and the 0x12E450/0x12E3A0 callee shapes; best score 654)
// One hit on the car body: below 0.0002 nothing; a model without hinge data (+0xAC0) only scales the panels
// (0x12C530). Otherwise, unless the hit is the airborne case (0x12E450: the flaps open, 0x1298B0), the two parts
// nearest the hit point (NearestParts) pick a chain: kinds 4/5 -> hinge part 3 with the links 7/6 (wide), 1/2 ->
// part 0 with 6/7; the edge distances of the hit anchor give two radii, the hinge solve 0x12D640 runs, and (+0x46)
// the hinged part's row 2 is re-aimed at the circle intersection, rotated about X by the angle to (0,0,-1)
// (part 3 also lifts its links). Then the pair projections 0x12E3A0, the chain end 0x12CEF0, the four poses
// (PosePart), 0x12B390 and the part-load accumulation 0x12BEB0 (damage +0xF90, the part state 2 test of
// 0x123000). Skinned models re-skin their point set and refit the hull; always the flag latch 0x12C5F0, the
// part marks 0x12C860 and the wear level 0x12EBA0.
// matching: `this` read through the cast at every use; a local pointer swaps base and index of five partInput accesses.
#define fx ((SCarPartFx *)this)
void CPartDyn::Func_12E4D0()
{
    if (0.0002f > fx->m_17c)
        return;
    if (!*(int *)((char *)fx->model + 0xAC0)) {
        Func_12C530(fx->m_17c);
        return;
    }
    if (fx->m_17c > 0.0f) {
        if (Func_12E450()) {
            ((CPartFx *)fx)->Func_1298B0(0.0f - fx->m_150[1] * fx->m_17c);
            Func_12B390(fx);
        } else {
            *((char *)fx->damage + 0x101B) = 1;
            ((CPartFx *)fx)->NearestParts(&fx->m_140, (char *)&fx->pairA, (char *)&fx->pairB, &fx->m_178);
            int ka = g_partSlotTable[fx->pairA];
            int kb = g_partSlotTable[fx->pairB];
            int s, sa, sb;
            bool wide;                  // esc449: wide, r1 and r2 are only set (and read) on the s != 8 paths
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
#pragma inline_depth(0)                 // esc449: the game calls CVec4::operator= (0x116A0) here
                p = ((CPartFxEnd *)fx)->PartAnchor(wide, 1);
#pragma inline_depth()
                SCarPartModel *model = fx->model;
                float o2, n2;
                HitEdgeDots(&model->anchors[ka].b, &p, &model->anchors[s].b, &r1, &r2);
                HitEdgeDots(&model->anchors[g_partPairTable[ka]].b, &p, &model->anchors[s].b, &o2, &n2);
                r1 = (o2 + r1) * 0.5f;
                r2 = (n2 + r2) * 0.5f;
            }
            SolveHitHinge(fx);
            if (fx->m_046 && s != 8) {
                // esc449: the game's vector operators: + - and *(float) expanded, operator=, operator+=,
                // unary - and Normalise called out of line (0x116A0, 0x13BD0, 0x11570, 0x11640).
                CVec4 d = Vec4Sub(fx->damage->partInput[s].row[3],
                                  Vec4Add(fx->damage->partInput[ka].row[3],
                                          fx->damage->partInput[g_partPairTable[ka]].row[3]) * 0.5f);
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
                    float x = ((r1 * r1 - r2 * r2) / len + len) * 0.5f;
                    float h2 = r1 * r1 - x * x;
                    if (!(0.0f > h2)) {
                        float h = Sqrt(h2);
                        CVec4 perp;
                        perp.x = 0.0f; perp.y = 0.0f - d.z; perp.z = d.y;
                        CVec4 mid = Vec4Add(fx->damage->partInput[ka].row[3],
                                            fx->damage->partInput[g_partPairTable[ka]].row[3]) * 0.5f;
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
                ((CPartFxEnd *)fx)->Func_12CEF0(wide);
            PosePart((CPartFx *)fx, ka);
            PosePart((CPartFx *)fx, kb);
            PosePart((CPartFx *)fx, g_partPairTable[ka]);
            PosePart((CPartFx *)fx, g_partPairTable[kb]);
            Func_12B390(fx);
            HitPartLoad(this, fx->m_17c, fx->m_180);
        }
        // CSkinData::flags bit 1, tested as a byte after the shift
        if ((unsigned char)(*(unsigned int *)((char *)fx->def->model + 0x1074) >> 1) & 1) {
            fx->m_045 = 1;
            SkinPoints((CSkinData *)((char *)fx->def->model + 0x1060), fx->damage->partResult);
            char *owner = (char *)fx->m_01c + 0x220;
            CopyTrailState((CTrailState *)owner, (const CTrailState *)((char *)fx->def->model + 0x1060));
            ((CVehicleTables *)((char *)fx->m_01c + 0x220))->Init();
            PartMeshRefit((CPartBoxProbe *)fx, (SPartRefitHull *)((char *)fx->m_01c + 0x220), g_partSkinPoints);
        }
    }
    Func_12C5F0();
    MarkParts(this);
    Func_12EBA0(fx);
}
#undef fx
#endif // B3_MVP

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec4init.h"
extern const float g_k384208 = 0.000015258789f;          // 0x00384208
extern const float g_k3925A4 = 1.4f;                     // 0x003925A4
extern const float g_k3A69BC = 0.05f;                    // 0x003A69BC
extern const float g_k3A7950 = 20.0f;                    // 0x003A7950
int g_partPairTable[8] = { 3, 2, 1, 0, 5, 4, 7, 6 };     // 0x003EBF8C
int g_partSlotTable[7] = { 4, 5, 3, 3, 1, 2, 7 };        // 0x003EBFAC
SVec4Init g_boxScaleDefaultData = { 0.2f, 2.0f, 0.5f, 0.0f }; // 0x0040AEE0
SVec4Init g_boxScale6Data = { 0.0f, 0.5f, 0.0f, 0.0f };  // 0x0040AEF0
SVec4Init g_boxScale45Data = { 0.75f, 2.0f, 0.6f, 0.0f }; // 0x0040AF00
SVec4Init g_boxScale23Data = { 0.75f, 1.0f, 1.0f, 0.0f }; // 0x0040AF10
SVec4Init g_boxScaleBData = { 0.9f, 0.9f, 0.9f, 0.0f };  // 0x0040AF20
SVec4Init g_boxScaleB6Data = { 0.0f, 0.7f, 0.0f, 0.0f }; // 0x0040AF30
SVec4Init g_partAngleAxis0Data = { 1.0f, 0.0f, 0.0f, 0.0f }; // 0x0040AF60
SVec4Init g_partAngleAxisData = { 0.0f, 1.0f, 0.0f, 0.0f }; // 0x0040AF70
SVec4Init g_partAngleAxis2Data = { 0.0f, 0.0f, 1.0f, 0.0f }; // 0x0040AF80
SVec4Init g_boxScaleOneData = { 1.0f, 1.0f, 1.0f, 0.0f }; // 0x0040AF90
SPartVertRefEx g_partVerts;                              // 0x00478A48
CVec4 g_partProbeTZero;                                  // 0x004A38F0
CVec4 g_partSkinPoints[22];                              // 0x005A8120
float g_partWearHi = StartValue(0.05f);                  // 0x005A8284
float g_partWearLo = StartValue(0.020000001f);           // 0x005A82A4
// ==== end of data ====
