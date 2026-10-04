// Camera tuning and replay keyframes (config/tu_split.csv tu 447, 0x15DC60-0x163DF0). Only the
// small functions are decompiled so far. Placeholder names.
#include <xmmintrin.h>
#include "audio/sound3d.h"
#include "camera/cameratuning.h"
#include "core/maths.h"
#include "core/conv.h"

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
void Place(CCamPath *p, int a, float s, int b)
{
    CMatrix m;
    m = p->m_pose.ToMatrix();
    CVec4 pos = Vec4Add(m.row[3], m.row[2] * s);
    PlaceAt(p, &pos, a, b);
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
