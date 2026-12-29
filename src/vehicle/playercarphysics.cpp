// The physics of a racer's car, not only a player's: an AI's and a network player's too. Its set-up (PrepareCar), the step while it
// is driven (StepPhysics: controls, tyres, contact with the world, suspension) and after it has crashed (CrashStep), and the start
// and end of a crash. A crashed traffic car uses CrashStep too, and loose parts and props the body contact at the top
// (CollideWithWorld). Everything is in metres, seconds and kilograms, unless a name says mph or rpm; a car's matrix has its left
// side in row 0, up in row 1, forward in row 2 and its place in row 3.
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
const float krAirDownforce         = 10.0f;
const float krMaxDownforce    = 100.0f;
const float krDownforcePerMph = 0.1f;
const float krOffroadDragHigh    = -1.5f;
const float krSpinDampMedium  = -1.2f;
const float krOffroadDragLow     = -0.9f;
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
#include "net/netsession.h"
#include "vehicle/vehiclesim.h"
#include "cg1/intersection.h"
#include "vehicle/collisionhull.h"
#include "vehicle/collidingbody.h"
#include "core/maths.h"
#include "gamemodes/offlinemodes.h"
#include "audio/soundmgr.h"
#include "render/carshadow.h"
#include "world/entitymgr.h"
#include <string.h>
#include <stddef.h>
#include "game/b3game.h"
#include "audio/sfxplayer.h"
#include "vehicle/snapshotbuffer.h"
#include "cg1/cgsid.h"
#include "core/conv.h"
#include "cg1/memstream.h"
#include "core/random.h"
#include "vehicle/entitycontacts.h"
#include "vehicle/entitytable.h"
#include "traffic/carbody.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
const float krSlipAngle         = 0.4f;                                 // the slip curve's peak, in radians, with its sine and cosine
const float krSlipAngleOther    = -0.4f;
const float krSlipSin           = 0.38941833f;
const float krSlipSinOther      = -0.38941833f;
const float krSlipCos           = 0.921061f;
const float krStuckThrottle     = 0.1f;
const float krWallCrashImpact    = 27.5f;
const float krFlipImpactLow     = 10.0f;
const float krFlipHeadOn        = 0.707f;
const float krCrashModeHeadOnShare      = 0.303f;
const float krLaunchPull        = 8.0f;
const float krMaxRearSlipDegrees      = 3.0f;
const float krFullPedal         = 1.0f;
const float krGoodStartWindowEnd         = 0.5f;
const float krLaunchPullSpecial = 4.0f;
const float krSinkRate          = -5.0f;
const float krFullShare         = 1.0f;
const float krTrafficInvulnerableTime       = 0.6f;
const float krSteerShareB       = 0.6f;
const float krSteerShareC       = 0.8f;
const float krMaxTyreLoad       = 2000.0f;
const float krWreckDelay        = 0.6f;
const float krHalfShare         = 0.5f;
const float krKerbJoltSize      = 0.2f;
const float krFollowSlack       = 9.0f;
const float krTopSpeedMargin       = 2.0f;
const float krWheelSlipSpeed        = 2.0f;
const float krSpinKept      = 0.99f;

const float krTyreCurveNorm = 1.0f / (2.0f * krSlipSin - 2.0f * krSlipAngle * krSlipCos); // 0x005A8054 23.8164 1 / (2 sin 0.4 - 0.8 cos 0.4)
extern const float krLeadMinSpeed = 55.0f * krMphToMps;                 // 0x005A8070 24.5872 55 mph

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// Where the code below has one of these values as a number, it must stay a number: the name changes the order of the instructions.
inline float UnplacedConstants375(float r) { return r * krGroundProbeY + r * krMaxDownforce + r * krSpinDampMedium + r * krSlipAngleOther + r * krSlipSinOther + r * krStuckThrottle + r * krWallCrashImpact + r * krFlipImpactLow + r * krFlipHeadOn + r * krCrashModeHeadOnShare + r * krFullPedal + r * krSinkRate + r * krFullShare + r * krSteerShareB + r * krMaxTyreLoad + r * krWreckDelay + r * krHalfShare + r * krKerbJoltSize; }
#include "hud/playercars.h"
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
#include "physics/cardamage.h"
#include "render/graphicsmgr.h"
#include "vehicle/carentity.h"
#include "app/appstate.h"
#include "gamemodes/carparts.h"         // PART_
#include "world/eventmarkers.h"         // RAMP_
#include "vehicle/surfacetypes.h"

// Raw field access for the parts of the player car that vehiclesim.h doesn't name yet.
template <class T> static inline T &CarAt(void *base, int offset) { return *(T *)((char *)base + offset); }

#include "core/vec4init.h"
extern CVec4F g_gravity4;                                   // 0x0040A8A0 (0, -20, 0, 0), .data
// 0x00107950 (src/traffic/carbody.cpp): the contact of a box. BodyContactStep takes it for the bodies whose hull is a box
// (HULLKIND_BOX: loose parts and props), while the debug flag g_app.debug.looseHitWorldAsBoxes (0x4A52B2) is set; ResetDebugDisplay 0x116080 sets
// it at boot.
bool BoxContactTriangles(void *box, CMatrix *m, void *prev, void *list, CVec4 *point, CVec4 *normal, void *surf,
                         CVec4 *a, CVec4 *b, CVec4 *push);
// The two limits 0x109EA0 reads are collidingbody.cpp's constants (start-up functions 0x2B92A0, 0x2B9280).
extern const float krSkidMinSq;                          // 1200 squared
extern const float krRestSpin2;                          // 0.3 squared
float g_propAnchorPad = 0.5f;                          // 0x003EBF5C
int g_raceCarPhysicsMonitorId = -1;                                       // 0x003EBF60




// FUNCTION: 0x00109ea0 ?CollideWithWorld@CVehicleBaseView@@
// Contact of a crashed car's body, or of a loose object's, with the world's triangles near it (m_contacts).
// SetupPairFromBody (0x10AAD0), or BoxContactTriangles for a box, gives the hit flag, contact point, normal, surface and the
// push-out, which is added to m_pushOut. A hit applies the restitution impulse, then friction: the velocity along the surface
// (plus gravity for a body that is not a racer's car) times mass * -0.6 when that is large enough; else the velocity is scaled
// down, by the kind of body. Last the spin dies down, and a slow body that lies flat on one of its faces comes to rest.
//
// Must stay: `driven` as one expression, `v` as the one work vector, the first spin damping and m_speed through
// the object rather than through `w` / `vel`, and m_touching / m_fixedAxis / m_contactSurface written through pointers.
void CVehicleBaseView::CollideWithWorld()
{
    ((CB3CollidingBody *)this)->BodyContactStep();
}
__forceinline void CB3CollidingBody::BodyContactStep()
{
    CVehicle *c = (CVehicle *)this;
    c->m_pushedBack = 0;
    if (c->m_contacts->count == 0) {
        c->m_touching = 0;
        c->m_contactKind = CONTACTKIND_NONE;
        c->m_hitStrength = 0.0f;
        return;
    }
    // Kept as one record: as two locals they get other places on the stack.
    struct {
        CVec4                      push;
        __declspec(align(16)) char pair[0x140];     // the used part of the 0x210-byte CCollisionPair
    } contact;
    if (c->m_hullKind == HULLKIND_BOX && g_app.debug.looseHitWorldAsBoxes) {
        c->m_touching = BoxContactTriangles(&c->m_boxMax, c->m_matrix, &c->m_invMatrix, c->m_contacts,
                                            &c->m_contactPoint, &c->m_contactNormal, &c->m_contactSurface,
                                            &c->m_contactEnds[0], &c->m_contactEnds[1], &contact.push);
    } else {
        CCollisionPair *pair = (CCollisionPair *)contact.pair;
        char *hit = &c->m_touching;
        *hit = SetupPairFromBody(pair, (CCollisionBody *)c);
        c->m_contactAxis.v = pair->axis.v;
        char *fixedAxis = &c->m_fixedAxis;
        *fixedAxis = *(char *)&pair->fixedAxis;
        c->m_contactPoint.v = pair->point.v;
        c->m_contactNormal = pair->worldNormal;
        unsigned short *surface = &c->m_contactSurface;
        *surface = pair->faceInfo;
        c->m_contactEnds[0].v = pair->matrixB.row[0].v;
        c->m_contactEnds[1].v = pair->matrixB.row[1].v;
        contact.push.v = pair->push.v;
    }
    if (!c->m_touching) {
        c->m_contactKind = CONTACTKIND_NONE;
        c->m_hitStrength = 0.0f;
        return;
    }
    const CVec4 &point = c->m_contactPoint;
    const CVec4 &n = c->m_contactNormal;
    CVec4 v;
    v.v = ((CPlayerCar *)c)->VelocityAt(&point).v;
    CVec4 imp;
    float j = ContactImpulse((CB3CollidingBody *)c, &n, &point, &v, c->m_restitution, &imp);
    if (j > 0.0f) {
        ((CCarEntity *)c)->ApplyImpulse(imp, point);
        c->m_hitStrength = j;
        c->m_pushedBack = 1;
    } else {
        c->m_hitStrength = 0.0f;
    }
    bool driven = c->m_driverKind == DRIVERKIND_LOCAL || c->m_driverKind == DRIVERKIND_AI || c->m_driverKind == DRIVERKIND_NETWORK;
    if (!driven)
        v = Vec4Add(v, g_gravity4);
    float d = v.Dot(n);
    v = Vec4Sub(v, n * d) * c->m_mass * -0.6f;
    CVec4 &vel = c->Velocity();
    if (driven) {
        if (LengthSq(v) > 1.0f) {
            ((CCarEntity *)c)->ApplyForce(v, point);
        } else {
            float k = 0.95f;
            v = vel * k;
            vel.x = v.x; vel.y = v.y; vel.z = v.z;
            c->m_speed *= k;
        }
    } else if (LengthSq(v) > krSkidMinSq) {
        ((CCarEntity *)c)->ApplyForce(v, point);
    } else {
        float k;
        if (c->m_driverKind == DRIVERKIND_PROP)
            k = 0.7f;
        else if (c->m_driverKind == DRIVERKIND_PART)
            k = ((CLooseBodyPart *)c)->m_partKind == LOOSEPART_PAYLOAD ? 0.6f : 0.9f;
        else
            k = 0.875f;
        v = vel * k;
        vel.x = v.x; vel.y = v.y; vel.z = v.z;
        c->m_speed *= k;
    }
    CVec4 &w = c->m_angMomentum;
    c->m_angMomentum *= krSpinKept;
    if (c->m_driverKind == DRIVERKIND_PROP || c->m_driverKind == DRIVERKIND_PART) {
        float k = 0.95f;
        w.v = (w * k).v;
        v = vel * k;
        vel.x = v.x; vel.y = v.y; vel.z = v.z;
    }
    if (1.0f > vel.w) {
        if (Abs(n.Dot(c->m_matrix->row[1])) > 0.99f
            || Abs(n.Dot(c->m_matrix->row[2])) > 0.99f
            || Abs(n.Dot(c->m_matrix->row[0])) > 0.99f) {
            w *= 0.5f;
            if (0.3f > vel.w) {
                if (krRestSpin2 > LengthSq(c->m_angVelocity))
                    c->m_atRest = 1;
            }
        }
    }
    if (1.0f > vel.w)
        w *= 0.9f;
    c->m_contactPush.v = contact.push.v;
    c->m_pushOut += contact.push;
    c->m_contactKind = CONTACTKIND_WALL;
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

// Members of the game's big objects. Must be reached through the object: as globals of their own they change the code of 0x11D460.
// g_onlineStage: true in an online race. g_onlineCoOpCrash and g_onlineCompCrash: the two online crash modes in which all players
// crash at the same time, co-operative (CB3OnlineCoOpCrashLogic) and competitive (CB3OnlineCompCrashLogic).
#define g_onlineStage IN_OBJECT(g_netSession, 0x30dd9, bool *)    // 0x005A3759 (app/racetask.h)
#define g_onlineCoOpCrash IN_OBJECT(g_game, 0x2de5c, char (*)[])          // 0x004D4FFC (app/racetask.h)
#define g_onlineCompCrash IN_OBJECT(g_game, 0x2ded0, char (*)[])          // 0x004D5070 (app/racetask.h)

// FUNCTION: 0x0011a7b0
// One gear up.
// Must stay `extern inline`: it changes the code of the callers.
extern inline void CGearbox::ShiftUp()
{
    if (m_gear >= 0 && m_gear < m_count) {
        m_gear++;
        m_shifting = 1;
        m_shiftTime = kPoint35;
    }
}

// FUNCTION: 0x0011a7e0
// One gear down.
extern inline void CGearbox::ShiftDown()
{
    if (m_gear >= 2) {
        m_gear--;
        m_shifting = 1;
        m_shiftTime = kPoint35;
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

// FUNCTION: 0x0011f890 ?ResetOnTrack@CVehicle@@QAE_N_NH@Z
// Puts the car back on the road: clears its forces, drift and spin, looks for the ground from 4 m above to 5 m below it and
// stands it there, upright on the surface. `atSpeed`: also gives it a speed of 55 mph, or that of car `leader` (a pointer
// passed as an int) less 9 m/s, if that is more.
// Returns false when there is no ground (the car then stays where it is, without speed), or when an AI's or a network player's
// car is outside the loaded sections of the track.
//
// Must stay: m_lastDriftPushShare and m_driftPushShare each copied straight from m_driftSlideMax, the matrix pointer re-read at
// each use, and the _mm_store_ps stores (the compiler does not move other loads above them).
bool CVehicle::ResetOnTrack(bool atSpeed, int leader)
{
    CMatrix *m = m_matrix;
    m_lastThrottle = 0.0f;
    m_lastBrake = 0.0f;
    m_lastSteer = 0.0f;
    m_1428 = 0.0f;
    m_slideTime = 0.0f;
    m_lastDriftPushShare = m_driftSlideMax;
    m_1434 = 0.0f;
    m_fullSteerTime = 0.0f;
    m_airTime = 0.0f;
    m_driftPushShare = m_driftSlideMax;
    m_boosting = 0;
    m_wasInAir = 0;
    m_boostStart = 0;
    m_powerslide = POWERSLIDE_NONE;
    m_angVelocity.v = _mm_setzero_ps();
    m_angMomentum.v = _mm_setzero_ps();
    m_force.v = _mm_setzero_ps();
    m_torque.v = _mm_setzero_ps();
    m_impulse.v = _mm_setzero_ps();
    m_angImpulse.v = _mm_setzero_ps();
    CVec4 zero;
    zero.v = _mm_setzero_ps();
    CONV_EXPOSE(zero);
    _mm_store_ps(&m_direction.x, m->row[2].v);
    m_streamSection = WorldSectionAt(&g_worldStreams[m_streamIndex], &m_matrix->row[3]);
    if (m_streamSection != -1 || (m_driverKind != DRIVERKIND_AI && m_driverKind != DRIVERKIND_NETWORK)) {
        CVec4 seg[2];
        seg[0] = m_matrix->row[3];
        seg[0].y = m_matrix->row[3].y + 4.0f;
        seg[1] = m_matrix->row[3];
        seg[1].y = m_matrix->row[3].y - 5.0f;
        SGroundHit hit;                 // hit position, surface normal
        if (!g_worldStreams[m_streamIndex].QueryB(m_streamSection, seg, &hit)) {
            CVec4 t0;
            t0.v = zero.v;
            SetVelocityRatios(t0);
            CacheWorldTriangles(0);
            CollideWheels();
            for (int i = 0; i < m_numWheels; i++)
                m_wheels[i].m_lastRideHeight = m_wheels[i].m_rideHeight;
            _mm_store_ps(&m_force.x, zero.v);
            _mm_store_ps(&m_torque.x, zero.v);
            _mm_store_ps(&m_impulse.x, zero.v);
            _mm_store_ps(&m_angImpulse.x, zero.v);
            _mm_store_ps(&m_pushOut.x, zero.v);
            UpdateSuspension(g_frameTime);
            return false;
        } else {
            float h = m_wheels[0].m_radius;
            *m_matrix = LookAt(hit.normal, m_matrix->row[2]);
            m_matrix->row[3].v = _mm_add_ps(hit.pos.v, _mm_mul_ps(hit.normal.v, _mm_load1_ps(&h)));
            m_matrix->Orthonormalise();
            SetCarMatrix((CB3CollidingBody *)this, m_matrix);
            m_direction = m_matrix->row[2];
            if (atSpeed) {
                float speed = krLeadMinSpeed;
                if (leader)
                    speed = MaxF(((CVehicle *)leader)->m_speed - krFollowSlack, speed);
                SetForwardSpeed(speed);
            } else {
                CVec4 t0;
                t0.v = zero.v;
                SetVelocityRatios(t0);
            }
            CacheWorldTriangles(0);
            CollideWheels();
            for (int i = 0; i < m_numWheels; i++)
                m_wheels[i].m_lastRideHeight = m_wheels[i].m_rideHeight;
            _mm_store_ps(&m_force.x, zero.v);
            _mm_store_ps(&m_torque.x, zero.v);
            _mm_store_ps(&m_impulse.x, zero.v);
            _mm_store_ps(&m_angImpulse.x, zero.v);
            _mm_store_ps(&m_pushOut.x, zero.v);
            UpdateSuspension(g_frameTime);
            return true;
        }
    }
    return false;
}

// FUNCTION: 0x0011fc10
// Finds the world around the car again and lets its wheels and springs settle there, after the car has been moved.
void CVehicle::Refresh()
{
    m_streamSection = WorldSectionAt(&g_worldStreams[m_streamIndex], &m_matrix->row[3]);
    CacheWorldTriangles(0);
    CollideWheels();
    UpdateSuspension(g_frameTime);
}

// FUNCTION: 0x00120470
// Gives the car the velocity v, and each wheel the spin with which it rolls at that speed.
void CVehicle::SetVelocityRatios(const CVec4 &v)
{
    SetVelocity(v);
    float speed = m_speed;
    for (int i = 0; i < m_numWheels; i++)
        m_wheels[i].m_spinRate = speed / m_wheels[i].m_radius;
}

// The mesh surface record seen by the callback: type byte + flag byte (0x1000 = word bit 12).
struct CSurfaceFlags { char pad00[4]; unsigned short word; };
// A triangle of the track, as WalkMesh hands it to its callback.
struct CContactItem { char pad00[0x10]; CVec4 normal; char pad20[0x60 - 0x20]; CSurfaceFlags *surface; };

// FUNCTION: 0x0011abb0
// True when the two points lie within half a metre in height and closer than 0.45 m (0.2 is its square) on the ground plane.
bool PointsClose(const CVec4 *b, const CVec4 *a)
{
    CVec4 d = Vec4Sub(*b, *a);
    if (Abs(d.y) < 0.5f && d.x * d.x + d.z * d.z < kFifth)
        return true;
    return false;
}

// CVec4::Dot (0x13C60) must be called here, not expanded.
#pragma inline_depth(0)
// FUNCTION: 0x0011bbe0
// WalkMesh callback: adds a mesh triangle to the car's contact list. Skips the surfaces only for the camera and for
// shadows, surfaces with bit 12 set, faces that point down, and walls (with the chevrons) that the car moves away from. Returns
// false, which ends the walk, only when AddContactTri does.
bool PlayerContactCallback(CMeshItem *item, CB3CollidingBody *car)
{
    CContactItem *it = (CContactItem *)item;
    unsigned short word = it->surface->word;
    int type = word & 0xFF;
    if (type != SURFACE_SHADOW && type != SURFACE_CAMERA_COLLISION_ONLY && !(word & 0x1000)) {
        if (type >= SURFACE_WALL_DIRT_BANK && type <= SURFACE_GAME_CHEVRONS) {
            CVec4 n;
            n.v = ((const CVec4 *)&((CVehicle *)car)->m_velocityX)->v;      // Velocity() would be called here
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

void __stdcall WalkMesh(int mesh, void *pos, void *fn, void *ctx);      // 0x001AFF70
extern char g_contactLock;              // 0x00478A30

// FUNCTION: 0x0011bc60 ?CacheWorldTriangles@CVehicle@@
// Collects the world's triangles near a driven car in m_contacts: from the collision mesh of the streamed section under it,
// within the reach of the car's box (its corner m_boxMax) plus the way the car covers in one frame (a local player's car)
// or in `frames` frames (any other). Then adds the six triangles of the nearest crash ramp (ApplyCrashRamp, m_hullFaces) when the
// car has one: two of them its slope, the others its sides, which pass for a wooden fence.
// Must stay: SetType in each arm of the if, and the stream looked up again for `ws`.
void CVehicle::CacheWorldTriangles(int frames)
{
    float step;
    if (m_racer->progress.kind == RACERKIND_PLAYER)
        step = m_speed * g_frameTime;
    else if (frames > 0)
        step = (float)frames * m_speed * g_frameTime;
    else
        step = 0.0f;
    CVec4 q;                            // the query's sphere: centre and radius
    CVec4 *pos = &m_matrix->row[3];
    q.x = pos->x;
    q.y = pos->y;
    q.z = pos->z;
    float reach = m_boxMax.Length();    // must be read before the count is cleared
    m_contacts->count = 0;
    q.w = reach + step;
    g_contactLock = 0;
    m_streamSection = WorldSectionAt(&g_worldStreams[m_streamIndex], &m_matrix->row[3]);
    CWorldStream *ws = &g_worldStreams[m_streamIndex];
    SStreamBlock *blk = ws->ReadyB(m_streamSection);
    if (blk)
        WalkMesh(blk->collision, &q, (void *)PlayerContactCallback, this);
    if (m_crashRampFacesOn) {
        if (m_contacts->count < 0x5A) {
            int i = 0;
            do {
                m_contacts->tris[m_contacts->count] = m_hullFaces[i];
                m_contacts->ids[m_contacts->count] = 0;
                if (i < 2)
                    ((CSurfaceId &)m_contacts->ids[m_contacts->count]).SetType(SURFACE_CRASH_RAMP);
                else
                    ((CSurfaceId &)m_contacts->ids[m_contacts->count]).SetType(SURFACE_WALL_WOOD_FENCE);
                m_contacts->count++;
                i++;
            } while (i < 6);
        } else {
            m_crashRampFacesOn = 0;
        }
    }
}

// FUNCTION: 0x0011f800
// Damps the car's roll, the part of its spin about the forward axis (in the air only). It does not touch the velocity.
// Must stay: `loss` scaled in place, and m_angMomentum without a reference local.
void CVehicle::DampAirRoll()
{
    float rollPart = m_matrix->row[2].Dot(m_angMomentum);
    CVec4 loss = m_matrix->row[2] * rollPart;
    loss *= m_inAirCorkscrewDamping;
    m_angMomentum -= loss;
}

// FUNCTION: 0x0011c720
// Copies the driving state (speed, gear, engine rev/min, in the air, drifting, boosting) to the car's definition and damage
// records, where the code that draws the car reads it.
void CVehicle::CopyDriveState()
{
    m_def->speed = m_speed;
    m_damage->gear = m_gearbox.m_gear;
    m_damage->engineRpm = (int)(m_gearbox.m_engineSpeed * 9.549296f);
    m_damage->inAir = m_inAir;
    bool drive = m_powerslide == POWERSLIDE_RIGHT || m_powerslide == POWERSLIDE_LEFT;
    m_damage->powersliding = drive;
    m_damage->boosting = m_boosting;
    m_damage->boostStart = m_boostStart;
}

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
        CRacer *racer = (int)owner > (int)t ? owner->m_racer : owner->m_racer;   // equal arms (see above)
        if (t->m_id == racer->progress.CarId()) {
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
    virtual void StopCrashing();
};

// The racer record's virtual slot 3 (+0xC), as 0x11FC60 calls it.
struct IRacerSlot3
{
    virtual void S0(); virtual void S1(); virtual void S2();
    virtual void StartCrashing(int arg);
};
// The player flow's virtual slot 3, as 0x11FC60 calls it (arguments 0x15, 0).
struct IFlowSlot3
{
    virtual void S0(); virtual void S1(); virtual void S2();
    virtual void Notify(int what, int arg);
};
extern int g_rumbleCrashCrashJoltType0Samll1Large;     // 0x003C845C (0 = small motor, 1 = large)
extern float g_rumbleCrashCrashJoltAmount00To10;        // 0x003C8460
extern float g_rumbleCrashCrashJoltTimeS;               // 0x003C8464
extern float g_rumbleCrashCrashFadeTimeS;               // 0x003C8468

// CInput::JoltSmall / JoltLarge (0x17F00 / 0x17F60, src/input/menuinput.cpp), which the game expands here: the small and the
// large motor of the controller. No jolt while rumble is off or in the menus.
static __forceinline void JoltSmallInline(CInput *in, char player, float time)
{
    if (in->rumbleOff || g_replayPlaying || g_frontEndShared.m_screen)
        return;
    if (in->CanRumble(player, 1) && time > in->smallTime[player])
        in->smallTime[player] = time;
}
// Must stay: the time stored before the amount, and the fade global read in here.
static __forceinline void JoltLargeInline(CInput *in, char player, float amount, float time)
{
    if (in->rumbleOff || g_replayPlaying || g_frontEndShared.m_screen)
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
// The car crashes: marks it as crashed by racer `crasher` (its slot), tells the racer (`crashInfo` is handed on to it) and, for a
// local player, the player flow and the controller's motors. Does nothing if the car has already crashed.
// In a crash event the heavy cars ("HEVY..") get three times their mass until StopCrashing.
void CVehicle::StartCrashing(int crasher, int crashInfo)
{
    if (m_crashed)
        return;
    m_racerIndex = (char)crasher;
    if (g_game.IsCrashMode()) {
        CrashScoreAddCar(&g_crashScore, (char *)this);
        char name[13];
        CgsIDToTrimmedString(m_racer->progress.CarId(), name);
        if (!strncmp(name, "HEVY", 4))
            m_mass *= 3.0f;
    }
    if (m_racer->progress.kind == RACERKIND_PLAYER) {
        ((IFlowSlot3 *)&g_playerFlows[m_racer->progress.playerIndex])->Notify(CAMEVENT_CRASH_MODE, 0);
        g_netSession.StartSendBurst();
        m_crashTime = 0.0f;
    }
    ((CB3VehiclePhysics *)this)->Arm((char)crasher, crashInfo);
    m_powerslide = POWERSLIDE_NONE;
    m_boosting = 0;
    m_boostStart = 0;
    ((IRacerSlot3 *)m_racer)->StartCrashing(crashInfo);
    SetRealisticMomentsOfInertia();
    if (m_racer->progress.kind == RACERKIND_PLAYER) {
        int player = m_racer->progress.playerIndex;
        switch (g_rumbleCrashCrashJoltType0Samll1Large) {
        case JOLTTYPE_SMALL:
            JoltSmallInline(&g_game.input, player, g_rumbleCrashCrashJoltTimeS);
            break;
        case JOLTTYPE_LARGE:
            JoltLargeInline(&g_game.input, player, g_rumbleCrashCrashJoltAmount00To10, g_rumbleCrashCrashJoltTimeS);
            break;
        }
    }
}

// FUNCTION: 0x0011fe90
// Ends the crash that StartCrashing began, once the racer allows it (mayStopCrashing): resets the crash state and tells the racer, puts the
// car back on the road at speed (not a network player's car, nor an AI's that runs on simple physics), gives heavy cars their
// normal mass back in a crash event, and makes the car invincible for a second.
// Must stay: `rc` assigned inside the condition.
void CVehicle::StopCrashing()
{
    ((CEntityTable *)&g_carMgr)->ResetRacerSlot(m_racer->progress.slot);
    if (!m_crashed || !m_racer->progress.mayStopCrashing)
        return;
    ((CB3VehiclePhysics *)this)->CB3VehiclePhysics::Reset();
    ((IRacerSlot4 *)m_racer)->StopCrashing();
    bool notNetwork = true;             // must have its own read of the kind
    if (m_driverKind == DRIVERKIND_NETWORK)
        notNetwork = false;
    unsigned char driver = m_driverKind;
    CRacer *rc;
    if ((driver != DRIVERKIND_AI || (rc = m_racer, rc->progress.car && rc->progress.car->m_fullPhysics)) && notNetwork)
        ResetOnTrack(1, 0);
    if (g_game.IsCrashMode()) {
        char name[13];
        CgsIDToTrimmedString(m_racer->progress.CarId(), name);
        if (!strncmp(name, "HEVY", 4))
            m_mass = m_tuning->m_springs.mass;
    }
    SetDrivingInertia();
    m_invincibleTime = 1.0f;
    m_rampFacesOn = 0;
    m_crashRampFacesOn = 0;
}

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
// Sets what each wheel does (m_skidState, EWheelSkid), which decides its smoke, skid marks and sound: from the difference
// between its rim's speed and the ground's, the drift, the pedals and the speed. Then adds the drag of the surface under it.
// Before the start (driveStage 0) it only looks for wheels that spin on the spot.
#pragma inline_depth(1)
void CVehicle::UpdateWheelStates()
{
    float speed = m_speed;
    int i = 0;
    if (m_racer->progress.driveStage != DRIVESTAGE_GRID) {
        int slow = speed < m_lsdmSpeedLimit * 0.44694445f || m_gearbox.m_gear == -1;
        for (i = 0; i < m_numWheels; i++) {
            CWheelRec *w = &m_wheels[i];
            w->m_skidState = WHEEL_ROLLS;
            if (!w->m_onGround)
                continue;
            CVec4 vel;
            vel.v = ((CPlayerCar *)this)->VelocityAt(&w->m_contactPoint).v;
            float len = vel.Length();
            if (slow) {
                if (Abs(w->m_radius * w->m_spinRate) - len > 2.0f)
                    w->m_skidState = WHEEL_SLIPS;
            } else if (m_racer->progress.atReplayPlace) {
                w->m_skidState = WHEEL_REPLAY;
            } else {
                // The two tests jump to the same place, as if they were joined by ||.
                if (m_powerslide == POWERSLIDE_RIGHT)
                    goto drifts;
                if (m_powerslide == POWERSLIDE_LEFT) {
                drifts:
                    w->m_skidState = WHEEL_DRIFTS;
                    if (m_lastBrake > 0.8f) {
                        w->m_skidState = WHEEL_SKIDS;
                    } else if (i < 2) {
                        if ((m_powerslide == POWERSLIDE_LEFT && m_lastSteer < 0.0f) ||
                            (m_powerslide == POWERSLIDE_RIGHT && m_lastSteer > 0.0f))
                            w->m_skidState = WHEEL_SKIDS;
                    } else if (m_lastThrottle > 0.8f) {
                        w->m_skidState = WHEEL_SKIDS;
                    }
                } else {
                    if (m_speed * 2.2369363f < m_maxSpeedInBoost - krTopSpeedMargin) {
                        if (Abs(w->m_radius * w->m_spinRate) - len > krWheelSlipSpeed) {
                            w->m_skidState = WHEEL_SKIDS;
                            goto drag;
                        }
                    }
                    if (speed > 29.0f && i < 2) {
                        WheelNormalise(&vel);
                        if (WheelDot(&m_steerMatrix.row[2], vel) < 0.99f)
                            w->m_skidState = WHEEL_DRIFTS;
                    }
                }
            }
        drag:
            AddSurfaceDrag(w->m_surface & 0xFF);
        }
    } else {
        m_wheelspin = 0;
        for (i = 0; i < m_numWheels; i++) {
            if (Abs(m_wheels[i].m_spinRate * m_wheels[i].m_radius) > 2.0f) {
                m_wheels[i].m_skidState = WHEEL_SPINS;
                m_wheelspin = 1;
            }
        }
    }
}
#pragma inline_depth()

// FUNCTION: 0x001202a0
// The drag off the road: a force against the direction of travel, proportional to speed (in units of 100 mph) and mass, with a
// factor per surface type. Only the SURFACE_OFFLINE_ types have one. krSteepSlopeY is only the number -0.7 here. Called once per
// wheel on the ground.
// Must stay Vec4Add: `+=` is not always expanded here.
void CVehicle::AddSurfaceDrag(int type)
{
    float f = m_speed;
    CVec4 &c0 = m_direction;
    CVec4 &imp = m_force;
    switch (type) {
    case SURFACE_OFFLINE_PAVEMENT:
        f = f * 0.0223693624f;
        f = f * m_mass;
        f = f * krSteepSlopeY;
        imp = Vec4Add(imp, c0 * f);
        break;
    case SURFACE_OFFLINE_TARMAC: case SURFACE_OFFLINE_CONCRETE:
        f = f * 0.0223693624f;
        f = f * m_mass;
        f = f * krOffroadDragLow;
        imp = Vec4Add(imp, c0 * f);
        break;
    case SURFACE_OFFLINE_DIRT: case SURFACE_OFFLINE_GRASS:
        f = f * 0.0223693624f;
        f = f * m_mass;
        f = f * -1.2f;
        imp = Vec4Add(imp, c0 * f);
        break;
    case SURFACE_OFFLINE_GRAVEL: case SURFACE_OFFLINE_SAND: case SURFACE_OFFLINE_SNOW: case SURFACE_OFFLINE_RUMBLE_STRIP:
        f = f * 0.0223693624f;
        f = f * m_mass;
        f = f * krOffroadDragHigh;
        imp = Vec4Add(imp, c0 * f);
        break;
    }
}

// FUNCTION: 0x001203a0
// The inverse inertia of a car that is driven: fixed values, whatever its size. A crashed car gets the real ones
// (SetRealisticMomentsOfInertia, vehicle/rigidbody.cpp).
void CVehicle::SetDrivingInertia()
{
    SetInertia(0.0008f, 0.0011f, 0.0013f);
    if (!m_racer)
        return;
    char name[13];
    CgsIDToTrimmedString(m_racer->progress.CarId(), name);
    static float g_hevyTuning[3] = { 0.0007f, 0.0006f, 0.0004f };   // 0x0041A4EC (.data)
    if (strcmp(name, "HEVYCAR5") == 0 || strcmp(name, "HEVYCAR6") == 0)
        SetInertia(0.00075f, 0.0008f, 0.0011f);
    else if (!strncmp(name, "HEVY", 4))
        SetInertia(g_hevyTuning[2], g_hevyTuning[1], g_hevyTuning[0]);
}
#include "vehicle/contactstore.h"       // g_contactStore 0x005A3AA0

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

// TorqueAt and ApplyForce (0x1064B0) must be called in 0x1205E0, not expanded: these wrappers under inline_depth(0) do that.
#pragma inline_depth(0)
static __forceinline void TorqueAtOutOfLine(CCarEntity *e, CVec4 &out, const CVec4 &point, const CVec4 &force)
{
    e->TorqueAt(out, point, force);
}
static __forceinline void ApplyForceOutOfLine(CCarEntity *e, const CVec4 &force, const CVec4 &point)
{
    e->ApplyForce(force, point);
}
#pragma inline_depth()

// The spin (rad/s) above which a push adds no more turn.
float g_impulseCapSpin = 3.0f;            // 0x003EBF64
float g_forceCapSpin = 2.0f;          // 0x003EBF68

// FUNCTION: 0x001205e0
// ApplyForce, but only the straight push when the car drifts to one side (m_powerslide), or when it already turns faster than
// g_forceCapSpin the way the force would turn it.
// Must stay: `extern inline`, and `plain` as a bool.
extern inline void CCarEntity::ApplyForceCapped(const CVec4 &force, const CVec4 &point)
{
    const CVehicle *v = (const CVehicle *)this;
    CVec4 d = v->m_angVelocity;
    CVec4 t;
    TorqueAtOutOfLine(this, t, point, force);
    bool plain = v->m_powerslide == POWERSLIDE_RIGHT || v->m_powerslide == POWERSLIDE_LEFT;
    if (!plain)
        plain = Abs(d.y) > g_forceCapSpin && SameSign(d.y, t.y);
    if (plain)
        m_force.v = _mm_add_ps(m_force.v, force.v);
    else
        ApplyForceOutOfLine(this, force, point);
}

#include "traffic/carview.h"
// FUNCTION: 0x001204c0
// Sets the car going straight ahead at this speed (m/s), with the wheels' spin and the gear that belong to it.
void CVehicle::SetForwardSpeed(float forwardSpeed)
{
    if (IsNearZero(forwardSpeed))
        forwardSpeed = 0.0f;
    CVec4 v = m_matrix->row[2] * forwardSpeed;
    SetVelocity(v);
    float speed = m_speed;
    for (int i = 0; i < m_numWheels; i++)
        m_wheels[i].m_spinRate = speed / m_wheels[i].m_radius;
    m_gearbox.m_engineSpeed = (m_gearbox.m_knee2 + m_gearbox.m_knee1) * 0.5f;
    m_gearbox.m_gear = m_gearbox.Select(m_gearbox.m_engineSpeed, 0.0f, m_speed, m_wheels[2].m_radius);
    m_gearbox.m_shiftUpDelay = -1.0f;
    m_gearbox.m_shiftDownDelay = 1.0f;
    m_gearbox.m_shiftTime = -1.0f;
    m_gearbox.m_shifting = 0;
}

// ApplyImpulse with the limit of ApplyForceCapped, at the spin g_impulseCapSpin.
// FUNCTION: 0x001206d0
// `plain` must stay a bool: the condition inside the if gives another order of the two arms.
void ApplyImpulseCapped(CVehicle *car, const CVec4 &point, const CVec4 &impulse)
{
    CVec4 d = car->m_angVelocity;
    CVec4 pos = car->m_matrix->row[3];
    int slide = car->m_powerslide;
    CVec4 t = Vec4Cross(Vec4Sub(point, pos), impulse);
    bool plain = slide == POWERSLIDE_RIGHT || slide == POWERSLIDE_LEFT || (Abs(d.y) > g_impulseCapSpin && SameSign(d.y, t.y));
    if (plain)
        car->m_impulse = Vec4Add(car->m_impulse, impulse);
    else
        ((CCarEntity *)car)->ApplyImpulse(impulse, point);
}

// Writes the identity matrix. Must go through a CVec4 temporary: it gives the caller its aligned stack frame.
static __forceinline void SetIdentityRows(CMatrix *basis)
{
    CVec4 row;
    row = g_vecX;
    basis->row[0] = row;
    row = g_vecY;
    basis->row[1] = row;
    row = g_vecZ;
    basis->row[2] = row;
    row = g_vecOrigin;
    basis->row[3] = row;
}

// A 64-bit car id compared as two words.
static __forceinline bool IdIs(unsigned lo, unsigned hi, unsigned kLo, unsigned kHi)
{
    return lo == kLo && hi == kHi;
}

// FUNCTION: 0x0011a8f0 ?PrepareCar@CCarSlot9Base@@
// Attaches the car to its racer: `in` is a CRacer, not a player's input. Sets the matrices, tuning record and gearbox, a
// collision box of fixed width for three car models (HSPCCAR23, 24 and 25; m_boxMax / m_boxMin), and clears what the last race left.
// Must stay: m_lastDriftPushShare and m_driftPushShare both copied straight from m_driftSlideMax, and m_buttons cleared in front of
// the first copy.
bool CCarSlot9Base::PrepareCar(CPlayerInput *in)
{
    CVehicle *car = (CVehicle *)this;
    car->BindModel(&((CRacer *)in)->Matrix(), ((CRacer *)in)->damage);
    m_racer = (CRacer *)in;
    m_tuning = AcquireTuning(&g_tuningBank, car);
    m_gearbox.Init((CCarView *)this);
    m_racerIndex = -1;
    CgsID id = ((CRacer *)in)->progress.CarId();
    float limit;
    if (id == 0x790798FBA1182C00) {
        m_boxMin.x = -1.2f;
        limit = 1.2f;
        goto setLimit;                  // must share the one store of the limit
    }
    if (id == 0x790798FBA1192600 || id == 0x790798FBA11A2000) {
        m_boxMin.x = -1.015f;
        limit = 1.015f;
    setLimit:
        m_boxMax.x = limit;
    }
    car->SetDrivingInertia();
    m_buttons = 0;
    m_lastDriftPushShare = m_driftSlideMax;
    m_throttle = 0.0f;
    m_brake = 0.0f;
    m_steer = 0.0f;
    m_pedal = 0.0f;
    m_packedCamera = 0;
    m_1418 = 0;
    m_lastThrottle = 0.0f;
    m_lastBrake = 0.0f;
    m_lastSteer = 0.0f;
    m_1428 = 0.0f;
    m_slideTime = 0.0f;
    m_1434 = 0.0f;
    m_fullSteerTime = 0.0f;
    m_boosting = 0;
    m_airTime = 0.0f;
    m_wasInAir = 0;
    m_boostStart = 0;
    m_goodStart = 0;
    m_wheelspin = 0;
    m_startStageA = 0;
    m_startStageB = 0;
    CMatrix *basis = &m_steerMatrix;
    m_driftPushShare = m_driftSlideMax;
    memset(basis, 0, sizeof(CMatrix));
    SetIdentityRows(basis);
    m_invincibleTime = -1.0f;
    m_crashResistance = 1.0f;
    m_driveForce = 0.0f;
    m_powerslide = POWERSLIDE_NONE;
    m_streamIndex = 0;
    m_trafficInvulnerableTime = 0.0f;
    m_noSteerDrag = 0;
    m_behindPlayer = 0;
    m_trafficInvulnerable = 0;
    m_usedRamp = 0;
    m_comHeight = (m_boxMax.y - m_boxMin.y) * 0.1f;
    m_maxSpeedInBoost = m_tuning->m_maxSpeedInBoost;
    m_steerAwaySide = 0;
    m_crashTime = 0.0f;
    m_def->speed = 0.0f;
    m_damage->gear = 0;
    m_damage->engineRpm = 0;
    m_damage->inAir = 0;
    m_damage->boosting = 0;
    m_damage->powersliding = 0;
    m_damage->boostStart = 0;
    if (g_raceCarPhysicsMonitorId == -1)
        g_raceCarPhysicsMonitorId = 0;
    return true;
}

// AddContactTriangle must stay at this place in the file: its place changes the registers of GetCrashingDrivingControls 0x118410.
// A contact triangle: three corners and its plane (the normal's y is at +0x34).
struct CContactTri
{
    CVec4 v[3];                         // +0x00
    CVec4 n;                            // +0x30
};
// What AddContactTriangle fills for DoDrivingWorldCollision: the matrix from the world to the car, the car's box, the sums and
// counts of the places touched, and the lowest surface type that is not 0. Faces that point up go to sumFloor / nFloor /
// countFloor, steep ones to sumSteep / countSteep, with the least and greatest component of their normals in nLo / nHi.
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
// Adds one triangle to the car's contact sums, if it cuts the car's box. Left out: in a crash event a crash ramp, and
// everything while a wheel is on one; a wall with two corners close together; and a floor that touches the box
// higher than 0.35 m above the car's origin.
void __stdcall AddContactTriangle(CVehicle *car, const CContactTri *tri, unsigned short surface, CContactAccum *acc)
{
    if (g_game.IsCrashMode()) {
        if ((char)surface == SURFACE_CRASH_RAMP)
            return;
        for (int i = 0; i < car->m_numWheels; i++) {
            if (*(char *)&car->m_wheels[i].m_surface == SURFACE_CRASH_RAMP)
                return;
        }
    }
    CVec4 p[3];
    TransformPointsInline(&acc->m, p, tri->v, 3);
    if (Abs(tri->n.y) < kFifth) {
        CVec4 d = Vec4Sub(p[0], p[1]);
        if (Abs(d.y) < 0.5f && d.x * d.x + d.z * d.z < kFifth)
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
        if (c.y > kPoint35)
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
// Moves a network player's car on by `steps` steps of dt, from the last place received to now (net/networkcarphysics.cpp).
// `dtBits` is dt, a float passed as an int. The controls and the driving forces are worked out once, for all steps. While
// more than one step remains, two are done as one of double length.
void CPlayerCar::AdvanceSteps(int dtBits, int steps)
{
    float dt = *(float *)&dtBits;
    CVehicle *car = (CVehicle *)this;
    CCarObject *obj = (CCarObject *)this;
    int i = steps;                      // must be copied before the first call
    car->CacheWorldTriangles(steps);
    GetDrivingControls();
    car->CollideWheels();
    for (int w = 0; w < m_numWheels; w++)
        m_wheels[w].m_lastRideHeight = m_wheels[w].m_rideHeight;
    CVec4 driveForce;
    driveForce = m_force;
    CVec4 driveTorque;
    driveTorque = m_torque;
    ApplyDrivingForces(car, dt);
    driveForce = Vec4Sub(m_force, driveForce);
    driveTorque = Vec4Sub(m_torque, driveTorque);
    bool two = i > 1;
    if (steps > 0) {
        do {
            if (i < steps) {
                m_force = driveForce;
                m_torque = driveTorque;
            }
            m_touching = 0;
            m_pushedBack = 0;
            if (car->DoDrivingWorldCollision()) {
                m_powerslide = POWERSLIDE_WALL;
                m_touching = 1;
            } else if (m_powerslide == POWERSLIDE_WALL) {
                m_powerslide = POWERSLIDE_NONE;
            }
            if (i < steps)
                car->CollideWheels();
            if (two)
                car->UpdateSuspension(dt * 2.0f);
            else
                car->UpdateSuspension(dt);
            if ((m_speed < 0.5f && m_throttle <= 0.1f) || m_racer->progress.driveStage == DRIVESTAGE_GRID || m_racer->progress.driveStage == DRIVESTAGE_STOPPED) {
                m_velocityX = 0.0f;
                m_velocityY = 0.0f;
                m_velocityZ = 0.0f;
                m_speed = 0.0f;
                m_force.x = 0.0f;
                m_force.z = 0.0f;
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
    if (m_invincibleTime >= -0.0001f)
        m_invincibleTime = m_invincibleTime - (float)steps * dt;
    for (int p = 0; p < obj->model->parts->count; p++) {
        if (obj->partState->state[p] == PART_DETACHED) {
            car->CollideHingedPartWithWorld(p);
            UpdateHingedPart(car, p, dt);
        }
    }
    UpdateWobble(m_racer);
    car->CopyDriveState();
    car->UpdateWheelStates();
}

// Must stay a wrapper: a direct call from the functions below changes the registers of 0x10DCA0 and 0x10DD20.
static __forceinline void CrashStartRacer(void *car, int slot, const CSlotContact *contactPair, const CRaceResult *crashInfo)
{
    StartCrashOfRaceCar(&g_crashActionDirector, (CSlotCar *)car, slot, contactPair, crashInfo);
}
static inline float MvpDot3(const CVec4 &a, const CVec4 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline CVec4 MvpAdd(const CVec4 &a, const CVec4 &b) { CVec4 r; r.v = _mm_add_ps(a.v, b.v); return r; }

void __stdcall GetCrashingDrivingControls(CVehicle *car);            // 0x00118410 (vehicle/localplayercar.cpp)
#define g_nearRampKinds IN_OBJECT(g_world, 0x1269e8, int (*)[])  // 0x007353E8 (world/eventdata.h) per racer slot: the kind of the crash ramp nearest to the car
bool IntersectSegmentTriangle(const CVec4 *seg, const CVec4 *v0, const CVec4 *v1, const CVec4 *v2,
                              float *t, float *u, float *v);  // 0x001B2230 (src/cg1/math/intersection.cpp)
// CVehicle::CrashStep (0x123000) must be called directly from StepPhysics and PoolCarUpdate (trafficwreck.cpp), not through a
// wrapper: that changes the registers of DetachPart 0x125A50. The AddBodyPart calls below it do need one (CrashFindWheel).
void __fastcall CarGatherContacts(CVehicle *car);                  // 0x00122D00

// The car's vtable as an interface with no definitions. Slot 9 must be called through it: called on CPlayerCar, the
// compiler binds the call to that class's own 0x10F670, while the local player's car needs 0x117F90 (the pad reader).
struct CMvpCarSlots
{
    virtual void Update(); virtual void Release(); virtual void StartCrashing(); virtual void StopCrashing(); virtual void GatherContacts();
    virtual void OutsideStream(); virtual void SetInput(); virtual void SetUpCollisionBools();
    virtual void DoCrashBreaker(int arg); virtual void GetDrivingControls();
};

// FUNCTION: 0x0011be40 ?PlayerCar_GatherCrashContacts@@
// The virtual GatherContacts (slot 4) of a player's car: nothing unless it has crashed, because StepPhysics does it for a
// driven one.
void __fastcall PlayerCar_GatherCrashContacts(CVehicle *car)
{
    if (car->m_crashed)
        CarGatherContacts(car);
}

// FUNCTION: 0x00123790 ?CastWheelRay@CVehicle@@
// Casts a line from top to bot through the triangles near the car (m_contacts) and gives the nearest hit: the triangle's
// index and the distance from top in metres. For a racer's car that has not crashed only ground and crash ramps count; a
// crashed car ignores triangles that do not face the same way as its roof. As a side effect the damage that
// the car takes from hits (damageScale) is 0.2 while a crash ramp comes last in the list, and goes back to 1.2 after it.
bool CVehicle::CastWheelRay(const CVec4 *top, const CVec4 *bot, int *idx, float *dist)
{
    CVehicle *car = this;
    char st = car->m_driverKind;
    bool driven = st == DRIVERKIND_LOCAL || st == DRIVERKIND_AI || st == DRIVERKIND_NETWORK;
    CVec4 seg[2];
    seg[0] = *top;
    seg[1] = *bot;
    *dist = 999.0f;
    *idx = -1;
    for (int i = 0; i < car->m_contacts->count; i++) {
        int id = ((const CSurfaceId *)car->m_contacts->ids)[i].Type();
        bool ok = !driven || car->m_crashed || id == SURFACE_CRASH_RAMP || (id >= SURFACE_NONE && id <= SURFACE_ROAD_SNOW)
            || (id >= SURFACE_OFFLINE_TARMAC && id <= SURFACE_OFFLINE_RUMBLE_STRIP);
        if ((!car->m_crashed || !(car->m_contacts->tris[i].row[3].Dot(car->m_matrix->row[1]) < 0.25f)) && ok) {
            // Each corner must be reached through m_contacts again: a local pointer to the triangle gives other registers.
            float t, u, v;
            if (IntersectSegmentTriangle(seg, &car->m_contacts->tris[i].row[0],
                                         &car->m_contacts->tris[i].row[1],
                                         &car->m_contacts->tris[i].row[2], &t, &u, &v) && t < *dist) {
                *dist = t;
                *idx = i;
            }
        }
        if (id == SURFACE_CRASH_RAMP) {
            car->m_damage->fx.damageScale = kFifth;
        } else {
            SCarDamage *damage = car->m_damage;
            if (damage->fx.damageScale == kFifth)
                damage->fx.damageScale = 1.2f;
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
struct SWheelRide                       // CWheelRec from its radius on
{
    float radius;                       // +0x00
    char  pad04[0x24 - 4];
    float restHeight;                   // +0x24
};

// FUNCTION: 0x001239c0 ?CollideWheels@CVehicle@@
// Finds the ground under each wheel. Keeps the wheel's last place and contact point, then casts a line from the top of its
// travel to its lowest place (CastWheelRay). A hit gives the contact point, the normal (the car's up axis on steep
// triangles), the surface and the wheel's height in the car (m_rideHeight); without one the wheel hangs in the air. Last,
// a line of 30 m straight down from the car's origin: the height above the ground and the ground's normal there
// (groundDist, groundNormal), for the shadow and the effects, and the car's own m_surface (else that of the first wheel).
// A bent wheel (PART_DETACHED) reaches down less far by a quarter of its radius; one that is off (PART_FLYING) finds no ground.
// Must stay: no local pointers to the triangle, the list or the damage record; each use reads them again.
void CVehicle::CollideWheels()
{
    CONV_STACK_THIS();
    CVehicle *c = this;
    CVec4 up0 = m_matrix->row[1];
    for (int w = 0; w < m_numWheels; w++) {
        c->m_wheels[w].m_lastPos = c->m_wheels[w].m_pos;
        c->m_wheels[w].m_lastContactPoint = c->m_wheels[w].m_contactPoint;
    }
    // Up to six wheels: trucks have six.
    CVec4 top[6], bot[6];
    float topY[6], botY[6];
    for (int w = 0; w < m_numWheels; w++) {
        const CMatrix *wm = m_wheelMounts[w];
        top[w] = wm->row[3];
        bot[w] = top[w];
        float travel = w < 2 ? m_travelFront : m_travelRear;
        const SWheelRide *ride = &CarAt<SWheelRide>(this, 0x870 + w * 0xC0);    // must be this address
        top[w].y = ride->radius + ride->restHeight;
        bot[w].y = ride->restHeight - travel * 0.75f - ride->radius;
        topY[w] = top[w].y;
        botY[w] = bot[w].y;
        if (m_damage->wheelState[w] == PART_DETACHED) {
            CVec4 droop;
            droop.v = _mm_setzero_ps();
            droop.y = m_wheels[w].m_radius * 0.25f;
            bot[w] = Vec4Add(bot[w], droop);
        }
    }
    TransformPointsInline(m_matrix, top, top, m_numWheels);
    TransformPointsInline(m_matrix, bot, bot, m_numWheels);
    float hi = MaxF(topY[1], topY[m_numWheels - 1]);
    float lo = MinF(botY[1], botY[m_numWheels - 1]);
    CVec4 dir = up0 * (0.0f - (hi - lo));
    for (int w = 0; w < m_numWheels; w++) {
        CWheelRec *wheel = &c->m_wheels[w];
        int idx;
        float dist;
        if (m_damage->wheelState[w] != PART_FLYING && CastWheelRay(&top[w], &bot[w], &idx, &dist)) {
            wheel->m_onGround = 1;
            if (m_contacts->tris[idx].row[3].y < kFifth)
                wheel->m_contactNormal = m_matrix->row[1];
            else
                wheel->m_contactNormal = m_contacts->tris[idx].row[3];
            CSurfaceId sid = ((const CSurfaceId *)m_contacts->ids)[idx];
            int b = sid.Type();
            if ((b >= 0 && b <= 0xB) || (b >= 0xC && b <= 0x14) || sid.Type() == 0x26)
                *(CSurfaceId *)&wheel->m_surface = sid;
            float len = dir.Length();
            wheel->m_contactPoint = MvpAdd(top[w], dir * (dist / len));
            wheel->m_rideHeight = (topY[w] - dist) + wheel->m_radius;
        } else {
            float r = wheel->m_radius;
            wheel->m_onGround = 0;
            wheel->m_landed = 0;
            wheel->m_contactPoint = Vec4Sub(wheel->m_pos, m_matrix->row[1] * r);
            wheel->m_contactNormal = m_matrix->row[1];
        }
    }
    m_surface = m_wheels[0].m_surface;
    float best = 1000.0f;
    CVec4 seg[2];
    seg[0] = m_matrix->row[3];
    seg[1] = seg[0];
    seg[1].y = m_matrix->row[3].y - 30.0f;
    m_damage->groundDist = 9999.0f;
    for (int i = 0; i < m_contacts->count; i++) {
        float t, u, v;
        if (IntersectSegmentTriangle(seg, &m_contacts->tris[i].row[0],
                                     &m_contacts->tris[i].row[1],
                                     &m_contacts->tris[i].row[2], &t, &u, &v) && t < best) {
            best = t;
            m_damage->groundDist = t * 30.0f;
            *(CRow3 *)m_damage->groundNormal = *(const CRow3 *)&m_contacts->tris[i].row[3];
            m_surface = (unsigned short)m_contacts->ids[i];
        }
    }
    m_wheelsCollided = 1;
}


#include "physics/partfx.h"         // AddHit
#include "render/viewrender.h"      // InvertRigid 0x40AE0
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
extern CVec4F g_dentScaleA;           // 0x0040AF40 (also declared in src/physics/partdamage.cpp)
extern CVec4F g_dentScaleB;           // 0x0040AF50
// ImpactVehicleDeform 0x12FA40 (src/physics/partdamage.cpp, explained there) as the game expands it in SuspensionStep: damages the
// car by one hit. Without the scaling of hits on the body by damageScale, because the only caller passes DAMAGECAUSE_LANDING
// on a wheel. The ids are heavy cars: HEVYCAR7, 8, 9, 10 and HSPCCAR36, then HEVYCAR29.
static __forceinline void ImpactVehicleDeformInl(SCarDamage *damage, int trafficType, SCarPartFx *D, CVehicle *car, SCarDefinition *def, unsigned __int64 id,
                                              int slotType, int damageCause, const CVec4 *at, const CVec4 *dir, float strength, bool atOnce)
{
    D->damage = damage;
    if (!damage)
        return;
    D->def = def;
    if (!def)
        return;
    D->model = D->def->model;
    if (!D->model)
        return;
    if (0.0f >= strength)
        return;
    if (D->fragile && damageCause == DAMAGECAUSE_LANDING)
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
        D->weightClass = HIT_WEIGHT_3;
    } else {
        if (length > 5.5f)
            D->weightClass = HIT_WEIGHT_LONG;
        else
            D->weightClass = HIT_WEIGHT_CAR;
        if (id == 0x7704283867D5A000ui64 || id == 0x7704283867FCB000ui64 || id == 0x770428386823C000ui64
            || id == 0x7704283866EE2E00ui64 || id == 0x790798FBA1422A00ui64)
            D->weightClass = HIT_WEIGHT_LONG;
        else if (id == 0x77042838671E0800ui64)
            D->weightClass = HIT_WEIGHT_2;
    }
    D->ownSlotType = slotType;
    D->damageCause = damageCause;
    D->hitStrength = strength;
    D->car = car;
    D->carId = id;
    D->m_188 = 0;
    // HIT_WEIGHT_LONG must keep its own label although the default does the same.
    switch (D->weightClass) {
    case HIT_WEIGHT_LONG:
        D->hitStrength *= 0.00015625f;
        break;
    case HIT_WEIGHT_2:
        D->hitStrength *= 0.00020833334f;
        break;
    case HIT_WEIGHT_CAR:
        D->hitStrength *= 0.0003125f;
        break;
    default:
        D->hitStrength *= 0.00015625f;
        break;
    }
    if (D->fragile)
        D->hitStrength *= 1.5f;
    const CMatrix *om = (const CMatrix *)D->def;
    CMatrix inv;
    inv.row[0].v = om->row[0].v;
    inv.row[1].v = om->row[1].v;
    inv.row[2].v = om->row[2].v;
    inv.row[3].v = om->row[3].v;
    InvertRigid(&inv);
    D->hitPos = TransformPoint(inv, *at);
    *(CVec4 *)D->hitDir = TransformDirection(inv, d);
    for (int i = 0; i < D->def->model->numParts; i++)
        D->wearBefore[i] = D->damage->partWear[i];
    if (D->hitStrength > 5.0f)
        D->WearByHit(D->hitStrength);
    CVec4 *hd = (CVec4 *)D->hitDir;
    if (D->IsRoofHit()) {
        D->hitStrength = D->damageScale * D->hitStrength;
    } else {
        float mag17c = D->hitStrength;
        hd->v = _mm_mul_ps(hd->v, _mm_load1_ps(&mag17c));
        if (D->fragile)
            *hd *= g_dentScaleB;
        else
            *hd *= g_dentScaleA;
        if (1.52587890625e-05f > D->hitStrength)      // 1/65536 (0x384208)
            return;
        if (IsNearZero(*hd))
            return;
        hd->Normalise();
        if (D->model->canDeform) {
            D->NearestParts(&D->hitPos, &D->nearestPointA, &D->nearestPointB, &D->nearestShare);
            D->ClearOpposedHit(D->nearestPointA);
            D->ClearOpposedHit(D->nearestPointB);
        }
    }
    if (D->damageScale <= 1.0f)
        D->damageScale = 3.0f;
    D->hitStrength *= 0.0125f;
    D->hitStrength = ClampF(D->hitStrength, 0.0f, 1.0f);
    D->fullHitStrength = D->hitStrength;
    if (!atOnce) {
        float lim = g_frameTime * 20.0f;
        if (D->hitStrength > lim) {
            AddHit(D->hitDir, D, &D->hitPos, D->hitStrength - lim);
            D->hitStrength = lim;
        }
    }
    D->WorkInHit();
}
// The suspension and the wheels, the body of UpdateSuspension 0x123FD0 below. Three loops over the wheels: the springs, the
// landing impulses, and the wheels' spin and model matrices.
__forceinline void CVehicle::SuspensionStep(float dt)
{
// The wheel must be indexed at every use, not walked with a pointer.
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
    const CVec4 *up = (m_matrix ? m_matrix : 0)->row + 1;   // the null test has no effect: it only changes the registers
    for (w = 0; w < m_numWheels; w++) {
        CVec4 &nrm = WHEEL.m_contactNormal;
        WHEEL.m_bump = 0;
        WHEEL.m_landed = 0;
        if (m_damage->wheelState[w] == PART_FLYING)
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
                    lp = nrm * missing; // must go through lp, though it is no place of a wheel here
                    sumPush = Vec4Add(sumPush, lp);
                    numPushes++;
                }
            } else if (m_crashed && hang > travel * 0.75f) {
                hang = travel * 0.75f;
            }
            // The force of the spring and its damper, along the ground's normal. On a 50 Hz PAL console a frame is 1.2 times
            // as long, and only the damper takes that into account here.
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
                // A wreck's spring gets weaker the further the wheel hangs down, from half of the way to its lowest place on.
                float t = hang / (travel * 0.75f);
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
                // The impulse goes along the car's up row, not along the wheel's contact normal.
                float j = ContactImpulse((CB3CollidingBody *)this, up, &pos, &v, 0.0f, &imp[w]);
                if (j > 0.0f) {
                    WHEEL.m_landed = 1;
                    hits++;
                    // A hard landing on a front wheel damages the local player's crashed car.
                    if (m_crashed && m_driverKind == DRIVERKIND_LOCAL && w < 2 && j > 2000.0f) {
                        CgsID id = m_racer->progress.CarId();
                        ImpactVehicleDeformInl(m_damage, 0, &m_damage->fx, this, m_def, id, SLOTTYPE_PLAYER_CAR, DAMAGECAUSE_LANDING, &pos, &nrm, j * 0.5f, false);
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
                    // Must stay double arithmetic with float literals.
                    float s = (float)((fabs(lat) + 1.0f) * m_mass * (int)m_numWheels * -0.75f);
                    dirv *= s;
                    if (!isRacer && !m_damage->deformed)
                        dirv *= 0.5f;
                    ((CCarEntity *)this)->ApplyForce(dirv, *cp);
                }
            }
        } else {
            // In the air: the wheel hangs at its lowest place, three quarters of the travel below its rest height. The rest of
            // this arm changes nothing: `fr` is always 0 (1 - 4 / 3, clamped).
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
            lp.v = m_wheelMounts[w]->row[3].v;
            lp.y = y0;
            pos = TransformPoint(*m_matrix, lp);
        }
    }
    if (numPushes > 0)
        m_pushOut = Vec4Add(m_pushOut, sumPush * (1.0f / (float)numPushes));
    // The landing impulses, shared among the wheels that landed. They replace the upward part of the impulses so far. The fifth and
    // sixth wheel of a truck are counted in `hits` but get no impulse here.
    if (hits > 0) {
        CVec4 upr;
        upr.v = m_matrix->row[1].v;
        float d = m_impulse.Dot(upr);
        upr *= d;
        m_impulse -= upr;
        for (w = 0; w < 4; w++) {
            CVec4 &force = imp[w];          // must be declared before wheel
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
        if (m_damage->wheelState[w] == PART_FLYING)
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
        *(int *)&wm->row[3].y = *(int *)&WHEEL.m_lastRideHeight;    // copied as an integer
        // A bent wheel is tilted by 20 degrees.
        if (m_damage->wheelState[w] == PART_DETACHED) {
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

// FUNCTION: 0x00123fd0 ?UpdateSuspension@CVehicle@@QAEXM@Z
// The suspension and the wheels of one step: see SuspensionStep.
// The body must stay in a forceinline member: CONV_STACK_THIS would make every use read `this` from the stack again.
void CVehicle::UpdateSuspension(float dt)
{
    CONV_STACK_THIS();
    SuspensionStep(dt);
}

#define g_scoreRacers IN_OBJECT(g_world, 0x12b7a8, char (*)[])       // 0x0073A1A8 racer pointers
#define g_racerSlotCars IN_OBJECT(g_world, 0x3c98c, char (*)[])     // 0x0064B38C g_racerSlots[i].m_object (stride 0x30)
// What a car that crashes against the world hands to CSlotCar::StartRaceCarCrashing (0x10DD20): what it hit.
struct CMvpWallCrash
{
    char kind;          // +0 1 = the world
    char b1;            // +1 0
    char pad[2];
    int  surface;       // +4 the contact surface's low byte
    int  z8;            // +8
    int  zC;            // +C
};

// FUNCTION: 0x0011aef0 ?DoDrivingWorldCollision@CVehicle@@
// Contact of a driven car's body with the world. The triangles near the car (m_contacts) and, for a local player's car, the
// chevron walls near it (m_wallQuads, surface 0x20, which also push the car back) are cut with the body's box
// (AddContactTriangle).
// Steep faces touched (countSteep) are a wall. The contact point is taken at a third of the box's height; the car is pushed
// out, loses speed and gets a push along the wall's normal; if it hit fast and head-on enough it crashes (not a network
// player's). If a car that rubs this one touches it on the side away from the wall, the game mode is told that that car
// grinds this one along the wall.
// With only ground touched, just the contact is noted. Returns countSteep, so not 0 when the car touches a wall; 0 also for a wall
// whose normal has no part in the car's own plane, and while the car's contact with the world is off.
//
// ONLY-MATCHING: the volatile store of countSteep, the volatile last read, and the tests whose arms are equal. The mass in
// `fr` must be read through `this`, and the vector `tg` through c, not through n.
int CVehicle::DoDrivingWorldCollision()
{
    CVehicle *c = this;
    CB3StageLogic *mode = g_session->mode;
    if (!(c->m_collisionOff & 5)) {
        int i = 0;                      // must be set first and used as the counts' zero
        CContactAccum acc;
        CRacer *racer = c->m_racer;
        CVehicle *self = (racer->progress.kind != RACERKIND_PLAYER) ? 0 : c;
        acc.m = c->m_invMatrix;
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
        acc.box = *(CAabb *)&c->m_boxMax;
        *(MATCH_VOLATILE int *)&acc.countSteep = i;      // the game loads the count again behind the loop
        acc.countFloor = i;
        acc.car = this;
        for (; i < c->m_contacts->count; i++)
            AddContactTriangle(this, (const CContactTri *)&c->m_contacts->tris[i],
                               ((unsigned short *)c->m_contacts->ids)[i], &acc);
        // equal arms: they only give the count its register
        if (self && ((int)self > (int)c ? self->m_numWallQuads : self->m_numWallQuads) > 0) {
            // Must be this union, as in CContactAccum::surface: it is stored as a 16-bit value.
            union { unsigned short w; struct { unsigned short type : 8, flags : 8; }; } surf;
            surf.w = 0x20;
            int before = acc.countSteep;
            CONV_EXPOSE(surf);
            for (int i = 0; i < self->m_numWallQuads; i++)
                AddContactTriangle(this, (const CContactTri *)&self->m_wallQuads[i], surf.w, &acc);
            if (acc.countSteep > before) {
                CVec4 &f = c->m_force;
                float mass = c->m_mass;
                float k = -1000.0f;
                // Both factors must be named locals.
                CVec4 t;
                t.v = _mm_mul_ps(_mm_mul_ps(c->m_direction.v, _mm_load1_ps(&mass)), _mm_load1_ps(&k));
                f.v = _mm_add_ps(f.v, t.v);
            }
        }
        c->m_contactKind = CONTACTKIND_NONE;
        if (acc.countSteep != 0) {
            CVec4 s;
            // The wall's normal, made horizontal: nLo + nHi or, when they cancel (walls on both sides), one of the two.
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
            CVec4 &pt = c->m_contactPoint;
            pt = acc.sumSteep;
            c->m_contactPoint.y = (c->m_boxMax.y - c->m_boxMin.y) * 0.33f + c->m_boxMin.y;
#pragma inline_depth(0)
            pt.v = TransformPoint(*m_matrix, pt).v;     // must be a call here
#pragma inline_depth()
            CVec4 &n = c->m_contactNormal;
            n = dir;
            c->m_hitStrength = 0.0f;
            c->m_contactSurface = acc.surface;
            c->m_contactKind = CONTACTKIND_WALL;
            CVec4 row0 = m_matrix->row[0];
            CVec4 row2 = m_matrix->row[2];
            s = acc.sumSteep;
            float pen = Abs(s.x - c->m_boxMax.x);
            pen = MinF(pen, Abs(s.x - c->m_boxMin.x));
            pen = MinF(pen, Abs(s.z - c->m_boxMax.z));
            pen = MinF(pen, Abs(s.z - c->m_boxMin.z));
            float a = dir.Dot(row0);
            float b = dir.Dot(row2);
            CVec4 v;
            // a and b must be named locals, and the row 2 product must come first.
            v.v = _mm_add_ps(_mm_mul_ps(row2.v, _mm_load1_ps(&b)), _mm_mul_ps(row0.v, _mm_load1_ps(&a)));
            if (v.Dot(v) < 2.3283064e-10f)
                return 0;
            n = v;
            n.Normalise();
            CVec4 &push = c->m_pushOut;
            push = MvpAdd(push, v * (pen * 1.5f));
            float along = Abs(dir.Dot(c->m_direction));
            float head = Abs(dir.Dot(row2));
            CVec4 &vel4 = c->Velocity();
            if (Abs(head) > 0.707f) {
                float k = 1.0f - (head - 0.707f) * 0.1f;
                CVec4 t = vel4 * k;
                vel4.x = t.x; vel4.y = t.y; vel4.z = t.z;
                vel4.w *= k;
            }
            if (self) {
                CVec4 t = vel4 * self->m_wallCollisionPenalty;
                vel4.x = t.x; vel4.y = t.y; vel4.z = t.z;
                float w = self->m_wallCollisionPenalty;       // the factor is loaded first
                w *= vel4.w;
                vel4.w = w;
                if (self->m_gearbox.m_gear == -1)
                    c->m_1434 *= -1.0f;
            } else if (!c->m_behindPlayer) {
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
            float jm = ContactImpulse((CB3CollidingBody *)this, &n, &point, &pv, 0.0f, &imp) / c->m_mass;
            if (jm > 0.0f) {
                float spd = MinF(c->m_speed, 89.408f);
                float g = MinF(0.9f, along * 1.75f);
                float fr = ((1.0f - spd * 0.011184681f) * 0.9f + (1.0f - g)) * jm * m_mass * 0.175f;
                CVec4 tg = c->m_contactNormal;      // = n, but must be reached from c
                c->m_hitStrength = fr;
                float d = m_matrix->row[1].Dot(tg);
                tg.v = _mm_sub_ps(tg.v, (m_matrix->row[1] * d).v);
                tg.Normalise();
                if (c->m_brake > 0.1f) {
                    CVec4 &f = c->m_impulse;
                    f = MvpAdd(f, tg * fr);
                } else {
                    ApplyImpulseCapped(this, point, tg * fr);
                }
            }
            CMvpWallCrash rec;          // must be declared outside its if
            bool crash;
            if (g_game.IsCrashMode())
                crash = jm > c->m_crashResistance * 10.0f && head > c->m_crashResistance * krCrashModeHeadOnShare;
            else
                crash = *(char *)&c->m_contactSurface != 0x20 && !(c->m_collisionOff & 8)
                        && jm > c->m_crashResistance * krWallCrashImpact && head > c->m_crashResistance * 0.707f;
            if (c->m_racer->progress.kind != RACERKIND_NETWORK && crash) {
                unsigned short sf = c->m_contactSurface;
                rec.b1 = 0;
                rec.kind = 1;
                rec.surface = sf & 0xFF;
                rec.z8 = 0;
                rec.zC = 0;
                // equal arms: they only keep sf in its register
                if ((int)sf > 0)
                    c->m_racer->progress.m4FC = (unsigned char)((sf >> 15) & 1);
                else
                    c->m_racer->progress.m4FC = (unsigned char)((sf >> 15) & 1);
                CrashStartRacer(this, c->m_racer->progress.slot, 0, (const CRaceResult *)&rec);
                return acc.countSteep;
            }
            CVec4 rel;
            rel.v = _mm_sub_ps(c->m_carContactPoint.v, point.v);
            if (c->m_touchingCar == 1 && n.Dot(rel) >= 0.0f) {
                racer = c->m_racer;
                int slot = racer->progress.slot;
                int other = racer->progress.rubbingSlot;
                CRacer *o = other != -1 ? ((CRacer **)g_scoreRacers)[other] : 0;
                if (o && (o->progress.touching[slot] || o->progress.touchedBefore[slot])) {
                    mode->OnRaceCarCollision(RACECONTACT_GRINDING, *(CCarEntity **)(g_racerSlotCars + o->progress.slot * 0x30), (CCarEntity *)c, 1.0f);
                    return acc.countSteep;
                }
            }
            return acc.countSteep;
        }
        if (acc.countFloor != 0) {
            acc.sumFloor = acc.sumFloor * (1.0f / (float)acc.countFloor);
            c->m_contactKind = CONTACTKIND_GROUND;
            c->m_contactPoint = TransformPoint(*m_matrix, acc.sumFloor);
            c->m_contactEnds[0] = c->m_contactPoint;
            c->m_contactEnds[1] = c->m_contactPoint;
            CVec4 &n = c->m_contactNormal;
            n = acc.nFloor;
            n.Normalise();
            c->m_contactSurface = acc.surface;
            CVec4 vel;
            vel.v = ((CPlayerCar *)this)->VelocityAt(&c->m_contactPoint).v;
            CVec4 imp;
            c->m_hitStrength = ContactImpulse((CB3CollidingBody *)this, &n, &c->m_contactPoint, &vel, 0.0f, &imp);
            return acc.countSteep;
        }
        return *(MATCH_VOLATILE int *)&acc.countSteep;   // always 0 here, but must be this read, not `return 0`
    }
    c->m_contactKind = CONTACTKIND_NONE;
    return 0;
}

struct CRaceProgress;
void HandleBoostStart(CRaceProgress *p);     // 0x00197AD0 (score/score.cpp)

// GetDrivingControls must call CVec4::Dot (0x13C60) here, not expand it: this wrapper under inline_depth(0) does that.
#pragma inline_depth(0)
static __forceinline float SlotDotOutOfLine(const CVec4 &a, const CVec4 &b) { return a.Dot(b); }
#pragma inline_depth()

// True when the time `at` (slammedTime or tradePaintTime) is set and not longer than `slack` ago. Must reach the racer
// through progress.racer, read again for each compare.
static __forceinline bool InGap(const CRacer *racer, float CRaceProgress::*at, float slack)
{
    if (0.0f > racer->progress.racer->progress.*at)
        return false;
    if (racer->progress.racer->progress.time > racer->progress.racer->progress.*at + slack)
        return false;
    return true;
}
// What is left of a span of time: 1 at `edge`, 0 at `edge` + `span`.
static __forceinline float GapShare(float edge, const float &span, const float &gap) { return 1.0f - (gap - edge) / span; }
// True before the race has started (the gearbox's Step takes it as its last argument). Must return an int.
static __forceinline int AutoBox(const CRacer *racer) { return racer->progress.driveStage == DRIVESTAGE_GRID; }
// A float field read by value: the compiler then loads it before the other factor.
static __forceinline float FieldValue(const float &v) { return v; }

// FUNCTION: 0x0011ecf0 ?GetDrivingControls@CCarSlot9Base@@UAEXXZ
// Turns the controls into what the car does this frame (a local player's own version reads the pad first): the largest
// steering angle, the gear (m_gear: -1 reverse, 0 neutral, 1.. forward) and the boost start (m_boostStart), the limit on
// the change of steer per frame (m_steerResponse), the wheels' angle, the drive force from the engine, and the start and
// strength of a powerslide.
//
// Must stay: stores and calls written out in both arms of an if, and fields read again rather than kept in locals.
void CCarSlot9Base::GetDrivingControls()
{
    CCarSlot9Base *c = this;
    float mph = c->m_speed * 2.2374146f;
    float awayTime = c->m_hitSteerAwayTime;
    float hitMaxAngle = c->m_hitSteeringMaxAngle;
    float outOfControlTime = c->m_hitTotalOutOfControlTime;
    MATCH_VOLATILE int slide = 0;
    bool steersAway = false;
    bool outOfControl = false;
    bool tradedPaint = false;
    float spd = c->m_speed;
    // The largest steering angle. After a slam the car steers away by itself for a time (steersAway), then the angle goes back
    // to its normal value until outOfControlTime is over; after traded paint the same with 0.6 of the times.
    if (c->m_driverKind != DRIVERKIND_NETWORK) {
        CRacer *racer = c->m_racer;
        if (!InGap(racer, &CRaceProgress::slammedTime, outOfControlTime)) {
            awayTime *= 0.6f;
            outOfControlTime *= 0.6f;
            outOfControl = InGap(c->m_racer, &CRaceProgress::tradePaintTime, outOfControlTime);
            if (outOfControl) {
                tradedPaint = true;
                hitMaxAngle *= krSteerShareC;
            }
        } else {
            outOfControl = true;
        }
        char contact = c->m_touching;
        if (!contact) {
            if (!tradedPaint)
                steersAway = InGap(c->m_racer, &CRaceProgress::slammedTime, awayTime);
            else
                steersAway = InGap(c->m_racer, &CRaceProgress::tradePaintTime, awayTime);
        }
        if (outOfControl && !contact) {
            if (steersAway)
                c->m_steerMaxAngle = c->m_hitSteeringMaxAngle;
            else {
                float share;                // the call must stand in each arm
                if (!tradedPaint)
                    share = GapShare(racer->progress.slammedTime + awayTime, outOfControlTime - awayTime, racer->progress.time);
                else
                    share = GapShare(racer->progress.tradePaintTime + awayTime, outOfControlTime - awayTime, racer->progress.time);
                CVehicleTuning *t = c->m_tuning;
                c->m_steerMaxAngle = (hitMaxAngle - t->m_steerMaxAngle) * share + t->m_steerMaxAngle;
            }
            c->m_steerMaxVelocity = c->m_hitSteeringMaxVelocity;
            c->m_steerDragCoef = c->m_hitSteeringDragCoef;  // must be stored in each arm
            goto haveLock;              // out of two blocks, past the tuning's values
        }
    }
    {
        CVehicleTuning *t = c->m_tuning;
        c->m_steerMaxAngle = t->m_steerMaxAngle;
        c->m_steerMaxVelocity = t->m_steerMaxVelocity;
        c->m_steerDragCoef = t->m_steerDragCoef;
    }
haveLock:
    CRacer *racer = c->m_racer;
    if (racer->progress.driveStage == DRIVESTAGE_RACING) {
        // Racing: full throttle for the first 3 s of a boost start; the choice of reverse or first gear by the pedal that is
        // held at low speed; and the shifts of a manual gearbox.
        if (c->m_boostStart) {
            c->m_brake = 0.0f;
            c->m_throttle = 1.0f;
            c->m_pedal = 1.0f;
            if (c->m_driverKind != DRIVERKIND_NETWORK && g_worldTime - racer->progress.startTime > 3.0f)
                c->m_boostStart = 0;
        }
        int g = c->m_gearbox.m_gear;
        if (g <= 1 && c->m_gearbox.m_shifting == 0) {
            const CMatrix *m = ((CVehicle *)this)->m_matrix;
            CVec4 v;
            v.v = c->Velocity().v;
            float fwd = SlotDotOutOfLine(v, m->row[2]);
            if (g != -1 && c->m_brake > c->m_throttle && c->m_brake > 0.1f && 0.5f > fwd
                && !c->m_boostStart) {
                c->m_gearbox.m_gear = -1;
                c->m_gearbox.m_shifting = 1;
                c->m_gearbox.m_shiftTime = kPoint35;
            } else if (g != 1 && c->m_throttle > c->m_brake && c->m_throttle > 0.1f
                       && fwd > -10.5f) {
                c->m_gearbox.m_gear = 1;
                c->m_gearbox.m_shifting = 1;
                c->m_gearbox.m_shiftTime = kPoint35;
            } else if (g == 0 && c->m_speed > 0.1f) {
                c->m_brake = 1.0f;
            }
        }
        if (c->m_gearbox.m_manual != 0) {
            if (c->m_buttons & CARBUTTON_SHIFT_UP) {
                if (c->m_gearbox.m_shiftUpHeld == 0) {
                    c->m_gearbox.ShiftUp();
                    c->m_gearbox.m_shiftUpHeld = 1;
                }
            } else
                c->m_gearbox.m_shiftUpHeld = 0;
            if (c->m_buttons & CARBUTTON_SHIFT_DOWN) {
                if (c->m_gearbox.m_shiftDownHeld == 0) {
                    c->m_gearbox.ShiftDown();
                    c->m_gearbox.m_shiftDownHeld = 1;
                }
            } else
                c->m_gearbox.m_shiftDownHeld = 0;
        }
    } else if (c->m_driverKind != DRIVERKIND_NETWORK) {
        // Before the start: the boost start. m_goodStart is set by the brake and ends when the throttle is let go. With it the
        // wheels must still spin half a second before the start (stage A, set anew each frame from 1 s to 0.5 s before it); in the
        // last half second the throttle must be let go (stage B) and pressed again.
        float left = racer->progress.startTime - g_worldTime;
        if (c->m_brake > 0.5f)
            c->m_goodStart = 1;
        if (c->m_goodStart && c->m_throttle < 0.5f && c->m_throttle < c->m_lastThrottle)
            c->m_goodStart = 0;
        if (left <= 1.0f && left >= krGoodStartWindowEnd) {
            if (c->m_goodStart)
                c->m_startStageA = c->m_wheelspin != 0;
            else
                c->m_startStageA = 0;
        }
        if (left < 0.5f) {
            if (c->m_startStageA && !c->m_startStageB) {
                if (c->m_throttle < kFifth)
                    c->m_startStageB = 1;
            } else if (c->m_startStageA && c->m_startStageB && c->m_throttle > 0.8f) {
                if (!c->m_boostStart)
                    HandleBoostStart(&racer->progress);
                c->m_boostStart = 1;
            }
        }
        c->m_gearbox.m_wheelsSlipping = 1;
        c->m_gearbox.m_gear = c->m_goodStart != 0;
        float *vel = &c->m_velocityX;
        vel[0] = 0.0f;
        vel[1] = 0.0f;
        vel[2] = 0.0f;
        vel[3] = 0.0f;
    }
    // In reverse the two pedals change places.
    if (c->m_gearbox.m_gear < 0) {
        float t = c->m_brake;
        c->m_brake = c->m_throttle;
        c->m_throttle = t;
    }
    // The wheel angle: less at speed, and no faster than m_steerResponse per frame. In spite of its name in the tuning file ("Max
    // Velocity") m_steerMaxVelocity is an angle here: `lock` is that many degrees at m_steerMinVelocity (m/s), and 1.4 less for
    // every m/s more, between the two limits.
    float lock = c->m_steerMaxVelocity - (spd - c->m_steerMinVelocity) * 1.4f;
    if (lock < c->m_steerMinAngle)
        lock = c->m_steerMinAngle;
    if (lock > c->m_steerMaxAngle)
        lock = c->m_steerMaxAngle;
    if (c->m_steer > c->m_lastSteer) {
        float d = c->m_steer - c->m_lastSteer;
        if (d > c->m_steerResponse)
            c->m_steer = c->m_lastSteer + c->m_steerResponse;
    } else {
        float d = c->m_steer - c->m_lastSteer;
        if (d < 0.0f - c->m_steerResponse)
            c->m_steer = c->m_lastSteer - c->m_steerResponse;
    }
    if (outOfControl && steersAway)
        c->m_steer = c->m_steerAwaySide ? 1.0f : -1.0f;
    float turn = c->m_steer;
    turn *= lock;
    c->m_steerAngle = 0.0f - turn;
    // The drive force, from the faster of the back wheels; none above the car's top speed with boost. While it boosts in top
    // gear below that speed, the engine never brakes it.
    CGearbox *gearbox = &c->m_gearbox;  // must be declared here, not at the top
    if (c->m_wheels[2].m_spinRate > c->m_wheels[3].m_spinRate)
        c->m_driveForce = gearbox->Step(c->m_throttle - c->m_brake, c->m_wheels[2].m_spinRate,
                                              c->m_buttons & CARBUTTON_BOOST, AutoBox(c->m_racer));
    else
        c->m_driveForce = gearbox->Step(c->m_throttle - c->m_brake, c->m_wheels[3].m_spinRate,
                                              c->m_buttons & CARBUTTON_BOOST, AutoBox(c->m_racer));
    if (c->m_buttons & CARBUTTON_BOOST)
        c->m_boosting = 1;
    else
        c->m_boosting = 0;
    if (c->m_boosting && c->m_driveForce < 0.0f && gearbox->m_gear == gearbox->m_count
        && spd < c->m_maxSpeedInBoost * 0.44704f)
        c->m_driveForce *= -0.5f;
    if (c->m_maxSpeedInBoost * 0.44704f < spd)
        c->m_driveForce = 0.0f;
    float k = (c->m_driftMaxSpeedPressure - 1.0f) / (130.0f - c->m_driftMinDriftSpeed);
    float brakeTh = (1.0f - FieldValue(c->m_driftMinDriftSpeed) * k) + k * mph;
    c->m_gearbox.m_wheelsSlipping = 0;
    brakeTh = MaxF(0.1f, brakeTh);
    if (c->m_racer->progress.state != RACESTATE_FINISHED
        && (brakeTh < c->m_brake || (c->m_throttle > kFifth && c->m_brake > kFifth)))
        slide = 1;
    // The powerslide: its blend while it lasts, or else its start, by the brake (slide) or by full steering for long enough (held).
    // The blend goes from m_driftSlideMax while the car still points the way it goes to m_driftSlideMin at the largest drift angle;
    // the brake raises it, the throttle lowers it.
    float blend;
    int st = c->m_powerslide;
    if (st == POWERSLIDE_RIGHT || st == POWERSLIDE_LEFT) {
        const CMatrix *m = ((CVehicle *)this)->m_matrix;
        float side = Abs(c->m_direction.Dot(m->row[0]));
        float x = (1.0f - side / c->m_cosMaxDriftAngle) * (c->m_driftSlideMax - c->m_driftSlideMin)
                  + c->m_driftSlideMin;
        x += c->m_brake;
        c->m_driftPushShare = x;
        if (c->m_pedal > 0.5f)
            c->m_driftPushShare = x - (c->m_pedal - 0.5f);
        if (c->m_driftPushShare < c->m_driftSlideMin)
            c->m_driftPushShare = c->m_driftSlideMin;
        if (c->m_driftPushShare > c->m_driftSlideMax)
            c->m_driftPushShare = c->m_driftSlideMax;
        blend = c->m_driftPushShare;
    } else
        blend = c->m_driftSlideMax;
    c->m_driftPushShare = (blend - c->m_lastDriftPushShare) * g_frameTime + c->m_lastDriftPushShare;
    if (c->m_powerslide == POWERSLIDE_NONE) {
        float steer = Abs(c->m_steer);
        if (steer > 0.9f && c->m_throttle > 30.0f / spd)
            c->m_fullSteerTime = g_frameTime + c->m_fullSteerTime;
        else
            c->m_fullSteerTime = 0.0f;
        float th = ((1.5f - c->m_throttle) - (spd - 43.0f) * 0.04f) + c->m_driftAutoDriftDelay;
        if (th < kFifth)
            th = kFifth;
        int held = spd > 43.0f && c->m_fullSteerTime > th;
        if (slide || held) {
            if (c->m_steer > 0.1f) {
                c->m_powerslide = POWERSLIDE_RIGHT;
                c->m_slideTime = 0.0f;
                c->m_lastDriftPushShare = c->m_driftSlideMax;
            } else if (c->m_steer < -0.1f) {
                c->m_powerslide = POWERSLIDE_LEFT;
                c->m_slideTime = 0.0f;
                c->m_lastDriftPushShare = c->m_driftSlideMax;
            }
        }
    } else {
        c->m_fullSteerTime = 0.0f;
        c->m_slideTime += g_frameTime;
    }
    if (c->m_gearbox.m_gear == 0)
        c->m_lastThrottle = 0.0f;
    else
        c->m_lastThrottle = c->m_throttle;
    c->m_lastBrake = c->m_brake;
    c->m_lastSteer = c->m_steer;
    c->m_lastDriftPushShare = c->m_driftPushShare;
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
static inline float SteerRadians(float deg) { return deg * kDegToRad; }

// A matrix row times a scalar.
static __forceinline __m128 ScaleRow(__m128 v, float s) { return _mm_mul_ps(v, _mm_load1_ps(&s)); }

// CPlayerCar::VelocityAt (0x001066A0), which the game expands here: the velocity of the car's body at the world point p.
static __forceinline CVec4 PointVelocity(const CPlayerCar *car, const CVec4 &p)
{
    CVec4 turn;
    turn = Vec4Cross(car->m_angVelocity, Vec4Sub(p, ((const CCarEntity *)car)->GetPosition()));
    CVec4 r;
    r.v = _mm_add_ps(turn.v, *(const __m128 *)&car->m_velocityX);
    return r;
}

// FUNCTION: 0x0011c7c0 ?CPlayerCar_TyreBicycle@@YGXPAUCVehicle@@M@Z
// The tyre model at low speed and in reverse (called only from ApplyDrivingForces). The car is treated as a bicycle in its own
// frame, one wheel in front and one behind, in four sub-steps: the front tyre's force from its slip angle (at most 8
// degrees), the rear one's from its slip (at most 3 degrees) against the rear wheels' spin, which the engine drives and the
// brake slows. Then the car gets the force and the turn that give the change of speed worked out so, and a torque that
// damps its turning; the front wheels roll. A car that stands almost still out of gear is slowed to a stop.
//
// The place of each declaration and the order of the statements must stay: both change the registers and the rounding.
void __stdcall CPlayerCar_TyreBicycle(CVehicle *car, float dt)
{
    CVehicle *c = car;
    const CMatrix *m = car->m_matrix;
    int backwards = m->row[2].Dot(c->Velocity()) < 0.0f;
    float inertia = c->m_invInertiaBody.row[1].y;
    float invMass = 1.0f / c->m_mass;
    float h = dt * 0.25f;
    float yaw = 0.0f;
    c->m_steerAngle = 0.0f - c->m_lsdmSteeringAngle * c->m_steer;
    c->m_powerslide = POWERSLIDE_NONE;
    float w0 = c->m_angVelocity.Dot(m->row[1]);
    float w = w0;
    CVec4 lv;
    {
        CVec4 v;
        v = c->Velocity();
        lv.v = TransformDirection(c->m_invMatrix, v).v;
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
        // m_steerAngle must be read through the parameter, here and below.
        float steerRad = SteerRadians(car->m_steerAngle) + yaw;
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
        float drive = c->m_driveForce * c->m_throttle;
        float engine = 0.0f;            // the engine's drag torque, off the throttle
        if (c->m_throttle < 0.1f && c->m_speed > 1.0f)
            engine = ((c->m_gearbox.m_engineSpeed * 9.549296f) / c->m_gearbox.m_maxRpm) * c->m_engineBrakingFactor * 0.5f;
        float tq;
        if (c->m_wheels[3].m_spinRate < 0.0f)
            tq = (c->m_brakingFactor * c->m_brake * 6000.0f + drive) - engine;
        else
            tq = (drive - c->m_brakingFactor * c->m_brake * 5000.0f) + engine;
        float spin = tq * h * 0.04f + c->m_wheels[3].m_spinRate;
        c->m_wheels[3].m_spinRate = spin;
        rlat = rx * co + rz * ns;
        float wv = spin * c->m_wheels[3].m_radius;
        rlon = (rx * s + rz * co) - wv;
        slipMag = Sqrt(rlat * rlat + rlon * rlon);
        if (slipMag == 0.0f)
            slipMag = 1e-12f;
        float mc = MinF(c->m_mass, 2000.0f) * 16.0f;
        float ra = MinF(Abs(ATan2(slipMag, wv) * 57.29578f), krMaxRearSlipDegrees) * 0.33333334f;
        g = ra * mc;
        frl = 0.0f - rlat * g / slipMag;    // must stay two divisions
        frn = 0.0f - rlon * g / slipMag;
        CVec2 force;                    // the rear tyre's force
        force.x = s * frn + co * frl;
        force.y = ns * frl + co * frn;
        spin = c->m_wheels[3].m_spinRate;
        float grab = frn * c->m_wheels[3].m_radius;  // the ground's torque on the wheel
        spin = spin - grab * h * 0.04f;
        float nfrl = 0.0f - frl;
        c->m_wheels[3].m_spinRate = spin;
        c->m_wheels[2].m_spinRate = spin;
        if (c->m_numWheels > 4) {
            c->m_wheels[4].m_spinRate = spin;
            c->m_wheels[5].m_spinRate = spin;
        }
        float flat = front.x * cs + front.y * nss;
        float flong = front.x * ss + front.y * cs;
        float mc2 = MinF(c->m_mass, 2000.0f);
        float fa = MinF(Abs(ATan2(flat, flong) * 57.29578f), 8.0f);
        fa *= 0.125f;
        mc2 *= 12.0f;
        ff = fa * mc2;
        if (flat > 0.0f)
            ff = ff * -1.0f;
        // Both sums must come before the four steps.
        CVec2 total(cs * ff + force.x, nss * ff + force.y);
        float tz = Cos(SteerRadians(car->m_steerAngle)) * ff + nfrl;
        vel.x = total.x * h * invMass + vel.x;
        vel.y = total.y * h * invMass + vel.y;
        w = tz * h * inertia + w;
        yaw = w * h + yaw;
    }
    if (!(kNearZero >= Abs(vel.y)) && Abs(slipMag / vel.y) > 0.5f)
        c->m_gearbox.m_wheelsSlipping = 1;
    const CVec2 dv = vel - vel0;
    float k = c->m_mass / dt;
    CVec2 push(dv.x * k, dv.y * k);     // must go through the constructor
    // Must be ScaleRow, not operator*.
    CVec4 f;
    f.v = _mm_add_ps(ScaleRow(m->row[0].v, push.x), ScaleRow(m->row[2].v, push.y));
    // The push acts half of m_rollSteerForceHeight above the car's origin. The division by inertia * dt must be written twice below.
    CVec4 off = m->row[1] * (c->m_rollSteerForceHeight * -0.5f);
    CVec4 at = ((CCarEntity *)car)->GetPosition();
    c->m_force += f;
    at -= off;
    CVec4 r = Vec4Sub(at, ((CCarEntity *)car)->GetPosition());
    c->m_torque += Vec4Cross(r, f);
    float inertiaDt = inertia * dt;
    c->m_torque.v = _mm_add_ps(c->m_torque.v, ScaleRow(m->row[1].v, (w - w0) / inertiaDt));
    float damp = (c->m_lsdmTorque1 - Abs(c->m_steer)) * c->m_lsdmTorque2 * w;
    damp /= inertia * dt;
    damp = 0.0f - damp;
    c->m_torque.v = _mm_add_ps(c->m_torque.v, ScaleRow(m->row[1].v, damp));
    CWheelRec *wheel = c->m_wheels;     // must be a walking pointer
    for (int i = 0; i < 2; i++, wheel++) {
        const CMatrix *mount = c->m_wheelMounts[i];
        p.v = mount->row[3].v;
        p.y = wheel->m_restHeight;
        p = TransformPoint(*car->m_matrix, p);
        float len = PointVelocity((const CPlayerCar *)car, p).Length();
        if (backwards)
            wheel->m_spinRate = 0.0f - len / wheel->m_radius;
        else
            wheel->m_spinRate = len / wheel->m_radius;
    }
    if (c->m_speed < kFifth && !c->m_touchingCar && c->m_gearbox.m_gear == 0) {
        for (int i = 0; i < c->m_numWheels; i++)
            c->m_wheels[i].m_spinRate = 0.0f;
        CVec4 slow = c->Velocity() * 0.9f;
        c->m_velocityX = slow.x;
        c->m_velocityY = slow.y;
        c->m_velocityZ = slow.z;
        c->m_speed *= 0.9f;
        c->m_angVelocity = c->m_angVelocity * 0.9f;
    }
}

static inline CVec4 MvpScale(const CVec4 &a, float s) { return a * s; }
static inline void MvpAddTo(CVec4 &acc, const CVec4 &a) { acc.v = _mm_add_ps(acc.v, a.v); }

// The torque with which the steering turns a car in a powerslide: grows with the square of the steering, and is less the greater
// m_driftPushShare is.
static __forceinline float MvpSlideTarget(CVehicle *c, const float &steer, float k)
{
    float a = Abs(steer);
    float t = (1.0f - c->m_driftPushShare * 0.75f) * c->m_driftTurnRate;
    t = t * steer;
    t = t * a;
    return t * k;
}
// The same with the factors in another order, for steering left in a slide to the right.
static __forceinline float MvpSlideTargetAbsFirst(CVehicle *c, const float &steer, float k)
{
    float a = Abs(steer);
    return (1.0f - c->m_driftPushShare * 0.75f) * c->m_driftTurnRate * a * steer * k;
}

// A point at which ApplyDrivingForces damps the motion of a car in the air: on the car's length axis (z), the direction that is
// damped (up or sideways) and how much. The w of p and d stays unset, as in the game.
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

// CWheelRec from its radius on (+0x50). The wheel loop of ApplyDrivingForces must reach the drive fields through this.
struct MvpWheel
{
    float radius;           // +0x50
    float torque;           // +0x54 this step's drive torque
    float spinAngle;        // +0x58
    float spin;             // +0x5C
    void AddTorque(float t) { torque = t + torque; }
    // Turns the wheel by the torque so far. One factor per statement: the game multiplies by 0.04 first, which rounds differently.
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
// The driving forces of one physics step. In the air (none of the first four wheels on the ground): drag, damping at two
// points, a downforce and the wheels' spin, nothing else. Slow (below m_lsdmSpeedLimit mph) or in reverse, but not in a boost start:
// CPlayerCar_TyreBicycle. Otherwise a slip model per wheel (the front ones along the steered direction), and the steering
// of a powerslide. Last, on the ground, uphill: gravity pulls towards the car's floor instead of straight down, so that a
// climb does not slow it.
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
    // ONLY-MATCHING: these reads must go through CarAt: its parameters decide the operand order of two sums below.
#define CAR_AT(type, member) CarAt<type>(c, offsetof(CVehicle, member))
    CVehicle *c = car;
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
    bool rightOn = c->m_wheels[0].m_onGround || c->m_wheels[2].m_onGround;
    bool leftOn = c->m_wheels[1].m_onGround || c->m_wheels[3].m_onGround;
    CVec4 v;
    v.v = c->Velocity().v;
    const float &spd = c->m_speed;       // the game re-reads the speed and the steer input at every use
    const float &steer = c->m_steer;
    const float &drive = CAR_AT(float, m_driveForce);   // the engine force: re-read at both wheel-spin updates
    int reverse = 0.0f > MvpDot3(M.row[2], v);
    float mph = spd * kMvpMpsToMph;
    float side = MvpDot3(c->m_direction, M.row[0]);
    char wasAir = c->m_inAir;
    c->m_wasInAir = wasAir;
    if (!c->m_wheels[0].m_onGround && !c->m_wheels[1].m_onGround && !c->m_wheels[2].m_onGround
        && !c->m_wheels[3].m_onGround) {
        if (!wasAir)
            c->m_airTime = 0.0f;
        c->m_inAir = 1;
        float airT = dt + c->m_airTime;
        c->m_airTime = airT;
        c->m_gearbox.m_wheelsSlipping = 1;
    } else {
        if (wasAir == 1) {
            c->m_gearbox.m_wheelsSlipping = 0;
            if (c->m_airTime > 0.1f) {
                if (side > CAR_AT(float, m_sinMinDriftAngleInAir)) {
                    if (CAR_AT(int, m_powerslide) == POWERSLIDE_NONE) {
                        CAR_AT(float, m_slideTime) = 0.0f;
                        CAR_AT(float, m_lastDriftPushShare) = CAR_AT(float, m_driftSlideMax);
                    }
                    c->m_powerslide = POWERSLIDE_RIGHT;
                } else if (side < 0.0f - CAR_AT(float, m_sinMinDriftAngleInAir)) {
                    if (c->m_powerslide == POWERSLIDE_NONE) {
                        CAR_AT(float, m_slideTime) = 0.0f;
                        CAR_AT(float, m_lastDriftPushShare) = CAR_AT(float, m_driftSlideMax);
                    }
                    c->m_powerslide = POWERSLIDE_LEFT;
                }
            }
        }
        c->m_inAir = 0;
    }
    // Drag against the velocity, more when steering; none below the top speed while the car boosts in top gear or below the
    // revs at which it shifts up.
    float sq;
    if (c->m_powerslide == POWERSLIDE_NONE && !c->m_noSteerDrag) {
        sq = c->m_steerDragCoef * spd;
        sq *= steer;
        sq *= steer;
    } else
        sq = 0.0f;
    CVec4 rollF;                                    // the game adds a zero vector when the drag is off
    if ((c->m_boosting || c->m_boostStart) && c->m_maxSpeedInBoost * kMvpMphToMps > spd
        && (c->m_gearbox.m_gear == c->m_gearbox.m_count
            || c->m_gearbox.m_limit > c->m_gearbox.m_engineSpeed * kMvpRadsToRpm)) {
        rollF.v = _mm_setzero_ps();
    } else {
        float k = (0.0f - c->m_dragCoef * spd) - sq;
        rollF = MvpScale(v, k);
    }
    MvpAddTo(c->m_force, rollF);
    if (c->m_inAir) {
        // In the air: at a point near the front and at one behind the car the up and the sideways motion are damped.
        MvpProbe probes[4];
        float zf = c->m_boxMax.z * 0.5f;
        MvpInitProbe(probes[0], zf, false);
        MvpInitProbe(probes[1], zf, true);
        float zr = c->m_boxMin.z * 2.0f;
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
            MvpAddTo(CAR_AT(CVec4, m_force), fl);
            const CVec4 pos = car->m_matrix->row[3];
            CVec4 r = Vec4Sub(airP, pos);
            c->m_torque += Vec4Cross(r, fl);
        }
        car->DampAirRoll();
        float down = (c->m_downforceCoef * mph * krDownforcePerMph + krAirDownforce) * c->m_mass;
        fl.x = 0.0f;                                    // the downforce
        fl.y = 0.0f - down;
        fl.z = 0.0f;
        MvpAddTo(CAR_AT(CVec4, m_force), fl);
        CAR_AT(float, m_wheels[2].m_driveTorque) += drive * 0.5f;
        CAR_AT(float, m_wheels[3].m_driveTorque) += drive * 0.5f;
        for (int i = 0; i < c->m_numWheels; i++) {
            // Must be indexed from the car at each use: it affects the wheel loop below.
            c->m_wheels[i].m_spinRate = dt * (c->m_wheels[i].m_driveTorque * 0.04f) + c->m_wheels[i].m_spinRate;
            c->m_wheels[i].m_driveTorque = 0.0f;
        }
        return;
    }
    if (!c->m_boostStart && (mph < c->m_lsdmSpeedLimit || c->m_gearbox.m_gear == -1)) {
        CPlayerCar_TyreBicycle(car, dt);
        goto tail;
    }
    {
        CAR_AT(float, m_wheels[2].m_driveTorque) += drive * 0.5f;
        CAR_AT(float, m_wheels[3].m_driveTorque) += drive * 0.5f;
        pt = MvpScale(M.row[1], CAR_AT(float, m_rollBrakeForceHeight));
        MvpAddTo(pt, ent->GetPosition());
        int st = CAR_AT(int, m_powerslide);
        float coast = (st == POWERSLIDE_RIGHT || st == POWERSLIDE_LEFT || c->m_throttle > 0.1f) ? 0.0f : 1.0f;
        float fA = (c->m_engineBrakingFactor * coast - c->m_brakingFactor * c->m_brake * 20000.0f)
                   * (spd + 1.0f) * 0.014285714f;
        if (st == POWERSLIDE_RIGHT || st == POWERSLIDE_LEFT) {
            if (c->m_slideTime < 0.3f)
                fA = 0.0f;
            pt = ent->GetPosition();
        }
        fl = MvpScale(c->m_direction, fA);
        ent->ApplyForce(fl, pt);
        // The front wheels' axes: the car's, turned about its up axis by the steering angle.
        c->m_steerMatrix.row[0].v = M.row[0].v;     // must be copied before `steered` is declared
        CMatrix &steered = c->m_steerMatrix;
        steered.row[1].v = M.row[1].v;
        steered.row[2].v = M.row[2].v;
        steered.row[3].v = M.row[3].v;
        rot = CMatrix::Rotation(upAxis, c->m_steerAngle);
        steered = rot * steered;
        CVec4 T0;
        T0.v = c->m_torque.v;
        // Both must be walked as pointers.
        const CMatrix *const *mnt = &CAR_AT(const CMatrix *, m_wheelMounts);
        // Per wheel: the slip of the tyre over the ground gives a force sideways (lat) and lengthways (lonF), which push the car
        // and turn the wheel.
        // Must be a pointer to the wheel's drive torque, not to the start of the wheel.
#define wheel ((CWheelRec *)(torque - 0x54))
#define drivePart ((MvpWheel *)(torque - 4))
        char *torque = (char *)&c->m_wheels[0].m_driveTorque;
        for (int i = 0; i < 4; i++, mnt++, torque += sizeof(CWheelRec)) {
            float mass5 = c->m_mass * 5.0f;
            p.v = (*mnt)->row[3].v;
            p.y = wheel->m_restHeight;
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
#define WHEEL_AT(member) CarAt<float>(torque, offsetof(CWheelRec, member) - offsetof(CWheelRec, m_driveTorque))
            float wv = WHEEL_AT(m_spinRate) * WHEEL_AT(m_radius);
#undef WHEEL_AT
            float lat = MvpDot3(sdr, pv);
            float lon = MvpDot3(fwd, pv);
            if (i < 2)
                drivePart->spin = lon / drivePart->radius;
            float slon = lon - wv;
            float m2 = Sqrt(lat * lat + slon * slon);
            if (wv == 0.0f)
                wv = 1e-06f;
            if (m2 == 0.0f)
                m2 = 1e-07f;
            float c1, a, kk;
            if (i < 2) {
                c1 = kMvpFrontSlipForce;
                a = (1.0f - c->m_throttle) * kMvpFrontGripGain + kMvpFrontGrip;
                kk = kMvpFrontStiffness;
            } else {
                float s = c->m_speed * kMvpRearSpeedScale;
                c1 = kMvpRearSlipForce;
                a = (1.0f - c->m_throttle) * kMvpRearGripGain + kMvpRearGrip;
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
            if (c->m_boostStart && lonF > 0.0f) {
                // Boost start: the tyres pull harder (4 times in the two online crash modes, else 8). Two heavy cars do not
                // turn in the first moment.
                void *mode = g_onlineStage ? g_session->mode : 0;
                if (mode && (mode == (void *)g_onlineCoOpCrash || mode == (void *)g_onlineCompCrash))
                    lonF *= krLaunchPullSpecial;
                else
                    lonF *= krLaunchPull;
                char name[13];                    // 12 characters and the end
                CRacer *racer = c->m_racer;
                CgsIDToTrimmedString(racer->progress.CarId(), name);
                if ((strcmp(name, "HEVYCAR9") == 0 || strcmp(name, "HEVYCAR36") == 0)
                    && g_worldTime - c->m_racer->progress.startTime < kFifth) {
                    CVec4 &L = c->m_angMomentum;
                    const CMatrix *m = car->m_matrix;
                    L = Vec4Sub(L, MvpScale(m->row[1], MvpDot3(m->row[1], L)));
                }
            }
            drivePart->AddTorque(0.0f - lonF * drivePart->radius);
            drivePart->Step(dt);
            st = CAR_AT(int, m_powerslide);
            if (st == POWERSLIDE_RIGHT || st == POWERSLIDE_LEFT) {
                CVec4 latF = MvpScale(sdr, lat);
                float cosSlip = MvpDot3(c->m_direction, M.row[2]);
                float blend = c->m_driftPushShare;
                float gd = (1.0f - blend * kMvpDriftLoss) * (cosSlip * kMvpDriftPushGain + kMvpDriftPush);
                float push = lat > 0.0f ? gd : 0.0f - gd;
                const float &slideTime = c->m_slideTime;     // this and `slide` must be references: they decide the order of the factors
                if (slideTime < 1.0f)
                    push = push * slideTime;
                const float &slide = c->m_driftPushShare;
                push = push * slide;
                fl = MvpAdd(MvpScale(sdr, push), MvpScale(latF, 1.0f - slide));
                pt.x = 0.0f;
                pt.y = 0.0f;
                pt.z = 0.0f;
                if (i < 2) {
                    if ((c->m_wheels[0].m_onGround || c->m_wheels[1].m_onGround) && rightOn && leftOn)
                        pt = MvpScale(M.row[1], CAR_AT(float, m_rollDriftForceHeight));
                } else if (wheel->m_onGround && rightOn && leftOn)
                    pt = MvpScale(M.row[1], CAR_AT(float, m_rollDriftForceHeight));
                MvpAddTo(pt, p);
                MvpAddTo(CAR_AT(CVec4, m_force), fl);
                CVec4 t;
                ent->TorqueAt(t, pt, fl);
                MvpAddTo(c->m_torque, t);
                MvpAddTo(sumLat, fl);                 // must be summed in each arm
            } else {
                fl = MvpScale(sdr, lat);
                pt.x = 0.0f;
                pt.y = 0.0f;
                pt.z = 0.0f;
                if (i < 2) {
                    if (c->m_wheels[0].m_onGround || c->m_wheels[1].m_onGround)
                        pt = MvpScale(M.row[1], CAR_AT(float, m_rollSteerForceHeight));
                } else if (wheel->m_onGround)
                    pt = MvpScale(M.row[1], CAR_AT(float, m_rollSteerForceHeight));
                MvpAddTo(pt, p);
                ent->ApplyForce(fl, pt);
                MvpAddTo(sumLat, fl);
            }
            fl = MvpScale(fwd, lonF);
            pt = MvpScale(M.row[1], c->m_rollAccelForceHeight);    // the height must come before the position
            CVec4 at = ent->GetPosition();
            pt = MvpAdd(at, pt);
            if (!c->m_boostStart) {
                MvpAddTo(CAR_AT(CVec4, m_force), fl);
                CVec4 t;
                ent->TorqueAt(t, pt, fl);
                MvpAddTo(c->m_torque, t);
            } else
                MvpAddTo(CAR_AT(CVec4, m_force), fl);
        }
#undef wheel
#undef drivePart
        if (c->m_numWheels > 4) {
            c->m_wheels[4].m_spinRate = c->m_wheels[2].m_spinRate;
            c->m_wheels[5].m_spinRate = c->m_wheels[3].m_spinRate;
        }
        // The powerslide ends when the car goes straight again and is not steered into the slide, or slow without pedals.
        st = CAR_AT(int, m_powerslide);
        float sl = MvpDot3(c->m_direction, M.row[0]);
        if ((st == POWERSLIDE_RIGHT || st == POWERSLIDE_LEFT) && c->m_slideTime > 0.5f) {
            if (st == POWERSLIDE_LEFT) {
                if (sl >= -0.01f && c->m_steer >= -0.005f)
                    c->m_powerslide = POWERSLIDE_NONE;
            } else if (sl <= 0.01f && c->m_steer <= 0.005f)
                c->m_powerslide = POWERSLIDE_NONE;
        }
        st = CAR_AT(int, m_powerslide);
        if ((st == POWERSLIDE_RIGHT || st == POWERSLIDE_LEFT) && c->m_throttle < 0.5f && c->m_brake < 0.5f
            && c->m_steer == 0.0f && mph < 40.0f)
            c->m_powerslide = POWERSLIDE_NONE;
        // Turning. In a powerslide the steering turns the car directly: its torque takes the place of the one the wheels'
        // forces gave in this step. In any case the torque is cut when the car turns too fast already.
        CVec4 &T = c->m_torque;
        CVec4 dT = Vec4Sub(T, T0);
        float target = MvpDot3(dT, M.row[1]);
        dT = Vec4Sub(dT, MvpScale(M.row[1], target));
        float yawL = MvpDot3(c->m_angMomentum, M.row[1]);
        if (c->m_powerslide == POWERSLIDE_RIGHT) {
            if (-0.05f > steer)
                target = MvpSlideTargetAbsFirst(c, steer, -10000.0f);
            else if (c->m_cosMaxDriftAngle > sl) {
                if (steer > 0.05f)
                    target = MvpSlideTarget(c, steer, -5000.0f);
                else
                    target = c->m_pedal * 1000.0f;
            } else
                target = 1000.0f;
        } else if (c->m_powerslide == POWERSLIDE_LEFT) {
            if (steer > 0.05f)
                target = MvpSlideTarget(c, steer, -10000.0f);
            else if (sl > 0.0f - c->m_cosMaxDriftAngle) {
                if (-0.05f > steer)
                    target = MvpSlideTarget(c, steer, -5000.0f);
                else
                    target = c->m_pedal * -1000.0f;
            } else
                target = -1000.0f;
        }
        // The limit goes from ...Fast at 60 mph to ...Slow at 110, and jumps back to ...Fast above that: probably a mistake of the
        // original.
        float lim;
        if (mph < 60.0f)
            lim = 800.0f;
        else if (mph < 110.0f) {
            float t = (mph - 60.0f) * 0.02f;
            lim = (1.0f - t) * c->m_driftTurnMomentumFast + c->m_driftTurnMomentumSlow * t;
        } else
            lim = c->m_driftTurnMomentumFast;
        if (c->m_slideTime < 0.25f)
            lim *= c->m_slideTime + 0.75f;
        // ONLY-MATCHING: the game compares sl with 0 here (0x11EAC4) and does not use the result, so both arms are the same.
        if (sl > 0.0f)
            target = MvpLimitYaw(target, yawL, lim);
        else
            target = MvpLimitYaw(target, yawL, lim);
        MvpAddTo(dT, MvpScale(M.row[1], target));
        T = MvpAdd(T0, dT);
        // In a powerslide on the throttle the tyres' sideways force does not slow the car: the part of it against the
        // direction of travel is turned sideways instead.
        CVec4 across = Vec4Cross(M.row[1], c->m_direction);
        const CVec4 &dir = c->m_direction;
        float back = MvpDot3(sumLat, dir);
        if (back < 0.0f && (c->m_powerslide == POWERSLIDE_RIGHT || c->m_powerslide == POWERSLIDE_LEFT) && c->m_throttle > 0.1f) {
            MvpAddTo(c->m_force, MvpScale(dir, 0.0f - back));
            CVec4 x = MvpScale(across, back);
            if (MvpDot3(dir, M.row[0]) < 0.0f)
                x *= -1.0f;
            MvpAddTo(c->m_force, x);
        }
    }
tail:
    // Uphill, above 1 m/s: takes away the gravity (20 m/s2) that Integrate will add, and puts as much along the car's own
    // down axis.
    if (c->m_speed > 1.0f && car->m_matrix->row[2].y > 0.0f) {
        c->m_force = Vec4Sub(c->m_force, MvpScale(g_gravity4, c->m_mass));
        MvpAddTo(c->m_force, MvpScale(M.row[1], c->m_mass * -20.0f));
    }
}
#undef MvpDot3

#define g_teamCrashLogic IN_OBJECT(g_game, 0x2db54, CB3StageLogic *)            // 0x004D4CF4
#define g_crashParty2PLogic IN_OBJECT(g_game, 0x2dc04, CB3StageLogic *)          // 0x004D4DA4

// StartCrashOfRaceCar 0x10DCA0's body (crashdirector.cpp), which the game expands in StepPhysics: starts the car's crash, caused by
// racer `slot`, or by its own racer in the modes in which several players crash together.
static __forceinline void StartCrashInline(CB3CrashActionDirector *table, CSlotCar *car, int slot, const CSlotContact *contactPair,
                                           const CRaceResult *crashInfo)
{
    CB3StageLogic *mode = g_session->mode;
    if (!mode->IsCrashBattle()) {
        if (g_session) {
            void *m = g_session->mode;
            if (m == (void *)&g_teamCrashLogic || m == (void *)&g_crashParty2PLogic || m == (void *)g_onlineCoOpCrash)
                goto useOwnSlot;        // the same call as for a crash battle
        }
        car->StartRaceCarCrashing(table, contactPair, slot, crashInfo);
        return;
    }
useOwnSlot:
    car->StartRaceCarCrashing(table, contactPair, ((CVehicle *)car)->m_racer->progress.slot, crashInfo);
}

// True (and `half` set) when the physics runs as two half steps: for a player at this console, and for network players in the
// two online crash modes that run at 30 frames a second (g_onlineCoOpCrash, g_onlineCompCrash). The early return must stay.
static __forceinline bool StepsInHalves(CCarSlot9Base *car, bool &half)
{
    if (car->m_racer->progress.kind == RACERKIND_PLAYER)
        half = true;
    if (car->m_racer->progress.kind == RACERKIND_NETWORK) {
        void *mode = g_session->mode;
        if (mode && (mode == (void *)g_onlineCoOpCrash || mode == (void *)g_onlineCompCrash))
            return half = true;
    }
    return half;
}

// FUNCTION: 0x0011be50 ?StepPhysics@CCarSlot9Base@@
// The car's physics step (dt as float bits). A crashed car only idles its engine and runs CrashStep. Otherwise: the triangles of
// the world near the car, the controls (GetDrivingControls), the lights, then one step (StepsInHalves: two half steps) of
// drive, body contact, wheel contacts, suspension and integration; then the parts that hang loose. A car that lies on its side
// or roof crashes. In the crash modes so does a car that has taken off from a crash ramp (surface 0x26).
void CCarSlot9Base::StepPhysics(int arg)
{
    float &dt = *(float *)&arg;         // must work on the argument itself, not on a copy
    CVehicle *car = (CVehicle *)this;
    CRacer *racer = m_racer;
    if (!racer->progress.active)
        return;
    if (m_crashed) {
        m_crashTime = m_crashTime + dt;
        if (m_gearbox.m_gear != 0) {
            m_gearbox.m_gear = 0;
            m_gearbox.m_shifting = 1;
            m_gearbox.m_shiftTime = kPoint35;
        }
        m_gearbox.Step(0.0f, 0.0f, 0, 0);
        if (m_racer->progress.kind == RACERKIND_PLAYER)
            GetCrashingDrivingControls(car);
        car->CrashStep(dt);
        car->CopyDriveState();
        return;
    }
    if (m_trafficInvulnerable) {
        if (g_worldTime - m_trafficInvulnerableTime > krTrafficInvulnerableTime)
            m_trafficInvulnerable = 0;
        else
            m_collisionOff |= 0x10;
    }
    car->CacheWorldTriangles(0);
    ((CMvpCarSlots *)this)->GetDrivingControls();
    // The lights that are on: the brake lights (a player's by the pedal, an AI car's while it brakes hard), the reversing lights,
    // the rest from the racer.
    // m_def and m_racer must be read again in each statement.
    m_def->lights = 0;
    if (!m_crashed && !m_damage->deformed) {
        if (m_gearbox.m_gear != 0) {
            racer = m_racer;
            int kind = racer->progress.kind;
            if (kind != RACERKIND_AI && (kind != RACERKIND_PLAYER || !racer->progress.aiControlled)) {
                if (m_lastBrake > 0.1f)
                    m_def->lights |= CARLIGHT_BRAKE;
            } else if (car->m_brakingHard) {
                m_def->lights |= CARLIGHT_BRAKE;
            }
        }
        if (m_gearbox.m_gear == -1)
            m_def->lights |= CARLIGHT_REVERSE;
        m_def->lights |= m_racer->progress.lightFlags;
    }
    bool half = false;
    __m128 saveA[6], saveB[6];          // per wheel, up to six
    int steps;
    if (StepsInHalves(this, half)) {
        dt *= 0.5f;
        steps = 2;
        for (int w = 0; w < m_numWheels; w++) {
            saveA[w] = m_wheels[w].m_pos.v;
            saveB[w] = m_wheels[w].m_contactPoint.v;
        }
    } else {
        steps = 1;
    }
    int left = steps;
    do {
        ApplyDrivingForces(car, dt);
        m_touching = 0;
        m_pushedBack = 0;
        if (car->DoDrivingWorldCollision()) {
            m_powerslide = POWERSLIDE_WALL;
            m_touching = 1;
        } else if (m_powerslide == POWERSLIDE_WALL) {
            m_powerslide = POWERSLIDE_NONE;
        }
        car->CollideWheels();
        car->UpdateSuspension(dt);
        if ((m_speed < 0.5f && m_throttle <= 0.1f) || m_racer->progress.driveStage == DRIVESTAGE_GRID
            || m_racer->progress.driveStage == DRIVESTAGE_STOPPED) {
            m_velocityX = 0.0f;
            m_velocityY = 0.0f;
            m_velocityZ = 0.0f;
            m_speed = 0.0f;
            m_force.x = 0.0f;
            m_force.z = 0.0f;
        }
        ((CVehicleBaseView *)car)->CVehicleBaseView::Integrate(dt);
    } while (--left);
    if (half) {
        for (int w = 0; w < m_numWheels; w++) {
            m_wheels[w].m_lastPos.v = saveA[w];
            m_wheels[w].m_lastContactPoint.v = saveB[w];
        }
        dt *= 2.0f;
    }
    if (m_invincibleTime >= -0.0001f)
        m_invincibleTime -= dt;
    for (int p = 0; p < m_def->model->numParts; p++) {
        if (m_damage->partState[p] == PART_DETACHED) {
            car->CollideHingedPartWithWorld(p);
            UpdateHingedPart(car, p, dt);
        }
    }
    UpdateWobble(m_racer);
    car->CopyDriveState();
    car->UpdateWheelStates();
    racer = m_racer;
    if (m_matrix->row[1].y < 0.5f && m_driverKind != DRIVERKIND_NETWORK)
        CrashStartRacer(this, racer->progress.slot, 0, 0);
    if (!g_session)
        return;
    CB3StageLogic *mode = g_session->mode;
    if (!mode)
        return;
    if (!(mode->GetOfflineGameModeType() == OFFLINETYPE_CRASH || mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_TURNS || mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_COMPETITIVE || mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_COOPERATIVE))
        return;
    if (m_driverKind == DRIVERKIND_NETWORK)
        return;
    if (!m_usedRamp) {
        for (int w = 0; w < m_numWheels; w++) {
            if (*(char *)&m_wheels[w].m_surface == 0x26) {
                m_usedRamp = 1;
                return;
            }
        }
        return;
    }
    car->SetRealisticMomentsOfInertia();
    for (int w = 0; w < m_numWheels; w++)
        if (m_wheels[w].m_onGround)
            return;
    // The car has been on a crash ramp and now no wheel is on the ground: it crashes. A tilted ramp also lifts it and rolls it to
    // one side.
    CMvpWallCrash rec;
    rec.b1 = 0;
    rec.kind = 1;
    rec.surface = 0x26;
    rec.z8 = 0;
    rec.zC = 0;
    StartCrashInline(&g_crashActionDirector, (CSlotCar *)this, m_racer->progress.slot, 0, (const CRaceResult *)&rec);
    int rampKind = g_nearRampKinds[m_racer->progress.slot];
    if (rampKind == RAMP_TILTED_A) {
        ((CSlotCar *)this)->FireAirRamWithDirection(RAM_LIFT, 0.65f, &m_matrix->row[1]);
        ((CSlotCar *)this)->FireAirRamWithDirection(RAM_RIGHT, 0.9f, &m_matrix->row[1]);
    } else if (rampKind == RAMP_TILTED_B) {
        ((CSlotCar *)this)->FireAirRamWithDirection(RAM_LIFT, 0.65f, &m_matrix->row[1]);
        ((CSlotCar *)this)->FireAirRamWithDirection(RAM_LEFT, 0.9f, &m_matrix->row[1]);
    }
}

// ---- The physics of a crashed car ----
#include "vehicle/crashdirector.h"
#include "audio/trackaudio.h"
extern const float krSettleSpinSpeed;                   // 0x005A80B8 (wreckparts.cpp) compared with the spin squared
extern const float krPartRipOffLimit;                     // 0x005A80C8 (wreckparts.cpp) 999: only a part whose wear was set to 1000 is torn off
extern signed char g_crashSettleFrames;                 // 0x003EBF88 (traffic/carbody.cpp) 5
bool BuildContactManifold(CCollisionPair *pair, CVec4 *scratch);   // 0x0010B500 (hullcollision.cpp)
extern CVec4 g_contactScratch[];                                    // 0x005A62D0

// FUNCTION: 0x00122d00 CarGatherContacts
// The contact of a crashed car with the world. Collects the world's triangles near it in one list that all cars share
// (g_contactStore), at most 0x60. Adds the ramp the car has been given, if any (m_hullFaces: four
// triangles from ApplyRamp or six from ApplyCrashRamp, surface 0x26), and for a local player's car the walls near it
// (surface 0x21). Then the contact of the body, the parts that hang loose and the wheels; a car that touches something is
// reported to the crash director.
// The room for a ramp is tested with n0, the count before the first one: with both ramps on and n0 of 0x57..0x59 the list would
// get more than its 0x60 triangles. Probably a mistake of the original.
// Must stay: do-while loops with a walking pointer, stepped before the tail in the first and after it in the second.
void __fastcall CarGatherContacts(CVehicle *car)
{
    CVehicle *c = car;
    if (!c->m_crashed || (c->m_collisionOff & 5))
        return;
    c->m_contacts = (CContactList *)&g_contactStore;
    g_contactStore.m_count = 0;
    g_contactStore.m_triList = g_contactStoreTris;
    g_contactStore.m_idList = g_contactStoreIds;
    ((CB3CollidingBody *)c)->CollectSurfaces();
    // Every statement must read m_contacts again.
#define CONTACT_STORE ((CContactStore *)c->m_contacts)
#define CONTACT_TAIL(surf_) \
    ((CSurfaceId *)CONTACT_STORE->m_idList)[CONTACT_STORE->m_count].word = 0; \
    ((CSurfaceId *)CONTACT_STORE->m_idList)[CONTACT_STORE->m_count].SetType(surf_); \
    CONTACT_STORE->m_count++
    int n0 = CONTACT_STORE->m_count;
    if (c->m_rampFacesOn) {
        if (n0 < 0x5C) {
            const char *src = (const char *)&c->m_hullFaces[0].row[2];   // 0x20 into each triangle, as in the game
            int i = 4;
            do {
                CContactStore *h = CONTACT_STORE;
                ((CContactTri *)h->m_triList)[h->m_count] = *(const CContactTri *)(src - 0x20);
                src += 0x40;
                CONTACT_TAIL(0x26);
            } while (--i);
        } else {
            c->m_rampFacesOn = 0;
        }
    }
    if (c->m_crashRampFacesOn) {
        if (n0 < 0x5A) {
            const char *src = (const char *)&c->m_hullFaces[0].row[2];
            int i = 6;
            do {
                CContactStore *h = CONTACT_STORE;
                ((CContactTri *)h->m_triList)[h->m_count] = *(const CContactTri *)(src - 0x20);
                CONTACT_TAIL(0x26);
                src += 0x40;
            } while (--i);
        } else {
            c->m_rampFacesOn = 0;     // sic: the original clears this one here too, not m_crashRampFacesOn
        }
    }
    if (c->m_driverKind == DRIVERKIND_LOCAL) {
        if (c->m_numWallQuads > 0) {
            for (int i = 0; i < c->m_numWallQuads; i++) {
                CContactStore *h = CONTACT_STORE;
                int n = h->m_count;
                if (n >= 0x60)
                    break;
                ((CContactTri *)h->m_triList)[n] = ((const CContactTri *)c->m_wallQuads)[i];
                CONTACT_TAIL(0x21);
            }
        }
        if (c->m_numWallTris > 0) {
            for (int i = 0; i < c->m_numWallTris; i++) {
                CContactStore *h = CONTACT_STORE;
                int n = h->m_count;
                if (n >= 0x60)
                    break;
                ((CContactTri *)h->m_triList)[n] = ((const CContactTri *)c->m_wallTris)[i];
                CONTACT_TAIL(0x21);
            }
        }
    }
#undef CONTACT_TAIL
#undef CONTACT_STORE
    ((CVehicleBaseView *)c)->CVehicleBaseView::CollideWithWorld();
    SCarDefinition *def = c->m_def;
    for (int p = 0; p < def->model->numParts; p++) {
        if (c->m_damage->partState[p] == PART_DETACHED)
            car->CollideHingedPartWithWorld(p);
        def = c->m_def;
    }
    if (c->m_numWheels)
        car->CollideWheels();
    if (c->m_touching)
        HandleCrashingVehicleWorldCollision(&g_crashActionDirector, car);
}

// Must stay a wrapper (see the note at the declaration of CarGatherContacts above).
static __forceinline CCarView *CrashFindWheel(CCarView *car, int wheel)
{
    return AddBodyPart((CCarMgr *)&g_carMgr, car, wheel, 0);
}

// FUNCTION: 0x00123000 ?CrashStep@CVehicle@@QAEXM@Z
// The physics step of a crashed car. Air drag; parts and wheels that are worn enough hang loose (state 2), then come off;
// steering while both front wheels are whole and the car is faster than 5 m/s. Then one step (two half steps in the two online
// crash modes at 30 frames a second): spin and speed die down, and a car that is slow, hardly spins and has rested on its
// wheels or on a face for more than g_crashSettleFrames comes to rest (m_atRest; the alarm goes off unless it is a local
// player's); any other goes on (UpdateSuspension). Last, the parts that hang loose swing.
void CVehicle::CrashStep(float dt)
{
    CVehicle *c = this;
    bool half = false;
    if (g_onlineStage) {
        void *mode = g_session->mode;
        if (mode && (mode == g_onlineCoOpCrash || mode == g_onlineCompCrash))
            half = true;
    }
    c->m_inAir = 1;
    bool allDown = true;
    bool allGone = true;
    int i;
    for (i = 0; i < c->m_numWheels; i++) {
        if (c->m_damage->wheelState[i] != PART_FLYING) {
            allGone = false;
            if (c->m_wheels[i].m_onGround)
                c->m_inAir = 0;
            else
                allDown = false;
        }
    }
    if (allGone)
        allDown = false;
    float spd = c->m_speed;
    float drag = spd * spd * -1.0f;
    CVec4 dragForce;
    dragForce = c->m_direction * drag;
    c->m_force += dragForce;
    // Both damage loops must keep this form: a byte offset of their own (`off`), set inside the if, stepped after i.
    i = 0;
    if (c->m_def->model->numParts > 0) {
        int off = 0xF90;    // partWear; the part's wearToHang is 0x30 above it
        do {
            SCarDamage *damage = c->m_damage;
            if (CarAt<float>(damage, off) > CarAt<float>(damage, off + 0x30)) {
                char s = damage->partState[i];
                if (s == PART_ATTACHED || s == PART_LOOSE)
                    damage->partState[i] = PART_DETACHED;
            }
            if (CarAt<float>(c->m_damage, off) > krPartRipOffLimit)
                DetachPart((CCarEntity *)c, i);
            i++;
            off += 4;
        } while (i < c->m_def->model->numParts);
    }
    i = 0;
    if (c->m_numWheels > 0) {
        int off = 0xF78;    // wheelWear; the wheel's radius (wheelRadius, +0x4D0) is 0xAA8 below it
        do {
            SCarDamage *damage = c->m_damage;
            if (CarAt<float>(damage, off) > 0.3f) {
                char s = damage->wheelState[i];
                if (s == PART_ATTACHED || s == PART_LOOSE)
                    damage->wheelState[i] = PART_DETACHED;
            }
            damage = c->m_damage;
            if (CarAt<float>(damage, off) > 0.5f && damage->wheelState[i] == PART_DETACHED
                && !(0.05f >= CarAt<float>(damage, off - 0xAA8))) {
                damage->wheelState[i] = PART_FLYING;
                CCarView *found = CrashFindWheel((CCarView *)c, i);
                if (!found)                 // no free object: tried again in the next step
                    c->m_damage->wheelState[i] = PART_DETACHED;
                else
                    found->StartLoosePart();
            }
            i++;
            off += 4;
        } while (i < c->m_numWheels);
    }
    if (c->m_crashSteering) {
        SCarDamage *damage = c->m_damage;
        if (!damage->wheelState[0] && !damage->wheelState[1] && spd > 5.0f)
            UpdateCrashSteering(this);
        else
            c->m_crashSteering = 0;
    }
    int steps;
    if (half) {
        steps = 2;
        dt *= 0.5f;
    } else {
        steps = 1;
    }
    for (; steps > 0; steps--) {
        if (!c->m_touchingCar && allDown && 1.0f > spd) {
            c->m_angMomentum.y = c->m_angMomentum.y * 0.95f;
            CVec4 d = c->Velocity() * 0.95f;
            c->m_velocityX = d.x;
            c->m_velocityY = d.y;
            c->m_velocityZ = d.z;
            c->m_speed *= 0.95f;
        } else if (c->m_inAir) {
            c->m_angMomentum.x *= 0.99f;
            c->m_angMomentum.y *= 0.99f;
            c->m_angMomentum.z *= 0.97f;
        }
        if (1.0f > spd && (((CCarView *)c)->IsTouchingHorizontalSurface(true) || c->m_atRest)) {
            c->m_angMomentum *= 0.9f;
            CVec4 d = c->Velocity() * 0.95f;
            CVec4 &vel = c->Velocity();
            vel.x = d.x;
            vel.y = d.y;
            vel.z = d.z;
            c->m_speed = c->m_speed * 0.95f;
            c->m_settleFrames = c->m_settleFrames + 1;
            bool flat = true;
            if (c->m_touching) {
                const CVec4 &n = c->m_contactNormal;
                if (!(Abs(n.Dot(c->m_matrix->row[1])) > 0.99f)
                    && !(Abs(n.Dot(c->m_matrix->row[2])) > 0.99f)
                    && !(Abs(n.Dot(c->m_matrix->row[0])) > 0.99f))
                    flat = false;
            } else {
                for (int w = 0; w < c->m_numWheels; w++) {
                    const CWheelRec *wheel = &c->m_wheels[w];
                    if (wheel->m_onGround && 0.98f > c->m_matrix->row[1].Dot(wheel->m_contactNormal)) {
                        flat = false;
                        break;
                    }
                }
            }
            // ramKick[3] is the time of the last kick (FireAirRamWithDirection): not in the frame of one.
            if (0.5f > spd && krSettleSpinSpeed > LengthSq(c->m_angVelocity)
                && g_worldTime > c->m_damage->ramKick[3] && (flat || allDown)
                && c->m_settleFrames > g_crashSettleFrames) {
                for (int w = 0; w < c->m_numWheels; w++)
                    c->m_wheels[w].m_spinRate = 0.0f;
                if (c->m_driverKind != DRIVERKIND_LOCAL)
                    g_trackAudio.AddCarAlarm((CCarEntity *)c);
                c->m_atRest = 1;
            }
        } else {
            c->m_atRest = 0;
            c->m_settleFrames = 0;
        }
        if (!c->m_atRest)
            UpdateSuspension(dt);
        ((CVehicleBaseView *)this)->CVehicleBaseView::Integrate(dt);
    }
    if (half)
        dt *= 2.0f;
    for (i = 0; i < c->m_def->model->numParts; i++) {
        if (c->m_damage->partState[i] == PART_DETACHED)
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
