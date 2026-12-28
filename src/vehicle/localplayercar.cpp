// The local player's car (virtual function table 0x3B1160): reading the pad, the pad's rumble, aftertouch steering and the
// replay's recorded controls, the car's explosion in a crash, saving and restoring the damage state. Also the suspension
// step of every car, and packing a rotation into 32 bits.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"

const float krCrashSlowMoTime  = 2.0f;
const float krLargeMotorShare = 0.9f;

#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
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
#include "world/entitymgr.h"
#include <string.h>
#include <stddef.h>
#include "game/b3game.h"
#include "audio/sfxplayer.h"
#include "vehicle/netsnapshot.h"
#include "cg1/cgsid.h"
#include "core/conv.h"
#include "cg1/memstream.h"
#include "core/random.h"
#include "vehicle/entitycontacts.h"
#include "vehicle/entitytable.h"
#include "traffic/carbody.h"
#include "vehicle/cartables.h"          // CAICarSlots, g_vtLocalCar

// The file's own constants, in the original's order. Keep their names: they decide where some of them are stored.
const float krFullShare      = 1.0f;
const float krAftertouchTime       = 5.0f;
const float krMinSpeed       = 1.0f;
const float krMaxAftertouch  = 0.4f;
const float krTravelShare    = 0.75f;
const float krSteerDeadAngle = 8.0f;
const float krAftertouchMaxRoll  = 17.0f;
const float krAftertouchRollStep   = 1.2f;
const float krSteerGain      = -0.5f;
const float krPushShareLow   = 0.15f;
const float krPushShareHigh  = 0.25f;
const float krFullAmount     = 1.0f;
const float krSoftAmount     = 0.75f;
const float krFullLevel      = 1.0f;

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants373(float r) { return r * krFullShare + r * krMinSpeed + r * krSteerGain + r * krFullAmount + r * krFullLevel; }
#include "hud/racestate.h"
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

// The tail of the network player record (CNetPlayer is 0x4DB0 bytes; netsession_min.h stops at +0x4D8C).
struct SPlayerTail
{
    char pad000[0x4D99];
    bool m_eventUsedCrashBreaker;                // +0x4D99 no shunt: our player set off his crashbreaker (m_eventUsedCrashBreaker in netsession_min.h)
    char pad4D9A[0x4DA0 - 0x4D9A];
    int  m_eventSendsLeft;              // +0x4DA0 messages that still carry the event
};

// Componentwise |a|, as AbsVec in net/networkplayer.cpp.
// HAND-ASM: inline assembly in the original too.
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

// Members of the game's big objects; must not be globals of their own.
#define g_onlineStage IN_OBJECT(g_netSession, 0x30dd9, bool *)    // 0x005A3759 (app/racetask.h)
#define g_autoImpactTime IN_OBJECT(g_game, 0x703c, bool *)         // 0x004AE1DC (hud/hudwidget.h)
#define g_racers IN_OBJECT(g_world, 0x12b7d0, char (*)[])       // 0x0073A1D0 (0x27E0 bytes each)

// CMemStream::Write and Read (0x1C9500, 0x1C9580) must be called through these wrappers.
static __forceinline int CtlStreamRead(CMemStream *s, void *data, int size) { return s->Read(data, size); }
static __forceinline int CtlStreamWrite(CMemStream *s, const void *data, int size) { return s->Write(data, size); }
// `s` must be a pointer (callers pass the address of a temporary).
static __forceinline void CopyXYZ(float *d, const CVec4 *s)
{
    d[0] = s->x;
    d[1] = s->y;
    d[2] = s->z;
}
// The bodies of CPad::ButtonB 0x21080 / ButtonX 0x210E0 (src/app/padbuttons.cpp), expanded in 0x118410; 0x117F90 calls
// the functions.
static __forceinline float PadButton17(CPad *pad) { float v = pad->Value(17); if (v > 1.0f) v = 1.0f; return v; }
static __forceinline float PadButton18(CPad *pad) { float v = pad->Value(18); if (v > 1.0f) v = 1.0f; return v; }

// d += v over x, y, z only (w keeps its value). 0x118410's push must call it once in each arm.
static __forceinline void AddXYZ(CVec4 &d, const CVec4 &v)
{
    CVec4 t = Vec4Add(d, v);
    d.x = t.x;
    d.y = t.y;
    d.z = t.z;
}

#include "score/combo.h"                // CScoreCombo, at racer+0x11F4

// CInput::JoltSmall (0x17F00, src/input/menuinput.cpp), a header inline in the original and expanded here.
// (JoltLarge is 0x17F60; the only calls to the two are at 0x17EDE and 0x17EEF.)
static __forceinline void JoltSmallInline(CInput *in, char player, float time)
{
    if (in->rumbleOff || g_replayPlaying || g_feFade.m_screen)
        return;
    if (in->CanRumble(player, 1) && time > in->smallTime[player])
        in->smallTime[player] = time;
}
#include "traffic/carview.h"

// This file must start a crash (0x10DCA0) through this wrapper, or 0x10DCA0 and 0x10DD20 change.
static __forceinline void CrashStartRacer(void *car, int slot, int contactPair, int crashInfo)
{
    StartCrashOfRaceCar(g_crashActionDirector, (CSlotCar *)car, slot, contactPair, crashInfo);
}

void __stdcall GetCrashingDrivingControls(CVehicle *car);            // 0x00118410 (below)

// The car's virtual functions. Must be called through this interface: called on CPlayerCar, GetDrivingControls would be bound to that
// class's own body (0x10F670) although this car's is 0x117F90 (the pad reader).
struct CMvpCarSlots
{
    virtual void Update(); virtual void Release(); virtual void StartCrashing(); virtual void StopCrashing(); virtual void GatherContacts();
    virtual void Idle(); virtual void SetInput(); virtual void SetUpCollisionBools();
    virtual void DoCrashBreaker(int arg); virtual void GetDrivingControls();
};

// The rumble at the end of 0x117870: the tuning variables of Input/rumble.cfg (input/rumbletuning.cpp). Two more sets of
// jolt values, at 0x41A4D4..0x41A4E8 and 0x7547C4/0x7547C8, are registered elsewhere.
extern int   g_rumbleKerbKerbJoltType0Samll1Large;                      // 0x004A1CA0
extern float g_rumbleKerbKerbJoltTimeS;                                 // 0x003C8440
extern int   g_rumbleBoostBoostJoltType0Samll1Large;                    // 0x003C8414
extern float g_rumbleBoostBoostJoltAmount00To10;                        // 0x003C8418
extern float g_rumbleBoostBoostJoltTimeS;                               // 0x003C841C
extern float g_rumbleBoostBoostFadeTimeS;                               // 0x003C8420
extern float g_rumbleBoostStartBoostStartAcceleratorRumble00To10;       // 0x003C8424
extern float g_rumbleBoostStartBoostStartBrakesReleasedRumble00To10;    // 0x003C8428
// The walls near a player's car, collected again and again as it moves; the whole class is in world/entitymgr.cpp.
struct CB3WrongWayWall { void GatherWalls(int player); };              // 0x001AB820

// CInput::JoltLarge with the fade as an argument and SetLargeHold (0x17F60 / 0x17FF0, src/input/menuinput.cpp)
// as the game expands them (header inlines).
static __forceinline void RumbleJoltSmall(CInput *in, char player, float time, unsigned mask)
{
    if (in->rumbleOff || g_replayPlaying || g_feFade.m_screen)
        return;
    if (in->CanRumble(player, mask) && time > in->smallTime[player])
        in->smallTime[player] = time;
}
static __forceinline void RumbleJoltLarge(CInput *in, char player, float amount, float time, float fade,
                                          unsigned mask = 1)
{
    if (in->rumbleOff || g_replayPlaying || g_feFade.m_screen)
        return;
    if (in->CanRumble(player, mask) && amount > in->largeAmount[player]) {
        in->largeTime[player] = time;
        in->largeAmount[player] = amount;
        in->largeFade[player] = fade;
        if (in->largeAmount[player] > 0.999999f)
            in->largeAmount[player] = 0.999999f;
    }
}
// The same with the clamp's test on the amount, as in the out-of-line JoltLarge 0x17F60.
static __forceinline void RumbleJoltLargeAmount(CInput *in, char player, float amount, float time, float fade,
                                                unsigned mask = 1)
{
    if (in->rumbleOff || g_replayPlaying || g_feFade.m_screen)
        return;
    if (in->CanRumble(player, mask) && amount > in->largeAmount[player]) {
        in->largeTime[player] = time;
        in->largeAmount[player] = amount;
        in->largeFade[player] = fade;
        if (amount > 0.999999f)
            in->largeAmount[player] = 0.999999f;
    }
}
static __forceinline void RumbleKerb(CInput *in, char player, unsigned mask)
{
    switch (g_rumbleKerbKerbJoltType0Samll1Large) {
    case 0:
        RumbleJoltSmall(in, player, g_rumbleKerbKerbJoltTimeS, mask);
        break;
    case 1:
        RumbleJoltLarge(in, player, g_rumbleKerbKerbJoltTimeS, g_rumbleKerbKerbJoltTimeS, 0.2f, mask);
        break;
    }
}
static __forceinline void RumbleHold(CInput *in, char player, float level)
{
    if (in->rumbleOff || g_replayPlaying || g_feFade.m_screen)
        return;
    if (in->CanRumble(player, 1) && level != in->largeHold[player])
        in->largeHold[player] = level * krLargeMotorShare;
}

CRandom g_playerCarRandom;                                  // 0x00478A40
#include "core/vec4init.h"
extern const CVec4F kPartAxisX;  // 0x0040ADE0 (1,0,0,0)
#include "physics/partfx.h"         // CPartDyn / CPartFx (the part-damage object at +0xCC4 +0x300), AddHit
#include "render/water.h"           // NormaliseLook 0x40AE0
// The sine as the game computes it: P(x2) * (x2 * x) + x (0x124C3F, 0x124DF4). `x` must be a reference here.
static inline float SinSeries(float x2, const float &x)
{
    return (((((x2 * 1.589691e-10f - 2.505076e-08f) * x2 + 2.7557314e-06f) * x2 - 0.0001984127f) * x2
             + 0.008333334f) * x2 - 0.16666667f) * (x2 * x) + x;
}
static inline float WheelSinPoly(float x)
{
    return SinSeries(x * x, x);
}
// The angle must be read from a vector member for the square, not from a plain float (also in 0x1792F0 and 0x117520).
static inline float SteerSin(float angle)
{
    CVec4 v;
    v.z = angle;
    return SinSeries(v.GetZ() * v.GetZ(), angle);
}
#include "core/vec4init.h"
extern CVec4F g_dentScaleA;           // 0x0040AF40 (also declared in src/physics/partdamage.cpp)
extern CVec4F g_dentScaleB;           // 0x0040AF50
// ImpactVehicleDeform 0x12FA40 (src/physics/partdamage.cpp, see there) as the game expands it in SuspensionStep: the same
// statements. Despite its name it applies one hit to the car's parts.
static __forceinline void ImpactVehicleDeformInl(SCarDamage *damage, int trafficType, CPartDyn *D, CVehicle *car, SCarDefinition *def,
                                              unsigned __int64 id, int slotType, int hitKind, const CVec4 *at, const CVec4 *dir,
                                              float strength, bool atOnce)
{
    D->m_pose = damage;
    if (!damage)
        return;
    D->m_owner = def;
    if (!def)
        return;
    D->m_model = D->m_owner->model;
    if (!D->m_model)
        return;
    if (0.0f >= strength)
        return;
    if (D->m_fragile && hitKind == 2)
        return;
    CVec4 d;
    d.v = dir->v;
    d.Normalise();
    if (strength < 1500.0f && d.y > 0.9f) {
        d *= strength;
        d.y = 0.0f;
        strength = d.Length();
        if (IsNearZero(strength))
            return;
        d.Normalise();
    }
    float length = def->model->boxMax.z - def->model->boxMin.z;
    if (trafficType >= 6 && trafficType <= 10) {
        D->m_weightClass = 3;
    } else {
        if (length > 5.5f)
            D->m_weightClass = 1;
        else
            D->m_weightClass = 0;
        if (id == 0x7704283867D5A000ui64 || id == 0x7704283867FCB000ui64 || id == 0x770428386823C000ui64
            || id == 0x7704283866EE2E00ui64 || id == 0x790798FBA1422A00ui64)
            D->m_weightClass = 1;
        else if (id == 0x77042838671E0800ui64)
            D->m_weightClass = 2;
    }
    D->m_ownSlotType = slotType;
    D->m_hitKind = hitKind;
    D->m_hitStrength = strength;
    D->m_car = car;
    D->m_carId = id;
    D->m_188 = 0;
    // case 1 and default do the same, but both must stay
    switch (D->m_weightClass) {
    case HIT_WEIGHT_LONG:
        D->m_hitStrength *= 0.00015625f;
        break;
    case HIT_WEIGHT_2:
        D->m_hitStrength *= 0.00020833334f;
        break;
    case HIT_WEIGHT_CAR:
        D->m_hitStrength *= 0.0003125f;
        break;
    default:
        D->m_hitStrength *= 0.00015625f;
        break;
    }
    if (D->m_fragile)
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
    for (int i = 0; i < D->m_owner->model->numParts; i++)
        D->m_wearBefore[i] = D->m_pose->partWear[i];
    if (D->m_hitStrength > 5.0f)
        D->WearByHit(D->m_hitStrength);
    CVec4 *hd = (CVec4 *)D->m_hitDir;
    if (D->IsRoofHit()) {
        D->m_hitStrength = D->m_damageScale * D->m_hitStrength;
    } else {
        float mag17c = D->m_hitStrength;
        hd->v = _mm_mul_ps(hd->v, _mm_load1_ps(&mag17c));
        if (D->m_fragile)       // must stay an if/else, not one *= with a choice
            *hd *= g_dentScaleB;
        else
            *hd *= g_dentScaleA;
        if (1.52587890625e-05f > D->m_hitStrength)      // 1/65536 (0x384208)
            return;
        if (IsNearZero(*hd))
            return;
        hd->Normalise();
        if (D->m_model->canDeform) {
            ((CPartFx *)D)->NearestParts(&D->m_hitPos, (char *)&D->m_nearestPartA, (char *)&D->m_nearestPartB, &D->m_nearestDist);
            D->ClearOpposedHit(D->m_nearestPartA);
            D->ClearOpposedHit(D->m_nearestPartB);
        }
    }
    if (D->m_damageScale <= 1.0f)
        D->m_damageScale = 3.0f;
    D->m_hitStrength *= 0.0125f;
    D->m_hitStrength = ClampF(D->m_hitStrength, 0.0f, 1.0f);
    D->m_fullHitStrength = D->m_hitStrength;
    if (!atOnce) {
        float lim = g_frameTime * 20.0f;
        if (D->m_hitStrength > lim) {
            AddHit(D->m_hitDir, D, &D->m_hitPos, D->m_hitStrength - lim);
            D->m_hitStrength = lim;
        }
    }
    D->WorkInHit();
}
// The suspension of all wheels for one step. A wheel on the ground pushes the car up with its spring and damper; one
// that has bottomed out gives an impulse, which can damage a crashed car's parts, and a wreck's tyres brake it. Then the
// wheel models are placed: steered, spun and scaled.
__forceinline void CVehicle::SuspensionStep(float dt)
{
// The wheel must be indexed again at every use.
#define WHEEL (m_wheels[w])
#define y0 (WHEEL.m_lastRideHeight)
#define y1 (WHEEL.m_rideHeight)
#define pos (WHEEL.m_pos)
    int w;                              // must be one counter for all three wheel loops
    int hits = 0;
    CVec4 sumPush;
    sumPush.x = 0.0f;
    sumPush.y = 0.0f;
    sumPush.z = 0.0f;
    int numPushes = 0;
    CVec4 zAxis;                        // the axis about which a bent wheel is tilted
    zAxis.x = 0.0f;
    zAxis.y = 0.0f;
    zAxis.z = 1.0f;
    CVec4 imp[6];                       // one per wheel, up to six (see CollideWheels)
    CVec4 lp;                           // the wheel's place on the car: its mount at the present ride height
    CMatrix t;                          // the wheel model's scale (last loop)
    if (m_numWheels <= 0)
        return;
    const CVec4 *up = (m_matrix ? m_matrix : 0)->row + 1;   // ONLY-MATCHING: the test decides nothing
    for (w = 0; w < m_numWheels; w++) {
        CVec4 &nrm = WHEEL.m_contactNormal;
        WHEEL.m_bump = 0;
        WHEEL.m_landed = 0;
        if (m_damage->wheelState[w] == 3)
            continue;
        float rest = WHEEL.m_restHeight;
        float k, travel, damp;
        if (w < 2) {
            k = m_stiffnessFront;
            travel = m_travelFront;
            damp = m_dampingFront;
        } else {
            travel = m_travelRear;
            k = m_stiffnessRear;
            damp = m_dampingRear;
        }
        if (WHEEL.m_onGround) {
            // The wheel cannot go up further than to a quarter of the travel: what is missing pushes the car out of the
            // ground instead, and the wheel lands with an impulse.
            int bottomedOut = 0;
            WHEEL.m_bump = 0;
            if (y1 - y0 > 0.12f)
                WHEEL.m_bump = 1;
            float hang = rest - y1;     // how far the wheel is below its highest place
            if (travel * 0.25f > hang) {
                float missing = travel * 0.25f - hang;
                hang = travel * 0.25f;
                y1 = rest - travel * 0.25f;
                if (m_speed > 1.0f || !m_crashed)
                    bottomedOut = 1;
                if (missing > 0.001f) {
                    lp = nrm * missing; // must use lp, not a local of its own
                    sumPush = Vec4Add(sumPush, lp);
                    numPushes++;
                }
            } else if (m_crashed && hang > travel * krTravelShare) {
                hang = travel * krTravelShare;
            }
            // The force of the spring and its damper, along the ground's normal.
            float x = hang - travel;
            float dy = y1 - y0;
            float vel;
            if (g_graphicsManager.m_pal50)
                vel = dy / (dt * 1.2f);
            else
                vel = dy / dt;
            y0 = y1;
            float ycur = y0;
            {
                lp.v = m_wheelMounts[w]->row[3].v;
                lp.y = ycur;
                pos = TransformPoint(*m_matrix, lp);
            }
            float F = (0.0f - x * k) + vel * damp;
            CVec4 f = nrm * F;
            if (m_crashed) {
                // A wreck's spring gets weaker the further the wheel hangs down, from half of the way to its lowest place on
                // (0.75 * travel), where nothing is left.
                float t = hang / (travel * krTravelShare);
                if (t > 0.5f)
                    f *= (1.0f - t) * 2.0f;
            }
            m_force = Vec4Add(m_force, f);
            CVec4 tq;
            ((CCarEntity *)this)->TorqueAt(tq, pos, f);
            m_torque = Vec4Add(m_torque, tq);
            WHEEL.m_landed = 0;
            if (bottomedOut) {
                CVec4 v;
                v.v = ((CPlayerCar *)this)->VelocityAt(&pos).v;
                // The impulse is along the car's up axis, not the wheel's contact normal.
                float j = ContactImpulse((CB3CollidingBody *)this, up, &pos, &v, 0.0f, &imp[w]);
                if (j > 0.0f) {
                    WHEEL.m_landed = 1;
                    hits++;
                    // A crashed car's hard landing on a front wheel damages the parts.
                    if (m_crashed && m_driverKind == DRIVERKIND_LOCAL && w < 2 && j > 2000.0f) {
                        CgsID id = m_racer->progress.CarId();
                        ImpactVehicleDeformInl(m_damage, 0, (CPartDyn *)&m_damage->fx, this, m_def, id, SLOTTYPE_PLAYER_CAR, 2, &pos, &nrm, j * 0.5f, false);
                    }
                }
            }
            // The tyre friction of a crashed car that no longer steers (UpdateCrashSteering): at each wheel on the ground a
            // force against its direction of travel, 0.75 * mass * number of wheels, up to twice that when the car slides
            // sideways, and half for a car that is no racer's until its body is dented.
            char driver = m_driverKind;
            bool isRacer = driver == DRIVERKIND_LOCAL || driver == DRIVERKIND_AI || driver == DRIVERKIND_NETWORK;
            if (m_crashed && !m_crashSteering) {
                WHEEL.m_skidState = WHEEL_WRECKED;
                if (m_speed > 0.1f) {
                    CVec4 *cp = &WHEEL.m_contactPoint;
                    CVec4 dirv;
                    dirv.v = ((CPlayerCar *)this)->VelocityAt(cp).v;
                    dirv.Normalise();
                    float lat = dirv.Dot(m_matrix->row[0]);
                    // must be computed in double, with float literals
                    float s = (float)((fabs(lat) + 1.0f) * m_mass * (int)m_numWheels * -0.75f);
                    dirv *= s;
                    if (!isRacer && !m_damage->deformed)
                        dirv *= 0.5f;
                    ((CCarEntity *)this)->ApplyForce(dirv, *cp);
                }
            }
        } else {
            // In the air: the wheel hangs at its lowest place.
            float maxd = travel * krTravelShare;
            y0 = rest - maxd;
            float fr = ClampF(1.0f - travel / (rest - y0), 0.0f, 1.0f);
            float lo = travel * 0.25f;
            y0 = y0 - fr * k * dt * dt * dt;
            float d = rest - y0;
            if (lo > d)
                y0 = rest - lo;
            else if (d > travel * krTravelShare)
                y0 = rest - travel * krTravelShare;     // must be written out again
            lp.v = m_wheelMounts[w]->row[3].v;
            lp.y = y0;
            pos = TransformPoint(*m_matrix, lp);
        }
    }
    if (numPushes > 0)
        m_pushOut = Vec4Add(m_pushOut, sumPush * (1.0f / (float)numPushes));
    // The landing impulses, shared among the wheels that landed. They replace the upward part of the impulses so far.
    if (hits > 0) {
        CVec4 upr;
        upr.v = m_matrix->row[1].v;
        float d = m_impulse.Dot(upr);
        upr *= d;
        m_impulse -= upr;
        for (w = 0; w < 4; w++) {
            CVec4 &force = imp[w];          // must come before wheel
            CWheelRec *wheel = &m_wheels[w];
            if (wheel->m_landed) {
                force *= 1.0f / (float)hits;
                ((CCarEntity *)this)->ApplyImpulse(force, wheel->m_pos);
            }
        }
    }
    // Each wheel's spin angle, and its model's matrix from the steering angle (front wheels), the spin and the model's scale.
    float s = SteerSin(m_steerAngle * -0.017453292f);
    float cs = Sqrt(MaxF(0.0f, 1.0f - s * s));
    for (w = 0; w < m_numWheels; w++) {
        if (m_damage->wheelState[w] == 3)
            continue;
        char st = m_driverKind;
        bool driven = st == DRIVERKIND_LOCAL || st == DRIVERKIND_AI || st == DRIVERKIND_NETWORK;
        if (m_crashed || !driven) {
            WHEEL.m_spinRate *= 0.99f;
            if (WHEEL.m_onGround)
                WHEEL.m_spinRate *= 0.8f;
        }
        WHEEL.m_spinAngle += dt * WHEEL.m_spinRate;
        float a = WHEEL.m_spinAngle;
        if (a > 628.31854f)
            WHEEL.m_spinAngle = a - 628.31854f;
        else if (-628.31854f > a)
            WHEEL.m_spinAngle = a + 628.31854f;
        float r = WHEEL.m_spinAngle;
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
        CMatrix *wm = m_wheelMounts[w];
        CVec4 sc;
        if (w & 1) {                    // odd wheels are mirrored; each arm must set the whole vector
            sc.x = WHEEL.m_scaleX;
            sc.y = WHEEL.m_scaleY;
            sc.z = 0.0f - WHEEL.m_scaleY;
        } else {
            sc.x = WHEEL.m_scaleX;
            sc.y = WHEEL.m_scaleY;
            sc.z = WHEEL.m_scaleY;
        }
        CVec4 *r0 = &wm->row[0];        // must go through row pointers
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
        *(int *)&wm->row[3].y = *(int *)&WHEEL.m_lastRideHeight;    // copied as an integer
        // A bent wheel is tilted by 20 degrees.
        if (m_damage->wheelState[w] == 2) {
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
        *(int *)&m_damage->wheelSpinRate[w] = *(int *)&WHEEL.m_spinRate;
    }
#undef WHEEL
#undef y0
#undef y1
#undef pos
}

struct CRaceProgress;
#include "gamemodes/carparts.h"
#include "vehicle/crashprops.h"
#include "audio/trackaudio.h"
#include "vehicle/crashprops.h"

// FUNCTION: 0x00117240 PackQuat
// Packs a unit quaternion into 32 bits (UnpackQuat is the inverse): bits 0..9 |w| * 1023, bits 10..13 the signs of
// x, y, z, w, and from bit 14 on the direction (x, y, z)/|xyz|, made positive, as two angles on a square-root grid:
// k = the angle from the y axis in 0..511, and in its ring, which begins at k * k, the arc sine of x in 2k steps.
unsigned PackQuat(const CQuat *q)
{
    CVec4 v = AbsOfQ(*q);
    unsigned mag = (unsigned)(v.w * 1023.0f);
    if (mag > 0x3FF)
        mag = 0x3FF;
    if (q->x < 0.0f)
        mag |= 0x400;
    if (q->y < 0.0f)
        mag |= 0x800;
    if (q->z < 0.0f)
        mag |= 0x1000;
    if (q->w < 0.0f)
        mag |= 0x2000;
    CVec4 u;
    u.x = v.x;
    u.y = v.y;
    u.z = v.z;
    float len = u.Length();
    float polar, azimuth;
    if (len < kThousandth) {
        polar = kHalfPi;
        azimuth = 0.0f;
    } else {
        const float one = kUnity;
        float inv = one / len;
        u = u * inv;
        u.x = ClampF(u.x, kMinusOne, one);
        u.y = ClampF(u.y, kMinusOne, one);
        u.z = ClampF(u.z, kMinusOne, one);
        float s = u.y;
        polar = kHalfPi - ATan2(s, Sqrt(one - s * s));
        azimuth = ATan2(u.x, Sqrt(one - u.x * u.x));
    }
    float p = polar * 0.63661975f;
    int k = (int)(p * 511.0f);
    // Must be `long double` (8 bytes with this compiler), not `double`: that would change the caller 0x118410.
    long double t = azimuth * 0.63661975f;
    int j = (int)((float)t * (k * 2));
    return (unsigned)(j + k * k) << 14 | mag;
}

// FUNCTION: 0x00117520 UnpackQuat
// Unit quaternion from a 32-bit packed rotation: the top 18 bits hold two angles (a square-root grid), the low 10 bits
// |w|, bits 10..13 the signs of x, y, z, w. The squares must read x, y and w through GetX(), GetY() and GetW().
CQuat UnpackQuat(unsigned packed)
{
    unsigned gridIndex = packed >> 14;
    int k = (int)Sqrt((float)(int)gridIndex);
    float xAngle;
    int k2 = k * 2;
    float polarShare = (float)k * 0.0019569471f;    // 1 / 511
    float polar = polarShare * 1.5707964f;
    if (k2 > 0)
        xAngle = (float)(int)(gridIndex - k * k) / (float)k2 * 1.5707964f;
    else
        xAngle = 0.0f;
    float dirY = Cos(polar);
    float dirX = Sin(xAngle);
    CQuat q;
    float w = (float)(int)(packed & 0x3FF) * 0.0009775171f;
    q.w = w;
    float ww = q.GetW() * q.GetW();
    float r = Sqrt(1.0f - ww);
    if (r > 0.001f) {
        q.x = r * dirX;
        q.y = r * dirY;
        float zz = 1.0f - q.GetX() * q.GetX() - q.GetY() * q.GetY() - ww;
        q.z = zz > 0.0f ? Sqrt(zz) : 0.0f;
        if (packed & 0x400)  q.x = 0.0f - q.x;
        if (packed & 0x800)  q.y = 0.0f - q.y;
        if (packed & 0x1000) q.z = 0.0f - q.z;
        if (packed & 0x2000) q.w = 0.0f - q.w;
    } else {
        q.x = 0.0f;
        q.y = 0.0f;
        q.z = 0.0f;
    }
    return q;
}

// FUNCTION: 0x001176f0
// The next five messages to every other console say that this console's player set off his crashbreaker.
void RegisterLocalPlayerUsedCrashBreaker(CNetSession *session)
{
    for (int i = 0; i < session->m_numPlayers; i++) {
        SPlayerTail *p = (SPlayerTail *)session->m_players[i];
        if (p) {
            p->m_eventSendsLeft = 5;
            p->m_eventUsedCrashBreaker = true;
        }
    }
}

// FUNCTION: 0x00117730
void CVehicle::ResetNetState()
{
    ConstructVehiclePhysics(this);
    int lead = g_aiPhysicsMonitorId;
    m_numWheels = 4;
    m_numWheelsCopy = 4;
    m_tuning = 0;
    m_driverKind = DRIVERKIND_AI;
    if (lead == -1)
        g_aiPhysicsMonitorId = 0;
    if (!g_aiPhysicsRegistered)
        g_aiPhysicsRegistered = true;
    m_driverKind = DRIVERKIND_LOCAL;
    m_numWallQuads = 0;
    m_numWallVerts = 0;
    m_numWallTris = 0;
    m_nearWalls = 0;
    m_aftertouchAllowed = 1;
    m_mayCrash = 0;
    m_autoBoost = 0;
}

// FUNCTION: 0x001177b0
// Slot 6: ties the car to its racer and clears the player's own state (from +0x3A70 on).
bool CVehicle::InitRacerSlot(void *racer)
{
    m_playerRacer = (CRacer *)racer;
    InitRacerSlotBase(racer);
    PrepareWrongWayWall(m_wallQuads);
    m_3A70 = 1.0f;
    if (m_playerRacer)
        m_streamIndex = (void *)m_playerRacer != g_racers;
    m_3A70 = 1.0f;
    m_buttons = 0;
    m_lastExplosionTime = -1.0f;
    m_aftertouchRoll = 0.0f;
    m_startStream = m_streamIndex;
    m_4AC0 = 0;
    m_boostStartJolt = 0;
    m_autoBoost = 0;
    m_crashbreakerReady = 0;
    m_slowMotion = 0;
    m_4AC8 = 0;
    m_3A7C = 0;
    memset(m_savedSimState, 0, sizeof(m_savedSimState));
    return true;
}

// FUNCTION: 0x00117870 PlayerCarUpdate
// Slot 0: the player car's per-frame update: the wall gather 0x1AB820, the AI's or the player's driving step, slot 7,
// then the pad rumble: the kerb jolt (a wheel's height jumped, m_bump, above 20 mph), the boost jolt / boost-start hold, and
// two more jolts when the car explodes (DAMAGEFX_EXPLOSION). `arg` holds the bits of the frame time.
// (The boost jolt passes the variable named "time" as the amount and the one named "amount" as the time, as the
// original does. The odd and even wheels' kerb jolts, and &g_game.input at each call, must be written out.)
void __fastcall PlayerCarUpdate(CPlayerCar *car, int, int arg)
{
    CVehicle *c = (CVehicle *)car;
    CRacer *racer = c->m_playerRacer;
    int slot = racer->progress.playerIndex;
    if (racer->progress.state != RACESTATE_FINISHED)
        ((CB3WrongWayWall *)c->m_wallQuads)->GatherWalls(slot);
    else
        c->m_numWallQuads = 0;
    if (c->m_playerRacer->progress.aiControlled)
        ((CAICarSlots *)car)->Update(arg);
    else
        ((CCarSlot9Base *)car)->CCarSlot9Base::StepPhysics(arg);
    ((CMvpCarSlots *)car)->SetUpCollisionBools();
    for (int i = 0; i < c->m_numWheels; i++) {
        const CWheelRec *wheel = &c->m_wheels[i];
        if (wheel->m_onGround && wheel->m_bump && 20.0f < c->m_speed * 2.2369363f) {
            if (i & 1)
                RumbleKerb(&g_game.input, (char)slot, 1);
            else
                RumbleKerb(&g_game.input, (char)slot, 3);
            break;
        }
    }
    RumbleHold(&g_game.input, (char)slot, 0.0f);
    if (c->m_racer->progress.driveStage != DRIVESTAGE_RACING) {
        if (c->m_boostStart) {
            if (!c->m_boostStartJolt) {
                switch (g_rumbleBoostBoostJoltType0Samll1Large) {
                case 0:
                    JoltSmallInline(&g_game.input, (char)slot, g_rumbleBoostBoostJoltAmount00To10);
                    break;
                case 1:
                    RumbleJoltLarge(&g_game.input, (char)slot, g_rumbleBoostBoostJoltTimeS,
                                    g_rumbleBoostBoostJoltAmount00To10, g_rumbleBoostBoostFadeTimeS);
                    break;
                }
                c->m_boostStartJolt = 1;
            }
        } else {
            c->m_boostStartJolt = 0;
            if (c->m_wheelspin) {
                if (!c->m_startStageA)
                    RumbleHold(&g_game.input, (char)slot, g_rumbleBoostStartBoostStartAcceleratorRumble00To10);
                else if (!c->m_startStageB)
                    RumbleHold(&g_game.input, (char)slot, g_rumbleBoostStartBoostStartBrakesReleasedRumble00To10);
                else
                    RumbleHold(&g_game.input, (char)slot, 0.0f);
            } else {
                RumbleHold(&g_game.input, (char)slot, 0.0f);
            }
        }
    }
    // The two jolts of an explosion. Must be statics of this function, in this order.
    static int   g_rumbleExplosionJoltType = 1;            // 0x0041A4E8 jolt type
    static float g_rumbleExplosionJoltTime = 1.0f;         // 0x0041A4E4 time
    static float g_rumbleExplosionJoltAmount = 1.0f;         // 0x0041A4E0 amount
    static float g_rumbleExplosionJoltFade = 0.3f;         // 0x0041A4DC fade
    static int   g_rumbleExplosionJolt2Type = 0;            // 0x007547C8 jolt type
    static float g_rumbleExplosionJolt2Time = 0.3f;         // 0x0041A4D8 time
    static float g_rumbleExplosionJolt2Amount = 3.0f;         // 0x0041A4D4 amount
    static float g_rumbleExplosionJolt2Fade = 0.0f;         // 0x007547C4 fade
    if (c->m_damage->pending & DAMAGEFX_EXPLOSION) {
        switch (g_rumbleExplosionJoltType) {
        case 0:
            JoltSmallInline(&g_game.input, (char)slot, g_rumbleExplosionJoltTime);
            break;
        case 1:
            RumbleJoltLargeAmount(&g_game.input, (char)slot, g_rumbleExplosionJoltAmount, g_rumbleExplosionJoltTime, g_rumbleExplosionJoltFade);
            break;
        }
        switch (g_rumbleExplosionJolt2Type) {
        case 0:
            JoltSmallInline(&g_game.input, (char)slot, g_rumbleExplosionJolt2Time);
            break;
        case 1:
            RumbleJoltLargeAmount(&g_game.input, (char)slot, g_rumbleExplosionJolt2Amount, g_rumbleExplosionJolt2Time, g_rumbleExplosionJolt2Fade);
            break;
        }
    }
}

// FUNCTION: 0x00117f90
// Slot 9: reads the player's pad while the player drives: pedals, steering and buttons; starts the boost; lets the
// player crash the car on purpose where that is allowed (m_mayCrash, +0x4AC2), with a button for each corner of the car, of
// which the last never works: buttons 2 and 0x10 are both the X button; packs the controls into the racer's three bytes for
// the network; and sets how hard a hit the car takes before it counts as a crash (less right after a slam and in a locked
// boost). An AI-driven car takes the AI's controls instead.
void CVehicle::GetDrivingControls()
{
    CRacer *r = m_playerRacer;
    if (!r->progress.controlsOn) {
        m_brake = 0.0f;
        m_throttle = 0.0f;
        m_pedal = 0.0f;
        ((CCarSlot9Base *)this)->CCarSlot9Base::GetDrivingControls();
        return;
    }
    if (r->progress.aiControlled) {
        ((CAICarSlots *)this)->Controls();
        return;
    }
    CPad *pad = *r->progress.pads;
    m_pedal = pad->Accelerate();
    m_brake = pad->Brake();
    m_steer = pad->SteerX();
    m_buttons = 0;
    if (m_racer->progress.boostBar.m_boosting)
        m_pedal = 1.0f;
    if (pad->ButtonB() > 0.1f)
        m_buttons |= CARBUTTON_SHIFT_UP;
    if (pad->ButtonX() > 0.1f)
        m_buttons |= CARBUTTON_SHIFT_DOWN;
    if (pad->ButtonX() > 0.1f)
        m_buttons |= CARBUTTON_SHIFT_DOWN_2;
    if (g_graphicsManager.m_mirrored)
        m_steer = 0.0f - m_steer;
    // The boost: with A in a forward gear, always in a locked boost.
    bool boosting = *(bool *)&m_autoBoost;      // read as a bool: no test
    if (m_racer->progress.boostBar.m_locked && m_racer->progress.boostBar.m_boosting)
        boosting = true;
    if ((pad->ClampedButtonA() > 0.1f && m_gearbox.m_gear > 0) || boosting)
        m_buttons |= CARBUTTON_BOOST;
    if (pad->LeftThumbButton() > 0.1f)
        m_buttons |= CARBUTTON_HORN;
    Controls().Receive(&g_snapshot, false);     // a replay gives the recorded controls instead
    if (m_buttons & CARBUTTON_BOOST) {
        if (!m_playerRacer->progress.boostBar.m_boosting)
            m_playerRacer->progress.boostBar.TryStart((CCarEntity *)this);
    } else if (m_playerRacer->progress.boostBar.m_boosting && !m_playerRacer->progress.boostBar.m_locked) {
        m_playerRacer->progress.boostBar.m_boostRelease = true;
    }
    if (!(m_buttons & CARBUTTON_HORN))
        m_4AC0 = 0;
    CRacer *ri = m_playerRacer;
    if (!ri->progress.boostBar.m_boosting)
        m_buttons &= ~CARBUTTON_BOOST;
    m_throttle = m_accelMultiplier * m_pedal;
    if (m_throttle > 1.0f)
        m_throttle = 1.0f;
    // Crash on purpose: two kicks from below that turn the car over.
    if (m_mayCrash) {
        if (m_buttons & CARBUTTON_BOOST) {
            CrashStartRacer(this, ri->progress.slot, 0, 0);
            ((CSlotCar *)this)->FireAirRamWithDirection(RAM_FRONT | RAM_RIGHT, 0.6f, &m_matrix->row[1]);
        } else if (m_buttons & CARBUTTON_SHIFT_DOWN_2) {
            CrashStartRacer(this, ri->progress.slot, 0, 0);
            ((CSlotCar *)this)->FireAirRamWithDirection(RAM_FRONT | RAM_LEFT, 0.6f, &m_matrix->row[1]);
        } else if (m_buttons & CARBUTTON_SHIFT_UP) {
            CrashStartRacer(this, ri->progress.slot, 0, 0);
            ((CSlotCar *)this)->FireAirRamWithDirection(RAM_REAR | RAM_RIGHT, 0.6f, &m_matrix->row[1]);
        } else if (m_buttons & CARBUTTON_SHIFT_DOWN) {
            CrashStartRacer(this, ri->progress.slot, 0, 0);
            ((CSlotCar *)this)->FireAirRamWithDirection(RAM_REAR | RAM_LEFT, 0.6f, &m_matrix->row[1]);
        }
    }
    if (m_buttons & CARBUTTON_HORN)
        m_playerRacer->progress.hornOn = true;
    else
        m_playerRacer->progress.hornOn = false;
    // The controls for the network. Byte 0: the pedal in the low 5 bits, the brake in the top 3; byte 1: the steering; byte 2:
    // 0x10 the horn, 8 the boost, the low 3 bits the gear (7 = reverse).
    // ONLY-MATCHING: the tests of `pedalBits` and `brakeBits` are always true.
    unsigned char *packed = m_playerRacer->progress.packedControls;
    unsigned char pedalBits = (unsigned char)(m_pedal * 31.0f);
    if (!(pedalBits < 1) || !(pedalBits >= 1))
        packed[0] = (unsigned char)((packed[0] & 0xE0) + pedalBits);
    packed = m_playerRacer->progress.packedControls;
    unsigned char brakeBits = (unsigned char)(m_brake * 7.0f);
    if (!(brakeBits < 1) || !(brakeBits >= 1))
        packed[0] = (unsigned char)((packed[0] & 0x1F) + (brakeBits << 5));
    ((signed char *)m_playerRacer->progress.packedControls)[1] = (signed char)(m_steer * 127.0f);
    packed = m_playerRacer->progress.packedControls;
    if (m_buttons & CARBUTTON_HORN)
        packed[2] |= 0x10;
    else
        packed[2] &= 0xEF;
    packed = m_playerRacer->progress.packedControls;
    if (m_buttons & CARBUTTON_BOOST)
        packed[2] |= 8;
    else
        packed[2] &= 0xF7;
    packed = m_playerRacer->progress.packedControls;
    int gear = m_gearbox.m_gear;
    unsigned char gearBits = (unsigned char)gear;
    if (gear < 0)
        gearBits = 7;
    packed[2] = (packed[2] & 0xF8) | gearBits;
    // How hard a hit the car takes: 0.3 for a second after a slam where the mode has that rule, 0.25 in a locked boost.
    CB3StageLogic *mode = g_session->mode;
    float resistance;
    // The progress pointer must be set inside the condition and used for both the times and ResetWithin.
    CRaceProgress *prog;
    if (!mode->CarsBecomeFragileAfterBeingSlammed() ||
        (prog = &m_racer->progress, 0.0f > prog->racer->progress.slammedTime) ||
        prog->racer->progress.time > prog->racer->progress.slammedTime + 1.0f ||
        prog->ResetWithin(1.0f)) {
        if (m_racer->progress.boostBar.m_locked && m_racer->progress.boostBar.m_boosting)
            resistance = 0.25f;
        else
            resistance = mode->IsCrashType() ? 0.5f : 1.0f;
    } else {
        resistance = 0.3f;
    }
    m_crashResistance = resistance;
    ((CCarSlot9Base *)this)->CCarSlot9Base::GetDrivingControls();
}

// FUNCTION: 0x00118410
// The per-frame control update of a crashed player car: pad -> CCarControls (or the recorded packet of a replay), slow
// motion with its music, the explosion when it is allowed, then aftertouch: the wreck's velocity is turned towards the direction
// the player holds (as seen by the camera), less with every second since the crash (m_boost holds that time now) and only when
// it is more than 8 degrees off; and after a crash ramp (m_usedRamp) the car rolls with it, up to 17 degrees.
void __stdcall GetCrashingDrivingControls(CVehicle *car)
{
    CVec4 up;
    CQuat q;                            // q and rot must be declared here
    CMatrix rot;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    bool crashMode = g_game.IsCrashMode();
    char hold = false;                // must be a char
    bool twoPlayerCrash = g_session && g_session == &g_special;
    // In the crash modes the game runs slowly while A is held in the first two seconds, and for 0.9 s after an explosion.
    bool crashSlowMo;
    if (crashMode) {
        if (car->m_boost < krCrashSlowMoTime) {      // must stay nested ifs
            if ((car->m_buttons & CARBUTTON_BOOST) || g_autoImpactTime)
                crashSlowMo = true;
            else
                crashSlowMo = false;
        } else {
            crashSlowMo = false;
        }
        if (car->m_lastExplosionTime >= 0.0f) {
            if (g_worldTime - car->m_lastExplosionTime < kPoint9) {
                crashSlowMo = true;
            } else {
                car->m_lastExplosionTime = -1.0f;
                crashSlowMo = false;
            }
        }
    } else {
        crashSlowMo = false;
    }
    CRacer *racer = car->m_playerRacer;
    CPad *pad = *racer->progress.pads;
    if (racer->progress.aiControlled)
        return;
    float accel = pad->Value(23);
    if (accel > 1.0f)
        accel = 1.0f;
    car->m_pedal = accel;
    float brake = pad->Value(22);
    if (brake > 1.0f)
        brake = 1.0f;
    car->m_brake = brake;
    car->m_steer = pad->SteerX();
    car->m_stickY = pad->SteerY();
    car->m_buttons = 0;
    if (!g_replayPlaying) {
        int slot = car->m_playerRacer->progress.playerIndex;
#if defined(_M_IX86) && _MSC_VER < 1400
        const CMatrix *m = &((CQuatPos *)g_playerFlows[slot].m_pose.m_orientation)->ToMatrix();
#else
        const CMatrix &mRef = ((CQuatPos *)g_playerFlows[slot].m_pose.m_orientation)->ToMatrix();     // the reference keeps the temporary alive
        const CMatrix *m = &mRef;
#endif
        CMatrix m2;
        m2.row[0].v = m->row[0].v;
        m2.row[1].v = m->row[1].v;
        m2.row[2].v = m->row[2].v;
        m2.row[3].v = m->row[3].v;
        GetQuatOf(q, m2);
        car->Controls().packedCamera = PackQuat(&q);
    }
    // Must read the buttons through the helpers, not with the clamp written here.
    if (PadButton17(pad) > kTenth)
        car->m_buttons |= CARBUTTON_SHIFT_UP;
    if (PadButton18(pad) > kTenth)
        car->m_buttons |= CARBUTTON_SHIFT_DOWN;
    if (pad->ButtonA() != 0.0f)
        car->m_buttons |= CARBUTTON_BOOST;
    // Record the controls, or take them from the recording. In both cases the car gets the packed and unpacked ones, so that the
    // replay does exactly the same.
    CMemStream *s = (CMemStream *)&g_snapshot.f60;
    if ((unsigned)(s->m_size + (s->m_base - s->m_cur)) >= 8) {
        CControlPacket pkt;
        CtlStreamRead(s, &pkt, 8);
        if (!g_snapshot.replaying) {
            s->m_cur -= 8;
            if (s->m_cur > s->m_high)
                s->m_high = s->m_cur;
            car->Controls().PackFull(&pkt, 0);
            CtlStreamWrite(s, pkt.Data(), 8);
            g_snapshot.packetsWritten++;
        }
        memset(&car->Controls(), 0, sizeof(CCarControls));     // all 0x20 bytes
        car->Controls().Unpack(&pkt);
        g_snapshot.packetsRead++;
    }
    bool music = false;
    if (!g_onlineStage) {
        music = true;
    } else if (g_session->mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_TURNS) {
        music = true;
    }
    if (music && g_raceState.numLocal == 1) {
        // Slow the music down while the player holds the slow motion (`hold`), and set it back afterwards.
        if (crashMode)
            hold = crashSlowMo;
        else if (car->m_buttons & CARBUTTON_BOOST)
            hold = true;
        else
            hold = false;
        if (hold) {
            if (crashMode) {
                if (car->m_lastExplosionTime < 0.0f)
                    g_timeScaleMode = 3;
                else
                    g_timeScaleMode = 4;
            } else {
                g_timeScaleMode = 5;
            }
            g_soundPitchScale = 0.75f;
            car->m_slowMotion = 1;
        } else if (car->m_slowMotion) {
            g_timeScaleMode = 1;
            g_soundPitchScale = 1.0f;
            car->m_slowMotion = 0;
        }
    }
    if (car->m_crashbreakerReady && crashMode && (car->m_buttons & CARBUTTON_SHIFT_UP)) {
        ((CMvpCarSlots *)car)->DoCrashBreaker(0);
        car->m_lastExplosionTime = g_worldTime;
        g_breakerState.AddAward(car->m_playerRacer->progress.slot, 1);
        car->m_crashbreakerReady = 0;
    }
    // Aftertouch works in slow motion, and without it where the mode says so.
    char aftertouchOn;
    if (!twoPlayerCrash && !(g_session && g_session->mode && g_session->mode->DoAfterTouchNotSlowMo())) {
        if (!car->m_aftertouchAllowed)
            return;
        aftertouchOn = hold;
    } else {
        aftertouchOn = car->m_aftertouchAllowed;
    }
    if (aftertouchOn && (car->m_boost < krAftertouchTime || crashSlowMo) && 1.0f < car->m_speed &&
        0.5f < Abs(car->m_steer) + Abs(car->m_stickY)) {
        q.v = UnpackQuat(car->Controls().packedCamera).v;
        CMatrix m;                      // must be a copy of the whole matrix
        m = q.ToMatrix();
        CVec4 camLeft;
        CVec4 want;                     // the wanted direction; first the camera's forward
        camLeft.v = m.row[0].v;
        want.v = m.row[2].v;
        camLeft.y = 0.0f;
        camLeft.Normalise();
        want.y = 0.0f;
        want.Normalise();
        float stickLeft = 0.0f - car->m_steer;
        float stickUp = car->m_stickY;
        want.v = _mm_add_ps(_mm_mul_ps(camLeft.v, _mm_load1_ps(&stickLeft)), _mm_mul_ps(want.v, _mm_load1_ps(&stickUp)));
        want.Normalise();
        // Shortly after the explosion the wreck is pushed that way too.
        if (car->m_lastExplosionTime > 0.0f && crashSlowMo) {
            if (twoPlayerCrash)
                AddXYZ(car->Velocity(), want * krPushShareHigh);
            else
                AddXYZ(car->Velocity(), want * krPushShareLow);
        }
        CVec4 side;
        side.v = Vec4Cross(up, want).v;
        const CVec4 *dir = &car->m_direction;
        float s = dir->Dot(side);       // the car's direction against the wanted one: sideways, ahead
        float c = dir->Dot(want);
        float ang = ACosDeg(c);
        if (0.0f < s)
            ang = ang * -1.0f;
        if (Abs(ang) > krSteerDeadAngle) {
            float div = car->m_boost + 1.0f;
            float cap = (twoPlayerCrash ? 0.75f : krMaxAftertouch) / div;
            ang = ClampF(ang, 0.0f - cap, cap);
            rot = CMatrix::Rotation(up, ang);
            CVec4 vel;
            vel.v = car->Velocity().v;
            CopyXYZ(&car->m_velocityX, &TransformDirection(rot, vel));
            car->m_aftertouched = 1;
        }
        if (car->m_usedRamp) {
            // The matrix turns by this frame's step; the sum (m_aftertouchRoll) only serves the 17 degree limit.
            float step = ClampF(ang * -0.5f, -1.2f, krAftertouchRollStep);
            float roll = car->m_aftertouchRoll + step;
            if (Abs(roll) <= krAftertouchMaxRoll) {
                rot = CMatrix::Rotation(car->m_matrix->row[2], step);
                CVec4 pos;
                pos = car->m_matrix->row[3];
                *car->m_matrix *= rot;
                car->m_matrix->row[3] = pos;
                car->m_aftertouchRoll = roll;
            }
        }
    }
}

// Slot 7: the car of a racer who has retired no longer hits other cars.
// FUNCTION: 0x00118e10
void CVehicle::NoHitsWhenRetired()
{
    if (m_racer->progress.retired)
        m_collisionOff |= 2;
}

// FUNCTION: 0x00118e30
// Slot 2: a crash starts. The damage state before it is kept, for the end of the crash.
void CVehicle::StartCrashingPlayer(int crasher, int crashInfo)
{
    *(CCarSimState *)m_savedSimState = *(CCarSimState *)m_damage;     // 0x118E60
    StartCrashing(crasher, crashInfo);
}

// FUNCTION: 0x00118e60 ??4CCarSimState@@QAEAAU0@ABU0@@Z
// The member-wise copy of the 0x1040-byte simulation state (0x118E30 saves it, 0x119C00 restores it). Must be written
// out field by field, not as memcpy.
CCarSimState &CCarSimState::operator=(const CCarSimState &o)
{
    m000[0] = o.m000[0]; m000[1] = o.m000[1]; m000[2] = o.m000[2]; m000[3] = o.m000[3]; m000[4] = o.m000[4]; m000[5] = o.m000[5];
    m000[6] = o.m000[6]; m000[7] = o.m000[7]; m000[8] = o.m000[8]; m000[9] = o.m000[9]; m000[10] = o.m000[10]; m000[11] = o.m000[11];
    m300 = o.m300;
    groundNormal = o.groundNormal;
    i4A0 = o.i4A0; i4A4 = o.i4A4; i4A8 = o.i4A8;
    wheelState[0] = o.wheelState[0]; wheelState[1] = o.wheelState[1]; wheelState[2] = o.wheelState[2]; wheelState[3] = o.wheelState[3]; wheelState[4] = o.wheelState[4]; wheelState[5] = o.wheelState[5];
    wheelState[6] = o.wheelState[6]; wheelState[7] = o.wheelState[7]; wheelState[8] = o.wheelState[8]; wheelState[9] = o.wheelState[9]; wheelState[10] = o.wheelState[10]; wheelState[11] = o.wheelState[11];
    i4B8[0] = o.i4B8[0]; i4B8[1] = o.i4B8[1]; i4B8[2] = o.i4B8[2]; i4B8[3] = o.i4B8[3]; i4B8[4] = o.i4B8[4]; i4B8[5] = o.i4B8[5];
    i4B8[6] = o.i4B8[6]; i4B8[7] = o.i4B8[7]; i4B8[8] = o.i4B8[8]; i4B8[9] = o.i4B8[9]; i4B8[10] = o.i4B8[10]; i4B8[11] = o.i4B8[11];
    i4B8[12] = o.i4B8[12]; i4B8[13] = o.i4B8[13]; i4B8[14] = o.i4B8[14]; i4B8[15] = o.i4B8[15]; i4B8[16] = o.i4B8[16]; i4B8[17] = o.i4B8[17];
    m500[0] = o.m500[0]; m500[1] = o.m500[1]; m500[2] = o.m500[2]; m500[3] = o.m500[3]; m500[4] = o.m500[4]; m500[5] = o.m500[5];
    m500[6] = o.m500[6]; m500[7] = o.m500[7]; m500[8] = o.m500[8]; m500[9] = o.m500[9]; m500[10] = o.m500[10]; m500[11] = o.m500[11];
    m500[12] = o.m500[12]; m500[13] = o.m500[13]; m500[14] = o.m500[14]; m500[15] = o.m500[15];
    for (int i = 0; i < 12; i++) m900[i] = o.m900[i];
    for (int i = 0; i < 12; i++) mC00[i] = o.mC00[i];
    // These two must stay do-while loops.
    {
        int i = 0;
        do {
            sF00[i].i00 = o.sF00[i].i00; sF00[i].i04 = o.sF00[i].i04; sF00[i].i08 = o.sF00[i].i08;
            sF00[i].i0C = o.sF00[i].i0C; sF00[i].i10 = o.sF00[i].i10; sF00[i].i14 = o.sF00[i].i14;
        } while (++i < 2);
    }
    {
        int i = 0;
        do {
            sF30[i].i00 = o.sF30[i].i00; sF30[i].i04 = o.sF30[i].i04; sF30[i].i08 = o.sF30[i].i08;
            sF30[i].i0C = o.sF30[i].i0C; sF30[i].i10 = o.sF30[i].i10; sF30[i].i14 = o.sF30[i].i14;
        } while (++i < 2);
    }
    iF60[0] = o.iF60[0]; iF60[1] = o.iF60[1]; iF60[2] = o.iF60[2]; iF60[3] = o.iF60[3]; iF60[4] = o.iF60[4]; iF60[5] = o.iF60[5];
    iF60[6] = o.iF60[6]; iF60[7] = o.iF60[7]; iF60[8] = o.iF60[8]; iF60[9] = o.iF60[9]; iF60[10] = o.iF60[10]; iF60[11] = o.iF60[11];
    iF60[12] = o.iF60[12]; iF60[13] = o.iF60[13]; iF60[14] = o.iF60[14]; iF60[15] = o.iF60[15]; iF60[16] = o.iF60[16]; iF60[17] = o.iF60[17];
    iF60[18] = o.iF60[18]; iF60[19] = o.iF60[19]; iF60[20] = o.iF60[20]; iF60[21] = o.iF60[21]; iF60[22] = o.iF60[22]; iF60[23] = o.iF60[23];
    iF60[24] = o.iF60[24]; iF60[25] = o.iF60[25]; iF60[26] = o.iF60[26]; iF60[27] = o.iF60[27]; iF60[28] = o.iF60[28]; iF60[29] = o.iF60[29];
    iF60[30] = o.iF60[30]; iF60[31] = o.iF60[31]; iF60[32] = o.iF60[32]; iF60[33] = o.iF60[33]; iF60[34] = o.iF60[34]; iF60[35] = o.iF60[35];
    vFF0 = o.vFF0;
    explosion = o.explosion;
    i1010 = o.i1010;
    c1014[0] = o.c1014[0]; c1014[1] = o.c1014[1]; c1014[2] = o.c1014[2]; c1014[3] = o.c1014[3];
    c1014[4] = o.c1014[4]; c1014[5] = o.c1014[5]; c1014[6] = o.c1014[6]; c1014[7] = o.c1014[7];
    c1014[8] = o.c1014[8]; c1014[9] = o.c1014[9]; c1014[10] = o.c1014[10]; c1014[11] = o.c1014[11];
    c1014[12] = o.c1014[12]; c1014[13] = o.c1014[13]; c1014[14] = o.c1014[14]; c1014[15] = o.c1014[15];
    i1024 = o.i1024; gear = o.gear; engineRpm = o.engineRpm;
    c1030[0] = o.c1030[0]; c1030[1] = o.c1030[1]; c1030[2] = o.c1030[2]; c1030[3] = o.c1030[3];
    return *this;
}

// FUNCTION: 0x00119a10 ??4CCarStateBlock@@QAEAAU0@ABU0@@Z
CCarStateBlock &CCarStateBlock::operator=(const CCarStateBlock &o)
{
    i00 = o.i00;
    i04 = o.i04;
    i08 = o.i08;
    i0C = o.i0C;
    i10 = o.i10;
    i14 = o.i14;
    i18 = o.i18;
    i1C = o.i1C;
    i20 = o.i20;
    i24 = o.i24;
    i28 = o.i28;
    i2C = o.i2C;
    i30 = o.i30;
    i34 = o.i34;
    i38 = o.i38;
    i3C = o.i3C;
    i40 = o.i40;
    c44 = o.c44;
    c45 = o.c45;
    c46 = o.c46;
    c47 = o.c47;
    v50 = o.v50;
    v60 = o.v60;
    i70 = o.i70;
    v80 = o.v80;
    v90 = o.v90;
    cA0 = o.cA0;
    vB0 = o.vB0;
    vC0 = o.vC0;
    cD0 = o.cD0;
    vE0 = o.vE0;
    vF0 = o.vF0;
    c100 = o.c100;
    v110 = o.v110;
    v120 = o.v120;
    c130 = o.c130;
    hitPos = o.hitPos;
    hitDir = o.hitDir;
    i160 = o.i160;
    i164 = o.i164;
    i168 = o.i168;
    i16C = o.i16C;
    i170 = o.i170;
    i174 = o.i174;
    i178 = o.i178;
    i17C = o.i17C;
    i180 = o.i180;
    c184 = o.c184;
    c185 = o.c185;
    i188 = o.i188;
    i18C = o.i18C;
    return *this;
}

// FUNCTION: 0x00119c00
// Slot 3: the car drives on after a crash: undoes the crash state (0x11FE90), puts the game's speed and the music back
// to normal and restores the damage saved by 0x118E30. Parts in PART_FLYING go to PART_GONE.
void CVehicle::StopCrashingPlayer()
{
    if (m_playerRacer->progress.m8EE) {
        StopCrashing();
        g_timeScaleMode = 1;
        SCarDamage *damage = m_damage;
        char *saved = m_savedSimState;
        g_soundPitchScale = 1.0f;
        *(CCarSimState *)damage = *(CCarSimState *)saved;     // 0x118E60
        for (int i = 0; i < m_def->model->numParts; i++) {
            unsigned char *state = &m_damage->partState[i];
            if (*state == PART_FLYING)
                *state = PART_GONE;
        }
        m_aftertouched = 0;
    }
}

// Max is called out of line here.
#pragma inline_depth(0)
// The player may use the Crashbreaker from now on: shows the award 0xCF for it and plays a sound.
// FUNCTION: 0x00119c90
void CVehicle::ActivateCrashBreaker()
{
    CScoreCombo *combo = &m_racer->progress.combo;
    m_crashbreakerReady = 1;
    if (!g_game.IsCrashMode() && combo->m_award > 0xCF) {
        if (g_session->mode->GetScoreModeFlags())
            combo->m_awardValue = Max(0, combo->m_awardValue);
    } else {
        combo->m_forced = true;
        g_session->mode->GetScoreModeFlags();
        combo->m_award = AWARD_CRASHBREAKER;
        combo->m_awardValue = Max(0, combo->m_awardValue);
        *(int *)&combo->m_awardTime = *(int *)&combo->m_racer->progress.time;       // copied as an integer
        combo->m_showAward = true;
    }
    g_sfx.Play(g_sfx.m_gameBank, SOUND_CBREAK, 1.0f, 1.0f, false, 0.0f);
}
#pragma inline_depth()

// The local player's car: its virtual functions, written out (vehicle/cartables.h).
extern const SLocalCarTable g_vtLocalCar = {                                        // 0x003B1160
    CAR_FREE(PlayerCarUpdate), CAR_SLOT(CVehicle::ReleaseTuning), CAR_SLOT(CVehicle::StartCrashingPlayer), CAR_SLOT(CVehicle::StopCrashingPlayer),
    CAR_FREE(PlayerCar_GatherCrashContacts), CAR_SLOT(SVehicleFlags::IsCarOutsideStream), CAR_SLOT(CVehicle::InitRacerSlot),
    CAR_SLOT(CVehicle::NoHitsWhenRetired), CAR_SLOT(CVehicle::DoCrashBreaker), CAR_SLOT(CVehicle::GetDrivingControls) };

// FUNCTION: 0x00119d60 ?DoCrashBreaker@CVehicle@@QAEXH@Z
// Slot 8: the Crashbreaker: the player blows the wreck up. Kicks the car straight up and then from below at its front or rear and
// at one of its sides, by chance, so that it turns over; tells the player's camera manager (event 6) and the other players (RegisterLocalPlayerUsedCrashBreaker),
// runs the CCarView part (0x120800) and, outside the crash modes, posts award 0 to the racer's score combo.
void CVehicle::DoCrashBreaker(int arg)
{
    float amount = g_session && g_session == &g_special ? 1.0f : krSoftAmount;
    CRacer *racer = m_playerRacer;
    __m128 dv;
    int player = racer->progress.playerIndex;
    int slot = racer->progress.slot;
    {
        CVec4 up;
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        ((CSlotCar *)this)->FireAirRamWithDirection(RAM_LIFT, amount * 2.0f, &up);
    }
    unsigned t = (unsigned)(g_worldTime * 300.0f);
    g_playerCarRandom.a = ~t;
    g_playerCarRandom.b = t;
    unsigned k = g_playerCarRandom.Int() & 3;
    int flags = (unsigned char) k & 1 ? RAM_FRONT : RAM_REAR;
    if (k & 2)
        flags |= RAM_LEFT;
    else
        flags |= RAM_RIGHT;
    {
        dv = kPartAxisY.v;
        if (flags & (RAM_FRONT_QUIET | RAM_REAR_QUIET)) {   // never
            dv = kPartAxisX.v;
        }
        ((CSlotCar *)this)->FireAirRamWithDirection(flags, amount, &CVec4(dv));
    }
    {
        ((CStateMachine *)((char *)g_playerFlows + player * sizeof (CB3PlayerCameraManager)))->Notify(CAMEVENT_CRASHBREAKER, 0);
    }
    RegisterLocalPlayerUsedCrashBreaker(&g_netSession);
    ((CCarView *)this)->DoCrashBreaker(arg);
    {
        CScoreCombo *combo = &m_racer->progress.combo;
        if (!g_game.IsCrashMode()) {
            if (combo->m_award > 0) {
                if (g_session->mode->GetScoreModeFlags()) {
                    combo->m_awardValue = Max(0, combo->m_awardValue);
                }
            } else {
                combo->m_forced = true;
                g_session->mode->GetScoreModeFlags();
                combo->m_award = 0;
                combo->m_awardValue = Max(0, combo->m_awardValue);
                *(int *)&combo->m_awardTime = *(int *)&combo->m_racer->progress.time;   // copied as an integer
                combo->m_showAward = true;
            }
        }
    }
    if ((char) arg == 0)
        g_breakerState.m_breakerUsed[slot] = 1;
}
