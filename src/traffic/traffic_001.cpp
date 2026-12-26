// Traffic-TU car helpers (config/tu_split.csv tu 380, 0x120800-0x121BC0). Placeholder names.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include <string.h>
#include "core/conv.h"
#include "core/random.h"
#include "traffic/carview.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/playercar.h"
#include "traffic/c_vt_003b1188.h"

// The file's own constants, in the game's order (row 376 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krTowRestLength     = 0.3f;
const float krFlippedCos        = -0.1736f;                             // cos 100 degrees
const float krAlignedCos        = 0.9848f;
const float krTowSpring         = 80000.0f;
const float krTowDamping        = 1000.0f;
const float krTowSlack          = 0.3f;
const float krTowBreakDistance  = 1.2f;
const float krTowMaxLift        = 1.0f;
const float krTowRollResistance = 0.25f;

const float krTowBreakSq = krTowBreakDistance * krTowBreakDistance;     // 0x005A8094 1.44

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants376(float r) { return r * krTowRestLength + r * krFlippedCos + r * krTowSpring + r * krTowDamping; }


// 0x1270D0 (this=ESI, a=EAX, dir and dist on the stack, ret 8; physics_001.cpp)
// 0x115130 (surfaces.cpp, stdcall)

// esc663/esc665: PoolCarUpdate (aligned) calls 0x123000 directly, as the game does. Wrapping this call (and
// playercarrumble's) gave BindMgrObj 0x1069C0 its registers but took DetachPart 0x125A50's stack `car` away; the
// cut that satisfies both is below 0x123000, at its and DetachPart's CarMgrFind calls (docs/research/batches/esc665.md).

// The tow hitch record a car points to at +0x13A0 (read by PoolCarUpdate's tow link).
struct STowHitch
{
    char         pad0[0x16A4];
    const CVec4 *m_front;               // +0x16A4 hitch point used while this car is the trailer (mode 1)
    const CVec4 *m_rear;                // +0x16A8 hitch point at the rear
    char         pad16AC[0x16BC - 0x16AC];
    char         m_mode;                // +0x16BC
};
struct CImpactBody;
float __stdcall Func_10F8D0(CImpactBody *a, CImpactBody *b, const CVec4 *pa, const CVec4 *pb, const CVec4 *vel,
                            const CVec4 *n, float e, CVec4 *out);   // 0x0010F8D0 (vehicle_r370.cpp; a=ECX, b=EAX)

// The probe vectors are 16-byte aligned 3-vectors (Func_1270D0 reads them as CVec4s), as in physics_001.cpp.
struct __declspec(align(16)) CVec3A : CVec3 { CVec3A(float a, float b, float c) : CVec3(a, b, c) {} };

// FUNCTION: 0x00120800
// The flag goes to CarMgrCall's bool unconverted (`mov ecx,[ebp+8]; push ecx`): the game's parameter is a bool;
// the shared declaration (carview.h, playercarrumble's stand-in) still says int, so it is read as one here.
void CCarView::Func_120800(int arg)
{
    CVec3A dir(0.0f, -1.0f, 0.0f);
    CVec3A a(0.5f, 1.0f, 0.5f);
    Func_1270D0(a, &dir, 100000.0f);
    Func_1253C0(0);
    CarMgrCall(&g_carMgr, this, 0, *(bool *)&arg);
}

// FUNCTION: 0x00120880
void DampRowVelocity1(CCarView *a, CCarView *b)
{
    float d = a->m_matrix->row[1].Dot(a->m_E0);
    CVec4 t = a->m_matrix->row[1] * d;
    t = t * 2.0f;
    a->m_E0 -= t;
    float e = b->m_matrix->row[1].Dot(b->m_E0);
    CVec4 u = b->m_matrix->row[1] * e;
    u = u * 2.0f;
    b->m_E0 -= u;
}

// FUNCTION: 0x00120990
void DampRowVelocity2(CCarView *a, CCarView *b)
{
    float d = a->m_matrix->row[2].Dot(a->m_E0);
    CVec4 t = a->m_matrix->row[2] * d;
    t = t * 1.5f;
    a->m_E0 -= t;
    float e = b->m_matrix->row[2].Dot(b->m_E0);
    CVec4 u = b->m_matrix->row[2] * e;
    u = u * 1.5f;
    b->m_E0 -= u;
}

// FUNCTION: 0x00120aa0
void FixSideVelocity(CCarView *a, CCarView *b)
{
    float d = a->m_matrix->row[0].Dot(a->m_E0);
    CVec4 t = a->m_matrix->row[0] * d;
    t = t * 1.5f;
    a->m_E0 -= t;
    float e = b->m_matrix->row[0].Dot(b->m_E0);
    CVec4 u = b->m_matrix->row[0] * e;
    u = u * 1.5f;
    b->m_E0 -= u;
}

// FUNCTION: 0x00120ec0
void CopySnapshot(const CCarSnapshot *src, CCarSnapshot *dst)
{
    CCarSnapshot &r = *dst;
    const CCarSnapshot *p = src;
    r.m_vec[0] = p->m_vec[0];
    r.m_vec[1] = p->m_vec[1];
    r.m_vec[2] = p->m_vec[2];
    r.m_vec[3] = p->m_vec[3];
    for (int i = 0; i < 6; i++)
        r.m_40[i] = p->m_40[i];
    r.m_58 = p->m_58;
    r.m_59 = p->m_59;
    r.m_5A = p->m_5A;
    r.m_5B = p->m_5B;
    memcpy(r.m_5C, p->m_5C, sizeof(r.m_5C));
}

// h3d 83 -> MATCH: (1) the harness VelocityAt is the real body: the stand-in's CONV_STACK(p) made pa / pb escape (90 -> 47
// together with (2)); (2) the closing velocity vb - va is its own vector, so vb shares the calls' return slot; (3) j is
// declared with the other vectors (47 -> 9): it escapes into operator-'s asm, so it lives through its whole scope;
// (4) a reference local for the last m_force[4] add keeps its store above the speed compare (9 -> 3); (5) two adjacent
// `if (!m_242C)` guards instead of a nested one (3 -> 0, AL for CL).
// h1d 89 -> 83: 0x123000 is called as the member CVehicle::CrashStep (h1c), not as a __fastcall with a dummy EDX.
// FUNCTION: 0x00120f30 ?PoolCarUpdate@@
// Slot 0 of C_vt_003B11EC (C_vt_003B11EC::V00 in symbols.csv), this=ECX, dt on the stack, ret 4: __fastcall with an
// unused EDX gives the same frame.
// The per-frame update of a crashed traffic car (a pool car set up by InitCrashRecord 0x120BA0): keeps the
// "in a section" state +0x242C in step with the section byte +0x216 (leaving: reset 0x104840; entering: forces
// cleared 0x1213C0), sets the settled flag +0x20E for itself and its tow partner (+0x2424), then runs the wreck
// step 0x123000. esc464: the tow link block (+0x2428 == 1, 0x121051-0x121383: spring between the car's and its
// trailer's hitch points, ReleaseTowed 0x121400) is drafted from the disassembly (928 -> 275): vector copies as
// `.v` assignments (movaps; the default CVec4 copy is integer moves), call results copied out of the return slot
// (`pa.v = TransformPoint(..).v`), the entry as two full conditions; harness: real out-of-line vector bodies and
// VelocityAt/Func_10F8D0/0x123000 stand-ins in traffic_001.tow.cpp, PoolCarUpdate pinned (vtable slot, ECX).
// esc465 (275 -> 89): the real Func_10F8D0 body in traffic_001.tow.cpp (conv SAME); the game calls even the
// tiny vec4.h inlines here (operator*= 0x115C0, Dot 0x13C60, LengthSq 0x38BC0, operator- 0x11570) = the body
// is under `#pragma inline_depth(0)`, with operator+= written as _mm_add_ps and maths.h Abs as inline asm on a
// named copy; imp.y from two named locals (else `x*-1000 + y` folds into `y - x*1000`); the m_speed test
// re-reads the partner pointer; Dot is this=self row, o=other row.
// Slots: {imp, n} 0x40, {call return slot, vb, closing} 0x10, {pb, v} 0x20, diff 0x30, pa 0x50, j 0x60, a 0x70,
// b 0x80, va 0x90. ptrescape.py does not see CONV_STACK escapes (f10a's "not a harness effect" was wrong).
#pragma inline_depth(0)
void __fastcall PoolCarUpdate(CCarView *self, int, float dt)
{
    char *car = (char *)self;
    if (!car[0x210])
        return;
    // esc464: two full conditions (the game re-tests +0x242C when the first one's second half fails)
    if (car[0x242C] && (signed char)car[0x216] == -1) {
        car[0x242C] = 0;
        car[0x1353] |= 3;
        Func_104840(0, (CPlayerCar *)car);
    } else if (!car[0x242C] && (signed char)car[0x216] != -1) {
        car[0x242C] = 1;
        ResetForces(self);
    }
    if (!car[0x242C]) {
        car[0x1353] |= 3;
        Func_104840(0, (CPlayerCar *)car);
    }
    if (!car[0x242C])
        return;
    char *partner = *(char **)(car + 0x2424);
    if (partner) {
        if ((signed char)car[0x216] != -1 && (signed char)partner[0x216] != -1) {
            car[0x20E] = 0;
            partner[0x20E] = 0;
        } else {
            car[0x20E] = 1;
            partner[0x20E] = 1;
        }
        if (!car[0x20E] || !(*(char **)(car + 0x2424))[0x20E]) {
            car[0x20E] = 0;
            (*(char **)(car + 0x2424))[0x20E] = 0;
        }
    } else {
        car[0x20E] = (signed char)car[0x216] == -1;
    }
    if (self->m_2428 == 1) {
        // esc464: the tow link (0x121051-0x121383): a spring between the hitch points of the car and its trailer.
        CVec4 imp;
        imp.x = 0.0f;
        imp.y = 0.0f;
        imp.z = 0.0f;
        const STowHitch *hitch = *(const STowHitch **)(car + 0x13A0);
        CVec4 a;
        bool towing;
        if (hitch->m_mode == 1) {
            a.v = hitch->m_front->v;
            towing = false;
        } else {
            a.v = hitch->m_rear->v;
            towing = true;
        }
        CCarView *other = self->m_towed;
        CVec4 b;
        b.v = (*(const STowHitch **)((char *)other + 0x13A0))->m_rear->v;
        CVec4 pb, pa, va, vb;               // results copied out of the return slots with movaps
        CVec4 j;                            // the impulse
        pb.v = TransformPoint(*other->m_matrix, b).v;
        pa.v = TransformPoint(*self->m_matrix, a).v;
        va.v = ((CPlayerCar *)self)->VelocityAt(&pa).v;
        vb.v = ((CPlayerCar *)other)->VelocityAt(&pb).v;
        float d;
        if (!towing) {
            d = pa.y - (pb.y + 0.5f);
            float damp = va.y / dt * -1000.0f;
            float spring = (d - krTowSlack) * -80000.0f;
            imp.y = damp + spring;
            ((CCarEntity *)self)->ApplyImpulse(imp, pa);
        } else {
            d = pa.y - pb.y;
        }
        CVec4 diff;
        diff.v = _mm_sub_ps(pa.v, pb.v);
        if (!IsNearZero(diff)) {
            CVec4 n;
            n.v = diff.v;
            n.Normalise();
            CVec4 closing;
            closing.v = _mm_sub_ps(vb.v, va.v);
            Func_10F8D0((CImpactBody *)self, (CImpactBody *)other, &pa, &pb, &closing, &n, 0.0f, &j);
            j.v = (-j).v;
            j.y = 0.0f;
            diff *= 0.5f;
            diff.y = 0.0f;
            other->m_force[4].v = _mm_add_ps(other->m_force[4].v, diff.v);
            diff.v = (-diff).v;
            CVec4 &force = self->m_force[4];
            force.v = _mm_add_ps(force.v, diff.v);
            if (5.0f > self->m_speed && (*(CCarView **)(car + 0x2424))->m_speed > 5.0f) {
                CVec4 v = self->m_vel;
                v *= 5.0f;
                ((CVehicle *)self)->SetVelocity(v);
            }
        }
        float up = self->m_matrix->row[2].Dot(other->m_matrix->row[2]);
        if (-0.1736f > up)
            DampRowVelocity1(self, other);
        if (!towing && -0.5f > up)
            self->ReleaseTowed();
        if (krAlignedCos > self->m_matrix->row[1].Dot(other->m_matrix->row[1])) {
            FixSideVelocity(self, other);
            DampRowVelocity2(self, other);
        }
        if (LengthSq(diff) > krTowBreakSq)
            self->ReleaseTowed();
        else {
            float ad = d;                   // maths.h Abs written out (a call under depth 0); fabsf / (float)fabs: 89 -> 126 (w61c)
            __asm fld ad
            __asm fabs
            __asm fstp ad
            if (ad > krTowMaxLift)
                self->ReleaseTowed();
        }
    }
    ((CVehicle *)car)->CrashStep(dt);
}
#pragma inline_depth()

// FUNCTION: 0x001213a0 ?Func_1213A0@C_vt_003B11EC@@QAEXXZ
void C_vt_003B11EC::Func_1213A0()
{
    V03();
}

// FUNCTION: 0x001213b0 ?Func_1213B0@C_vt_003B11EC@@QAEXXZ
void C_vt_003B11EC::Func_1213B0()
{
    if (m_armed)
        ((C_vt_003B1188 *)this)->Reset();
}

// FUNCTION: 0x001213c0
void ResetForces(CCarView *car)
{
    bool was = car->m_242C != 0;
    car->m_force[0].v = _mm_setzero_ps();
    car->m_force[1].v = _mm_setzero_ps();
    car->m_force[2].v = _mm_setzero_ps();
    car->m_force[3].v = _mm_setzero_ps();
    car->m_force[4].v = _mm_setzero_ps();
    if (!was) {
        car->m_1353 |= 3;
        Func_104840(0, (CPlayerCar *)car);
    }
}

// FUNCTION: 0x00121400
void CCarView::ReleaseTowed()
{
    m_2428 = 0;
    if (m_towed) {
        float f = m_towed->m_speed * krTowRollResistance;
        if (f > m_speed) {
            CVec4 v = m_vel;
            v *= f;
            ((CVehicle *)this)->SetVelocity(v);
        }
        m_towed->m_towed = 0;
        m_towed = 0;
    }
}

// FUNCTION: 0x001214a0
// esc144: ClearState writes m_74..m_80 through an `int *` (carview.h); member stores sank them above 54/58/40 (32 -> MATCH).
bool CGearbox::Init(CCarView *owner)
{
    ClearState();
    m_count = 0;
    while (m_ratio[m_count] > 0.0f && m_count < 6)
        m_count++;
    ClearState();
    m_8C = 0.0f;
    m_88 = 0.0f;
    m_90 = owner;
    return true;
}

extern float g_breakerRandScale;        // 0x0054F46C
// g4: the generator step with a read back from the object (0x121560: 0; r.Int() 2). No reference to g_breakerRandScale: one
// `const T &` read of a global escapes it for the whole program (it cost 0x183140 and 0x184BE0 in the link).
static __forceinline float RandStep(CRandom *r)
{
    r->a = (r->a << 16) + (r->a >> 16);
    r->a += r->b;
    r->b += r->a;
    return (float)(unsigned)r->a * g_breakerRandScale;
}
extern float g_engineIdleTune[2];       // 0x0041A4F8 (16.0 idle jitter, 0.1 idle margin)

template <class T> static inline T &At(void *p, int off) { return *(T *)((char *)p + off); }

// h3d (38 holds, 28 forms): the clamp as an inlined Approach(float &, ..) helper (7 bodies), up / dn stepped through a
// `float &` or pointer: same code; negated tests 44, `up < w - m_result` 77, the clamp written in both arms of the gear
// test 84, only `up += m_result` in both arms 54.
// h8v 38 -> 2: `float w = wheel; w *= m_final * m_ratio[gear - 1];` in two statements gives up / dn the game's XMM1 / XMM2 in the
// clamp (splitting `limit` or the breaker arm's `w` the same way does it too: one more float copy anywhere above turns the
// register order). The two rows left are the limit / w reload order f29a found to be a harness artifact.
// FUNCTION: 0x00121560
// (i4v: MATCH in the harness too, the random scale through RandStep (g4). History, was NONMATCHING in the harness only (2), 0 in the whole-program relink since h8v; f16a 58 -> 38: (1) the boost-range block reads the racer's member object
// through ONE pointer local (`state = racer + 0x10D0`, fields +0xC / +0xF0 / +0x121): VC folds the offsets back
// onto the racer (`[eax+0x10dc]`) and leaves the game's dead `add eax, 0x10d0` in front of `test cl,cl` (58 -> 46);
// (2) the downshift arm stores the int m_80 = gear - 1 BEFORE the float m_58 = 0.35f in source: VC still emits the
// float store first but the `dec eax` moves above it as in the game (46 -> 38). The up/dn clamp is now the plain
// `if (up + m_result < w) .. else if (w < m_result - dn) .. else` chain (same code as the old `up += m_result`
// form). Left: up/dn in XMM1/XMM2 with `addss xmm1,[m_result]` in the game (ours XMM2/XMM3 and the sum in a new
// XMM1; no change: operand order, At<float>(this, 0x54), a by-value RevApproach(rev, target, up, dn) helper) and
// the limit (XMM4) / w (XMM0) reload order around `fstp [revCur]` after the rng.Float() arms (no change: `limit`
// declared before `w`, `-1.0f * (w / limit)`; `gear--` before the stores: no change for (2)).
// f18b (38 holds; 20 forms, specs build/agent_f18b/gb1..gb3.py, every one the SAME code): the clamp does not react
// to its own source form. Tried: `hi` / `lo` locals, `m_result += up` / `-= dn`, `up += m_result` with `w > up`,
// `up = 45; if (!boost) up = 15;`, a `rev` local or `float *rev = &m_result`, `dn` declared first, up/dn or limit
// declared at the top of the function, a `float rate[2]` pair, a `target` copy of w, `w > ..` compare spellings;
// and to stop a shared m_result load: the first compare through At<float>(this, 0x54) / a local / swapped
// operands, `m_40 = m_38` as an int member copy, the generator through a `CRandom *` local. Reading: ours loads
// m_result into a new register (XMM1) and adds `up`, so up and dn sit one register higher; the game adds the
// memory operand into up's own register. Since no local form moves it, the cause is outside the clamp (not found).
// f29a (38 holds; specs build/agent_f29a/gb1.py, gb2.py; docs/research/batches/f29a.md): (1) the limit / w reload
// order around `fstp [revCur]` is a HARNESS artifact: the w41 whole-program link has the game's order there and
// scores 36 with the clamp rows only (tools/dllcmp.py 0x121560 Step@CGearbox build/ltcgfull_w41 --game --mask);
// object order in the harness link (driver or stand-ins first) does not flip it, the stand-in for 0x48760 is
// already the real body. Do not tune the source for those two rows. (2) the clamp, same code (38): `up +=
// m_result; if (up < w) ..` (checked row by row: VC still loads m_result into a new XMM1 and adds up), the w22d
// form, `w *= ..` / `w = w * (..)` in the breaker arm, `pedal = w / limit; pedal *= -1.0f`, `-1.0f * w / limit`,
// `limit` or `up, dn` declared before w. Worse: `-(w / limit)` 140, a second variable `target = w` for the rev
// target (copied before or after the limit chain: 155 / 114, w loses the wheel parameter's slot).
// w22d 548 -> 58: branch arms in the game's layout, the same inverted-if rule as
// w12d: the rev-limit arm (`m_result >= limit - 0.001f`: the revCur/20.0f/pedal block) is the FIRST arm (548 -> 246,
// the game's `comiss; jb` jumps to the revMax arm placed last); `if (boost) limit *= 1.1f; else if (m_70) limit *=
// 1.05f` (boost first); the knee test `if (m_result < m_knee1) .. else if (m_knee2 < m_result) <slope> else 1.0f`
// (load = 1.0 is the last arm); the up/dn clamp `if (up < w) m_result = up; else { dn = m_result - dn; if (w < dn)
// m_result = dn; else m_result = w; }` (two stores, no select); the upshift's `w` computed before the m_80/m_5C/
// m_58 stores and without a `ratio` local; a product with a register-held parameter written parameter-first:
// `wheel * (m_final * m_ratio[gear - 1])`, `pedal * (revCur * 0.10471976f)` (the game multiplies the memory pair
// first, the parameter last; `a * b * wheel` made VC multiply the register first: 76 -> 58); left (all register
// numbering / scheduling): `up`/`dn` in XMM1/XMM2 in the game, ours XMM2/XMM3 with the m_result load in XMM1
// before the `addss` (no source form moved it: `up = m_result + up`, declaration order), the limit/w reload order
// at 0x296, `dec eax` vs the 1.0f load in the downshift arm, and the game's dead `add eax, 0x10d0` (racer + 0x10D0,
// a member-object pointer) before `test cl,cl` in the boost-range block (our flag-first form 58, the inverted
// `if (!flag) { if (gap < range) .. } else ..` 89).
// esc459 726 -> 611: boost now arrives in EDI (convention SAME): the game tests `gear` BEFORE the rng.Float() call and
// calls it in each arm (x87 fmul/fsubr straight on ST0), so gear no longer lives in EDI across the call; g_frameTime
// escapes in the driver (the game reloads it after the m_8C store); branch arms in the game's order (boost first,
// revMax < 6000 first, t <= 0 first). Left: the game keeps pedal in XMM7 through the first half (ours reads its slot
// and hoists 1.0f into XMM7), mulss operand order of w (operand order in the source had no effect: 611 both ways).
// Older: boost arrived on the stack (game: EDI direct, this=ESI); the game keeps the 0.10472 constant, idle/down/shiftUp
// in XMM3/6/1/2 and pedal/wheel in XMM7/XMM5, ours allocates differently (about 350 diff lines).
// tried: driver call from a noinline helper outside the aligned frame, shiftUp hoisted, m_5C branch order as the game,
// rng re-derived per use (a CRandom& local took EDI), rng as a reference local.
// Engine/gearbox step: gear changes, engine speed and the drive force (returned in ST0). this=ESI, boost=EDI.
float CGearbox::Step(float pedal, float wheel, int boost, int autoBox)     // m16v: parameter order, see carview.h
{
    float &revCur = At<float>(this, 0x40);      // m_40 / m_38 hold floats here (rev limit current / base)
    const float &revMax = At<float>(this, 0x38);
    if (boost && pedal < 0.9f)
        pedal = 0.9f;
    int gear = m_80;
    if (gear == 1 && wheel < 0.0f)
        wheel *= 100.0f;
    float w = wheel;
    w *= (m_final * m_ratio[gear - 1]);
    float idle = m_idle * 0.10471976f;
    float down = m_down * 0.10471976f;
    float shiftUp = m_limit * 0.10471976f;
    if (gear == 0)
        w = pedal * (revCur * 0.10471976f);
    if (m_5C != 0) {
        float t = m_58 - g_frameTime;
        m_58 = t;
        if (t <= 0.0f)
            m_5C = 0;
        else
            pedal *= 0.1f;
    } else {
        if (m_70 == 0) {
            m_8C -= g_frameTime;
            float hold = m_88 - g_frameTime;
            m_88 = hold;
            if ((w < down && gear > 1 && pedal < 0.5f) || (w < down * 0.75f && gear > 1)) {
                if (m_8C <= 0.0f) {
                    m_80 = gear - 1;
                    m_58 = 0.35f;
                    m_5C = 1;
                    m_88 = 1.0f;
                }
            } else if (shiftUp < w && gear > 0 && gear < m_count && m_60 == 0 && hold <= 0.0f) {
                w = wheel * (m_final * m_ratio[gear - 1]);
                m_80 = gear + 1;
                m_5C = 1;
                if (boost) {
                    m_58 = 0.1f;
                    m_8C = 0.1f;
                } else {
                    m_58 = 0.35f;
                    m_8C = 1.0f;
                }
            }
        }
    }
#define rng (*(CRandom *)&m_68)             // re-derived at each use, as the original does
    gear = m_80;
    float limit = revCur * 0.10471976f;
    if (gear == -1)
        limit *= 0.8f;
    else if (gear != 0) {
        if (boost)
            limit *= 1.1f;
        else if (m_70 != 0)
            limit *= 1.05f;
    }
    float load;
    if (m_result >= limit - 0.001f) {
        if (revCur == revMax && !boost) {
            if (gear == 0)
                revCur = revMax - rng.Float() * revMax * 0.1f;
            else
                revCur = (revMax - rng.Float() * 50.0f) - 70.0f;
        }
        m_result -= 20.0f;
        pedal = (w / limit) * -1.0f;
        if (pedal > 0.0f)
            pedal = 0.0f;
    } else {
        revCur = revMax;
        float up, dn;
        if (gear == 0) {
            if (revMax < 6000.0f) {
                up = 22.5f;
                dn = 9.6f;
            } else {
                up = 45.0f;
                dn = 16.0f;
            }
            float r = RandStep(&rng);
            w = (r * 0.06f + 0.97f) * w;
        } else {
            dn = 8.0f;
            up = boost ? 45.0f : 15.0f;
        }
        if (up + m_result < w)
            m_result = up + m_result;
        else if (w < m_result - dn)
            m_result = m_result - dn;
        else
            m_result = w;
        float mph = m_90->m_speed * 2.2369363f;
        if (m_result < idle || mph < 1.0f) {
            if (m_result <= idle + g_engineIdleTune[1]) {
                float r = RandStep(&rng);
                m_result = r * g_engineIdleTune[0] + idle;
            }
            if (pedal <= 0.0f && (m_80 == 1 || m_80 == -1 || m_70 != 0)) {
                m_80 = 0;
                m_5C = 1;
                m_58 = 0.035f;
            }
        }
    }
    if (m_result < m_knee1)
        load = (m_result / m_knee1 + 1.0f) * 0.5f;
    else if (m_knee2 < m_result)
        load = ((limit - m_result) / (limit - m_knee2)) * 0.25f + 0.75f;
    else
        load = 1.0f;
    if (autoBox)
        load = 2.0f;
    if (m_80 == -1)
        load = (limit - m_result) / limit;
    if (boost) {
        CCarView *car = m_90;
        if (car->m_speed * 2.2369363f < At<float>(car, 0x13D4)) {
            char *state = At<char *>(car, 0x13F4) + 0x10D0;    // the racer's member object at +0x10D0
            float gap = At<float>(state, 0xC) - At<float>(state, 0xF0);
            if (At<char>(state, 0x121))
                load = m_boost + 1.0f;
            else if (gap < m_boostRange)
                load = (1.0f - gap / m_boostRange) * m_boost + 1.0f;
        }
    }
    float r = RandStep(&rng);
    return (r * 0.1f + 0.95f) * m_ratio[m_80 - 1] * m_torque * m_final * load * pedal;
#undef rng
}

// h5v (27 holds, 21 forms): plain `for` over the wheels 35, a volatile read of y with the for 46-50, the last arm as an
// else 28.
// FUNCTION: 0x00121b50
// j1v 27 -> MATCH: y volatile but read once through a plain pointer (divss [esp+4], and still a slot load on the else path), a
// plain `for` over m_ratio[i - 1] inside the count guard, and k as the outer factor (the loop loads m_ratio first). The
// notes below are the history.
// Convention here: this=ECX, x=XMM2, y on stack, ret 4. Ours: this=EDX (loop pointer takes ECX), y loaded to a register before the divss instead of used as a memory operand.
// Game body: count read first (cmp edx,eax before push esi), count RELOADED in each loop iteration (esi), pointer walks in EDX, loop entered by jmp.
// tried: stack y via CONV_STACK/volatile, a,b dummy float params to put x in XMM2 (works), y reused as the loop variable, while vs do-while, for(;i<m_count;) with indexed m_ratio (this->EAX, worse)
// esc230: returns the gear index it stopped at (EAX; the callers 0x105AA0 and 0x1204C0 store it). The B3_MVP-only
// second name SelectGear (a trap in the final link) is gone.
// esc680 45 -> 27: the loop bound re-read through MATCH_VOLATILE gives the game's reload (`mov esi,[ecx+0x84]` per
// iteration) and with it the game's registers: the entry count dies in EDX, the pointer walks in EDX and `this`
// arrives in ECX (it was ESI here and in the whole program, where the callers 0x1204C0 / 0x105AA0 then homed their
// own `this` in EDI: `lea esi,[edi+0x1448]` for the game's `lea ecx,[esi+0x1448]`). Left: `divss xmm2,[esp+4]`
// (ours loads y first; plain y arrives in XMM0 = 38, CONV_STACK(y) shares one load = 45) and the game's
// `movss xmm0,[edx]; mulss xmm0,[ecx+0x20]` operand order (ours loads m_final first in every spelling tried).
// f11a (tried, not kept): y as a one-member POD by value (`struct { float v; }`, esc688) gives the game's
// `divss xmm2,[esp+4]` and, with the else-path read through a MATCH_VOLATILE float, 27 -> 6 (only the multiply's
// operand order left). Not kept: the callers (0x105AA0, 0x1204C0) must pass `*(PodType *)&m_9F0` to keep their
// MATCH (a local `{ m_9F0 }` copy loads the float and stores it back and loses both), which is not plausible
// source, and the second MATCH_VOLATILE is not the one form that matches.
// f38r (66 forms, docs/research/batches/f38r.md): a plain `for (i = 1; i < m_count; i++)` over `m_ratio[i - 1]`
// with no guard `if` gives the count reload, the `jmp` into the loop and the game's `movss xmm0,[edx]; mulss
// xmm0,[ecx+0x20]` order by itself (35 with y in XMM0), so the volatile count is not the original's. y stays on
// the stack by itself only when its two uses sit in different arms (`if (m_count > 1) { for (..) v = m_ratio[i -
// 1] * m_final * (x / y); } else v = y;`: 18, no volatile, but the division lands after the `jle` and x arrives
// in XMM1, a convention difference the callers would pay for: not kept). Open: what keeps y off XMM0 with the
// division in the entry block. Neutral for it: a one-float struct, reference / pointer locals, `x /= y`, k
// before limit, (y, x) order, a memory argument or a second call in the driver. The dummy a / b parameters are
// not needed for x = XMM2 (`Select(float x, float y)` scores the same in every form; carview.h merge item).
int CGearbox::Select(float a, float b, float x, MATCH_VOLATILE float y)   // MATCH_VOLATILE: y stays in its stack slot and is re-read on the else path, as the game
{
    float limit = m_limit * 0.10471976f;
    float k = x / *(const float *)&y;       // a plain read of the slot: the division takes it as its memory operand
    int i = 1;
    float v;
    if (m_count > 1) {
        for (; i < m_count; i++) {
            v = k * (m_ratio[i - 1] * m_final);
            if (!(limit < v))
                break;
        }
    } else {
        v = y;
    }
    m_result = v;
    return i;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
float g_engineIdleTune[2] = { 16.0f, 0.1f };             // 0x0041A4F8
// ==== end of data ====
