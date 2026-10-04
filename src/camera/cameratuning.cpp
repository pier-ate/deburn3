// Camera tuning and replay keyframes (config/tu_split.csv tu 447, 0x15DC60-0x163DF0). Only the
// small functions are decompiled so far. Placeholder names.
#include <xmmintrin.h>
#include "audio/sound3d.h"
#include "camera/cameratuning.h"
#include "camera/C_vt_003A93BC.h"
#include "core/maths.h"
#include "core/conv.h"
#include <string.h>
#include "core/valuedb.h"
#include "cg1/cgsid.h"
#include "vehicle/vehiclesim.h"

extern int g_replayCameraBase;          // 0x0047A134
extern int g_pickupState[10];           // 0x0073A164

// FUNCTION: 0x0015dc60
bool C_vt_003A975C::Prepare(CShotParams *p)
{
    if (m_slot >= 5 && m_slot <= 7)
        p->m_fov = 60.0f;
    else
        p->m_fov = 90.0f;
    m_carId = ((CShotCar *)g_slotCars[m_racer].car)->m_204;
    return true;
}

static __forceinline CVec4 DivSplat(const CVec4 &v, float s)
{
    float t = s;
    CVec4 r;
    r.v = _mm_div_ps(v.v, _mm_load1_ps(&t));
    return r;
}

// FUNCTION: 0x00160690
CReplaySlot *AcquireSlot(unsigned __int64 id)
{
    CReplayCam *cam = (CReplayCam *)g_replayCameraBase;
    CReplaySlot *a = &cam->m_slots[0];
    CReplaySlot *b = &cam->m_slots[1];
    if (a->m_id == id)
        return a;
    if (b->m_id == id)
        return b;
    CReplaySlot *s;
    if (a->m_id == 0)
        s = a;
    else if (b->m_id == 0)
        s = b;
    else
        return 0;
    s->m_id = id;
    InitSlot(s);
    return s;
}

// FUNCTION: 0x00160710
void ReleaseSlot(unsigned __int64 id)
{
    CReplayCam *cam = (CReplayCam *)g_replayCameraBase;
    CReplaySlot *a = &cam->m_slots[0];
    CReplaySlot *b = &cam->m_slots[1];
    if (a->m_id == id) {
        a->m_id = 0;
        ClearSlot(a);
        return;
    }
    if (b->m_id == id) {
        b->m_id = 0;
        ClearSlot(b);
    }
}

// FUNCTION: 0x00160790
// Builds "../Export/ValueDB/Camera/<id>.cfg" into the slot (the slot's CgsID is at +0xA0, the path at +0xA8).
void BuildSlotPath(CReplaySlot *s)
{
    char name[CGSID_MAX_CHARS + 1];
    CgsIDToString(s->m_id, name);
    for (char *p = name + CGSID_MAX_CHARS - 1; *p == ' ' && p >= name; p--)
        *p = 0;
    char *path = (char *)s + 0xA8;
    const char *src = "../Export/ValueDB/Camera/";
    char *dst = path;
    while ((*dst++ = *src++) != 0)
        ;
    dst--;
    strcat(path, name);
    strcat(path, ".cfg");
}

// FUNCTION: 0x00160ad0
// Drops the slot's six registered values.
void ClearSlot(CReplaySlot *s)
{
    UnregisterValue((char *)s + 0x30);
    UnregisterValue(s);
    UnregisterValue((char *)s + 0x60);
    UnregisterValue((char *)s + 0x70);
    UnregisterValue((char *)s + 0x80);
    UnregisterValue((char *)s + 0x90);
}

// The point a shot looks at: the live subject position when the timer is low, else the cached
// one. One Emit call: the compiler tail-duplicates it per branch. Writing two Emit calls makes `this`
// arrive in ECX and get copied to ESI (a register forwarded at two call sites is not homed directly).
static inline CVec4 SubjectPos(const CShotSubject *s)
{
    if (0.1f > s->m_timer) {
        CVec4 r;
        r.v = s->m_live->m_pos.v;
        return r;
    }
    return s->m_cached;
}

// FUNCTION: 0x00162a30
// CQuatPos::ToMatrix is called out of line (0x13E50, a plain function, see core/matrix.h); the
// assignment (not copy-initialisation) reads the rows through the returned pointer.
bool Place(CCamPath *p, int a, float s, int b)
{
    CMatrix m;
    m = p->m_pose.ToMatrix();
    CVec4 pos = Vec4Add(m.row[3], m.row[2] * s);
    return PlaceAt(p, &pos, a, b);
}

// FUNCTION: 0x00162f60
// Builds the camera basis in ctl (a CMatrix: right, up, at, pos): looks along `look` flattened to the
// horizontal plane (straight down +Z when it is nearly vertical), up is the world up.
void Emit(CCamCtl *ctl, CShotSubject *s, const CVec4 *look)
{
    CMatrix *m = (CMatrix *)ctl;
    CVec4 *at = &m->row[2];
    m->row[0] = g_vecX;
    m->row[1] = g_vecY;
    m->row[2] = g_vecZ;
    m->row[3] = g_vecOrigin;
    SubjectEye(s, &m->row[3]);
    m->row[1] = g_camUp;
    if (Abs(look->y) > 0.9f) {
        at->x = 0.0f;
        at->y = 0.0f;
        at->z = 1.0f;
    } else {
        m->row[2] = *look;
        m->row[2].y = 0.0f;
        m->row[2].Normalise();
    }
    m->row[0] = Vec4Cross(m->row[1], m->row[2]);
}

// FUNCTION: 0x001630d0  (NONMATCHING: same logic and calls; the game takes the hidden return pointer on the stack (loaded into EBX) and hoists FLT_MAX into XMM4 at entry with this-of-Cast in EDI; ours takes the return slot in EDI and keeps FLT_MAX in memory; tried: if(block) best local, forms of the FLT_MAX compare, CallSnap helper with an escaping CVec4 + ALIGN_PROVIDER, explicit CVec4 *result param (stack OK but movaps copy), stand-in clobber variants)
// Snaps a position to the ground: casts a 60 m vertical segment (30 above to 30 below) through the lighting
// block holding it, taking the nearest hit ShotAllowed accepts; y moves by that distance.
CVec4 SnapToGround(const CVec4 *pos, int stream)
{
    CVec4 seg[2];
    seg[0] = *pos;
    seg[1] = *pos;
    CVec4 out;
    out = *pos;
    seg[0].y = pos->y + 30.0f;
    seg[1].y = pos->y - 30.0f;
    float range[2];
    range[0] = pos->y;
    float best = 3.402823466e+38f;
    range[1] = best;
    CWorldStream *ws = &g_worldStreams[stream];
    int slot = WorldSectionAt(ws, pos);
    SStreamBlock *block = ws->ReadyB(slot);
    if (block) {
        ((CShotTree *)block->m_A0)->Cast(seg, ShotAllowed, range);
        best = range[1];
    }
    if (best != 3.402823466e+38f)
        out.y += best;
    return out;
}

// FUNCTION: 0x00162350
// Per-axis reciprocal of the extent between two points (ab[0], ab[1]); a near-zero extent gives FLT_MAX.
CVec4 RecipExtent(const CVec4 *ab)
{
    CVec4 d = Vec4Sub(ab[1], ab[0]);
    CVec4 r;
    if (Abs(d.x) <= 1.52588e-05f) r.x = 3.402823466e+38f; else r.x = 1.0f / d.x;
    if (Abs(d.y) <= 1.52588e-05f) r.y = 3.402823466e+38f; else r.y = 1.0f / d.y;
    if (Abs(d.z) <= 1.52588e-05f) r.z = 3.402823466e+38f; else r.z = 1.0f / d.z;
    return r;
}

// FUNCTION: 0x001631e0  (NONMATCHING: same as 0x1630D0: hidden return pointer in EBX from the stack and FLT_MAX in XMM4 at entry in the game; see there)
// The short variant of SnapToGroundShort: the segment runs from 5 m above the position down to it.
CVec4 SnapToGroundShort(const CVec4 *pos, int stream)
{
    CVec4 seg[2];
    seg[0] = *pos;
    seg[1] = *pos;
    CVec4 out;
    out = *pos;
    seg[0].y = pos->y + 5.0f;
    seg[1].y = pos->y;
    float range[2];
    range[0] = pos->y;
    float best = 3.402823466e+38f;
    range[1] = best;
    CWorldStream *ws = &g_worldStreams[stream];
    int slot = WorldSectionAt(ws, pos);
    SStreamBlock *block = ws->ReadyB(slot);
    if (block) {
        ((CShotTree *)block->m_A0)->Cast(seg, ShotAllowed, range);
        best = range[1];
    }
    if (best != 3.402823466e+38f)
        out.y += best;
    return out;
}

// FUNCTION: 0x00162ef0
void CCamCtl::Select(CShotSubject *s)
{
    CVec4 pos = SubjectPos(s);
    Emit(this, s, &pos);
}

// FUNCTION: 0x00163040
bool ShotAllowed(CShotPick *p, float *range)
{
    unsigned short flags = p->m_60->m_flags;
    unsigned type = flags & 0xFF;
    if (type != 0x22 && type != 0x23 && type != 0x24 && type != 0x20 && !(flags & 0x800)) {
        float d = p->m_04 - range[0];
        if (p->m_14 > 0.5f) {
            float ad = Abs(d);
            float ar = Abs(range[1]);
            if (ad < ar) {
                range[1] = d;
                return false;
            }
        }
    }
    return true;
}

// FUNCTION: 0x001633f0
unsigned KeyUpdate(CKeyObj *o, unsigned arg, CKeyCtx *ctx)
{
    unsigned short idx = o->m_18C8;
    CKeyHandle *h = KeyLookup(idx, o->m_18C4, &idx, ctx);
    float f = h->Score(idx, ctx);
    KeyApply(h, arg, ctx, idx, f);
    return arg;
}

// FUNCTION: 0x00163440  (NONMATCHING: same instructions, but the game loads the g_pickupState[4] base after the two indices into ESI and computes b-a with a in xmm0 / b in xmm1; ours loads the base into EDI and swaps xmm0/xmm1, frame 8 vs 0xC; tried: reference vs copied vectors, indices as locals, split (b-a)*t, raw _mm intrinsics, 9 variants)
CVec4 BlendKeys(unsigned short i, CKeyIndex *tbl, int base, float t)
{
    int k = base + i * 2;
    unsigned short *idx = tbl->m_idx;
    const CVec4 &a = ((CVec4 *)g_pickupState[4])[idx[k]];
    const CVec4 &b = ((CVec4 *)g_pickupState[4])[idx[k + 2]];
    return Vec4Add(a, Vec4Sub(b, a) * t);
}

// FUNCTION: 0x00163d60  (NONMATCHING: same operations, but the game loads the three vectors up front into xmm0/xmm2/xmm3 and spills the 3.0 splat first; tried: forceinline DivSplat, locals for the vectors in several orders, named scalar locals, single expression, 7 variants)
CVec4 CKey::Tangent(int i)
{
    CKey *k = this + i;
    CVec4 d = Vec4Sub(k[1].pos, k[0].pos);
    d = d * 3.0f;
    CVec4 q = DivSplat(d, k->dt);
    return Vec4Sub(q, k[1].tan) * 0.5f;
}

// FUNCTION: 0x0015f550
float __stdcall FovFromDist(float d)
{
    float t = 10.0f / d;
    float deg = AtanDeg(t) * 0.5f;
    return ClampF(deg, g_fovMin, g_fovMax);
}

// FUNCTION: 0x001629a0  (NONMATCHING: same instructions and branches; the register for the two stores of p->m_50 is swapped (game: EDX in the 0x400 early-return block, ECX in the final one; ours the reverse); tried: nested type test, unsigned short flag temps, if/else on 0x400, goto store shared label)
bool ShotAllowed2(CShotPick2 *p, float *range)
{
    unsigned short flags = p->m_60->m_flags;
    unsigned type = flags & 0xFF;
    if (type == 0x22 || type == 0x23 || type == 0x24 || type == 0x20)
        return true;
    if (*range > p->m_50) {
        if ((flags & 0x800) && *range - p->m_50 < 0.5f)
            goto store;
        if ((flags & 0x400) && *range - p->m_50 < 10.0f) {
            *range = p->m_50;
            return true;
        }
        if (!(flags & 0x400) && !(flags & 0x800)) {
store:
            *range = p->m_50;
        }
    }
    return true;
}

static __forceinline CVec4 ScaleRow(const CVec4 &r, const float &s)
{
    CVec4 o;
    o.v = _mm_mul_ps(r.v, _mm_load1_ps(&s));
    return o;
}

// FUNCTION: 0x001622c0  (NONMATCHING: frame, convention and the four float copies match; the game loads row 0 into XMM4 early and multiplies XMM4*splat, ours loads it late as splat*row; tried: operator* chain, product locals in both orders, ScaleRow(const float&) with array/scalar copies, row0 local)
CVec4 TransformVec4(const CMatrix *m, const float *v)
{
    float x = v[0], y = v[1], z = v[2], w = v[3];
    return Vec4Add(Vec4Add(Vec4Add(ScaleRow(m->row[0], x), ScaleRow(m->row[1], y)), ScaleRow(m->row[2], z)), ScaleRow(m->row[3], w));
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
float g_fovMin = 25.0f;                                  // 0x003f7220
// ==== end datadefs ====

// FUNCTION: 0x001637c0 AddPoint (NONMATCHING: identical instructions but EAX/ECX swapped: the game keeps path in EAX and the key count in ECX, ours the reverse; tried: member vs free function, count local vs reloads, last-key pointer local)
// Appends a key at p; the previous key's segment time is its distance to p, and the path length
// grows by the previous segment time.
void AddPoint(CCamPathObj *path, const CVec4 *p)
{
    CKey *keys = (CKey *)path;
    float len;
    if (path->m_964 == 0) {
        len = 0.0f;
    } else {
        CKey *last = &keys[path->m_964 - 1];
        CVec4 d = Vec4Sub(last->pos, *p);
        __m128 sq = _mm_mul_ps(d.v, d.v);
        __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
        __m128 sum = _mm_add_ss(sq, yzwx);
        __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
        CVec4 t;
        t.v = _mm_add_ss(sum, zwxy);
        t.v = _mm_sqrt_ss(t.v);
        float dist;
        _mm_store_ss(&dist, t.v);
        last->dt = dist;
        len = keys[path->m_964 - 1].dt + path->m_960;
    }
    path->m_960 = len;
    keys[path->m_964].pos = *p;
    path->m_964++;
}

// FUNCTION: 0x00163c90
// The point at fraction t of the path length: find the segment holding it and evaluate the cubic
// between the two keys, with both tangents scaled by the segment time.
CVec4 CCamPathObj::PosAt(float t)
{
    CKey *keys = (CKey *)this;
    float target = m_960 * t;
    float acc = 0.0f;
    int i = 0;
    while (target > keys[i].dt + acc && i < 50) {
        acc = keys[i].dt + acc;
        i++;
    }
    CKey *k = &keys[i];
    CVec4 m0 = k->tan * k->dt;
    CVec4 m1 = keys[i + 1].tan * k->dt;
    return keys[i + 1].Hermite(k, &m1, &m0, (target - acc) / k->dt);
}
