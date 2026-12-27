// The player's car: the per-frame update (controls, tyres, body contact, landing, stuck and wreck checks) and the
// collision response against other cars and the world.
// All code reads this file's copy of the shared 0.35 (0x0039B2B0), so other files refer to it by this name.
#define krFadeLevel g_k39B2B0
extern const float g_k39B2B0;
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"

const float krGroundProbeY    = -20.0f;
const float krTowPull         = 10.0f;
const float krMaxDownforce    = 100.0f;
const float krDownforcePerMph = 0.1f;
const float krSpinDampHigh    = -1.5f;
const float krSpinDampMedium  = -1.2f;
const float krSpinDampLow     = -0.9f;
const float krSteepSlopeY     = -0.7f;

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
#include "core/rdataconst.h"
#include "net/netsession_min.h"
#include "vehicle/vehiclesim.h"
#include "cg1/intersection.h"
#include "vehicle/collisionhull.h"
#include "vehicle/vtcar.h"
#include "core/maths.h"
#include "gamemodes/offlinemodes.h"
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
#include "traffic/carbody.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
const float krSlipAngle         = 0.4f;                                 // the slip curve's peak, in radians, with its sine and cosine
const float krSlipAngleOther    = -0.4f;
const float krSlipSin           = 0.38941833f;
const float krSlipSinOther      = -0.38941833f;
const float krSlipCos           = 0.921061f;
const float krStuckThrottle     = 0.1f;
const float krFlipImpactHigh    = 27.5f;
const float krFlipImpactLow     = 10.0f;
const float krFlipHeadOn        = 0.707f;
const float krFlipGlancing      = 0.303f;
const float krLaunchPull        = 8.0f;
const float krRestartDelay      = 3.0f;
const float krFullPedal         = 1.0f;
const float krHalfPedal         = 0.5f;
const float krLaunchPullSpecial = 4.0f;
const float krSinkRate          = -5.0f;
const float krFullShare         = 1.0f;
const float krSteerShareA       = 0.6f;
const float krSteerShareB       = 0.6f;
const float krSteerShareC       = 0.8f;
const float krMaxTyreLoad       = 2000.0f;
const float krWreckDelay        = 0.6f;
const float krHalfShare         = 0.5f;
const float krKerbJoltSize      = 0.2f;
const float krFollowSlack       = 9.0f;
const float krWheelTravel       = 2.0f;
const float krSpeedSlack        = 2.0f;
const float krStraightLine      = 0.99f;

const float krTyreCurveNorm = 1.0f / (2.0f * krSlipSin - 2.0f * krSlipAngle * krSlipCos); // 0x005A8054 23.8164 1 / (2 sin 0.4 - 0.8 cos 0.4)
extern const float krLeadMinSpeed = 55.0f * krMphToMps;                 // 0x005A8070 24.5872 55 mph

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// Where the code below has one of these values as a number, it must stay a number: the name changes the order of the instructions.
inline float UnplacedConstants375(float r) { return r * krGroundProbeY + r * krMaxDownforce + r * krSpinDampMedium + r * krSlipAngleOther + r * krSlipSinOther + r * krStuckThrottle + r * krFlipImpactHigh + r * krFlipImpactLow + r * krFlipHeadOn + r * krFlipGlancing + r * krFullPedal + r * krSinkRate + r * krFullShare + r * krSteerShareB + r * krMaxTyreLoad + r * krWreckDelay + r * krHalfShare + r * krKerbJoltSize; }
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

#define CPlayerCar CPlayerCarRaceView     // hud/racestate.h declares its own CPlayerCar (clashes with vehicle/playercar.h)
#undef CPlayerCar

// Raw field access for the parts of the player car that vehiclesim.h doesn't name yet.
template <class T> static inline T &CarAt(void *base, int offset) { return *(T *)((char *)base + offset); }

struct CImpulseBody;
// Impulse at a contact point (normal n, velocity vel, restitution e): the vector goes to `out`, its size is returned.
float __stdcall ContactImpulse(CImpulseBody *car, const CVec4 *n, const CVec4 *point, const CVec4 *vel, float e, CVec4 *out);

#include "core/vec4init.h"
extern CVec4F g_gravity4;                                   // 0x0040A8A0 (0, -20, 0, 0), .data
// 0x00107950 (src/traffic/carbody.cpp). Used only for +0x20C == 1 while the debug flag g_app.debug.b12 (0x4A52B2) is set.
bool BoxContactTriangles(void *box, CMatrix *m, void *prev, void *list, CVec4 *point, CVec4 *normal, void *surf,
                         CVec4 *a, CVec4 *b, CVec4 *push);
// ResetDebugDisplay 0x116080 sets that flag at boot.
// The two limits 0x109EA0 reads are vtcar.cpp's constants (start-up functions 0x2B92A0, 0x2B9280).
extern const float krSkidMinSq;                          // 1200 squared
extern const float krRestSpin2;                          // 0.3 squared
float g_rumbleAnchorPad = 0.5f;                          // 0x003EBF5C
int g_3EBF60 = -1;                                       // 0x003EBF60




// FUNCTION: 0x00109ea0 ?CollideWithWorld@CVehicleBaseView@@
// Body contact of a car against its gathered triangle list (+0x200). SetupPairFromBody (0x10AAD0) gives the hit flag
// (+0x212), contact point (+0x160), normal (+0x170), surface (+0x190) and the push-out, which is added to +0x130.
// A hit applies the restitution impulse (e = +0x1F8), then friction: the tangential velocity (plus gravity for a car
// that is not driven, +0x215 not 1..3) times mass * -0.6 as an impulse when large enough, else plain damping by state.
// Last come spin damping and the at-rest test (+0x20E) for a slow car that lies flat on one of its faces.
//
// Must stay: `driven` as one expression, `v` as the one work vector, the first spin damping and the speed +0xBC through
// the object rather than through `w` / `vel`, and +0x212 / +0x214 / +0x190 written through pointers.
void CVehicleBaseView::CollideWithWorld()
{
    ((CB3CollidingBody *)this)->BodyContactStep();
}
__forceinline void CB3CollidingBody::BodyContactStep()
{
    char *c = (char *)this;
    CarAt<char>(c, 0x213) = 0;
    if (CarAt<int *>(c, 0x200)[0] == 0) {
        CarAt<char>(c, 0x212) = 0;
        CarAt<int>(c, 0x198) = 0;
        CarAt<float>(c, 0x194) = 0.0f;
        return;
    }
    // Kept as one record: as two locals they get other places on the stack.
    struct {
        CVec4                      push;
        __declspec(align(16)) char pair[0x140];     // the used part of the 0x210-byte CCollisionPair
    } contact;
    if (CarAt<char>(c, 0x20C) == 1 && g_app.debug.b12) {
        CarAt<char>(c, 0x212) = BoxContactTriangles(c + 0x1D0, CarAt<CMatrix *>(c, 0x204), c + 0x70,
                                                    CarAt<void *>(c, 0x200), &CarAt<CVec4>(c, 0x160),
                                                    &CarAt<CVec4>(c, 0x170), c + 0x190, &CarAt<CVec4>(c, 0x1A0),
                                                    &CarAt<CVec4>(c, 0x1B0), &contact.push);
    } else {
        char *buf = contact.pair;
        char *hit = &CarAt<char>(c, 0x212);
        *hit = SetupPairFromBody((CCollisionPair *)buf, (CCollisionBody *)c);
        CarAt<CVec4>(c, 0x140).v = CarAt<CVec4>(buf, 0x100).v;
        char *b214 = &CarAt<char>(c, 0x214);
        *b214 = CarAt<char>(buf, 0x111);
        CarAt<CVec4>(c, 0x160).v = CarAt<CVec4>(buf, 0xB0).v;
        CarAt<CVec4>(c, 0x170) = CarAt<CVec4>(buf, 0xC0);
        short *s190 = &CarAt<short>(c, 0x190);
        *s190 = CarAt<short>(buf, 0xE0);
        CarAt<CVec4>(c, 0x1A0).v = CarAt<CVec4>(buf, 0x120).v;
        CarAt<CVec4>(c, 0x1B0).v = CarAt<CVec4>(buf, 0x130).v;
        contact.push.v = CarAt<CVec4>(buf, 0xD0).v;
    }
    if (!CarAt<char>(c, 0x212)) {
        CarAt<int>(c, 0x198) = 0;
        CarAt<float>(c, 0x194) = 0.0f;
        return;
    }
    const CVec4 &point = CarAt<CVec4>(c, 0x160);
    const CVec4 &n = CarAt<CVec4>(c, 0x170);
    CVec4 v;
    v.v = ((CPlayerCar *)c)->VelocityAt(&point).v;
    CVec4 imp;
    float j = ContactImpulse((CImpulseBody *)c, &n, &point, &v, CarAt<float>(c, 0x1F8), &imp);
    if (j > 0.0f) {
        ((CCarEntity *)c)->ApplyForce(imp, point);
        CarAt<float>(c, 0x194) = j;
        CarAt<char>(c, 0x213) = 1;
    } else {
        CarAt<float>(c, 0x194) = 0.0f;
    }
    bool driven = CarAt<char>(c, 0x215) == 1 || CarAt<char>(c, 0x215) == 2 || CarAt<char>(c, 0x215) == 3;
    if (!driven)
        v = Vec4Add(v, g_gravity4);
    float d = v.Dot(n);
    v = Vec4Sub(v, n * d) * CarAt<float>(c, 0x1F0) * -0.6f;
    CVec4 &vel = CarAt<CVec4>(c, 0xB0);
    if (driven) {
        if (LengthSq(v) > 1.0f) {
            ((CCarEntity *)c)->ApplyImpulse(v, point);
        } else {
            float k = 0.95f;
            v = vel * k;
            vel.x = v.x; vel.y = v.y; vel.z = v.z;
            CarAt<float>(c, 0xBC) *= k;
        }
    } else if (LengthSq(v) > krSkidMinSq) {
        ((CCarEntity *)c)->ApplyImpulse(v, point);
    } else {
        float k;
        if (CarAt<char>(c, 0x215) == 6)
            k = 0.7f;
        else if (CarAt<char>(c, 0x215) == 7)
            k = CarAt<char>(c, 0x2BA) == 2 ? 0.6f : 0.9f;
        else
            k = 0.875f;
        v = vel * k;
        vel.x = v.x; vel.y = v.y; vel.z = v.z;
        CarAt<float>(c, 0xBC) *= k;
    }
    CVec4 &w = CarAt<CVec4>(c, 0xE0);
    CarAt<CVec4>(c, 0xE0) *= krStraightLine;
    if (CarAt<char>(c, 0x215) == 6 || CarAt<char>(c, 0x215) == 7) {
        float k = 0.95f;
        w.v = (w * k).v;
        v = vel * k;
        vel.x = v.x; vel.y = v.y; vel.z = v.z;
    }
    if (1.0f > vel.w) {
        if (Abs(n.Dot(CarAt<CMatrix *>(c, 0x204)->row[1])) > 0.99f
            || Abs(n.Dot(CarAt<CMatrix *>(c, 0x204)->row[2])) > 0.99f
            || Abs(n.Dot(CarAt<CMatrix *>(c, 0x204)->row[0])) > 0.99f) {
            w *= 0.5f;
            if (0.3f > vel.w) {
                if (krRestSpin2 > LengthSq(CarAt<CVec4>(c, 0xD0)))
                    CarAt<char>(c, 0x20E) = 1;
            }
        }
    }
    if (1.0f > vel.w)
        w *= 0.9f;
    CarAt<CVec4>(c, 0x180).v = contact.push.v;
    CarAt<CVec4>(c, 0x130) += contact.push;
    CarAt<int>(c, 0x198) = 1;
}

// Componentwise |a|. HAND-ASM: Criterion wrote this in inline asm; see AbsVec in net/networkplayer.cpp.
static __forceinline CVec4 AbsOfQ(const CVec4 &a)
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

// The racer a player car points at (+0x1580): the pad list and the "controls locked" flag.
struct CCtlRacerView
{
    char    pad0000[0x19BC];
    signed char m_slot;                 // +0x19BC racer slot (the AddAward argument)
    char    pad19BD[0x2470 - 0x19BD];
    CPad  **m_pads;                     // +0x2470
    char    pad2474[0x27D0 - 0x2474];
    int     m_playerIndex;                     // +0x27D0 player index
    char    pad27D4[0x27D8 - 0x27D4];
    char    m_aiControlled;                     // +0x27D8
};

// A player car as the control update reads it (the full class is in vehicle/playercar.h).
class CCtlCarView
{
public:
    virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual void V5(); virtual void V6(); virtual void V7();
    virtual void V8(int arg);           // +0x20
    char            pad04[0xB0 - 0x04];
    struct { float x, y, z, w; } m_B0;  // +0xB0 (w = speed; plain floats: an aligned CVec4 here moves the whole view by 0x10)
    struct { float x, y, z, w; } m_C0;  // +0xC0 velocity direction (CDragView::m_direction)
    char            padD0[0x204 - 0xD0];
    CMatrix        *m_matrix;           // +0x204
    char            pad208[0x13FC - 0x208];
    CCarControls    m_controls;         // +0x13FC
    char            pad141C[0x1530 - 0x141C];
    float           m_boost;            // +0x1530
    char            pad1534[0x1540 - 0x1534];
    char            m_1540;             // +0x1540
    char            pad1541[0x1580 - 0x1541];
    CCtlRacerView *m_racer;          // +0x1580
    char            pad1584[0x3A74 - 0x1584];
    float           m_lastBoost;        // +0x3A74
    float           aftertouchRoll;             // +0x3A78
    char            pad3A7C[0x4AC3 - 0x3A7C];
    char            m_4AC3;             // +0x4AC3
    char            pad4AC4;
    char            m_4AC5;             // +0x4AC5
    char            crashbreakerReady;             // +0x4AC6
    char            slowMotion;             // +0x4AC7
};

// Members of the game's big objects. Must be reached through the object: as globals of their own they change the code of 0x11D460.
#define g_onlineStage IN_OBJECT(g_netSession, 0x30dd9, bool *)    // 0x005A3759 (app/racetask.h)
#define g_modeA IN_OBJECT(g_game, 0x2de5c, char (*)[])          // 0x004D4FFC (app/racetask.h)
#define g_modeB IN_OBJECT(g_game, 0x2ded0, char (*)[])          // 0x004D5070 (app/racetask.h)

// FUNCTION: 0x0011a7b0
// Must stay `extern inline`: it changes the code of the callers.
extern inline void CListCursor::Next()
{
    if (m_index >= 0 && m_index < m_count) {
        m_index++;
        m_shifting = 1;
        m_shiftTime = g_k39B2B0;
    }
}

// FUNCTION: 0x0011a7e0
extern inline void CListCursor::Prev()
{
    if (m_index >= 2) {
        m_index--;
        m_shifting = 1;
        m_shiftTime = g_k39B2B0;
    }
}

// FUNCTION: 0x0011a8b0
void CTuningBank::Release(CVehicleTuning *tuning)
{
    for (int i = 0; i < 6; i++) {
        if (m_slots[i] == tuning) {
            m_slots[i]->Unregister();
            m_slots[i] = 0;
            return;
        }
    }
}

struct SGroundHit                       // QueryB result, 0x70 bytes (the rest is unnamed)
{
    CVec4 pos;
    CVec4 normal;
    char  rest[0x50];
};

struct CCarResetView
{
    char    pad000[0xC0];
    CVec4   m_c0;                       // +0xC0 copy of the matrix row 2
    CVec4   m_d0, m_e0, m_f0, m_angImpulse, m_force, m_torque, m_pushOut;
    char    pad140[0x204 - 0x140];
    CMatrix *m_matrix;                  // +0x204
    char    pad208[0x215 - 0x208];
    unsigned char m_driverKind;                // +0x215
    char    m_streamSection;                      // +0x216
    char    m_streamIndex;                      // +0x217
    char    pad218[0x1390 - 0x218];
    float   m_driftSlideMax;                     // +0x1390 the drift blend's start value
    char    pad1394[0x141C - 0x1394];
    float   m_lastThrottle, m_lastBrake, m_lastSteer, m_1428, m_slideTime;
    float   m_lastSlideBlend;                     // +0x1430 = m_driftSlideMax
    float   m_1434, m_fullSteerTime, m_airTime;
    float   m_slideBlend;                     // +0x1440 = m_driftSlideMax
    char    m_boosting, m_1445, m_boostStart;
    char    pad1447[0x1524 - 0x1447];
    int     m_powerslide;                     // +0x1524
};

// FUNCTION: 0x0011f890 ?ResetOnTrack@CVehicle@@QAE_N_NH@Z
// Puts the car back on the road: clears its forces, steering and spin, looks for the ground from 4 above to 5 below it and
// stands it there, upright on the surface. `a`: also gives it a speed, that of car `b` less 9, at least 55 mph.
// Returns false when there is no ground or no streamed section under the car.
//
// Must stay: +0x1430 and +0x1440 each copied straight from +0x1390, the matrix pointer re-read at each use, and the
// _mm_store_ps stores (the compiler does not move other loads above them).
bool CVehicle::ResetOnTrack(bool a, int b)
{
    CCarResetView *c = (CCarResetView *)this;
    CMatrix *m = c->m_matrix;
    c->m_lastThrottle = 0.0f;
    c->m_lastBrake = 0.0f;
    c->m_lastSteer = 0.0f;
    c->m_1428 = 0.0f;
    c->m_slideTime = 0.0f;
    c->m_lastSlideBlend = c->m_driftSlideMax;
    c->m_1434 = 0.0f;
    c->m_fullSteerTime = 0.0f;
    c->m_airTime = 0.0f;
    c->m_slideBlend = c->m_driftSlideMax;
    c->m_boosting = 0;
    c->m_1445 = 0;
    c->m_boostStart = 0;
    c->m_powerslide = 0;
    c->m_d0.v = _mm_setzero_ps();
    c->m_e0.v = _mm_setzero_ps();
    c->m_f0.v = _mm_setzero_ps();
    c->m_angImpulse.v = _mm_setzero_ps();
    c->m_force.v = _mm_setzero_ps();
    c->m_torque.v = _mm_setzero_ps();
    CVec4 zero;
    zero.v = _mm_setzero_ps();
    CONV_EXPOSE(zero);
    _mm_store_ps(&c->m_c0.x, m->row[2].v);
    c->m_streamSection = WorldSectionAt(&g_worldStreams[c->m_streamIndex], &c->m_matrix->row[3]);
    if (c->m_streamSection != -1 || (c->m_driverKind != 2 && c->m_driverKind != 3)) {
        CVec4 seg[2];
        seg[0] = c->m_matrix->row[3];
        seg[0].y = c->m_matrix->row[3].y + 4.0f;
        seg[1] = c->m_matrix->row[3];
        seg[1].y = c->m_matrix->row[3].y - 5.0f;
        SGroundHit hit;                 // hit position, surface normal
        if (!g_worldStreams[c->m_streamIndex].QueryB(c->m_streamSection, seg, &hit)) {
            CVec4 t0;
            t0.v = zero.v;
            SetVelocityRatios(t0);
            CacheWorldTriangles(0);
            CollideWheels();
            for (int i = 0; i < m_numWheels; i++)
                *((int *)&m_wheels[i] + 4) = *((int *)&m_wheels[i] + 5);
            _mm_store_ps(&c->m_f0.x, zero.v);
            _mm_store_ps(&c->m_angImpulse.x, zero.v);
            _mm_store_ps(&c->m_force.x, zero.v);
            _mm_store_ps(&c->m_torque.x, zero.v);
            _mm_store_ps(&c->m_pushOut.x, zero.v);
            UpdateSuspension(g_frameTime);
            return false;
        } else {
            float h = m_wheels[0].m_00;
            *c->m_matrix = LookAt(hit.normal, c->m_matrix->row[2]);
            c->m_matrix->row[3].v = _mm_add_ps(hit.pos.v, _mm_mul_ps(hit.normal.v, _mm_load1_ps(&h)));
            c->m_matrix->Orthonormalise();
            SetCarMatrix((CB3CollidingBody *)this, c->m_matrix);
            c->m_c0 = c->m_matrix->row[2];
            if (a) {
                float t = krLeadMinSpeed;
                if (b)
                    t = MaxF(((CVehicle *)b)->m_speed - krFollowSlack, t);
                SetForwardSpeed(t);
            } else {
                CVec4 t0;
                t0.v = zero.v;
                SetVelocityRatios(t0);
            }
            CacheWorldTriangles(0);
            CollideWheels();
            // suspension height: last (+0x880) = now (+0x884), i.e. wheel +0x10/+0x14 from m_wheels (+0x870).
            for (int i = 0; i < m_numWheels; i++)
                *((int *)&m_wheels[i] + 4) = *((int *)&m_wheels[i] + 5);
            _mm_store_ps(&c->m_f0.x, zero.v);
            _mm_store_ps(&c->m_angImpulse.x, zero.v);
            _mm_store_ps(&c->m_force.x, zero.v);
            _mm_store_ps(&c->m_torque.x, zero.v);
            _mm_store_ps(&c->m_pushOut.x, zero.v);
            UpdateSuspension(g_frameTime);
            return true;
        }
    }
    return false;
}

// FUNCTION: 0x0011fc10
void CVehicle::Refresh()
{
    m_streamSection = WorldSectionAt(&g_worldStreams[m_streamIndex], &m_matrix->row[3]);
    CacheWorldTriangles(0);
    CollideWheels();
    UpdateSuspension(g_frameTime);
}

// FUNCTION: 0x00120470
void CVehicle::SetVelocityRatios(const CVec4 &v)
{
    SetVelocity(v);
    float speed = m_speed;
    for (int i = 0; i < m_numWheels; i++)
        m_wheels[i].m_0C = speed / m_wheels[i].m_00;
}

// The mesh surface record seen by the callback: type byte + flag byte (0x1000 = word bit 12).
struct CSurfaceFlags { char pad00[4]; unsigned short word; };
struct CContactItem { char pad00[0x10]; CVec4 normal; char pad20[0x60 - 0x20]; CSurfaceFlags *surface; };
struct CContactCar { char pad00[0xB0]; CVec4 m_b0; };

// FUNCTION: 0x0011abb0
// True when the two points lie within half a unit in height and close together on the ground plane.
// The callers pass the near corner first and the far one second.
bool PointsClose(const CVec4 *b, const CVec4 *a)
{
    CVec4 d = Vec4Sub(*b, *a);
    if (Abs(d.y) < 0.5f && d.x * d.x + d.z * d.z < g_k3A69B4)
        return true;
    return false;
}

// CVec4::Dot (0x13C60) must be called here, not expanded.
#pragma inline_depth(0)
// FUNCTION: 0x0011bbe0
// WalkMesh callback: adds a mesh triangle to the car's contact list. Skips surface types 0x22 and 0x23, surfaces with bit
// 12 set, faces that point down, and types 0x15..0x20 when the car moves along their normal. Always continues the walk
// except when AddContactTri says that the list is full.
bool PlayerContactCallback(CMeshItem *item, CB3CollidingBody *car)
{
    CContactItem *it = (CContactItem *)item;
    unsigned short word = it->surface->word;
    int type = word & 0xFF;
    if (type != 0x23 && type != 0x22 && !(word & 0x1000)) {
        if (type >= 0x15 && type <= 0x20) {
            CVec4 n;
            n.v = ((CContactCar *)car)->m_b0.v;
            if (n.Dot(it->normal) > 0.5f)
                return true;
        }
        if (krSteepSlopeY > it->normal.y)
            return true;
        return AddContactTri(item, car);
    }
    return true;
}
#pragma inline_depth()

// The parts of the player car that 0x11BC60 touches beyond vehiclesim.h's CVehicle view.
struct SPlayerCarView
{
    char          pad000[0xBC];
    float         m_speed;                  // +0xBC
    char          pad0C0[0x1D0 - 0xC0];
    CVec4         m_vel;                    // +0x1D0 not a velocity: the maximum corner of the car's box (0x11A8F0 sets it)
    char          pad1E0[0x200 - 0x1E0];
    CContactList *m_contacts;               // +0x200
    CMatrix      *m_matrix;                 // +0x204
    char          pad208[0x216 - 0x208];
    char          m_section;                // +0x216
    char          m_stream;                 // +0x217
    char          pad218[0x11D0 - 0x218];
    CMatrix       m_hull[6];                // +0x11D0 the six hull corner poses
    char          pad1350;
    char          m_1351;                   // +0x1351 set while the hull poses are to be added
    char          pad1352[0x13F4 - 0x1352];
    struct CRacer *m_racer;                 // +0x13F4
};
typedef char CheckOffset_SPlayerCarView_racer[offsetof(struct SPlayerCarView, m_racer) == 0x13F4 ? 1 : -1];

void __stdcall WalkMesh(int mesh, void *pos, void *fn, void *ctx);      // 0x001AFF70
extern char g_contactLock;              // 0x00478A30

// FUNCTION: 0x0011bc60 ?CacheWorldTriangles@CVehicle@@
// Collects the contact triangles around the player car: queries the world mesh of the streamed
// block under it (radius = distance to the corner of the car's box at +0x1D0, plus the way covered in `a` frames),
// then adds the six triangles of +0x11D0 when +0x1351 is set.
// Must stay: SetType in each arm of the if, and the stream looked up again for `ws`.
void CVehicle::CacheWorldTriangles(int a)
{
    SPlayerCarView *v = (SPlayerCarView *)this;
    float step;
    if (v->m_racer->progress.kind == 0)
        step = v->m_speed * g_frameTime;
    else if (a > 0)
        step = (float)a * v->m_speed * g_frameTime;
    else
        step = 0.0f;
    CVec4 q;
    CVec4 *pos = &v->m_matrix->row[3];
    q.x = pos->x;
    q.y = pos->y;
    q.z = pos->z;
    float speed = v->m_vel.Length();    // must be read before the count is cleared
    v->m_contacts->count = 0;
    q.w = speed + step;
    g_contactLock = 0;
    v->m_section = WorldSectionAt(&g_worldStreams[v->m_stream], &v->m_matrix->row[3]);
    CWorldStream *ws = &g_worldStreams[v->m_stream];
    SStreamBlock *blk = ws->ReadyB(v->m_section);
    if (blk)
        WalkMesh(blk->m_A0, &q, (void *)PlayerContactCallback, this);
    if (v->m_1351) {
        if (v->m_contacts->count < 0x5A) {
            int i = 0;
            do {
                v->m_contacts->tris[v->m_contacts->count] = v->m_hull[i];
                v->m_contacts->ids[v->m_contacts->count] = 0;
                if (i < 2)
                    ((CSurfaceId &)v->m_contacts->ids[v->m_contacts->count]).SetType(0x26);
                else
                    ((CSurfaceId &)v->m_contacts->ids[v->m_contacts->count]).SetType(0x1A);
                v->m_contacts->count++;
                i++;
            } while (i < 6);
        } else {
            v->m_1351 = 0;
        }
    }
}

// FUNCTION: 0x0011f800
// Damps the part of the car's spin (+0xE0) that turns about its forward axis, by the factor +0x13D8.
// Must stay: `s` scaled in place, and +0xE0 without a reference local.
void CVehicle::ClipVelocity()
{
    float d = m_matrix->row[2].Dot(*(CVec4 *)((char *)this + 0xE0));
    CVec4 s = m_matrix->row[2] * d;
    s *= *(float *)((char *)this + 0x13D8);
    *(CVec4 *)((char *)this + 0xE0) -= s;
}

// FUNCTION: 0x0011c720
// Copies the driving state (speed, gear, engine rev/min, drifting) to the car's definition and damage records, probably
// for the effects.
void CVehicle::CopyDriveState()
{
    CarAt<float>(CarAt<void *>(this, 0xCC0), 0x54) = m_speed;
    CarAt<int>(CarAt<void *>(this, 0xCC4), 0x1028) = CarAt<int>(this, 0x14C8);
    CarAt<int>(CarAt<void *>(this, 0xCC4), 0x102C) = (int)(CarAt<float>(this, 0x149C) * 9.549296f);
    CarAt<char>(CarAt<void *>(this, 0xCC4), 0x1030) = CarAt<char>(this, 0x1168);
    bool drive = CarAt<int>(this, 0x1524) == 2 || CarAt<int>(this, 0x1524) == 1;
    CarAt<char>(CarAt<void *>(this, 0xCC4), 0x1032) = drive;
    CarAt<char>(CarAt<void *>(this, 0xCC4), 0x1031) = CarAt<char>(this, 0x1444);
    CarAt<char>(CarAt<void *>(this, 0xCC4), 0x1033) = CarAt<char>(this, 0x1446);
}

// Racer record fields read by AcquireTuning: the id at +0x1970.
struct SRacerId { char pad000[0x1970]; CgsID m_id; };

// FUNCTION: 0x0011a810
// Finds the tuning record of the car's model in the bank (six slots) and copies it to the car. The first free slot gets a
// new record if the model is not there yet; with the bank full it returns 0.
// ONLY-MATCHING: the two volatile reads of `car`, and the two tests whose arms are equal: they only change which
// registers the compiler takes.
CVehicleTuning * __stdcall AcquireTuning(CTuningBank *bank, CVehicle *car)
{
    CONV_STACK_ASM(car);
    int i = 0;
    for (; i < 6; i++) {
        CVehicleTuning *t = bank->m_slots[i];
        if (!t) {
            CVehicle *owner = *(CVehicle *MATCH_VOLATILE *)&car;
            bank->m_slots[i] = &bank->m_records[i];
            RegisterTuning(&bank->m_records[i], owner);
            CopyTuning(&bank->m_records[i], owner);
            return bank->m_slots[i];
        }
        CVehicle *owner = *(CVehicle *MATCH_VOLATILE *)&car;
        SRacerId *racer = (SRacerId *)((int)owner > (int)t ? owner->m_racer : owner->m_racer);   // equal arms (see above)
        if (t->m_id == racer->m_id) {
            CopyTuning(bank->m_slots[i], owner);
            CVehicleTuning *slot = bank->m_slots[i];
            if ((int)owner > (int)slot)     // same value either way (see above)
                return slot;
            return bank->m_slots[i];
        }
    }
    return 0;
}

// The racer record's virtual slot 4 (+0x10), as 0x11FE90 calls it.
struct IRacerSlot4
{
    virtual void S0(); virtual void S1(); virtual void S2(); virtual void S3();
    virtual void Slot4();
};

// The racer record's virtual slot 3 (+0xC), as 0x11FC60 calls it.
struct IRacerSlot3
{
    virtual void S0(); virtual void S1(); virtual void S2();
    virtual void Slot3(int arg);
};
// The player flow's virtual slot 3, as 0x11FC60 calls it (arguments 0x15, 0).
struct IFlowSlot3
{
    virtual void S0(); virtual void S1(); virtual void S2();
    virtual void Slot3(int what, int arg);
};
extern int g_rumbleCrashCrashJoltType0Samll1Large;     // 0x003C845C (0 = small motor, 1 = large)
extern float g_rumbleCrashCrashJoltAmount00To10;        // 0x003C8460
extern float g_rumbleCrashCrashJoltTimeS;               // 0x003C8464
extern float g_rumbleCrashCrashFadeTimeS;               // 0x003C8468

// CInput::JoltSmall / JoltLarge (0x17F00 / 0x17F60, src/game/game_004.cpp), which the game expands here: the small and the
// large motor of the controller. No jolt while rumble is off or in the menus.
static __forceinline void JoltSmallInline(CInput *in, char player, float time)
{
    if (in->rumbleOff || g_noFrontEndReturn || g_feFade.m_screen)
        return;
    if (in->CanRumble(player, 1) && time > in->smallTime[player])
        in->smallTime[player] = time;
}
// Must stay: the time stored before the amount, and the fade global read in here.
static __forceinline void JoltLargeInline(CInput *in, char player, float amount, float time)
{
    if (in->rumbleOff || g_noFrontEndReturn || g_feFade.m_screen)
        return;
    if (in->CanRumble(player, 1) && amount > in->largeAmount[player]) {
        in->largeTime[player] = time;
        in->largeAmount[player] = amount;
        in->largeFade[player] = g_rumbleCrashCrashFadeTimeS;
        if (in->largeAmount[player] > 0.999999f)
            in->largeAmount[player] = 0.999999f;
    }
}

// FUNCTION: 0x0011fc60 ?StartCrashing@CVehicle@@
// The car crashes: arms the crash state (`a` = the reason, `b` is handed on to the racer), tells the racer and, for the
// human player, the player flow and the controller's motors, and empties the boost bar. Does nothing if +0x210 is already set.
// During a replay the heavy cars ("HEVY..") get three times their mass (+0x1F0).
void CVehicle::StartCrashing(int a, int b)
{
    if (CarAt<char>(this, 0x210))
        return;
    CarAt<char>(this, 0x218) = (char)a;
    if (g_game.IsCrashMode()) {
        BreakerAddCar(&g_breakerState, (char *)this);
        char name[13];
        CgsIDToTrimmedString(((SRacerId *)m_racer)->m_id, name);
        if (!strncmp(name, "HEVY", 4))
            CarAt<float>(this, 0x1F0) *= 3.0f;
    }
    if (CarAt<int>(m_racer, 0x1920) == 0) {
        ((IFlowSlot3 *)&g_playerFlows[CarAt<int>(m_racer, 0x27D0)])->Slot3(0x15, 0);
        g_netSession.StartSendBurst();
        CarAt<float>(this, 0x1530) = 0.0f;
    }
    ((CB3VehiclePhysics *)this)->Arm((char)a, b);
    CarAt<int>(this, 0x1524) = 0;
    CarAt<char>(this, 0x1444) = 0;
    CarAt<char>(this, 0x1446) = 0;
    ((IRacerSlot3 *)m_racer)->Slot3(b);
    SetRealisticMomentsOfInertia();
    if (CarAt<int>(m_racer, 0x1920) == 0) {
        int player = CarAt<int>(m_racer, 0x27D0);
        switch (g_rumbleCrashCrashJoltType0Samll1Large) {
        case 0:
            JoltSmallInline(&g_game.input, player, g_rumbleCrashCrashJoltTimeS);
            break;
        case 1:
            JoltLargeInline(&g_game.input, player, g_rumbleCrashCrashJoltAmount00To10, g_rumbleCrashCrashJoltTimeS);
            break;
        }
    }
}

// FUNCTION: 0x0011fe90
// Undoes a crash (see 0x11FC60): resets the crash state and tells the racer, puts the car back on the road at speed where
// its driver state (+0x215) allows it, gives heavy cars their normal mass back in a replay, and clears the crash fields.
// Must stay: `rc` assigned inside the condition.
void CVehicle::StopCrashing()
{
    ((CEntityTable *)&g_carMgr)->ResetRacerSlot(CarAt<signed char>(m_racer, 0x19BC));
    if (!CarAt<char>(this, 0x210) || !CarAt<char>(m_racer, 0x19BE))
        return;
    ((CB3VehiclePhysics *)this)->CB3VehiclePhysics::Reset();
    ((IRacerSlot4 *)m_racer)->Slot4();
    bool notThree = true;               // must have its own read of the state
    if (CarAt<unsigned char>(this, 0x215) == 3)
        notThree = false;
    unsigned char state = CarAt<unsigned char>(this, 0x215);
    char *rc;
    if ((state != 2 || (rc = (char *)m_racer, *(char **)(rc + 0x2440) && (*(char **)(rc + 0x2440))[0x1550])) && notThree)
        ResetOnTrack(1, 0);
    if (g_game.IsCrashMode()) {
        char name[13];
        CgsIDToTrimmedString(((SRacerId *)m_racer)->m_id, name);
        if (!strncmp(name, "HEVY", 4))
            CarAt<int>(this, 0x1F0) = CarAt<int>(m_tuning, 0xB8);
    }
    SetDrivingInertia();
    CarAt<float>(this, 0x152C) = 1.0f;
    CarAt<char>(this, 0x1350) = 0;
    CarAt<char>(this, 0x1351) = 0;
}

// One wheel record (0xC0 bytes at CVehicle+0x870) as 0x11FFA0 reads it: the surface state, the surface type and
// the in-contact flag; the contact point sits 0x40 bytes before the record.
struct SWheelView
{
    float         m_00;                 // +0x00
    char          pad04[8];
    float         m_0C;                 // +0x0C
    char          pad10[0x28 - 0x10];
    int           m_28;                 // +0x28 surface state (0 none, 1 spinning, 2 slipping, 3 skidding, 4 rolling, 6 special)
    char          pad2C[0x60 - 0x2C];
    char          m_60;                 // +0x60 surface type (DoPhysicalEffects)
    char          pad61[2];
    char          m_63;                 // +0x63 in contact
    char          pad64[0xC0 - 0x64];
};

// CarAt as a macro, for code under a low inline_depth.
#define FAT(T, base, off) (*(T *)((char *)(base) + (off)))
// 0x11FFA0 expands Abs and CVec4::Length but calls Normalise (0x11640) and Dot (0x13C60). These wrappers do that: under
// inline_depth(1) the calls inside them are not expanded.
static inline void WheelNormalise(CVec4 *v)
{
    v->Normalise();
}

// Must not be static: the linker merges it with CVec4::Dot (0x13C60) and places that function by this one's name.
inline float WheelDot(const CVec4 *a, const CVec4 &b)
{
    return a->Dot(b);
}

// FUNCTION: 0x0011ffa0 ?UpdateWheelStates@CVehicle@@
// Classifies each wheel's surface state from its slip (|wheel speed ratio| against the ground speed), the player's
// gear/handbrake state and the speed, then adds the drag of the surface type.
#pragma inline_depth(1)
void CVehicle::UpdateWheelStates()
{
    float speed = m_speed;
    int i = 0;
    if (FAT(int, m_racer, 0x179C) != 0) {
        int slow = speed < FAT(float, this, 0x13AC) * 0.44694445f || FAT(int, this, 0x14C8) == -1;
        for (i = 0; i < m_numWheels; i++) {
            SWheelView *w = (SWheelView *)&m_wheels[i];
            w->m_28 = 0;
            if (!w->m_63)
                continue;
            CVec4 vel;
            vel.v = ((CPlayerCar *)this)->VelocityAt((const CVec4 *)((char *)w - 0x40)).v;
            float len = vel.Length();
            if (slow) {
                if (Abs(w->m_00 * w->m_0C) - len > 2.0f)
                    w->m_28 = 2;
            } else if (FAT(char, m_racer, 0x19AB)) {
                w->m_28 = 6;
            } else {
                if (FAT(int, this, 0x1524) == 2)
                    goto surfaceA;
                if (FAT(int, this, 0x1524) == 1) {
                surfaceA:
                    w->m_28 = 4;
                    if (FAT(float, this, 0x1420) > 0.8f) {
                        w->m_28 = 3;
                    } else if (i < 2) {
                        if ((FAT(int, this, 0x1524) == 1 && FAT(float, this, 0x1424) < 0.0f) ||
                            (FAT(int, this, 0x1524) == 2 && FAT(float, this, 0x1424) > 0.0f))
                            w->m_28 = 3;
                    } else if (FAT(float, this, 0x141C) > 0.8f) {
                        w->m_28 = 3;
                    }
                } else {
                    if (m_speed * 2.2369363f < FAT(float, this, 0x13D4) - krWheelTravel) {
                        if (Abs(w->m_00 * w->m_0C) - len > krSpeedSlack) {
                            w->m_28 = 3;
                            goto drag;
                        }
                    }
                    if (speed > 29.0f && i < 2) {
                        WheelNormalise(&vel);
                        if (WheelDot(&FAT(CVec4, this, 0x1500), vel) < 0.99f)
                            w->m_28 = 4;
                    }
                }
            }
        drag:
            DoPhysicalEffects(*(unsigned short *)&w->m_60 & 0xFF);
        }
    } else {
        FAT(char, this, 0x1529) = 0;
        for (i = 0; i < m_numWheels; i++) {
            if (Abs(m_wheels[i].m_0C * m_wheels[i].m_00) > 2.0f) {
                ((SWheelView *)&m_wheels[i])->m_28 = 1;
                FAT(char, this, 0x1529) = 1;
            }
        }
    }
}
#pragma inline_depth()

// FUNCTION: 0x001202a0
// Drag of loose surfaces: a force (+0xF0) against the direction of travel, proportional to speed and mass, with a factor
// per surface type (12..20; the others have none).
// Must stay Vec4Add: `+=` is not always expanded here.
void CVehicle::DoPhysicalEffects(int type)
{
    float f = m_speed;
    CVec4 &c0 = CarAt<CVec4>(this, 0xC0);
    CVec4 &imp = CarAt<CVec4>(this, 0xF0);
    switch (type) {
    case 17:
        f = f * 0.0223693624f;
        f = f * CarAt<float>(this, 0x1F0);
        f = f * krSteepSlopeY;
        imp = Vec4Add(imp, c0 * f);
        break;
    case 12: case 13:
        f = f * 0.0223693624f;
        f = f * CarAt<float>(this, 0x1F0);
        f = f * krSpinDampLow;
        imp = Vec4Add(imp, c0 * f);
        break;
    case 14: case 15:
        f = f * 0.0223693624f;
        f = f * CarAt<float>(this, 0x1F0);
        f = f * -1.2f;
        imp = Vec4Add(imp, c0 * f);
        break;
    case 16: case 18: case 19: case 20:
        f = f * 0.0223693624f;
        f = f * CarAt<float>(this, 0x1F0);
        f = f * krSpinDampHigh;
        imp = Vec4Add(imp, c0 * f);
        break;
    }
}

// FUNCTION: 0x001203a0
void CVehicle::SetDrivingInertia()
{
    SetInertia(0.0008f, 0.0011f, 0.0013f);
    if (!m_racer)
        return;
    char name[13];
    CgsIDToTrimmedString(((SRacerId *)m_racer)->m_id, name);
    static float g_hevyTuning[3] = { 0.0007f, 0.0006f, 0.0004f };   // 0x0041A4EC (.data)
    if (strcmp(name, "HEVYCAR5") == 0 || strcmp(name, "HEVYCAR6") == 0)
        SetInertia(0.00075f, 0.0008f, 0.0011f);
    else if (!strncmp(name, "HEVY", 4))
        SetInertia(g_hevyTuning[2], g_hevyTuning[1], g_hevyTuning[0]);
}
#include "vehicle/contactstore.h"       // g_rumbleHead 0x005A3AA0

struct CZero4 { int a, b, c, d; void Clear() { a = 0; b = 0; c = 0; d = 0; } };

// ---- 0x1205E0: impulse with the angular part dropped while the spin and the induced torque agree ----
// What it reads of the car beyond CCarEntity.
struct CCarSpinView
{
    char  pad000[0xD0];
    CVec4 m_d0;                         // +0xD0
    char  pad0E0[0x1524 - 0xE0];
    int   m_powerslide;                       // +0x1524 state (1 and 2 take the plain path)
};

// True when a and b have the same sign: each is turned into +-1 (the sign bit kept, the magnitude
// bits of 1.0f forced) through one union that stays in memory, as the game does.
static __forceinline bool SameSign(float a, float b)
{
    MATCH_VOLATILE union { float f; unsigned int u; } s;   // MATCH_VOLATILE: keeps both signs in one place in memory
    s.f = a;
    s.u = (s.u & 0xbf800000) | 0x3f800000;
    float sa = s.f;
    s.f = b;
    s.u = (s.u & 0xbf800000) | 0x3f800000;
    return sa == s.f;
}

// TorqueAt and ApplyImpulse (0x1064B0) must be called in 0x1205E0, not expanded: these wrappers under inline_depth(0) do that.
#pragma inline_depth(0)
static __forceinline void TorqueAtOutOfLine(CCarEntity *e, CVec4 &out, const CVec4 &point, const CVec4 &force)
{
    e->TorqueAt(out, point, force);
}
static __forceinline void ApplyImpulseOutOfLine(CCarEntity *e, const CVec4 &impulse, const CVec4 &point)
{
    e->ApplyImpulse(impulse, point);
}
#pragma inline_depth()

// The spin (rad/s) above which a push adds no more turn.
float g_forceCapSpin = 3.0f;            // 0x003EBF64
float g_impulseCapSpin = 2.0f;          // 0x003EBF68

// FUNCTION: 0x001205e0
// ApplyImpulse, but only the straight push when the car drifts (+0x1524 is 1 or 2), or when it already turns faster than
// g_impulseCapSpin the way the impulse would turn it.
// Must stay: `extern inline`, and `plain` as a bool.
extern inline void CCarEntity::ApplyImpulseCapped(const CVec4 &impulse, const CVec4 &point)
{
    const CCarSpinView *v = (const CCarSpinView *)this;
    CVec4 d = v->m_d0;
    CVec4 t;
    TorqueAtOutOfLine(this, t, point, impulse);
    bool plain = v->m_powerslide == 2 || v->m_powerslide == 1;
    if (!plain)
        plain = Abs(d.y) > g_impulseCapSpin && SameSign(d.y, t.y);
    if (plain)
        m_impulse.v = _mm_add_ps(m_impulse.v, impulse.v);
    else
        ApplyImpulseOutOfLine(this, impulse, point);
}

// ---- 0x1204C0: set the velocity along the up row, refresh the wheel ratios and the gear ----
#include "traffic/carview.h"
// What it touches of the car beyond CVehicle (CPlayerCar offsets).
struct CCarDriveView
{
    char     pad000[0x9F0];
    float    m_9F0;                     // +0x9F0 (the gearbox's y argument)
    char     pad9F4[0x148C - 0x9F4];
    float    m_torqueKnee1;                    // +0x148C
    float    m_torqueKnee2;                    // +0x1490
    char     pad1494[0x149C - 0x1494];
    float    m_engineSpeed;                    // +0x149C
    float    m_shiftTime;                    // +0x14A0
    int      m_shifting;                    // +0x14A4
    char     pad14A8[0x14C8 - 0x14A8];
    int      m_gear;                    // +0x14C8
    char     pad14CC[0x14D0 - 0x14CC];
    float    m_14D0;                    // +0x14D0
    float    m_14D4;                    // +0x14D4
};

// FUNCTION: 0x001204c0
void CVehicle::SetForwardSpeed(float t)
{
    CCarDriveView *c = (CCarDriveView *)this;
    if (IsNearZero(t))
        t = 0.0f;
    CVec4 v = m_matrix->row[2] * t;
    SetVelocity(v);
    float speed = m_speed;
    for (int i = 0; i < m_numWheels; i++)
        m_wheels[i].m_0C = speed / m_wheels[i].m_00;
    c->m_engineSpeed = (c->m_torqueKnee2 + c->m_torqueKnee1) * 0.5f;
    c->m_gear = ((CGearbox *)((char *)this + 0x1448))->Select(c->m_engineSpeed, 0.0f, m_speed, c->m_9F0);
    c->m_14D0 = -1.0f;
    c->m_14D4 = 1.0f;
    c->m_shiftTime = -1.0f;
    c->m_shifting = 0;
}

// ---- 0x1206D0: force with the angular part dropped while the spin and the induced torque agree ----
// The force twin of 0x1205E0: the torque is taken about the matrix position.
struct CCarForceView
{
    char     pad000[0xD0];
    CVec4    m_d0;                      // +0xD0 spin
    char     padE0[0x110 - 0xE0];
    CVec4    m_force;                   // +0x110
    char     pad120[0x204 - 0x120];
    CMatrix *m_matrix;                  // +0x204
    char     pad208[0x1524 - 0x208];
    int      m_powerslide;                    // +0x1524 state (1 and 2 take the plain path)
};

// FUNCTION: 0x001206d0
// `plain` must stay a bool: the condition inside the if gives another order of the two arms.
void ApplyForceCapped(CCarForceView *car, const CVec4 &point, const CVec4 &force)
{
    CVec4 d = car->m_d0;
    CVec4 pos = car->m_matrix->row[3];
    int state = car->m_powerslide;
    CVec4 t = Vec4Cross(Vec4Sub(point, pos), force);
    bool plain = state == 2 || state == 1 || (Abs(d.y) > g_forceCapSpin && SameSign(d.y, t.y));
    if (plain)
        car->m_force = Vec4Add(car->m_force, force);
    else
        ((CCarEntity *)car)->ApplyForce(force, point);
}

// Writes the identity matrix. Must go through a CVec4 temporary: it gives the caller its aligned stack frame.
static __forceinline void SetIdentityRows(char *basis)
{
    CVec4 row;
    row = g_vecX;
    *(CVec4 *)basis = row;
    row = g_vecY;
    *(CVec4 *)(basis + 0x10) = row;
    row = g_vecZ;
    *(CVec4 *)(basis + 0x20) = row;
    row = g_vecOrigin;
    *(CVec4 *)(basis + 0x30) = row;
}

// A 64-bit car id compared as two words (the id the input record carries at +0x1970).
static __forceinline bool IdIs(unsigned lo, unsigned hi, unsigned kLo, unsigned kHi)
{
    return lo == kLo && hi == kHi;
}

// FUNCTION: 0x0011a8f0 ?PrepareCar@CCarSlot9Base@@
// Attaches the car to its racer record: matrices, tuning record, gearbox, a wider collision box for three car models
// (+0x1D0 / +0x1E0), and clears every per-run state field.
// Must stay: +0x1430 and +0x1440 both copied straight from +0x1390, and +0x13FC cleared in front of the first copy.
bool CCarSlot9Base::PrepareCar(CPlayerInput *in)
{
    CVehicle *car = (CVehicle *)this;
    car->BindModel((char *)in + 0x10, (char *)in + 0x90);
    CarAt<CPlayerInput *>(this, 0x13F4) = in;
    CarAt<CVehicleTuning *>(this, 0x13F8) = AcquireTuning(&g_tuningBank, car);
    ((CGearbox *)((char *)this + 0x1448))->Init((CCarView *)this);
    CarAt<char>(this, 0x218) = -1;
    unsigned __int64 id = CarAt<unsigned __int64>(in, 0x1970);
    float limit;
    if (id == 0x790798FBA1182C00) {
        CarAt<float>(this, 0x1E0) = -1.2f;
        limit = 1.2f;
        goto setLimit;
    }
    if (id == 0x790798FBA1192600 || id == 0x790798FBA11A2000) {
        CarAt<float>(this, 0x1E0) = -1.015f;
        limit = 1.015f;
    setLimit:
        CarAt<float>(this, 0x1D0) = limit;
    }
    car->SetDrivingInertia();
    CarAt<char>(this, 0x13FC) = 0;
    CarAt<float>(this, 0x1430) = CarAt<float>(this, 0x1390);
    CarAt<float>(this, 0x1400) = 0.0f;
    CarAt<float>(this, 0x1404) = 0.0f;
    CarAt<float>(this, 0x1408) = 0.0f;
    CarAt<float>(this, 0x1414) = 0.0f;
    CarAt<int>(this, 0x1410) = 0;
    CarAt<int>(this, 0x1418) = 0;
    CarAt<float>(this, 0x141C) = 0.0f;
    CarAt<float>(this, 0x1420) = 0.0f;
    CarAt<float>(this, 0x1424) = 0.0f;
    CarAt<float>(this, 0x1428) = 0.0f;
    CarAt<float>(this, 0x142C) = 0.0f;
    CarAt<float>(this, 0x1434) = 0.0f;
    CarAt<float>(this, 0x1438) = 0.0f;
    CarAt<char>(this, 0x1444) = 0;
    CarAt<float>(this, 0x143C) = 0.0f;
    CarAt<char>(this, 0x1445) = 0;
    CarAt<char>(this, 0x1446) = 0;
    CarAt<char>(this, 0x1528) = 0;
    CarAt<char>(this, 0x1529) = 0;
    CarAt<char>(this, 0x152A) = 0;
    CarAt<char>(this, 0x152B) = 0;
    char *basis = (char *)this + 0x14E0;
    CarAt<float>(this, 0x1440) = CarAt<float>(this, 0x1390);
    memset(basis, 0, 0x40);
    SetIdentityRows(basis);
    CarAt<float>(this, 0x152C) = -1.0f;
    CarAt<float>(this, 0x1534) = 1.0f;
    CarAt<float>(this, 0x1520) = 0.0f;
    CarAt<int>(this, 0x1524) = 0;
    CarAt<char>(this, 0x217) = 0;
    CarAt<float>(this, 0x1538) = 0.0f;
    CarAt<char>(this, 0x153D) = 0;
    CarAt<char>(this, 0x153E) = 0;
    CarAt<char>(this, 0x153F) = 0;
    CarAt<char>(this, 0x1540) = 0;
    CarAt<float>(this, 0x1F4) = (CarAt<float>(this, 0x1D4) - CarAt<float>(this, 0x1E4)) * 0.1f;
    CarAt<int>(this, 0x13D4) = CarAt<int>(CarAt<CVehicleTuning *>(this, 0x13F8), 0x1A4);
    CarAt<char>(this, 0x153C) = 0;
    CarAt<float>(this, 0x1530) = 0.0f;
    CarAt<float>(CarAt<void *>(this, 0xCC0), 0x54) = 0.0f;
    CarAt<int>(CarAt<void *>(this, 0xCC4), 0x1028) = 0;
    CarAt<int>(CarAt<void *>(this, 0xCC4), 0x102C) = 0;
    CarAt<char>(CarAt<void *>(this, 0xCC4), 0x1030) = 0;
    CarAt<char>(CarAt<void *>(this, 0xCC4), 0x1031) = 0;
    CarAt<char>(CarAt<void *>(this, 0xCC4), 0x1032) = 0;
    CarAt<char>(CarAt<void *>(this, 0xCC4), 0x1033) = 0;
    if (g_3EBF60 == -1)
        g_3EBF60 = 0;
    return true;
}

// AddContactTriangle must stay at this place in the file: its place changes the registers of GetCrashingDrivingControls 0x118410.
// A contact triangle: three corners and its plane (the normal's y is at +0x34).
struct CContactTri
{
    CVec4 v[3];                         // +0x00
    CVec4 n;                            // +0x30
};
// What the contact collector fills: the matrix mapping the triangle into the car's frame, running sums of the contact
// centroids, the clip box, the counts and the lowest non-zero surface id. The names "flat" and "wall" of the sums and
// counts are the wrong way round: faces that point up go to sumFloor / nFloor / countFloor, steep ones to sumSteep /
// countSteep, with the least and greatest normal in nLo / nHi.
struct CContactAccum
{
    CMatrix        m;                   // +0x00
    CVec4          sumSteep;             // +0x40
    CVec4          sumFloor;             // +0x50
    CVec4          nFloor;               // +0x60
    CVec4          nLo;                 // +0x70
    CVec4          nHi;                 // +0x80
    CVec4          pad90[2];            // +0x90 (zeroed by DoDrivingWorldCollision, unused here)
    CAabb          box;                 // +0xB0 (0x20 bytes)
    int            countSteep;           // +0xD0
    int            countFloor;           // +0xD4
    CVehicle      *car;                 // +0xD8 the colliding car (set by DoDrivingWorldCollision)
    union {
        unsigned short surface;         // +0xDC
        struct { unsigned short type : 8, flags : 8; };     // DoDrivingWorldCollision clears only the type byte
    };
};

// FUNCTION: 0x0011ac30
// Adds one world-mesh triangle to the car's contact sums: skipped in the replay when the surface or any wheel is
// surface 0x26, when its corners are all close together, or when the clip against the box leaves less than a triangle.
void __stdcall AddContactTriangle(CVehicle *car, const CContactTri *tri, unsigned short surface, CContactAccum *acc)
{
    if (g_game.IsCrashMode()) {
        if ((char)surface == 0x26)
            return;
        for (int i = 0; i < car->m_numWheels; i++) {
            if (((char *)car)[0x8D0 + i * 0xC0] == 0x26)
                return;
        }
    }
    CVec4 p[3];
    TransformPointsInline(&acc->m, p, tri->v, 3);
    if (Abs(tri->n.y) < g_k3A69B4) {
        CVec4 d = Vec4Sub(p[0], p[1]);
        if (Abs(d.y) < 0.5f && d.x * d.x + d.z * d.z < g_k3A69B4)
            return;
        if (PointsClose(&p[0], &p[2]))
            return;
        if (PointsClose(&p[1], &p[2]))
            return;
    }
    CVec4 clipped[15];
    int n = ClipTriangleAabb(clipped, p, &acc->box);
    if (n < 3)
        return;
    long flat = tri->n.y > 0.7f;
    CVec4 sum = clipped[0];
    for (int i = 1; i < n; i++)
        sum.v = _mm_add_ps(sum.v, clipped[i].v);
    CVec4 c = sum * (1.0f / (float)n);
    if (flat) {
        if (c.y > g_k39B2B0)
            return;
        acc->nFloor += tri->n;
        acc->sumFloor += c;
        acc->countFloor++;
    } else {
        acc->nLo = Vec4Min(acc->nLo, tri->n);
        acc->nHi = Vec4Max(acc->nHi, tri->n);
        acc->sumSteep += c;
        acc->countSteep++;
    }
    if ((acc->surface & 0xFF) == 0 || (acc->surface & 0xFF) > (surface & 0xFF))
        acc->surface = surface;
}

// FUNCTION: 0x0011c490 ?AdvanceSteps@CPlayerCar@@
// Advances the car by `steps` physics steps of dt (the first argument is a float passed as raw bits: the
// caller, networkcarphysics.cpp, declares it int). Steps run two at a time while more than one remains.
void CPlayerCar::AdvanceSteps(int a, int steps)
{
    float dt = *(float *)&a;
    CVehicle *car = (CVehicle *)this;
    CCarObject *obj = (CCarObject *)this;
    int i = steps;                      // must be copied before the first call
    car->CacheWorldTriangles(steps);
    GetDrivingControls();
    car->CollideWheels();
    for (int w = 0; w < m_numWheels; w++)
        m_wheels[w].m_10 = m_wheels[w].m_14;
    CVec4 d0;
    d0 = m_impulse;
    CVec4 d1;
    d1 = m_angImpulse;
    ApplyDrivingForces(car, dt);
    d0 = Vec4Sub(m_impulse, d0);
    d1 = Vec4Sub(m_angImpulse, d1);
    bool two = i > 1;
    if (steps > 0) {
        do {
            if (i < steps) {
                m_impulse = d0;
                m_angImpulse = d1;
            }
            m_touching = 0;
            CarAt<char>(this, 0x213) = 0;
            if (car->DoDrivingWorldCollision()) {
                m_powerslide = 3;
                m_touching = 1;
            } else if (m_powerslide == 3) {
                m_powerslide = 0;
            }
            if (i < steps)
                car->CollideWheels();
            if (two)
                car->UpdateSuspension(dt * 2.0f);
            else
                car->UpdateSuspension(dt);
            if ((m_BC < 0.5f && m_throttle <= 0.1f) || CarAt<int>(m_racer, 0x179C) == 0 || CarAt<int>(m_racer, 0x179C) == 2) {
                m_velocityX = 0.0f;
                m_velocityY = 0.0f;
                m_velocityZ = 0.0f;
                m_BC = 0.0f;
                m_impulse.x = 0.0f;
                m_impulse.z = 0.0f;
            }
            if (two)
                ((CVehicleBaseView *)car)->CVehicleBaseView::Integrate(dt * 2.0f);
            else
                ((CVehicleBaseView *)car)->CVehicleBaseView::Integrate(dt);
            i--;
            if (two) {
                i--;
                if (i == 1) {
                    two = false;
                    continue;
                }
            }
        } while (i > 0);
    }
    if (CarAt<float>(this, 0x152C) >= -0.0001f)
        CarAt<float>(this, 0x152C) = CarAt<float>(this, 0x152C) - (float)steps * dt;
    for (int p = 0; p < obj->model->parts->count; p++) {
        if (obj->partState->state[p] == 2) {
            car->CollideHingedPartWithWorld(p);
            UpdateHingedPart(car, p, dt);
        }
    }
    UpdateWobble(m_racer);
    car->CopyDriveState();
    car->UpdateWheelStates();
}

// Must stay a wrapper: a direct call from the functions below changes the registers of 0x10DCA0 and 0x10DD20.
static __forceinline void CrashStartRacer(void *car, int slot, int zeroB, int zeroA)
{
    StartCrashOfRaceCar(g_crashActionDirector, (CSlotCar *)car, slot, zeroB, zeroA);
}
static inline float MvpSinPoly(float x)
{
    float x2 = x * x;
    return (((((x2 * 1.589691e-10f - 2.505076e-08f) * x2 + 2.7557314e-06f) * x2 - 0.0001984127f) * x2
             + 0.008333334f) * x2 - 0.16666667f) * x2 * x + x;
}
static inline float MvpDot3(const CVec4 &a, const CVec4 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline CVec4 MvpAdd(const CVec4 &a, const CVec4 &b) { CVec4 r; r.v = _mm_add_ps(a.v, b.v); return r; }

// Offsets of a car's wheels. The per-wheel record is 0xC0 bytes from +0x820 (+0x820 world position, +0x830 contact
// point, +0x840 contact normal, +0x850/+0x860 the previous position and contact point, +0x870 radius, +0x878 spin angle, +0x87C spin rate, +0x880/+0x884 suspension height last/now,
// +0x88C/+0x890 model scale, +0x894 rest height, +0x8D0 surface id, +0x8D2 bump flag, +0x8D3 contact,
// +0x8D4 impulse flag). Per-axle tuning: +0xCA4 damping, +0xCA8 stiffness, +0xCAC travel (front), +0xCB4..+0xCBC (rear).
struct CCtlCarView;
void __stdcall GetCrashingDrivingControls(CCtlCarView *car);         // 0x00118410 (above)
#define g_envSlotValue IN_OBJECT(g_world, 0x1269e8, int (*)[])  // 0x007353E8 (world/worldenv.h) per racer slot: the finish kind (2, 3: crash finishes)
bool IntersectSegmentTriangle(const CVec4 *seg, const CVec4 *v0, const CVec4 *v1, const CVec4 *v2,
                              float *t, float *u, float *v);  // 0x001B2230 (src/cg1/math/intersection.cpp)
// CVehicle::CrashStep (0x123000) must be called directly from StepPhysics and PoolCarUpdate (trafficwreck.cpp), not through a
// wrapper: that changes the registers of DetachPart 0x125A50. The AddBodyPart calls below it do need one (CrashFindWheel).
void __fastcall CarGatherContacts(CVehicle *car);                  // 0x00122D00

// The car's vtable as an interface with no definitions. Slot 9 must be called through it: called on CPlayerCar, the
// compiler binds the call to that class's own 0x10F670, while a C_vt_003B1160 car needs 0x117F90 (the pad reader).
struct CMvpCarSlots
{
    virtual void S0(); virtual void S1(); virtual void S2(); virtual void S3(); virtual void S4();
    virtual void S5(); virtual void S6(); virtual void S7(); virtual void S8(); virtual void S9();
};

static inline CVec4 MvpTransformFull(const CMatrix *m, const CVec4 &p)
{
    CVec4 r;
    r.x = p.x * m->row[0].x + m->row[3].x + p.y * m->row[1].x + p.z * m->row[2].x;
    r.y = p.x * m->row[0].y + m->row[3].y + p.y * m->row[1].y + p.z * m->row[2].y;
    r.z = p.x * m->row[0].z + m->row[3].z + p.y * m->row[1].z + p.z * m->row[2].z;
    r.w = p.x * m->row[0].w + m->row[3].w + p.y * m->row[1].w + p.z * m->row[2].w;
    return r;
}

void __fastcall CarGatherContacts(CVehicle *car);                  // 0x00122D00
bool IntersectSegmentTriangle(const CVec4 *seg, const CVec4 *v0, const CVec4 *v1, const CVec4 *v2,
                              float *t, float *u, float *v);  // 0x001B2230 (src/cg1/math/intersection.cpp)

// FUNCTION: 0x0011be40 ?PlayerCar_GatherCrashContacts@@
// Slot 4 of C_vt_003B1160: the contact gather of a crashed car.
void __fastcall PlayerCar_GatherCrashContacts(CVehicle *car)
{
    if (CarAt<char>(car, 0x210))
        CarGatherContacts(car);
}

// FUNCTION: 0x00123790 ?CastWheelRay@CVehicle@@
// Casts top -> bottom through the car's contact triangles (+0x200); keeps the nearest hit (index, distance along the
// segment in metres). While the car is driven (+0x215 in 1..3) only road surfaces (ids 0..20, 0x26) count; a crashed
// car ignores triangles facing away from its up row. Surface 0x26 sets the part state's +0x324 to 0.2.
bool CVehicle::CastWheelRay(const CVec4 *top, const CVec4 *bot, int *idx, float *dist)
{
    CVehicle *car = this;
    char st = CarAt<char>(car, 0x215);
    bool driven = st == 1 || st == 2 || st == 3;
    CVec4 seg[2];
    seg[0] = *top;
    seg[1] = *bot;
    *dist = 999.0f;
    *idx = -1;
    for (int i = 0; i < CarAt<CContactList *>(car, 0x200)->count; i++) {
        int id = ((const CSurfaceId *)CarAt<CContactList *>(car, 0x200)->ids)[i].Type();
        bool ok = !driven || CarAt<char>(car, 0x210) || id == 0x26 || (id >= 0 && id <= 0xB) || (id >= 0xC && id <= 0x14);
        if ((!CarAt<char>(car, 0x210) || !(CarAt<CContactList *>(car, 0x200)->tris[i].row[3].Dot(car->m_matrix->row[1]) < 0.25f)) && ok) {
            // Each corner must be reached through +0x200 again: a local pointer to the triangle gives other registers.
            float t, u, v;
            if (IntersectSegmentTriangle(seg, &CarAt<CContactList *>(car, 0x200)->tris[i].row[0],
                                         &CarAt<CContactList *>(car, 0x200)->tris[i].row[1],
                                         &CarAt<CContactList *>(car, 0x200)->tris[i].row[2], &t, &u, &v) && t < *dist) {
                *dist = t;
                *idx = i;
            }
        }
        if (id == 0x26) {
            CarAt<float>(CarAt<char *>(car, 0xCC4), 0x324) = g_k3A69B4;
        } else {
            char *ps = CarAt<char *>(car, 0xCC4);
            if (CarAt<float>(ps, 0x324) == g_k3A69B4)
                CarAt<float>(ps, 0x324) = 1.2f;
        }
    }
    CVec4 d = Vec4Sub(*top, *bot);
    *dist *= d.Length();
    return *idx >= 0;
}

struct CRow3                            // the xyz view of a CVec4 row (a triangle normal copied member by member)
{
    float x, y, z;
    CRow3 &operator=(const CRow3 &o) { x = o.x; y = o.y; z = o.z; return *this; }
};
struct SWheelRide                       // a wheel record's ride values (car + 0x870 + w * 0xC0)
{
    float radius;                       // +0x00
    char  pad04[0x24 - 4];
    float restHeight;                   // +0x24
};

// FUNCTION: 0x001239c0 ?CollideWheels@CVehicle@@
// Wheel ground contacts: keeps last frame's position/contact (+0x850/+0x860), casts each wheel from the top of its
// travel to full droop (CastWheelRay); a hit stores the contact point, normal (the car's up row on steep triangles),
// surface id and the compressed height +0x884, a miss hangs the wheel. Then a 30 m drop probe under the car for the
// shadow (part state +0x490 normal, +0x49C height).
// Must stay: no local pointers to the triangle, the list or the part state; each use reads them again.
void CVehicle::CollideWheels()
{
    CONV_STACK_THIS();
    char *c = (char *)this;
    CVec4 up0 = m_matrix->row[1];
    for (int w = 0; w < m_numWheels; w++) {
        *(CVec4 *)(c + 0x850 + w * 0xC0) = *(CVec4 *)(c + 0x820 + w * 0xC0);
        *(CVec4 *)(c + 0x860 + w * 0xC0) = *(CVec4 *)(c + 0x830 + w * 0xC0);
    }
    // Up to six wheels: trucks have six.
    CVec4 top[6], bot[6];
    float topY[6], botY[6];
    for (int w = 0; w < m_numWheels; w++) {
        const CMatrix *wm = CarAt<CMatrix *>(this, 0xCC8 + w * 4);
        top[w] = wm->row[3];
        bot[w] = top[w];
        float travel = w < 2 ? CarAt<float>(this, 0xCAC) : CarAt<float>(this, 0xCBC);
        const SWheelRide *ride = &CarAt<SWheelRide>(this, 0x870 + w * 0xC0);
        top[w].y = ride->radius + ride->restHeight;
        bot[w].y = ride->restHeight - travel * 0.75f - ride->radius;
        topY[w] = top[w].y;
        botY[w] = bot[w].y;
        if (CarAt<char *>(this, 0xCC4)[0x4AC + w] == 2) {
            CVec4 droop;
            droop.v = _mm_setzero_ps();
            droop.y = CarAt<float>(this, 0x870 + w * 0xC0) * 0.25f;
            bot[w] = Vec4Add(bot[w], droop);
        }
    }
    TransformPointsInline(m_matrix, top, top, m_numWheels);
    TransformPointsInline(m_matrix, bot, bot, m_numWheels);
    float hi = MaxF(topY[1], topY[m_numWheels - 1]);
    float lo = MinF(botY[1], botY[m_numWheels - 1]);
    CVec4 dir = up0 * (0.0f - (hi - lo));
    for (int w = 0; w < m_numWheels; w++) {
        char *W = c + 0x820 + w * 0xC0;
        int idx;
        float dist;
        if (CarAt<char *>(this, 0xCC4)[0x4AC + w] != 3 && CastWheelRay(&top[w], &bot[w], &idx, &dist)) {
            W[0xB3] = 1;
            if (CarAt<CContactList *>(this, 0x200)->tris[idx].row[3].y < g_k3A69B4)
                *(CVec4 *)(W + 0x20) = m_matrix->row[1];
            else
                *(CVec4 *)(W + 0x20) = CarAt<CContactList *>(this, 0x200)->tris[idx].row[3];
            CSurfaceId sid = ((const CSurfaceId *)CarAt<CContactList *>(this, 0x200)->ids)[idx];
            int b = sid.Type();
            if ((b >= 0 && b <= 0xB) || (b >= 0xC && b <= 0x14) || sid.Type() == 0x26)
                *(CSurfaceId *)(W + 0xB0) = sid;
            float len = dir.Length();
            *(CVec4 *)(W + 0x10) = MvpAdd(top[w], dir * (dist / len));
            *(float *)(W + 0x64) = (topY[w] - dist) + *(float *)(W + 0x50);
        } else {
            float r = *(float *)(W + 0x50);
            W[0xB3] = 0;
            W[0xB4] = 0;
            *(CVec4 *)(W + 0x10) = Vec4Sub(*(CVec4 *)W, m_matrix->row[1] * r);
            *(CVec4 *)(W + 0x20) = m_matrix->row[1];
        }
    }
    CarAt<unsigned short>(this, 0x1160) = CarAt<unsigned short>(this, 0x8D0);
    float best = 1000.0f;
    CVec4 seg[2];
    seg[0] = m_matrix->row[3];
    seg[1] = seg[0];
    seg[1].y = m_matrix->row[3].y - 30.0f;
    CarAt<float>(CarAt<char *>(this, 0xCC4), 0x49C) = 9999.0f;
    for (int i = 0; i < CarAt<CContactList *>(this, 0x200)->count; i++) {
        float t, u, v;
        if (IntersectSegmentTriangle(seg, &CarAt<CContactList *>(this, 0x200)->tris[i].row[0],
                                     &CarAt<CContactList *>(this, 0x200)->tris[i].row[1],
                                     &CarAt<CContactList *>(this, 0x200)->tris[i].row[2], &t, &u, &v) && t < best) {
            best = t;
            CarAt<float>(CarAt<char *>(this, 0xCC4), 0x49C) = t * 30.0f;
            CarAt<CRow3>(CarAt<char *>(this, 0xCC4), 0x490) =
                *(const CRow3 *)&CarAt<CContactList *>(this, 0x200)->tris[i].row[3];
            CarAt<unsigned short>(this, 0x1160) = (unsigned short)CarAt<CContactList *>(this, 0x200)->ids[i];
        }
    }
    CarAt<char>(this, 0x1352) = 1;
}


// UpdateSuspension 0x123FD0 (annotated below SuspensionStep). Suspension and wheels. Per wheel on the ground (+0x8D3): a spring/damper force along the contact normal from the
// compression (stiffness +0xCA8/+0xCB8, damping +0xCA4/+0xCB4, travel +0xCAC/+0xCBC; the velocity term divides by
// 1.2 * dt when the 0x4D617E flag is set), penetration below a quarter of the travel pushes the car out (+0x130,
// averaged) and becomes a contact impulse along the car's up row (0x106720, averaged over the hit wheels); a crashed
// car's hard front-wheel landing (impulse > 2000) feeds the part-damage object at +0xCC4 +0x300 (0x12C670, 0x12E450,
// AddHit 0x12F9B0, 0x12E4D0); a crashed car's tyres drag against the direction of travel (0x1248EA). Airborne
// wheels droop. Then each wheel's spin and its model matrix (front wheels steered by +0x1164 degrees, state-2
// wheels tilted 20 degrees about z, then scaled).
#include "physics/partfx.h"         // CPartDyn / CPartFx (the part-damage object at +0xCC4 +0x300), AddHit
#include "render/water.h"           // NormaliseLook 0x40AE0
// The spin/scale view of a wheel record (c + 0x878 + w * 0xC0). Must be a struct: indexed floats give other loop code.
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
// The sine as the game computes it: P(x2) * (x2 * x) + x (0x124C3F, 0x124DF4).
// `x` must be a reference here: it decides the order of the factors of `dt * rate` in SuspensionStep.
static inline float SinSeries(float x2, const float &x)
{
    return (((((x2 * 1.589691e-10f - 2.505076e-08f) * x2 + 2.7557314e-06f) * x2 - 0.0001984127f) * x2
             + 0.008333334f) * x2 - 0.16666667f) * (x2 * x) + x;
}
static inline float WheelSinPoly(float x)
{
    return SinSeries(x * x, x);
}
// The angle must go through a vector member, as in 0x1792F0 and 0x117520: a plain float is squared with other registers.
static inline float SteerSin(float angle)
{
    CVec4 v;
    v.z = angle;
    return SinSeries(v.GetZ() * v.GetZ(), angle);
}
#include "core/vec4init.h"
extern CVec4F g_debrisScaleA;           // 0x0040AF40 (also declared in src/physics/partdamage.cpp)
extern CVec4F g_debrisScaleB;           // 0x0040AF50
struct CWheelBlock { char b[0xC0]; };       // one wheel record (this + 0x820 + w * 0xC0)
// ImpactVehicleDeform 0x12FA40 (src/physics/partdamage.cpp) as the game expands it in SuspensionStep: the same statements.
static __forceinline void SpawnDebrisPieceInl(SPartPoseDyn *damage, int c, CPartDyn *D, CVehicle *car, SPartOwner *def, unsigned __int64 id,
                                              int two, int one, const CVec4 *at, const CVec4 *dir, float dist, bool one2)
{
    D->m_pose = damage;
    if (!damage)
        return;
    D->m_owner = def;
    if (!def)
        return;
    D->m_model = (SPartModelDyn *)D->m_owner->m_model;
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
    float height = *(float *)((char *)def->m_model + 0xE88) - *(float *)((char *)def->m_model + 0xE98);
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
    D->m_hitStrength = dist;
    CarAt<CVehicle *>(D, 0x1C) = car;
    CarAt<unsigned __int64>(D, 0x8) = id;
    CarAt<int>(D, 0x188) = 0;
    // case 1 must keep its own label although the default does the same.
    switch (CarAt<int>(D, 0x38)) {
    case 1:
        D->m_hitStrength *= 0.00015625f;
        break;
    case 2:
        D->m_hitStrength *= 0.00020833334f;
        break;
    case 0:
        D->m_hitStrength *= 0.0003125f;
        break;
    default:
        D->m_hitStrength *= 0.00015625f;
        break;
    }
    if (CarAt<char>(D, 0x46))
        D->m_hitStrength *= 1.5f;
    const CMatrix *om = (const CMatrix *)D->m_owner;
    CMatrix inv;
    inv.row[0].v = om->row[0].v;
    inv.row[1].v = om->row[1].v;
    inv.row[2].v = om->row[2].v;
    inv.row[3].v = om->row[3].v;
    NormaliseLook(&inv);
    D->m_hitPos = TransformPoint(inv, *at);
    *(CVec4 *)D->m_hitDir = TransformDirection(inv, d);
    for (int i = 0; i < CarAt<signed char>(D->m_owner->m_model, 0xC); i++)
        D->m_wearBefore[i] = D->m_pose->m_f90[i];
    if (D->m_hitStrength > 5.0f)
        D->WearByHit(D->m_hitStrength);
    CVec4 *hd = (CVec4 *)D->m_hitDir;
    if (D->IsRoofHit()) {
        CarAt<float>(D, 0x17C) = CarAt<float>(D, 0x24) * D->m_hitStrength;
    } else {
        float mag17c = D->m_hitStrength;
        hd->v = _mm_mul_ps(hd->v, _mm_load1_ps(&mag17c));
        if (CarAt<char>(D, 0x46))
            *hd *= g_debrisScaleB;
        else
            *hd *= g_debrisScaleA;
        if (1.52587890625e-05f > D->m_hitStrength)      // 1/65536 (0x384208)
            return;
        if (IsNearZero(*hd))
            return;
        hd->Normalise();
        if (CarAt<int>(D->m_model, 0xAC0)) {
            ((CPartFx *)D)->NearestParts(&D->m_hitPos, (char *)&D->m_nearestPartA, (char *)&D->m_nearestPartB, &D->m_nearestDist);
            D->ClearOpposedHit(D->m_nearestPartA);
            D->ClearOpposedHit(D->m_nearestPartB);
        }
    }
    if (CarAt<float>(D, 0x24) <= 1.0f)
        CarAt<float>(D, 0x24) = 3.0f;
    D->m_hitStrength *= 0.0125f;
    D->m_hitStrength = ClampF(D->m_hitStrength, 0.0f, 1.0f);
    D->m_180 = D->m_hitStrength;
    if (!one2) {
        float lim = g_frameTime * 20.0f;
        if (D->m_hitStrength > lim) {
            AddHit(D->m_hitDir, D, &D->m_hitPos, D->m_hitStrength - lim);
            D->m_hitStrength = lim;
        }
    }
    D->WorkInHit();
}
__forceinline void CVehicle::SuspensionStep(float dt)
{
    char *c = (char *)this;
// The wheel record, seen from its contact normal at +0x840. Must be indexed at every use, not walked with a pointer.
#define N ((char *)&((CWheelBlock *)((char *)this + 0x840))[w])
#define y0 (*(float *)(N + 0x40))
#define y1 (*(float *)(N + 0x44))
#define pos (*(CVec4 *)(N - 0x20))
    int w;                              // must be one counter for all three wheel loops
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
    CVec4 imp[6];                       // one per wheel, up to six (see CollideWheels)
    CVec4 lp;                           // the wheel mount, lifted to the spring's top (both loops)
    CMatrix t;                          // the wheel model's scale (last loop)
    if (m_numWheels <= 0)
        return;
    const CVec4 *up = (m_matrix ? m_matrix : 0)->row + 1;   // the null test has no effect: it only changes the registers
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
                    lp = nrm * p;       // must go through lp, though it is no wheel mount here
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
                // (0.75 * travel) the force is scaled by (1 - t) * 2.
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
                // The impulse goes along the car's up row, not along the wheel's contact normal (0x1243AD).
                float j = ContactImpulse((CImpulseBody *)this, up, &pos, &v, 0.0f, &imp[w]);
                if (j > 0.0f) {
                    N[0x94] = 1;
                    hits++;
                    // 0x1243DB: a crashed car's hard landing on a front wheel damages the parts.
                    if (CarAt<char>(this, 0x210) && CarAt<char>(this, 0x215) == 1 && w < 2 && j > 2000.0f) {
                        unsigned __int64 id = *(unsigned __int64 *)(CarAt<char *>(this, 0x13F4) + 0x1970);
                        SpawnDebrisPieceInl(CarAt<SPartPoseDyn *>(this, 0xCC4), 0, (CPartDyn *)(CarAt<char *>(this, 0xCC4) + 0x300), this,
                                            CarAt<SPartOwner *>(this, 0xCC0), id, 2, 2, &pos, &nrm, j * 0.5f, false);
                    }
                }
            }
            // 0x1248EA: the wreck's tyre friction. A crashed car (+0x210) whose wheels are not all gone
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
                    // Must stay double arithmetic with float literals.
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
                y0 = rest - travel * 0.75f;     // must be written out again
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
            CVec4 &force = imp[w];          // must be declared before W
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
        // Must be indexed at every use, not a pointer local.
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
        if (w & 1) {                    // odd wheels are mirrored; each arm must set the whole vector
            sc.x = pf->scaleX;
            sc.y = pf->scaleY;
            sc.z = 0.0f - pf->scaleY;
        } else {
            sc.x = pf->scaleX;
            sc.y = pf->scaleY;
            sc.z = pf->scaleY;
        }
        CVec4 *r0 = &wm->row[0];        // row pointers keep the stores in this order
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
        // 0x124F53: a state-2 wheel is tilted 20 degrees about z.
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

// FUNCTION: 0x00123fd0 ?UpdateSuspension@CVehicle@@QAEXM@Z
// The body must stay in a forceinline member: CONV_STACK_THIS would make every use read `this` from the stack again.
void CVehicle::UpdateSuspension(float dt)
{
    CONV_STACK_THIS();
    SuspensionStep(dt);
}

#define g_scoreRacers IN_OBJECT(g_world, 0x12b7a8, char (*)[])       // 0x0073A1A8 racer pointers
#define g_racerSlotCars IN_OBJECT(g_world, 0x3c98c, char (*)[])     // 0x0064B38C g_racerSlots[i].m_object (stride 0x30)
// The session mode's vtable as an interface with no definitions (slot 25 = +0x64: the scrape/contact event).
struct CMvpModeSlots
{
    virtual void S0(); virtual void S1(); virtual void S2(); virtual void S3(); virtual void S4();
    virtual void S5(); virtual void S6(); virtual void S7(); virtual void S8(); virtual void S9();
    virtual void S10(); virtual void S11(); virtual void S12(); virtual void S13(); virtual void S14();
    virtual void S15(); virtual void S16(); virtual void S17(); virtual void S18(); virtual void S19();
    virtual void S20(); virtual void S21(); virtual void S22(); virtual void S23(); virtual void S24();
    virtual void S25(int kind, int obj, void *car, float scale);
};
// The crash record 0x11AEF0 builds on its stack for 0x10DD20 (passed in ESI through 0x10DCA0's zeroA).
struct CMvpWallCrash
{
    char kind;          // +0 1
    char b1;            // +1 0
    char pad[2];
    int  surface;       // +4 the contact surface's low byte
    int  z8;            // +8
    int  zC;            // +C
};

// FUNCTION: 0x0011aef0 ?DoDrivingWorldCollision@CVehicle@@
// Body contact of a driven car: the contact triangles (+0x200 list) and, for a player's car, its extra triangles
// (+0x1590, count +0x3A50, surface 0x20) are clipped against the body box (AddContactTriangle 0x11AC30).
// Hits on steep faces (countSteep, misnamed: see CContactAccum) are a scrape along a wall: kind 1 at +0x198, point +0x160
// at a third of the box height, normal +0x170, push-out (+0x130) by the smallest box overlap, loss of speed, friction
// (+0x194) and the crash test. With only ground hits it is kind 2, with the impulse in +0x194. Returns countSteep.
//
// ONLY-MATCHING: the volatile store of countSteep, the volatile last read, and the tests whose arms are equal. The mass in
// `fr` must be read through `this`, and the vector `tg` through c, not through n.
int CVehicle::DoDrivingWorldCollision()
{
    char *c = (char *)this;
    CMvpModeSlots *mode = *(CMvpModeSlots **)((char *)g_session + 0x1B8);
    if (!(CarAt<unsigned char>(c, 0x1353) & 5)) {
        int i = 0;                      // must be set first and used as the counts' zero
        CContactAccum acc;
        char *racer = CarAt<char *>(c, 0x13F4);
        char *self = (CarAt<int>(racer, 0x1920) != 0) ? 0 : c;
        acc.m = CarAt<CMatrix>(c, 0x70);
        acc.type = 0;
        CVec4 zero;
        zero.v = _mm_setzero_ps();
        acc.sumSteep = zero;
        acc.sumFloor = zero;
        acc.nFloor = zero;
        acc.nLo = zero;
        acc.nHi = zero;
        acc.pad90[0] = zero;
        acc.pad90[1] = zero;
        acc.box = CarAt<CAabb>(c, 0x1D0);
        *(MATCH_VOLATILE int *)&acc.countSteep = i;      // the game loads the count again behind the loop
        acc.countFloor = i;
        acc.car = this;
        for (; i < *CarAt<int *>(c, 0x200); i++)
            AddContactTriangle(this, (const CContactTri *)(CarAt<char **>(c, 0x200)[1] + i * 0x40),
                               ((unsigned short **)CarAt<char **>(c, 0x200))[2][i], &acc);
        // equal arms: they only give the count its register
        if (self && ((int)self > (int)c ? CarAt<int>(self, 0x3A50) : CarAt<int>(self, 0x3A50)) > 0) {
            // Must be this union, as in CContactAccum::surface: it is stored as a 16-bit value.
            union { unsigned short w; struct { unsigned short type : 8, flags : 8; }; } surf;
            surf.w = 0x20;
            int before = acc.countSteep;
            CONV_EXPOSE(surf);
            for (int i = 0; i < CarAt<int>(self, 0x3A50); i++)
                AddContactTriangle(this, (const CContactTri *)(self + 0x1590 + i * 0x40), surf.w, &acc);
            if (acc.countSteep > before) {
                CVec4 &f = CarAt<CVec4>(c, 0xF0);
                float mass = CarAt<float>(c, 0x1F0);
                float k = -1000.0f;
                // Both factors must be named locals.
                CVec4 t;
                t.v = _mm_mul_ps(_mm_mul_ps(CarAt<CVec4>(c, 0xC0).v, _mm_load1_ps(&mass)), _mm_load1_ps(&k));
                f.v = _mm_add_ps(f.v, t.v);
            }
        }
        CarAt<int>(c, 0x198) = 0;
        if (acc.countSteep != 0) {
            CVec4 s;
            // Horizontal wall direction: nLo + nHi, or the one facing the car's right row when they cancel.
            CVec4 dir = MvpAdd(acc.nLo, acc.nHi);
            if (dir.Dot(dir) < 2.3283064e-10f) {
                if (0.0f > m_matrix->row[0].Dot(acc.nHi))
                    dir = acc.nLo;
                else
                    dir = acc.nHi;
            }
            acc.sumSteep = acc.sumSteep * (1.0f / (float)acc.countSteep);
            dir.y = 0.0f;
#pragma inline_depth(0)
            dir.Normalise();
#pragma inline_depth()
            CVec4 &pt = CarAt<CVec4>(c, 0x160);
            pt = acc.sumSteep;
            CarAt<float>(c, 0x164) = (CarAt<float>(c, 0x1D4) - CarAt<float>(c, 0x1E4)) * 0.33f + CarAt<float>(c, 0x1E4);
#pragma inline_depth(0)
            pt.v = TransformPoint(*m_matrix, pt).v;     // must be a call here
#pragma inline_depth()
            CVec4 &n = CarAt<CVec4>(c, 0x170);
            n = dir;
            CarAt<float>(c, 0x194) = 0.0f;
            CarAt<unsigned short>(c, 0x190) = acc.surface;
            CarAt<int>(c, 0x198) = 1;
            CVec4 row0 = m_matrix->row[0];
            CVec4 row2 = m_matrix->row[2];
            s = acc.sumSteep;
            float pen = Abs(s.x - CarAt<float>(c, 0x1D0));
            pen = MinF(pen, Abs(s.x - CarAt<float>(c, 0x1E0)));
            pen = MinF(pen, Abs(s.z - CarAt<float>(c, 0x1D8)));
            pen = MinF(pen, Abs(s.z - CarAt<float>(c, 0x1E8)));
            float a = dir.Dot(row0);
            float b = dir.Dot(row2);
            CVec4 v;
            // a and b must be named locals, and the row 2 product must come first.
            v.v = _mm_add_ps(_mm_mul_ps(row2.v, _mm_load1_ps(&b)), _mm_mul_ps(row0.v, _mm_load1_ps(&a)));
            if (v.Dot(v) < 2.3283064e-10f)
                return 0;
            n = v;
            n.Normalise();
            CVec4 &push = CarAt<CVec4>(c, 0x130);
            push = MvpAdd(push, v * (pen * 1.5f));
            float along = Abs(dir.Dot(CarAt<CVec4>(c, 0xC0)));
            float head = Abs(dir.Dot(row2));
            CVec4 &vel4 = CarAt<CVec4>(c, 0xB0);
            if (Abs(head) > 0.707f) {
                float k = 1.0f - (head - 0.707f) * 0.1f;
                CVec4 t = vel4 * k;
                vel4.x = t.x; vel4.y = t.y; vel4.z = t.z;
                vel4.w *= k;
            }
            if (self) {
                CVec4 t = vel4 * CarAt<float>(self, 0x13A8);
                vel4.x = t.x; vel4.y = t.y; vel4.z = t.z;
                float w = CarAt<float>(self, 0x13A8);       // the factor is loaded first
                w *= vel4.w;
                vel4.w = w;
                if (CarAt<int>(self, 0x14C8) == -1)
                    CarAt<float>(c, 0x1434) *= -1.0f;
            } else if (!CarAt<char>(c, 0x153E)) {
                CVec4 t = vel4 * 0.99f;
                vel4.x = t.x; vel4.y = t.y; vel4.z = t.z;
                vel4.w *= 0.99f;
            }
            s = acc.sumSteep;
            CVec4 point;
            CVec4 imp;
            CVec4 pv;
            point.v = TransformPoint(*m_matrix, s).v;
            pv.v = ((CPlayerCar *)this)->VelocityAt(&point).v;
            float jm = ContactImpulse((CImpulseBody *)this, &n, &point, &pv, 0.0f, &imp) / CarAt<float>(c, 0x1F0);
            if (jm > 0.0f) {
                float spd = MinF(CarAt<float>(c, 0xBC), 89.408f);
                float g = MinF(0.9f, along * 1.75f);
                float fr = ((1.0f - spd * 0.011184681f) * 0.9f + (1.0f - g)) * jm * CarAt<float>(this, 0x1F0) * 0.175f;
                CVec4 tg = CarAt<CVec4>(c, 0x170);      // = n, but must be reached from c
                CarAt<float>(c, 0x194) = fr;
                float d = m_matrix->row[1].Dot(tg);
                tg.v = _mm_sub_ps(tg.v, (m_matrix->row[1] * d).v);
                tg.Normalise();
                if (CarAt<float>(c, 0x1404) > 0.1f) {
                    CVec4 &f = CarAt<CVec4>(c, 0x110);
                    f = MvpAdd(f, tg * fr);
                } else {
                    ApplyForceCapped((CCarForceView *)this, point, tg * fr);
                }
            }
            CMvpWallCrash rec;          // must be declared outside its if
            bool crash;
            if (g_game.IsCrashMode())
                crash = jm > CarAt<float>(c, 0x1534) * 10.0f && head > CarAt<float>(c, 0x1534) * krFlipGlancing;
            else
                crash = CarAt<char>(c, 0x190) != 0x20 && !(CarAt<unsigned char>(c, 0x1353) & 8)
                        && jm > CarAt<float>(c, 0x1534) * krFlipImpactHigh && head > CarAt<float>(c, 0x1534) * 0.707f;
            if (CarAt<int>(CarAt<char *>(c, 0x13F4), 0x1920) != 2 && crash) {
                unsigned short sf = CarAt<unsigned short>(c, 0x190);
                rec.b1 = 0;
                rec.kind = 1;
                rec.surface = sf & 0xFF;
                rec.z8 = 0;
                rec.zC = 0;
                // equal arms: they only keep sf in its register
                if ((int)sf > 0)
                    CarAt<unsigned char>(CarAt<char *>(c, 0x13F4), 0x15CC) = (unsigned char)((sf >> 15) & 1);
                else
                    CarAt<unsigned char>(CarAt<char *>(c, 0x13F4), 0x15CC) = (unsigned char)((sf >> 15) & 1);
                CrashStartRacer(this, CarAt<signed char>(CarAt<char *>(c, 0x13F4), 0x19BC), 0, (int)&rec);
                return acc.countSteep;
            }
            CVec4 rel;
            rel.v = _mm_sub_ps(CarAt<CVec4>(c, 0x150).v, point.v);
            if (CarAt<char>(c, 0x211) == 1 && n.Dot(rel) >= 0.0f) {
                racer = CarAt<char *>(c, 0x13F4);
                int slot = CarAt<signed char>(racer, 0x19BC);
                int other = CarAt<int>(racer, 0x1650);
                char *o = other != -1 ? ((char **)g_scoreRacers)[other] : 0;
                if (o && (o[0x162E + slot] || o[0x1628 + slot])) {
                    mode->S25(2, *(int *)(g_racerSlotCars + CarAt<signed char>(o, 0x19BC) * 0x30), c, 1.0f);
                    return acc.countSteep;
                }
            }
            return acc.countSteep;
        }
        if (acc.countFloor != 0) {
            acc.sumFloor = acc.sumFloor * (1.0f / (float)acc.countFloor);
            CarAt<int>(c, 0x198) = 2;
            CarAt<CVec4>(c, 0x160) = TransformPoint(*m_matrix, acc.sumFloor);
            CarAt<CVec4>(c, 0x1A0) = CarAt<CVec4>(c, 0x160);
            CarAt<CVec4>(c, 0x1B0) = CarAt<CVec4>(c, 0x160);
            CVec4 &n = CarAt<CVec4>(c, 0x170);
            n = acc.nFloor;
            n.Normalise();
            CarAt<unsigned short>(c, 0x190) = acc.surface;
            CVec4 vel;
            vel.v = ((CPlayerCar *)this)->VelocityAt(&CarAt<CVec4>(c, 0x160)).v;
            CVec4 imp;
            CarAt<float>(c, 0x194) = ContactImpulse((CImpulseBody *)this, &n, &CarAt<CVec4>(c, 0x160), &vel, 0.0f, &imp);
            return acc.countSteep;
        }
        return *(MATCH_VOLATILE int *)&acc.countSteep;   // always 0 here, but must be this read, not `return 0`
    }
    CarAt<int>(c, 0x198) = 0;
    return 0;
}

struct CRaceProgress;
void ScoreShuntAward(CRaceProgress *p);     // 0x00197AD0 (score/score.cpp)

// Car fields: +0xB0 velocity (w = speed +0xBC), +0xC0 velocity direction, +0xD0 angular velocity, +0xE0 angular
// momentum, +0xF0 force and +0x100 torque accumulators, +0x1F0 mass, +0x24 inverse yaw inertia; pad/drive state
// +0x1400 throttle, +0x1404 brake, +0x1408 steer, +0x1414 raw accelerate; +0x1164 front wheel angle (degrees),
// +0x1520 drive force (engine 0x121560), +0x1524 powerslide state (0 none, 1 left, 2 right), +0x142C slide time,
// +0x1440 slide blend; the gearbox/engine block at +0x1448 (CListCursor: gear +0x80, gear count +0x84).
// Wheel records (0xC0 each from +0x820): +0x870 radius, +0x874 drive torque, +0x87C spin rate, +0x894 rest height,
// +0x8D3 contact; wheel mounts (matrices) at +0xCC8[i].

// GetDrivingControls must call CVec4::Dot (0x13C60) here, not expand it: this wrapper under inline_depth(0) does that.
#pragma inline_depth(0)
static __forceinline float SlotDotOutOfLine(const CVec4 &a, const CVec4 &b) { return a.Dot(b); }
#pragma inline_depth()

// True when the rival's distance record at `at` (+0x1598 or +0x1690 of the racer +0x1198 points to) is set and not passed
// by more than `slack`. Must read +0x1198 again for each compare.
static __forceinline bool InGap(const char *racer, int at, float slack)
{
    if (0.0f > FAT(float, FAT(char *, racer, 0x1198), at))
        return false;
    if (FAT(float, FAT(char *, racer, 0x1198), 0x10DC) > FAT(float, FAT(char *, racer, 0x1198), at) + slack)
        return false;
    return true;
}
// How far the gap still is from its far end: 1 at `edge`, 0 at `edge` + `span`.
static __forceinline float GapShare(float edge, const float &span, const float &gap) { return 1.0f - (gap - edge) / span; }
// The gearbox shifts by itself. Must return an int.
static __forceinline int AutoBox(const char *racer) { return FAT(int, racer, 0x179C) == 0; }
// A float field read by value: the compiler then loads it before the other factor.
static __forceinline float FieldValue(const float &v) { return v; }

// FUNCTION: 0x0011ecf0 ?GetDrivingControls@CCarSlot9Base@@UAEXXZ
// Turns the controls into what the car does this frame, after the pad was read: the steering lock against speed and the
// rival gap (+0x137C/+0x1384/+0x13C0), the gear direction (+0x14C8: -1 reverse, 0 neutral, 1.. forward) and manual
// shifts, the start-line launch (+0x1446), the limit on the change of steer per frame (+0x1408 from the last +0x1424,
// at most +0x1388), the wheel angle +0x1164, the drive force +0x1520 from the engine, and the powerslide's start
// (+0x1524) and blend (+0x1440).
//
// Must stay: stores and calls written out in both arms of an if, and fields read again rather than kept in locals.
void CCarSlot9Base::GetDrivingControls()
{
    char *c = (char *)this;
    float mph = FAT(float, c, 0xBC) * 2.2374146f;
    float a = FAT(float, c, 0x13E0);
    float b = FAT(float, c, 0x13E8);
    float cc = FAT(float, c, 0x13E4);
    MATCH_VOLATILE int slide = 0;
    bool nearB = false;
    bool nearA = false;
    bool useAlt = false;
    float spd = FAT(float, c, 0xBC);
    if (c[0x215] != 3) {
        char *racer = FAT(char *, c, 0x13F4);
        if (!InGap(racer, 0x1598, cc)) {
            a *= 0.6f;
            cc *= 0.6f;
            nearA = InGap(FAT(char *, c, 0x13F4), 0x1690, cc);
            if (nearA) {
                useAlt = true;
                b *= krSteerShareC;
            }
        } else {
            nearA = true;
        }
        char contact = c[0x212];
        if (!contact) {
            if (!useAlt)
                nearB = InGap(FAT(char *, c, 0x13F4), 0x1598, a);
            else
                nearB = InGap(FAT(char *, c, 0x13F4), 0x1690, a);
        }
        if (nearA && !contact) {
            if (nearB)
                FAT(float, c, 0x137C) = FAT(float, c, 0x13E8);
            else {
                float share;                // the call must stand in each arm
                if (!useAlt)
                    share = GapShare(FAT(float, racer, 0x1598) + a, cc - a, FAT(float, racer, 0x10DC));
                else
                    share = GapShare(FAT(float, racer, 0x1690) + a, cc - a, FAT(float, racer, 0x10DC));
                char *t = FAT(char *, c, 0x13F8);
                FAT(float, c, 0x137C) = (b - FAT(float, t, 0x14C)) * share + FAT(float, t, 0x14C);
            }
            FAT(float, c, 0x1384) = FAT(float, c, 0x13EC);
            FAT(float, c, 0x13C0) = FAT(float, c, 0x13F0);  // must be stored in each arm
            goto haveLock;
        }
    }
    {
        char *t = FAT(char *, c, 0x13F8);
        FAT(float, c, 0x137C) = FAT(float, t, 0x14C);
        FAT(float, c, 0x1384) = FAT(float, t, 0x154);
        FAT(float, c, 0x13C0) = FAT(float, t, 0x190);
    }
haveLock:
    char *racer = FAT(char *, c, 0x13F4);
    if (FAT(int, racer, 0x179C) == 1) {
        if (c[0x1446]) {
            FAT(float, c, 0x1404) = 0.0f;
            FAT(float, c, 0x1400) = 1.0f;
            FAT(float, c, 0x1414) = 1.0f;
            if (c[0x215] != 3 && g_worldTime - FAT(float, racer, 0x1350) > 3.0f)
                c[0x1446] = 0;
        }
        int g = FAT(int, c, 0x14C8);
        if (g <= 1 && FAT(int, c, 0x14A4) == 0) {
            const CMatrix *m = ((CVehicle *)this)->m_matrix;
            CVec4 v;
            v.v = FAT(CVec4, c, 0xB0).v;
            float fwd = SlotDotOutOfLine(v, m->row[2]);
            if (g != -1 && FAT(float, c, 0x1404) > FAT(float, c, 0x1400) && FAT(float, c, 0x1404) > 0.1f && 0.5f > fwd
                && !c[0x1446]) {
                FAT(int, c, 0x14C8) = -1;
                FAT(int, c, 0x14A4) = 1;
                FAT(float, c, 0x14A0) = g_k39B2B0;
            } else if (g != 1 && FAT(float, c, 0x1400) > FAT(float, c, 0x1404) && FAT(float, c, 0x1400) > 0.1f
                       && fwd > -10.5f) {
                FAT(int, c, 0x14C8) = 1;
                FAT(int, c, 0x14A4) = 1;
                FAT(float, c, 0x14A0) = g_k39B2B0;
            } else if (g == 0 && FAT(float, c, 0xBC) > 0.1f) {
                FAT(float, c, 0x1404) = 1.0f;
            }
        }
        if (FAT(int, c, 0x14B8) != 0) {
            if (c[0x13FC] & 1) {
                if (FAT(int, c, 0x14C0) == 0) {
                    ((CListCursor *)(c + 0x1448))->Next();
                    FAT(int, c, 0x14C0) = 1;
                }
            } else
                FAT(int, c, 0x14C0) = 0;
            if (c[0x13FC] & 2) {
                if (FAT(int, c, 0x14C4) == 0) {
                    ((CListCursor *)(c + 0x1448))->Prev();
                    FAT(int, c, 0x14C4) = 1;
                }
            } else
                FAT(int, c, 0x14C4) = 0;
        }
    } else if (c[0x215] != 3) {
        // Countdown: the launch. Throttle held through the last second and released/re-pressed at "go" sets +0x1446.
        float left = FAT(float, racer, 0x1350) - g_worldTime;
        if (FAT(float, c, 0x1404) > 0.5f)
            c[0x1528] = 1;
        if (c[0x1528] && FAT(float, c, 0x1400) < 0.5f && FAT(float, c, 0x1400) < FAT(float, c, 0x141C))
            c[0x1528] = 0;
        if (left <= 1.0f && left >= krHalfPedal) {
            if (c[0x1528])
                c[0x152A] = c[0x1529] != 0;
            else
                c[0x152A] = 0;
        }
        if (left < 0.5f) {
            if (c[0x152A] && !c[0x152B]) {
                if (FAT(float, c, 0x1400) < g_k3A69B4)
                    c[0x152B] = 1;
            } else if (c[0x152A] && c[0x152B] && FAT(float, c, 0x1400) > 0.8f) {
                if (!c[0x1446])
                    ScoreShuntAward((CRaceProgress *)(racer + 0x10D0));
                c[0x1446] = 1;
            }
        }
        FAT(int, c, 0x14A8) = 1;
        FAT(int, c, 0x14C8) = c[0x1528] != 0;
        float *vel = &FAT(float, c, 0xB0);
        vel[0] = 0.0f;
        vel[1] = 0.0f;
        vel[2] = 0.0f;
        vel[3] = 0.0f;
    }
    if (FAT(int, c, 0x14C8) < 0) {
        float t = FAT(float, c, 0x1404);
        FAT(float, c, 0x1404) = FAT(float, c, 0x1400);
        FAT(float, c, 0x1400) = t;
    }
    float lock = FAT(float, c, 0x1384) - (spd - FAT(float, c, 0x1380)) * 1.4f;
    if (lock < FAT(float, c, 0x1378))
        lock = FAT(float, c, 0x1378);
    if (lock > FAT(float, c, 0x137C))
        lock = FAT(float, c, 0x137C);
    if (FAT(float, c, 0x1408) > FAT(float, c, 0x1424)) {
        float d = FAT(float, c, 0x1408) - FAT(float, c, 0x1424);
        if (d > FAT(float, c, 0x1388))
            FAT(float, c, 0x1408) = FAT(float, c, 0x1424) + FAT(float, c, 0x1388);
    } else {
        float d = FAT(float, c, 0x1408) - FAT(float, c, 0x1424);
        if (d < 0.0f - FAT(float, c, 0x1388))
            FAT(float, c, 0x1408) = FAT(float, c, 0x1424) - FAT(float, c, 0x1388);
    }
    if (nearA && nearB)
        FAT(float, c, 0x1408) = c[0x153C] ? 1.0f : -1.0f;
    float turn = FAT(float, c, 0x1408);
    turn *= lock;
    FAT(float, c, 0x1164) = 0.0f - turn;
    CGearbox *gearbox = (CGearbox *)(c + 0x1448);   // must be declared here, not at the top
    if (FAT(float, c, 0x9FC) > FAT(float, c, 0xABC))
        FAT(float, c, 0x1520) = gearbox->Step(FAT(float, c, 0x1400) - FAT(float, c, 0x1404), FAT(float, c, 0x9FC),
                                              c[0x13FC] & 4, AutoBox(FAT(char *, c, 0x13F4)));
    else
        FAT(float, c, 0x1520) = gearbox->Step(FAT(float, c, 0x1400) - FAT(float, c, 0x1404), FAT(float, c, 0xABC),
                                              c[0x13FC] & 4, AutoBox(FAT(char *, c, 0x13F4)));
    if (c[0x13FC] & 4)
        c[0x1444] = 1;
    else
        c[0x1444] = 0;
    if (c[0x1444] && FAT(float, c, 0x1520) < 0.0f && gearbox->m_gear == gearbox->m_count
        && spd < FAT(float, c, 0x13D4) * 0.44704f)
        FAT(float, c, 0x1520) *= -0.5f;
    if (FAT(float, c, 0x13D4) * 0.44704f < spd)
        FAT(float, c, 0x1520) = 0.0f;
    float k = (FAT(float, c, 0x13C8) - 1.0f) / (130.0f - FAT(float, c, 0x13C4));
    float brakeTh = (1.0f - FieldValue(FAT(float, c, 0x13C4)) * k) + k * mph;
    FAT(int, c, 0x14A8) = 0;
    brakeTh = MaxF(0.1f, brakeTh);
    if (FAT(int, FAT(char *, c, 0x13F4), 0x134C) != 3
        && (brakeTh < FAT(float, c, 0x1404) || (FAT(float, c, 0x1400) > g_k3A69B4 && FAT(float, c, 0x1404) > g_k3A69B4)))
        slide = 1;
    float blend;
    int st = FAT(int, c, 0x1524);
    if (st == 2 || st == 1) {
        const CMatrix *m = ((CVehicle *)this)->m_matrix;
        float side = Abs(FAT(CVec4, c, 0xC0).Dot(m->row[0]));
        float x = (1.0f - side /FAT(float, c, 0x13D0)) * (FAT(float, c, 0x1390) - FAT(float, c, 0x1394))
                  + FAT(float, c, 0x1394);
        x += FAT(float, c, 0x1404);
        FAT(float, c, 0x1440) = x;
        if (FAT(float, c, 0x1414) > 0.5f)
            FAT(float, c, 0x1440) = x - (FAT(float, c, 0x1414) - 0.5f);
        if (FAT(float, c, 0x1440) < FAT(float, c, 0x1394))
            FAT(float, c, 0x1440) = FAT(float, c, 0x1394);
        if (FAT(float, c, 0x1440) > FAT(float, c, 0x1390))
            FAT(float, c, 0x1440) = FAT(float, c, 0x1390);
        blend = FAT(float, c, 0x1440);
    } else
        blend = FAT(float, c, 0x1390);
    FAT(float, c, 0x1440) = (blend - FAT(float, c, 0x1430)) * g_frameTime + FAT(float, c, 0x1430);
    if (FAT(int, c, 0x1524) == 0) {
        float steer = Abs(FAT(float, c, 0x1408));
        if (steer > 0.9f && FAT(float, c, 0x1400) > 30.0f / spd)
            FAT(float, c, 0x1438) = g_frameTime + FAT(float, c, 0x1438);
        else
            FAT(float, c, 0x1438) = 0.0f;
        float th = ((1.5f - FAT(float, c, 0x1400)) - (spd - 43.0f) * 0.04f) + FAT(float, c, 0x13A0);
        if (th < g_k3A69B4)
            th = g_k3A69B4;
        int held = spd > 43.0f && FAT(float, c, 0x1438) > th;
        if (slide || held) {
            if (FAT(float, c, 0x1408) > 0.1f) {
                FAT(int, c, 0x1524) = 2;
                FAT(float, c, 0x142C) = 0.0f;
                FAT(float, c, 0x1430) = FAT(float, c, 0x1390);
            } else if (FAT(float, c, 0x1408) < -0.1f) {
                FAT(int, c, 0x1524) = 1;
                FAT(float, c, 0x142C) = 0.0f;
                FAT(float, c, 0x1430) = FAT(float, c, 0x1390);
            }
        }
    } else {
        FAT(float, c, 0x1438) = 0.0f;
        FAT(float, c, 0x142C) += g_frameTime;
    }
    if (FAT(int, c, 0x14C8) == 0)
        FAT(float, c, 0x141C) = 0.0f;
    else
        FAT(float, c, 0x141C) = FAT(float, c, 0x1400);
    FAT(float, c, 0x1420) = FAT(float, c, 0x1404);
    FAT(float, c, 0x1424) = FAT(float, c, 0x1408);
    FAT(float, c, 0x1430) = FAT(float, c, 0x1440);
}

// The four trig values of a bicycle sub-step (wheel yaw sin/cos, steer sin/cos) as one vector built from a temporary.
struct CBicycleTrig : CVec4
{
    CBicycleTrig(float yaw, float steerRad)
    {
        x = Sin(yaw);
        y = Cos(yaw);
        z = Sin(steerRad);
        w = Cos(steerRad);
    }
};

// The front wheels' steer angle, degrees to radians.
static inline float SteerRadians(float deg) { return deg * g_k3A1248; }

// The front wheels' angle in degrees. Must be read as a member of a struct, not with CarAt.
struct CSteeredCar { char pad0[0x1164]; float m_steerAngle; };

// A matrix row times a scalar.
static __forceinline __m128 ScaleRow(__m128 v, float s) { return _mm_mul_ps(v, _mm_load1_ps(&s)); }

// 0x001066A0 (CPlayerCar::VelocityAt; GetPointVelocity in the PS2 prototype), which the game expands here: the velocity of
// the car's body at the world point p, m_velocityX + m_angVelocity x (p - position).
static __forceinline CVec4 PointVelocity(const CPlayerCar *car, const CVec4 &p)
{
    CVec4 turn;
    turn = Vec4Cross(car->m_angVelocity, Vec4Sub(p, ((const CCarEntity *)car)->GetPosition()));
    CVec4 r;
    r.v = _mm_add_ps(turn.v, *(const __m128 *)&car->m_velocityX);
    return r;
}

// FUNCTION: 0x0011c7c0 ?CPlayerCar_TyreBicycle@@YGXPAUCVehicle@@M@Z
// The tyre model at low speed (called only from ApplyDrivingForces). The car is treated as a bicycle in its own frame, in four
// sub-steps: front slip (at most 8 degrees) from the wheel angle, rear slip (at most 3 degrees) against the rear wheels'
// spin +0xABC, which +0x1520 * throttle drives and +0x138C * brake slows. Writes the force and torque, the rear spins,
// and the front wheels' free-rolling spins.
//
// The place of each declaration and the order of the statements must stay: both change the registers and the rounding.
void __stdcall CPlayerCar_TyreBicycle(CVehicle *car, float dt)
{
    char *c = (char *)car;
    const CMatrix *m = car->m_matrix;
    int backwards = m->row[2].Dot(CarAt<CVec4>(c, 0xB0)) < 0.0f;
    float inertia = CarAt<float>(c, 0x24);
    float invMass = 1.0f / CarAt<float>(c, 0x1F0);
    float h = dt * 0.25f;
    float yaw = 0.0f;
    ((CSteeredCar *)car)->m_steerAngle = 0.0f - CarAt<float>(c, 0x13B0) * CarAt<float>(c, 0x1408);
    CarAt<int>(c, 0x1524) = 0;
    float w0 = CarAt<CVec4>(c, 0xD0).Dot(m->row[1]);
    float w = w0;
    CVec4 lv;
    {
        CVec4 v;
        v = CarAt<CVec4>(c, 0xB0);
        lv.v = TransformDirection(*(const CMatrix *)(c + 0x70), v).v;
    }
    CVec2 vel(lv.x, lv.z);              // sideways / forward velocity, advanced by the four sub-steps
    const CVec2 vel0 = vel;
    CVec4 p;                            // the wheel mount, then its world position
    float slipMag;                      // the rear slip speed of the last sub-step
    // These must be declared here, not in the loop.
    float rlat = 0.0f, rlon = 0.0f;     // the rear axle's slip: sideways, lengthways
    float g = 0.0f;                     // the rear tyre's force at this slip
    float frl = 0.0f, frn = 0.0f;       // the rear tyre's force: sideways, lengthways
    float ff = 0.0f;                    // the front tyre's force
    for (int i = 0; i < 4; i++) {
        float steerRad = SteerRadians(((CSteeredCar *)car)->m_steerAngle) + yaw;
        CVec4 trig = CBicycleTrig(yaw, steerRad);
        // rx and front.x must be set to 0 between s and co: no code, but it decides the order of factors below.
        float s = trig.x;
        CVec2 front;                    // the front axle's velocity
        float rx = 0.0f;                // the rear axle's: sideways, forward
        front.x = 0.0f;
        float co = trig.y, ss = trig.z, cs = trig.w;
        float ns = 0.0f - s;
        float nss = 0.0f - ss;
        front.x = vel.x + co * w;
        front.y = vel.y + ns * w;
        rx = vel.x - co * w;
        float rz = vel.y - ns * w;
        float drive = CarAt<float>(c, 0x1520) * CarAt<float>(c, 0x1400);
        float engine = 0.0f;            // the engine's drag torque, off the throttle
        if (CarAt<float>(c, 0x1400) < 0.1f && CarAt<float>(c, 0xBC) > 1.0f)
            engine = ((CarAt<float>(c, 0x149C) * 9.549296f) / CarAt<float>(c, 0x1480)) * CarAt<float>(c, 0x13CC) * 0.5f;
        float tq;
        if (CarAt<float>(c, 0xABC) < 0.0f)
            tq = (CarAt<float>(c, 0x138C) * CarAt<float>(c, 0x1404) * 6000.0f + drive) - engine;
        else
            tq = (drive - CarAt<float>(c, 0x138C) * CarAt<float>(c, 0x1404) * 5000.0f) + engine;
        float spin = tq * h * 0.04f + CarAt<float>(c, 0xABC);
        CarAt<float>(c, 0xABC) = spin;
        rlat = rx * co + rz * ns;
        float wv = spin * CarAt<float>(c, 0xAB0);
        rlon = (rx * s + rz * co) - wv;
        slipMag = Sqrt(rlat * rlat + rlon * rlon);
        if (slipMag == 0.0f)
            slipMag = 1e-12f;
        float mc = MinF(CarAt<float>(c, 0x1F0), 2000.0f) * 16.0f;
        float ra = MinF(Abs(ATan2(slipMag, wv) * 57.29578f), krRestartDelay) * 0.33333334f;
        g = ra * mc;
        frl = 0.0f - rlat * g / slipMag;    // must stay two divisions
        frn = 0.0f - rlon * g / slipMag;
        CVec2 force;                    // the rear tyre's force
        force.x = s * frn + co * frl;
        force.y = ns * frl + co * frn;
        spin = CarAt<float>(c, 0xABC);
        float grab = frn * CarAt<float>(c, 0xAB0);      // the ground's torque on the wheel
        spin = spin - grab * h * 0.04f;
        float nfrl = 0.0f - frl;
        CarAt<float>(c, 0xABC) = spin;
        CarAt<float>(c, 0x9FC) = spin;
        if (c[0x1169] > 4) {
            CarAt<float>(c, 0xB7C) = spin;
            CarAt<float>(c, 0xC3C) = spin;
        }
        float flat = front.x * cs + front.y * nss;
        float flong = front.x * ss + front.y * cs;
        float mc2 = MinF(CarAt<float>(c, 0x1F0), 2000.0f);
        float fa = MinF(Abs(ATan2(flat, flong) * 57.29578f), 8.0f);
        fa *= 0.125f;
        mc2 *= 12.0f;
        ff = fa * mc2;
        if (flat > 0.0f)
            ff = ff * -1.0f;
        // Both sums must come before the four steps.
        CVec2 total(cs * ff + force.x, nss * ff + force.y);
        float tz = Cos(SteerRadians(((CSteeredCar *)car)->m_steerAngle)) * ff + nfrl;
        vel.x = total.x * h * invMass + vel.x;
        vel.y = total.y * h * invMass + vel.y;
        w = tz * h * inertia + w;
        yaw = w * h + yaw;
    }
    if (!(g_k384208 >= Abs(vel.y)) && Abs(slipMag / vel.y) > 0.5f)
        CarAt<int>(c, 0x14A8) = 1;
    const CVec2 dv = vel - vel0;
    float k = CarAt<float>(c, 0x1F0) / dt;
    CVec2 push(dv.x * k, dv.y * k);     // must go through the constructor
    // Must be ScaleRow, not operator*.
    CVec4 f;
    f.v = _mm_add_ps(ScaleRow(m->row[0].v, push.x), ScaleRow(m->row[2].v, push.y));
    // The push acts at the axle's height. The division by inertia * dt must be written twice below.
    CVec4 off = m->row[1] * (CarAt<float>(c, 0x1370) * -0.5f);
    CVec4 at = ((CCarEntity *)car)->GetPosition();
    CarAt<CVec4>(c, 0xF0) += f;
    at -= off;
    CVec4 r = Vec4Sub(at, ((CCarEntity *)car)->GetPosition());
    CarAt<CVec4>(c, 0x100) += Vec4Cross(r, f);
    float inertiaDt = inertia * dt;
    CarAt<CVec4>(c, 0x100).v = _mm_add_ps(CarAt<CVec4>(c, 0x100).v, ScaleRow(m->row[1].v, (w - w0) / inertiaDt));
    float damp = (CarAt<float>(c, 0x13B4) - Abs(CarAt<float>(c, 0x1408))) * CarAt<float>(c, 0x13B8) * w;
    damp /= inertia * dt;
    damp = 0.0f - damp;
    CarAt<CVec4>(c, 0x100).v = _mm_add_ps(CarAt<CVec4>(c, 0x100).v, ScaleRow(m->row[1].v, damp));
    char *wr = c + 0x820;               // must be a walking pointer
    for (int i = 0; i < 2; i++, wr += 0xC0) {
        const CMatrix *mount = CarAt<const CMatrix *>(c, 0xCC8 + i * 4);
        p.v = mount->row[3].v;
        p.y = CarAt<float>(wr, 0x74);
        p = TransformPoint(*car->m_matrix, p);
        float len = PointVelocity((const CPlayerCar *)car, p).Length();
        if (backwards)
            CarAt<float>(wr, 0x5C) = 0.0f - len / CarAt<float>(wr, 0x50);
        else
            CarAt<float>(wr, 0x5C) = len / CarAt<float>(wr, 0x50);
    }
    if (CarAt<float>(c, 0xBC) < g_k3A69B4 && !c[0x211] && CarAt<int>(c, 0x14C8) == 0) {
        for (int i = 0; i < c[0x1169]; i++)
            CarAt<float>(c, 0x87C + i * 0xC0) = 0.0f;
        CVec4 slow = CarAt<CVec4>(c, 0xB0) * 0.9f;
        CarAt<float>(c, 0xB0) = slow.x;
        CarAt<float>(c, 0xB4) = slow.y;
        CarAt<float>(c, 0xB8) = slow.z;
        CarAt<float>(c, 0xBC) *= 0.9f;
        CarAt<CVec4>(c, 0xD0) = CarAt<CVec4>(c, 0xD0) * 0.9f;
    }
}

static inline CVec4 MvpScale(const CVec4 &a, float s) { return a * s; }
static inline void MvpAddTo(CVec4 &acc, const CVec4 &a) { acc.v = _mm_add_ps(acc.v, a.v); }

// The powerslide's yaw target from the steer input (slide grip left after the blend, +0x1440, times the tuning
// +0x13A4).
static __forceinline float MvpSlideTarget(char *c, const float &steer, float k)
{
    float a = Abs(steer);
    float t = (1.0f - CarAt<float>(c, 0x1440) * 0.75f) * CarAt<float>(c, 0x13A4);
    t = t * steer;
    t = t * a;
    return t * k;
}
// (the state-2 left-steer arm multiplies the magnitude before the signed input)
static __forceinline float MvpSlideTargetAbsFirst(char *c, const float &steer, float k)
{
    float a = Abs(steer);
    return (1.0f - CarAt<float>(c, 0x1440) * 0.75f) * CarAt<float>(c, 0x13A4) * a * steer * k;
}

// One damping probe of ApplyDrivingForces: a point on the car's length axis (z; x/y 0), the damped direction (the up
// row, or the sideways row) and the damping rate; the 4th lane of p and d stays unset as in the game.
struct MvpProbe { CVec4 p, d; float k, pad[3]; };
static __forceinline void MvpInitProbe(MvpProbe &pr, float z, bool side)
{
    pr.p.x = 0.0f;
    pr.p.y = 0.0f;
    pr.p.z = z;
    pr.d.x = side ? 1.0f : 0.0f;
    pr.d.y = side ? 0.0f : 1.0f;
    pr.d.z = 0.0f;
    pr.k = side ? 10.0f : 1000.0f;
}

// The drive fields of a wheel record (it starts at car+0x820 + i * 0xC0; this part at +0x50).
struct MvpWheel
{
    float radius;           // +0x50
    float torque;           // +0x54 this step's drive torque
    float unk58;
    float spin;             // +0x5C
    void AddTorque(float t) { torque = t + torque; }
    // One factor per statement: the game multiplies by 0.04 first (0x11E245), which rounds differently.
    void Step(float dt) { float s = torque; s *= 0.04f; s *= dt; spin = s + spin; torque = 0.0f; }
};

// A yaw torque in the direction of a yaw momentum above the limit is cut to a tenth. Must stay a function of its own.
static __forceinline float MvpLimitYaw(float target, float yaw, float lim)
{
    if (target > 0.0f && yaw > lim)
        target *= 0.1f;
    if (target < 0.0f && yaw < 0.0f - lim)
        target *= 0.1f;
    return target;
}

#define MvpDot3(a, b) ((a).Dot(b))

// FUNCTION: 0x0011D460 ApplyDrivingForces
// The driving forces of one physics step. In the air (no wheel of the first four on the ground): four damping probes along
// the car's length and the air time. Slow (below +0x13AC mph) or in reverse: the bicycle model 0x11C7C0. Otherwise a slip
// model per wheel (the front ones in the steered frame), the powerslide's yaw control, and at the end gravity turned to
// the car's up row.
//
// ONLY-MATCHING: `i < 2 ? pull : pull`, and the yaw limit in both arms of a test of `sl`. The scope of the vectors matters
// too, and any new named variable in this function changes the order of factors elsewhere in it.
void __stdcall ApplyDrivingForces(CVehicle *car, float dt)
{
    // The constants of the wheel model; the names are ours. They must have names and must be local to the function.
    static const float kMvpMpsToMph = 2.2374146f;
    static const float kMvpMphToMps = 0.44704f;
    static const float kMvpRadsToRpm = 9.549296f;
    static const float kMvpSlipRange = 0.8f;                // from +0.4 to -0.4
    static const float kMvpFrontSlipForce = 60.0f;          // front and rear wheels: force that uses the whole curve, stiffness, grip
    static const float kMvpRearSlipForce = 12.0f;
    static const float kMvpFrontStiffness = 150000.0f;
    static const float kMvpRearStiffness = 500000.0f;
    static const float kMvpRearSpeedScale = 0.025f;         // the rear tyres are at their full stiffness from 40 m/s
    static const float kMvpFrontGrip = 2.3f;
    static const float kMvpFrontGripGain = 2.5f;
    static const float kMvpRearGrip = 6.0f;
    static const float kMvpRearGripGain = 7.0f;
    static const float kMvpDriftPush = 4200.0f;
    static const float kMvpDriftPushGain = 6400.0f;
    static const float kMvpDriftLoss = 0.6666667f;
    char *c = (char *)car;
    CCarEntity *ent = (CCarEntity *)car;
    float pull = 0.0f;                          // the slip formula's sum and its scale: both must be set here, before the rest
    float g = 0.0f;
    CVec4 fl;                                   // a force and its application point, reused by every push
    const CMatrix M = *car->m_matrix;
    CVec4 pt;
    CVec4 sumLat;
    CVec4 upAxis;
    CVec4 p;                                    // a wheel's mount, then its world point
    CVec4 airP;                                 // an airborne probe point
    CMatrix rot;                                // the wheel angle's rotation
    sumLat.x = 0.0f;                           // (w of these two stays unset, as in the game)
    sumLat.y = 0.0f;
    sumLat.z = 0.0f;
    upAxis.x = 0.0f;
    upAxis.y = 1.0f;
    upAxis.z = 0.0f;
    bool leftOn = c[0x8D3] || c[0xA53];
    bool rightOn = c[0x993] || c[0xB13];
    CVec4 v;
    v.v = CarAt<CVec4>(c, 0xB0).v;
    const float &spd = CarAt<float>(c, 0xBC);       // the game re-reads the speed and the steer input at every use
    const float &steer = CarAt<float>(c, 0x1408);
    const float &drive = CarAt<float>(c, 0x1520);   // the engine force: re-read at both wheel-spin updates
    int reverse = 0.0f > MvpDot3(M.row[2], v);
    float mph = spd * kMvpMpsToMph;
    float side = MvpDot3(CarAt<CVec4>(c, 0xC0), M.row[0]);
    char wasAir = c[0x1168];
    c[0x1445] = wasAir;
    if (!c[0x8D3] && !c[0x993] && !c[0xA53] && !c[0xB13]) {
        if (!wasAir)
            CarAt<float>(c, 0x143C) = 0.0f;
        c[0x1168] = 1;
        float airT = dt + CarAt<float>(c, 0x143C);
        CarAt<float>(c, 0x143C) = airT;
        CarAt<int>(c, 0x14A8) = 1;
    } else {
        if (wasAir == 1) {
            CarAt<int>(c, 0x14A8) = 0;
            if (CarAt<float>(c, 0x143C) > 0.1f) {
                if (side > CarAt<float>(c, 0x13DC)) {
                    if (CarAt<int>(c, 0x1524) == 0) {
                        CarAt<float>(c, 0x142C) = 0.0f;
                        CarAt<float>(c, 0x1430) = CarAt<float>(c, 0x1390);
                    }
                    CarAt<int>(c, 0x1524) = 2;
                } else if (side < 0.0f - CarAt<float>(c, 0x13DC)) {
                    if (CarAt<int>(c, 0x1524) == 0) {
                        CarAt<float>(c, 0x142C) = 0.0f;
                        CarAt<float>(c, 0x1430) = CarAt<float>(c, 0x1390);
                    }
                    CarAt<int>(c, 0x1524) = 1;
                }
            }
        }
        c[0x1168] = 0;
    }
    // Rolling/steering drag (off while the boost or the launch pulls, below the top speed).
    float sq;
    if (CarAt<int>(c, 0x1524) == 0 && !c[0x153D]) {
        sq = CarAt<float>(c, 0x13C0) * spd;
        sq *= steer;
        sq *= steer;
    } else
        sq = 0.0f;
    CVec4 rollF;                                    // the game adds a zero vector when the drag is off
    if ((c[0x1444] || c[0x1446]) && CarAt<float>(c, 0x13D4) * kMvpMphToMps > spd
        && (CarAt<int>(c, 0x14C8) == CarAt<int>(c, 0x14CC)
            || CarAt<float>(c, 0x1470) > CarAt<float>(c, 0x149C) * kMvpRadsToRpm)) {
        rollF.v = _mm_setzero_ps();
    } else {
        float k = (0.0f - CarAt<float>(c, 0x1360) * spd) - sq;
        rollF = MvpScale(v, k);
    }
    MvpAddTo(CarAt<CVec4>(c, 0xF0), rollF);
    if (c[0x1168]) {
        // Airborne: four probes (front/rear along the length, up and sideways) damp the point velocities.
        MvpProbe probes[4];
        float zf = CarAt<float>(c, 0x1D8) * 0.5f;
        MvpInitProbe(probes[0], zf, false);
        MvpInitProbe(probes[1], zf, true);
        float zr = CarAt<float>(c, 0x1E8) * 2.0f;
        MvpInitProbe(probes[2], zr, false);
        MvpInitProbe(probes[3], zr, true);
        for (int i = 0; i < 4; i++) {
            const MvpProbe *pr = &probes[i];            // must have a name: it affects the wheel loop below
            if (reverse) {
                airP.v = pr->p.v;
                airP.z = airP.z * -1.0f;
                airP = TransformPoint(*car->m_matrix, airP);
            } else
                airP = TransformPoint(*car->m_matrix, pr->p);
            CVec4 dw;
            dw = TransformDirection(*car->m_matrix, pr->d);
            CVec4 pv;
            pv = ((const CPlayerCar *)car)->VelocityAt(&airP);
            fl = MvpScale(dw, 0.0f - probes[i].k * MvpDot3(dw, pv));
            MvpAddTo(CarAt<CVec4>(c, 0xF0), fl);
            const CVec4 pos = car->m_matrix->row[3];
            CVec4 r = Vec4Sub(airP, pos);
            CarAt<CVec4>(c, 0x100) += Vec4Cross(r, fl);
        }
        car->ClipVelocity();
        float down = (CarAt<float>(c, 0x1364) * mph * krDownforcePerMph + krTowPull) * CarAt<float>(c, 0x1F0);
        fl.x = 0.0f;                                    // the downforce
        fl.y = 0.0f - down;
        fl.z = 0.0f;
        MvpAddTo(CarAt<CVec4>(c, 0xF0), fl);
        CarAt<float>(c, 0x9F4) += drive * 0.5f;
        CarAt<float>(c, 0xAB4) += drive * 0.5f;
        for (int i = 0; i < c[0x1169]; i++) {
            // Must be indexed from the car at each use: it affects the wheel loop below.
            CarAt<float>(c, 0x87C + i * 0xC0) = dt * (CarAt<float>(c, 0x874 + i * 0xC0) * 0.04f) + CarAt<float>(c, 0x87C + i * 0xC0);
            CarAt<float>(c, 0x874 + i * 0xC0) = 0.0f;
        }
        return;
    }
    if (!c[0x1446] && (mph < CarAt<float>(c, 0x13AC) || CarAt<int>(c, 0x14C8) == -1)) {
        CPlayerCar_TyreBicycle(car, dt);
        goto tail;
    }
    {
        CarAt<float>(c, 0x9F4) += drive * 0.5f;
        CarAt<float>(c, 0xAB4) += drive * 0.5f;
        pt = MvpScale(M.row[1], CarAt<float>(c, 0x1368));
        MvpAddTo(pt, ent->GetPosition());
        int st = CarAt<int>(c, 0x1524);
        float coast = (st == 2 || st == 1 || CarAt<float>(c, 0x1400) > 0.1f) ? 0.0f : 1.0f;
        float fA = (CarAt<float>(c, 0x13CC) * coast - CarAt<float>(c, 0x138C) * CarAt<float>(c, 0x1404) * 20000.0f)
                   * (spd + 1.0f) * 0.014285714f;
        if (st == 2 || st == 1) {
            if (CarAt<float>(c, 0x142C) < 0.3f)
                fA = 0.0f;
            pt = ent->GetPosition();
        }
        fl = MvpScale(CarAt<CVec4>(c, 0xC0), fA);
        ent->ApplyImpulse(fl, pt);
        // The front wheels' frame: the car rotated about its up axis by the wheel angle (+0x14E0..+0x151C).
        CarAt<CVec4>(c, 0x14E0).v = M.row[0].v;     // must be copied before `steered` is declared
        CMatrix &steered = CarAt<CMatrix>(c, 0x14E0);
        steered.row[1].v = M.row[1].v;
        steered.row[2].v = M.row[2].v;
        steered.row[3].v = M.row[3].v;
        rot = CMatrix::Rotation(upAxis, CarAt<float>(c, 0x1164));
        steered = rot * steered;
        CVec4 T0;
        T0.v = CarAt<CVec4>(c, 0x100).v;
        // Both must be walked as pointers.
        const CMatrix *const *mnt = &CarAt<const CMatrix *>(c, 0xCC8);
        char *wr = c + 0x874;                         // a wheel: +0x874 drive torque; radius at -4, spin at +8
        for (int i = 0; i < 4; i++, mnt++, wr += 0xC0) {
            float mass5 = CarAt<float>(c, 0x1F0) * 5.0f;
            p.v = (*mnt)->row[3].v;
            p.y = CarAt<float>(wr, 0x20);
            p = TransformPoint(*car->m_matrix, p);
            CVec4 pv;
            pv = ((const CPlayerCar *)car)->VelocityAt(&p);
            CVec4 fwd, sdr;
            if (i < 2) {
                fwd.v = steered.row[2].v;
                sdr.v = steered.row[0].v;
            } else {
                fwd.v = M.row[2].v;
                sdr.v = M.row[0].v;
            }
            float wv = CarAt<float>(wr, 8) * CarAt<float>(wr, -4);
            float lat = MvpDot3(sdr, pv);
            float lon = MvpDot3(fwd, pv);
            if (i < 2)
                CarAt<float>(wr, 8) = lon / CarAt<float>(wr, -4);
            float slon = lon - wv;
            float m2 = Sqrt(lat * lat + slon * slon);
            if (wv == 0.0f)
                wv = 1e-06f;
            if (m2 == 0.0f)
                m2 = 1e-07f;
            float c1, a, kk;
            if (i < 2) {
                c1 = kMvpFrontSlipForce;
                a = (1.0f - CarAt<float>(c, 0x1400)) * kMvpFrontGripGain + kMvpFrontGrip;
                kk = kMvpFrontStiffness;
            } else {
                float s = CarAt<float>(c, 0xBC) * kMvpRearSpeedScale;
                c1 = kMvpRearSlipForce;
                a = (1.0f - CarAt<float>(c, 0x1400)) * kMvpRearGripGain + kMvpRearGrip;
                if (0.5f > s)
                    s = 0.5f;
                else if (s > 1.0f)
                    s = 1.0f;
                kk = s * kMvpRearStiffness;
                a = s * a;
            }
            float rr = kk * m2 / (c1 * wv * mass5);
            rr = Abs(rr);
            if (rr > 1.0f)
                rr = 1.0f;
            float x = krSlipAngle - rr * kMvpSlipRange;
            float sx = Sin(x);
            float h = ((x - -krSlipAngle) / wv) * kk * m2 * 0.5f;
            pull = ((x - krSlipAngle) * krSlipCos + (krSlipSin - sx)) * a * mass5 * krTyreCurveNorm + h;
            g = -1.0f / m2;
            g *= i < 2 ? pull : pull;                 // ONLY-MATCHING: both arms are the same
            lat *= g;                                 // must come before slon
            float lonF = slon * g;
            if (c[0x1446] && lonF > 0.0f) {
                // Launch: the tyres pull harder (x4 in the two special session modes, else x8).
                void *mode = g_onlineStage ? *(void **)((char *)g_session + 0x1B8) : 0;
                if (mode && (mode == (void *)g_modeA || mode == (void *)g_modeB))
                    lonF *= krLaunchPullSpecial;
                else
                    lonF *= krLaunchPull;
                char name[13];                    // 12 characters and the end
                char *racer = CarAt<char *>(c, 0x13F4);
                CgsIDToTrimmedString(CarAt<CgsID>(racer, 0x1970), name);
                if ((strcmp(name, "HEVYCAR9") == 0 || strcmp(name, "HEVYCAR36") == 0)
                    && g_worldTime - CarAt<float>(CarAt<char *>(c, 0x13F4), 0x1350) < g_k3A69B4) {
                    CVec4 &L = CarAt<CVec4>(c, 0xE0);
                    const CMatrix *m = car->m_matrix;
                    L = Vec4Sub(L, MvpScale(m->row[1], MvpDot3(m->row[1], L)));
                }
            }
            ((MvpWheel *)(wr - 4))->AddTorque(0.0f - lonF * CarAt<float>(wr, -4));
            ((MvpWheel *)(wr - 4))->Step(dt);
            st = CarAt<int>(c, 0x1524);
            if (st == 2 || st == 1) {
                CVec4 latF = MvpScale(sdr, lat);
                float cosSlip = MvpDot3(CarAt<CVec4>(c, 0xC0), M.row[2]);
                float blend = CarAt<float>(c, 0x1440);
                float gd = (1.0f - blend * kMvpDriftLoss) * (cosSlip * kMvpDriftPushGain + kMvpDriftPush);
                float push = lat > 0.0f ? gd : 0.0f - gd;
                const float &grip = CarAt<float>(c, 0x142C);     // this and `slide` must be references: they decide the order of the factors
                if (grip < 1.0f)
                    push = push * grip;
                const float &slide = CarAt<float>(c, 0x1440);
                push = push * slide;
                fl = MvpAdd(MvpScale(sdr, push), MvpScale(latF, 1.0f - slide));
                pt.x = 0.0f;
                pt.y = 0.0f;
                pt.z = 0.0f;
                if (i < 2) {
                    if ((c[0x8D3] || c[0x993]) && leftOn && rightOn)
                        pt = MvpScale(M.row[1], CarAt<float>(c, 0x1374));
                } else if (wr[0x5F] && leftOn && rightOn)
                    pt = MvpScale(M.row[1], CarAt<float>(c, 0x1374));
                MvpAddTo(pt, p);
                MvpAddTo(CarAt<CVec4>(c, 0xF0), fl);
                CVec4 t;
                ent->TorqueAt(t, pt, fl);
                MvpAddTo(CarAt<CVec4>(c, 0x100), t);
                MvpAddTo(sumLat, fl);                 // must be summed in each arm
            } else {
                fl = MvpScale(sdr, lat);
                pt.x = 0.0f;
                pt.y = 0.0f;
                pt.z = 0.0f;
                if (i < 2) {
                    if (c[0x8D3] || c[0x993])
                        pt = MvpScale(M.row[1], CarAt<float>(c, 0x1370));
                } else if (wr[0x5F])
                    pt = MvpScale(M.row[1], CarAt<float>(c, 0x1370));
                MvpAddTo(pt, p);
                ent->ApplyImpulse(fl, pt);
                MvpAddTo(sumLat, fl);
            }
            fl = MvpScale(fwd, lonF);
            pt = MvpScale(M.row[1], CarAt<float>(c, 0x136C));     // the height must come before the position
            CVec4 at = ent->GetPosition();
            pt = MvpAdd(at, pt);
            if (!c[0x1446]) {
                MvpAddTo(CarAt<CVec4>(c, 0xF0), fl);
                CVec4 t;
                ent->TorqueAt(t, pt, fl);
                MvpAddTo(CarAt<CVec4>(c, 0x100), t);
            } else
                MvpAddTo(CarAt<CVec4>(c, 0xF0), fl);
        }
        if (c[0x1169] > 4) {
            CarAt<float>(c, 0xB7C) = CarAt<float>(c, 0x9FC);
            CarAt<float>(c, 0xC3C) = CarAt<float>(c, 0xABC);
        }
        // Powerslide exit.
        st = CarAt<int>(c, 0x1524);
        float sl = MvpDot3(CarAt<CVec4>(c, 0xC0), M.row[0]);
        if ((st == 2 || st == 1) && CarAt<float>(c, 0x142C) > 0.5f) {
            if (st == 1) {
                if (sl >= -0.01f && CarAt<float>(c, 0x1408) >= -0.005f)
                    CarAt<int>(c, 0x1524) = 0;
            } else if (sl <= 0.01f && CarAt<float>(c, 0x1408) <= 0.005f)
                CarAt<int>(c, 0x1524) = 0;
        }
        st = CarAt<int>(c, 0x1524);
        if ((st == 2 || st == 1) && CarAt<float>(c, 0x1400) < 0.5f && CarAt<float>(c, 0x1404) < 0.5f
            && CarAt<float>(c, 0x1408) == 0.0f && mph < 40.0f)
            CarAt<int>(c, 0x1524) = 0;
        // Yaw control: replace this step's yaw torque by the slide's target, limited by the yaw momentum.
        CVec4 &T = CarAt<CVec4>(c, 0x100);
        CVec4 dT = Vec4Sub(T, T0);
        float target = MvpDot3(dT, M.row[1]);
        dT = Vec4Sub(dT, MvpScale(M.row[1], target));
        float yawL = MvpDot3(CarAt<CVec4>(c, 0xE0), M.row[1]);
        if (CarAt<int>(c, 0x1524) == 2) {
            if (-0.05f > steer)
                target = MvpSlideTargetAbsFirst(c, steer, -10000.0f);
            else if (CarAt<float>(c, 0x13D0) > sl) {
                if (steer > 0.05f)
                    target = MvpSlideTarget(c, steer, -5000.0f);
                else
                    target = CarAt<float>(c, 0x1414) * 1000.0f;
            } else
                target = 1000.0f;
        } else if (CarAt<int>(c, 0x1524) == 1) {
            if (steer > 0.05f)
                target = MvpSlideTarget(c, steer, -10000.0f);
            else if (sl > 0.0f - CarAt<float>(c, 0x13D0)) {
                if (-0.05f > steer)
                    target = MvpSlideTarget(c, steer, -5000.0f);
                else
                    target = CarAt<float>(c, 0x1414) * -1000.0f;
            } else
                target = -1000.0f;
        }
        float lim;
        if (mph < 60.0f)
            lim = 800.0f;
        else if (mph < 110.0f) {
            float t = (mph - 60.0f) * 0.02f;
            lim = (1.0f - t) * CarAt<float>(c, 0x139C) + CarAt<float>(c, 0x1398) * t;
        } else
            lim = CarAt<float>(c, 0x139C);
        if (CarAt<float>(c, 0x142C) < 0.25f)
            lim *= CarAt<float>(c, 0x142C) + 0.75f;
        // ONLY-MATCHING: the game compares sl with 0 here (0x11EAC4) and does not use the result, so both arms are the same.
        if (sl > 0.0f)
            target = MvpLimitYaw(target, yawL, lim);
        else
            target = MvpLimitYaw(target, yawL, lim);
        MvpAddTo(dT, MvpScale(M.row[1], target));
        T = MvpAdd(T0, dT);
        // While sliding with throttle, cancel the lateral force's pull against the direction of travel.
        CVec4 across = Vec4Cross(M.row[1], CarAt<CVec4>(c, 0xC0));
        const CVec4 &dir = CarAt<CVec4>(c, 0xC0);
        float back = MvpDot3(sumLat, dir);
        if (back < 0.0f && (CarAt<int>(c, 0x1524) == 2 || CarAt<int>(c, 0x1524) == 1) && CarAt<float>(c, 0x1400) > 0.1f) {
            MvpAddTo(CarAt<CVec4>(c, 0xF0), MvpScale(dir, 0.0f - back));
            CVec4 x = MvpScale(across, back);
            if (MvpDot3(dir, M.row[0]) < 0.0f)
                x *= -1.0f;
            MvpAddTo(CarAt<CVec4>(c, 0xF0), x);
        }
    }
tail:
    // Above 1 m/s and nose-up (y of matrix row 2, +0x24): the world gravity g_gravity4 (0x40A8A0 = (0,-20,0,0)) is
    // taken out of the force and re-applied along the car's up row.
    if (CarAt<float>(c, 0xBC) > 1.0f && car->m_matrix->row[2].y > 0.0f) {
        CarAt<CVec4>(c, 0xF0) = Vec4Sub(CarAt<CVec4>(c, 0xF0), MvpScale(g_gravity4, CarAt<float>(c, 0x1F0)));
        MvpAddTo(CarAt<CVec4>(c, 0xF0), MvpScale(M.row[1], CarAt<float>(c, 0x1F0) * -20.0f));
    }
}
#undef MvpDot3

#define g_teamCrashLogic IN_OBJECT(g_game, 0x2db54, CB3StageLogic *)            // 0x004D4CF4
#define g_crashRules2P IN_OBJECT(g_game, 0x2dc04, CB3StageLogic *)          // 0x004D4DA4

// StartCrashOfRaceCar 0x10DCA0's body (crashprops.cpp), which the game expands in 0x11BE50: starts the car's crash for `slot`,
// or for the racer's own slot in a replay and in the shared-crash modes.
static __forceinline void StartCrashInline(void *table, CSlotCar *car, int slot, int zeroB, int zeroA)
{
    CB3StageLogic *mode = *(CB3StageLogic **)((char *)g_session + 0x1B8);
    if (!mode->IsCrashBattle()) {
        if (g_session) {
            void *m = *(void **)((char *)g_session + 0x1B8);
            if (m == (void *)&g_teamCrashLogic || m == (void *)&g_crashRules2P || m == (void *)g_modeA)
                goto usePlayerSlot;
        }
        car->StartRaceCarCrashing(table, zeroB, slot, zeroA);
        return;
    }
usePlayerSlot:
    car->StartRaceCarCrashing(table, zeroB, CarAt<signed char>(CarAt<char *>(car, 0x13F4), 0x19BC), zeroA);
}

// True (and `half` set) when the physics runs as two half steps: the normal race state, and state 2 in the two
// slow-motion modes. The early return must stay.
static __forceinline bool StepsInHalves(void *car, bool &half)
{
    if (CarAt<int>(CarAt<char *>(car, 0x13F4), 0x1920) == 0)
        half = true;
    if (CarAt<int>(CarAt<char *>(car, 0x13F4), 0x1920) == 2) {
        void *mode = *(void **)((char *)g_session + 0x1B8);
        if (mode && (mode == (void *)g_modeA || mode == (void *)g_modeB))
            return half = true;
    }
    return half;
}

// FUNCTION: 0x0011be50 ?StepPhysics@CCarSlot9Base@@
// The car's physics step (dt as float bits). A crashed car runs the crash step 0x121560/0x123000. Otherwise: contacts
// (0x11BC60), input (slot 9), the light/brake flags of the model, then one step (two half steps in the normal race
// state, restoring the wheel positions) of drive, body contact, wheel contacts, suspension and integration; loose
// parts, the definition copy, and the finish checks of the crash modes. A car on its side crashes.
void CCarSlot9Base::StepPhysics(int arg)
{
    float &dt = *(float *)&arg;         // must work on the argument itself, not on a copy
    CVehicle *car = (CVehicle *)this;
    char *racer = CarAt<char *>(this, 0x13F4);
    if (!CarAt<char>(racer, 0x19A8))
        return;
    if (CarAt<char>(this, 0x210)) {
        CarAt<float>(this, 0x1530) = CarAt<float>(this, 0x1530) + dt;
        if (CarAt<int>(this, 0x14C8) != 0) {
            CarAt<int>(this, 0x14C8) = 0;
            CarAt<int>(this, 0x14A4) = 1;
            CarAt<float>(this, 0x14A0) = g_k39B2B0;
        }
        ((CGearbox *)((char *)this + 0x1448))->Step(0.0f, 0.0f, 0, 0);
        if (CarAt<int>(CarAt<char *>(this, 0x13F4), 0x1920) == 0)
            GetCrashingDrivingControls((CCtlCarView *)this);
        car->CrashStep(dt);
        car->CopyDriveState();
        return;
    }
    if (CarAt<char>(this, 0x153F)) {
        if (g_worldTime - CarAt<float>(this, 0x1538) > krSteerShareA)
            CarAt<char>(this, 0x153F) = 0;
        else
            CarAt<unsigned char>(this, 0x1353) |= 0x10;
    }
    car->CacheWorldTriangles(0);
    ((CMvpCarSlots *)this)->S9();
    // Light flags at +0x58 of the definition: 0x10 while the car brakes, 0x80 in reverse, the rest from the racer's +0x18FF.
    // The definition (+0xCC0) and the racer (+0x13F4) must be read again in each statement.
    CarAt<char *>(this, 0xCC0)[0x58] = 0;
    if (!CarAt<char>(this, 0x210) && !CarAt<char>(CarAt<char *>(this, 0xCC4), 0x101B)) {
        if (CarAt<int>(this, 0x14C8) != 0) {
            racer = CarAt<char *>(this, 0x13F4);
            int rs = CarAt<int>(racer, 0x1920);
            if (rs != 1 && (rs != 0 || !CarAt<char>(racer, 0x27D8))) {
                if (CarAt<float>(this, 0x1420) > 0.1f)
                    CarAt<char *>(this, 0xCC0)[0x58] |= 0x10;
            } else if (CarAt<char>(this, 0x1552)) {
                CarAt<char *>(this, 0xCC0)[0x58] |= 0x10;
            }
        }
        if (CarAt<int>(this, 0x14C8) == -1)
            CarAt<char *>(this, 0xCC0)[0x58] |= 0x80;
        CarAt<char *>(this, 0xCC0)[0x58] |= CarAt<unsigned char>(CarAt<char *>(this, 0x13F4), 0x18FF);
    }
    bool half = false;
    __m128 saveA[6], saveB[6];          // per wheel, up to six
    int steps;
    if (StepsInHalves(this, half)) {
        dt *= 0.5f;
        steps = 2;
        for (int w = 0; w < m_numWheels; w++) {
            saveA[w] = CarAt<CVec4>(this, 0x820 + w * 0xC0).v;
            saveB[w] = CarAt<CVec4>(this, 0x830 + w * 0xC0).v;
        }
    } else {
        steps = 1;
    }
    int left = steps;
    do {
        ApplyDrivingForces(car, dt);
        m_touching = 0;
        CarAt<char>(this, 0x213) = 0;
        if (car->DoDrivingWorldCollision()) {
            m_powerslide = 3;
            m_touching = 1;
        } else if (m_powerslide == 3) {
            m_powerslide = 0;
        }
        car->CollideWheels();
        car->UpdateSuspension(dt);
        if ((m_BC < 0.5f && m_throttle <= 0.1f) || CarAt<int>(CarAt<char *>(this, 0x13F4), 0x179C) == 0
            || CarAt<int>(CarAt<char *>(this, 0x13F4), 0x179C) == 2) {
            m_velocityX = 0.0f;
            m_velocityY = 0.0f;
            m_velocityZ = 0.0f;
            m_BC = 0.0f;
            m_impulse.x = 0.0f;
            m_impulse.z = 0.0f;
        }
        ((CVehicleBaseView *)car)->CVehicleBaseView::Integrate(dt);
    } while (--left);
    if (half) {
        for (int w = 0; w < m_numWheels; w++) {
            CarAt<CVec4>(this, 0x850 + w * 0xC0).v = saveA[w];
            CarAt<CVec4>(this, 0x860 + w * 0xC0).v = saveB[w];
        }
        dt *= 2.0f;
    }
    if (CarAt<float>(this, 0x152C) >= -0.0001f)
        CarAt<float>(this, 0x152C) -= dt;
    for (int p = 0; p < *(char *)(*(char **)(CarAt<char *>(this, 0xCC0) + 0x40) + 0xC); p++) {
        if (CarAt<char>(CarAt<char *>(this, 0xCC4), 0x4B2 + p) == 2) {
            car->CollideHingedPartWithWorld(p);
            UpdateHingedPart(car, p, dt);
        }
    }
    UpdateWobble(CarAt<void *>(this, 0x13F4));
    car->CopyDriveState();
    car->UpdateWheelStates();
    racer = CarAt<char *>(this, 0x13F4);
    if (m_matrix->row[1].y < 0.5f && CarAt<char>(this, 0x215) != 3)
        CrashStartRacer(this, CarAt<signed char>(racer, 0x19BC), 0, 0);
    if (!g_session)
        return;
    CB3StageLogic *mode = *(CB3StageLogic **)((char *)g_session + 0x1B8);
    if (!mode)
        return;
    if (!(mode->GetOfflineGameModeType() == 6 || mode->GetOnlineGameModeType() == 3 || mode->GetOnlineGameModeType() == 4 || mode->GetOnlineGameModeType() == 5))
        return;
    if (CarAt<char>(this, 0x215) == 3)
        return;
    if (!CarAt<char>(this, 0x1540)) {
        for (int w = 0; w < m_numWheels; w++) {
            if (CarAt<char>(this, 0x8D0 + w * 0xC0) == 0x26) {
                CarAt<char>(this, 0x1540) = 1;
                return;
            }
        }
        return;
    }
    car->SetRealisticMomentsOfInertia();
    for (int w = 0; w < m_numWheels; w++)
        if (CarAt<char>(this, 0x8D3 + w * 0xC0))
            return;
    // A wheel has touched surface 0x26 and now no wheel is on the ground: crash, with a record of that surface.
    CMvpWallCrash rec;
    rec.b1 = 0;
    rec.kind = 1;
    rec.surface = 0x26;
    rec.z8 = 0;
    rec.zC = 0;
    StartCrashInline(g_crashActionDirector, (CSlotCar *)this, CarAt<signed char>(CarAt<char *>(this, 0x13F4), 0x19BC), 0, (int)&rec);
    int finish = g_envSlotValue[CarAt<signed char>(CarAt<char *>(this, 0x13F4), 0x19BC)];
    if (finish == 2) {
        ((CSlotCar *)this)->FireAirRamWithDirection(0x10, 0.65f, (char *)m_matrix + 0x10);
        ((CSlotCar *)this)->FireAirRamWithDirection(8, 0.9f, (char *)m_matrix + 0x10);
    } else if (finish == 3) {
        ((CSlotCar *)this)->FireAirRamWithDirection(0x10, 0.65f, (char *)m_matrix + 0x10);
        ((CSlotCar *)this)->FireAirRamWithDirection(4, 0.9f, (char *)m_matrix + 0x10);
    }
}

// ---- The wreck step of a crashed car (+0x210) ----
#include "gamemodes/carparts.h"
#include "vehicle/crashprops.h"
#include "audio/trackaudio.h"
extern const float krSettleSpinSpeed;                   // 0x005A80B8 (wreckparts.cpp) compared with the spin squared
extern const float krPartRipOffLimit;                     // 0x005A80C8 (wreckparts.cpp) 999: only a part whose wear was set to 1000 is torn off
extern signed char g_crashSettleFrames;                 // 0x003EBF88 (traffic/carbody.cpp) 5
// 0x00125E20 is UpdateCrashSteering (vehicle/vehiclesim.h, traffic/carbody.cpp).
bool BuildContactManifold(CCollisionPair *pair, CVec4 *scratch);   // 0x0010B500 (hullcollision.cpp)
extern CVec4 g_contactScratch[];                                    // 0x005A62D0

#include "vehicle/crashprops.h"

// FUNCTION: 0x00122d00 CarGatherContacts
// The contact gather of a crashed car (slot 4 of the car vtable, while +0x210 and not (+0x1353 & 5)): collects the
// world triangles into the rumble list, adds the car's own front (+0x1350: 4) / full (+0x1351: 6) triangles at
// +0x11D0 (surface 0x26) and, while +0x215 == 1, the extra lists +0x1590 (+0x3A50) and +0x2010 (+0x3A58) up to 0x60
// (surface 0x21); then the contact pass 0x109EA0, the broken parts (state 2) 0x126D40, the wheels 0x1239C0 and
// (+0x212) the part target 0x10ED30.
// Must stay: do-while loops with a walking pointer, stepped before the tail in the first and after it in the second.
void __fastcall CarGatherContacts(CVehicle *car)
{
    char *c = (char *)car;
    if (!CarAt<char>(c, 0x210) || (CarAt<unsigned char>(c, 0x1353) & 5))
        return;
    CarAt<void *>(c, 0x200) = &g_rumbleHead;
    g_rumbleHead.m_count = 0;
    g_rumbleHead.m_triList = g_rumblePoolA;
    g_rumbleHead.m_idList = g_rumblePoolB;
    ((CB3CollidingBody *)c)->CollectSurfaces();
    // Every statement must read the list head at +0x200 again.
#define RUMBLE_HEAD (CarAt<CRumbleHead *>(c, 0x200))
#define RUMBLE_TAIL(surf_) \
    ((CSurfaceId *)RUMBLE_HEAD->m_idList)[RUMBLE_HEAD->m_count].word = 0; \
    ((CSurfaceId *)RUMBLE_HEAD->m_idList)[RUMBLE_HEAD->m_count].SetType(surf_); \
    RUMBLE_HEAD->m_count++
    int n0 = RUMBLE_HEAD->m_count;
    if (CarAt<char>(c, 0x1350)) {
        if (n0 < 0x5C) {
            const char *src = c + 0x11F0;   // 0x20 into each triangle, as in the game
            int i = 4;
            do {
                CRumbleHead *h = RUMBLE_HEAD;
                ((CContactTri *)h->m_triList)[h->m_count] = *(const CContactTri *)(src - 0x20);
                src += 0x40;
                RUMBLE_TAIL(0x26);
            } while (--i);
        } else {
            CarAt<char>(c, 0x1350) = 0;
        }
    }
    if (CarAt<char>(c, 0x1351)) {
        if (n0 < 0x5A) {
            const char *src = c + 0x11F0;
            int i = 6;
            do {
                CRumbleHead *h = RUMBLE_HEAD;
                ((CContactTri *)h->m_triList)[h->m_count] = *(const CContactTri *)(src - 0x20);
                RUMBLE_TAIL(0x26);
                src += 0x40;
            } while (--i);
        } else {
            CarAt<char>(c, 0x1350) = 0;     // sic: the original clears +0x1350 here too
        }
    }
    if (CarAt<char>(c, 0x215) == 1) {
        if (CarAt<int>(c, 0x3A50) > 0) {
            for (int i = 0; i < CarAt<int>(c, 0x3A50); i++) {
                CRumbleHead *h = RUMBLE_HEAD;
                int n = h->m_count;
                if (n >= 0x60)
                    break;
                ((CContactTri *)h->m_triList)[n] = ((const CContactTri *)(c + 0x1590))[i];
                RUMBLE_TAIL(0x21);
            }
        }
        if (CarAt<int>(c, 0x3A58) > 0) {
            for (int i = 0; i < CarAt<int>(c, 0x3A58); i++) {
                CRumbleHead *h = RUMBLE_HEAD;
                int n = h->m_count;
                if (n >= 0x60)
                    break;
                ((CContactTri *)h->m_triList)[n] = ((const CContactTri *)(c + 0x2010))[i];
                RUMBLE_TAIL(0x21);
            }
        }
    }
#undef RUMBLE_TAIL
#undef RUMBLE_HEAD
    ((CVehicleBaseView *)c)->CVehicleBaseView::CollideWithWorld();
    char *obj = CarAt<char *>(c, 0xCC0);
    for (int p = 0; p < CarAt<signed char>(CarAt<char *>(obj, 0x40), 0xC); p++) {
        if (CarAt<char>(CarAt<char *>(c, 0xCC4), 0x4B2 + p) == 2)
            car->CollideHingedPartWithWorld(p);
        obj = CarAt<char *>(c, 0xCC0);
    }
    if (CarAt<char>(c, 0x1169))
        car->CollideWheels();
    if (CarAt<char>(c, 0x212))
        HandleCrashingVehicleWorldCollision((CRecordTable *)g_crashActionDirector, car);
}

// Must stay a wrapper (see the note at the declaration of CarGatherContacts above).
static __forceinline CCarView *CrashFindWheel(CCarView *car, int wheel)
{
    return AddBodyPart((CCarMgr *)&g_carMgr, car, wheel, 0);
}

// FUNCTION: 0x00123000 ?CrashStep@CVehicle@@QAEXM@Z
// The wreck step of a crashed car: wheel/part damage states (0x4AC wheels, 0x4B2 parts; detach, AddBodyPart),
// quadratic air drag on +0xF0, then one step (two half steps in the 0x4D4FFC/0x4D5070 modes with 0x5A3759 set):
// damping of the spin/velocity, the settle test (slow, low spin, resting on wheels or on a face for more than
// 0x3EBF88 frames: +0x20E set, car alarm), else the rigid-body step 0x123FD0; the integration 0x109560; finally the
// broken-part steps 0x126520.
void CVehicle::CrashStep(float dt)
{
    char *c = (char *)this;
    bool half = false;
    if (g_onlineStage) {
        void *mode = *(void **)((char *)g_session + 0x1B8);
        if (mode && (mode == g_modeA || mode == g_modeB))
            half = true;
    }
    CarAt<char>(c, 0x1168) = 1;
    bool allDown = true;
    bool allGone = true;
    int i;
    for (i = 0; i < CarAt<signed char>(c, 0x1169); i++) {
        if (CarAt<char>(CarAt<char *>(c, 0xCC4), 0x4AC + i) != 3) {
            allGone = false;
            if (CarAt<char>(c, 0x8D3 + i * 0xC0))
                CarAt<char>(c, 0x1168) = 0;
            else
                allDown = false;
        }
    }
    if (allGone)
        allDown = false;
    float spd = CarAt<float>(c, 0xBC);
    float drag = spd * spd * -1.0f;
    CVec4 dragForce;
    dragForce = CarAt<CVec4>(c, 0xC0) * drag;
    CarAt<CVec4>(c, 0xF0) += dragForce;
    // Both damage loops must keep this form: a byte offset of their own (`off`), set inside the if, stepped after i.
    i = 0;
    if (CarAt<signed char>(CarAt<char *>(CarAt<char *>(c, 0xCC0), 0x40), 0xC) > 0) {
        int off = 0xF90;    // part wear; the part's limit is 0x30 above it
        do {
            char *dmg = CarAt<char *>(c, 0xCC4);
            if (CarAt<float>(dmg, off) > CarAt<float>(dmg, off + 0x30)) {
                char s = dmg[0x4B2 + i];
                if (s == 0 || s == 1)
                    dmg[0x4B2 + i] = 2;
            }
            if (CarAt<float>(CarAt<char *>(c, 0xCC4), off) > krPartRipOffLimit)
                DetachPart((CCarEntity *)c, i);
            i++;
            off += 4;
        } while (i < CarAt<signed char>(CarAt<char *>(CarAt<char *>(c, 0xCC0), 0x40), 0xC));
    }
    i = 0;
    if (CarAt<signed char>(c, 0x1169) > 0) {
        int off = 0xF78;    // wheel wear
        do {
            char *dmg = CarAt<char *>(c, 0xCC4);
            if (CarAt<float>(dmg, off) > 0.3f) {
                char s = dmg[0x4AC + i];
                if (s == 0 || s == 1)
                    dmg[0x4AC + i] = 2;
            }
            dmg = CarAt<char *>(c, 0xCC4);
            if (CarAt<float>(dmg, off) > 0.5f && dmg[0x4AC + i] == 2 && !(0.05f >= CarAt<float>(dmg, off - 0xAA8))) {
                dmg[0x4AC + i] = 3;
                CCarView *found = CrashFindWheel((CCarView *)c, i);
                if (!found)
                    CarAt<char>(CarAt<char *>(c, 0xCC4), 0x4AC + i) = 2;
                else
                    found->StartLoosePart();
            }
            i++;
            off += 4;
        } while (i < CarAt<signed char>(c, 0x1169));
    }
    if (CarAt<char>(c, 0x116B)) {
        char *dmg = CarAt<char *>(c, 0xCC4);
        if (!dmg[0x4AC] && !dmg[0x4AD] && spd > 5.0f)
            UpdateCrashSteering(this);
        else
            CarAt<char>(c, 0x116B) = 0;
    }
    int steps;
    if (half) {
        steps = 2;
        dt *= 0.5f;
    } else {
        steps = 1;
    }
    for (; steps > 0; steps--) {
        if (!CarAt<char>(c, 0x211) && allDown && 1.0f > spd) {
            CarAt<float>(c, 0xE4) = CarAt<float>(c, 0xE4) * 0.95f;
            CVec4 d = CarAt<CVec4>(c, 0xB0) * 0.95f;
            CarAt<float>(c, 0xB0) = d.x;
            CarAt<float>(c, 0xB4) = d.y;
            CarAt<float>(c, 0xB8) = d.z;
            CarAt<float>(c, 0xBC) *= 0.95f;
        } else if (CarAt<char>(c, 0x1168)) {
            CarAt<float>(c, 0xE0) *= 0.99f;
            CarAt<float>(c, 0xE4) *= 0.99f;
            CarAt<float>(c, 0xE8) *= 0.97f;
        }
        if (1.0f > spd && (((CCarView *)c)->IsTouchingHorizontalSurface(true) || CarAt<char>(c, 0x20E))) {
            CarAt<CVec4>(c, 0xE0) *= 0.9f;
            CVec4 d = CarAt<CVec4>(c, 0xB0) * 0.95f;
            CVec4 &vel = CarAt<CVec4>(c, 0xB0);
            vel.x = d.x;
            vel.y = d.y;
            vel.z = d.z;
            CarAt<float>(c, 0xBC) = CarAt<float>(c, 0xBC) * 0.95f;
            CarAt<signed char>(c, 0x1354) =CarAt<signed char>(c, 0x1354) + 1;
            bool flat = true;
            if (CarAt<char>(c, 0x212)) {
                const CVec4 &n = CarAt<CVec4>(c, 0x170);
                if (!(Abs(n.Dot(CarAt<CMatrix *>(c, 0x204)->row[1])) > 0.99f)
                    && !(Abs(n.Dot(CarAt<CMatrix *>(c, 0x204)->row[2])) > 0.99f)
                    && !(Abs(n.Dot(CarAt<CMatrix *>(c, 0x204)->row[0])) > 0.99f))
                    flat = false;
            } else {
                for (int w = 0; w < CarAt<signed char>(c, 0x1169); w++) {
                    const char *wh = c + 0x840 + w * 0xC0;
                    if (wh[0x93] && 0.98f > CarAt<CMatrix *>(c, 0x204)->row[1].Dot(*(const CVec4 *)wh)) {
                        flat = false;
                        break;
                    }
                }
            }
            if (0.5f > spd && krSettleSpinSpeed > LengthSq(CarAt<CVec4>(c, 0xD0))
                && g_worldTime > CarAt<float>(CarAt<char *>(c, 0xCC4), 0xFFC) && (flat || allDown)
                && CarAt<signed char>(c, 0x1354) > g_crashSettleFrames) {
                for (int w = 0; w < CarAt<signed char>(c, 0x1169); w++)
                    CarAt<float>(c, 0x87C + w * 0xC0) = 0.0f;
                if (CarAt<char>(c, 0x215) != 1)
                    g_trackAudio.AddCarAlarm((CCarEntity *)c);
                CarAt<char>(c, 0x20E) = 1;
            }
        } else {
            CarAt<char>(c, 0x20E) = 0;
            CarAt<char>(c, 0x1354) = 0;
        }
        if (!CarAt<char>(c, 0x20E))
            UpdateSuspension(dt);
        ((CVehicleBaseView *)this)->CVehicleBaseView::Integrate(dt);
    }
    if (half)
        dt *= 2.0f;
    for (i = 0; i < CarAt<signed char>(CarAt<char *>(CarAt<char *>(c, 0xCC0), 0x40), 0xC); i++) {
        if (CarAt<char>(CarAt<char *>(c, 0xCC4), 0x4B2 + i) == 2)
            UpdateHingedPart(this, i, dt);
    }
}

#ifdef B3_WHOLE_PROGRAM
// Not in the game: takes the address of 0x11AEF0, so that the compiler keeps the normal calling convention for it, as the
// game has it. Its counterpart for UpdateHingedPart is in traffic/carbody.cpp.
void LinkOnly_Pin11AEF0(int (CVehicle::**f)())
{
    *f = &CVehicle::DoDrivingWorldCollision;
}
#endif
