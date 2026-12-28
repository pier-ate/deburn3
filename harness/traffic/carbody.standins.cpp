// Stand-ins for the callees of src/traffic/carbody.cpp that live in other TUs.
#include <string.h>
#include "common/pin.h"
#include "core/conv.h"
#include "traffic/carview.h"
#include "audio/trackaudio.h"
#include "audio/sound3d.h"
#include "traffic/carbody.h"
#include "race/flowrecord.h"
#include "ai/airoad.h"
#include "fx/fxtypes.h"
#include "vehicle/carentity.h"

static int g_s, g_s2, g_s3, g_sh;
static int Sink(int x) { return g_s += x; }
static int (*volatile g_clob)(int) = Sink;
static CVec4 *volatile g_esc;

// 0x11A720: fwd=EAX, up=ECX, out matrix on the stack; builds a matrix in an aligned frame.
CMatrix LookAt(const CVec4 &fwd, const CVec4 &up)
{
    CMatrix r, out;
    g_s = (int)&fwd;
    g_s2 = (int)&up;
    g_esc = &r.row[0];
    g_clob(1);
    out.row[0] = r.row[0];
    g_clob(2);
    out.row[1] = r.row[1];
    return out;
}

// 0x111340: stdcall, four stack arguments; returns a car.
CCarView *__stdcall AddBodyPart(CCarMgr *mgr, CCarView *car, int a, int b)
{
    CONV_STACK(mgr); CONV_STACK(car); CONV_STACK(a); CONV_STACK(b);
    g_clob(1);
    return car;
}

// 0x106F20: this=EAX.
void CCarView::StartLoosePart() { g_s = (int)this; g_clob(1); }

// 0x125100 CSlotCar::FireAirRamWithDirection is the real body (src, m15); its callees:
// 0x106500 CCarEntity::ApplyImpulse: this=EAX, force=ECX, point on the stack, ret 4.
__declspec(noinline) void CCarEntity::ApplyImpulse(const CVec4 &force, const CVec4 &point)
{
    CONV_STACK(point);
    g_s = (int)this;
    g_s2 = (int)&force;
    g_s3 = (int)&point;
    g_clob(1);      // esc186: kept: the game's leaf writes this->m_force/m_torque; LEAF_CLOBBER (no store) cost 0x125100 13->118, 0x125380 MATCH
}
// 0x151490: pos=EAX, flag=CL, this and t on the stack, ret 8.
__declspec(noinline) void CTrackAudio::PlayAirRam(const CVec3f *pos, float t, bool flag)
{
    CONV_STACK_THIS(); CONV_STACK(t);
    g_s = (int)pos;
    g_s2 = flag;
    g_s3 = (int)t;
    g_sh = (int)this;
    g_clob(1);
}

// 0x14FC30: this=EAX, type=ECX, two stack arguments, ret 8.
void CTrackAudio::PlayPartRemove(int type, const CVec4 *pos, float t)
{
    CONV_STACK(pos); CONV_STACK(t);
    g_s = (int)this << type;
    g_clob(1);
}

// 0xFF160: a=EAX, b=ECX, result in XMM0.
// AngleBetween: the real header inline (core/anglebetween.h, an out-of-line COMDAT; esc229); its callee:
__declspec(noinline) float ClampedDotR(const CVec4 &b, const CVec4 &a) { return ClampF(b.Dot(a), -1.0f, 1.0f); }

// 0x40AE0 (ret 4): normalises the look rows in place.
void __stdcall NormaliseLook(CMatrix *m)
{
    CONV_STACK(m);
    g_esc = &m->row[0];
    g_clob(1);
}

// 0x108F90: m=EAX, caller-pop; transposes in place.
void Mat3Transpose(CMat3 *m)
{
    g_esc = &m->row[0];
    g_clob(1);      // esc186: kept: LEAF_CLOBBER and the real body + LEAF_CLOBBER both cost 0x121EB0 16->20
}

// 0x109040: a=EDX, b on the stack, return slot in EAX, ret 4 (a leaf: a 3x3 product).
// esc225: a COMDAT copy of the real body (inline __declspec(noinline)) cost 0x121D70 MATCH (48) and
// 0x121EB0 16 -> 42 here, although the src copy is a COMDAT now; this plain stand-in stays.
// esc368: out-pointer form (out=EAX, a=EDX, b on the stack, returns out), like the src definition.
CMat3 *__stdcall Mat3Mul(CMat3 *out, const CMat3 &b, const CMat3 &a)
{
    CONV_STACK(b);
    g_s3 <<= g_sh;                    // busy ECX at entry so a lands in EDX
    // The real body uses XMM0-XMM6 only, but LTCG must not keep a caller's value in XMM7 across this
    // stand-in either: ResetPartRecord 0x121D70 rematerialises its 0.0f after the calls.
    __asm xorps xmm7, xmm7
    CMat3 r;
    for (int i = 0; i < 3; i++) {
        float x = b.row[i].x, y = b.row[i].y, z = b.row[i].z;
        r.row[i].v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(a.row[0].v, _mm_load1_ps(&x)),
                                           _mm_mul_ps(a.row[1].v, _mm_load1_ps(&y))),
                                _mm_mul_ps(a.row[2].v, _mm_load1_ps(&z)));
    }
    memcpy(out, &r, sizeof(CMat3));
    return out;
}

// 0x109270: slot on the stack, ret 4; returns true (rigidbody.cpp, not decompiled).
struct CLooseProp;
static void (*volatile g_fp109270)();
bool __stdcall PrepareCollidingBody(CLooseProp *s)
{
    CONV_STACK(s);
    g_fp109270();
    return true;
}

// 0x109E40: this=ECX.
void CB3CollidingBody::Reset() { g_s = (int)this; g_clob(1); }
typedef void (CB3CollidingBody::*PFN_VtReset)();
PIN_METHOD(CB3CollidingBody, Reset, PFN_VtReset);

// 0x12FEE0: this=EAX, two stack arguments, ret 8.
void CPartEffects::Reset(CCarDef *def, CCarDamage *damage)
{
    CONV_STACK(def); CONV_STACK(damage);
    g_s = (int)this;
    g_clob(1);
}

// 0x164080: this=EDI, car on the stack, ret 4.
void CB3CrashAnalyser::AddCollidingBody(CCarEntity *car)
{
    CONV_STACK(car);
    int k = g_s3;
    g_clob(1);
    g_s3 = k + m_slot;
    g_clob(2);
    g_s3 = k + m_numEntries;
    g_clob(3);
    g_s3 = k + car->m_racerIndex;
}

// 0xFF270 Orthonormalise (matrix=ESI; PartIntegrate 0x122270 calls it with the matrix in ESI).
// esc225: the original is an aligned frame (`and esp,-16`) keeping m in ESI; the old one-store body
// built with m on the stack (standinaudit --conv).
// esc416: net/orthonormalise_real.h here (0x2D5 bytes, ESI, as the game) changed no score: kept.
// esc426: 0x1318F0 SCarPartFx::Prepare (fx=EAX, def and damage on the stack, ret 8, aligned frame).
// It was undefined here (opaque cdecl call under /FORCE:UNRESOLVED), so BindModel's call set-up differed.
#include "common/align.h"
#include "physics/cardamage.h"
bool SCarPartFx::Prepare(SCarDefinition *def, SCarDamage *damage)
{
    CONV_STACK(def); CONV_STACK(damage);
    ALIGN_NEED();
    g_s = (int)this;
    g_clob(1);
    return true;
}

void CMatrix::Orthonormalise()          // esc564: a CMatrix member (this=ESI)
{
    CMatrix *m = this;
    CVec4 t = m->row[0];
    g_esc = &t;
    g_clob(1);
    m->row[0] = t;
    g_clob(2);
    m->row[1].y = 1.0f;
}

// esc465: 0x10C3B0 SignedAngleAbout (crashprops.cpp): a=EAX, b=ECX, axis on the stack; aligned frame
// (the physics/partdamage stand-in's form). Undefined before: an opaque cdecl call in UpdateHingedPart.
#include "vehicle/crashprops.h"
static float g_angSink;
float SignedAngleAbout(const CVec4 *a, const CVec4 *b, const CVec4 *axis)
{
    CONV_STACK(axis);
    ALIGN_NEED();
    g_angSink = a->x + b->x;
    g_clob(3);
    return axis->x + g_angSink;
}

// esc465: 0xBFB50 LookBasis (dir=EAX, up=ECX, return slot in EBX; partdamage.standins.cpp's body). It was
// undefined here (unresaudit MISSING): an opaque cdecl call in UpdateHingedPart's kind-2 arm.
CMatrix LookBasis(const CVec4 &dir, const CVec4 &up)
{
    CMatrix m;
    m.row[2].v = dir.v;
    m.row[1].v = up.v;
    __m128 a1 = _mm_shuffle_ps(up.v, up.v, 0xC9);
    __m128 b1 = _mm_shuffle_ps(dir.v, dir.v, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    m.row[0].v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    m.row[0].Normalise();
    a1 = _mm_shuffle_ps(m.row[2].v, m.row[2].v, 0xC9);
    b1 = _mm_shuffle_ps(m.row[0].v, m.row[0].v, 0xD2);
    a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    m.row[1].v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    return m;
}

// esc465: 0x14FC80 CTrackAudio::PlayLargePartRemove (this=EAX, pos=EBX, t=XMM0). Undefined before.
static const CVec4 *volatile g_cuePos;
void CTrackAudio::PlayLargePartRemove(const CVec4 *pos, float t)
{
    // pos is EBX in the game; reading it after the call (callee-saved) sent it to the stack instead (591 vs 592)
    g_angSink = t;
    g_s3 = (int)this;
    int held = g_sh;                    // w49v: a held value ahead of pos (ESI/EDI taken -> pos homed in EBX)
    g_s2 = g_sh;
    g_clob(4);
    for (int r = 0; r < g_s2; r++)
        g_s += g_clob(r + held) + held;
    g_cuePos = pos;
    g_s = held;
    // t10: pos used twice after the call (or once + a loop + twice: the EBX recipe) homes it in ESI, not EBX,
    // and 0x126520 518 -> 532: not kept.
}
