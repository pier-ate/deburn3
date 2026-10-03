// Camera tuning and replay keyframes (config/tu_split.csv tu 447, 0x15DC60-0x163DF0). Only the
// small functions are decompiled so far. Placeholder names.
#include <xmmintrin.h>
#include "audio/sound3d.h"
#include "camera/cameratuning.h"
#include "core/maths.h"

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

// FUNCTION: 0x00162a30  (NONMATCHING: the game calls the out-of-line CQuatPos::ToMatrix (0x13E50) and keeps `p` directly in ESI; ours inlines ToMatrix (and takes p on the stack); tried: pose by value, Vec4Add vs expression; inline_depth(0) also out-lines the vector operators)
void Place(CCamPath *p, int a, float s, int b)
{
    CMatrix m = p->m_pose.ToMatrix();
    CVec4 pos = Vec4Add(m.row[3], m.row[2] * s);
    PlaceAt(p, &pos, a, b);
}

// FUNCTION: 0x00162ef0  (NONMATCHING: same two-branch shape, but the game takes the subject in EAX and the camera object directly in ESI (never written); ours takes it in ECX and copies it to ESI; tried: free function vs member, two stand-in shapes for 0x162F60)
void CCamCtl::Select(CShotSubject *s)
{
    if (0.1f > s->m_timer) {
        CVec4 pos;
        pos = s->m_live->m_pos;
        Emit(this, &pos, s);
    } else {
        CVec4 pos = s->m_cached;
        Emit(this, &pos, s);
    }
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

// FUNCTION: 0x001633f0  (NONMATCHING: same call chain, but the game receives the object in EAX and the context directly in ESI (never written), ours takes the context in EAX and copies it to ESI; also differs in the stand-in conventions of 0x175570/0x173790/0x1632E0; tried: 6 parameter orders, free function vs member)
unsigned KeyUpdate(CKeyObj *o, unsigned arg, CKeyCtx *ctx)
{
    unsigned idx = o->m_18C8;
    CKeyHandle *h = KeyLookup(idx, o->m_18C4, &idx, ctx);
    float f = h->Score((unsigned short)idx, ctx);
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
