// C_vt_003B1120: the game's source file of row 374 of config/xcu/header_profiles.csv. Part of playercarrumble.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/oldnames.h"
#include "core/rdataconst.h"
#include "net/netsession_min.h"
#include "vehicle/vehiclesim.h"
#include "cg1/math_001.h"
#include "vehicle/collisionhull.h"
#include "vehicle/vtcar.h"
#include "core/maths.h"
#include "gamemodes/modes007.h"
#include "audio/soundmgr.h"
#include "score/scoreshadow.h"
#include "debug/entitymgr.h"
#include <string.h>
#include <stddef.h>
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "vehicle/netsnapshot.h"
#include "cg1/cgsid.h"
#include "core/conv.h"
#include "cg1/memstream.h"
#include "core/random.h"
#include "vehicle/surfaces.h"
#include "vehicle/entitytable.h"
#include "traffic/c_vt_003b1188.h"

// The file's own constants, in the game's order (row 374 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krPropMinY        = -2.0f;
const float krPropMinSlope    = -1.0f;
const float krPropLifeTime    = 10.0f;
const float krPropMassPerArea = 200.0f;
const float krPropMaxSpin     = 5.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants374(float r) { return r * krPropMinY + r * krPropMinSlope; }
#define CPlayerCar CPlayerCarRaceView     // hud/racestate.h declares its own CPlayerCar (clashes with vehicle/playercar.h)
#include "hud/racestate.h"
#undef CPlayerCar
#include "vehicle/playercar.h"
#include "game/eventrequest.h"
#include "race/placement.h"
#include "vehicle/carstate.h"
#include "fx/fxtypes.h"
#include "race/playerflow.h"
#include "game/input.h"
#include "audio/sound3d.h"
#include "vehicle/carcontrols.h"
#include "score/boostbar.h"
#include "gamemodes/gamemode.h"
#include "render/graphicsmgr.h"
#include "vehicle/carentity.h"
#include "app/appstate.h"

// What 0x11A330 reads of the car: speed, the velocity direction (+0xC0), the spin (+0xD0) and the
// impulse accumulators.
struct CDragView
{
    char    pad000[0xBC];
    float   m_BC;                       // +0xBC speed
    CVec4   m_C0;                       // +0xC0 velocity direction
    CVec4   m_D0;                       // +0xD0 spin
    char    padE0[0xF0 - 0xE0];
    CVec4   m_impulse;                  // +0xF0
    CVec4   m_angImpulse;               // +0x100
    char    pad110[0x204 - 0x110];
    CMatrix *m_matrix;                  // +0x204
    char    pad208[0x216 - 0x208];
    char    m_216;                      // +0x216 section, -1 = none
};

// Raw field access for the parts of the player car that vehiclesim.h doesn't name yet.
template <class T> static inline T &CarAt(void *base, int offset) { return *(T *)((char *)base + offset); }

// The cross products are open-coded: inline_depth(0) keeps the out-of-line CVec4::Normalise (0x11640)
// call but would also stop the header inlines.
#define CROSS(r, a, b)     { __m128 a1 = _mm_shuffle_ps((a), (a), 0xC9);       __m128 b1 = _mm_shuffle_ps((b), (b), 0xD2);       __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);       __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);       (r) = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2)); }

// ---- 0x119F40: resets one 0x780-byte slot record (the 0x20-entry array walked by 0x110280) ----
// The two work areas inside the record: a counted buffer (+0x230) and a table of five pointers (+0x570).
struct CRumbleBufA
{
    int   m_head;                       // +0x00 (-1 = empty)
    char *m_lo;                         // +0x04 start of the data (+0x10)
    char *m_hi;                         // +0x08 end of the data (+0x310)
    char  m_data[0x330 - 12];
};
struct CRumbleBufB
{
    char *m_0;                          // +0x00 (+0x1C)
    char *m_4;                          // +0x04 (+0x40)
    char *m_8;                          // +0x08 (+0x100)
    char *m_c;                          // +0x0C (+0x180)
    char *m_10;                         // +0x10 (+0x1A4)
    char  m_data[0x210 - 20];
};
struct CRumbleSlot
{
    char         pad000[0x200];
    void        *m_200;                 // +0x200
    void        *m_204;                 // +0x204
    char         pad208[0x215 - 0x208];
    char         m_215;                 // +0x215
    char         pad216[0x220 - 0x216];
    int          m_220;                 // +0x220
    float        m_224;                 // +0x224
    char         pad228[0x230 - 0x228];
    CRumbleBufA  m_230;                 // +0x230
    int          m_560[4];              // +0x560
    CRumbleBufB  m_570;                 // +0x570
};
struct CRumbleHead
{
    int   m_0;
    char *m_4;
    char *m_8;
};
extern CRumbleHead g_rumbleHead;        // 0x005A3AA0 (the pools sit right behind it)
extern char g_rumblePoolA[];            // 0x005A3AB0
extern char g_rumblePoolB[];            // 0x005A52B0
bool __stdcall Func_109270(CRumbleSlot *s);     // 0x00109270 (C_vt_003B1108.cpp)

// ---- 0x11A020: CCrashObj::Init (this=EAX, model=EDI, vec=EBX, cue on the stack, ret 4) ----
// What Init touches of the object (the class itself has a vtable; surfaces.h).
struct CCrashObjView
{
    char         pad000[0x1CC];
    float        m_1cc;                 // +0x1CC |vec[0]|
    CVec4        m_1d0;                 // +0x1D0 vec[0]
    CVec4        m_1e0;                 // +0x1E0 vec[1]
    float        m_1f0;                 // +0x1F0
    float        m_1f4;                 // +0x1F4
    char         pad1f8[0x200 - 0x1F8];
    CRumbleBufA *m_200;                 // +0x200
    CMatrix     *m_204;                 // +0x204 the model matrix
    CRumbleBufB *m_208;                 // +0x208
    char         pad20c;                // +0x20C (1)
    char         pad20d[0x220 - 0x20D];
    unsigned    *m_220;                 // +0x220
    float        m_224;                 // +0x224
    char         pad228[0x230 - 0x228];
    CRumbleBufA  m_230;                 // +0x230
    char         pad560[0x570 - 0x230 - sizeof(CRumbleBufA)];
    CRumbleBufB  m_570;                 // +0x570
};

// The box set-up of Init without an aligned object in the direct caller (esc44: keeps MakeBox's
// this in EAX; Init's own CVec4/CMatrix locals would push it to the stack, R11).
static __forceinline void CrashMakeBox(CHull *h, const CVec4 *v)
{
    h->MakeBox(*(const CHullVec *)&v[1], *(const CHullVec *)&v[0]);
}
#include "traffic/carview.h"

// Small helpers of the drafts below and of Func_123FD0 (harness-visible since mvploop88).
struct CImpulseBody;
float __stdcall Func_106720(CImpulseBody *car, const CVec4 *n, const CVec4 *point, const CVec4 *vel, float e, CVec4 *out);
#include "physics/partfx.h"         // CPartDyn / CPartFx (the part-damage object at +0xCC4 +0x300), AddHit
#include "render/water.h"           // NormaliseLook 0x40AE0
// The spin/scale view of a wheel record (c + 0x878 + w * 0xC0): member accesses keep the record pointer as the loop's
// induction pointer (raw `pf[5]` float indexing made the compiler walk pf + 0x14 instead).
struct CWheelSpin
{
    float angle;                // +0x00 spin angle (radians, wrapped to +-100 turns)
    float rate;                 // +0x04 spin rate
    int   hub;                  // +0x08 copied into the wheel matrix (+0x34)
    float unk0C, unk10;
    float scaleY;               // +0x14
    float scaleX;               // +0x18
    char  pad1C[0x5B - 0x1C];
    char  locked;               // +0x5B
    char  pad5C[0xC0 - 0x5C];
};
// The sine as the game computes it: P(x2) * (x2 * x) + x (0x124C3F, 0x124DF4). (m43y: `x` by reference in one of the helpers turns a tie of symbol
// numbers in SuspensionStep the right way round, the operands of `dt * rate` at 0x124D73; all by value scores 2.)
static inline float SinSeries(float x2, const float &x)
{
    return (((((x2 * 1.589691e-10f - 2.505076e-08f) * x2 + 2.7557314e-06f) * x2 - 0.0001984127f) * x2
             + 0.008333334f) * x2 - 0.16666667f) * (x2 * x) + x;
}
static inline float WheelSinPoly(float x)
{
    return SinSeries(x * x, x);
}
// m43y: the steering angle is read by value from a vector member, so the square multiplies one copy by itself (`mulss xmm0,xmm0` at 0x124C3B), as in
// 0x1792F0 and 0x117520. A plain float gives `mulss xmm0,xmm1`.
static inline float SteerSin(float angle)
{
    CVec4 v;
    v.z = angle;
    return SinSeries(v.GetZ() * v.GetZ(), angle);
}
extern CVec4 g_debrisScaleA;            // 0x0040AF40 (also declared in src/physics/physics_002.cpp)
extern CVec4 g_debrisScaleB;            // 0x0040AF50
struct CWheelBlock { char b[0xC0]; };       // one wheel record (this + 0x820 + w * 0xC0)
// m43x: SpawnDebrisPiece 0x12FA40 (src/physics/physics_002.cpp) as the game expands it in SuspensionStep: the same statements. The constants of the
// call fold the piece class test (`c`, 6..10) and the parts for `one` != 2.
static __forceinline void SpawnDebrisPieceInl(SPartPoseDyn *damage, int c, CPartDyn *D, CVehicle *car, SPartOwner *def, unsigned __int64 id,
                                              int two, int one, const CVec4 *at, const CVec4 *dir, float dist, bool one2)
{
    D->m_pose = damage;
    if (!damage)
        return;
    D->m_owner = def;
    if (!def)
        return;
    D->m_model = (SPartModelDyn *)D->m_owner->m_40;
    if (!D->m_model)
        return;
    if (0.0f >= dist)
        return;
    if (CarAt<char>(D, 0x46) && one == 2)
        return;
    CVec4 d;
    d.v = dir->v;
    d.Normalise();
    if (dist < 1500.0f && d.y > 0.9f) {
        d *= dist;
        d.y = 0.0f;
        dist = d.Length();
        if (IsNearZero(dist))
            return;
        d.Normalise();
    }
    float height = *(float *)((char *)def->m_40 + 0xE88) - *(float *)((char *)def->m_40 + 0xE98);
    if (c >= 6 && c <= 10) {
        CarAt<int>(D, 0x38) = 3;
    } else {
        if (height > 5.5f)
            CarAt<int>(D, 0x38) = 1;
        else
            CarAt<int>(D, 0x38) = 0;
        if (id == 0x7704283867D5A000ui64 || id == 0x7704283867FCB000ui64 || id == 0x770428386823C000ui64
            || id == 0x7704283866EE2E00ui64 || id == 0x790798FBA1422A00ui64)
            CarAt<int>(D, 0x38) = 1;
        else if (id == 0x77042838671E0800ui64)
            CarAt<int>(D, 0x38) = 2;
    }
    CarAt<int>(D, 0x3C) = two;
    CarAt<int>(D, 0x40) = one;
    D->m_17c = dist;
    CarAt<CVehicle *>(D, 0x1C) = car;
    CarAt<unsigned __int64>(D, 0x8) = id;
    CarAt<int>(D, 0x188) = 0;
    // case 1 and default are separate labels with the same body: the game keeps the `dec; je` test for 1 (0x1245DE; esc492)
    switch (CarAt<int>(D, 0x38)) {
    case 1:
        D->m_17c *= 0.00015625f;
        break;
    case 2:
        D->m_17c *= 0.00020833334f;
        break;
    case 0:
        D->m_17c *= 0.0003125f;
        break;
    default:
        D->m_17c *= 0.00015625f;
        break;
    }
    if (CarAt<char>(D, 0x46))
        D->m_17c *= 1.5f;
    const CMatrix *om = (const CMatrix *)D->m_owner;
    CMatrix inv;
    inv.row[0].v = om->row[0].v;
    inv.row[1].v = om->row[1].v;
    inv.row[2].v = om->row[2].v;
    inv.row[3].v = om->row[3].v;
    NormaliseLook(&inv);
    D->m_140 = TransformPoint(inv, *at);
    *(CVec4 *)D->m_150 = TransformDirection(inv, d);
    for (int i = 0; i < CarAt<signed char>(D->m_owner->m_40, 0xC); i++)
        D->m_160[i] = D->m_pose->m_f90[i];
    if (D->m_17c > 5.0f)
        D->Func_12C670(D->m_17c);
    CVec4 *hd = (CVec4 *)D->m_150;
    if (D->Func_12E450()) {
        CarAt<float>(D, 0x17C) = CarAt<float>(D, 0x24) * D->m_17c;
    } else {
        float mag17c = D->m_17c;
        hd->v = _mm_mul_ps(hd->v, _mm_load1_ps(&mag17c));
        if (CarAt<char>(D, 0x46))       // a push per arm (0x124776 / 0x12477D)
            *hd *= g_debrisScaleB;
        else
            *hd *= g_debrisScaleA;
        if (1.52587890625e-05f > D->m_17c)      // esc630: 1/65536 (0x384208 = 0x37800000, read at 0x124787); was 0.01f
            return;
        if (IsNearZero(*hd))
            return;
        hd->Normalise();
        if (CarAt<int>(D->m_model, 0xAC0)) {
            ((CPartFx *)D)->NearestParts(&D->m_140, (char *)&D->m_184, (char *)&D->m_185, &D->m_178);
            D->Func_12F8E0(D->m_184);
            D->Func_12F8E0(D->m_185);
        }
    }
    if (CarAt<float>(D, 0x24) <= 1.0f)
        CarAt<float>(D, 0x24) = 3.0f;
    D->m_17c *= 0.0125f;
    D->m_17c = ClampF(D->m_17c, 0.0f, 1.0f);
    D->m_180 = D->m_17c;
    if (!one2) {
        float lim = g_frameTime * 20.0f;
        if (D->m_17c > lim) {
            AddHit(D->m_150, D, &D->m_140, D->m_17c - lim);
            D->m_17c = lim;
        }
    }
    D->Func_12E4D0();
}
__forceinline void CVehicle::SuspensionStep(float dt)
{
    char *c = (char *)this;
// i7v: the wheel record (its contact normal at +0x840) is indexed at every use, no walked pointer (372 -> 357)
#define N ((char *)&((CWheelBlock *)((char *)this + 0x840))[w])
#define y0 (*(float *)(N + 0x40))
#define y1 (*(float *)(N + 0x44))
#define pos (*(CVec4 *)(N - 0x20))
    int w;                              // m12v: one counter for all three wheel loops (one stack slot in the game)
    int hits = 0;
    CVec4 sumN;
    sumN.x = 0.0f;
    sumN.y = 0.0f;
    sumN.z = 0.0f;
    int pen = 0;
    CVec4 zAxis;                        // the state-2 wheel tilt axis
    zAxis.x = 0.0f;
    zAxis.y = 0.0f;
    zAxis.z = 1.0f;
    CVec4 imp[6];                       // one per wheel, up to six (see Func_1239C0)
    CVec4 lp;                           // the wheel mount, lifted to the spring's top (both loops)
    CMatrix t;                          // the wheel model's scale (last loop)
    if (m_numWheels <= 0)
        return;
    const CVec4 *up = (m_matrix ? m_matrix : 0)->row + 1;   // the fold takes a scratch register (EAX / ECX / EDX rotation)
    for (w = 0; w < m_numWheels; w++) {
        CVec4 &nrm = *(CVec4 *)N;
        N[0x92] = 0;
        N[0x94] = 0;
        if (CarAt<char *>(this, 0xCC4)[0x4AC + w] == 3)
            continue;
        float rest = *(float *)(N + 0x54);
        float k, travel, damp;
        if (w < 2) {
            k = CarAt<float>(this, 0xCA8);
            travel = CarAt<float>(this, 0xCAC);
            damp = CarAt<float>(this, 0xCA4);
        } else {
            travel = CarAt<float>(this, 0xCBC);
            k = CarAt<float>(this, 0xCB8);
            damp = CarAt<float>(this, 0xCB4);
        }
        if (N[0x93]) {
            int doImp = 0;
            N[0x92] = 0;
            if (y1 - y0 > 0.12f)
                N[0x92] = 1;
            float comp = rest - y1;
            if (travel * 0.25f > comp) {
                float p = travel * 0.25f - comp;
                comp = travel * 0.25f;
                y1 = rest - travel * 0.25f;
                if (CarAt<float>(this, 0xBC) > 1.0f || !CarAt<char>(this, 0x210))
                    doImp = 1;
                if (p > 0.001f) {
                    lp = nrm * p;       // the game stores the product in lp's slot (0x1241D4)
                    sumN = Vec4Add(sumN, lp);
                    pen++;
                }
            } else if (CarAt<char>(this, 0x210) && comp > travel * 0.75f) {
                comp = travel * 0.75f;
            }
            float x = comp - travel;
            float dy = y1 - y0;
            float vel;
            if (g_graphicsManager.m_pal50)
                vel = dy / (dt * 1.2f);
            else
                vel = dy / dt;
            y0 = y1;
            float ycur = y0;
            {
                lp.v = CarAt<CMatrix *>(this, 0xCC8 + w * 4)->row[3].v;
                lp.y = ycur;
                pos = TransformPoint(*m_matrix, lp);
            }
            float F = (0.0f - x * k) + vel * damp;
            CVec4 f = nrm * F;
            if (CarAt<char>(this, 0x210)) {
                // 0x1242E5: a wreck's spring gives way when deeply compressed: above half of the usable travel
                // (0.75 * travel) the force is scaled by (1 - t) * 2 (mvploop88).
                float t = comp / (travel * 0.75f);
                if (t > 0.5f)
                    f *= (1.0f - t) * 2.0f;
            }
            CarAt<CVec4>(this, 0xF0) = Vec4Add(CarAt<CVec4>(this, 0xF0), f);
            CVec4 tq;
            ((CCarEntity *)this)->TorqueAt(tq, pos, f);
            CarAt<CVec4>(this, 0x100) = Vec4Add(CarAt<CVec4>(this, 0x100), tq);
            N[0x94] = 0;
            if (doImp) {
                CVec4 v;
                v.v = ((CPlayerCar *)this)->VelocityAt(&pos).v;
                // esc490 behaviour fix: the impulse normal is the car's up row (ECX = [esp+0xa4] = m_matrix + 0x10
                // at 0x1243AD), not the wheel's contact normal.
                float j = Func_106720((CImpulseBody *)this, up, &pos, &v, 0.0f, &imp[w]);
                if (j > 0.0f) {
                    N[0x94] = 1;
                    hits++;
                    // 0x1243DB: a crashed car's hard landing on a front wheel damages the parts (esc490: was left out).
                    if (CarAt<char>(this, 0x210) && CarAt<char>(this, 0x215) == 1 && w < 2 && j > 2000.0f) {
                        unsigned __int64 id = *(unsigned __int64 *)(CarAt<char *>(this, 0x13F4) + 0x1970);
                        SpawnDebrisPieceInl(CarAt<SPartPoseDyn *>(this, 0xCC4), 0, (CPartDyn *)(CarAt<char *>(this, 0xCC4) + 0x300), this,
                                            CarAt<SPartOwner *>(this, 0xCC0), id, 2, 2, &pos, &nrm, j * 0.5f, false);
                    }
                }
            }
            // 0x1248EA: the wreck's tyre friction (mvploop88). A crashed car (+0x210) whose wheels are not all gone
            // (+0x116B clear) and that is moving faster than 0.1 gets, per wheel on the ground, an impulse against its
            // direction of travel at the wheel's contact point (+0x830): -0.75 * mass * wheels * (|lateral| + 1),
            // halved for a car not driven (+0x215 not 1..3) unless the damage block's +0x101B is set.
            char st2 = CarAt<char>(this, 0x215);
            bool drv = st2 == 1 || st2 == 2 || st2 == 3;
            if (CarAt<char>(this, 0x210) && !CarAt<char>(this, 0x116B)) {
                *(int *)(N + 0x58) = 5;
                if (CarAt<float>(this, 0xBC) > 0.1f) {
                    CVec4 *cp = (CVec4 *)(N - 0x10);
                    CVec4 dirv;
                    dirv.v = ((CPlayerCar *)this)->VelocityAt(cp).v;
                    dirv.Normalise();
                    float lat = dirv.Dot(m_matrix->row[0]);
                    // float literals in double arithmetic: fadd/fmul dword (0x1249AB, 0x1249C2)
                    float s = (float)((fabs(lat) + 1.0f) * CarAt<float>(this, 0x1F0) * (int)m_numWheels * -0.75f);
                    dirv *= s;
                    if (!drv && !CarAt<char>(CarAt<char *>(this, 0xCC4), 0x101B))
                        dirv *= 0.5f;
                    ((CCarEntity *)this)->ApplyImpulse(dirv, *cp);
                }
            }
        } else {
            float maxd = travel * 0.75f;
            y0 = rest - maxd;
            float fr = ClampF(1.0f - travel / (rest - y0), 0.0f, 1.0f);
            float lo = travel * 0.25f;
            y0 = y0 - fr * k * dt * dt * dt;
            float d = rest - y0;
            if (lo > d)
                y0 = rest - lo;
            else if (d > travel * 0.75f)
                y0 = rest - travel * 0.75f;     // (written out: the game computes the difference again, 0x124A8B)
            lp.v = CarAt<CMatrix *>(this, 0xCC8 + w * 4)->row[3].v;
            lp.y = y0;
            pos = TransformPoint(*m_matrix, lp);
        }
    }
    if (pen > 0)
        CarAt<CVec4>(this, 0x130) = Vec4Add(CarAt<CVec4>(this, 0x130), sumN * (1.0f / (float)pen));
    if (hits > 0) {
        CVec4 upr;
        upr.v = m_matrix->row[1].v;
        float d = CarAt<CVec4>(this, 0x110).Dot(upr);
        upr *= d;
        CarAt<CVec4>(this, 0x110) -= upr;
        for (w = 0; w < 4; w++) {
            CVec4 &force = imp[w];          // m43x: named first, the game steps this pointer first (0x124C18)
            char *W = c + 0x820 + w * 0xC0;
            if (W[0xB4]) {
                force *= 1.0f / (float)hits;
                ((CCarEntity *)this)->ApplyForce(force, *(CVec4 *)W);
            }
        }
    }
    float s = SteerSin(CarAt<float>(this, 0x1164) * -0.017453292f);
    float cs = Sqrt(MaxF(0.0f, 1.0f - s * s));
    for (w = 0; w < m_numWheels; w++) {
        // h18v: indexed from the car at every use, no wheel pointer local (494 -> 465)
#define pf (&((CWheelSpin *)(c + 0x878))[w])
        if (CarAt<char *>(this, 0xCC4)[0x4AC + w] == 3)
            continue;
        char st = CarAt<char>(this, 0x215);
        bool driven = st == 1 || st == 2 || st == 3;
        if (CarAt<char>(this, 0x210) || !driven) {
            pf->rate *= 0.99f;
            if (pf->locked)
                pf->rate *= 0.8f;
        }
        pf->angle += dt * pf->rate;
        float a = pf->angle;
        if (a > 628.31854f)
            pf->angle = a - 628.31854f;
        else if (-628.31854f > a)
            pf->angle = a + 628.31854f;
        float r = pf->angle;
        r = r - (float)(int)(r * 0.15915494f) * 6.2831855f;
        if (r > 3.1415927f)
            r -= 6.2831855f;
        float sa = WheelSinPoly(r);
        float ca = MaxF(0.0f, 1.0f - sa * sa);
        ca = Sqrt(ca);
        if (fabs(r) > 1.5707964f)
            ca *= -1.0f;
        float sy = s, cy = 1.0f;
        if (w < 2)
            cy = cs;
        else
            sy = 0.0f;
        CMatrix *wm = CarAt<CMatrix *>(this, 0xCC8 + w * 4);
        CVec4 sc;
        if (w & 1) {                    // m43y: each arm sets the whole vector (the right wheels mirrored); VC joins the equal beginnings
            sc.x = pf->scaleX;
            sc.y = pf->scaleY;
            sc.z = 0.0f - pf->scaleY;
        } else {
            sc.x = pf->scaleX;
            sc.y = pf->scaleY;
            sc.z = pf->scaleY;
        }
        CVec4 *r0 = &wm->row[0];        // i3v: through row pointers the stores keep the source order, as in the game
        CVec4 *r1 = &wm->row[1];
        CVec4 *r2 = &wm->row[2];
        r0->x = cy;
        r0->y = 0.0f;
        r0->z = sy;
        r1->x = 0.0f - sy * sa;
        r1->y = ca;
        r1->z = cy * sa;
        r2->x = 0.0f - sy * ca;
        r2->y = 0.0f - sa;
        r2->z = cy * ca;
        CarAt<int>(wm, 0x34) = pf->hub;
        // 0x124F53 (esc490: was left out): a state-2 wheel is tilted 20 degrees about z.
        if (CarAt<char *>(this, 0xCC4)[0x4AC + w] == 2) {
            CMatrix rot;
            rot = CMatrix::Rotation(zAxis, 20.0f);
            *wm = rot * *wm;
        }
        t.row[0].v = g_vecX.v;
        t.row[1].v = g_vecY.v;
        t.row[2].v = g_vecZ.v;
        t.row[3].v = g_vecOrigin.v;
        t.row[0].x = sc.x;
        t.row[1].y = sc.y;
        t.row[2].z = sc.z;
        CMatrix scaled = t * *wm;
        *wm = scaled;
        CarAt<int>(CarAt<char *>(this, 0xCC4), 0x4E8 + w * 4) = *(int *)&pf->rate;
    }
#undef pf
#undef N
#undef y0
#undef y1
#undef pos
}
#include "gamemodes/carparts.h"
#include "vehicle/crashprops.h"
#include "audio/trackaudio.h"
#include "vehicle/crashprops.h"

// FUNCTION: 0x00119f40
void ResetRumbleSlot(CRumbleSlot *s)
{
    s->m_215 = 0;
    s->m_204 = 0;
    s->m_200 = &g_rumbleHead;
    g_rumbleHead.m_0 = 0;
    g_rumbleHead.m_4 = g_rumblePoolA;
    g_rumbleHead.m_8 = g_rumblePoolB;
    Func_109270(s);
    s->m_220 = 0;
    s->m_215 = 6;
    s->m_224 = -1.0f;
    CRumbleBufA *a = &s->m_230;
    memset(a, 0, sizeof(CRumbleBufA));
    memset(s->m_560, 0, sizeof(s->m_560));
    CRumbleBufB *b = &s->m_570;
    memset(b, 0, sizeof(CRumbleBufB));
    b->m_4 = (char *)b + 0x40;
    b->m_0 = (char *)b + 0x1C;
    b->m_8 = (char *)b + 0x100;
    b->m_c = (char *)b + 0x180;
    b->m_10 = (char *)b + 0x1A4;
    a->m_head = 0;
    a->m_lo = (char *)a + 0x10;
    a->m_hi = (char *)a + 0x310;
    s->m_230.m_head = -1;
    s->m_200 = a;
}

// FUNCTION: 0x0011a020 ?Init@CCrashObj@@QAE_NPBUCMatrix@@PBMPAI@Z
// esc125: each random velocity component is assigned scaled and then offset in its own statement
// (`vel.x = r * scale; vel.x -= 0.5f;`): the one-expression form scheduled the x87 fsub/fmul 0.5 one
// integer op too early (21 -> MATCH). Also esc44's MakeBox wrapper and the reloaded m_200 buffer init.
bool CCrashObj::Init(const CMatrix *model, const float *vec, unsigned *cue)
{
    CCrashObjView *o = (CCrashObjView *)this;
    Func_109270((CRumbleSlot *)this);
    CMatrix m;
    m.row[0] = model->row[0];
    m.row[1] = model->row[1];
    m.row[2] = model->row[2];
    m.row[3] = model->row[3];
    o->m_220 = cue;
    o->m_204 = (CMatrix *)model;
    SetCarMatrix((CVtCar *)this, model);
    ((CMatrix *)model)->row[0].w = m.row[0].w;
    ((CMatrix *)model)->row[1].w = m.row[1].w;
    ((CMatrix *)model)->row[2].w = m.row[2].w;
    ((CMatrix *)model)->row[3].w = m.row[3].w;
    CRumbleBufB *b = &o->m_570;
    o->m_208 = b;
    const CVec4 *v = (const CVec4 *)vec;
    o->m_1d0 = v[0];
    o->m_1e0 = v[1];
    o->m_1cc = v[0].Length();
    b->m_4 = (char *)b + 0x40;
    b->m_0 = (char *)b + 0x1C;
    b->m_8 = (char *)b + 0x100;
    b->m_c = (char *)b + 0x180;
    b->m_10 = (char *)b + 0x1A4;
    o->pad20c = 1;
    CrashMakeBox((CHull *)b, v);
    o->m_1f0 = MaxF((o->m_1d0.x - o->m_1e0.x) * (o->m_1d0.z - o->m_1e0.z) * krPropMassPerArea, 100.0f);
    ((CVehicle *)this)->Func_109BB0();
    o->m_224 = g_worldTime + krPropLifeTime;
    CRumbleBufA *a = &o->m_230;
    a->m_head = -1;
    o->m_200 = a;
    CRumbleBufA *p = o->m_200;
    p->m_head = 0;
    p->m_lo = (char *)p + 0x10;
    p->m_hi = (char *)p + 0x310;
    CRandom &rng = *(CRandom *)g_64ACE8;
    CVec4 vel;
    vel.x = (float)(unsigned)rng.Int() * g_breakerRandScale;
    vel.x -= 0.5f;
    vel.y = (float)(unsigned)rng.Int() * g_breakerRandScale;
    vel.y *= 0.5f;
    vel.z = (float)(unsigned)rng.Int() * g_breakerRandScale;
    vel.z -= 0.5f;
    float t = ((float)(unsigned)rng.Int() * g_breakerRandScale + 1.0f) * krPropMaxSpin;
    vel *= t;
    ((CVehicle *)this)->SetVelocity(vel);
    float top = o->m_1d0.y;
    o->m_1f4 = top - (top - o->m_1e0.y) * 0.5f;
    return true;
}

// FUNCTION: 0x0011a330
void CVehicle::Func_11A330(int a)
{
    CDragView *c = (CDragView *)this;
    if (c->m_216 == -1)
        return;
    CMatrix *m = c->m_matrix;
    CMatrix saved;
    saved = *m;
    float drag = c->m_BC * c->m_BC * -1.0f;
    c->m_impulse += c->m_C0 * drag;
    float spin = c->m_D0.Length() * -2.0f;
    c->m_angImpulse += c->m_D0 * spin;
    ((CVehicleBaseView *)this)->CVehicleBaseView::Func_109560(*(float *)&a);     // the base's slot 0 (esc681)
    m->row[0].w = saved.row[0].w;
    m->row[1].w = saved.row[1].w;
    m->row[2].w = saved.row[2].w;
    m->row[3].w = saved.row[3].w;
}

// FUNCTION: 0x0011a470
void CVehicle::ClearTarget()
{
    m_220 = 0;
    m_224 = -1.0f;
}

// ---- p227_veh: 0x11A490 (slot 4), 0x11A8F0 (SetInput helper) and 0x11C490 (multi-step update) ----

// FUNCTION: 0x0011a490 ?Func_11A490@CVehicle@@
// esc657: MATCH with the matrix pointer as the local of the section-lookup arm and `&m->row[3]` written at both
// calls (a pointer local with two uses stays a temp in EAX and the CSE'd `lea edi,[eax+0x30]` is computed first;
// a `p = &m_matrix->row[3]` local coalesced the load with p: `mov edi,[..]; add edi,0x30` after the m_217 load).
// History (esc259: 184 -> 10: ddc's branch order (`head == -1` gather arm first, section lookup in the else), the new radius computed before `old` is read (the game loads +0x1CC twice), and the driver pins CVtCar::Func_109EA0 so its call keeps this=ECX; left: `p = &m_matrix->row[3]` is computed after the m_217 load (game: lea edi,[eax+0x30] first), tried p uninitialised/row + 3/stream local/inner q local: all 10; esc280: CMatrix *m local, char idx after p, stream pointer local after p, char sec result, byte-offset p: all 10; p initialised at the top (68); earlier: ESI/EDI roles swapped: the game keeps the saved list in ESI and the section-lookup position in EDI (lea edi,[eax+0x30]), ours the reverse, and it hoists the row-3 add into a callee-saved register instead of reloading m_204 per block; tried: int section, saved at top vs lazy, p declared early, p=0 init, inline &row[3] x2)
// Keeps the contact triangles around the car: while the car stays inside the anchor radius they are kept,
// otherwise the anchor moves to the car and the triangles are gathered again (into the scratch list at
// 0x5A3AA0, the saved list receives a copy when it fits).
void CVehicle::Func_11A490()
{
    int section = m_216;
    CContactList *saved = CarAt<CContactList *>(this, 0x200);
    int &head = CarAt<int>(this, 0x230);
    CVec4 &anchor = CarAt<CVec4>(this, 0x560);
    float &radius = CarAt<float>(this, 0x1CC);
    if (head != -1) {
        CVec4 pos = m_matrix->row[3];
        float dist = Vec4Sub(anchor, pos).Length();
        if (radius + dist > anchor.w)
            CarAt<int>(this, 0x230) = -1;
    }
    if (CarAt<int>(this, 0x230) == -1) {
        CVec4 pos = m_matrix->row[3];
        anchor.x = pos.x;
        anchor.y = pos.y;
        anchor.z = pos.z;
        float nw = radius + g_rumbleAnchorPad;
        float old = CarAt<float>(this, 0x1CC);
        radius = anchor.w = nw;
        CarAt<CContactList *>(this, 0x200) = (CContactList *)&g_rumbleHead;
        g_rumbleHead.m_0 = 0;
        g_rumbleHead.m_4 = g_rumblePoolA;
        g_rumbleHead.m_8 = g_rumblePoolB;
        ((CVtCar *)this)->CollectSurfaces();
        int n = CarAt<CContactList *>(this, 0x200)->count;
        if (n <= 12) {
            saved->count = n;
            memcpy(saved->tris, CarAt<CContactList *>(this, 0x200)->tris, n * 64);
            memcpy(saved->ids, CarAt<CContactList *>(this, 0x200)->ids, saved->count * 2);
        }
        radius = old;
    } else {
        const CMatrix *m = m_matrix;    // esc657: the matrix pointer is the local, `&m->row[3]` written twice
        m_216 = WorldSectionAt(&g_worldStreams[m_217], &m->row[3]);
        if ((void *)g_session == (void *)&g_game.crashSetup2P && m_216 == -1) {
            m_217 = 1 - m_217;
            m_216 = WorldSectionAt(&g_worldStreams[m_217], &m->row[3]);
        }
    }
    if (section == -1) {
        if (m_216 == -1)
            return;
        CarAt<CVec4>(this, 0xF0) = CVec4(_mm_setzero_ps());
        CarAt<CVec4>(this, 0x100) = CVec4(_mm_setzero_ps());
        CarAt<CVec4>(this, 0x110) = CVec4(_mm_setzero_ps());
        CarAt<CVec4>(this, 0x120) = CVec4(_mm_setzero_ps());
        CarAt<CVec4>(this, 0x130) = CVec4(_mm_setzero_ps());
    }
    if (m_216 != -1)
        ((CVehicleBaseView *)this)->CVehicleBaseView::Func_109EA0();     // the base's slot 4 (esc681)
}

#pragma inline_depth(0)
// FUNCTION: 0x0011a720
CMatrix LookAt(const CVec4 &fwd, const CVec4 &up)
{
    CMatrix m;
    m.row[1].v = fwd.v;
    m.row[2].v = up.v;
    CROSS(m.row[0].v, m.row[1].v, m.row[2].v);
    m.row[0].Normalise();
    CROSS(m.row[2].v, m.row[0].v, m.row[1].v);
    return m;
}
#pragma inline_depth()
