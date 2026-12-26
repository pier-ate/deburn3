// Network player record (vtable 0x003AC6E8, 8 live instances at g_netSession+0x9A60, 0x4DB0 bytes)
// and the message helpers around it (config/tu_split.csv tu 364, 0xFF090-0x104410). Only the
// small functions are decompiled here so far. Names are placeholders.
#define OWN_g_localSlotA            // (b6x) config/inobject_keep.txt
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/inobject.h"
#include <string.h>
#include <math.h>
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"
#include "net/netvoice.h"
#include "core/conv.h"
#include "core/rdataconst.h"
#include "core/vec4.h"
#include "core/vec4init.h"
#include "core/matrix.h"
#include "core/anglebetween.h"  // AngleBetween 0xFF160 (header inline, out of line here)
#include "render/water.h"
#include "audio/trackaudio.h"
#include "audio/sound3d.h"   // g_slotCars, CSlotCar
#include "vehicle/vehiclesim.h"
#include "game/racers.h"
#include "game/raceobj.h"
#include "race/flowrecord.h"
#include "app/racetask.h"
#include "cg1/netclock.h"
#include "cg1/peerjoin.h"
#include "traffic/trafficcar.h"
#include "world/trafficnet.h"
#include "vehicle/entitytable.h"
#include "vehicle/crashprops.h"
#include "hud/racestate.h"
#include "audio/sfxplayer.h"
#include "gamemodes/modec.h"
#include "gamemodes/modes007.h"
#include "score/scoreprogress.h"
#include "debug/entitymgr.h"
#include "vehicle/collisionhull.h"   // Vec4Min, Vec4Max

// The file's own constants, in the game's order (row 359 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
extern const unsigned char kPositionBits[4] = { 16, 16, 16, 0 };  // 0x0039A5D0 bits per axis (a guess: no reader found)
extern const unsigned char kVelocityBits[4] = { 8, 8, 8, 0 };     // 0x0039A5D4
extern const unsigned char kSpinBits[4]     = { 8, 8, 8, 0 };     // 0x0039A5D8

const float krNetSteps = 255.0f / (2.0f * krPi);                        // (q18x: krTwoPi is not in this file's run) 0x005A3900 40.5845 angle to the byte of a packed pose
const float krByteStep = 1.0f / krNetSteps;                             // 0x005A3964 0.0246399 and back

// 0x005A3760: the lobby clock base (the front end's g_fe_5A375A+0x6 in onlinefe.h; a dword here).
#define g_netClockBase IN_OBJECT(g_netSession, 0x30de0, int *)  // 0x005A3760
unsigned short SeqDiff(unsigned short a, unsigned short b, unsigned short window);   // 0xFBE60 (net_009.cpp)

// 16-byte record copied out of a player (and out of other objects with the same field order).
struct SRec16
{
    int a, b, c, d;
};

// Any object holding a SRec16 at +0xD0 (only the layout is known).
struct SObjD0
{
    char   pad[0xd0];
    SRec16 rec;             // +0xD0
    SRec16 GetRec() const;
};

// The race snapshot's header (0x60 bytes), carried by message 0x12.
#include "game/snapshotin.h"                    // k2x: g_snapshotIn.header (0x004D5144)

#define NET_PLAYER_FIELD(p, type, off) (*(type *)((char *)(p) + (off)))
#define NET_MSG_AT_P(p, off) ((CNetMsgHeader *)((char *)(p) + (off)))

// The player a handler's message belongs to (null for the local one), as net_013.cpp's FindSender.
static __forceinline CNetPlayer *MsgPlayer(CNetSession *session, int id)
{
    if (id == session->m_localPlayerId)
        return 0;
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i] && session->m_players[i]->id == id)
            return session->m_players[i];
    return 0;
}

// FUNCTION: 0x000fd7d0 HandleFD7D0
// Second handler of message 6 (the player id is the header's `ack`, as in HandleMark): a player in state 2 goes to
// state 3 and is marked live. The session argument is not used; the game reads g_netSession.
void HandleFD7D0(int unused, CNetMsgHeader *msg, CNetSession *session)
{
    CNetPlayer *player = MsgPlayer(&g_netSession, msg->ack);
    if (player && player->m_4F0 == 2) {
        player->m_4F0 = 3;
        NET_PLAYER_FIELD(player, unsigned char, 0x4b0) = 1;
    }
}
void HandleFE100(CNetMsgHeader *msg, int unused, CNetSession *session);        // 0xFE100 (below)

// FUNCTION: 0x000ff090
// Componentwise absolute value (result slot in EAX, the vector pushed).
// HAND-ASM: 0xFF09A stores the mask to [esp+0xC] and reloads the pointer `mov esi,[ebp+8]` for
// `andps xmm0,[esi]`; VC 7.1 _mm_and_ps loads both operands into registers (esc18 t1.cpp f_absv).
CVec4 AbsVec(const CVec4 &a)
{
#if defined(_M_IX86)
    int mask = 0x7fffffff;
    CVec4 r;
    __asm {
        mov     esi, a
        movss   xmm0, mask
        shufps  xmm0, xmm0, 0
        andps   xmm0, [esi]
        movaps  r, xmm0
    }
    return r;
#else
    CVec4 r;
    r.v = _mm_andnot_ps(_mm_set1_ps(-0.0f), a.v);
    return r;
#endif
}

// FUNCTION: 0x000ff0e0
// Dot product of two unit vectors, clamped to [-1, 1] (a = EAX, b = ECX, result in XMM0).
// match_m36: declared (b, a) so the EAX operand is set up first at the call sites (ClampedDotR in trackaudio.h).
// g16: `extern inline` (COMDAT, esc514): SignedAngleAbout 0x10C3B0 spills its two normalised vectors to the stack
// across this call and reloads them (0x10C42F / 0x10C489), where a plain function let the whole-program link keep
// them in XMM3 / XMM4 (47 -> MATCH there; AngleBetween 0xFF160 and the other three callers unchanged).
extern inline __declspec(noinline) float ClampedDotR(const CVec4 &b, const CVec4 &a)
{
    return ClampF(b.Dot(a), -1.0f, 1.0f);
}

// CVec4::NormaliseFast (0xFF030) as the game inlines it here (vec4.h declares it out of line).
static inline float NormaliseFastInline(CVec4 &vec)
{
    __m128 a = vec.v;
    __m128 sq = _mm_mul_ps(a, a);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    len = _mm_rsqrt_ss(len);
    len = _mm_shuffle_ps(len, len, 0);
    vec.v = _mm_mul_ps(a, len);
    float r;
    _mm_store_ss(&r, len);
    return r;
}

// FUNCTION: 0x000ff160 AngleBetween
// Angle in degrees between two vectors (a = EAX, b = ECX, result in XMM0). A header inline
// (include/core/anglebetween.h), out of line in every caller: a COMDAT, so the callers assume it clobbers
// every XMM register (esc227: 0x17AEC0, 0x125D70; moved into the header by esc229).
HEADER_INLINE(float AngleBetween(const CVec4 *a, const CVec4 *b))

// Spherical blend of two matrices by t (angle optionally returned); result by value (hidden slot
// first on the stack), cdecl. Defined below (0xFF830).
CMatrix MatrixSlerp(const CMatrix &a, const CMatrix &b, float t, float *angleOut);
// a x b written out in place (statement macro: the game inlines the cross product in the degenerate
// cases only, while the main case calls CVec4::Dot / Vec4Cross / operator= out of line, so the
// function is built under inline_depth(0) and the inlined products are spelled out).
#define ORTHO_CROSS_TO(dst, a, b)                                                  {                                                                                  __m128 a1_ = _mm_shuffle_ps((a)->v, (a)->v, 0xC9);                             __m128 b1_ = _mm_shuffle_ps((b)->v, (b)->v, 0xD2);                             __m128 a2_ = _mm_shuffle_ps(a1_, a1_, 0xC9);                                   __m128 b2_ = _mm_shuffle_ps(b1_, b1_, 0xD2);                                   (dst)->v = _mm_sub_ps(_mm_mul_ps(a1_, b1_), _mm_mul_ps(a2_, b2_));         }

#pragma inline_depth(0)
// FUNCTION: 0x000ff270
// Whole function under inline_depth(0) with spelled-out cross products in the degenerate cases.
// Orthonormalises the rotation rows of the matrix in ESI. The rows are normalised first; a row of
// zero length is rebuilt as a cross product of the other two; otherwise the two rows least
// aligned (smallest |dot|) with the third are rebuilt from the cross products.
// esc564: a CMatrix member (core/matrix.h), as esc562 found from its caller 0x160080.
void CMatrix::Orthonormalise()
{
    // esc246 (ddc): the two lengths live in d.x/d.y (the game's [esp+0x10]/[esp+0x14] slots, reused for the
    // dots), the row pointers taken after each previous NormaliseLength, `0.0f < l` compares, and the
    // 3-way pick as plain nested if/else (no early returns or goto).
    CVec4 *r0 = &row[0];
    CVec4 d;
    d.x = r0->NormaliseLength();
    CVec4 *r1 = &row[1];
    d.y = r1->NormaliseLength();
    CVec4 *r2 = &row[2];
    float l2 = r2->NormaliseLength();
    if (0.0f < d.x) {
        if (0.0f < d.y) {
            if (l2 > 0.0f) {
                d.x = r1->Dot(*r2);
                d.y = r2->Dot(*r0);
                d.z = r0->Dot(*r1);
                d.v = AbsVec(d).v;
                if (d.y > d.x) {
                    if (d.z > d.x) {
                        *r0 = Vec4Cross(*r1, *r2);
                        r0->Normalise();
                        *r2 = Vec4Cross(*r0, *r1);
                        r2->Normalise();
                    } else {
                        *r2 = Vec4Cross(*r0, *r1);
                        r2->Normalise();
                        *r1 = Vec4Cross(*r2, *r0);
                        r1->Normalise();
                    }
                } else {
                    if (d.z > d.y) {
                        *r1 = Vec4Cross(*r2, *r0);
                        r1->Normalise();
                        *r0 = Vec4Cross(*r1, *r2);
                        r0->Normalise();
                    } else {
                        *r2 = Vec4Cross(*r0, *r1);
                        r2->Normalise();
                        *r1 = Vec4Cross(*r2, *r0);
                        r1->Normalise();
                    }
                }
            } else {
                ORTHO_CROSS_TO(r2, r0, r1);
                r2->Normalise();
                ORTHO_CROSS_TO(r1, r2, r0);
                r1->Normalise();
            }
        } else {
            ORTHO_CROSS_TO(r1, r2, r0);
            r1->Normalise();
            ORTHO_CROSS_TO(r0, r1, r2);
            r0->Normalise();
        }
    } else {
        ORTHO_CROSS_TO(r0, r1, r2);
        r0->Normalise();
        ORTHO_CROSS_TO(r2, r0, r1);
        r2->Normalise();
    }
}
#pragma inline_depth()

// FUNCTION: 0x000ff550
// Quaternion axis part from a 3x3 rotation (rows at +0x00/+0x10/+0x20): picks the largest
// diagonal element, builds the unnormalised (x, y, z) from it and normalises (w is left as is).
void MatrixToQuatAxis(CVec4 *out, const float *m)
{
    CVec4 q;
    if (m[0] > m[5]) {
        if (m[0] > m[10]) {
            q.x = (m[0] + 1.0f) * 2.0f;
            q.y = m[4] + m[1];
            q.z = m[8] + m[2];
            *out = q;
            out->NormaliseLength();
            return;
        }
    } else if (m[5] > m[10]) {
        q.y = (m[5] + 1.0f) * 2.0f;
        q.z = m[9] + m[6];
        q.x = m[4] + m[1];
        *out = q;
        out->NormaliseLength();
        return;
    }
    q.z = (m[10] + 1.0f) * 2.0f;
    q.x = m[8] + m[2];
    q.y = m[9] + m[6];
    *out = q;
    out->NormaliseLength();
}

// i1n: the parameter order (m, axis, angle, pos) is read from MatrixSlerp's argument set-up.
// FUNCTION: 0x000ff650 ?MatrixAxisAngle@@YAXPAUCMatrix@@PAUCVec4@@PAM1@Z
// Axis, angle (degrees) and translation of a matrix (axis = EAX, angle on the stack, pos = EDI,
// m = ESI): the axis is the antisymmetric part of the rotation, the angle atan2(|axis|, trace-1);
// a near-zero angle with a negative trace falls back to MatrixToQuatAxis. The translation is
// re-expressed in the basis (I - m) with its origin row, normalised like NormaliseLook.
void MatrixAxisAngle(CMatrix *m, CVec4 *axis, float *angle, CVec4 *pos)
{
    CVec4 v;
    float trace = m->row[2].z + m->row[1].y + m->row[0].x - 1.0f;
    v.x = m->row[1].z - m->row[2].y;
    v.y = m->row[2].x - m->row[0].z;
    v.z = m->row[0].y - m->row[1].x;
    float len = v.Length();
    if (len > 0.0f) {
        CVec4 tmp0 = v;
        *axis = v * (1.0f / len);
    } else
        axis->v = _mm_setzero_ps();
    *angle = ATan2(len, trace) * 57.2957764f;   // esc62: the game's 0x42652EE0 (0x3B1C28); RAD_TO_DEG is ...EE1
    if (len <= g_k3A7ED8) {
        if (len <= g_k3A7ED8 && trace <= 0.0f)
            MatrixToQuatAxis(axis, (const float *)m);
    }
    CMatrix t;
    CVec4 d0 = Vec4Sub(g_vecX, m->row[0]);
    CVec4 d1 = Vec4Sub(g_vecY, m->row[1]);
    CVec4 d2 = Vec4Sub(g_vecZ, m->row[2]);
    t.row[0] = d0;
    t.row[1] = d1;
    t.row[2] = d2;
    t.row[3] = g_vecOrigin;
    NormaliseLook(&t);
    *pos = t.row[3];
    *pos += t.row[0] * m->row[3].x;
    *pos += t.row[1] * m->row[3].y;
    *pos += t.row[2] * m->row[3].z;
}

// ---- 0xFF830 ----
// The game calls CVec4::operator*=, Normalise, CMatrix::operator* and Rotation out of line here.
#pragma inline_depth(0)
// FUNCTION: 0x000ff830 MatrixSlerp
// i1n (119 -> 0): the slots come from one matrix built up in r on both paths, a separate `step` matrix, `rel` as a
// reference to the product temporary, and one `aPos` declared outside the branches and used by both.
// Blends matrix a towards b by t in [0, 1]: t <= 0 gives a, t >= 1 gives b; otherwise the relative
// rotation (normalised a * b, as axis and angle in degrees) is scaled by t and applied to a, with
// the translation interpolated linearly (a nearly-equal pair is interpolated row-wise and
// renormalised instead). *angleOut receives the remaining angle in degrees.
CMatrix MatrixSlerp(const CMatrix &a, const CMatrix &b, float t, float *angleOut)
{
    if (t <= 0.0f) {
        if (angleOut)
            *angleOut = AngleBetween(&a.row[2], &b.row[2]);
        return a;
    }
    if (t >= 1.0f) {
        if (angleOut)
            *angleOut = 0.0f;
        return b;
    }
    CVec4 aPos;
    CVec4 axis;
    CVec4 pos;
    CMatrix r;
    CMatrix diff;
    float angle;
    diff.row[0].v = a.row[0].v;
    diff.row[1].v = a.row[1].v;
    diff.row[2].v = a.row[2].v;
    diff.row[3].v = a.row[3].v;
    NormaliseLook(&diff);
    const CMatrix &rel = diff * b;
    diff.row[0].v = rel.row[0].v;
    diff.row[1].v = rel.row[1].v;
    diff.row[2].v = rel.row[2].v;
    diff.row[3].v = rel.row[3].v;
    MatrixAxisAngle(&diff, &axis, &angle, &pos);
    if (angle < 2.0f) {
        __m128 right, up, at;
        CMatrix step;
        right = a.row[0].v;
        step.row[0].v = _mm_sub_ps(b.row[0].v, right);
        up = a.row[1].v;
        step.row[1].v = _mm_sub_ps(b.row[1].v, up);
        at = a.row[2].v;
        step.row[2].v = _mm_sub_ps(b.row[2].v, at);
        aPos.v = a.row[3].v;
        step.row[3].v = _mm_sub_ps(b.row[3].v, aPos.v);
        step.row[0] *= t;
        step.row[1] *= t;
        step.row[2] *= t;
        step.row[3] *= t;
        r.row[0].v = _mm_add_ps(right, step.row[0].v);
        r.row[1].v = _mm_add_ps(up, step.row[1].v);
        r.row[2].v = _mm_add_ps(at, step.row[2].v);
        r.row[3].v = _mm_add_ps(aPos.v, step.row[3].v);
        r.row[0].Normalise();
        r.row[1].Normalise();
        r.row[2].Normalise();
    } else {
        aPos.v = a.row[3].v;
        CVec4 b3;
        b3.v = b.row[3].v;
        r.row[0].v = a.row[0].v;
        r.row[1].v = a.row[1].v;
        r.row[2].v = a.row[2].v;
        r.row[3].v = aPos.v;
        r.row[3].x = 0.0f;
        r.row[3].y = 0.0f;
        r.row[3].z = 0.0f;
        // The game copies the Rotation result into rot through the returned pointer (EAX):
        // CMatrix::operator= inlined. Under this inline_depth(0) the assignment would be a call, so
        // the rows are copied by hand through the temporary's address (a `const CMatrix &` copy
        // reads the slot off ESP instead; a __forceinline helper drops the copy) (esc119).
        CMatrix rot;
#if defined(_M_IX86) && _MSC_VER < 1400
        const CMatrix *rt = &CMatrix::Rotation(axis, angle * t);
#else
        const CMatrix &rtRef = CMatrix::Rotation(axis, angle * t);  // g6: a reference keeps the temporary alive
        const CMatrix *rt = &rtRef;
#endif
        rot.row[0].v = rt->row[0].v;
        rot.row[1].v = rt->row[1].v;
        rot.row[2].v = rt->row[2].v;
        rot.row[3].v = rt->row[3].v;
        CMatrix prod = r * rot;
        r.row[0].v = prod.row[0].v;
        r.row[1].v = prod.row[1].v;
        r.row[2].v = prod.row[2].v;
        r.row[3].v = _mm_sub_ps(b3.v, aPos.v);
        r.row[3] *= t;
        r.row[3].v = _mm_add_ps(r.row[3].v, aPos.v);
    }
    if (angleOut)
        *angleOut = angle - angle * t;
    return r;
}
#pragma inline_depth()

// Four rows of a 4x4 matrix.
struct SMat4
{
    CVec4 r[4];
};

// An object holding a current matrix (+0x70) and a pointer to its master copy (+0x204).
struct SMatHolder
{
    char   pad[0x70];
    SMat4  m_cur;           // +0x70
    char   pad_b0[0x204 - 0xb0];
    SMat4 *m_master;        // +0x204
};

// FUNCTION: 0x000ffbf0
// Stores a matrix as the master, copies it to the current matrix and renormalises that.
void SetMasterMatrix(SMatHolder *h, const SMat4 *src)
{
    *h->m_master = *src;
    h->m_cur = *h->m_master;
    NormaliseLook((struct CMatrix *)&h->m_cur);
}

// FUNCTION: 0x000ffc50
// Returns the 16-byte record at +0xD0 (this in ECX, hidden result slot in EAX).
SRec16 SObjD0::GetRec() const
{
    return rec;
}

// FUNCTION: 0x000ffc80
// Sets the velocity (xyz at +0xB0), its length (+0xBC) and direction (+0xC0); a (nearly) zero
// velocity points along the car's forward row instead.
void CVehicle::SetVelocity(const CVec4 &v)
{
    char *raw = (char *)this;
    float *vel = (float *)(raw + 0xB0);
    vel[0] = v.x;
    vel[1] = v.y;
    vel[2] = v.z;
    float lenSq = v.Dot(v);
    if (lenSq < 2.3283064e-10f) {
        m_speed = 0.0f;
        *(CVec4 *)(raw + 0xC0) = *(CVec4 *)((char *)m_matrix + 0x20);
        return;
    }
    CVec4 *dir = (CVec4 *)(raw + 0xC0);
    *dir = v;
    m_speed = dir->NormaliseLength();
}

// FUNCTION: 0x000ffd20
// Wrapped 16-bit comparison of `stamp` with the player's stamp at +0x26 (0x5555/0xAAAA window).
bool IsStampNewer(const char *obj, unsigned short stamp)
{
    unsigned short mine = *(const unsigned short *)(obj + 0x26);
    if (mine < 0x5555 && stamp > 0xaaaa)
        return true;
    if (stamp < 0x5555 && mine > 0xaaaa)
        return false;
    if (mine > stamp)
        return true;
    return false;
}

// A pair of identity matrices, three zero rows and two flag bytes (0xC0 bytes; sixteen of them
// from session+0x3B70).
struct SMatPair
{
    SMat4         a;        // +0x00
    SMat4         b;        // +0x40
    CVec4         z[3];     // +0x80
    unsigned char m_b0;     // +0xB0
    unsigned char m_b1;     // +0xB1
    void Init();
    SMatPair &operator=(const SMatPair &o);
};

// FUNCTION: 0x000ffd50 ?Init@SMatPair@@QAEXXZ
inline void SMatPair::Init()
{
    a.r[0].v = g_vecX.v;
    a.r[1].v = g_vecY.v;
    a.r[2].v = g_vecZ.v;
    a.r[3].v = g_vecOrigin.v;
    b.r[0].v = g_vecX.v;
    b.r[1].v = g_vecY.v;
    b.r[2].v = g_vecZ.v;
    b.r[3].v = g_vecOrigin.v;
    z[0].v = _mm_setzero_ps();
    z[1].v = _mm_setzero_ps();
    z[2].v = _mm_setzero_ps();
    m_b0 = 0xff;
    m_b1 = 0;
}

void Func_FFDD0(int n, CMatrix *dst, const CMatrix *a, CVec4 *out, const CMatrix *src);

// FUNCTION: 0x000ffdd0 Func_FFDD0
// esc246: MATCH with the row-by-row copy of the slerp result into dst (ddc). sv46_09 had tried that copy
// alone at score 9; it matched here together with this TU's other ddc bodies (0xFF270, 0x100F00).
// Builds the per-step transform towards matrix `a`: dst = normalised(src) * a, out = (a.pos -
// src.pos) / n, then dst = slerp(identity, dst, 1 / n). src = EDI, dst = ESI, rest on the stack.
void Func_FFDD0(int n, CMatrix *dst, const CMatrix *a, CVec4 *out, const CMatrix *src)
{
    CMatrix m;
    m.row[0].v = src->row[0].v;
    m.row[1].v = src->row[1].v;
    m.row[2].v = src->row[2].v;
    m.row[3].v = src->row[3].v;
    NormaliseLook(&m);
    *dst = m * *a;
    float f = (float)n;
    CVec4 d = Vec4Sub(a->row[3], src->row[3]);
    out->v = _mm_div_ps(d.v, _mm_load1_ps(&f));
    CMatrix id;
    id.row[0].v = g_vecX.v;
    id.row[1].v = g_vecY.v;
    id.row[2].v = g_vecZ.v;
    id.row[3].v = g_vecOrigin.v;
    m = MatrixSlerp(id, *dst, 1.0f / f, 0);
    dst->row[0] = m.row[0];             // esc246 (ddc): row by row, not *dst = m
    dst->row[1] = m.row[1];
    dst->row[2] = m.row[2];
    dst->row[3] = m.row[3];
}

void ResetBoundsAndMsg(CNetMsgHeader *m);

// The trailing header and counter of the snapshot state (+0x1740 / +0x1750 of the player): cleared together
// by one inline member (f38u: that makes them ONE statement in front of the ResetBoundsAndMsg call, so the
// call's EAX argument `lea` is set up above all eight stores, as in the game).
struct SNetSnapTail
{
    CNetMsgHeader m_hdr;                    // +0x00
    int           m_count;                  // +0x10
    void Clear() { m_hdr.Reset(); m_count = 0; }
};

// The snapshot state at +0x6F8: its trailing header (+0x1048) and counter (+0x1058) are cleared,
// then the bounds and the leading header.
struct SNetPlayerSnapView
{
    char          pad0[0x6f8];
    CNetMsgHeader m_msg6f8;                 // +0x6F8
    char          pad708[0x1740 - 0x708];
    SNetSnapTail  m_tail1740;               // +0x1740
};

static __forceinline void InitSnapState(SNetPlayerSnapView *v)
{
    v->m_tail1740.Clear();
    ResetBoundsAndMsg(&v->m_msg6f8);
}
void ResetBoundsAndMsg(CNetMsgHeader *m);

// FUNCTION: 0x000fff00 ?Func_FFF00@CNetPlayer@@QAEXHH@Z
// f38u 8 -> MATCH: the header at +0x1740 and the dword at +0x1750 are one sub-object cleared by an inline
// member (SNetSnapTail::Clear). VC sets up a register argument one STATEMENT above the call: with the
// header Reset() and the `m_1750 = 0` store as two statements the `lea eax,[esi+0x6f8]` sat between them
// (score 8 in every earlier form: arg locals, typed views, swapped stores); as one inlined statement the
// lea goes above all eight stores. History: esc368's Init() member on the +0x6F8 object put the lea first
// too, but based the stores on EAX (16).
// Constructs a player record in place (called for the eight records at session+0x9A60): clears the
// record (owner forwarded to Reset), stores `value` at +0x1654 and puts every message header slot
// into the "none" state.
void CNetPlayer::Func_FFF00(int owner, int value)
{
    char *b = (char *)this;
    m_5D4 = 0;
    Reset(owner);
    *(int *)(b + 0x1654) = value;
    InitSnapState((SNetPlayerSnapView *)this);
    ResetBoundsAndMsg((CNetMsgHeader *)(b + 0x938));
    ((CNetMsgHeader *)(b + 0xb78))->Reset();
    ((CNetMsgHeader *)(b + 0xbc0))->Reset();
    ((CNetMsgHeader *)(b + 0xbd0))->Reset();
    ((CNetMsgHeader *)(b + 0xc08))->Reset();
    ((CNetMsgHeader *)(b + 0xc1c))->Reset();
    ((CNetMsgHeader *)(b + 0xc30))->Reset();
    ((CNetMsgHeader *)(b + 0xc44))->Reset();
    ((CNetMsgHeader *)(b + 0xc58))->Reset();
    ((CNetMsgHeader *)(b + 0xc6c))->Reset();
    ((CNetMsgHeader *)(b + 0xc80))->Reset();
    ((CNetMsgHeader *)(b + 0xcd0))->Reset();
    ((CNetMsgHeader *)(b + 0xce4))->Reset();
    ((CNetMsgHeader *)(b + 0xcf8))->Reset();
    ((CNetMsgHeader *)(b + 0xd2c))->Reset();
    ((CNetMsgHeader *)(b + 0xd60))->Reset();
    ((CNetMsgHeader *)(b + 0xdd0))->Reset();
    ((CNetMsgHeader *)(b + 0xe40))->Reset();
    ((CNetMsgHeader *)(b + 0x1240))->Reset();
    ((CNetMsgHeader *)(b + 0x1640))->Reset();
    *(float *)(b + 0x4d7c) = 0.0f;
}
void ResetBoundsAndMsg(CNetMsgHeader *m);

// FUNCTION: 0x001002f0 ?Func_1002F0@CNetPlayer@@
// Resets the player's message slots (and the bounds/message pair at +0x938) to "none".
void CNetPlayer::Func_1002F0()
{
    char *b = (char *)this;
    ((CNetMsgHeader *)(b + 0x6f8))->Reset();
    ResetBoundsAndMsg((CNetMsgHeader *)(b + 0x938));
    ((CNetMsgHeader *)(b + 0xd60))->Reset();
    ((CNetMsgHeader *)(b + 0xdd0))->Reset();
    ((CNetMsgHeader *)(b + 0xe40))->Reset();
    ((CNetMsgHeader *)(b + 0x1240))->Reset();
    ((CNetMsgHeader *)(b + 0x1640))->Reset();
    m_4FC = -1;
    b[0x4f8] = 0;
    *(int *)(b + 0x1760) = 0;
}

// Clears the two 6-byte input tables and ticks the countdown at +0x4DA0 (inlined into 0x100440).
static __forceinline void ClearInputTables(CNetPlayer *player)
{
    unsigned char *b = (unsigned char *)player;
    for (int i = 0; i < 6; i++) {
        b[0x4d8d + i] = 0;
        b[0x4d93 + i] = 0;
    }
    int *cnt = (int *)(b + 0x4da0);
    if (*cnt <= 0) {
        b[0x4d9a] = 0;
        b[0x4d9b] = 0;
        b[0x4d99] = 0;
        b[0x4d9c] = 0xff;
        return;
    }
    (*cnt)--;
}
extern CVec4 g_boundsMin0, g_boundsMin1, g_boundsMax1, g_boundsMax0;    // 0x5A38E0, 0x5A3910, 0x5A3920, 0x5A3940
extern CVec4F g_netWorldMargin;                   // 0x0040A200

#define NET_MSG_AT(off) ((CNetMsgHeader *)((char *)this + (off)))

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
CVec4 g_boundsMax1;                                      // 0x005a3920
CVec4 g_boundsMin0;                                      // 0x005a38e0
CVec4 g_boundsMin1;                                      // 0x005a3910
CVec4 g_boundsMax0;                                      // 0x005a3940
// ==== end datadefs ====
CVec4F g_netWorldMargin(50.0f, 50.0f, 50.0f, 0.0f);              // 0x0040A200 (b4x)

// A 0x14-byte message header seen field by field (the order of the stores in 0x100440).
struct SSeqBlock
{
    bool           a;       // +0x00
    unsigned char  b;       // +0x01 0xFF = none
    bool           c;       // +0x02
    char           d;       // +0x03 -1 = none
    int            e;       // +0x04 -1 = none
    int            f;       // +0x08 -1 = none
    unsigned short g;       // +0x0C 0xFFFF = none
    __forceinline void Reset()
    {
        e = -1;
        f = -1;
        d = -1;
        a = false;
        b = 0xff;
        g = 0xffff;
        c = false;
    }
    // The same reset in another store order: the block at +0x6F8 in 0x100440 (its a/c take AL from the
    // preceding memset's zero EAX). esc207: the Reset order there scores 13, this one 6.
    __forceinline void ResetX()
    {
        a = false;
        c = false;
        e = -1;
        f = -1;
        b = 0xff;
        g = 0xffff;
        d = -1;
    }
};

#define NET_FIELD(type, off) (*(type *)((char *)this + (off)))
void ResetBoundsAndMsg(CNetMsgHeader *m);

// FUNCTION: 0x00100440 ?Func_100440@CNetPlayer@@ (MATCH: the 0x5E8 zero block as an explicit int loop of 0x40 stores, not memset; the memset form scheduled `mov ecx,0x40` early (score 6). Earlier levers: short -1 at +0x6EA, SMatPair::Init inline vs call, head store order)
// Clears the player record to its idle state (called for each lobby slot and from Vfn00).
void CNetPlayer::Func_100440()
{
    m_gotHello = 0;
    NET_FIELD(float, 0x5d8) = 0.0f;
    NET_FIELD(int, 0x5dc) = -1;
    NET_FIELD(int, 0x5e0) = 0;
    NET_FIELD(int, 0x5e4) = NET_FIELD(int, 0x5e0);
    {
        int *p = (int *)((char *)this + 0x5e8);
        for (int i = 0; i < 0x40; i++)
            p[i] = 0;
    }
    NET_FIELD(short, 0x6ea) = -1;
    NET_FIELD(int, 0x6ec) = -1;
    NET_FIELD(unsigned short, 0x6e8) = 0xffff;
    NET_FIELD(SSeqBlock, 0x6f8).ResetX();
    ResetBoundsAndMsg(NET_MSG_AT(0x938));
    NET_FIELD(SSeqBlock, 0xc08).Reset();
    NET_FIELD(SSeqBlock, 0xc1c).Reset();
    NET_FIELD(SSeqBlock, 0xc30).Reset();
    NET_FIELD(SSeqBlock, 0xc44).Reset();
    NET_FIELD(SSeqBlock, 0xc80).Reset();
    NET_FIELD(SSeqBlock, 0x1640).Reset();
    CNetMsgHeader *ring = NET_MSG_AT(0x176c);
    for (int i = 0; i < 16; i++) {
        ResetBoundsAndMsg(ring);
        ring = (CNetMsgHeader *)((char *)ring + 0x240);
    }
    NET_FIELD(int, 0x3b6c) = 0;
    SMatPair *pairs = (SMatPair *)((char *)this + 0x3b70);
    for (int i = 0; i < 24; i++)
        pairs[i].Init();
    NET_FIELD(int, 0x4d70) = 0;
    NET_FIELD(int, 0x4d74) = 0;
    NET_FIELD(unsigned char, 0x4d78) = 0;
    NET_FIELD(unsigned char, 0x4d79) = 0;
    NET_FIELD(float, 0x4d7c) = 0.0f;
    NET_FIELD(int, 0x4d80) = 0;
    NET_FIELD(unsigned short, 0x4d84) = 0xffff;
    m_dropped = true;
    NET_FIELD(int, 0x4d88) = 0;
    NET_FIELD(int, 0x4da0) = 0;
    NET_FIELD(int, 0x4da4) = 0;
    ClearInputTables(this);
}

// The player record seen through its virtual interface (vtable 0x003AC6E8; CNetPlayer in
// net/netsession_min.h has the same layout but no virtuals, so it can be embedded in aggregates).
class CB3NetworkPlayer
{
public:
    virtual bool Vfn00(const char *addr, int a28, int a4, int playerId, struct CNetRaceState *race);   // slot 0 (0x1006C0)
    virtual void Reset();                   // slot 1
    virtual char *Vfn02();                  // slot 2
    int  m_04;                              // +0x04
    int  m_id;                              // +0x08
    char pad0c[8];
    char m_addr[16];                        // +0x14 dotted address, "0.0.0.0" = none
    int  m_24;                              // +0x24
    int  m_28;                              // +0x28
};

void NullFunction();                           // 0x20CD0 (src/app/app_003.cpp)
extern "C" int __cdecl sscanf(const char *s, const char *format, ...);     // 0x243B8E (libcmt)

// FUNCTION: 0x001006c0 ?Vfn00@CB3NetworkPlayer@@
// Virtual slot 0: sets the player up for a new connection (dotted address, ids, race state) and
// registers it as a voice peer.
bool CB3NetworkPlayer::Vfn00(const char *addr, int a28, int a4, int playerId, CNetRaceState *race)
{
    CNetPlayer *self = (CNetPlayer *)this;
    self->RegisterMessages();
    self->m_race = race;
    NET_PLAYER_FIELD(self, int, 0x6f4) = 0;
    self->m_4F0 = 0;
    self->m_5D4 = 0;
    // Three {ids[8] = -1, counts[8] = 5} tables at +0x500, +0x540 and +0x580.
    int *t0 = (int *)((char *)self + 0x500);
    int *t1 = (int *)((char *)self + 0x540);
    int *t2 = (int *)((char *)self + 0x580);
    for (int i = 0; i < 8; i++) {
        t0[i] = -1;
        t1[i] = -1;
        t2[i] = -1;
        t0[8 + i] = 5;
        t1[8 + i] = 5;
        t2[8 + i] = 5;
    }
    NET_PLAYER_FIELD(self, unsigned char, 0x4b8) = 0;
    NET_PLAYER_FIELD(self, unsigned char, 0x4c8) = 0;
    NET_PLAYER_FIELD(self, int, 0x4d8) = 0;
    NET_PLAYER_FIELD(self, int, 0x4dc) = 0;
    NET_PLAYER_FIELD(self, int, 0x4e0) = 0;
    NET_PLAYER_FIELD(self, int, 0x4e4) = -1;
    NET_PLAYER_FIELD(self, unsigned char, 0x4e8) = 0;
    NET_PLAYER_FIELD(self, unsigned char, 0x4e9) = 0;
    NET_PLAYER_FIELD(self, unsigned char, 0x4ea) = 0;
    self->Func_100440();
    g_netComms.m_voicePeers[g_netComms.m_numVoicePeers].playerId = playerId;
    g_netComms.m_voicePeers[g_netComms.m_numVoicePeers].active = false;
    g_netComms.m_voicePeers[g_netComms.m_numVoicePeers].addr[0] = 0;
    g_netComms.m_numVoicePeers++;
    for (int slot = 0; slot < self->m_numMsgSlots; slot++)
        if (self->m_inSlots[slot].state == 6)
            goto haveSlot;
    NetPlayerAddSlot(self, 6, NET_MSG_AT_P(self, 0x5c0), 0, 0x10, (int)NullFunction, (int)HandleFD7D0, (int)&g_netSession);
haveSlot:
    strncpy(m_addr, addr, sizeof(m_addr));
    int a, b, c, d;
    sscanf(m_addr, "%d.%d.%d.%d", &a, &b, &c, &d);
    m_24 = (((a << 8) + b << 8) + c << 8) + d;
    m_id = playerId;
    NET_PLAYER_FIELD(self, unsigned char, 0x4b0) = 0;
    m_28 = a28;
    m_04 = a4;
    return true;
}
#define g_audioTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200

// Posts a message stamped with the (wrapped) network clock.
static __forceinline unsigned short NetStampNow()
{
    int now = g_netClock;
    if ((unsigned short)now == 0xffff)
        now = 0;
    return (unsigned short)now;
}

static __forceinline void ClearMsgFlag(CNetMsgHeader *m, int flag)
{
    if (m->flags & flag)
        m->flags &= ~flag;
}

static __forceinline void PostStamped(CNetMsgHeader *m, char type)
{
    unsigned short stamp = NetStampNow();
    ClearMsgFlag(m, NETMSG_STALE);
    m->type = type;
    m->stamp = stamp;
    m->flags |= NETMSG_PENDING;
}

// The time carried by the keep-alive messages (types 0xD and 0xE), right after the header.
static __forceinline void SetMsgTime(CNetMsgHeader *m, float time)
{
    *(float *)((char *)m + 0x10) = time;
}

// FUNCTION: 0x00100950 ?Func_100950@CNetPlayer@@
// Periodic keep-alive step (this=ESI): while the player record is live (byte +0x4B0), posts the
// type 0xD message on this player's slot of the clock cycle, then forwards the two pending
// type 0xD/0xE messages' times (+0x4D7C/+0x4D84) and posts type 0xE; the last one also times the
// round trip (+0x5D8, ms).
void CNetPlayer::Func_100950()
{
    char *b = (char *)this;
    if (!b[0x4b0])
        return;
    int period;
    if (m_5D4 && !b[0x5d5] && *(int *)(b + 0x6f4) && g_netClockBase != -1)
        period = 0x3c;
    else
        period = 10;
    int playerId = id;
    int clock = NetStampNow();
    CNetSession *owner = *(CNetSession **)(b + 0xc);
    int slot = g_netSession.FindPlayerSlot(playerId);
    CNetMsgHeader *post = NET_MSG_AT(0xc08);
    if ((unsigned short)clock % (owner->m_numPlayers * period) == slot * period && !(post->flags & NETMSG_PENDING)) {
        SetMsgTime(post, g_audioTime);
        PostStamped(post, 0xd);
    }
    CNetMsgHeader *reply = NET_MSG_AT(0xc1c);
    if (reply->flags & NETMSG_PENDING) {
        float sent = *(float *)((char *)reply + 0x10);
        reply->flags &= ~NETMSG_PENDING;
        *(unsigned short *)(b + 0x4d84) = NetStampNow();
        *(float *)(b + 0x4d7c) = g_audioTime;
        CNetMsgHeader *echo = NET_MSG_AT(0xc30);
        if (!(echo->flags & NETMSG_PENDING)) {
            SetMsgTime(echo, sent);
            PostStamped(echo, 0xe);
        }
    }
    CNetMsgHeader *echoReply = NET_MSG_AT(0xc44);
    if (echoReply->flags & NETMSG_PENDING) {
        float sent = *(float *)((char *)echoReply + 0x10);
        echoReply->flags &= ~NETMSG_PENDING;
        *(unsigned short *)(b + 0x4d84) = NetStampNow();
        *(float *)(b + 0x4d7c) = g_audioTime;
        *(float *)(b + 0x5d8) = (g_audioTime - sent) * 1000.0f;
    }
}

// A ring of wrapped 16-bit stamp differences with a running average.
struct SSampleRing
{
    char pad[0x5e0];
    int  m_avg;             // +0x5E0
    int  m_idx;             // +0x5E4
    int  m_ring[64];        // +0x5E8 (the first g_sampleRingSize are used)
    void Add(unsigned short now, unsigned short last);
};
extern int g_sampleRingSize;    // 0x003EBDB4 (30)

// FUNCTION: 0x00100b00
void SSampleRing::Add(unsigned short now, unsigned short last)
{
    unsigned short diff;
    if (((unsigned short)last < 0x5555 && (unsigned short)now > 0xaaaa)
        || (((unsigned short)now >= 0x5555 || (unsigned short)last <= 0xaaaa)
            && (unsigned short)last > (unsigned short)now))
        diff = 0;
    else if ((unsigned short)now < 0x5555 && (unsigned short)last > 0xaaaa)
        diff = now - last - 1;
    else
        diff = now - last;
    m_ring[m_idx] = (unsigned short)diff;
    m_idx++;
    int n = g_sampleRingSize;
    if (m_idx >= n)
        m_idx = 0;
    m_avg = 0;
    for (int i = 0; i < n; i++)
        m_avg += m_ring[i];
    m_avg /= n;
}

// Ring of sixteen 0x240-byte entries at +0x176C with the count after them (+0x3B6C).
struct SRingEntry
{
    char           data[0x26];
    unsigned short m_stamp;     // +0x26
    char           pad28[3];
    unsigned char  m_count;     // +0x2B cars in the message
    unsigned char  m_flags;     // +0x2C bit 2 = carries pose records
    char           rest[0x240 - 0x2d];
};

// Wrapped 16-bit stamp order: s is newer than o (s just past the wrap while o is near the top counts as newer).
// esc207: the branchy form with ushort params is what 0x100BB0 inlines (its param copy is the `mov cx,ax`).
static inline bool StampNewer(unsigned short s, unsigned short o)
{
    if (s < 0x5555 && o > 0xaaaa)
        return true;
    if (o < 0x5555 && s > 0xaaaa)
        return false;
    if (s <= o)
        return false;
    return true;
}

struct SEntryRing
{
    char       pad[0x5dc];
    int        m_5dc;           // +0x5DC (-1 = none)
    char       pad5e0[0x176c - 0x5e0];
    SRingEntry m_e[16];         // +0x176C
    int        m_count;         // +0x3B6C

    void Push(const SRingEntry *e);
    SRingEntry *FindAndPrune(unsigned short stamp);
    __forceinline SRingEntry *FindStamp(unsigned short stamp)
    {
        for (int i = 0; i < m_count; i++)
            if (m_e[i].m_stamp == stamp)
                return &m_e[i];
        return 0;
    }
};

// 0x003EBDB8 (.data, 4): lead subtracted from the clock difference.
extern int g_netStampLead;
// Link-only escape (p572, esc229 linkctx.py kind 2): six harnesses escape g_audioTime. /OPT:REF drops the array.
__declspec(selectany) void *volatile g_linkEscapeAudioTime[] = { &g_audioTime };

// FUNCTION: 0x00100bb0 ?Func_100BB0@CNetPlayer@@
// (esc207: SSampleRing::Add's 2nd param is unsigned short (`mov dx,[+0x95e]`), and both stamp checks are one
// inline StampNewer(unsigned short, unsigned short) whose ushort param copy gives the game's `mov cx,ax`.)
// Handles a pending received message (header at +0x938) for the stamp `id`: records the arrival
// time in the sample ring, queues it in the entry ring when newer than the last one (and the
// race allows it), otherwise passes it on to 0x1012B0, then clears the pending bit.
void CNetPlayer::Func_100BB0(unsigned short id)
{
    CNetPlayer *self = this;
    char *b = (char *)self;
    SSampleRing *ring = (SSampleRing *)self;
    unsigned short d = (unsigned short)id - (unsigned short)ring->m_avg - g_netStampLead;
    if (d == 0xffff)
        d = 0;
    CNetMsgHeader *m = (CNetMsgHeader *)(b + 0x938);
    if (m->flags & NETMSG_PENDING) {
        unsigned short clock = (unsigned short)g_netClock;
        if (clock == 0xffff)
            clock = 0;
        *(unsigned short *)(b + 0x4d84) = clock;
        *(float *)(b + 0x4d7c) = g_audioTime;
        ring->Add(id, *(unsigned short *)(b + 0x95e));
        if (*(int *)(b + 0x5dc) == -1 || StampNewer(*(unsigned short *)(b + 0x95e), *(unsigned short *)(b + 0x5dc))) {
            if (!StampNewer(d, *(unsigned short *)(b + 0x95e))) {
                if (*(*(char **)(b + 0x6f4) + 0x210) && (b[0x964] & 4))
                    ((SEntryRing *)self)->Push((SRingEntry *)m);
            }
            if (!(*(*(char **)(b + 0x6f4) + 0x210) && (b[0x964] & 4)))
                self->Func_1012B0(m, id);
        }
        m->flags &= ~NETMSG_PENDING;
    }
}

// Receive handlers installed by RegisterMessages (src/net/net_013.cpp, net_014.cpp).
struct CNetMsgBlocks;
struct CNetMsgData;
struct CNetMsgPeers;
void HandleHello(CNetMsgHeader *msg, int unused, CNetSession *session);
void HandleBlocks(CNetMsgBlocks *msg, int unused, CNetSession *session);
void HandleStamp(int unused, CNetMsgHeader *msg, CNetSession *session);
void HandleSnapBlock(CNetMsgData *msg, int unused, CNetSession *session);
void HandleMark(int unused, CNetMsgHeader *msg, CNetSession *session);
void HandlePeerList(CNetMsgPeers *msg, int unused, CNetSession *session);
void HandleModeStamp(int unused, CNetMsgHeader *msg, CNetSession *session);
void HandleModeValue(CNetMsgHeader *msg, int unused, CNetSession *session);
struct CNetMsgJoin;
void HandleJoinInfo(CNetMsgJoin *msg, int unused, CNetSession *session);       // 0xFDBA0 (net_013.cpp)

// FUNCTION: 0x00100cd0 ?RegisterMessages@CNetPlayer@@
// Installs the player's in/out message slot pairs (id, size, handlers) in the original's order.
void CNetPlayer::RegisterMessages()
{
    void *joinPeer = *(void **)((char *)this + 0x1654);
    if (joinPeer) {
        NetPlayerAddSlot(this, 3, NET_MSG_AT(0x1740), 0, 0x20, (int)JoinPacketCallback, 0, (int)joinPeer);
        NetPlayerAddSlot(this, 2, NET_MSG_AT(0x1660), NET_MSG_AT(0x16d0), 0x70, 0, 0, 0);
    }
    NetPlayerAddSlot(this, 8, NET_MSG_AT(0x6f8), NET_MSG_AT(0x938), 0x240, 0, 0, 0);
    NetPlayerAddSlot(this, 0xb, NET_MSG_AT(0xbd0), 0, 0x38, (int)HandlePeerList, 0, (int)&g_netSession);
    NetPlayerAddSlot(this, 0xa, NET_MSG_AT(0xbc0), 0, 0x10, (int)HandleHello, 0, (int)&g_netSession);
    NetPlayerAddSlot(this, 0xc, NET_MSG_AT(0xb78), 0, 0x48, (int)HandleJoinInfo, 0, (int)&g_netSession);
    NetPlayerAddSlot(this, 0xd, NET_MSG_AT(0xc08), NET_MSG_AT(0xc1c), 0x14, 0, 0, 0);
    NetPlayerAddSlot(this, 0xe, NET_MSG_AT(0xc30), NET_MSG_AT(0xc44), 0x14, 0, 0, 0);
    NetPlayerAddSlot(this, 9, NET_MSG_AT(0xc80), 0, 0x50, (int)HandleBlocks, 0, (int)&g_netSession);
    NetPlayerAddSlot(this, 0x11, NET_MSG_AT(0xc58), NET_MSG_AT(0xc6c), 0x14, 0, 0, 0);
    NetPlayerAddSlot(this, 0xf, NET_MSG_AT(0xcd0), NET_MSG_AT(0xce4), 0x14, 0, 0, 0);
    NetPlayerAddSlot(this, 0x10, NET_MSG_AT(0xcf8), NET_MSG_AT(0xd2c), 0x34, 0, 0, 0);
    NetPlayerAddSlot(this, 0x12, NET_MSG_AT(0xd60), 0, 0x70, (int)HandleFE100, (int)HandleMark, (int)&g_netSession);
    NetPlayerAddSlot(this, 0x13, NET_MSG_AT(0xe40), 0, 0x400, (int)HandleSnapBlock, (int)HandleStamp, (int)&g_netSession);
    NetPlayerAddSlot(this, 0x14, NET_MSG_AT(0x1640), 0, 0x14, (int)HandleModeValue, (int)HandleModeStamp, (int)&g_netSession);
}

// FUNCTION: 0x00100e80
// Appends an entry unless it is older than the stamp at +0x5DC (16-bit wrapped compare).
void SEntryRing::Push(const SRingEntry *e)
{
    if (m_5dc != -1) {
        unsigned short mine = (unsigned short)m_5dc;
        unsigned short stamp = e->m_stamp;
        if (stamp >= 0x5555 || mine <= 0xaaaa) {
            if (mine < 0x5555 && stamp > 0xaaaa)
                return;
            if (stamp <= mine)
                return;
        }
    }
    m_e[m_count] = *e;
    m_count++;
    if (m_count >= 16)
        m_count = 0;
}

// FUNCTION: 0x00100f00
// esc246: matched once the final lookup is written out as its own loop (ddc) instead of a second FindStamp
// call (was 71; esc10/esc207 history: ring in EBX, StampNewer helper, `p = &m_e[j]` in the arm).
// Finds the entry with the given stamp, drops every entry older than it (RemoveEntry inlined),
// then looks the stamp up again (ring EBX, stamp EDX, result EAX).
SRingEntry *SEntryRing::FindAndPrune(unsigned short stamp)
{
    SRingEntry *e = FindStamp(stamp);
    if (!e)
        return 0;
    unsigned short ref = e->m_stamp;
    for (int j = 0; j < m_count; j++) {
        if (StampNewer(ref, m_e[j].m_stamp)) {
            SRingEntry *p = &m_e[j];
            int idx = (int)(p - m_e);
            if (idx == m_count - 1) {
                m_count = m_count - 1;
            } else {
                m_e[idx] = m_e[m_count - 1];
                m_count--;
            }
            j--;
        }
    }
    SRingEntry *result = 0;             // esc246 (ddc): the second search written out, not FindStamp again
    for (int i = 0; i < m_count; i++) {
        if (m_e[i].m_stamp == ref) {
            result = &m_e[i];
            break;
        }
    }
    return result;
}

// FUNCTION: 0x00101080
// Removes an entry by moving the last one into its place. (r, e): the caller sets e=EAX before r=EBX (esc144).
void RemoveEntry(SEntryRing *r, SRingEntry *e)
{
    int idx = (int)(e - r->m_e);
    if (idx == r->m_count - 1) {
        r->m_count = r->m_count - 1;
        return;
    }
    r->m_e[idx] = r->m_e[r->m_count - 1];
    r->m_count--;
}

// FUNCTION: 0x001010f0
// Network clock minus the lobby clock base, as a 16-bit stamp (0xFFFF reads as 0).
unsigned short NetClockSinceBase()
{
    int now = g_netClock;
    if ((short)now == -1)
        now = 0;
    unsigned short d = (unsigned short)(now - g_netClockBase);
    if (d == 0xffff)
        return 0;
    return d;
}

// Packed car pose as sent over the network (0x16 bytes).
struct SCarPoseMsg
{
    unsigned char  a, b, c;     // +0x00 three angle bytes
    char           tag;         // +0x03
    unsigned short pos[3];      // +0x04 position as fractions of the (padded) world bounds
    unsigned short v[6];        // +0x0A sign-magnitude 8.8 fixed point: two vectors
};

// Per-car input/flag block at SNetRaceRec+0x1A20 (0x10 bytes; only the bytes the receive step touches).
struct SNetCarInput
{
    char          pad00[2];
    unsigned char m_flags;          // +0x02 (0x1A22; bit 3 = ...)
    unsigned char m_23;             // +0x03 (0x1A23)
    unsigned char m_24;             // +0x04 (0x1A24)
    unsigned char m_25, m_26;       // +0x05, +0x06 (0x1A25 / 0x1A26)
    char          pad07;
    int           m_28;             // +0x08 (0x1A28)
    char          pad0c[4];
};

// Fields of the per-player race record (CNetPlayer::m_race, +0x6F0) used by the receive step.
struct SNetRaceRec
{
    char          pad0[0x1171];
    unsigned char m_1171;           // +0x1171
    unsigned char m_1172;           // +0x1172
    char          pad1173[0x11ee - 0x1173];
    unsigned char m_11ee;           // +0x11EE
    char          pad11ef[0x16c4 - 0x11ef];
    float         m_16c4;           // +0x16C4
    char          pad16c8[0x179c - 0x16c8];
    int           m_179c;           // +0x179C
    char          pad17a0[0x18f8 - 0x17a0];
    unsigned char m_18f8;           // +0x18F8
    char          pad18f9[0x19c0 - 0x18f9];
    CMatrix       m_19c0;           // +0x19C0
    CVec4         m_1a00;           // +0x1A00
    CVec4         m_1a10;           // +0x1A10
    SNetCarInput  m_1a20;           // +0x1A20
    char          pad1a30[0x1a94 - 0x1a30];
    unsigned char m_1a94, m_1a95;   // +0x1A94 / +0x1A95
    unsigned short m_1a96;          // +0x1A96 how far the received stamp is behind
};

// Decoded tail of a received car message (filled by 0x103FB0 through its fourth stack argument).
struct SPoseTail
{
    int           m_00;
    int           m_04;             // scaled by 1/255 into the race record's m_16c4
    unsigned char m_08;             // flag bits (1, 2)
    char          pad09[3];
    unsigned char m_0C;             // stored to the player's +0x4D9D (scripted car id)
    char          pad0d[3];
    int           m_10;
    unsigned char m_14;
    unsigned char m_15, m_16;
    unsigned char m_17, m_18, m_19, m_1a;   // DealWithShuntsAndSlams event flags
    char          pad1b[0x24 - 0x1b];
    unsigned char m_24;             // which side of the contact the local racer is
    char          pad25[3];
    int           m_28;             // racer index of the other party
    int           m_2c;             // event kind (0..4)
};

// 0x00103FB0 (this=EAX matrix, msg=EDI, five stack args, ret 0x14) and 0x00102810 (stdcall, ret 8): not decompiled.
struct SByte3 { unsigned char b[3]; };
struct SCarFullMsg;
struct CPoseMatrixFull : CMatrix
{
    bool UnpackFull(const struct SCarPoseMsg *msg, CVec4 *a, CVec4 *b, SNetCarInput *in, SPoseTail *tail, int *extra);
    void PackFull(struct SCarFullMsg *msg, const CVec4 *vel1, const CVec4 *vel2, const SByte3 *in, const struct SPoseTailPack *tail, unsigned short extra);   // 0x103950 (this=EAX, ret 0x18)
};
void __stdcall DealWithShuntsAndSlams(CNetPlayer *p, SPoseTail *tail);

// The full 0x30-byte car message UnpackFull decodes (the first byte's bit 0 = carries a pose).
struct SCarFullMsg
{
    unsigned char  flags;           // +0x00
    char           pad01[0x0f];
    unsigned char  rotA, rotB, rotC;// +0x10 angle bytes
    unsigned char  m_13;            // +0x13
    unsigned short pos[3];          // +0x14 position as fractions of the (padded) world bounds
    unsigned short v[6];            // +0x1A two sign-magnitude 8.8 vectors
    unsigned short m_26;            // +0x26
    unsigned char  in[3];           // +0x28 input bytes
    char           pad2b;
    unsigned char  f2c;             // +0x2C flag bits
    unsigned char  f2d;             // +0x2D flag bits / fields
    unsigned char  m_2e, m_2f;      // +0x2E, +0x2F
};

// The tail the packer reads (the event flags and the two racer-mask arrays PickMaskSlot scans).
struct SPoseTailPack
{
    int                  m_00;              // racer index
    int                  m_04;              // +0x04
    int                  m_08;              // +0x08
    unsigned char        m_0C;              // +0x0C
    char                 pad0d[3];
    int                  m_10;              // +0x10 (1 / 2)
    unsigned char        m_14, m_15, m_16, m_17, m_18, m_19, m_1a;  // +0x14 flag bytes
    char                 pad1b;
    const unsigned char *m_1c;              // +0x1C
    const unsigned char *m_20;              // +0x20
    int                  m_24[3];           // never set or read; matching (i5s): the record is 0x30 bytes. A frame
                                            // slot's rank depends on its size: at 0x24 bytes `tail` lies below
                                            // three of the scalar slots in 0x1020A0, in the game above them
};

// FUNCTION: 0x00101120 ?Func_101120@CNetPlayer@@
// Applies a freshly decoded car message to the player's race record (this=ESI, msg=EDI): unpacks
// the pose and input tail, copies the input bytes, then (by the session mode's replay type) turns
// the tail into the throttle scale and the two flag bytes.
void CNetPlayer::Func_101120(const SCarPoseMsg *msg)
{
    ((SNetRaceRec *)m_race)->m_1a20.m_23 = 1;
    ((SNetRaceRec *)m_race)->m_1a95 = 1;
    ((SNetRaceRec *)m_race)->m_1a94 = 0;
    int extra;
    SPoseTail tail;
    CVec4 aligned;                  // dead: the original frame is `and esp,-16`
    (void)aligned;
    SNetRaceRec *r = (SNetRaceRec *)m_race;
    ((CPoseMatrixFull *)&r->m_19c0)->UnpackFull(msg, &r->m_1a00, &r->m_1a10, &r->m_1a20, &tail, &extra);
    ((SNetRaceRec *)m_race)->m_1a20.m_25 = tail.m_15;
    ((SNetRaceRec *)m_race)->m_1a20.m_26 = tail.m_16;
    ((SNetRaceRec *)m_race)->m_1a20.m_28 = tail.m_10;
    ((SNetRaceRec *)m_race)->m_11ee = 0;
    r = (SNetRaceRec *)m_race;
    if (r->m_1a20.m_flags & 8)
        r->m_11ee = 1;
    if (*(int *)((char *)this + 0x6f4))
        DealWithShuntsAndSlams(this, &tail);
    switch (((CTaskMode *)*(void **)((char *)g_session + 0x1b8))->ReplayType()) {
    case 0:
    case 3:
    case 4:
    case 5:
        ((SNetRaceRec *)m_race)->m_16c4 = (float)tail.m_04 * (1.0f / 255.0f);
        break;
    case 2:
        ((SNetRaceRec *)m_race)->m_16c4 = (float)tail.m_04 * (1.0f / 255.0f);
        ((SNetRaceRec *)m_race)->m_1172 = 0;
        unsigned char bits = tail.m_08;
        if (bits & 1)
            ((SNetRaceRec *)m_race)->m_1172 = 1;
        ((SNetRaceRec *)m_race)->m_1171 = 0;
        if (bits & 2)
            ((SNetRaceRec *)m_race)->m_1171 = 1;
        break;
    }
}

// FUNCTION: 0x001012b0 ?Func_1012B0@CNetPlayer@@
// Applies a car message that carries a stamp (this=ESI, msg=EDI, `id` = the stamp of the previous
// message, overwritten by the decoder with the new one): like Func_101120, plus the distance
// between the two stamps (16-bit wrapped) for the race record.
void CNetPlayer::Func_1012B0(CNetMsgHeader *m, unsigned short id)
{
#define RACE ((SNetRaceRec *)m_race)
    RACE->m_1a94 = 1;
    unsigned short old = (unsigned short)id;
    RACE->m_1a20.m_23 = 0;
    RACE->m_1a95 = 1;
    SPoseTail tail;
    SNetRaceRec *r = RACE;
#if defined(_M_IX86) && _MSC_VER < 1400
    // The decoder writes a 32-bit stamp over the 16-bit param's 4-byte stack slot (as the game does).
    ((CPoseMatrixFull *)&r->m_19c0)->UnpackFull((const SCarPoseMsg *)m, &r->m_1a00, &r->m_1a10, &r->m_1a20, &tail, (int *)&id);
#else
    int stamp = id;                     // g6: an int of its own; only its low 16 bits are used
    ((CPoseMatrixFull *)&r->m_19c0)->UnpackFull((const SCarPoseMsg *)m, &r->m_1a00, &r->m_1a10, &r->m_1a20, &tail, &stamp);
    id = (unsigned short)stamp;
#endif
    RACE->m_1a20.m_24 = tail.m_14;
    RACE->m_1a20.m_25 = tail.m_15;
    RACE->m_1a20.m_26 = tail.m_16;
    RACE->m_1a20.m_28 = tail.m_10;
    unsigned short now = (unsigned short)id;
    if ((old < 0x5555 && now > 0xaaaa) || (!(now < 0x5555 && old > 0xaaaa) && old > now)) {
        unsigned short ahead;
        if (old < 0x5555 && now > 0xaaaa)
            ahead = old - now - 1;
        else
            ahead = old - now;
        RACE->m_1a96 = ahead;
    } else {
        unsigned short diff;
        if (now < 0x5555 && old > 0xaaaa)
            diff = now - old - 1;
        else
            diff = now - old;
        if (diff > 4)
            *(int *)((char *)&g_game + 0x2e1c8) = 1;
        RACE->m_1a96 = 0;
    }
    RACE->m_11ee = 0;
    if (RACE->m_1a20.m_flags & 8)
        RACE->m_11ee = 1;
    if (*(int *)((char *)this + 0x6f4))
        DealWithShuntsAndSlams(this, &tail);
    switch (((CTaskMode *)*(void **)((char *)g_session + 0x1b8))->ReplayType()) {
    case 0:
    case 3:
    case 4:
    case 5:
        RACE->m_16c4 = (float)tail.m_04 * (1.0f / 255.0f);
        break;
    case 2:
        RACE->m_16c4 = (float)tail.m_04 * (1.0f / 255.0f);
        RACE->m_1172 = 0;
        if (tail.m_08 & 1)
            RACE->m_1172 = 1;
        RACE->m_1171 = 0;
        if (tail.m_08 & 2)
            RACE->m_1171 = 1;
        break;
    }
    NET_FIELD(int, 0x4d70) = 0;
    NET_FIELD(int, 0x4d74) = 0;
#undef RACE
}

// A matrix that can be filled from a pose message (or written into one).
struct CPoseMatrix : CMatrix
{
    bool Unpack(const SCarPoseMsg *msg, char *tag, float *out1, float *out2);
    void Pack(SCarPoseMsg *msg, char tag, const CVec4 *vel1, const CVec4 *vel2);    // 0x103150 (this=EAX, ret 0x10)
};

// esc44 wrapper (from ddc): ApplyCarPose holds the aligned SMatPair, so a direct call from its body limits
// Unpack to two register params (R11: out1 re-homed on the stack); through this it keeps out1 in EBX.
static __forceinline bool UnpackPose(CPoseMatrix *m, const SCarPoseMsg *msg, char *tag, float *out1, float *out2)
{
    return m->Unpack(msg, tag, out1, out2);
}

// FUNCTION: 0x001014f0 ?ApplyCarPose@@YGXHPAUCNetPlayer@@PAUSRingEntry@@@Z
// esc377 (96 -> 39): the ring slot is written by index and the ring pointer re-derived from the reloaded count,
// g_trafficDrivers[id] indexed at each use. i1n (39 -> 0): Unpack's parameter order (msg, tag, out1, out2), which
// also fixes the later scratch registers (39 -> 8), and the snap byte stored through a named reference, which puts
// its store before the `add esp` (8 -> 0).
// Applies pose n of a received snapshot entry (poses are 0x16 bytes each from +0x30): unpacks it
// into a scratch matrix pair, finds the traffic car it names (assigning it to this player's racer
// slot when it is not a trailer), checks the car belongs to this player and stores the pair in the
// player's pose ring (+0x3B70, index +0x4D70) with the step transform towards it.
void __stdcall ApplyCarPose(int n, CNetPlayer *p, SRingEntry *e)
{
    CONV_STACK(p);
    CONV_STACK(e);
    SMatPair pair;
    char *b = (char *)p;
    b[0x4d78] = 1;
    UnpackPose((CPoseMatrix *)&pair.a, (const SCarPoseMsg *)((char *)e + 0x30 + n * 0x16), (char *)&pair.m_b0,
               (float *)&pair.z[0], (float *)&pair.z[1]);
    int id = pair.m_b0;
    CEntitySlot *slot;
    if (g_trafficDrivers[id].m_174 & 2) {
        if (!(g_trafficSystem.m_freeDrivers[(unsigned)id >> 5] & (1 << (id % 32))))
            return;
        slot = (CEntitySlot *)g_trafficDrivers[id].m_16c;
        if (!slot)
            return;
    } else {
        if (!(g_trafficSystem.m_freeDrivers[(unsigned)id >> 5] & (1 << (id % 32))))
            return;
        slot = (CEntitySlot *)g_trafficDrivers[id].m_16c;
        if (!slot)
            return;
        char *race = *(char **)(*(char **)(b + 0x6f4) + 0x13f4);
        int racerSlot = *(signed char *)(race + 0x19bc);
        int pool = g_netSession.FindPlayerSlot(p->id);
        ((CEntityTable *)&g_carMgr)->Func_114910(slot, pool, racerSlot, 1, 1, 1);
    }
    char *car = (char *)slot->obj;
    if (*(signed char *)(car + 0x242b) != g_netSession.FindPlayerSlot(p->id))
        return;
    ((SMatPair *)(b + 0x3b70))[*(int *)(b + 0x4d70)] = pair;
    SMatPair *ring = (SMatPair *)(b + 0x3b70) + *(int *)(b + 0x4d70);
    *(int *)(b + 0x4d70) += 1;
    Func_FFDD0(*(short *)(b + 0x6ea), (CMatrix *)&ring->b, (CMatrix *)&ring->a, &ring->z[2], *(CMatrix **)(car + 0x204));
    unsigned char &moving = ring->m_b1;     // 1 = blend towards the pose, 0 = snap to it
    moving = 1;
    if (!(Abs(ring->z[2].x) <= 5.0f && Abs(ring->z[2].y) <= 5.0f && Abs(ring->z[2].z) <= 5.0f))
        moving = 0;
    *(int *)(b + 0x4d74) = *(short *)(b + 0x6ea);
}

// FUNCTION: 0x00101700 ??4SMatPair@@QAEAAU0@ABU0@@Z
// Copies one matrix-pair slot (dst = this in EAX, src in ECX).
SMatPair &SMatPair::operator=(const SMatPair &o)
{
    a = o.a;
    b = o.b;
    z[0] = o.z[0];
    z[1] = o.z[1];
    z[2] = o.z[2];
    m_b0 = o.m_b0;
    m_b1 = o.m_b1;
    return *this;
}


// Is traffic driver `id` live and a car (slot kind 4)? Returns its car object, else 0 (inlined twice in 0x101790).
static __forceinline CCarObject *DriverCar(int id)
{
    if (g_trafficSystem.m_freeDrivers[(unsigned)id >> 5] & (1 << (id % 32))) {
        CEntitySlot *slot = (CEntitySlot *)g_trafficDrivers[id].m_16c;
        if (slot && slot->type == 4)
            return slot->obj;
    }
    return 0;
}

// FUNCTION: 0x00101790 ?Func_101790@CNetPlayer@@ (l4c 7 -> MATCH: the peer pointer read in two equal arms. Older, all 7: f38u: both guard bytes through one `const char *` local, one `char` local, both, a FlagSet(const char &) inline, a FlagAt(const char *, int) inline; only scratch registers differ:original loads this+0x6f4 into EAX and the byte into CL (mine ECX/AL), so the stamp goes through ECX not EDX and the pose count through EDX not EAX; everything else, incl. the EBX save and the 0x10EC10 call, agrees; tried: ready/active byte locals, peer pointer local, stamp local, towed==car operand order, unsigned char id, one || guard instead of three early returns = same 7, do-while pose loop = 16; suspect: scratch tie-break from the NONMATCHING callees Func_101120/ApplyCarPose; esc324 (all 7): the guard as a forceinline bool helper (43), both guard bytes through one `NetByteAt(base, ptrOff, off)` inline, a stamp local + shared loop counter, the driver's direct call removed (game has 1 call site, ours 2); class: regalloc tie (instructions identical); esc576: the peer byte through a typed struct pointer, NET_FIELD(char *, 0x6f4)[0x210], the m_race byte raw, separate/nested guards, a bool `ok` value (esc560), `&& this` / `|| !this` (esc562), permuter 500 s mix: all 7; w54c (all 7): the byte as a `bool` member of a typed peer struct, the same behind a nested struct member (like guard 1's m_1a20.m_24), the peer pointer as a member of a CNetPlayer view struct, `((char *)((void **)&m_race)[1])[0x210]`; the guard-3 pair (ecx/al vs the game's eax/cl) is the allocator's free order after guard 1 (ours frees ptr then byte, so the next ptr takes ECX; the game's next ptr takes EAX again), not a source typing; best score 7)
// Applies a decoded car-pose ring entry (e=EAX, this=ECX): runs the car update, queues the pose
// records, then un-validates the poses of any two cars that tow each other and nudges the
// scripted car (id at +0x4D9D).
void CNetPlayer::Func_101790(SRingEntry *e)
{
    // matching: the two arms are the same on purpose (`e` was read just before, so it is never null). No test is left in
    // the code, but the extra temporary gives the peer pointer EAX and its byte CL.
    if (!((SNetRaceRec *)m_race)->m_1a20.m_24 || !(e->m_flags & 4)
        || !*((e ? *(char **)((char *)this + 0x6f4) : *(char **)((char *)this + 0x6f4)) + 0x210))
        return;
    NET_FIELD(int, 0x5dc) = e->m_stamp;
    Func_101120((const SCarPoseMsg *)e);
    NET_FIELD(int, 0x4d70) = 0;
    NET_FIELD(unsigned char, 0x4d78) = 0;
    for (int i = 0; i < e->m_count; i++)
        ApplyCarPose(i, this, e);
    SMatPair *pairs = (SMatPair *)((char *)this + 0x3b70);
    for (int i = 0; i < NET_FIELD(int, 0x4d70); i++) {
        CSlotCar *towed = ((SCrashCar *)DriverCar(pairs[i].m_b0))->m_towed;
        if (!towed)
            continue;
        int n = NET_FIELD(int, 0x4d70);
        int j = 0;
        for (; j < NET_FIELD(int, 0x4d70); j++)
            if (towed == (CSlotCar *)((SCrashCar *)DriverCar(pairs[j].m_b0)))
                break;
        if (j < n) {
            if (!pairs[i].m_b1 || !pairs[j].m_b1) {
                pairs[i].m_b1 = 0;
                pairs[j].m_b1 = 0;
            }
        }
    }
    unsigned char id = NET_FIELD(unsigned char, 0x4d9d);
    if (id != 0xff) {
        if (g_trafficSystem.m_freeDrivers[(unsigned)id >> 5] & (1 << (id % 32))) {
            CEntitySlot *slot = (CEntitySlot *)g_trafficDrivers[id].m_16c;
            if (slot && slot->type == 4)
                ((SCrashCar *)slot->obj)->Func_10EC10(0, (int)g_64ACE8, 0.0f, true);
        }
    }
}
typedef char CheckSize_SPoseTail[sizeof(SPoseTail) == 0x30 ? 1 : -1];

// 0xFF270 CMatrix::Orthonormalise (below; core/matrix.h)

// The traffic car object a pose-ring entry drives (only the fields 0x1019B0 touches).
struct SPoseCar
{
    char          pad000[0x70];
    SMat4         m_cur;            // +0x70 current matrix
    char          pad_b0[0xd0 - 0xb0];
    CVec4         m_vel;            // +0xD0
    char          pad_e0[0x204 - 0xe0];
    SMat4        *m_master;         // +0x204
    char          pad208[0x2424 - 0x208];
    SPoseCar     *m_towed;          // +0x2424
    char          m_2428;
    unsigned char m_2429;           // +0x2429 index of the owner in the pose ring
};

// A pose-ring slot of the traffic world: the car it drives, when it is a live scripted car.
static __forceinline SPoseCar *PoseRingCar(const SMatPair *e)
{
    int id = e->m_b0;
    if (!(g_trafficSystem.m_freeDrivers[(unsigned)id >> 5] & (1 << (id % 32))))
        return 0;
    CEntitySlot *slot = (CEntitySlot *)g_trafficDrivers[id].m_16c;
    if (!slot || slot->type != 4)
        return 0;
    return (SPoseCar *)slot->obj;
}

// The pose ring of a network player.
struct SPoseRingView
{
    char          m_pad[0x3b70];
    SMatPair      m_ring[24];       // +0x3B70
    int           m_count;          // +0x4D70
    int           m_catchUp;        // +0x4D74
    unsigned char m_pending;        // +0x4D78
};

static __forceinline void CopyRows(SMat4 &d, const SMat4 &s)
{
    d.r[0].v = s.r[0].v;
    d.r[1].v = s.r[1].v;
    d.r[2].v = s.r[2].v;
    d.r[3].v = s.r[3].v;
}

// FUNCTION: 0x001019b0
// i1n (98 -> 0): every ring access is indexed (`m_ring[i]`, no entry pointer local), which gives the loop pointer
// the game's +0x20 bias, and the rows go through a reference to the master matrix (its pointer read once).
// Applies the stored pose-ring entries of a player (player on the stack, ret 4): when the flag at
// +0x4D78 is set, hands each entry's velocity to its car and, unless the entry carries the "snap"
// byte, makes its matrix the car's master and current matrix; then while the catch-up count at
// +0x4D74 is positive, blends every flagged entry's step transform into its car's master matrix
// (orthonormalised, translation moved by the entry's step) and drops the count by one.
void __stdcall Func_1019B0(CNetPlayer *p)
{
    SPoseRingView *v = (SPoseRingView *)p;
    if (v->m_pending) {
        v->m_pending = 0;
        for (int i = 0; i < v->m_count; i++) {
            SPoseCar *car = PoseRingCar(&v->m_ring[i]);
            if (car) {
                if (car->m_towed) {
                    int j;
                    for (j = 0; j < v->m_count; j++) {
                        if (v->m_ring[j].m_b0 == car->m_towed->m_2429)
                            break;
                    }
                    if (j >= v->m_count)
                        continue;
                }
                ((CVehicle *)car)->SetVelocity(v->m_ring[i].z[0]);
                car->m_vel = v->m_ring[i].z[1];
                if (!v->m_ring[i].m_b1) {
                    CopyRows(*car->m_master, v->m_ring[i].a);
                    car->m_cur = *car->m_master;
                    NormaliseLook((CMatrix *)&car->m_cur);
                }
            }
        }
    }
    if (v->m_catchUp > 0) {
        for (int i = 0; i < v->m_count; i++) {
            if (!v->m_ring[i].m_b1)
                continue;
            SPoseCar *car = PoseRingCar(&v->m_ring[i]);
            if (car) {
                SMat4 m;
                CVec4 pos;
                pos = car->m_master->r[3];
                *(CMatrix *)&m = *(CMatrix *)car->m_master * *(CMatrix *)&v->m_ring[i].b;
                m.r[3].v = _mm_add_ps(pos.v, v->m_ring[i].z[2].v);
                ((CMatrix &)m).Orthonormalise();
                CopyRows(*car->m_master, m);
                car->m_cur = *car->m_master;
                NormaliseLook((CMatrix *)&car->m_cur);
            }
        }
        v->m_catchUp -= 1;
    }
}

// FUNCTION: 0x00101c90 ?Func_101C90@CNetPlayer@@
// Matching notes: RemoveEntry is declared (ring, e) (the game sets e=EAX before ring=EBX), the old stamp is
// read twice from the field (`*(int *)` for the -1 test, `*(unsigned short *)` for IsStampNewer) and 0x4D8C is
// cleared before the m_179c restore (esc144). esc303: the stamp stays 16-bit all the way down: `now` is an
// unsigned short passed raw to Func_100BB0(unsigned short), which hands it to SSampleRing::Add(unsigned short,
// ..) and Func_1012B0(m, unsigned short); with all three ushort (and the driver's extra direct 100BB0 call gone:
// the game's only caller is here) the `movzx` goes and the 100BB0 entry keeps id=EAX, this=ECX.
// Per-tick receive step (this=EAX): stamps the player, then (when the lobby clock runs and the
// player is a live remote) feeds the entry ring, applies the oldest due entry, and watches the
// age of the last arrival: more than 180 ticks quiet switches the race record to state 2.
void CNetPlayer::Func_101C90()
{
    char *b = (char *)this;
    unsigned short clk = (unsigned short)g_netClock;
    if (clk == 0xffff)
        clk = 0;
    *(int *)(b + 0x10) = clk;
    Func_100950();
    if (b[0x5d4] && !b[0x5d5] && *(int *)(b + 0x6f4) && g_netClockBase != -1) {
        unsigned short now = NetClockSinceBase();
        unsigned short d = now -*(unsigned short *)(b + 0x5e0) - g_netStampLead;
        if (d == 0xffff)
            d = 0;
        Func_100BB0(now);
        SEntryRing *ring = (SEntryRing *)this;
        SRingEntry *e = ring->FindAndPrune(d);
        if (e) {
            if (*(int *)(b + 0x5dc) == -1 || IsStampNewer((const char *)e, *(unsigned short *)(b + 0x5dc)))
                Func_101790(e);
            RemoveEntry(ring, e);
        }
        Func_1019B0(this);
        unsigned short last = *(unsigned short *)(b + 0x4d84);
        if (last != 0xffff) {
            unsigned short now = (unsigned short)g_netClock;
            if (now == 0xffff)
                now = 0;
            if (SeqDiff(now, last, 0x5555) > 180) {
                if (!b[0x4d8c]) {
                    *(int *)(b + 0x4d88) = 0;
                    b[0x4d8c] = 1;
                    *(int *)(b + 0x4d80) = ((SNetRaceRec *)m_race)->m_179c;
                    ((SNetRaceRec *)m_race)->m_179c = 2;
                    return;
                }
                if (++*(int *)(b + 0x4d88) > 30)
                    ((SNetRaceRec *)m_race)->m_18f8 = 0;
                if (*(int *)(b + 0x4d88) > 60)
                    *(int *)(b + 0x4d88) = 0;
            } else if (b[0x4d8c]) {
                b[0x4d8c] = 0;
                ((SNetRaceRec *)m_race)->m_179c = *(int *)(b + 0x4d80);
            }
        }
    }
}

static __forceinline int FreeSlotOf(CNetSession *s)
{
    int n = s->m_numPlayers;
    int i = 0;
    if (0 < n) {
        CNetPlayer **pp = s->m_players;
        do {
            if (*pp == 0)
                return i;
            i++;
            pp++;
        } while (i < n);
    }
    return -1;
}

// FUNCTION: 0x00101e10
// Send-rate gate for this player (player on the stack, ret 4). While flow cars are assigned to the
// free session slot, works out the minimum number of ticks between two sends from the bandwidth
// budget (10240 shared by the players, minus 76 bytes of overhead at the player's rate, per 22 bytes per
// car); false when the last send (+0x6E8) is more recent than that.
bool __stdcall Func_101E10(CNetPlayer *p)
{
    int hits = 0;
    if (g_hudCarCount == 0)
        return true;
    int cap = g_game.IsShowingReplay() ? 0x18 : 8;
    int players = 0;
    for (int i = 0; i < g_netSession.m_numPlayers; i++)
        if (g_netSession.m_players[i])
            players++;
    float fplayers = (float)players;
    int numCars = g_hudCarCount;
    for (int i = 0; i < numCars; i++) {
        CFlowCar *car = g_flowCars[i];
        int slot = FreeSlotOf(*(CNetSession **)((char *)p + 0x0c));
        if (*(signed char *)((char *)car + 0x242b) == slot) {
            if (hits >= cap)
                break;
            hits++;
        }
    }
    if (hits != 0) {
        float fhits = (float)(unsigned)(hits * 0x16);
        float perCar = (g_k39A34C / fplayers - (60.0f / (float)*(short *)((char *)p + 0x6ea)) * 76.0f) / fhits;
        int minGap = (int)ceil(60.0f / perCar);
        int clk = g_netClock;
        if ((unsigned short)clk == 0xffff)
            clk = 0;
        unsigned short last = *(unsigned short *)((char *)p + 0x6e8);
        if (last != 0xffff) {
            unsigned short diff;
            if ((unsigned short)clk < 0x5555 && last > 0xaaaa)
                diff = clk - last - 1;
            else
                diff = clk - last;
            if ((int)diff < minGap)
                return false;
        }
        *(unsigned short *)((char *)p + 0x6e8) = (unsigned short)clk;
    }
    return true;
}

// A scheduling stamp: network clock minus the lobby clock base (0xFFFF reads as 0), inlined.
static __forceinline unsigned short NetStamp()
{
    int now = g_netClock;
    if ((short)now == -1)
        now = 0;
    unsigned short d = (unsigned short)(now - g_netClockBase);
    if (d == 0xffff)
        return 0;
    return d;
}

// FUNCTION: 0x00101fa0
// Chooses the next send stamp for this player (this in ESI, out on the stack, ret 4): the
// current stamp while a burst is pending, otherwise the next stamp in this player's slot of
// the send cycle that is newer than the last one.
bool CNetPlayer::Func_101FA0(unsigned *out)
{
    *out = 0xffffffff;
    int slot = g_netSession.FindPlayerSlot(id);
    CNetSession *session = *(CNetSession **)((char *)this + 0x0c);
    int freeIdx = FreeSlotOf(session);
    int t = NetStamp();
    char *raw = (char *)this;
    if (raw[0x6f8] & 1)
        return false;
    signed char burst = raw[0x4d79];
    if (burst > 0) {
        raw[0x4d79] = burst - 1;
        *(int *)(raw + 0x6ec) = t;
        *out = t;
        return true;
    }
    int interval = *(short *)(raw + 0x6ea);
    int rem = t % interval;
    int want = slot;
    if (slot == 5)
        want = freeIdx;
    if (rem == want) {
        *(int *)(raw + 0x6ec) = t;
        *out = t;
        return true;
    }
    int next = want - rem + t;
    if (next > t)
        next -= interval;
    if (next < 0 || next <= *(int *)(raw + 0x6ec))
        return false;
    *(int *)(raw + 0x6ec) = next;
    *out = next;
    return true;
}

// Queue of 0x16-byte records (0x18 of them from +0x30; the count byte is at +0x2B). Placeholder name.
struct CNetRecQueue
{
    char          pad[0x2b];
    unsigned char m_count;              // +0x2B
    char          pad2c[4];
    char          m_recs[0x18][0x16];   // +0x30

    // 0x103F50: this=ESI, d=EDX, c=ECX, a/b on the stack (ret 8). esc102: a member with d declared before c
    // (game call sites set up ECX, then EDX, then `this`: reverse declaration order).
    void Push(const SRec16 *d, const SRec16 *c, unsigned char a, int b);
};

// Raw views for the send step below (the flow car and the local slot car are only partly known).
// (A macro: a __forceinline template accessor is not expanded under inline_depth(0) below.)
#define NRAW(T, p, off) (*(T *)((char *)(p) + (off)))
void PostMsg08(CNetMsgHeader *m);

#pragma inline_depth(0)     // CVec4::operator= (0x116A0) and FindFreeSlot stay calls here, as in the game
// FUNCTION: 0x001020A0 ?Func_1020A0@CNetPlayer@@
// matching (i5s, 309 -> MATCH): `gate` is one `&&`; GetRec's results are used in place (no named SRec16); the message
// address is formed at each use and named only after PackFull, in both arms; the gated arm comes first; `count` is
// zeroed before PackFull; Push takes the tag as unsigned char; SPoseTailPack is 0x30 bytes.
// Builds and queues the local car's pose message (this on the stack, ret 4): when the lobby clock
// runs, the player is a live local and the send stamp is due, packs the slot car's state into the
// 0x30-byte message at +0x6F8 (PackFull) and, while the send-rate gate allows, appends one 0x16-byte
// record per flow car that belongs to the free session slot (and per car it tows); then posts the
// message with the record count folded into its length and resets the input tables.
void CNetPlayer::Func_1020A0()
{
    char *b = (char *)this;
    if (!m_5D4 || b[0x5d5])
        return;
    if (g_netClockBase == -1)
        return;
    CSlotCar *car = g_slotCars[*(signed char *)((char *)&g_raceState + 0x1a08)].car;
    if (!car)
        return;
    unsigned stamp;
    if (!Func_101FA0(&stamp))
        return;
    if (((CTaskMode *)*(void **)((char *)g_session + 0x1b8))->ReplayType() == 3)
        return;
    CVec4 pos;
    pos.v = car->velocity.v;
    CVec4 rec;
    rec = *(const CVec4 *)&(const SRec16 &)((SObjD0 *)car)->GetRec();
    unsigned extra = stamp;
    if ((unsigned short)extra == 0xffff)
        extra = 0;
    bool gate = NRAW(unsigned char, car, 0x210) && Func_101E10(this);
    SPoseTailPack tail;
    switch (((CTaskMode *)*(void **)((char *)g_session + 0x1b8))->ReplayType()) {
    case 0:
    case 3:
    case 4:
    case 5:
        tail.m_04 = (int)(NRAW(float, &g_raceState, 0x1710) * 255.0f);
        tail.m_08 = 0;
        break;
    case 2:
        tail.m_04 = (int)(NRAW(float, &g_raceState, 0x1710) * 255.0f);
        tail.m_08 = 0;
        if (NRAW(unsigned char, &g_raceState, 0x11be))
            tail.m_08 = 1;
        if (NRAW(unsigned char, &g_raceState, 0x11bd))
            tail.m_08 |= 2;
        break;
    }
    tail.m_0C = b[0x4d9c];
    tail.m_10 = NRAW(int, car, 0x1524);
    tail.m_14 = NRAW(unsigned char, car, 0x210);
    tail.m_15 = NRAW(unsigned char, car, 0x1528);
    tail.m_16 = NRAW(unsigned char, car, 0x1446);
    tail.m_1c = (const unsigned char *)(b + 0x4d8d);
    tail.m_20 = (const unsigned char *)(b + 0x4d93);
    tail.m_17 = b[0x4d99];
    tail.m_18 = b[0x4d9a];
    tail.m_19 = b[0x4d9b];
    tail.m_1a = NRAW(unsigned char, &g_raceState, 0x19f4) == 0;
    tail.m_00 = NRAW(signed char, m_race, 0x19bc);
    int len;
    if (gate) {
        int count = 0;
        ((CPoseMatrixFull *)((char *)&g_raceState + 0x5c))->PackFull((SCarFullMsg *)(b + 0x6f8), &pos, &rec, (SByte3 *)((char *)&g_raceState + 0x24c0), &tail, (unsigned short)extra);
        CNetRecQueue *msg = (CNetRecQueue *)(b + 0x6f8);
        int cap = g_game.IsShowingReplay() ? 0x18 : 8;
        int n = g_hudCarCount;
        for (int i = 0; i < n; i++) {
            CFlowCar *fc = g_flowCars[i];
            CNetSession *session = *(CNetSession **)(b + 0x0c);
            if (NRAW(signed char, fc, 0x242b) != session->FindFreeSlot())
                continue;
            pos.v = NRAW(CVec4, fc, 0xb0).v;
            rec = *(const CVec4 *)&(const SRec16 &)((SObjD0 *)fc)->GetRec();
            int tick = NRAW(int, fc, 0x204);
            unsigned char tag = NRAW(unsigned char, fc, 0x2429);
            if (count >= cap)
                break;
            if (NRAW(unsigned char, fc, 0x2428))
                continue;
            CFlowCar *tow = NRAW(CFlowCar *, fc, 0x2424);
            if (tow) {
                CVec4 pos2;
                pos2.v = NRAW(CVec4, tow, 0xb0).v;
                CVec4 rec2;
                rec2 = *(const CVec4 *)&(const SRec16 &)((SObjD0 *)tow)->GetRec();
                if (count + 1 >= cap)
                    break;
                msg->Push((const SRec16 *)&pos2, (const SRec16 *)&rec2, NRAW(unsigned char, tow, 0x2429), NRAW(int, tow, 0x204));
                count++;
            }
            msg->Push((const SRec16 *)&pos, (const SRec16 *)&rec, tag, tick);
            count++;
        }
        PostMsg08((CNetMsgHeader *)msg);
        len = count * 0x16 + 0x30;
    } else {
        ((CPoseMatrixFull *)((char *)&g_raceState + 0x5c))->PackFull((SCarFullMsg *)(b + 0x6f8), &pos, &rec, (SByte3 *)((char *)&g_raceState + 0x24c0), &tail, (unsigned short)extra);
        CNetRecQueue *msg = (CNetRecQueue *)(b + 0x6f8);
        PostMsg08((CNetMsgHeader *)msg);
        len = 0x30;
    }
    Func_1027C0();
    Func_1B73F0(8, len);
}
#pragma inline_depth()

// FUNCTION: 0x00102470
// Virtual slot 1: drops the player's voice peer and clears its connection record.
void CB3NetworkPlayer::Reset()
{
    g_netComms.RemoveVoicePeer(m_id);
    m_04 = 0;
    m_id = -1;
    strncpy(m_addr, "0.0.0.0", sizeof(m_addr));
    m_24 = -1;
    m_28 = -1;
    ((CNetPlayer *)this)->Func_1B7380();
}

// A message carrying a variable-length payload (type 0x13): size at +0x10, an extra value at
// +0x14, data from +0x18.
struct CNetMsgBlob : CNetMsgHeader
{
    unsigned size;                  // +0x10
    int      m_14;                  // +0x14
    char     data[1];               // +0x18

    void Post(unsigned n, const void *src, int v);
};
void PostSnapshotMsg(CNetMsgHeader *m, const CSnapshotBuffer *snap);

// FUNCTION: 0x001024c0 ?SendSnapshotStep@CNetPlayer@@
// One step of sending the snapshot to this player in 1000-byte chunks (state at +0x1760: 0 post
// the header message, 1 wait for its ack, 2 post chunk +0x1764, 3 wait for the chunk ack, 4
// done). Returns true once every chunk was acknowledged.
bool CNetPlayer::SendSnapshotStep(const CSnapshotBuffer *snap, const void *data)
{
    char *b = (char *)this;
    int chunks = (int)snap->hdr.size / 1000;
    if ((int)snap->hdr.size % 1000 != 0)
        chunks++;
    switch (*(int *)(b + 0x1760)) {
    case 0:
        b[0x4f5] = 0;
        *(unsigned short *)(b + 0x4f6) = 0xffff;
        *(int *)(b + 0x1764) = 0;
        PostSnapshotMsg((CNetMsgHeader *)(b + 0xd60), &g_snapshot);
        *(int *)(b + 0x1760) = 1;
        return false;
    case 1:
        if (b[0x4f5] == 0)
            return false;
        *(int *)(b + 0x1760) = 2;
        return false;
    case 2: {
        unsigned short clock = (unsigned short)g_netClock;
        if (clock == 0xffff)
            clock = 0;
        *(unsigned short *)(b + 0x1768) = clock;
        int idx = *(int *)(b + 0x1764);
        unsigned n;
        if (idx == chunks - 1)
            n = (int)snap->hdr.size % 1000;
        else
            n = 1000;
        ((CNetMsgBlob *)(b + 0xe40))->Post(n, (const char *)data + idx * 1000, idx * 1000);
        *(int *)(b + 0x1760) = 3;
        return false;
    }
    case 3:
        if (*(unsigned short *)(b + 0x4f6) != *(unsigned short *)(b + 0x1768))
            return false;
        if (*(int *)(b + 0x1764) == chunks - 1) {
            *(int *)(b + 0x1760) = 4;
            return true;
        }
        (*(int *)(b + 0x1764))++;
        *(int *)(b + 0x1760) = 2;
        return false;
    case 4:
        return true;
    }
    return false;
}

// FUNCTION: 0x00102600
// Virtual slot 2: the embedded record at +0x4B8.
char *CB3NetworkPlayer::Vfn02()
{
    return (char *)this + 0x4B8;
}

// The player's table of (id, state) pairs at +0x500 with the copy last sent to the others, and
// the payload of the type 9 message that carries it (+0xC90).
struct SPlayerTable
{
    int ids[8];             // +0x00
    int states[8];          // +0x20
    int sentIds[8];         // +0x40
    int sentStates[8];      // +0x60
};

struct SPlayerListMsg : CNetMsgHeader
{
    int ids[8];             // +0x10
    int states[8];          // +0x30
};

// The part of CNetPlayer that SendPlayerList works on.
struct SPlayerListView
{
    char           pad000[0x500];
    SPlayerTable   list;                    // +0x500
    char           pad580[0xc80 - 0x580];
    SPlayerListMsg msg;                     // +0xC80
};

// FUNCTION: 0x00102610 ?SendPlayerList@@YIXHPAUCNetPlayer@@@Z (MATCH m9h 6 -> 0, 38 forms: the message copy with a
// byte counter, its source through a `states` local. History: m8h 6 unchanged, 14 forms: source and target pointers from the counter 177-210, others 6-89. m3c 6 unchanged, 12 forms (equal arms and volatile accesses in the copy 6). i4s 99 -> 6 (about 2,000 climbed): the table and
// the message as members of one view of the player, a count local, the message copy with a walked source and an indexed
// destination. Left: `mov eax,ebp` stands before `lea ecx,[edx+0xcb0]` in ours, after it in the game; ~60 forms of that copy
// (helpers, pointer / reference locals, AssignRef, index types) are all 6, two walked pointers 52. Older: body shape and p in EDX agree (fastcall dummy first param); original keeps the states pointer live in EBP across the function and makes separate src/dst pointer bumps in the message copy, mine merges them (ecx+eax addressing) and drops EBP; tried: indexed loops, struct overlay, pointer loops, fastcall dummy, dst/src declaration order; esc379 (best stays 99): the game loads m_numPlayers once (`mov edi,[count]` before the loop), but a hoisted `count` local scores 105 (sp still in EAX, not EBP), plus dst from msg+0x30 139, an indexed SPlayerListMsg copy 192)
// Rebuilds the player's table of (id, state) pairs from the session (unused slots are -1 / 5)
// and, when it differs from the last sent copy and no message is pending, queues a type 9
// message carrying the table (header at +0xC80).
void __fastcall SendPlayerList(int unused, CNetPlayer *p)
{
    SPlayerListView *v = (SPlayerListView *)p;
    int *states = v->list.states;
    int *state = states;
    int left = 8;
    do {
        state[-8] = -1;
        *state++ = 5;
    } while (--left);
    int count = g_netSession.m_numPlayers;
    for (int i = 0; i < count; i++) {
        CNetPlayer *pl = g_netSession.m_players[i];
        if (pl) {
            v->list.ids[i] = pl->id;
            v->list.states[i] = pl->m_4F0;
        }
    }
    for (int i = 0; i < 8; i++) {
        if (v->list.sentIds[i] != v->list.ids[i] || v->list.sentStates[i] != v->list.states[i])
            goto changed;
    }
    return;
changed:
    if (!(v->msg.flags & NETMSG_PENDING) && p->m_4F0 == 3) {
        // matching: the copy counts in bytes (m9h); an int index stays in the addresses or merges the two sides, a walked
        // source is set up before the target. ids stand 32 bytes in front of states in both tables.
        for (int k = 0; k < 32; k += 4) {
            *(int *)((char *)v->msg.ids + k) = *(const int *)((const char *)states + k - 32);
            *(int *)((char *)v->msg.states + k) = *(const int *)((const char *)states + k);
        }
        unsigned short clock = (unsigned short)g_netClock;
        if (clock == 0xffff)
            clock = 0;
        if (v->msg.flags & NETMSG_STALE)
            v->msg.flags &= ~NETMSG_STALE;
        v->msg.stamp = clock;
        v->msg.flags |= NETMSG_PENDING;
        v->msg.type = 9;
        v->msg.reliable = 1;
        int i = 0;
        do {
            v->list.sentIds[i] = v->list.ids[i];
            v->list.sentStates[i] = v->list.states[i];
            i++;
        } while (i < 8);
    }
}

// Clears `ok` unless p's (id, state) table holds `id` acknowledged (state 3).
static __forceinline void CheckPeerAcked(CNetPlayer *p, int id, bool &ok)
{
    for (int k = 0; k < NET_MAX_PLAYERS; k++)
        if (p->m_blockA[k] == id && p->m_blockB[k] == 3)
            return;
    ok = false;
}

// FUNCTION: 0x00102730
// i1n: the check clears one flag of the caller through a reference (the flag then keeps its stack slot).
// True when the local player and every other connected player are acknowledged (state 3) in
// this player's table of (id, state) pairs.
bool __stdcall AllPeersReady(CNetPlayer *p)
{
    CONV_STACK(p);    // i4s / i2o: the whole-program link puts p in EBX, the game pushes it (0xA062F)
    int count = g_netSession.m_numPlayers;
    bool ok = true;
    CheckPeerAcked(p, (*(CNetSession **)((char *)p + 0x0c))->m_localPlayerId, ok);
    if (!ok)
        return ok;
    for (int j = 0; j < count; j++) {
        CNetPlayer *other = g_netSession.m_players[j];
        if (!other || other == p)
            continue;
        CheckPeerAcked(p, other->id, ok);
        if (!ok)
            break;
    }
    return ok;
}

// FUNCTION: 0x001027c0
void CNetPlayer::Func_1027C0()
{
    ClearInputTables(this);
}

// ---- 0x102810 ----
// Views of the objects DealWithShuntsAndSlams calls through vtables (only the slots it uses).
class CNetVObj
{
public:
    virtual void S00(); virtual void S01();
    virtual void S02(int a, int b);
    virtual void S03(); virtual void S04(); virtual void S05(); virtual void S06(); virtual void S07();
    virtual void S08(int a);
};
class CNetVMode
{
public:
    virtual void S00(); virtual void S01(); virtual void S02(); virtual void S03();
    virtual void S04(); virtual void S05(); virtual void S06(); virtual void S07();
    virtual void S08(); virtual void S09(); virtual void S10(); virtual void S11();
    virtual void S12(); virtual void S13(); virtual void S14(); virtual void S15();
    virtual int  S16();
};
// The sub-object at (local racer + 0x13F4)->+0x11F4 (a hit/shunt timer block).
struct SShuntBlock
{
    char          pad00[0x10];
    unsigned char m_10, m_11;
    char          pad12[0x130 - 0x12];
    int           m_130;
    int           m_134;
    float         m_138;
    char          pad13c[0x148 - 0x13c];
    CRacer       *m_148;
};
struct SLocalSlotView { char pad[0x13F4]; char *m_13f4; };

bool Func_198E60(CRacer *victim, CRaceProgress *p);     // 0x198E60 (score.cpp)

// The race object's byte at +0x19A8 (inlined accessors).
static inline bool NetRaceFlag(CNetVObj *race) { return *((char *)race + 0x19a8) != 0; }
static inline void NetRaceSetFlag(CNetVObj *race, bool on)
{
    if (*((bool *)race + 0x19a8) != on) {
        *((bool *)race + 0x19a8) = on;
        race->S08(on);
    }
}

// esc687 (esc568 wrapper, one level below the realigning holder Func_101120 as esc683 did for the sound): called
// straight from DealWithShuntsAndSlams, RegisterNetworkSlam 0x197680 handed the aligned context on to SlamImpl
// 0x1989A0, which lost `mine` = EAX in the whole-program link (hubscan: this object, depth 2). The trading-paint
// calls stay direct: the game's TradingPaintImpl 0x1987A0 takes everything on the stack.
static __forceinline void NetSlam(bool flag, CRacer *racer, CRaceProgress *other)
{
    RegisterNetworkSlam(flag, racer, other, 0);
}

// FUNCTION: 0x00102810
// esc246 (ddc): the race byte's double test comes from the accessors taking p's race pointer twice,
// `NetRaceFlag(race)` then `NetRaceSetFlag(race, false)`; a session local in the first S16 branch gives its
// EAX load (was 26).
// Applies the shunt/slam tail of a received car message: cools down a pending contact, restarts the
// local slot's contact timer and the effects, then registers the event the tail names (0..4)
// against the racer it names.
void __stdcall DealWithShuntsAndSlams(CNetPlayer *p, SPoseTail *tail)
{
    int &cooldown = *(int *)((char *)p + 0x4da4);
    if (cooldown > 0) {
        cooldown--;
    } else {
        if (tail->m_17) {
            (*(CNetVObj **)((char *)p + 0x6f4))->S08(0);
            cooldown = 5;
        }
        if (tail->m_18) {
            CLocalSlot *a = g_localCountA > 0 ? &g_localSlotA : 0;
            int idx = g_raceState.racerPool[0].progress.slot;
            CrashStartCall(g_64ACE8, (CSlotCar *)a, idx, 0, 0);
            ((CNetVObj *)a)->S02(idx, 0);
            ((CNetVObj *)a)->S08(1);
            *(float *)((char *)a + 0x3a74) = g_worldTime;
            cooldown = 5;
        }
        if (tail->m_19) {
            CLocalSlot *a = g_localCountA > 0 ? &g_localSlotA : 0;
            SShuntBlock *r = (SShuntBlock *)(((SLocalSlotView *)a)->m_13f4 + 0x11f4);
            if (!g_game.IsShowingReplay() && r->m_130 > 0xd0) {
                CSnapSession *session = g_session;
                if ((*(CNetVMode **)((char *)session + 0x1b8))->S16())
                    r->m_134 = Max(0, r->m_134);
            } else {
                r->m_11 = 1;
                (*(CNetVMode **)((char *)g_session + 0x1b8))->S16();
                r->m_130 = 0xd0;
                r->m_134 = Max(0, r->m_134);
                r->m_138 = r->m_148->progress.time;
                r->m_10 = 1;
            }
            // esc683: through the inline helper: this function runs under Func_101120's realigned frame, and the
            // direct call took FindSound 0x1C9E50's id out of EBX for the whole program (hubscan depth 2).
            SfxPlayInline(g_sfx.m_channelA, 0xB929D77B9C000000ui64, 1.0f, 1.0f, false, 0.0f);
        }
    }
    *(unsigned char *)((char *)p + 0x4d9d) = tail->m_0C;
    if (tail->m_1a && NetRaceFlag(*(CNetVObj **)((char *)p + 0x6f0)))
        NetRaceSetFlag(*(CNetVObj **)((char *)p + 0x6f0), false);
    switch (tail->m_2c) {
    case 4: {
        CRacer *other = g_raceState.racers[tail->m_28];
        if (tail->m_24) ((CRacer *)p->m_race)->progress.LinkRacer(other);
        else other->progress.LinkRacer((CRacer *)p->m_race);
        break;
    }
    case 3: {
        CRacer *other = g_raceState.racers[tail->m_28];
        if (tail->m_24) RegisterNetworkTradingPaint(true, other, &((CRacer *)p->m_race)->progress, 0);
        else RegisterNetworkTradingPaint(true, (CRacer *)p->m_race, &other->progress, 0);
        break;
    }
    case 2: {
        CRacer *other = g_raceState.racers[tail->m_28];
        if (tail->m_24) NetSlam(true, other, &((CRacer *)p->m_race)->progress);
        else NetSlam(true, (CRacer *)p->m_race, &other->progress);
        break;
    }
    case 1: {
        CRacer *other = g_raceState.racers[tail->m_28];
        if (tail->m_24) NetSlam(false, other, &((CRacer *)p->m_race)->progress);
        else NetSlam(false, (CRacer *)p->m_race, &other->progress);
        break;
    }
    case 0: {
        CRacer *other = g_raceState.racers[tail->m_28];
        if (tail->m_24) Func_198E60(other, &((CRacer *)p->m_race)->progress);
        else Func_198E60((CRacer *)p->m_race, &other->progress);
        break;
    }
    }
}

// FUNCTION: 0x00102b50
// Clears the player's byte at +0x4B0 and dword at +0x4F0 (only after the front end left the
// lobby, g_fe_5A375A). No direct callers.
void ClearPlayerFlag4B0(CNetPlayer *p)
{
#define g_fe_5A375A IN_OBJECT(g_netSession, 0x30dda, bool *)  // 0x005A375A
    if (g_fe_5A375A) {
        unsigned char *b = (unsigned char *)p + 0x4b0;
        if (*b) {
            *b = 0;
            p->m_4F0 = 0;
        }
    }
}

// A record kept per peer (only the fields the two copies below touch).
struct SPeerRec
{
    char           pad0[0x08];
    int            m_08;            // +0x08
    int            m_0C;            // +0x0C
    char           pad10[0x3c - 0x10];
    int            m_3c;            // +0x3C
    char           pad40[0x68 - 0x40];
    int            m_68;            // +0x68
    char           pad6c[0x84 - 0x6c];
    int            m_84;            // +0x84
    int            m_88;            // +0x88
    int            m_8c;            // +0x8C
    int            m_90;            // +0x90
    unsigned char  m_94;            // +0x94
    unsigned char  m_95;            // +0x95
    char           pad96[2];
    int            m_98;            // +0x98
    char           pad9c[4];
    unsigned char  m_a0, m_a1, m_a2;    // +0xA0
};

// The packed form (0x30 bytes).
struct SPeerMsg
{
    unsigned char  m_tag;           // +0x00 (1 on write)
    unsigned char  m_a0, m_a1, m_a2;    // +0x01
    int            m_04;            // +0x04
    int            m_08;            // +0x08
    int            m_0C;            // +0x0C
    int            m_10;            // +0x10
    int            m_14;            // +0x14
    int            m_18;            // +0x18
    int            m_1c;            // +0x1C
    int            m_20;            // +0x20
    int            m_24;            // +0x24
    unsigned char  m_28, m_29;      // +0x28
    char           pad2a[2];
    int            m_2c;            // +0x2C
};

// FUNCTION: 0x00102b80
// Packs a peer record into its message form (record ECX, message EAX).
// h15c: the message pointer in a local: stores through the parameter itself tell LTCG that the callee only fills *m, and
// it then removes the caller's own message (0x6A130 175 -> 8). The code of this function does not change.
void PackPeer(SPeerMsg *m, const SPeerRec *r)
{
    SPeerMsg *d = m;
    d->m_tag = 1;
    d->m_a0 = r->m_a0;
    d->m_a1 = r->m_a1;
    d->m_a2 = r->m_a2;
    d->m_04 = r->m_08;
    d->m_08 = r->m_0C;
    d->m_0C = r->m_3c;
    d->m_10 = r->m_68;
    d->m_1c = r->m_88;
    d->m_18 = r->m_84;
    d->m_20 = r->m_8c;
    d->m_24 = r->m_90;
    d->m_28 = r->m_94;
    d->m_29 = r->m_95;
    d->m_2c = r->m_98;
}

// FUNCTION: 0x00102c00
// The reverse: unpacks a message into a peer record (record EAX, message ECX).
void UnpackPeer(const SPeerMsg *m, SPeerRec *r)
{
    r->m_a0 = m->m_a0;
    r->m_a1 = m->m_a1;
    r->m_a2 = m->m_a2;
    r->m_0C = m->m_08;
    r->m_3c = m->m_0C;
    r->m_68 = m->m_10;
    r->m_88 = m->m_1c;
    r->m_84 = m->m_18;
    r->m_8c = m->m_20;
    r->m_90 = m->m_24;
    r->m_94 = m->m_28;
    r->m_95 = m->m_29;
    r->m_98 = m->m_2c;
}

// FUNCTION: 0x00102c70
void PostMsg0A(CNetMsgHeader *m)
{
    unsigned short clock = (unsigned short)g_netClock;
    if (clock == 0xffff)
        clock = 0;
    if (m->flags & NETMSG_STALE)
        m->flags &= ~NETMSG_STALE;
    m->type = 0x0a;
    m->stamp = clock;
    m->reliable = 1;
    m->flags |= NETMSG_PENDING;
}

// ---- p282_net: the pose packers (inverses of CPoseMatrix::Unpack / CPoseMatrixFull::UnpackFull) and
// the player record initialiser.

// Clamps in place to -1..1.
static __forceinline float &ClampUnit(float &v)
{
    if (v > 1.0f)
        v = 1.0f;
    else if (v < -1.0f)
        v = -1.0f;
    return v;
}
static __forceinline float ATan2Ref(const float &y, const float &x)
{
    return ATan2(y, x);
}
static __forceinline unsigned char AngleByte(float ang)
{
    // the game reads +pi from the object 0x39BF24 twice and -pi from the float pool (0x3B1874)
    return (unsigned char)((MinF(g_k39BF24, MaxF(-3.14159274f, ang)) + g_k39BF24) * krNetSteps);
}

// FUNCTION: 0x00102CA0
// i1n: the clamp works in place and returns its argument's reference; one named reference per ATan2 pair and
// ATan2 through a by-reference wrapper decide which values reach the asm in registers (74 -> 0).
// The three angle bytes of the matrix in EAX (inverse of BuildRotationBytes): a = roll-like
// atan2(row0.y, row0.x), b = atan2(row1.z, row2.z), c = asin-like pitch from row0.z.
void ExtractRotationBytes(const CMatrix *m, unsigned char *a, unsigned char *b, unsigned char *c)
{
    CMatrix t = *m;
    ClampUnit(t.row[0].z);
    float nz = 0.0f - t.row[0].z;
    float cy = Sqrt(1.0f - nz * nz);
    float pitch = ATan2(nz, cy);
    float rollA, rollB;
    if (Abs(pitch) != 1.57079637f) {   // game 0x39A25C = 0x3FC90FDB (esc308; was 1.5708f)
        ClampUnit(t.row[1].z);
        ClampUnit(t.row[2].z);
        float &y = ClampUnit(t.row[0].y);
        ClampUnit(t.row[0].x);
        rollB = ATan2Ref(t.row[1].z, t.row[2].z);
        rollA = ATan2Ref(y, t.row[0].x);
    } else {
        ClampUnit(t.row[1].x);
        float &y = ClampUnit(t.row[1].y);
        rollB = ATan2(t.row[1].x, y);
        rollA = 0.0f;
    }
    *a = AngleByte(rollA);
    *b = AngleByte(rollB);
    *c = AngleByte(pitch);
}

// 0x005A3964: radians per angle byte (2*pi/255 style scale; set at run time).
CVec4 SinCosVec2(float a, float b);     // 0x000486E0 (src/render/C_vt_003AB368.cpp)
// SinCosVec (0x48680) expanded in place.
static __forceinline CVec4 SinCosInline(float angle)
{
    CVec4 r;
    r.x = Sin(angle);
    r.y = Cos(angle);
    return r;
}

// FUNCTION: 0x00102FD0 BuildRotationBytes
// Builds the rotation part of `out` (ESI) from three angle bytes (yaw-like a, pitch-like b, roll c).
void BuildRotationBytes(unsigned char a, unsigned char b, unsigned char c, CMatrix *out)
{
    float ang0 = (float)a * krByteStep - g_k39BF24;
    float ang1 = (float)b * krByteStep - g_k39BF24;
    float ang2 = (float)c * krByteStep - g_k39BF24;
    CVec4 v;
    v = SinCosVec2(ang2, ang1);
    CVec4 sc = SinCosInline(ang0);
    float sA = sc.x;
    float cA = sc.y;
    float sinc = v.x, cosc = v.y, sinb = v.z, cosb = v.w;
    out->row[0].x = cosc * cA;
    out->row[0].y = cosc * sA;
    out->row[0].z = 0.0f - sinc;
    float t = sinb * cA;
    out->row[1].x = t * sinc - cosb * sA;
    out->row[1].y = sinb * sinc * sA + cosb * cA;
    out->row[1].z = sinb * cosc;
    float u = cosb * cA;
    out->row[2].x = u * sinc + sinb * sA;
    out->row[2].y = cosb * sinc * sA - t;
    out->row[2].z = cosb * cosc;
}

// 0x0040A210: the margin (0.01) added to the bounds below.
extern CVec4F g_boundsMargin;  // 0x0040A210

// World bounds used to unpack positions (0x00752D60 / 0x00752D70) and the margin added (0x0040A200).
#define g_netWorldMin IN_OBJECT(g_world, 0x144360, CVec4 *)  // 0x00752D60
#define g_netWorldMax IN_OBJECT(g_world, 0x144370, CVec4 *)  // 0x00752D70

// Fraction part of |v| (the position fraction and the sign-magnitude 8.8 value both use it).
static __forceinline float AbsFrac(float v, int &whole, bool &neg)
{
    int i = (int)v;
    float frac;
    if (v < 0.0f) {
        neg = true;
        i = -i;
        frac = (0.0f - v) - (float)i;
    } else {
        neg = false;
        frac = v - (float)i;
    }
    whole = i;
    return frac;
}

// Sign-magnitude 8.8 fixed point (bit 15 = sign); the inverse of UnpackFixed88.
static __forceinline unsigned short PackFixed88(float v)
{
    int whole;
    bool neg;
    float frac = AbsFrac(v, whole, neg);
    unsigned w = (whole << 8) - (unsigned)(frac * -256.0f);
    if (neg)
        w |= 0x8000;
    else
        w &= 0x7fff;
    return (unsigned short)w;
}

// Sign-less 16.16 fixed point, of which the caller keeps the fraction word.
static __forceinline unsigned short PackFraction(float v)
{
    int whole;
    bool neg;
    float frac = AbsFrac(v, whole, neg);
    unsigned w = (whole << 16) + (unsigned)(frac * 65536.0f);
    return (unsigned short)w;
}

// Componentwise max / min in SSE inline asm. Unlike vehicle/collisionhull.h's Vec4Max / Vec4Min the reference
// parameters are named in the asm themselves (no pointer copies), so a global operand is `mov edi, offset`.
// HAND-ASM: 0x103306.. `mov esi,[ebp+0x10]; mov edi,0x5A38E0; movaps; maxps` / `mov esi,[esp+0x1c]; mov edi,0x5A3940; minps`.
static __forceinline CVec4 MaxOf(const CVec4 &a, const CVec4 &b)
{
    CVec4 r;
#if defined(_M_IX86)
    __asm
    {
        mov     esi, a
        mov     edi, b
        movaps  xmm0, [esi]
        maxps   xmm0, [edi]
        movaps  r, xmm0
    }
#else
    r.v = _mm_max_ps(a.v, b.v);
#endif
    return r;
}

static __forceinline CVec4 MinOf(const CVec4 &a, const CVec4 &b)
{
    CVec4 r;
#if defined(_M_IX86)
    __asm
    {
        mov     esi, a
        mov     edi, b
        movaps  xmm0, [esi]
        minps   xmm0, [edi]
        movaps  r, xmm0
    }
#else
    r.v = _mm_min_ps(a.v, b.v);
#endif
    return r;
}

// out = v clamped to [lo, hi].
static __forceinline void ClampVec(CVec4 &out, const CVec4 &v, const CVec4 &lo, const CVec4 &hi)
{
    out = MaxOf(v, lo);
    out = MinOf(out, hi);
}

static __forceinline CVec4 VecOf(__m128 v)
{
    CVec4 r;
    r.v = v;
    return r;
}

// Position as a fraction of the padded world bounds, the two velocity vectors clamped to the
// +-127 bounds, then everything quantised. Shared by both packers up to the message offsets.
// FUNCTION: 0x00103150 ?Pack@CPoseMatrix@@ (MATCH m9h 2 -> 0, 64 forms: the sign tested again behind the packed word, one tag store per
// arm. History: 2, m6c 10 forms with the last component packed per arm 12-28; m3c 12 forms of the tag's read and store 2-75; k4s 28 -> 2 with the two volatile reads at the end; left: the second exit reads the tag into CL in the game, AL in ours; the tag stored in each arm 6-28. i1n 169 -> 28: the clamps write one local twice (`out = MaxOf(v, lo); out = MinOf(out, hi)`), the bounds are by-value VecOf temporaries, the sign flag is set first in AbsFrac, and the fraction packer keeps `whole << 16` (dead in the word, but it orders `neg` before `subss`). Tried (28): the last value named, through a pointer, a three-component helper, the tag in a helper, w as int / unsigned short; worse: tag stored first 63, c2 packed before c1 64, `*out++` 117)
void CPoseMatrix::Pack(SCarPoseMsg *msg, char tag, const CVec4 *vel1, const CVec4 *vel2)
{
    CONV_STACK_ASM(msg);    // t4: not CONV_STACK (g17 rule 1: &msg aliases the escaped locals); whole-program 191 -> 169
    ExtractRotationBytes(this, &msg->a, &msg->b, &msg->c);
    CVec4 c1;
    CVec4 c2;
    CVec4 f;
    __m128 lo = _mm_sub_ps(g_netWorldMin.v, g_netWorldMargin.v);
    __m128 hi = _mm_add_ps(g_netWorldMax.v, g_netWorldMargin.v);
    f = MaxOf(VecOf(_mm_add_ps(lo, g_boundsMargin.v)), row[3]);
    f = MinOf(VecOf(_mm_sub_ps(hi, g_boundsMargin.v)), f);
    f.v = _mm_div_ps(_mm_sub_ps(f.v, lo), _mm_sub_ps(hi, lo));
    msg->pos[0] = PackFraction(f.x);
    msg->pos[1] = PackFraction(f.y);
    msg->pos[2] = PackFraction(f.z);
    ClampVec(c1, *vel1, g_boundsMin0, g_boundsMax0);
    ClampVec(c2, *vel2, g_boundsMin1, g_boundsMax1);
    msg->v[0] = PackFixed88(c1.x);
    msg->v[1] = PackFixed88(c1.y);
    msg->v[2] = PackFixed88(c1.z);
    msg->v[3] = PackFixed88(c2.x);
    msg->v[4] = PackFixed88(c2.y);
    // Matching (m9h): PackFixed88 written out, and its sign tested a second time, so that each exit reads the tag into a
    // register of its own (AL / CL). The volatile stores keep the first exit's two stores in order.
    int whole;
    bool neg;
    float frac = AbsFrac(*(MATCH_VOLATILE float *)&c2.z, whole, neg);   // volatile read as in PackFull 0x103950
    unsigned w = (whole << 8) - (unsigned)(frac * -256.0f);
    if (neg)
        w |= 0x8000;
    else
        w &= 0x7fff;
    unsigned short last = (unsigned short)w;
    if (neg) {
        char t = tag;
        *(MATCH_VOLATILE unsigned short *)&msg->v[5] = last;
        *(MATCH_VOLATILE char *)&msg->tag = t;
    } else {
        msg->v[5] = last;
        msg->tag = tag;
    }
}

// Sign-magnitude 8.8 fixed point (bit 15 = sign).
static __forceinline float UnpackFixed88(unsigned short w)
{
    // High byte first: the game converts hi (temp ECX) and then adds the scaled low byte (temp EDX).
    float v = (float)((w >> 8) & 0x7f);
    v += (float)(w & 0xff) * 0.00390625f;
    if (w & 0x8000)
        v = 0.0f - v;
    return v;
}

static __forceinline CVec4 MakePoint(float x, float y, float z)
{
    CVec4 r;
    r.x = x;
    r.y = y;
    r.z = z;
    return r;
}

// A position packed as 16-bit fractions of the world bounds (padded by the margin).
// i1n: the fractions as one by-value vector assigned to a declared local, then the product named, then the sum
// (0x103660 13 -> 0; the same helper serves UnpackFull).
static __forceinline CVec4 UnpackPosition(const unsigned short *pos)
{
    CVec4 lo = Vec4Sub(g_netWorldMin, g_netWorldMargin);
    CVec4 range = CVec4(_mm_sub_ps(Vec4Add(g_netWorldMax, g_netWorldMargin).v, lo.v));
    CVec4 f;
    f = MakePoint((float)pos[0] * (1.0f / 65536.0f), (float)pos[1] * (1.0f / 65536.0f),
                  (float)pos[2] * (1.0f / 65536.0f));
    CVec4 scaled = f * range;
    return Vec4Add(scaled, lo);
}

// FUNCTION: 0x00103660 ?Unpack@CPoseMatrix@@
// esc253 (ddc's forms): UnpackPose wrapper in ApplyCarPose keeps out1 in EBX (R11), hi-first UnpackFixed88.
// i1n (13 -> 0): UnpackPosition's fractions are a by-value MakePoint assigned to a declared local.
// Unpacks a car pose message: rotation (angle bytes) and position into this matrix, two vectors
// into out1 / out2 and the tag byte into *tag.
bool CPoseMatrix::Unpack(const SCarPoseMsg *msg, char *tag, float *out1, float *out2)
{
    BuildRotationBytes(msg->a, msg->b, msg->c, (CMatrix *)this);
    row[3] = UnpackPosition(msg->pos);
    Orthonormalise();
    out1[0] = UnpackFixed88(msg->v[0]);
    out1[1] = UnpackFixed88(msg->v[1]);
    out1[2] = UnpackFixed88(msg->v[2]);
    out2[0] = UnpackFixed88(msg->v[3]);
    out2[1] = UnpackFixed88(msg->v[4]);
    out2[2] = UnpackFixed88(msg->v[5]);
    *tag = msg->tag;
    return true;
}
extern int g_idBlock[31];       // 0x00420BE0 (b6x)
#define g_420C18 g_idBlock[14]  // 0x00420C18 (-1 = unset)

// FUNCTION: 0x00103860
// Resets the bounding-box vectors to (+-127 -+ margin), the shared index and a message header
// (EAX).
void ResetBoundsAndMsg(CNetMsgHeader *m)
{
    g_boundsMax0.z = g_boundsMax0.y = g_boundsMax0.x = 127.0f;
    g_boundsMin0.z = g_boundsMin0.y = g_boundsMin0.x = -127.0f;
    g_boundsMax1.z = g_boundsMax1.y = g_boundsMax1.x = 127.0f;
    g_boundsMin1.z = g_boundsMin1.y = g_boundsMin1.x = -127.0f;
    g_boundsMax0.v = _mm_sub_ps(g_boundsMax0.v, g_boundsMargin.v);
    g_boundsMin0.v = _mm_add_ps(g_boundsMin0.v, g_boundsMargin.v);
    g_boundsMax1.v = _mm_sub_ps(g_boundsMax1.v, g_boundsMargin.v);
    g_boundsMin1.v = _mm_add_ps(g_boundsMin1.v, g_boundsMargin.v);
    if (g_420C18 == -1)
        g_420C18 = 0;
    m->Reset();
}
void __stdcall PickMaskSlot(char *msg, const unsigned char *a, const unsigned char *b, int idx);

// FUNCTION: 0x00103950 ?PackFull@CPoseMatrixFull@@ (k4s 11 -> MATCH: the volatile read of the last component; i1n 152 -> 11 with Pack 0x103150's forms)
void CPoseMatrixFull::PackFull(SCarFullMsg *msg, const CVec4 *vel1, const CVec4 *vel2, const SByte3 *in, const SPoseTailPack *tail, unsigned short extra)
{
    CONV_STACK_ASM(msg);    // t4: as Pack 0x103150; whole-program 174 -> 152
    ExtractRotationBytes(this, &msg->rotA, &msg->rotB, &msg->rotC);
    CVec4 c1;
    CVec4 c2;
    CVec4 f;
    __m128 lo = _mm_sub_ps(g_netWorldMin.v, g_netWorldMargin.v);
    __m128 hi = _mm_add_ps(g_netWorldMax.v, g_netWorldMargin.v);
    f = MaxOf(VecOf(_mm_add_ps(lo, g_boundsMargin.v)), row[3]);
    f = MinOf(VecOf(_mm_sub_ps(hi, g_boundsMargin.v)), f);
    f.v = _mm_div_ps(_mm_sub_ps(f.v, lo), _mm_sub_ps(hi, lo));
    msg->pos[0] = PackFraction(f.x);
    msg->pos[1] = PackFraction(f.y);
    msg->pos[2] = PackFraction(f.z);
    ClampVec(c1, *vel1, g_boundsMin0, g_boundsMax0);
    ClampVec(c2, *vel2, g_boundsMin1, g_boundsMax1);
    msg->v[0] = PackFixed88(c1.x);
    msg->v[1] = PackFixed88(c1.y);
    msg->v[2] = PackFixed88(c1.z);
    msg->v[3] = PackFixed88(c2.x);
    msg->v[4] = PackFixed88(c2.y);
    // matching: the last component is read once into a register of its own (plain read: XMM0 / XMM1 exchanged, 11;
    // named local, pointer, accessor, copied vector: 11 or worse)
    msg->v[5] = PackFixed88(*(MATCH_VOLATILE float *)&c2.z);
    msg->pad2b = 0;
    *(SByte3 *)msg->in = *in;
    msg->m_13 = (unsigned char)tail->m_04;
    msg->m_2e = (unsigned char)tail->m_08;
    msg->m_2f = tail->m_0C;
    msg->f2c = 0;
    msg->f2d = 0;
    if (tail->m_14)
        msg->f2c = 4;
    if (tail->m_15)
        msg->f2c |= 8;
    if (tail->m_16)
        msg->f2c |= 0x10;
    if (tail->m_10 == 1)
        msg->f2c |= 2;
    if (tail->m_10 == 2)
        msg->f2c |= 1;
    if (tail->m_17)
        msg->f2c |= 0x20;
    if (tail->m_18)
        msg->f2c |= 0x40;
    if (tail->m_1a)
        msg->f2c |= 0x80;
    PickMaskSlot((char *)msg, tail->m_1c, tail->m_20, tail->m_00);
    if (tail->m_19) {
        msg->f2d |= 0x80;
        msg->m_26 = extra;
        return;
    }
    msg->m_26 = extra;
}

// FUNCTION: 0x00103f50 ?Push@CNetRecQueue@@QAEXPBUSRec16@@0EH@Z
// Appends a record built from (c, d, a, b) unless the queue is full (this in ESI).
void CNetRecQueue::Push(const SRec16 *d, const SRec16 *c, unsigned char a, int b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    if (m_count < 0x18) {
        ((CPoseMatrix *)b)->Pack((SCarPoseMsg *)m_recs[m_count], (char)a, (const CVec4 *)d, (const CVec4 *)c);
        m_count++;
    }
}

// FUNCTION: 0x00103f80
void PostMsg08(CNetMsgHeader *m)
{
    unsigned short clock = (unsigned short)g_netClock;
    if (clock == 0xffff)
        clock = 0;
    if (m->flags & NETMSG_STALE)
        m->flags &= ~NETMSG_STALE;
    m->type = 8;
    m->stamp = clock;
    m->flags |= NETMSG_PENDING;
}


// The decoded tail as UnpackFull fills it (SPoseTail above names only what the callers read).
struct SPoseTailFull
{
    int           m_00;
    int           m_04;             // +0x04
    int           m_08;             // +0x08
    unsigned char m_0C;             // +0x0C
    char          pad0d[3];
    int           m_10;             // +0x10
    unsigned char m_14, m_15, m_16, m_17, m_18, m_19, m_1a;     // +0x14
    char          pad1b[0x24 - 0x1b];
    unsigned char m_24;             // +0x24
    char          pad25[3];
    int           m_28;             // +0x28
    int           m_2c;             // +0x2C
};

// FUNCTION: 0x00103fb0 ?UnpackFull@CPoseMatrixFull@@QAE_NPBUSCarPoseMsg@@PAUCVec4@@1PAUSNetCarInput@@PAUSPoseTail@@PAH@Z
// Unpacks a full car message when its bit 0 is set: rotation and position into this matrix
// (orthonormalised), the two velocity vectors into a / b, the input bytes into `in`, the flag bits
// into `tail` (the message's top flag bit is consumed) and the stamp word into *extra.
bool CPoseMatrixFull::UnpackFull(const SCarPoseMsg *msgArg, CVec4 *a, CVec4 *b, SNetCarInput *in, SPoseTail *tailArg, int *extra)
{
    SCarFullMsg *msg = (SCarFullMsg *)msgArg;
    SPoseTailFull *tail = (SPoseTailFull *)tailArg;
    if (msg->flags & 1) {
        CMatrix *m = this;
        BuildRotationBytes(msg->rotA, msg->rotB, msg->rotC, m);
        m->row[3] = UnpackPosition(msg->pos);
        m->Orthonormalise();
        a->x = UnpackFixed88(msg->v[0]);
        a->y = UnpackFixed88(msg->v[1]);
        a->z = UnpackFixed88(msg->v[2]);
        b->x = UnpackFixed88(msg->v[3]);
        b->y = UnpackFixed88(msg->v[4]);
        b->z = UnpackFixed88(msg->v[5]);
        *(SByte3 *)in = *(const SByte3 *)msg->in;
        tail->m_04 = msg->m_13;
        tail->m_08 = msg->m_2e;
        tail->m_0C = msg->m_2f;
        tail->m_14 = 0;
        tail->m_15 = 0;
        tail->m_16 = 0;
        tail->m_17 = 0;
        tail->m_18 = 0;
        tail->m_19 = 0;
        tail->m_1a = 0;
        if (msg->f2c & 4)
            tail->m_14 = 1;
        if (msg->f2c & 8)
            tail->m_15 = 1;
        if (msg->f2c & 0x10)
            tail->m_16 = 1;
        if (msg->f2c & 1)
            tail->m_10 = 2;
        else if (msg->f2c & 2)      // i3n: `movzx edx,al; shr edx,1; and edx,1` (written as a shift: `shr eax`)
            tail->m_10 = 1;
        else
            tail->m_10 = 0;
        if (msg->f2c & 0x20)
            tail->m_17 = 1;
        if (msg->f2c & 0x40)
            tail->m_18 = 1;
        if (msg->f2c & 0x80)
            tail->m_1a = 1;
        if (msg->f2d & 0x80) {
            tail->m_19 = 1;
            msg->f2d &= 0x7f;
        }
        tail->m_24 = 0;
        if (msg->f2d & 0x40)
            tail->m_24 = 1;
        tail->m_2c = (msg->f2d >> 3) & 7;
        tail->m_28 = msg->f2d & 7;
        *(unsigned short *)extra = msg->m_26;
        return true;
    }
    return false;
}

// FUNCTION: 0x001042a0
// Picks the first of five bit slots that is set in either mask at `idx` and encodes it in the
// message byte at +0x2D (slot << 3 | idx, bit 6 = from the second mask); with none set the byte
// becomes 0x28 (after a scan of the other AI racers that has no effect).
void __stdcall PickMaskSlot(char *msg, const unsigned char *a, const unsigned char *b, int idx)
{
    int c;
    bool second = false;
    for (c = 0; c < 5; c++) {
        unsigned char bit = 1 << c;
        if ((a[idx] & bit) == bit) {
            second = false;
            break;
        }
        if ((b[idx] & bit) == bit) {
            second = true;
            break;
        }
    }
    if (c < 5) {
        unsigned char v = (unsigned char)((c << 3) | (unsigned char) idx);
        msg[0x2d] = v;
        if (second)
            msg[0x2d] = v | 0x40;
        return;
    }
    for (c = 0; 5 > c; c++) {
        unsigned char bit = 1 << c;
        for (int j = 0; j < g_raceState.numRacers; j++) {
            if (j == idx)
                continue;
            if (*(int *)((char *)g_raceState.racers[j] + 0x1920) != 2)
                continue;
            if ((a[j] & bit) == bit)
                break;
            if ((bit & b[j]) == bit)
                break;
        }
    }
    msg[0x2d] = 0x28;
}

// FUNCTION: 0x00104370
// Posts the snapshot message (type 0x12): the 0x60-byte snapshot header goes to +0x10.
void PostSnapshotMsg(CNetMsgHeader *m, const CSnapshotBuffer *snap)
{
    memcpy((char *)m + 0x10, snap, 0x60);
    unsigned short clock = (unsigned short)g_netClock;
    if (clock == 0xffff)
        clock = 0;
    if (m->flags & NETMSG_STALE)
        m->flags &= ~NETMSG_STALE;
    m->type = 0x12;
    m->stamp = clock;
    m->reliable = 1;
    m->flags |= NETMSG_PENDING;
}

// FUNCTION: 0x001043b0
void CNetMsgBlob::Post(unsigned n, const void *src, int v)
{
    CONV_STACK(src);
    CONV_STACK(v);
    memcpy(data, src, n);
    m_14 = v;
    size = n;
    unsigned short clock = (unsigned short)g_netClock;
    if (clock == 0xffff)
        clock = 0;
    if (flags & NETMSG_STALE)
        flags &= ~NETMSG_STALE;
    stamp = clock;
    type = 0x13;
    reliable = 1;
    flags |= NETMSG_PENDING;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec4init.h"
extern const float g_k39BF24 = 3.1415927f;               // 0x0039BF24
int g_sampleRingSize = 30;                               // 0x003EBDB4
int g_netStampLead = 4;                                  // 0x003EBDB8
int g_3EBDBC = -1;                                       // 0x003EBDBC (q27x: nothing reads it)
CVec4F g_boundsMargin(0.01f, 0.01f, 0.01f, 0.0f);             // 0x0040A210
CVec4 g_vecOrigin;                                       // 0x004A1F70
// ==== end of data ====
