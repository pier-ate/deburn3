// A player of an online game (vtable 0x003AC6E8, 8 of them at g_netSession+0x9A60, 0x4DB0 bytes each): packing the car's pose
// into messages, unpacking those of the others and blending their cars towards the received poses, so that they
// move smoothly although messages come seldom and late.
#define OWN_g_firstPlayerCar            // this file defines g_firstPlayerCar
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
#include "net/netsession.h"
#include "vehicle/snapshotbuffer.h"
#include "net/netvoice.h"
#include "core/conv.h"
#include "core/rdataconst.h"
#include "core/vec4.h"
#include "core/vec4init.h"
#include "core/matrix.h"
#include "core/anglebetween.h"  // AngleBetween 0xFF160 (header inline, out of line here)
#include "render/viewrender.h"
#include "audio/trackaudio.h"
#include "audio/sound3d.h"   // g_slotCars, CSlotCar
#include "vehicle/vehiclesim.h"
#include "game/racers.h"
#include "game/b3game.h"
#include "race/flowrecord.h"
#include "app/racetask.h"
#include "cg1/netclock.h"
#include "cg1/networkheadset.h"
#include "traffic/trafficcar.h"
#include "world/trafficsystem.h"
#include "vehicle/entitytable.h"
#include "vehicle/crashdirector.h"
#include "hud/playercars.h"
#include "audio/sfxplayer.h"
#include "gamemodes/onlinemodeglobals.h"
#include "gamemodes/offlinemodes.h"
#include "score/scoreprogress.h"
#include "world/entitymgr.h"
#include "vehicle/collisionhull.h"   // Vec4Min, Vec4Max

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
extern const unsigned char kPositionBits[4] = { 16, 16, 16, 0 };  // 0x0039A5D0 bits per axis (a guess: no reader found)
extern const unsigned char kVelocityBits[4] = { 8, 8, 8, 0 };     // 0x0039A5D4
extern const unsigned char kSpinBits[4]     = { 8, 8, 8, 0 };     // 0x0039A5D8

const float krNetSteps = 255.0f / (2.0f * krPi);                        // 0x005A3900 40.5845 angle to the byte of a packed pose
const float krByteStep = 1.0f / krNetSteps;                             // 0x005A3964 0.0246399 and back

// 0x005A3760: the network clock when the event began, -1 = not yet (CNetSession::m_clockBase).
#define g_netClockBase IN_OBJECT(g_netSession, 0x30de0, int *)  // 0x005A3760
unsigned short SeqDiff(unsigned short a, unsigned short b, unsigned short window);   // 0xFBE60 (playeraddress.cpp)

// 16 bytes copied as they are: here always a vector.
struct SVectorWords
{
    int a, b, c, d;
};

// A vehicle, of which only its spin is needed (CVehicle::m_angVelocity).
struct SSpinningBody
{
    char   pad[0xd0];
    SVectorWords spin;             // +0xD0
    SVectorWords GetSpin() const;
};

// The race snapshot's header (0x60 bytes), carried by message 0x12.
#include "game/snapshotin.h"                    // g_snapshotIn.header (0x004D5144)


// The player a handler's message belongs to (null for the local one), as snapshothandlers.cpp's FindSender.
static __forceinline CNetPlayer *MsgPlayer(CNetSession *session, int id)
{
    if (id == session->m_localPlayerId)
        return 0;
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i] && session->m_players[i]->id == id)
            return session->m_players[i];
    return 0;
}

// FUNCTION: 0x000fd7d0 HandleConnectStamp
// The player has got our first message (the player id is the header's `receiverId`, as in HandleSnapHeaderDelivered): the two consoles
// are connected. `delivered` is not looked at, so a refusal counts as well. The session argument is not used either; the game
// reads g_netSession.
void HandleConnectStamp(int delivered, CNetMsgHeader *msg, CNetSession *session)
{
    CNetPlayer *player = MsgPlayer(&g_netSession, msg->receiverId);
    if (player && player->m_natState == NATSTATE_FOUND) {
        player->m_natState = NATSTATE_CONNECTED;
        player->m_live = true;
    }
}
void HandleSnapHeader(CNetMsgHeader *msg, int unused, CNetSession *session);        // 0xFE100 (snapshotheaderhandler.cpp)

// FUNCTION: 0x000ff090
// Componentwise absolute value. Written in assembler because the intrinsic gives other code.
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
// Dot product of two unit vectors, clamped to [-1, 1].
// ONLY-MATCHING: the order (b, a) and `extern inline`, on which the code of the callers depends.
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
// Angle in degrees between two vectors. Must stay an inline function of a header (core/anglebetween.h) that every caller
// calls.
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
// Orthonormalises the rotation rows of the matrix. The rows are normalised first; a row of
// zero length is rebuilt as a cross product of the other two. Otherwise the pair of rows nearest to a right angle (smallest
// |dot|) gives the third row, and that one with the first of the pair gives the other anew.
// The inline_depth(0) around it and the cross products written out must stay.
void CMatrix::Orthonormalise()
{
    // Must stay: `sizes` first holds the lengths and later the dot products, each row pointer is taken behind the
    // NormaliseLength before it, the tests read `0.0f < length`, and the choice is made with nested if/else.
    CVec4 *r0 = &row[0];
    CVec4 sizes;
    sizes.x = r0->NormaliseLength();
    CVec4 *r1 = &row[1];
    sizes.y = r1->NormaliseLength();
    CVec4 *r2 = &row[2];
    float length2 = r2->NormaliseLength();
    if (0.0f < sizes.x) {
        if (0.0f < sizes.y) {
            if (length2 > 0.0f) {
                sizes.x = r1->Dot(*r2);
                sizes.y = r2->Dot(*r0);
                sizes.z = r0->Dot(*r1);
                sizes.v = AbsVec(sizes).v;
                if (sizes.y > sizes.x) {
                    if (sizes.z > sizes.x) {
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
                    if (sizes.z > sizes.y) {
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

// FUNCTION: 0x000ff650 ?MatrixAxisAngle@@YAXPAUCMatrix@@PAUCVec4@@PAM1@Z
// Axis, angle (degrees) and translation of a matrix: the axis is the antisymmetric part of the rotation, the angle atan2(|axis|, trace-1);
// a turn of nearly 180 degrees, which leaves no antisymmetric part, takes the axis from MatrixToQuatAxis. *pos is the
// translation times the transposed (I - rotation), probably meant as a point on the axis; its caller doesn't use it.
void MatrixAxisAngle(CMatrix *m, CVec4 *axis, float *angle, CVec4 *pos)
{
    CVec4 antisym;
    float trace = m->row[2].z + m->row[1].y + m->row[0].x - 1.0f;
    antisym.x = m->row[1].z - m->row[2].y;
    antisym.y = m->row[2].x - m->row[0].z;
    antisym.z = m->row[0].y - m->row[1].x;
    float len = antisym.Length();
    if (len > 0.0f) {
        CVec4 tmp0 = antisym;
        *axis = antisym * (1.0f / len);
    } else
        axis->v = _mm_setzero_ps();
    *angle = ATan2(len, trace) * 57.2957764f;   // the last bit differs from RAD_TO_DEG (0x3B1C28)
    if (len <= kHundredth) {
        if (len <= kHundredth && trace <= 0.0f)
            MatrixToQuatAxis(axis, (const float *)m);
    }
    CMatrix rest;                       // I - rotation, then transposed
    CVec4 restX = Vec4Sub(g_vecX, m->row[0]);
    CVec4 restY = Vec4Sub(g_vecY, m->row[1]);
    CVec4 restZ = Vec4Sub(g_vecZ, m->row[2]);
    rest.row[0] = restX;
    rest.row[1] = restY;
    rest.row[2] = restZ;
    rest.row[3] = g_vecOrigin;
    InvertRigid(&rest);
    *pos = rest.row[3];
    *pos += rest.row[0] * m->row[3].x;
    *pos += rest.row[1] * m->row[3].y;
    *pos += rest.row[2] * m->row[3].z;
}

// ONLY-MATCHING: the game calls the small vector and matrix functions here instead of expanding them.
#pragma inline_depth(0)
// FUNCTION: 0x000ff830 MatrixSlerp
// Blends matrix a towards b by t in [0, 1]: t <= 0 gives a, t >= 1 gives b; otherwise the relative
// rotation (inverse of a * b, as axis and angle in degrees) is scaled by t and applied to a, with
// the translation interpolated linearly (a pair less than two degrees apart is interpolated row by row and
// its rows normalised instead). *angleOut receives the remaining angle in degrees; with t <= 0 the angle between the two at rows.
// Which locals are references and which are shared by the branches must stay as it is.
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
    InvertRigid(&diff);
    const CMatrix &rel = diff * b;
    diff.row[0].v = rel.row[0].v;
    diff.row[1].v = rel.row[1].v;
    diff.row[2].v = rel.row[2].v;
    diff.row[3].v = rel.row[3].v;
    MatrixAxisAngle(&diff, &axis, &angle, &pos);
    if (angle < 2.0f) {
        __m128 left, up, at;
        CMatrix step;
        left = a.row[0].v;
        step.row[0].v = _mm_sub_ps(b.row[0].v, left);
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
        r.row[0].v = _mm_add_ps(left, step.row[0].v);
        r.row[1].v = _mm_add_ps(up, step.row[1].v);
        r.row[2].v = _mm_add_ps(at, step.row[2].v);
        r.row[3].v = _mm_add_ps(aPos.v, step.row[3].v);
        r.row[0].Normalise();
        r.row[1].Normalise();
        r.row[2].Normalise();
    } else {
        aPos.v = a.row[3].v;
        CVec4 bPos;
        bPos.v = b.row[3].v;
        r.row[0].v = a.row[0].v;
        r.row[1].v = a.row[1].v;
        r.row[2].v = a.row[2].v;
        r.row[3].v = aPos.v;
        r.row[3].x = 0.0f;
        r.row[3].y = 0.0f;
        r.row[3].z = 0.0f;
        // Copied by hand, because under inline_depth(0) an assignment would be a call.
        CMatrix rot;
#if defined(_M_IX86) && _MSC_VER < 1400
        const CMatrix *rt = &CMatrix::Rotation(axis, angle * t);
#else
        const CMatrix &rtRef = CMatrix::Rotation(axis, angle * t);  // a reference keeps the temporary alive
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
        r.row[3].v = _mm_sub_ps(bPos.v, aPos.v);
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

// A vehicle's two matrices: the pointer to its world matrix (+0x204, CVehicle::m_matrix) and the inverse of that one (+0x70).
struct SMatHolder
{
    char   pad[0x70];
    SMat4  m_inverse;           // +0x70 the inverse
    char   pad_b0[0x204 - 0xb0];
    SMat4 *m_matrix;        // +0x204 the world matrix
};

// FUNCTION: 0x000ffbf0
// Sets the vehicle's world matrix and works out the inverse.
void SetMasterMatrix(SMatHolder *h, const SMat4 *src)
{
    *h->m_matrix = *src;
    h->m_inverse = *h->m_matrix;
    InvertRigid((struct CMatrix *)&h->m_inverse);
}

// FUNCTION: 0x000ffc50
// Returns the vehicle's spin, the vector at +0xD0 (this in ECX, hidden result slot in EAX).
SVectorWords SSpinningBody::GetSpin() const
{
    return spin;
}

// FUNCTION: 0x000ffc80
// Sets the velocity (xyz at +0xB0), its length (+0xBC) and direction (+0xC0); a (nearly) zero
// velocity points along the car's forward row instead.
void CVehicle::SetVelocity(const CVec4 &v)
{
    float *vel = &m_velocityX;
    vel[0] = v.x;
    vel[1] = v.y;
    vel[2] = v.z;
    float lenSq = v.Dot(v);
    if (lenSq < 2.3283064e-10f) {
        m_speed = 0.0f;
        m_direction = ((CMatrix *)m_matrix)->row[2];
        return;
    }
    CVec4 *dir = &m_direction;
    *dir = v;
    m_speed = dir->NormaliseLength();
}

// A car message as it has come: the player's car (SCarFullMsg) and the crashed traffic cars that he moves. Up to sixteen wait in
// CNetPlayer::m_carMsgQueue.
struct SReceivedCarMessage
{
    char           data[0x26];
    unsigned short m_stamp;     // +0x26
    char           pad28[3];
    unsigned char  m_count;     // +0x2B traffic cars in the message
    unsigned char  m_flags;     // +0x2C as SCarFullMsg::carFlags: 4 = the player's car is a wreck on his console
    char           pad2d[3];
    char           m_poses[0x18][0x16];     // +0x30 SCarPoseMsg records
};
typedef char CheckSize_SReceivedCarMessage[sizeof(SReceivedCarMessage) == 0x240 ? 1 : -1];

// FUNCTION: 0x000ffd20
// Wrapped 16-bit comparison of the message's stamp with `stamp` (0x5555/0xAAAA window).
bool IsStampNewer(const SReceivedCarMessage *entry, unsigned short stamp)
{
    unsigned short mine = entry->m_stamp;
    if (mine < 0x5555 && stamp > 0xaaaa)
        return true;
    if (stamp < 0x5555 && mine > 0xaaaa)
        return false;
    if (mine > stamp)
        return true;
    return false;
}

// The pose of a crashed traffic car that a player moves (0xC0 bytes; 24 of them in CNetPlayer from +0x3B70): the pose it
// goes to (a), the turn of one step towards it (b), speed, spin and the way of one step (z), the car's traffic driver, and
// whether it goes there in steps (blend) or at once.
struct STrafficPose
{
    SMat4         pose;        // +0x00
    SMat4         stepTurn;        // +0x40
    CVec4         z[3];     // +0x80
    unsigned char driverId;     // +0xB0
    unsigned char blend;     // +0xB1
    void Init();
    STrafficPose &operator=(const STrafficPose &o);
};

// FUNCTION: 0x000ffd50 ?Init@STrafficPose@@QAEXXZ
inline void STrafficPose::Init()
{
    pose.r[0].v = g_vecX.v;
    pose.r[1].v = g_vecY.v;
    pose.r[2].v = g_vecZ.v;
    pose.r[3].v = g_vecOrigin.v;
    stepTurn.r[0].v = g_vecX.v;
    stepTurn.r[1].v = g_vecY.v;
    stepTurn.r[2].v = g_vecZ.v;
    stepTurn.r[3].v = g_vecOrigin.v;
    z[0].v = _mm_setzero_ps();
    z[1].v = _mm_setzero_ps();
    z[2].v = _mm_setzero_ps();
    driverId = 0xff;
    blend = 0;
}

void StepTransformBetween(int n, CMatrix *dst, const CMatrix *a, CVec4 *out, const CMatrix *src);

// FUNCTION: 0x000ffdd0 StepTransformBetween
// Splits the way from `src` to `a` into n steps: *out is the movement of one step, *dst the turn of one step, a slerp from the
// identity to inverse(src) * a by 1 / n.
void StepTransformBetween(int n, CMatrix *dst, const CMatrix *a, CVec4 *out, const CMatrix *src)
{
    CMatrix m;
    m.row[0].v = src->row[0].v;
    m.row[1].v = src->row[1].v;
    m.row[2].v = src->row[2].v;
    m.row[3].v = src->row[3].v;
    InvertRigid(&m);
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
    dst->row[0] = m.row[0];             // must be row by row, not *dst = m
    dst->row[1] = m.row[1];
    dst->row[2] = m.row[2];
    dst->row[3] = m.row[3];
}

void ResetBoundsAndMsg(CNetMsgHeader *m);

// The talk control message (CNetPlayer::m_talkControlMsg): its header and the status it carries. They must be cleared
// together by one inline member.
struct STalkControlMsg
{
    CNetMsgHeader m_hdr;                    // +0x00
    int           m_status;                 // +0x10 EHeadsetTalkControlStatus (cg1/networkheadset.h)
    void Clear() { m_hdr.Reset(); m_status = 0; }
};

static __forceinline void InitSnapState(CNetPlayer *player)
{
    ((STalkControlMsg *)&player->m_talkControlMsg)->Clear();
    ResetBoundsAndMsg(&player->m_carMsg);
}
void ResetBoundsAndMsg(CNetMsgHeader *m);

// FUNCTION: 0x000fff00 ?Construct@CNetPlayer@@QAEXHH@Z
// Constructs a player record in place (called for the eight records at session+0x9A60): clears the
// record (`owner` is the session, for Reset), stores the headset (`value`) at +0x1654 and empties the messages (not the connect
// message, the received peer list and the voice messages).
void CNetPlayer::Construct(int owner, int value)
{
    m_inGame = 0;
    Reset(owner);
    m_headset = value;
    InitSnapState(this);
    ResetBoundsAndMsg(&m_carMsgIn);
    m_resultMsg.Reset();
    m_helloMsg.Reset();
    m_startMsg.Reset();
    m_pingMsg.Reset();
    m_pingMsgIn.Reset();
    m_pongMsg.Reset();
    m_pongMsgIn.Reset();
    m_voiceStateMsg.Reset();
    m_voiceStateMsgIn.Reset();
    m_peersMsg.Reset();
    m_keepAliveMsg.Reset();
    m_keepAliveMsgIn.Reset();
    m_newHostMsg.Reset();
    m_newHostMsgIn.Reset();
    m_snapHeaderMsg.Reset();
    m_snapHeaderMsgIn.Reset();
    m_snapChunkMsg.Reset();
    m_snapChunkMsgIn.Reset();
    m_modeMsg.Reset();
    m_lastReceiveTime = 0.0f;
}
void ResetBoundsAndMsg(CNetMsgHeader *m);

// FUNCTION: 0x001002f0 ?ClearPendingMessages@CNetPlayer@@
// Forgets the car, snapshot and game mode messages, sent and received; sending the snapshot starts anew.
void CNetPlayer::ClearPendingMessages()
{
    m_carMsg.Reset();
    ResetBoundsAndMsg(&m_carMsgIn);
    m_snapHeaderMsg.Reset();
    m_snapHeaderMsgIn.Reset();
    m_snapChunkMsg.Reset();
    m_snapChunkMsgIn.Reset();
    m_modeMsg.Reset();
    m_snapshotOffset = -1;
    m_snapHeaderReceived = 0;
    m_snapSendState = SNAPSEND_HEADER;
}

// Clears the two event tables and, once they have been sent often enough, the other events (inlined into 0x100440).
static __forceinline void ClearSentEvents(CNetPlayer *player)
{
    for (int i = 0; i < 6; i++) {
        player->m_eventFlagsA[i] = 0;
        player->m_eventFlagsB[i] = 0;
    }
    int *cnt = &player->m_eventSendsLeft;
    if (*cnt <= 0) {
        player->m_eventCrashbreakerPickup = false;
        player->m_eventScoreStealer = false;
        player->m_eventUsedCrashBreaker = 0;
        player->m_explodedTraffic = 0xff;
        return;
    }
    (*cnt)--;
}
extern CVec4 g_minLinearVelocity, g_minAngularVelocity, g_maxAngularVelocity, g_maxLinearVelocity;    // 0x5A38E0, 0x5A3910, 0x5A3920, 0x5A3940
extern CVec4F g_netWorldMargin;                   // 0x0040A200

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
CVec4 g_maxAngularVelocity;                                      // 0x005a3920
CVec4 g_minLinearVelocity;                                      // 0x005a38e0
CVec4 g_minAngularVelocity;                                      // 0x005a3910
CVec4 g_maxLinearVelocity;                                      // 0x005a3940
// ==== end datadefs ====
CVec4F g_netWorldMargin(50.0f, 50.0f, 50.0f, 0.0f);              // 0x0040A200

// The 16-byte message header seen field by field (the order of the stores in 0x100440).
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
    // The same reset in another order, which ResetForGame must have.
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

// The header of a message as an SSeqBlock.
#define SEQ_BLOCK(msg) (*(SSeqBlock *)&(msg))
void ResetBoundsAndMsg(CNetMsgHeader *m);

// FUNCTION: 0x00100440 ?ResetForGame@CNetPlayer@@
// Clears the player's record to its idle state (called for all eight records by CNetSession::ResetForNewEvent, and from Prepare). The
// loop that zeroes 0x40 words must stay a loop, not a memset.
void CNetPlayer::ResetForGame()
{
    m_gotHello = 0;
    m_ping = 0.0f;
    m_appliedStamp = -1;
    m_meanDelay = 0;
    m_delayIndex = m_meanDelay;
    {
        int *p = m_delays;
        for (int i = 0; i < 0x40; i++)
            p[i] = 0;
    }
    m_sendInterval = -1;
    m_lastSendStamp = -1;
    m_trafficSentStamp = 0xffff;
    SEQ_BLOCK(m_carMsg).ResetX();
    ResetBoundsAndMsg(&m_carMsgIn);
    SEQ_BLOCK(m_pingMsg).Reset();
    SEQ_BLOCK(m_pingMsgIn).Reset();
    SEQ_BLOCK(m_pongMsg).Reset();
    SEQ_BLOCK(m_pongMsgIn).Reset();
    SEQ_BLOCK(m_peersMsg).Reset();
    SEQ_BLOCK(m_modeMsg).Reset();
    CNetMsgHeader *queued = (CNetMsgHeader *)m_carMsgQueue;
    for (int i = 0; i < 16; i++) {
        ResetBoundsAndMsg(queued);
        queued = (CNetMsgHeader *)((char *)queued + sizeof(m_carMsgQueue[0]));
    }
    m_numQueued = 0;
    STrafficPose *pairs = (STrafficPose *)m_trafficPoses;
    for (int i = 0; i < 24; i++)
        pairs[i].Init();
    m_numTrafficPoses = 0;
    m_poseStepsLeft = 0;
    m_posesReceived = 0;
    m_sendBurst = 0;
    m_lastReceiveTime = 0.0f;
    m_savedDriveStage = 0;
    m_lastReceiveStamp = 0xffff;
    m_dropped = true;
    m_lostTicks = 0;
    m_eventSendsLeft = 0;
    m_eventCooldown = 0;
    ClearSentEvents(this);
}

#include "net/networkplayer.h"                  // CB3NetworkPlayer, the record's virtual interface (vtable 0x3AC6E8)

void NullFunction();                           // 0x20CD0 (src/app/nullfunction.cpp)
extern "C" int __cdecl sscanf(const char *s, const char *format, ...);     // 0x243B8E (libcmt)

// FUNCTION: 0x001006c0 ?Prepare@CB3NetworkPlayer@@
// Virtual slot 0: sets the player up for a new connection (dotted address, ids, race state) and
// registers it as a voice peer.
bool CB3NetworkPlayer::Prepare(const char *addr, int port, int transport, int playerId, CNetRaceState *race)
{
    CNetPlayer *self = (CNetPlayer *)this;
    self->RegisterMessages();
    self->m_race = race;
    self->m_car = 0;
    self->m_natState = NATSTATE_NEW;
    self->m_inGame = 0;
    // Empty the three tables of ids and states: ours, ours as last sent, the player's.
    int *t0 = self->m_peerIds;
    int *t1 = self->m_sentPeerIds;
    int *t2 = self->m_receivedPeerIds;
    for (int i = 0; i < 8; i++) {
        t0[i] = -1;
        t1[i] = -1;
        t2[i] = -1;
        t0[8 + i] = NATSTATE_NO_PLAYER;
        t1[8 + i] = NATSTATE_NO_PLAYER;
        t2[8 + i] = NATSTATE_NO_PLAYER;
    }
    self->m_lobbyInfo.name[0] = 0;
    self->m_lobbyInfo.address[0] = 0;
    self->m_lobbyInfo.vehicleIdLow = 0;
    self->m_lobbyInfo.vehicleIdHigh = 0;
    self->m_lobbyInfo.carColour = 0;
    self->m_lobbyInfo.id = -1;
    self->m_lobbyInfo.voiceState = 0;
    self->m_lobbyInfo.inLobby = false;
    self->m_lobbyInfo.onRedTeam = false;
    self->ResetForGame();
    g_netComms.m_voicePeers[g_netComms.m_numVoicePeers].playerId = playerId;
    g_netComms.m_voicePeers[g_netComms.m_numVoicePeers].active = false;
    g_netComms.m_voicePeers[g_netComms.m_numVoicePeers].addr[0] = 0;
    g_netComms.m_numVoicePeers++;
    for (int slot = 0; slot < self->m_numMsgSlots; slot++)
        if (self->m_sendSlots[slot].type == NETMSGTYPE_CONNECT)
            goto haveSlot;
    RegisterMessageType(self, NETMSGTYPE_CONNECT, &self->m_connectMsg, 0, 0x10, (int)NullFunction, (int)HandleConnectStamp, (int)&g_netSession);
haveSlot:
    strncpy(m_addr, addr, sizeof(m_addr));
    int byte0, byte1, byte2, byte3;
    sscanf(m_addr, "%d.%d.%d.%d", &byte0, &byte1, &byte2, &byte3);
    m_address = (((byte0 << 8) + byte1 << 8) + byte2 << 8) + byte3;
    m_id = playerId;
    self->m_live = false;
    m_port = port;
    m_transport = transport;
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

// The time carried by the ping messages and their answers (types 0xD and 0xE), right after the header.
static __forceinline void SetMsgTime(SNetTimeStampMsg *m, float time)
{
    m->time = time;
}

// FUNCTION: 0x00100950 ?UpdatePing@CNetPlayer@@
// Measures the ping once the player's console is reached: posts our time on this player's slot of the
// clock cycle, sends the player's time back when it has come, and measures the round trip (m_ping) when our own
// time has come back.
void CNetPlayer::UpdatePing()
{
    if (!m_live)
        return;
    int period;
    if (m_inGame && !m_loading && m_car && g_netClockBase != -1)
        period = 0x3c;
    else
        period = 10;
    int playerId = id;
    int clock = NetStampNow();
    CNetSession *owner = m_session;
    int slot = g_netSession.FindPlayerSlot(playerId);
    SNetTimeStampMsg *post = &m_pingMsg;
    if ((unsigned short)clock % (owner->m_numPlayers * period) == slot * period && !(post->flags & NETMSG_PENDING)) {
        SetMsgTime(post, g_audioTime);
        PostStamped(post, NETMSGTYPE_PING);
    }
    SNetTimeStampMsg *reply = &m_pingMsgIn;
    if (reply->flags & NETMSG_PENDING) {
        float sent = reply->time;
        reply->flags &= ~NETMSG_PENDING;
        m_lastReceiveStamp = NetStampNow();
        m_lastReceiveTime = g_audioTime;
        SNetTimeStampMsg *echo = &m_pongMsg;
        if (!(echo->flags & NETMSG_PENDING)) {
            SetMsgTime(echo, sent);
            PostStamped(echo, NETMSGTYPE_PONG);
        }
    }
    SNetTimeStampMsg *echoReply = &m_pongMsgIn;
    if (echoReply->flags & NETMSG_PENDING) {
        float sent = echoReply->time;
        echoReply->flags &= ~NETMSG_PENDING;
        m_lastReceiveStamp = NetStampNow();
        m_lastReceiveTime = g_audioTime;
        m_ping = (g_audioTime - sent) * 1000.0f;
    }
}

// The part of a CNetPlayer that knows how late the last car messages were (m_delays), and their mean.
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

// Wrapped 16-bit stamp order: s is newer than o (s just past the wrap while o is near the top counts as newer).
// The form with branches and unsigned short parameters must stay.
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

// The part of a CNetPlayer that keeps received messages until their time has come. Not a ring: a plain list of up to sixteen.
struct SReceivedMessages
{
    char       pad[0x5dc];
    int        m_appliedStamp;           // +0x5DC (-1 = none)
    char       pad5e0[0x176c - 0x5e0];
    SReceivedCarMessage m_e[16];         // +0x176C
    int        m_count;         // +0x3B6C

    void Push(const SReceivedCarMessage *e);
    SReceivedCarMessage *FindAndPrune(unsigned short stamp);
    __forceinline SReceivedCarMessage *FindStamp(unsigned short stamp)
    {
        for (int i = 0; i < m_count; i++)
            if (m_e[i].m_stamp == stamp)
                return &m_e[i];
        return 0;
    }
};

// 0x003EBDB8 (.data, 4): a waiting message is applied this many ticks later than the mean delay.
extern int g_latencyOffset;
// Only for the linker, which drops the array: the compiler must see that the address of g_audioTime is taken.
__declspec(selectany) void *volatile g_linkEscapeAudioTime[] = { &g_audioTime };

// FUNCTION: 0x00100bb0 ?CheckForNewMessages@CNetPlayer@@
// Takes the car message that has come (header at +0x938) at the stamp `now`: notes how late it is.
// While the player's car is a wreck here and there, the message waits in the list until its time (if that is not
// past); otherwise it is applied at once (0x1012B0). Messages not newer than the last applied one are dropped.
void CNetPlayer::CheckForNewMessages(unsigned short now)
{
    CNetPlayer *self = this;
    SSampleRing *delays = (SSampleRing *)self;
    unsigned short due = (unsigned short)now - (unsigned short)delays->m_avg - g_latencyOffset;     // whose turn it is now
    if (due == 0xffff)
        due = 0;
    CNetMsgHeader *m = &self->m_carMsgIn;
// ONLY-MATCHING: a macro, so that the message is reached from the player and not through a second pointer.
#define ENTRY ((SReceivedCarMessage *)&self->m_carMsgIn)
    if (m->flags & NETMSG_PENDING) {
        unsigned short clock = (unsigned short)g_netClock;
        if (clock == 0xffff)
            clock = 0;
        self->m_lastReceiveStamp = clock;
        self->m_lastReceiveTime = g_audioTime;
        delays->Add(now, ENTRY->m_stamp);
        if (self->m_appliedStamp == -1 || StampNewer(ENTRY->m_stamp, *(unsigned short *)&self->m_appliedStamp)) {
            if (!StampNewer(due, ENTRY->m_stamp)) {
                if (self->m_car->m_crashed && (ENTRY->m_flags & 4))
                    ((SReceivedMessages *)self)->Push((SReceivedCarMessage *)m);
            }
            if (!(self->m_car->m_crashed && (ENTRY->m_flags & 4)))
                self->ApplyRaceCarDataForPrediction(m, now);
        }
        m->flags &= ~NETMSG_PENDING;
    }
#undef ENTRY
}

// Handlers that RegisterMessages installs (src/net/eventhandlers.cpp, snapshotheaderhandler.cpp, snapshothandlers.cpp,
// sessionresults.cpp).
struct CNetMsgPeers;
struct CNetMsgData;
struct CNetMsgStartCountdown;
void HandleHello(CNetMsgHeader *msg, int unused, CNetSession *session);
void NATDataMessageArrivedCallback(CNetMsgPeers *msg, int unused, CNetSession *session);
void HandleSnapBlockDelivered(int delivered,CNetMsgHeader *msg, CNetSession *session);
void HandleSnapBlock(CNetMsgData *msg, int unused, CNetSession *session);
void HandleSnapHeaderDelivered(int delivered,CNetMsgHeader *msg, CNetSession *session);
void HandleStartCountdown(CNetMsgStartCountdown *msg, int unused, CNetSession *session);
void HandleModeValueDelivered(int delivered,CNetMsgHeader *msg, CNetSession *session);
void HandleModeValue(CNetMsgHeader *msg, int unused, CNetSession *session);
struct CNetMsgPlayerResult;
void HandlePlayerResult(CNetMsgPlayerResult *msg, int unused, CNetSession *session);       // 0xFDBA0 (eventhandlers.cpp)

// FUNCTION: 0x00100cd0 ?RegisterMessages@CNetPlayer@@
// Registers the player's messages (type, the one to send, the one to receive into, size, handlers) in the original's order.
void CNetPlayer::RegisterMessages()
{
    void *headset = (void *)m_headset;
    if (headset) {
        RegisterMessageType(this, NETMSGTYPE_HEADSET, &m_talkControlMsg, 0, 0x20, (int)HeadsetControlMessageArrivedCallback, 0, (int)headset);
        RegisterMessageType(this, NETMSGTYPE_VOICE, &m_voiceMsg, &m_voiceMsgIn, 0x70, 0, 0, 0);
    }
    RegisterMessageType(this, NETMSGTYPE_CAR, &m_carMsg, &m_carMsgIn, 0x240, 0, 0, 0);
    RegisterMessageType(this, NETMSGTYPE_START, &m_startMsg, 0, 0x38, (int)HandleStartCountdown, 0, (int)&g_netSession);
    RegisterMessageType(this, NETMSGTYPE_HELLO, &m_helloMsg, 0, 0x10, (int)HandleHello, 0, (int)&g_netSession);
    RegisterMessageType(this, NETMSGTYPE_RESULT, &m_resultMsg, 0, 0x48, (int)HandlePlayerResult, 0, (int)&g_netSession);
    RegisterMessageType(this, NETMSGTYPE_PING, &m_pingMsg, &m_pingMsgIn, 0x14, 0, 0, 0);
    RegisterMessageType(this, NETMSGTYPE_PONG, &m_pongMsg, &m_pongMsgIn, 0x14, 0, 0, 0);
    RegisterMessageType(this, NETMSGTYPE_PEERS, &m_peersMsg, 0, 0x50, (int)NATDataMessageArrivedCallback, 0, (int)&g_netSession);
    RegisterMessageType(this, NETMSGTYPE_VOICE_STATE, &m_voiceStateMsg, &m_voiceStateMsgIn, 0x14, 0, 0, 0);
    RegisterMessageType(this, NETMSGTYPE_KEEP_ALIVE, &m_keepAliveMsg, &m_keepAliveMsgIn, 0x14, 0, 0, 0);
    RegisterMessageType(this, NETMSGTYPE_NEW_HOST, &m_newHostMsg, &m_newHostMsgIn, 0x34, 0, 0, 0);
    RegisterMessageType(this, NETMSGTYPE_SNAP_HEADER, &m_snapHeaderMsg, 0, 0x70, (int)HandleSnapHeader, (int)HandleSnapHeaderDelivered, (int)&g_netSession);
    RegisterMessageType(this, NETMSGTYPE_SNAP_BLOCK, &m_snapChunkMsg, 0, 0x400, (int)HandleSnapBlock, (int)HandleSnapBlockDelivered, (int)&g_netSession);
    RegisterMessageType(this, NETMSGTYPE_MODE_STATUS, &m_modeMsg, 0, 0x14, (int)HandleModeValue, (int)HandleModeValueDelivered, (int)&g_netSession);
}

// FUNCTION: 0x00100e80
// Appends an entry if it is newer than the last one applied (16-bit wrapped compare). With the sixteenth the count goes back to
// 0, which forgets them all.
void SReceivedMessages::Push(const SReceivedCarMessage *e)
{
    if (m_appliedStamp != -1) {
        unsigned short mine = (unsigned short)m_appliedStamp;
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
// Finds the entry with the given stamp, drops every entry older than it (RemoveEntry inlined),
// then looks the stamp up again.
SReceivedCarMessage *SReceivedMessages::FindAndPrune(unsigned short stamp)
{
    SReceivedCarMessage *e = FindStamp(stamp);
    if (!e)
        return 0;
    unsigned short ref = e->m_stamp;
    for (int j = 0; j < m_count; j++) {
        if (StampNewer(ref, m_e[j].m_stamp)) {
            SReceivedCarMessage *p = &m_e[j];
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
    SReceivedCarMessage *result = 0;             // the second search must be written out, not FindStamp again
    for (int i = 0; i < m_count; i++) {
        if (m_e[i].m_stamp == ref) {
            result = &m_e[i];
            break;
        }
    }
    return result;
}

// FUNCTION: 0x00101080
// Removes an entry by moving the last one into its place. The parameter order must stay.
void RemoveEntry(SReceivedMessages *r, SReceivedCarMessage *e)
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
// Ticks of the network clock since the event began, as a 16-bit stamp (0xFFFF reads as 0).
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
    unsigned char  a, b, c;     // +0x00 the turns about Z, X and Y, a byte each (ExtractRotationBytes)
    char           driver;         // +0x03 the car's traffic driver
    unsigned short pos[3];      // +0x04 position as fractions of the (padded) world bounds
    unsigned short v[6];        // +0x0A sign-magnitude 8.8 fixed point: speed, then spin
};

// The controls and states that came with a player's car, at SNetRaceRec+0x1A20 (0x10 bytes; only what the receive step touches).
struct SNetCarInput
{
    char          pad00[2];
    unsigned char buttons;          // +0x02 (0x1A22; bit 3 = boosts)
    unsigned char timedUpdate;             // +0x03 (0x1A23) the message had waited for its time (ApplyRaceCarData)
    unsigned char crashed;             // +0x04 (0x1A24)
    unsigned char goodStart, boostStart;       // +0x05, +0x06 (0x1A25 / 0x1A26)
    char          pad07;
    int           powerslide;             // +0x08 (0x1A28)
    char          pad0c[4];
};

// Fields of the per-player race record (CNetPlayer::m_race, +0x6F0) used by the receive step.
struct SNetRaceRec
{
    char          pad0[0x1171];
    unsigned char retired;           // +0x1171
    unsigned char playerFinished;           // +0x1172
    char          pad1173[0x11ee - 0x1173];
    unsigned char boosting;           // +0x11EE
    char          pad11ef[0x16c4 - 0x11ef];
    float         carState;           // +0x16C4
    char          pad16c8[0x179c - 0x16c8];
    int           driveStage;           // +0x179C
    char          pad17a0[0x18f8 - 0x17a0];
    unsigned char visible;           // +0x18F8
    char          pad18f9[0x19c0 - 0x18f9];
    CMatrix       netMatrix;           // +0x19C0
    CVec4         netVelocity;           // +0x1A00
    CVec4         netSpin;           // +0x1A10
    SNetCarInput  netInput;           // +0x1A20
    char          pad1a30[0x1a94 - 0x1a30];
    unsigned char predictUpdate, hasUpdate;   // +0x1A94 / +0x1A95
    unsigned short stampsBehind;          // +0x1A96 how far the received stamp is behind
};

// The contact between two racers that a car message names (SPoseTail::eventKind); the smallest one that happened is sent.
enum ENetContact
{
    NETCONTACT_TAKEDOWN      = 0,
    NETCONTACT_SLAM          = 1,
    NETCONTACT_SHUNT         = 2,
    NETCONTACT_TRADING_PAINT = 3,
    NETCONTACT_GRIND         = 4,
    NETCONTACT_NONE          = 5
};

// Decoded tail of a received car message (filled by 0x103FB0 through its fourth stack argument).
struct SPoseTail
{
    char          pad00[4];             // SPoseTailPack has the racer's place here: it is not sent, and nobody fills or reads it
    int           carState;            // scaled by 1/255 into the race record's carState
    unsigned char finishFlags;             // 1 = finished, 2 = retired (Road Rage only)
    char          pad09[3];
    unsigned char explodedTraffic;             // driver of the traffic car the sender's car blew up, 0xFF = none (m_explodedTrafficIn)
    char          pad0d[3];
    int           powerslide;
    unsigned char crashed;
    unsigned char goodStart, boostStart;
    unsigned char usedCrashBreaker, crashbreakerPickup, scoreStealer, inactive;   // DealWithShuntsAndSlams event flags
    char          pad1b[0x24 - 0x1b];
    unsigned char byOther;             // 1 = the sender did it to otherRacer, 0 = that one did it to the sender
    char          pad25[3];
    int           otherRacer;             // index of the other racer
    int           eventKind;             // ENetContact
};

// The player's controls, packed into three bytes.
struct SByte3 { unsigned char b[3]; };
struct SCarFullMsg;
// A car's matrix with the two functions that put it, with speed and controls, into a message and take it out again.
struct CPoseMatrixFull : CMatrix
{
    bool UnpackFull(const struct SCarPoseMsg *msg, CVec4 *a, CVec4 *b, SNetCarInput *in, SPoseTail *tail, int *extra);
    void PackFull(struct SCarFullMsg *msg, const CVec4 *vel1, const CVec4 *vel2, const SByte3 *in, const struct SPoseTailPack *tail, unsigned short extra);   // 0x103950 (this=EAX, ret 0x18)
};
void __stdcall DealWithShuntsAndSlams(CNetPlayer *p, SPoseTail *tail);

// The full 0x30-byte car message (NETMSGTYPE_CAR) that UnpackFull decodes.
struct SCarFullMsg
{
    unsigned char  flags;           // +0x00 CNetMsgHeader::flags, and the rest of the header
    char           pad01[0x0f];
    unsigned char  rotZ, rotX, rotY;// +0x10 the turns about Z, X and Y
    unsigned char  carState;            // +0x13
    unsigned short pos[3];          // +0x14 position as fractions of the (padded) world bounds
    unsigned short v[6];            // +0x1A speed and spin, sign-magnitude 8.8
    unsigned short stamp;            // +0x26 ticks since the event began
    unsigned char  in[3];           // +0x28 the player's controls
    char           pad2b;
    unsigned char  carFlags;             // +0x2C 1 or 2 = powerslide, 4 = a wreck, 8 = good start, 0x10 = boost start, 0x20 = crashbreaker, 0x40 = its pickup, 0x80 = inactive
    unsigned char  contact;             // +0x2D the contact (PickMaskSlot); 0x80 = took a score stealer
    unsigned char  finishFlags, explodedTraffic;      // +0x2E, +0x2F
};

// The tail the packer reads (the event flags and the two racer-mask arrays PickMaskSlot scans).
struct SPoseTailPack
{
    int                  racerSlot;              // racer of the player who gets the message
    int                  carState;              // +0x04
    int                  finishFlags;              // +0x08
    unsigned char        explodedTraffic;              // +0x0C
    char                 pad0d[3];
    int                  powerslide;              // +0x10 (1 / 2)
    unsigned char        crashed, goodStart, boostStart, usedCrashBreaker, crashbreakerPickup, scoreStealer, inactive;  // +0x14 flag bytes
    char                 pad1b;
    const unsigned char *eventFlagsA;              // +0x1C
    const unsigned char *eventFlagsB;              // +0x20
    int                  m_pad24[3];           // never set or read, but the record must be 0x30 bytes: its size
                                            // decides where it lies in the frame of 0x1020A0
};

// FUNCTION: 0x00101120 ?ApplyRaceCarData@CNetPlayer@@
// Applies a freshly decoded car message to the player's race record: unpacks
// the pose and input tail, copies the input bytes, then takes the state of the car and, in the online Road Rage (type 2),
// whether the player has finished or is out.
void CNetPlayer::ApplyRaceCarData(const SCarPoseMsg *msg)
{
    ((SNetRaceRec *)m_race)->netInput.timedUpdate = 1;
    ((SNetRaceRec *)m_race)->hasUpdate = 1;
    ((SNetRaceRec *)m_race)->predictUpdate = 0;
    int extra;
    SPoseTail tail;
    CVec4 aligned;                  // dead: the original frame is `and esp,-16`
    (void)aligned;
    SNetRaceRec *r = (SNetRaceRec *)m_race;
    ((CPoseMatrixFull *)&r->netMatrix)->UnpackFull(msg, &r->netVelocity, &r->netSpin, &r->netInput, &tail, &extra);
    ((SNetRaceRec *)m_race)->netInput.goodStart = tail.goodStart;
    ((SNetRaceRec *)m_race)->netInput.boostStart = tail.boostStart;
    ((SNetRaceRec *)m_race)->netInput.powerslide = tail.powerslide;
    ((SNetRaceRec *)m_race)->boosting = 0;
    r = (SNetRaceRec *)m_race;
    if (r->netInput.buttons & 8)
        r->boosting = 1;
    if (m_car)
        DealWithShuntsAndSlams(this, &tail);
    switch (g_session->mode->GetOnlineGameModeType()) {
    case ONLINETYPE_RACE:
    case ONLINETYPE_CRASH_TURNS:
    case ONLINETYPE_CRASH_COMPETITIVE:
    case ONLINETYPE_CRASH_COOPERATIVE:
        ((SNetRaceRec *)m_race)->carState = (float)tail.carState * (1.0f / 255.0f);
        break;
    case ONLINETYPE_ROAD_RAGE:
        ((SNetRaceRec *)m_race)->carState = (float)tail.carState * (1.0f / 255.0f);
        ((SNetRaceRec *)m_race)->playerFinished = 0;
        unsigned char bits = tail.finishFlags;
        if (bits & 1)
            ((SNetRaceRec *)m_race)->playerFinished = 1;
        ((SNetRaceRec *)m_race)->retired = 0;
        if (bits & 2)
            ((SNetRaceRec *)m_race)->retired = 1;
        break;
    }
}

// FUNCTION: 0x001012b0 ?ApplyRaceCarDataForPrediction@CNetPlayer@@
// Applies a car message as soon as it has come (`stamp` is the present one until the decoder overwrites it with the
// message's): like ApplyRaceCarData, plus how many ticks the message is old (16-bit wrapped), for which the car's movement
// is worked out ahead.
void CNetPlayer::ApplyRaceCarDataForPrediction(CNetMsgHeader *m, unsigned short stamp)
{
#define RACE ((SNetRaceRec *)m_race)
    RACE->predictUpdate = 1;
    unsigned short now = (unsigned short)stamp;
    RACE->netInput.timedUpdate = 0;
    RACE->hasUpdate = 1;
    SPoseTail tail;
    SNetRaceRec *r = RACE;
#if defined(_M_IX86) && _MSC_VER < 1400
    // The decoder writes a 32-bit stamp over the 16-bit param's 4-byte stack slot (as the game does).
    ((CPoseMatrixFull *)&r->netMatrix)->UnpackFull((const SCarPoseMsg *)m, &r->netVelocity, &r->netSpin, &r->netInput, &tail, (int *)&stamp);
#else
    int msgStamp = stamp;               // must be an int of its own; only its low 16 bits are used
    ((CPoseMatrixFull *)&r->netMatrix)->UnpackFull((const SCarPoseMsg *)m, &r->netVelocity, &r->netSpin, &r->netInput, &tail, &msgStamp);
    stamp = (unsigned short)msgStamp;
#endif
    RACE->netInput.crashed = tail.crashed;
    RACE->netInput.goodStart = tail.goodStart;
    RACE->netInput.boostStart = tail.boostStart;
    RACE->netInput.powerslide = tail.powerslide;
    unsigned short sent = (unsigned short)stamp;
    if ((now < 0x5555 && sent > 0xaaaa) || (!(sent < 0x5555 && now > 0xaaaa) && now > sent)) {
        unsigned short age;
        if (now < 0x5555 && sent > 0xaaaa)
            age = now - sent - 1;
        else
            age = now - sent;
        RACE->stampsBehind = age;
    } else {
        unsigned short ahead;               // a message from the future: the clocks do not agree
        if (sent < 0x5555 && now > 0xaaaa)
            ahead = sent - now - 1;
        else
            ahead = sent - now;
        if (ahead > 4)
            g_game.timerBonusFrames = 1;        // this console is behind: one step more at the next picture
        RACE->stampsBehind = 0;
    }
    RACE->boosting = 0;
    if (RACE->netInput.buttons & 8)
        RACE->boosting = 1;
    if (m_car)
        DealWithShuntsAndSlams(this, &tail);
    switch (g_session->mode->GetOnlineGameModeType()) {
    case ONLINETYPE_RACE:
    case ONLINETYPE_CRASH_TURNS:
    case ONLINETYPE_CRASH_COMPETITIVE:
    case ONLINETYPE_CRASH_COOPERATIVE:
        RACE->carState = (float)tail.carState * (1.0f / 255.0f);
        break;
    case ONLINETYPE_ROAD_RAGE:
        RACE->carState = (float)tail.carState * (1.0f / 255.0f);
        RACE->playerFinished = 0;
        if (tail.finishFlags & 1)
            RACE->playerFinished = 1;
        RACE->retired = 0;
        if (tail.finishFlags & 2)
            RACE->retired = 1;
        break;
    }
    m_numTrafficPoses = 0;
    m_poseStepsLeft = 0;
#undef RACE
}

// A matrix that can be filled from a pose message (or written into one).
struct CPoseMatrix : CMatrix
{
    bool Unpack(const SCarPoseMsg *msg, char *tag, float *out1, float *out2);
    void Pack(SCarPoseMsg *msg, char tag, const CVec4 *vel1, const CVec4 *vel2);    // 0x103150 (this=EAX, ret 0x10)
};

// ONLY-MATCHING: ApplyCarPose must call Unpack through this function.
static __forceinline bool UnpackPose(CPoseMatrix *m, const SCarPoseMsg *msg, char *tag, float *out1, float *out2)
{
    return m->Unpack(msg, tag, out1, out2);
}

// FUNCTION: 0x001014f0 ?ApplyCarPose@@YGXHPAUCNetPlayer@@PAUSReceivedCarMessage@@@Z
// The indexing at each use and the reference for the snap byte must stay.
// Takes pose n of a received car message: unpacks it, finds the traffic car it names (one that has not crashed yet is made a
// wreck of this player), checks that the car belongs to this player and adds it to the player's list (m_trafficPoses)
// with the turn and the way of one step towards the pose. A car that would have to move more than 5 m a step jumps there.
void __stdcall ApplyCarPose(int n, CNetPlayer *p, SReceivedCarMessage *e)
{
    CONV_STACK(p);
    CONV_STACK(e);
    STrafficPose pair;
    p->m_posesReceived = 1;
    UnpackPose((CPoseMatrix *)&pair.pose, (const SCarPoseMsg *)e->m_poses[n], (char *)&pair.driverId,
               (float *)&pair.z[0], (float *)&pair.z[1]);
    int id = pair.driverId;
    CEntitySlot *slot;
    if (g_trafficDrivers[id].m_flags & 2) {
        if (!(g_trafficSystem.m_usedDrivers[(unsigned)id >> 5] & (1 << (id % 32))))
            return;
        slot = (CEntitySlot *)g_trafficDrivers[id].m_entitySlot;
        if (!slot)
            return;
    } else {
        if (!(g_trafficSystem.m_usedDrivers[(unsigned)id >> 5] & (1 << (id % 32))))
            return;
        slot = (CEntitySlot *)g_trafficDrivers[id].m_entitySlot;
        if (!slot)
            return;
        CRacer *race = p->m_car->m_racer;
        int racerSlot = race->progress.slot;
        int playerSlot = g_netSession.FindPlayerSlot(p->id);
        ((CEntityTable *)&g_carMgr)->CrashTrafficBody(slot, playerSlot,racerSlot, 1, 1, 1);
    }
    CPoolCar *car = (CPoolCar *)slot->obj;
    if (car->m_racerSlot != g_netSession.FindPlayerSlot(p->id))
        return;
    ((STrafficPose *)p->m_trafficPoses)[p->m_numTrafficPoses] = pair;
    STrafficPose *stored = (STrafficPose *)p->m_trafficPoses + p->m_numTrafficPoses;
    p->m_numTrafficPoses += 1;
    StepTransformBetween(p->m_sendInterval, (CMatrix *)&stored->stepTurn, (CMatrix *)&stored->pose, &stored->z[2], car->m_matrix);
    unsigned char &moving = stored->blend;     // 1 = blend towards the pose, 0 = snap to it
    moving = 1;
    if (!(Abs(stored->z[2].x) <= 5.0f && Abs(stored->z[2].y) <= 5.0f && Abs(stored->z[2].z) <= 5.0f))
        moving = 0;
    p->m_poseStepsLeft = p->m_sendInterval;
}

// FUNCTION: 0x00101700 ??4STrafficPose@@QAEAAU0@ABU0@@Z
// Copies one matrix-pair slot (dst = this in EAX, src in ECX).
STrafficPose &STrafficPose::operator=(const STrafficPose &o)
{
    pose = o.pose;
    stepTurn = o.stepTurn;
    z[0] = o.z[0];
    z[1] = o.z[1];
    z[2] = o.z[2];
    driverId = o.driverId;
    blend = o.blend;
    return *this;
}


// Is traffic driver `id` live and a car (slot kind 4)? Returns its car object, else 0 (inlined twice in 0x101790).
static __forceinline CCarObject *DriverCar(int id)
{
    if (g_trafficSystem.m_usedDrivers[(unsigned)id >> 5] & (1 << (id % 32))) {
        CEntitySlot *slot = (CEntitySlot *)g_trafficDrivers[id].m_entitySlot;
        if (slot && slot->type == 4)
            return slot->obj;
    }
    return 0;
}

// FUNCTION: 0x00101790 ?ApplyBufferedUpdate@CNetPlayer@@
// Applies a car message that has waited for its time, while the player's car is a wreck: his car, then the crashed traffic
// that he moves. If one of a car and its trailer jumps to its pose, the other does too. Last the traffic car that the
// player blew up (driver at +0x4D9D) explodes here as well.
void CNetPlayer::ApplyBufferedUpdate(SReceivedCarMessage *e)
{
    // matching: the two arms are the same on purpose (`e` was read just before, so it is never null). No test is left in
    // the code, but the extra temporary gives the peer pointer EAX and its byte CL.
    if (!((SNetRaceRec *)m_race)->netInput.crashed || !(e->m_flags & 4)
        || !(e ? m_car : m_car)->m_crashed)
        return;
    m_appliedStamp = e->m_stamp;
    ApplyRaceCarData((const SCarPoseMsg *)e);
    m_numTrafficPoses = 0;
    m_posesReceived = 0;
    for (int i = 0; i < e->m_count; i++)
        ApplyCarPose(i, this, e);
    STrafficPose *pairs = (STrafficPose *)m_trafficPoses;
    for (int i = 0; i < m_numTrafficPoses; i++) {
        CPoolCar *towed = ((CPoolCar *)DriverCar(pairs[i].driverId))->m_towPartner;
        if (!towed)
            continue;
        int n = m_numTrafficPoses;
        int j = 0;
        for (; j < m_numTrafficPoses; j++)
            if (towed == (CPoolCar *)DriverCar(pairs[j].driverId))
                break;
        if (j < n) {
            if (!pairs[i].blend || !pairs[j].blend) {
                pairs[i].blend = 0;
                pairs[j].blend = 0;
            }
        }
    }
    unsigned char id = m_explodedTrafficIn;
    if (id != 0xff) {
        if (g_trafficSystem.m_usedDrivers[(unsigned)id >> 5] & (1 << (id % 32))) {
            CEntitySlot *slot = (CEntitySlot *)g_trafficDrivers[id].m_entitySlot;
            if (slot && slot->type == 4)
                ((CPoolCar *)slot->obj)->ExplodeVehicle(0, (int)&g_crashActionDirector, 0.0f, true);
        }
    }
}
typedef char CheckSize_SPoseTail[sizeof(SPoseTail) == 0x30 ? 1 : -1];

// 0xFF270 CMatrix::Orthonormalise (above; core/matrix.h)

// The traffic car that an entry of m_trafficPoses moves, a CPoolCar (only the fields 0x1019B0 touches).
struct SPoseCar
{
    char          pad000[0x70];
    SMat4         m_inverse;            // +0x70 the inverse of the world matrix
    char          pad_b0[0xd0 - 0xb0];
    CVec4         m_spin;            // +0xD0 the spin (CVehicle::m_angVelocity)
    char          pad_e0[0x204 - 0xe0];
    SMat4        *m_matrix;         // +0x204 the world matrix
    char          pad208[0x2424 - 0x208];
    SPoseCar     *m_towed;          // +0x2424 the other one of a car and its trailer
    char          m_isTrailer;
    unsigned char m_driver;           // +0x2429 its traffic driver
};

// The traffic car that an entry of m_trafficPoses moves, 0 if it is gone.
static __forceinline SPoseCar *TrafficPoseCar(const STrafficPose *e)
{
    int id = e->driverId;
    if (!(g_trafficSystem.m_usedDrivers[(unsigned)id >> 5] & (1 << (id % 32))))
        return 0;
    CEntitySlot *slot = (CEntitySlot *)g_trafficDrivers[id].m_entitySlot;
    if (!slot || slot->type != 4)
        return 0;
    return (SPoseCar *)slot->obj;
}

// The poses of the crashed traffic cars that player `p` moves.
#define POSES(p) ((STrafficPose *)(p)->m_trafficPoses)

static __forceinline void CopyRows(SMat4 &d, const SMat4 &s)
{
    d.r[0].v = s.r[0].v;
    d.r[1].v = s.r[1].v;
    d.r[2].v = s.r[2].v;
    d.r[3].v = s.r[3].v;
}

// FUNCTION: 0x001019b0
// (Every access to the list must be indexed, without a pointer to the entry.)
// Moves the crashed traffic cars of a player to the poses that have come. New ones (m_posesReceived): each car gets its
// velocity and spin, and if it is to jump (`blend` 0) its pose; one whose trailer or towing car is not in the list is left
// out. Then, as long as steps are left (m_poseStepsLeft), each of the others is turned and moved by one step.
void __stdcall StickValuesIntoCrashingTrafficPhysics(CNetPlayer *p)
{
    CNetPlayer *v = p;
    if (v->m_posesReceived) {
        v->m_posesReceived = 0;
        for (int i = 0; i < v->m_numTrafficPoses; i++) {
            SPoseCar *car = TrafficPoseCar(&POSES(v)[i]);
            if (car) {
                if (car->m_towed) {
                    int j;
                    for (j = 0; j < v->m_numTrafficPoses; j++) {
                        if (POSES(v)[j].driverId == car->m_towed->m_driver)
                            break;
                    }
                    if (j >= v->m_numTrafficPoses)
                        continue;
                }
                ((CVehicle *)car)->SetVelocity(POSES(v)[i].z[0]);
                car->m_spin = POSES(v)[i].z[1];
                if (!POSES(v)[i].blend) {
                    CopyRows(*car->m_matrix, POSES(v)[i].pose);
                    car->m_inverse = *car->m_matrix;
                    InvertRigid((CMatrix *)&car->m_inverse);
                }
            }
        }
    }
    if (v->m_poseStepsLeft > 0) {
        for (int i = 0; i < v->m_numTrafficPoses; i++) {
            if (!POSES(v)[i].blend)
                continue;
            SPoseCar *car = TrafficPoseCar(&POSES(v)[i]);
            if (car) {
                SMat4 m;
                CVec4 pos;
                pos = car->m_matrix->r[3];
                *(CMatrix *)&m = *(CMatrix *)car->m_matrix * *(CMatrix *)&POSES(v)[i].stepTurn;
                m.r[3].v = _mm_add_ps(pos.v, POSES(v)[i].z[2].v);
                ((CMatrix &)m).Orthonormalise();
                CopyRows(*car->m_matrix, m);
                car->m_inverse = *car->m_matrix;
                InvertRigid((CMatrix *)&car->m_inverse);
            }
        }
        v->m_poseStepsLeft -= 1;
    }
}

// FUNCTION: 0x00101c90 ?UpdateReceive@CNetPlayer@@
// (The stamps must be unsigned short all the way down, and the old one must be read twice from the field.)
// Per-tick receive step: stamps the player and measures the ping, then (when the event has begun and the
// player is in it) takes a new message, applies the one whose time has come, and watches the age of the last
// arrival: after more than 180 ticks of silence the racer stops (DRIVESTAGE_STOPPED) and his car is hidden in 30 of every 60
// ticks (so it probably blinks) until he is heard again.
void CNetPlayer::UpdateReceive()
{
    unsigned short clk = (unsigned short)g_netClock;
    if (clk == 0xffff)
        clk = 0;
    m_clock = clk;
    UpdatePing();
    if (m_inGame && !m_loading && m_car && g_netClockBase != -1) {
        unsigned short now = NetClockSinceBase();
        unsigned short due = now - (unsigned short)m_meanDelay - g_latencyOffset;
        if (due == 0xffff)
            due = 0;
        CheckForNewMessages(now);
        SReceivedMessages *waiting = (SReceivedMessages *)this;
        SReceivedCarMessage *e = waiting->FindAndPrune(due);
        if (e) {
            if (m_appliedStamp == -1 || IsStampNewer(e, *(unsigned short *)&m_appliedStamp))
                ApplyBufferedUpdate(e);
            RemoveEntry(waiting, e);
        }
        StickValuesIntoCrashingTrafficPhysics(this);
        unsigned short last = m_lastReceiveStamp;
        if (last != 0xffff) {
            unsigned short now = (unsigned short)g_netClock;
            if (now == 0xffff)
                now = 0;
            if (SeqDiff(now, last, 0x5555) > 180) {
                if (!m_dropped) {
                    m_lostTicks = 0;
                    m_dropped = true;
                    m_savedDriveStage = ((SNetRaceRec *)m_race)->driveStage;
                    ((SNetRaceRec *)m_race)->driveStage = DRIVESTAGE_STOPPED;
                    return;
                }
                if (++m_lostTicks > 30)
                    ((SNetRaceRec *)m_race)->visible = 0;
                if (m_lostTicks > 60)
                    m_lostTicks = 0;
            } else if (m_dropped) {
                m_dropped = false;
                ((SNetRaceRec *)m_race)->driveStage = m_savedDriveStage;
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
// Whether the poses of the crashed traffic may go out to this player now. While wrecks belong to the
// local player (his place is the free slot of m_players), works out the minimum number of ticks between two sends from the
// bandwidth budget (10240 bytes a second shared by the players, less 76 bytes for each car message, divided by the 22 bytes of
// each wreck); false when the last send (m_trafficSentStamp) is more recent than that, else notes the time.
bool __stdcall BandwidthIsAvailableForCrashingTraffic(CNetPlayer *p)
{
    int numWrecks = 0;
    if (g_numCrashedTraffic == 0)
        return true;
    int cap = g_game.IsCrashMode() ? 0x18 : 8;
    int players = 0;
    for (int i = 0; i < g_netSession.m_numPlayers; i++)
        if (g_netSession.m_players[i])
            players++;
    float fplayers = (float)players;
    int numCars = g_numCrashedTraffic;
    for (int i = 0; i < numCars; i++) {
        CPoolCar *car = g_crashedTraffic[i];
        int slot = FreeSlotOf(p->m_session);
        if (car->m_racerSlot == slot) {
            if (numWrecks >= cap)
                break;
            numWrecks++;
        }
    }
    if (numWrecks != 0) {
        float poseBytes = (float)(unsigned)(numWrecks * 0x16);
        float sendsPerSecond = (k10240 / fplayers - (60.0f / (float)p->m_sendInterval) * 76.0f) / poseBytes;
        int minGap = (int)ceil(60.0f / sendsPerSecond);
        int clk = g_netClock;
        if ((unsigned short)clk == 0xffff)
            clk = 0;
        unsigned short last = p->m_trafficSentStamp;
        if (last != 0xffff) {
            unsigned short diff;
            if ((unsigned short)clk < 0x5555 && last > 0xaaaa)
                diff = clk - last - 1;
            else
                diff = clk - last;
            if ((int)diff < minGap)
                return false;
        }
        p->m_trafficSentStamp = (unsigned short)clk;
    }
    return true;
}

// NetClockSinceBase once more, inlined.
static __forceinline unsigned short NetClockSinceBaseInline()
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
// Whether a car message goes to this player now, and the stamp it gets: the present one while a burst is under way, else the
// latest tick, now or past, of this player's place in the cycle of m_sendInterval ticks, if nothing was sent for it yet. The
// player in slot 5 has the place of the free slot, which is the local player's.
bool CNetPlayer::IsOurTurnToSend(unsigned *out)
{
    *out = 0xffffffff;
    int slot = g_netSession.FindPlayerSlot(id);
    CNetSession *session = m_session;
    int freeIdx = FreeSlotOf(session);
    int t = NetClockSinceBaseInline();
    if (m_carMsg.flags & NETMSG_PENDING)
        return false;
    signed char burst = m_sendBurst;
    if (burst > 0) {
        m_sendBurst = burst - 1;
        m_lastSendStamp = t;
        *out = t;
        return true;
    }
    int interval = m_sendInterval;
    int rem = t % interval;
    int want = slot;
    if (slot == 5)
        want = freeIdx;
    if (rem == want) {
        m_lastSendStamp = t;
        *out = t;
        return true;
    }
    int turn = want - rem + t;
    if (turn > t)
        turn -= interval;
    if (turn < 0 || turn <= m_lastSendStamp)
        return false;
    m_lastSendStamp = turn;
    *out = turn;
    return true;
}

// The car message seen as its list of crashed traffic cars: 0x16-byte poses (up to 0x18 from +0x30; the count byte is at
// +0x2B). Placeholder name.
struct SCarMsgPoses
{
    char          pad[0x2b];
    unsigned char m_count;              // +0x2B
    char          pad2c[4];
    char          m_recs[0x18][0x16];   // +0x30

    // 0x103F50. The parameter order must stay.
    void Push(const SVectorWords *velocity, const SVectorWords *spin, unsigned char driver, int matrix);
};

// The racer of the player on this console.
#define LOCAL_RACER (g_raceState.racerPool[0])
// (A macro: a __forceinline template accessor is not expanded under inline_depth(0) below.)
#define NRAW(T, p, off) (*(T *)((char *)(p) + (off)))
void PostCarMessage(CNetMsgHeader *m);

#pragma inline_depth(0)     // CVec4::operator= (0x116A0) and FindFreeSlot stay calls here, as in the game
// FUNCTION: 0x001020A0 ?SendCarPose@CNetPlayer@@
// (Must stay: GetSpin's results are used in place, and the message's address is worked out at each use and named only
// after PackFull.)
// Tells this player where the local player's car is: when the shared clock runs, this player is in the game and it is his
// turn, packs the car's state into the 0x30-byte message at +0x6F8 (PackFull). While our car is a wreck and the bandwidth
// allows, one 0x16-byte pose follows for each traffic car that it has crashed (and its trailer), up to 24 in a crash event,
// else 8. Then the event flags are cleared. Nothing is sent in the crash mode where the players take turns.
void CNetPlayer::SendCarPose()
{
    if (!m_inGame || m_loading)
        return;
    if (g_netClockBase == -1)
        return;
    CSlotCar *car = g_slotCars[LOCAL_RACER.progress.slot].car;
    if (!car)
        return;
    unsigned stamp;
    if (!IsOurTurnToSend(&stamp))
        return;
    if (g_session->mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_TURNS)
        return;
    CVec4 velocity;
    velocity.v = ((const CVec4 *)&car->m_velocityX)->v;
    CVec4 spin;
    spin = *(const CVec4 *)&(const SVectorWords &)((SSpinningBody *)car)->GetSpin();
    unsigned sendStamp = stamp;
    if ((unsigned short)sendStamp == 0xffff)
        sendStamp = 0;
    bool withTraffic = car->m_crashed && BandwidthIsAvailableForCrashingTraffic(this);
    SPoseTailPack tail;
    switch (g_session->mode->GetOnlineGameModeType()) {
    case ONLINETYPE_RACE:
    case ONLINETYPE_CRASH_TURNS:
    case ONLINETYPE_CRASH_COMPETITIVE:
    case ONLINETYPE_CRASH_COOPERATIVE:
        tail.carState = (int)(((SNetRaceRec *)&LOCAL_RACER)->carState * 255.0f);
        tail.finishFlags = 0;
        break;
    case ONLINETYPE_ROAD_RAGE:
        tail.carState = (int)(((SNetRaceRec *)&LOCAL_RACER)->carState * 255.0f);
        tail.finishFlags = 0;
        if (((SNetRaceRec *)&LOCAL_RACER)->playerFinished)
            tail.finishFlags = 1;
        if (((SNetRaceRec *)&LOCAL_RACER)->retired)
            tail.finishFlags |= 2;
        break;
    }
    tail.explodedTraffic = m_explodedTraffic;
    tail.powerslide = car->m_powerslide;
    tail.crashed = car->m_crashed;
    tail.goodStart = car->m_goodStart;
    tail.boostStart = car->m_boostStart;
    tail.eventFlagsA = m_eventFlagsA;
    tail.eventFlagsB = m_eventFlagsB;
    tail.usedCrashBreaker = m_eventUsedCrashBreaker;
    tail.crashbreakerPickup = m_eventCrashbreakerPickup;
    tail.scoreStealer = m_eventScoreStealer;
    tail.inactive = *(unsigned char *)&LOCAL_RACER.progress.active == 0;
    tail.racerSlot = ((CRacer *)m_race)->progress.slot;
    int len;
    if (withTraffic) {
        int count = 0;
        ((CPoseMatrixFull *)LOCAL_RACER.matrix)->PackFull((SCarFullMsg *)&m_carMsg, &velocity, &spin, (SByte3 *)LOCAL_RACER.progress.packedControls, &tail, (unsigned short)sendStamp);
        SCarMsgPoses *msg = (SCarMsgPoses *)&m_carMsg;
        int cap = g_game.IsCrashMode() ? 0x18 : 8;
        int n = g_numCrashedTraffic;
        for (int i = 0; i < n; i++) {
            // Only cars that our player has crashed: his slot is the free one.
            CPoolCar *wreck = g_crashedTraffic[i];
            CNetSession *session = m_session;
            if (wreck->m_racerSlot != session->FindFreeSlot())
                continue;
            velocity.v = ((const CVec4 *)&wreck->m_velocityX)->v;
            spin = *(const CVec4 *)&(const SVectorWords &)((SSpinningBody *)wreck)->GetSpin();
            int matrix = (int)wreck->m_matrix;
            unsigned char driver = wreck->m_driver;
            if (count >= cap)
                break;
            // A trailer goes with the car that tows it.
            if (wreck->m_isTrailer)
                continue;
            CPoolCar *trailer = wreck->m_towPartner;
            if (trailer) {
                CVec4 trailerVelocity;
                trailerVelocity.v = ((const CVec4 *)&trailer->m_velocityX)->v;
                CVec4 trailerSpin;
                trailerSpin = *(const CVec4 *)&(const SVectorWords &)((SSpinningBody *)trailer)->GetSpin();
                if (count + 1 >= cap)
                    break;
                msg->Push((const SVectorWords *)&trailerVelocity, (const SVectorWords *)&trailerSpin, trailer->m_driver, (int)trailer->m_matrix);
                count++;
            }
            msg->Push((const SVectorWords *)&velocity, (const SVectorWords *)&spin, driver, matrix);
            count++;
        }
        PostCarMessage((CNetMsgHeader *)msg);
        len = count * 0x16 + 0x30;
    } else {
        ((CPoseMatrixFull *)LOCAL_RACER.matrix)->PackFull((SCarFullMsg *)&m_carMsg, &velocity, &spin, (SByte3 *)LOCAL_RACER.progress.packedControls, &tail, (unsigned short)sendStamp);
        SCarMsgPoses *msg = (SCarMsgPoses *)&m_carMsg;
        PostCarMessage((CNetMsgHeader *)msg);
        len = 0x30;
    }
    ResetEventFlags();
    UpdateSendMessageLength(NETMSGTYPE_CAR, len);
}
#pragma inline_depth()

// FUNCTION: 0x00102470
// Virtual slot 1: drops the player's voice peer and clears its connection record.
void CB3NetworkPlayer::Reset()
{
    g_netComms.RemoveVoicePeer(m_id);
    m_transport = 0;
    m_id = -1;
    strncpy(m_addr, "0.0.0.0", sizeof(m_addr));
    m_address = -1;
    m_port = -1;
    ((CNetPlayer *)this)->UnRegisterAllMessages();
}

// A message that carries a piece of the snapshot (NETMSGTYPE_SNAP_BLOCK): the piece's size, its place in the snapshot and the
// data.
struct CNetMsgBlob : CNetMsgHeader
{
    unsigned size;                  // +0x10
    int      offset;                  // +0x14
    char     data[1];               // +0x18

    void Post(unsigned n, const void *src, int place);
};
void PostSnapshotMsg(CNetMsgHeader *m, const CSnapshotBuffer *snap);

// FUNCTION: 0x001024c0 ?SendSnapshotStep@CNetPlayer@@
// One step of sending the snapshot to this player: the header, then blocks of 1000 bytes, each only after the player has
// confirmed the one before. Returns true once every block was confirmed.
// (The original's own slip: if the size is a multiple of 1000 the last block goes out with 0 bytes.)
bool CNetPlayer::SendSnapshotStep(const CSnapshotBuffer *snap, const void *data)
{
    int chunks = (int)snap->hdr.size / 1000;
    if ((int)snap->hdr.size % 1000 != 0)
        chunks++;
    switch (m_snapSendState) {
    case SNAPSEND_HEADER:
        m_snapHeaderAcked = 0;
        m_snapAckedStamp = 0xffff;
        m_snapSendChunk = 0;
        PostSnapshotMsg(&m_snapHeaderMsg, &g_snapshot);
        m_snapSendState = SNAPSEND_WAIT_HEADER;
        return false;
    case SNAPSEND_WAIT_HEADER:
        if (m_snapHeaderAcked == 0)
            return false;
        m_snapSendState = SNAPSEND_BLOCK;
        return false;
    case SNAPSEND_BLOCK: {
        unsigned short clock = (unsigned short)g_netClock;
        if (clock == 0xffff)
            clock = 0;
        m_snapSendClock = clock;
        int idx = m_snapSendChunk;
        unsigned n;
        if (idx == chunks - 1)
            n = (int)snap->hdr.size % 1000;
        else
            n = 1000;
        ((CNetMsgBlob *)&m_snapChunkMsg)->Post(n, (const char *)data + idx * 1000, idx * 1000);
        m_snapSendState = SNAPSEND_WAIT_BLOCK;
        return false;
    }
    case SNAPSEND_WAIT_BLOCK:
        if (m_snapAckedStamp != m_snapSendClock)
            return false;
        if (m_snapSendChunk == chunks - 1) {
            m_snapSendState = SNAPSEND_DONE;
            return true;
        }
        m_snapSendChunk++;
        m_snapSendState = SNAPSEND_BLOCK;
        return false;
    case SNAPSEND_DONE:
        return true;
    }
    return false;
}

// FUNCTION: 0x00102600
// Virtual slot 2: the player's name in the lobby (+0x4B8).
char *CB3NetworkPlayer::GetName()
{
    return ((CNetPlayer *)this)->m_lobbyInfo.name;
}

// The type 9 message (CNetPlayer::m_peersMsg), which carries m_peerIds and m_peerStates; the receiver's name for it is
// CNetMsgPeers (netmsgpeers.cpp).
struct SPlayerListMsg : CNetMsgHeader
{
    int ids[8];             // +0x10
    int states[8];          // +0x30
};
#define PEERS_MSG(p) (*(SPlayerListMsg *)&(p)->m_peersMsg)

// FUNCTION: 0x00102610 ?SendPlayerList@@YIXHPAUCNetPlayer@@@Z
// Tells the player how this console reaches the others: fills the table of ids and states (ENatState) from the session anew and
// sends it when it differs from the last one and the message before has gone out.
void __fastcall SendPlayerList(int unused, CNetPlayer *p)
{
    CNetPlayer *v = p;
    int *states = v->m_peerStates;
    int *state = states;
    int left = 8;
    do {
        state[-8] = -1;
        *state++ = NATSTATE_NO_PLAYER;
    } while (--left);
    int count = g_netSession.m_numPlayers;
    for (int i = 0; i < count; i++) {
        CNetPlayer *pl = g_netSession.m_players[i];
        if (pl) {
            v->m_peerIds[i] = pl->id;
            v->m_peerStates[i] = pl->m_natState;
        }
    }
    for (int i = 0; i < 8; i++) {
        if (v->m_sentPeerIds[i] != v->m_peerIds[i] || v->m_sentPeerStates[i] != v->m_peerStates[i])
            goto changed;
    }
    return;
changed:
    if (!(PEERS_MSG(v).flags & NETMSG_PENDING) && p->m_natState == NATSTATE_CONNECTED) {
        // The copy must count in bytes. ids stand 32 bytes in front of states in both tables.
        for (int k = 0; k < 32; k += 4) {
            *(int *)((char *)PEERS_MSG(v).ids + k) = *(const int *)((const char *)states + k - 32);
            *(int *)((char *)PEERS_MSG(v).states + k) = *(const int *)((const char *)states + k);
        }
        unsigned short clock = (unsigned short)g_netClock;
        if (clock == 0xffff)
            clock = 0;
        if (PEERS_MSG(v).flags & NETMSG_STALE)
            PEERS_MSG(v).flags &= ~NETMSG_STALE;
        PEERS_MSG(v).stamp = clock;
        PEERS_MSG(v).flags |= NETMSG_PENDING;
        PEERS_MSG(v).type = NETMSGTYPE_PEERS;
        PEERS_MSG(v).reliable = NETMSGREL_RELIABLE;
        int i = 0;
        do {
            v->m_sentPeerIds[i] = v->m_peerIds[i];
            v->m_sentPeerStates[i] = v->m_peerStates[i];
            i++;
        } while (i < 8);
    }
}

// Clears `ok` (must be a reference) unless p has told us that he is connected with player `id`.
static __forceinline void CheckPeerAcked(CNetPlayer *p, int id, bool &ok)
{
    for (int k = 0; k < NET_MAX_PLAYERS; k++)
        if (p->m_receivedPeerIds[k] == id && p->m_receivedPeerStates[k] == NATSTATE_CONNECTED)
            return;
    ok = false;
}

// FUNCTION: 0x00102730
// True when this player has told us (message type 9) that he is connected with the local player and with every other player.
bool __stdcall AllPeersReady(CNetPlayer *p)
{
    CONV_STACK(p);
    int count = g_netSession.m_numPlayers;
    bool ok = true;
    CheckPeerAcked(p, p->m_session->m_localPlayerId, ok);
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
void CNetPlayer::ResetEventFlags()
{
    ClearSentEvents(this);
}

// The player's car as DealWithShuntsAndSlams calls it (only the slots it uses).
class CNetVObj
{
public:
    virtual void S00(); virtual void S01();
    virtual void S02(int a, int b);
    virtual void S03(); virtual void S04(); virtual void S05(); virtual void S06(); virtual void S07();
    virtual void S08(int a);
};

bool ScoreTakedown(CRacer *victim, CRaceProgress *p);     // 0x198E60 (score.cpp)

// Whether the racer takes part (inlined accessors).
static inline bool NetRaceFlag(CNetVObj *race) { return *(char *)&((CRacer *)race)->progress.active != 0; }
static inline void NetRaceSetFlag(CNetVObj *race, bool on)
{
    if (((CRacer *)race)->progress.active != on) {
        ((CRacer *)race)->progress.active = on;
        race->S08(on);
    }
}

// ONLY-MATCHING: DealWithShuntsAndSlams must call RegisterNetworkSlam (0x197680) through this function; the calls about
// trading paint must stay direct.
static __forceinline void NetSlam(bool flag, CRacer *racer, CRaceProgress *other)
{
    RegisterNetworkSlam(flag, racer, other, 0);
}

// FUNCTION: 0x00102810
// The events that come with a player's car message. Each is sent several times, so after one the next five messages are
// not looked at: `usedCrashBreaker` the player set off his crashbreaker (it goes off here too); `crashbreakerPickup` he took the pickup that
// blows up the others, so our car crashes and explodes; `scoreStealer` he took ours (message and sound). Then the
// contact with another racer that the message names (ENetContact).
void __stdcall DealWithShuntsAndSlams(CNetPlayer *p, SPoseTail *tail)
{
    int &cooldown = p->m_eventCooldown;
    if (cooldown > 0) {
        cooldown--;
    } else {
        if (tail->usedCrashBreaker) {
            ((CNetVObj *)p->m_car)->S08(0);
            cooldown = 5;
        }
        if (tail->crashbreakerPickup) {
            CPlayerCarView *a = g_numPlayers > 0 ? &g_firstPlayerCar : 0;
            int idx = g_raceState.racerPool[0].progress.slot;
            CrashStartCall(&g_crashActionDirector, (CSlotCar *)a, idx, 0, 0);
            ((CNetVObj *)a)->S02(idx, 0);
            ((CNetVObj *)a)->S08(1);
            ((CVehicle *)a)->m_lastExplosionTime = g_worldTime;
            cooldown = 5;
        }
        if (tail->scoreStealer) {
            CPlayerCarView *a = g_numPlayers > 0 ? &g_firstPlayerCar : 0;
            // CScoreCombo::Post of AWARD_STEALER (0xD0) with the value 0, written out.
            CScoreCombo *combo = &((CVehicle *)a)->m_racer->progress.combo;
            if (!g_game.IsCrashMode() && combo->m_award > 0xd0) {
                CStageBase *session = g_session;
                if (session->mode->GetScoreModeFlags())
                    combo->m_awardValue = Max(0, combo->m_awardValue);
            } else {
                combo->m_forced = true;
                g_session->mode->GetScoreModeFlags();
                combo->m_award = 0xd0;
                combo->m_awardValue = Max(0, combo->m_awardValue);
                combo->m_awardTime = combo->m_racer->progress.time;
                combo->m_showAward = true;
            }
            // must go through the inline helper, not call Play directly
            SfxPlayInline(g_sfx.m_gameBank, SOUND_STEAL, 1.0f, 1.0f, false, 0.0f);
        }
    }
    p->m_explodedTrafficIn = tail->explodedTraffic;
    if (tail->inactive && NetRaceFlag((CNetVObj *)p->m_race))
        NetRaceSetFlag((CNetVObj *)p->m_race, false);
    switch (tail->eventKind) {
    case NETCONTACT_GRIND: {
        CRacer *other = g_raceState.racers[tail->otherRacer];
        if (tail->byOther) ((CRacer *)p->m_race)->progress.LinkRacer(other);
        else other->progress.LinkRacer((CRacer *)p->m_race);
        break;
    }
    case NETCONTACT_TRADING_PAINT: {
        CRacer *other = g_raceState.racers[tail->otherRacer];
        if (tail->byOther) RegisterNetworkTradingPaint(true, other, &((CRacer *)p->m_race)->progress, 0);
        else RegisterNetworkTradingPaint(true, (CRacer *)p->m_race, &other->progress, 0);
        break;
    }
    case NETCONTACT_SHUNT: {
        CRacer *other = g_raceState.racers[tail->otherRacer];
        if (tail->byOther) NetSlam(true, other, &((CRacer *)p->m_race)->progress);
        else NetSlam(true, (CRacer *)p->m_race, &other->progress);
        break;
    }
    case NETCONTACT_SLAM: {
        CRacer *other = g_raceState.racers[tail->otherRacer];
        if (tail->byOther) NetSlam(false, other, &((CRacer *)p->m_race)->progress);
        else NetSlam(false, (CRacer *)p->m_race, &other->progress);
        break;
    }
    case NETCONTACT_TAKEDOWN: {
        CRacer *other = g_raceState.racers[tail->otherRacer];
        if (tail->byOther) ScoreTakedown(other, &((CRacer *)p->m_race)->progress);
        else ScoreTakedown((CRacer *)p->m_race, &other->progress);
        break;
    }
    }
}

// FUNCTION: 0x00102b50
// Forgets that the player's console was reached (m_live at +0x4B0, m_natState at +0x4F0), only while g_onlineMenus is set.
// It is CNetSession::m_addressHook (frontend/online/connecting.cpp), called when a message of the player has come from an address
// other than the known one.
void OnPlayerAddressChanged(CNetPlayer *p)
{
#define g_onlineMenus IN_OBJECT(g_netSession, 0x30dda, bool *)  // 0x005A375A
    if (g_onlineMenus) {
        unsigned char *b = (unsigned char *)&p->m_live;
        if (*b) {
            *b = 0;
            p->m_natState = NATSTATE_NEW;
        }
    }
}

// The results of a racer (CRacerEndBlock; only the fields the two copies below touch).
struct SResultRec
{
    char           pad0[0x08];
    int            finishReason;            // +0x08
    float          time;            // +0x0C
    char           pad10[0x3c - 0x10];
    float          bestLapTime;            // +0x3C
    char           pad40[0x68 - 0x40];
    int            takedowns;            // +0x68
    char           pad6c[0x84 - 0x6c];
    int            crashDamage;            // +0x84
    int            carsCrashed;            // +0x88
    int            crashMultiplier;            // +0x8C
    int            cashBonus;            // +0x90
    unsigned char  crashPickups;            // +0x94
    unsigned char  scoreStolen;            // +0x95
    char           pad96[2];
    int            crashTotal;            // +0x98
    char           pad9c[4];
    unsigned char  isPursuer, retired, playerFinished;    // +0xA0
};

// The results as they are sent (message type 0xC, 0x30 bytes).
struct SResultMsg
{
    unsigned char  m_tag;           // +0x00 (1 on write)
    unsigned char  isPursuer, retired, playerFinished;    // +0x01
    int            finishReason;            // +0x04
    float          time;            // +0x08
    float          bestLapTime;            // +0x0C
    int            takedowns;            // +0x10
    char           pad14[4];
    int            crashDamage;            // +0x18
    int            carsCrashed;            // +0x1C
    int            crashMultiplier;            // +0x20
    int            cashBonus;            // +0x24
    unsigned char  crashPickups, scoreStolen;      // +0x28
    char           pad2a[2];
    int            crashTotal;            // +0x2C
};

// FUNCTION: 0x00102b80
// Packs a racer's results into their message form. The message pointer must be copied to a local: else the compiler removes the
// message of the caller 0x6A130.
void PackResult(SResultMsg *m, const SResultRec *r)
{
    SResultMsg *d = m;
    d->m_tag = 1;
    d->isPursuer = r->isPursuer;
    d->retired = r->retired;
    d->playerFinished = r->playerFinished;
    d->finishReason = r->finishReason;
    d->time = r->time;
    d->bestLapTime = r->bestLapTime;
    d->takedowns = r->takedowns;
    d->carsCrashed = r->carsCrashed;
    d->crashDamage = r->crashDamage;
    d->crashMultiplier = r->crashMultiplier;
    d->cashBonus = r->cashBonus;
    d->crashPickups = r->crashPickups;
    d->scoreStolen = r->scoreStolen;
    d->crashTotal = r->crashTotal;
}

// FUNCTION: 0x00102c00
// The reverse: unpacks a message into a racer's results (record EAX, message ECX); all but finishReason.
void UnpackResult(const SResultMsg *m, SResultRec *r)
{
    r->isPursuer = m->isPursuer;
    r->retired = m->retired;
    r->playerFinished = m->playerFinished;
    r->time = m->time;
    r->bestLapTime = m->bestLapTime;
    r->takedowns = m->takedowns;
    r->carsCrashed = m->carsCrashed;
    r->crashDamage = m->crashDamage;
    r->crashMultiplier = m->crashMultiplier;
    r->cashBonus = m->cashBonus;
    r->crashPickups = m->crashPickups;
    r->scoreStolen = m->scoreStolen;
    r->crashTotal = m->crashTotal;
}

// FUNCTION: 0x00102c70
void PostHello(CNetMsgHeader *m)
{
    unsigned short clock = (unsigned short)g_netClock;
    if (clock == 0xffff)
        clock = 0;
    if (m->flags & NETMSG_STALE)
        m->flags &= ~NETMSG_STALE;
    m->type = NETMSGTYPE_HELLO;
    m->stamp = clock;
    m->reliable = NETMSGREL_RELIABLE;
    m->flags |= NETMSG_PENDING;
}

// The pose packers (inverses of CPoseMatrix::Unpack / CPoseMatrixFull::UnpackFull).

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
    return (unsigned char)((MinF(kPiRadians, MaxF(-3.14159274f, ang)) + kPiRadians) * krNetSteps);
}

// FUNCTION: 0x00102CA0
// The turns of the matrix about the three axes, a byte each (inverse of BuildRotationBytes).
// The references for the arguments of ATan2 must stay.
void ExtractRotationBytes(const CMatrix *m, unsigned char *aboutZ, unsigned char *aboutX, unsigned char *aboutY)
{
    CMatrix t = *m;
    ClampUnit(t.row[0].z);
    float nz = 0.0f - t.row[0].z;
    float cy = Sqrt(1.0f - nz * nz);
    float angleY = ATan2(nz, cy);
    float angleZ, angleX;
    if (Abs(angleY) != 1.57079637f) {   // a quarter turn (0x39A25C)
        ClampUnit(t.row[1].z);
        ClampUnit(t.row[2].z);
        float &y = ClampUnit(t.row[0].y);
        ClampUnit(t.row[0].x);
        angleX = ATan2Ref(t.row[1].z, t.row[2].z);
        angleZ = ATan2Ref(y, t.row[0].x);
    } else {
        ClampUnit(t.row[1].x);
        float &y = ClampUnit(t.row[1].y);
        angleX = ATan2(t.row[1].x, y);
        angleZ = 0.0f;
    }
    *aboutZ = AngleByte(angleZ);
    *aboutX = AngleByte(angleX);
    *aboutY = AngleByte(angleY);
}

CVec4 SinCosVec2(float a, float b);     // 0x000486E0 (src/render/hudboostbar.cpp)
// SinCosVec (0x48680) expanded in place.
static __forceinline CVec4 SinCosInline(float angle)
{
    CVec4 r;
    r.x = Sin(angle);
    r.y = Cos(angle);
    return r;
}

// FUNCTION: 0x00102FD0 BuildRotationBytes
// Builds the rotation part of `out` (ESI) from the turns about the three axes, a byte each.
void BuildRotationBytes(unsigned char aboutZ, unsigned char aboutX, unsigned char aboutY, CMatrix *out)
{
    float angleZ = (float)aboutZ * krByteStep - kPiRadians;
    float angleX = (float)aboutX * krByteStep - kPiRadians;
    float angleY = (float)aboutY * krByteStep - kPiRadians;
    CVec4 v;
    v = SinCosVec2(angleY, angleX);
    CVec4 sc = SinCosInline(angleZ);
    float sinZ = sc.x;
    float cosZ = sc.y;
    float sinY = v.x, cosY = v.y, sinX = v.z, cosX = v.w;
    out->row[0].x = cosY * cosZ;
    out->row[0].y = cosY * sinZ;
    out->row[0].z = 0.0f - sinY;
    float sinXcosZ = sinX * cosZ;
    out->row[1].x = sinXcosZ * sinY - cosX * sinZ;
    out->row[1].y = sinX * sinY * sinZ + cosX * cosZ;
    out->row[1].z = sinX * cosY;
    float cosXcosZ = cosX * cosZ;
    out->row[2].x = cosXcosZ * sinY + sinX * sinZ;
    out->row[2].y = cosX * sinY * sinZ - sinXcosZ;
    out->row[2].z = cosX * cosY;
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
// FUNCTION: 0x00103150 ?Pack@CPoseMatrix@@
void CPoseMatrix::Pack(SCarPoseMsg *msg, char tag, const CVec4 *vel1, const CVec4 *vel2)
{
    CONV_STACK_ASM(msg);    // must not be CONV_STACK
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
    ClampVec(c1, *vel1, g_minLinearVelocity, g_maxLinearVelocity);
    ClampVec(c2, *vel2, g_minAngularVelocity, g_maxAngularVelocity);
    msg->v[0] = PackFixed88(c1.x);
    msg->v[1] = PackFixed88(c1.y);
    msg->v[2] = PackFixed88(c1.z);
    msg->v[3] = PackFixed88(c2.x);
    msg->v[4] = PackFixed88(c2.y);
    // ONLY-MATCHING: the last PackFixed88 is written out and its sign tested a second time, with equal stores in both arms.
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
        *(MATCH_VOLATILE char *)&msg->driver = t;
    } else {
        msg->v[5] = last;
        msg->driver = tag;
    }
}

// Sign-magnitude 8.8 fixed point (bit 15 = sign).
static __forceinline float UnpackFixed88(unsigned short w)
{
    // The high byte must come first.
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
// The steps must stay apart: the fractions assigned to a local declared before, then the product, then the sum.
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
// Unpacks a car pose message: rotation (angle bytes) and position into this matrix, velocity and spin
// into out1 and out2, the car's traffic driver into *tag.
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
    *tag = msg->driver;
    return true;
}
extern int g_cpuMonitors[31];       // 0x00420BE0
#define g_raceUpdateMessageMonitorId g_cpuMonitors[14]  // 0x00420C18 (-1 = unset)

// FUNCTION: 0x00103860
// Sets the limits of the velocity and spin that a message can carry (+-127, less a margin), registers the profiler's number
// for car messages if it has none, and empties the message (EAX).
void ResetBoundsAndMsg(CNetMsgHeader *m)
{
    g_maxLinearVelocity.z = g_maxLinearVelocity.y = g_maxLinearVelocity.x = 127.0f;
    g_minLinearVelocity.z = g_minLinearVelocity.y = g_minLinearVelocity.x = -127.0f;
    g_maxAngularVelocity.z = g_maxAngularVelocity.y = g_maxAngularVelocity.x = 127.0f;
    g_minAngularVelocity.z = g_minAngularVelocity.y = g_minAngularVelocity.x = -127.0f;
    g_maxLinearVelocity.v = _mm_sub_ps(g_maxLinearVelocity.v, g_boundsMargin.v);
    g_minLinearVelocity.v = _mm_add_ps(g_minLinearVelocity.v, g_boundsMargin.v);
    g_maxAngularVelocity.v = _mm_sub_ps(g_maxAngularVelocity.v, g_boundsMargin.v);
    g_minAngularVelocity.v = _mm_add_ps(g_minAngularVelocity.v, g_boundsMargin.v);
    if (g_raceUpdateMessageMonitorId == -1)
        g_raceUpdateMessageMonitorId = 0;
    m->Reset();
}
void __stdcall PickMaskSlot(char *msg, const unsigned char *a, const unsigned char *b, int idx);

// FUNCTION: 0x00103950 ?PackFull@CPoseMatrixFull@@
// Packs the pose of a player's own car: as Pack, with the player's controls and the event flags behind it.
void CPoseMatrixFull::PackFull(SCarFullMsg *msg, const CVec4 *vel1, const CVec4 *vel2, const SByte3 *in, const SPoseTailPack *tail, unsigned short extra)
{
    CONV_STACK_ASM(msg);    // as in Pack
    ExtractRotationBytes(this, &msg->rotZ, &msg->rotX, &msg->rotY);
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
    ClampVec(c1, *vel1, g_minLinearVelocity, g_maxLinearVelocity);
    ClampVec(c2, *vel2, g_minAngularVelocity, g_maxAngularVelocity);
    msg->v[0] = PackFixed88(c1.x);
    msg->v[1] = PackFixed88(c1.y);
    msg->v[2] = PackFixed88(c1.z);
    msg->v[3] = PackFixed88(c2.x);
    msg->v[4] = PackFixed88(c2.y);
    // ONLY-MATCHING: the volatile read of the last component must stay (with a plain read XMM0 and XMM1 are exchanged).
    msg->v[5] = PackFixed88(*(MATCH_VOLATILE float *)&c2.z);
    msg->pad2b = 0;
    *(SByte3 *)msg->in = *in;
    msg->carState = (unsigned char)tail->carState;
    msg->finishFlags = (unsigned char)tail->finishFlags;
    msg->explodedTraffic = tail->explodedTraffic;
    msg->carFlags = 0;
    msg->contact = 0;
    if (tail->crashed)
        msg->carFlags = 4;
    if (tail->goodStart)
        msg->carFlags |= 8;
    if (tail->boostStart)
        msg->carFlags |= 0x10;
    if (tail->powerslide == 1)
        msg->carFlags |= 2;
    if (tail->powerslide == 2)
        msg->carFlags |= 1;
    if (tail->usedCrashBreaker)
        msg->carFlags |= 0x20;
    if (tail->crashbreakerPickup)
        msg->carFlags |= 0x40;
    if (tail->inactive)
        msg->carFlags |= 0x80;
    PickMaskSlot((char *)msg, tail->eventFlagsA, tail->eventFlagsB, tail->racerSlot);
    if (tail->scoreStealer) {
        msg->contact |= 0x80;
        msg->stamp = extra;
        return;
    }
    msg->stamp = extra;
}

// FUNCTION: 0x00103f50 ?Push@SCarMsgPoses@@QAEXPBUSVectorWords@@0EH@Z
// Adds a car's pose unless the message has 24 already (this in ESI).
void SCarMsgPoses::Push(const SVectorWords *velocity, const SVectorWords *spin, unsigned char driver, int matrix)
{
    CONV_STACK(driver);
    CONV_STACK(matrix);
    if (m_count < 0x18) {
        ((CPoseMatrix *)matrix)->Pack((SCarPoseMsg *)m_recs[m_count], (char)driver, (const CVec4 *)velocity, (const CVec4 *)spin);
        m_count++;
    }
}

// FUNCTION: 0x00103f80
void PostCarMessage(CNetMsgHeader *m)
{
    unsigned short clock = (unsigned short)g_netClock;
    if (clock == 0xffff)
        clock = 0;
    if (m->flags & NETMSG_STALE)
        m->flags &= ~NETMSG_STALE;
    m->type = NETMSGTYPE_CAR;
    m->stamp = clock;
    m->flags |= NETMSG_PENDING;
}


// The decoded tail as UnpackFull fills it (SPoseTail above names only what the callers read).
struct SPoseTailFull
{
    int           m_pad00;
    int           carState;             // +0x04
    int           finishFlags;             // +0x08
    unsigned char explodedTraffic;             // +0x0C
    char          pad0d[3];
    int           powerslide;             // +0x10
    unsigned char crashed, goodStart, boostStart, usedCrashBreaker, crashbreakerPickup, scoreStealer, inactive;     // +0x14
    char          pad1b[0x24 - 0x1b];
    unsigned char byOther;             // +0x24
    char          pad25[3];
    int           otherRacer;             // +0x28
    int           eventKind;             // +0x2C
};

// FUNCTION: 0x00103fb0 ?UnpackFull@CPoseMatrixFull@@QAE_NPBUSCarPoseMsg@@PAUCVec4@@1PAUSNetCarInput@@PAUSPoseTail@@PAH@Z
// Unpacks a full car message unless it was taken before (NETMSG_PENDING): rotation and position into this matrix
// (orthonormalised), velocity and spin into a / b, the controls into `in`, the flag bits
// into `tail` (the bit of the score stealer is cleared in the message) and the stamp into *extra.
bool CPoseMatrixFull::UnpackFull(const SCarPoseMsg *msgArg, CVec4 *a, CVec4 *b, SNetCarInput *in, SPoseTail *tailArg, int *extra)
{
    SCarFullMsg *msg = (SCarFullMsg *)msgArg;
    SPoseTailFull *tail = (SPoseTailFull *)tailArg;
    if (msg->flags & NETMSG_PENDING) {
        CMatrix *m = this;
        BuildRotationBytes(msg->rotZ, msg->rotX, msg->rotY, m);
        m->row[3] = UnpackPosition(msg->pos);
        m->Orthonormalise();
        a->x = UnpackFixed88(msg->v[0]);
        a->y = UnpackFixed88(msg->v[1]);
        a->z = UnpackFixed88(msg->v[2]);
        b->x = UnpackFixed88(msg->v[3]);
        b->y = UnpackFixed88(msg->v[4]);
        b->z = UnpackFixed88(msg->v[5]);
        *(SByte3 *)in = *(const SByte3 *)msg->in;
        tail->carState = msg->carState;
        tail->finishFlags = msg->finishFlags;
        tail->explodedTraffic = msg->explodedTraffic;
        tail->crashed = 0;
        tail->goodStart = 0;
        tail->boostStart = 0;
        tail->usedCrashBreaker = 0;
        tail->crashbreakerPickup = 0;
        tail->scoreStealer = 0;
        tail->inactive = 0;
        if (msg->carFlags & 4)
            tail->crashed = 1;
        if (msg->carFlags & 8)
            tail->goodStart = 1;
        if (msg->carFlags & 0x10)
            tail->boostStart = 1;
        if (msg->carFlags & 1)
            tail->powerslide = 2;
        else if (msg->carFlags & 2)      // must not be written as a shift
            tail->powerslide = 1;
        else
            tail->powerslide = 0;
        if (msg->carFlags & 0x20)
            tail->usedCrashBreaker = 1;
        if (msg->carFlags & 0x40)
            tail->crashbreakerPickup = 1;
        if (msg->carFlags & 0x80)
            tail->inactive = 1;
        if (msg->contact & 0x80) {
            tail->scoreStealer = 1;
            msg->contact &= 0x7f;
        }
        tail->byOther = 0;
        if (msg->contact & 0x40)
            tail->byOther = 1;
        tail->eventKind = (msg->contact >> 3) & 7;
        tail->otherRacer = msg->contact & 7;
        *(unsigned short *)extra = msg->stamp;
        return true;
    }
    return false;
}

// FUNCTION: 0x001042a0
// Writes the contact between racer `idx` and us into the car message (its byte at +0x2D): the first ENetContact whose bit is set
// in either mask at `idx`, times 8, the racer in the low three bits, and bit 6 for the second mask. Without one the byte
// becomes 0x28, NETCONTACT_NONE (after a scan of the other network players that has no effect).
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
            if (g_raceState.racers[j]->progress.kind != RACERKIND_NETWORK)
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
    memcpy(m + 1, snap, 0x60);
    unsigned short clock = (unsigned short)g_netClock;
    if (clock == 0xffff)
        clock = 0;
    if (m->flags & NETMSG_STALE)
        m->flags &= ~NETMSG_STALE;
    m->type = NETMSGTYPE_SNAP_HEADER;
    m->stamp = clock;
    m->reliable = NETMSGREL_RELIABLE;
    m->flags |= NETMSG_PENDING;
}

// FUNCTION: 0x001043b0
void CNetMsgBlob::Post(unsigned n, const void *src, int place)
{
    CONV_STACK(src);
    CONV_STACK(place);
    memcpy(data, src, n);
    offset = place;
    size = n;
    unsigned short clock = (unsigned short)g_netClock;
    if (clock == 0xffff)
        clock = 0;
    if (flags & NETMSG_STALE)
        flags &= ~NETMSG_STALE;
    stamp = clock;
    type = NETMSGTYPE_SNAP_BLOCK;
    reliable = NETMSGREL_RELIABLE;
    flags |= NETMSG_PENDING;
}

// ==== data this file owns (values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec4init.h"
int g_sampleRingSize = 30;                               // 0x003EBDB4
int g_latencyOffset = 4;                                  // 0x003EBDB8
int g_networkPlayerMonitorId = -1;                                       // 0x003EBDBC (nothing reads it)
CVec4F g_boundsMargin(0.01f, 0.01f, 0.01f, 0.0f);             // 0x0040A210
// ==== end of data ====
