// The crash director: how a racer's crash starts (which way the car is thrown), the extra kicks while it lasts, when it
// ends, how traffic near it reacts, and which hits set a car on fire or blow it up (0x10C3B0-0x10EDF0).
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
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/inobject.h"
#include "core/defs.h"
#include "vehicle/crashprops.h"
#include "core/rdataconst.h"
#include "vehicle/entitytable.h"
#include "vehicle/entitycontacts.h"
#include "net/netsession_min.h"
#include "gamemodes/offlinemodes.h"
#include "audio/sound3d.h"
#include "game/b3game.h"
#include "app/racetask.h"
#include "vehicle/netsnapshot.h"
#include "core/conv.h"
#include "vehicle/vehiclesim.h"
#include "world/entitymgr.h"
#include "race/flowrecord.h"
#include "fx/fxtypes.h"
#include "audio/trackaudio.h"
#include "core/maths.h"

// The file's own constants, in the original's order. Keep their names: they decide where some of them are stored.
const float krCrashModeTime          = 15.0f;
const float krTeamCrashTime      = 17.0f;
const float krRaceCrashTime     = 3.0f;
const float krBombShare         = 0.25f;
const float krCornerShare       = 0.3f;
const float krFastCrashMph        = 130.0f;
const float krMaxRamScale   = 2.0f;
const float krHitEnergyMin      = 10000.0f;
const float krHitEnergyMax      = 60000.0f;
const float krIgniteMinWear        = 0.4f;
const float krHitFull           = 1.0f;
const float krFastHitSpeed      = 31.286112f;
const float krFastestHitSpeed   = 62.572224f;
const float krFastHitEnergyMin  = 2400.0f;
const float krFastHitEnergyMax  = 20000.0f;
const float krPartFlatMin       = 0.5f;
const float krSteerDamping      = 0.95f;
const float krCrashModeExplodeScale     = 8.0f;
const float krTrafficHitEnergyMin     = 20000.0f;
const float krPartEnergyMax     = 60000.0f;
const float krPartShareMin      = 0.5f;
const float krPartShareMax      = 1.0f;
const float krDropHeight        = 30.0f;
const float krLooseEnergyMin    = 8000.0f;
const float krLooseEnergyMax    = 25000.0f;
const float krSmallHitEnergyMin = 5000.0f;
const float krSmallHitEnergyMax = 30000.0f;
const float krSmallHitShare     = 0.5f;
const float krHitSizeScale      = 1.5f;
const float krEndHitShare      = 0.3f;
const float krHitCentre         = 0.5f;

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants368(float r) { return r * krHitEnergyMax + r * krHitFull + r * krFastestHitSpeed + r * krFastHitEnergyMax + r * krPartFlatMin + r * krPartEnergyMax + r * krPartShareMin + r * krPartShareMax + r * krLooseEnergyMin + r * krLooseEnergyMax + r * krSmallHitEnergyMax + r * krSmallHitShare + r * krHitSizeScale + r * krHitCentre; }
// traffic/carview.h declares g_carMgr as a CCarMgr; this file sees it as a CEntityTable (below).
#define g_carMgr g_carMgr_carview
#include "traffic/carview.h"
#include "gamemodes/gamemode.h"
#include "game/racers.h"
#undef g_carMgr
#include <stdio.h>
#include "core/valuedb.h"
#include "physics/carphyscallees.h"
#include "physics/partfx.h"

void __stdcall ClearCrashingBodies(CEntityTable *table, int index);     // 0x00114D10 (entitytable.cpp)
#define g_carMgr IN_OBJECT(g_world, 0x3c910, CEntityTable *)  // 0x0064B310

// CVec4::NormaliseFast (0xFF030) by value, as in AngleBetween (0xFF160).
static __forceinline __m128 NormFastV(__m128 a)
{
    __m128 sq = _mm_mul_ps(a, a);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    len = _mm_rsqrt_ss(len);
    len = _mm_shuffle_ps(len, len, 0);
    float r;
    _mm_store_ss(&r, len);
    return _mm_mul_ps(a, len);
}

#include "race/playerflow.h"
#include "traffic/trafficcar.h"     // TRAFFICTYPE_
#include "game/gameobj.h"
#include "render/water.h"

// FUNCTION: 0x0010c3b0
// Angle in degrees from a to b about axis (0..360). Must be `extern inline`, and the cross product must be written out.
extern inline __declspec(noinline) float SignedAngleAbout(const CVec4 *a, const CVec4 *b, const CVec4 *axis)
{
    __m128 va = a->v;
    __m128 vb = b->v;
    CVec4 na, nb;
    na.v = NormFastV(va);
    nb.v = NormFastV(vb);
    float c = ClampedDotR(na, nb);
    float angle = (PI / 2 - ATan2(c, Sqrt(1.0f - c * c))) * RAD_TO_DEG;
    __m128 a1 = _mm_shuffle_ps(na.v, na.v, 0xC9);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b1 = _mm_shuffle_ps(nb.v, nb.v, 0xD2);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    CVec4 cross;
    cross.v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    if (cross.Dot(*axis) < 0.0f)
        return 360.0f - angle;
    return angle;
}

// FUNCTION: 0x0010c520
CVec4 CCrashProp::GetDirection() const
{
    return m_direction;
}

// FUNCTION: 0x0010c550
// Must be `extern inline`.
extern inline __declspec(noinline) bool CrashKindIsLow(const unsigned char *kind)
{
    return *kind == SLOTTYPE_PLAYER_CAR || *kind == SLOTTYPE_AI_CAR || *kind == SLOTTYPE_NETWORK_CAR;
}

// FUNCTION: 0x0010c570
bool HitSideOfHeavy(const unsigned char *x)
{
    return x[0x19] != 0 && x[0x18] != 0;
}

// FUNCTION: 0x0010c590
bool BothHitAtCorners(const int *x)
{
    return x[3] != 0 && x[5] != 0;
}

// FUNCTION: 0x0010c5b0
// The next five messages to every other console say that our car blew up this traffic car.
void CNetSession::SendExplodedTraffic(unsigned char trafficCar)
{
    struct CPlayerInput { char pad[0x4D9C]; unsigned char m_explodedTraffic; char pad4d9d[3]; int m_eventSendsLeft; };
    for (int i = 0; i < m_numPlayers; i++) {
        CPlayerInput *p = (CPlayerInput *)m_players[i];
        if (p) {
            p->m_eventSendsLeft = 5;
            p->m_explodedTraffic = trafficCar;
        }
    }
}

// CValueRegistry::RegisterFloat written out: puts a tuning value in the registry. The "GtCommVa%04d" tag is made but
// never used, in the original too.
static __forceinline void RegisterFloatInl(const char *name, const char *group, float *var, const char *cfg,
                                           float min, float max, int flags, char *tag)
{
    CValueRegistry *r = &g_valueDB->m_registry;
    unsigned hash = ValueDBMakeKey(name, group, cfg);
    int slot = r->m_cursor;
    while (r->m_entries[slot].type != VALUE_FREE) {
        if (++slot >= r->m_capacity)
            slot = 0;
    }
    r->m_cursor = slot;
    sprintf(tag, "GtCommVa%04d", slot);
    CValueEntry *e = &r->m_entries[slot];
    e->name  = name;
    e->group = group;
    e->cfg   = cfg;
    e->hash  = hash;
    e->flags = (unsigned char)flags;
    r->m_count++;
    e->var   = var;
    e->type  = VALUE_FLOAT;
    e->count = 0;
    e->min   = min;
    e->max   = max;
    if (max != 0.0f || min != 0.0f)
        e->flags |= VALUEFLAG_RANGE;
    r->Apply(e);
    if (r->IsFileEnabled(cfg) == true) {
        r->Notify(e);
    } else {
        e->type = VALUE_FREE;
        r->m_count--;
    }
}

// FUNCTION: 0x0010c5f0
// Clears the crash table (a record per racer, a mark per traffic car), registers the "Air Ram" tuning values (the kicks
// a crashing car gets) the first time, and sets the random generator to a fixed start.
bool __stdcall PrepareCrashDirector(SCrashTableInit *table)
{
    table->m_crashStreamHeld = false;
    for (int i = 0; i < 6; i++) {
        table->slots[i].ends = 0; table->slots[i].kind = 0; table->slots[i].sideA = 0;
        table->slots[i].cornerA = 0; table->slots[i].sideB = 0; table->slots[i].cornerB = 0;
        table->slots[i].side = false; table->slots[i].hard = false; table->slots[i].fast = false;
        table->slots[i].otherType = 0;
        table->slots[i].time = 0.0f; table->slots[i].f24 = 0.0f; table->slots[i].f28 = 0.0f; table->slots[i].f2c = 0.0f;
        table->slots[i].i30 = 0; table->slots[i].i34 = 0;
        table->slots[i].f38 = 0.0f;
    }
    for (int j = 0; j < 64; j++) {
        table->marks[j].slideTime = 0.0f; table->marks[j].target = 0;
        table->marks[j].rolled = false; table->marks[j].thrown = false; table->marks[j].bA = false;
    }
    if (!table->m_registered) {
        char tag[16];   // must be one buffer for all seven
        RegisterFloatInl("Air Ram Front Corner", "CAD Properties", &table->m_ramFrontCorner, g_cadCfgPath, 0.0f, 1.0f, 2, tag);
        RegisterFloatInl("Air Ram Back Corner", "CAD Properties", &table->m_ramBackCorner, g_cadCfgPath, 0.0f, 1.0f, 2, tag);
        RegisterFloatInl("Air Ram Side", "CAD Properties", &table->m_ramSide, g_cadCfgPath, 0.0f, 1.0f, 2, tag);
        RegisterFloatInl("Air Ram Front", "CAD Properties", &table->m_ramFront, g_cadCfgPath, 0.0f, 1.0f, 2, tag);
        RegisterFloatInl("Air Ram Back", "CAD Properties", &table->m_ramBack, g_cadCfgPath, 0.0f, 1.0f, 2, tag);
        RegisterFloatInl("Air Ram World", "CAD Properties", &table->m_ramWorld, g_cadCfgPath, 0.0f, 1.0f, 2, tag);
        RegisterFloatInl("Air Ram Low Speed Multiplier", "CAD Properties", &table->m_ramLowSpeed, g_cadCfgPath, 0.0f, 2.0f, 2, tag);
        table->m_registered = true;
    }
    if (table->m_prepared == 0)
        table->m_prepared = 1;
    table->m_0e = false;
    table->m_seedB = 0x2B9D6F8;
    table->m_seedA = (int)0xFD462907;
    return true;
}

// ---- 0x10CD10 ----
// 0x0012B390 (partdamage.cpp): called with the racer's record at +0x390.
void __stdcall MovePartsWithBones(void *record);

// FUNCTION: 0x0010cd10
// Extra kicks for a racer's crashed car while it slides on its wheels (at most two of them off the ground for over 0.1 s), of
// random strength, not in the crash modes. One if it still drives straight and fast without turning: above 50 m/s sideways at the
// front or rear, so that it spins, above 25 m/s from below at the rear, so that it tips over its nose. One if it slides sideways,
// so that it rolls; but the limit is on the square root of the sideways speed, 225 m/s are needed, so that one never comes.
void __stdcall UpdateCrashingRaceCar(int index, CRecordTable *table, int unused, float dt)
{
    CONV_STACK(table);
    CONV_STACK(unused);
    MovePartsWithBones(&g_raceState.racers[index]->Damage().fx);
    CSlotCar *car = g_slotCars[index].car;
    CMatrix *m = car->m_matrix;
    int bare = 0;
    for (int w = 0; w < car->m_numWheels; w++) {
        if (!car->m_wheels[w].m_onGround)
            bare++;
    }
    if (bare <= 2)
        table->rec[index].f[6] = table->rec[index].f[6] + dt;
    else
        table->rec[index].f[6] = 0.0f;
    CVec4 vel;
    vel = car->Velocity();
    CVec4 travelDir = car->m_direction;
    if (table->rec[index].f[6] > 0.1f) {
        if (g_session) {
            CB3StageLogic *mode = g_session->mode;
            if (mode) {
                if (mode->GetOfflineGameModeType() == OFFLINETYPE_CRASH)
                    return;
                if (mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_TURNS)
                    return;
                if (mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_COMPETITIVE)
                    return;
                if (mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_COOPERATIVE)
                    return;
            }
        }
        float sidewaysRoot = Sqrt(Abs(m->row[0].Dot(vel)));
        float angle = AngleBetween(&m->row[2], &travelDir);
        if (20.0f > angle) {
            CVec4 turn = car->m_angVelocity;
            float turnRate = turn.Length();
            if (1.0f > turnRate && *(int *)&table->rec[index].f[4] == 0 && car->m_speed > 25.0f) {
                if (car->m_speed > 50.0f) {
                    CVec4 v = car->m_angVelocity;
                    int flags = RAM_FRONT_QUIET;
                    if (!(0.0f > v.y))
                        flags = RAM_REAR_QUIET;
                    float amount = ClampF(table->m_rng.Float() * 1.2f, 0.6f, 1.2f);
                    ((CCarView *)car)->FireAirRam(flags, amount, 0);
                    *(int *)&table->rec[index].f[4] = 1;
                    return;
                }
                float dp = m->row[2].Dot(travelDir);
                int flags = RAM_FRONT;
                // Always the rear: within 20 degrees the car drives forwards.
                // ONLY-MATCHING: the second half of the test says the same as the first, but must stay.
                if (!(0.0f > dp) && !(dp < 0.0f))
                    flags = RAM_REAR;
                float amount = ClampF(table->m_rng.Float() * 3.0f, 1.8f, 3.0f);
                ((CCarView *)car)->FireAirRam(flags, amount, 0);
                *(int *)&table->rec[index].f[4] = 1;
                return;
            }
        }
        if (sidewaysRoot > 15.0f && *(int *)&table->rec[index].f[5] == 0) {
            float k = (sidewaysRoot - 14.0f) * 0.1f;
            float leftward = m->row[0].Dot(travelDir);
            table->m_rng.Int();
            float amount = ClampF((1.0f / k) * ((float)(unsigned)table->m_rng.a * g_breakerRandScale * 1.4f + 1.0f), 0.7f, 1.4f);
            if (leftward > 0.5f)
                car->FireAirRamWithDirection(RAM_RIGHT, amount, &car->m_matrix->row[1]);
            else if (-0.5f > leftward)
                car->FireAirRamWithDirection(RAM_LEFT, amount, &car->m_matrix->row[1]);
            else
                return;
            *(int *)&table->rec[index].f[5] = 1;
        }
    }
}

// ---- 0x10D1C0 ----
CB3ChildBody *FlowFastestEntry(CB3CrashAnalyser *rec);     // 0x00164830 (src/race/crashcamera.cpp)
#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0

#pragma inline_depth(0)
// FUNCTION: 0x0010d1c0
// Per-frame update of the crash table (0x64ACE8): counts down every racer's crash time (f[0]), adds a second (at most
// twice, and not in the crash modes) while the car still moves or f[2] has not run out, and ends the crash at zero
// (0x114D10). Then updates the mark of every crashed traffic car.
void __stdcall UpdateCrashDirector(CRecordTable *table, float dt)
{
    CRecordTable *tbl = table;
    int numRacers = g_raceState.numRacers;
    {
        long i = 0;
        while (i < g_numLocalRacers) {
            if (FlowFastestEntry(&g_flowRecords[i]))
                tbl->rec[g_raceState.racerPool[i].progress.slot].f[2] = 0.75f;
            i++;
        }
    }
    bool crashMode;                     // there the time is not made longer
    if (!g_session) {
        crashMode = false;
    } else {
        CB3StageLogic *mode = g_session->mode;
        if (!mode) {
            crashMode = false;
        } else {
            if (mode->GetOfflineGameModeType() == OFFLINETYPE_CRASH || mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_TURNS || mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_COMPETITIVE || mode->GetOnlineGameModeType() == ONLINETYPE_CRASH_COOPERATIVE)
                crashMode = true;
            else
                crashMode = false;
        }
    }
    float t = dt;
    float step = t;
    for (int i = 0; i < numRacers; i++) {
        if ((&tbl->rec[i])->f[0] > 0.0f) {
            CRacer *racer = g_raceState.racers[i];
            SCarBody *car = (SCarBody *)g_slotCars[i].car;
            ((CPartDyn *)&car->damage->fx)->Update();
            (&tbl->rec[i])->f[0] = t = (&tbl->rec[i])->f[0] - step;
            if ((&tbl->rec[i])->f[2] > 0.0f)
                (&tbl->rec[i])->f[2] = ((&tbl->rec[i])->f[2]) - dt;
            if (!crashMode) {
                if (t <= 0.5f) {
                    if (!((SCrashTableInit *)tbl)->m_crashStreamHeld) {
                        if (!((&tbl->rec[i])->f[1] < 2.0f) || (!((&tbl->rec[i])->f[2] > 0.0f) && !(car->vel.w > 5.0f) && !(CVec4(car->angVel).Length() > 1.0f))) {
                            if (racer->progress.kind == RACERKIND_PLAYER) {
                                ((SCrashTableInit *)table)->m_crashStreamHeld = true;
                                g_trackAudio.m_holdCrashStream = true;
                            }
                        } else {
                            (&tbl->rec[i])->f[1] += 1.0f;
                            (&tbl->rec[i])->f[0] = t + 1.0f;
                        }
                    }
                }
            }
            if ((&tbl->rec[i])->f[0] <= 0.0f) {
                int slot = car->slotNumber;
                table->rec[slot].f[0] = -1.0f;
                ClearCrashingBodies(&g_carMgr, slot);
            } else {
                UpdateCrashingRaceCar(i, table, (int)car, dt);
            }
        }
    }
    {
        int i = 0;
        while (i < g_numCrashedTraffic) {
            UpdateCrashingTraffic(g_crashedTraffic[i], &table->marks[i], (CRandom *)table, dt);
            i++;
        }
    }
}
#pragma inline_depth()

// 0x10D490 calls CVec4::Dot (0x13C60) for `dist` and expands every other inline function: that needs this wrapper and the
// two inline_depth lines.
#pragma inline_depth(0)
static inline float FlowDot(const CVec4 *a, const CVec4 &b)
{
    return a->Dot(b);
}

#pragma inline_depth(1)
// A car's position t seconds ahead at its present velocity. Must be a helper with one expression.
static __forceinline CVec4 FlowPredict(const CPoolCar *c, float t)
{
    float s = t;
    CVec4 r;
    r.v = _mm_add_ps(c->m_matrix->row[3].v, _mm_mul_ps(((const CVec4 *)&c->m_velocityX)->v, _mm_load1_ps(&s)));
    return r;
}
// FUNCTION: 0x0010d490
// One step of a traffic car near a crash. A car with a target (mark->target) steers by its angle to where the target will be
// in a second, a little at random, and keeps up its speed; once it is within 15 m or has turned away too far it steers the
// other way, lets go of the target and is thrown into a spin (or the other half of its rig is). Any other car that slides
// sideways for over half a second is rolled over, once.
void __stdcall UpdateCrashingTraffic(CPoolCar *car, SCrashedTrafficMark *mark, CRandom *rng, float dt)
{
    CONV_STACK(rng);
    // 0x0041A4B0: speed to keep, the two steer steps, steer limit. Must not be const.
    static float g_flowTune[4] = { 40.0f, 1.0f, 0.5f, 10.0f };
    if (car->m_isTrailer)
        return;
    CMatrix *m = car->m_matrix;
    CPoolCar *target = (CPoolCar *)mark->target;        // the car of a racer, or 0
    if (target && car->m_crashSteering == 1) {
        CVec4 d = FlowPredict(target, 1.0f);
        d -= m->row[3];
        float dist = FlowDot(&m->row[2], d);
        float angle = SignedAngleAbout(&d, &m->row[2], &m->row[1]);
        if (angle > 180.0f)
            angle -= 360.0f;
        float a = (rng->Float() - 0.5f) * 10.0f + angle;
        float newSteer;
        float maxSteer = g_flowTune[3];         // must be a local
        CONV_EXPOSE(a);                         // ONLY-MATCHING: `a` must be read again for each test
        if (dist < 15.0f) {
            if (a > 0.0f && car->m_steerAngle < maxSteer)
                newSteer = car->m_steerAngle + g_flowTune[1];
            else if (a < 0.0f && 0.0f - maxSteer < car->m_steerAngle)
                newSteer = car->m_steerAngle - g_flowTune[1];
            else
                newSteer = car->m_steerAngle * krSteerDamping;
        } else if (Abs(a) > 10.0f) {
            if (a > 0.0f && 0.0f - maxSteer < car->m_steerAngle)
                newSteer = car->m_steerAngle - g_flowTune[2];
            else if (a < 0.0f && car->m_steerAngle < maxSteer)
                newSteer = car->m_steerAngle + g_flowTune[2];
            else
                newSteer = car->m_steerAngle * krSteerDamping;
        } else
            newSteer = car->m_steerAngle * krSteerDamping;
        car->m_steerAngle = newSteer;
        // It gains up to 0.5 m/s in a step until it is at 40 m/s, half as much with the wheels turned fully.
        float half = (maxSteer - Abs(newSteer)) / maxSteer * 0.5f;   // must be a local
        float k = half + 0.5f;
        float speed = car->m_speed;
        if (speed < g_flowTune[0]) {
            float gain = g_flowTune[0] - speed;
            if (k * 0.5f < gain)
                gain = k * 0.5f;
            CVec4 v = car->m_direction;
            v = v * (gain + speed);
            ((CVehicle *)car)->SetVelocity(v);
        }
        if (mark->thrown)
            return;
        if (car->m_towPartner) {
            if (!(dist < 15.0f))                // must not be `dist >= 15.0f`
                return;
            car->m_crashSteering = 0;
            mark->target = 0;
            float r1 = rng->Float() - 0.5f;
            float r2 = rng->Float();
            float f = r2 * 0.4f;
            if (r1 < 0.0f)
                f = f * -1.0f;
            ((CSlotCar *)car->m_towPartner)->FireAirRamWithDirection(RAM_REAR_QUIET, f, car->m_towPartner->m_matrix);
            mark->thrown = true;
            mark->rolled = true;
            return;
        }
        if (!(Abs(a) > 75.0f) && !(dist < 15.0f))
            return;
        car->m_crashSteering = 0;
        mark->target = 0;
        float f = rng->Float();
        f = f * 0.25f;                          // must be its own statement
        if (car->m_steerAngle > 0.0f)
            f = f * -1.0f;
        ((CSlotCar *)car)->FireAirRamWithDirection(RAM_REAR_QUIET, f, car->m_matrix);
        mark->thrown = true;
        return;
    }
    // No target: roll it over when it has slid sideways on all its wheels for half a second.
    float timer;
    bool allOn = true;
    for (int w = 0; w < car->m_numWheels; w++)
        if (car->m_wheels[w].m_onGround == 0)
            allOn = false;
    if (allOn == true)
        timer = mark->slideTime + dt;
    else
        timer = 0.0f;
    mark->slideTime = timer;
    if (!mark->rolled && timer > 0.5f) {
        CVec4 v(car->Velocity().v);
        float s = Abs(m->row[0].Dot(v));
        if (s > 5.0f) {
            float angle = SignedAngleAbout(&v, &m->row[2], &m->row[1]);
            if (angle > 180.0f)
                angle -= 360.0f;
            float amp = ClampF(s * 0.05f, 0.4f, 1.0f);
            if (angle > 60.0f && angle < 120.0f) {
                ((CSlotCar *)car)->FireAirRamWithDirection(RAM_LEFT, amp, &car->m_matrix->row[1]);
                mark->rolled = true;
                return;
            }
            if (angle < -60.0f && angle > -120.0f) {
                ((CSlotCar *)car)->FireAirRamWithDirection(RAM_RIGHT, amp, &car->m_matrix->row[1]);
                mark->rolled = true;
            }
        }
    }
}
#pragma inline_depth()

// FUNCTION: 0x0010d9e0
// Where a contact point (in the car's space) lies on the car's box, seen from above: the side (*quadrant: 0 = front, 1 = rear,
// 2 = right, which is -x, 3 = left) and the corner (*edge: 1 = front right, 2 = rear right, 3 = front left, 4 = rear left,
// 0 = no corner).
void __stdcall FindBoxSide(const CVec4 *pt, const CVec4 *box, int *quadrant, int *edge)
{
    CVec4 dead;
    float u = (pt->x - box[1].x) / (box->x - box[1].x);
    float v = (pt->z - box[1].z) / (box->z - box[1].z);
    float ru = 1.0f - u;
    if (v > u) {
        if (v > ru) *quadrant = 0; else *quadrant = 2;
    } else {
        if (v > ru) *quadrant = 3; else *quadrant = 1;
    }
    *edge = 0;
    if (krCornerShare > u) {
        if (krCornerShare > v)
            *edge = 2;
        else if (v > 0.7f)
            *edge = 1;
    } else if (u > 0.7f) {
        if (krCornerShare > v)
            *edge = 4;
        else if (v > 0.7f)
            *edge = 3;
    }
}

#pragma inline_depth(0)
// FUNCTION: 0x0010dac0
// The forced crash kinds of the crash table (m_mode, probably for testing): 1 to 5 kick the car with one of the "Air Ram"
// values, 6 gives it a ramp of collision planes. Returns false for any other mode: then the crash is chosen as usual.
// `flags` = the side that was hit, RAM_LEFT or RAM_RIGHT; `otherBox` and `m` are the box and the matrix of the other car.
bool __stdcall DebugCrashEffect(int flags, const CVec4 *otherBox, SCrashModeObj *obj, CCarView *car, CMatrix *m)
{
    CONV_STACK(obj);
    switch (obj->m_mode) {
    case 1: {
        float v = obj->m_ramFrontCorner;
        car->FireAirRam(flags | RAM_FRONT, v, 0);
        ((CSlotCar *)car)->FireAirRamWithDirection(RAM_LIFT, v, &car->m_matrix->row[1]);
        return true;
    }
    case 2: {
        float v = obj->m_ramBackCorner;
        car->FireAirRam(flags | RAM_REAR, v, 0);
        ((CSlotCar *)car)->FireAirRamWithDirection(RAM_LIFT, v, &car->m_matrix->row[1]);
        return true;
    }
    case 3: {
        float v = obj->m_ramSide;
        car->FireAirRam(flags, v, 0);
        ((CSlotCar *)car)->FireAirRamWithDirection(RAM_LIFT, v, &car->m_matrix->row[1]);
        return true;
    }
    case 4: {
        float v = obj->m_ramFront;
        car->FireAirRam(RAM_FRONT, v, 0);
        ((CSlotCar *)car)->FireAirRamWithDirection(RAM_LIFT, v, &car->m_matrix->row[1]);
        return true;
    }
    case 5: {
        float v = obj->m_ramBack;
        car->FireAirRam(RAM_REAR, v, 0);
        ((CSlotCar *)car)->FireAirRamWithDirection(RAM_LIFT, v, &car->m_matrix->row[1]);
        return true;
    }
    case 6: {
        CVec4 q, p;
        float dx = otherBox[0].x - otherBox[1].x;
        float dy = otherBox[0].y - otherBox[1].y;
        q.y = dy;
        q.x = dx;
        q.z = dx;
        p.x = 0.0f;
        p.y = 0.0f;
        p.z = otherBox[0].x;
        p.v = TransformPoint(*m, p).v;
        car->ApplyRamp(&q, &p, &m->row[2]);
        return true;
    }
    }
    return false;
}
#pragma inline_depth()

// FUNCTION: 0x0010dca0
void __stdcall StartCrashOfRaceCar(void *table, CSlotCar *car, int slot, int contactPair, int crashInfo)
{
    CONV_STACK(car);
    CB3StageLogic *mode = g_session->mode;
    if (!mode->IsCrashBattle()) {
        if (g_session) {
            void *m = g_session->mode;
            if (m == g_game.teamCrashLogic || m == g_game.crashParty2PLogic || m == g_modeA)
                goto usePlayerSlot;
        }
        car->StartRaceCarCrashing(table, contactPair, slot, crashInfo);
        return;
    }
usePlayerSlot:
    car->StartRaceCarCrashing(table, contactPair, ((CVehicle *)car)->m_racer->progress.slot, crashInfo);
}
template <class T> static inline T &CrashAt(const void *p, int off) { return *(T *)((char *)p + off); }

// The car's virtual slot 2 (+8: CVehicle::StartCrashing, or 0x118E30 for the player's car), as 0x10DD20 calls it.
struct IMvpCrashCar
{
    virtual void S0(); virtual void S1();
    virtual void S2(int slot, void *crash);
};
// The camera manager of the player whose car it is, which is told of the crash (CB3PlayerCameraManager, race/playerflow.h).
struct IMvpCrashFlow
{
    virtual void S0(); virtual void S1(); virtual void S2();
    virtual void Notify(int what, void *arg);
};

// SMvpCrashRec::ends: which end of this car hit which end of the other.
enum ECrashEnds { ENDS_NOSE_TO_NOSE = 0, ENDS_NOSE_TO_TAIL = 1, ENDS_TAIL_TO_NOSE = 2, ENDS_TAIL_TO_TAIL = 3 };

// One racer slot's crash record in the crash table (g_crashActionDirector + 0x110 + slot * 0x3C).
struct SMvpCrashRec
{
    int   ends;     // +0x00 ECrashEnds
    int   kind;         // +0x04 crash kind: 1..10 car pairs, 0xB wall, 0xC another slot's record
    int   sideA;        // +0x08 FindBoxSide of the own box
    int   cornerA;        // +0x0C
    int   sideB;        // +0x10 FindBoxSide of the other box
    int   cornerB;        // +0x14
    char  side;         // +0x18 hit at 45..135 degrees to the other's heading
    char  hard;         // +0x19 the other is a truck, a big rig, a bus, a tram or a trailer
    char  fast;         // +0x1A over 130 mph
    char  pad1B;
    int   otherType;    // +0x1C the traffic car's m_type; 1 for a racer's car
    float time;         // +0x20 crash time left (0x10D1C0 counts it down, then 0x114D10); f[0] in CRecordTable
    float f24;          // +0x24 seconds that were added to it so far (at most 2)
    char  pad28[4];     // +0x28 f[2]: time for which the crash may not end yet
    float f2C;          // +0x2C 0.25
    int   i30;          // +0x30 1 = it had the extra kick along or round its up axis (0x10CD10)
    int   i34;          // +0x34 1 = it had the extra roll
    float f38;          // +0x38 how long no more than two wheels have been off the ground
};
// The crash table's per-slot records. Must be indexed as an array of this type.
struct SMvpCrashTable
{
    char         pad000[0x110];
    SMvpCrashRec recs[1];   // +0x110, one per slot
};

// FUNCTION: 0x0010dd20 ?StartRaceCarCrashing@CSlotCar@@
// The crash start of a racer's car (contactPair = the contact pair with another car, or 0; crashInfo = the crash). Tells the
// game mode (slot 18) and the car (slot 2: crashed state, flow message 0x15, jolt), then fills the slot's crash
// record (rec->kind says which way was chosen). After a hit with another car (pair) it works out where both cars were hit, how
// fast this one was and of what type the other is, and gives the car a push that fits (FireAirRam, and one straight up); some
// of it by chance, and a player below 120 mph gets none one time in four. After a hit with a wall only a
// head-on car (fwd . wall normal < -0.707) is pushed. Then the crash time (3 s in a race, 15 s in the crash
// modes, 17 s in the two-player team crash; 7 s and 15 s for a network player) and message 0x13 to the player's camera
// manager.
void CSlotCar::StartRaceCarCrashing(void *table, int contactPair, int slot, int crashInfo)
{
    CVehicle *c = (CVehicle *)this;
    if (c->m_crashed || slot == -1)
        return;
    bool crashMode = g_game.IsCrashMode();
    CRacer *racer = c->m_racer;
    g_session->mode->OnCrashStart((CCarEntity *)c, (const CRaceResult *)crashInfo);
    ((IMvpCrashCar *)c)->S2(slot, (void *)crashInfo);
    SMvpCrashRec *rec = &((SMvpCrashTable *)table)->recs[slot];
    rec->kind = 0;
    if (racer->progress.slot != slot) {
        if (racer->progress.kind != RACERKIND_PLAYER)
            return;
        rec->kind = 0xC;
        ((IMvpCrashFlow *)&g_playerFlows[racer->progress.playerIndex])->Notify(0x13, rec);
        return;
    }
    if (((SMvpCrashTable *)table)->recs[slot].time > kZero)         // must not be rec->time
        return;
    CrashAt<char>(table, 0xD) = 0;
    CRacer *r2 = c->m_racer;
    bool player = r2 && r2->progress.kind == RACERKIND_PLAYER;
    float b;        // the kick strength (must be one variable); unset if the quadrant is out of range, in the original too
    const CSlotContact *pair = (const CSlotContact *)contactPair;
    if (pair) {
        CMatrix *m = c->m_matrix;
        const CVec4 *fwd = &m->row[2];
        CMatrix *mb;
        const CVec4 *fwdB;
        const CVec4 *boxB;
        int flags;
        // TransformPoint and CVec4::operator= (0x116A0) must both stay calls here: that is what the pragmas are for.
        CVec4 la;           // the contact point in this car's space
        {
            CMatrix inv;
            inv = *m;
            NormaliseLook(&inv);
#pragma inline_depth(0)
            la = TransformPoint(inv, pair->point);
#pragma inline_depth()
        }
        {   // this block must end at the last use of lb
            CVec4 lb;       // the contact point in the other car's space
            mb = (CMatrix *)pair->b->model;
            fwdB = &mb->row[2];
            {
                CMatrix inv;
                inv = *mb;
                NormaliseLook(&inv);
#pragma inline_depth(0)
                lb = TransformPoint(inv, pair->point);
#pragma inline_depth()
            }
            boxB = pair->b->box;
            FindBoxSide(&la, ((const CSlotContact *)contactPair)->a->box, &rec->sideA, &rec->cornerA);
            FindBoxSide(&lb, boxB, &rec->sideB, &rec->cornerB);
            rec->side = 0;
            if (la.z > 0.0f) {
                float ang = AngleBetween(fwd, fwdB);
                if (ang > 45.0f && 135.0f > ang)
                    rec->side = 1;
            }
            if (c->m_speed * 2.2369363f > krFastCrashMph)
                rec->fast = 1;
            else
                rec->fast = 0;
            flags = RAM_LEFT;
            if (!(la.x > 0.0f))
                flags = RAM_RIGHT;
            const CEntitySlot *other = ((const CSlotContact *)contactPair)->b;
            char ty = other->type;
            if (ty == SLOTTYPE_WRECK)
                rec->otherType = CrashAt<int>(other->obj, 0x2420);
            else if (ty == SLOTTYPE_TRAFFIC)
                rec->otherType = CrashAt<signed char>(other->obj, 0x173);
            else
                rec->otherType = TRAFFICTYPE_CAR;
            int type = rec->otherType;
            if (type == TRAFFICTYPE_TRUCK || type == TRAFFICTYPE_BIG_RIG || type == TRAFFICTYPE_BUS || type == TRAFFICTYPE_TRAM
                || type == TRAFFICTYPE_TRAILER)
                rec->hard = 1;
            else
                rec->hard = 0;
            if (la.z > 0.0f) {
                if (lb.z > 0.0f)
                    rec->ends = ENDS_NOSE_TO_NOSE;
                else
                    rec->ends = ENDS_NOSE_TO_TAIL;
            } else {
                if (lb.z > 0.0f)
                    rec->ends = ENDS_TAIL_TO_NOSE;
                else
                    rec->ends = ENDS_TAIL_TO_TAIL;
            }
        }
        SCrashModeObj *t = (SCrashModeObj *)table;
        CRandomGen *rng = (CRandomGen *)t;
        if (DebugCrashEffect(flags, boxB, t, (CCarView *)c, mb))
            goto tail;
        if (player && 120.0f > c->m_speed * 2.2369363f && (rng->Next() & 3) == 0)
            goto tail;
        {
            CVec4 v = ((const CCrashProp *)c)->GetDirection();
            if (HitSideOfHeavy((const unsigned char *)rec)) {
                b = t->m_ramBackCorner;
                ((CCarView *)c)->FireAirRam(flags | RAM_REAR, b, 0);
                FireAirRamWithDirection(RAM_LIFT, b, &c->m_matrix->row[1]);
                rec->kind = 1;
                goto tail;
            }
            if (50.0f > c->m_speed && (unsigned)rng->Next() % 5 == 0 && fwd->Dot(v) > 0.9f) {
                flags = 0.0f > fwd->Dot(v) ? RAM_FRONT : RAM_REAR;
                float s = ((CRandom *)t)->Float();
                b = ClampF(s + s, 1.0f, krMaxRamScale);
                ((CCarView *)c)->FireAirRam(flags, b, 0);
                goto tail;
            }
        }
        if (rec->fast && (unsigned)rng->Next() % 5 == 0) {
            CVec4 q;
            float dx = boxB[0].x - boxB[1].x;
            float dy = boxB[0].y - boxB[1].y;
            q.y = dy;
            q.x = dx;
            q.z = dx;
            CVec4 p;
            p.x = 0.0f;
            p.y = 0.0f;
            p.z = boxB[0].x;
#pragma inline_depth(0)
            p = TransformPoint(*mb, p);
#pragma inline_depth()
            ((CCarView *)c)->ApplyRamp(&q, &p, fwdB);
            rec->kind = 2;
            goto tail;
        }
        if (BothHitAtCorners((const int *)rec)) {
            b = t->m_ramSide;
            ((CCarView *)c)->FireAirRam(flags, b, 0);
            FireAirRamWithDirection(RAM_LIFT, b, &c->m_matrix->row[1]);
            rec->kind = 3;
            goto tail;
        }
        switch (rec->ends) {
        case ENDS_NOSE_TO_NOSE:
        case ENDS_TAIL_TO_TAIL:
            if (!rec->hard && (rng->Next() & 1)) {
                b = t->m_ramSide;
                rec->kind = 4;
            } else {
                b = t->m_ramFrontCorner;
                if (rec->fast) {
                    flags |= RAM_REAR;
                    rec->kind = 5;
                } else {
                    flags = RAM_FRONT;
                    rec->kind = 6;
                }
            }
            break;
        case ENDS_NOSE_TO_TAIL:
            if (!rec->hard && (rng->Next() & 1)) {
                b = t->m_ramFrontCorner;
                flags |= RAM_FRONT;
                rec->kind = 7;
            } else if (rec->fast) {
                b = t->m_ramFrontCorner;
                flags |= RAM_FRONT;
                rec->kind = 8;
            } else {
                b = t->m_ramBackCorner;
                flags |= RAM_REAR;
                rec->kind = 9;
            }
            break;
        case ENDS_TAIL_TO_NOSE:
            b = t->m_ramBackCorner;
            flags |= RAM_REAR;
            rec->kind = 10;
            break;
        }
        if (100.0f > c->m_speed * 2.2369363f)
            b = t->m_ramLowSpeed * b;
        ((CCarView *)c)->FireAirRam(flags, b, 0);
        FireAirRamWithDirection(RAM_LIFT, b, &c->m_matrix->row[1]);
    } else {
        CCrashState st;
        ((const CCrashState *)&c->m_contactPoint)->CopyTo(&st);
        CMatrix *m = c->m_matrix;
        if (-0.70710677f > st.b.Dot(m->row[2])) {
            b = ((SCrashModeObj *)table)->m_ramWorld;
            FireAirRamWithDirection(RAM_REAR, b, &m->row[1]);
            FireAirRamWithDirection(RAM_LIFT, b, &c->m_matrix->row[1]);
        }
        rec->kind = 0xB;
    }
tail:
    if (racer->progress.kind == RACERKIND_NETWORK) {
        rec->time = crashMode ? 15.0f : 7.0f;
        rec->f2C = krBombShare;
        rec->f38 = 0.0f;
        rec->i30 = 0;
        rec->i34 = 0;
        rec->f24 = 2.0f;
    } else {
        float tm;
        if (crashMode)
            tm = g_game.IsTeamCrashTwoPlayer() ? krTeamCrashTime : krCrashModeTime;
        else
            tm = krRaceCrashTime;
        rec->time = tm;
        rec->f2C = krBombShare;
        rec->f38 = 0.0f;
        rec->i30 = 0;
        rec->i34 = 0;
        rec->f24 = 0.0f;
    }
    if (racer->progress.kind == RACERKIND_PLAYER)
        ((IMvpCrashFlow *)&g_playerFlows[racer->progress.playerIndex])->Notify(0x13, rec);
}

// FUNCTION: 0x0010e510
void CCrashState::CopyTo(CCrashState *out) const
{
    out->a.v = a.v;
    out->b.v = b.v;
    out->c.v = c.v;
    out->s30 = s30;
    out->i34 = i34;
    out->i38 = i38;
    out->d.v = d.v;
    out->e.v = e.v;
}

// FUNCTION: 0x0010e550
void StopRaceCarCrashing(int index, CCrashRecords *records)
{
    records->rec[index].f[0] = -1.0f;
    ClearCrashingBodies(&g_carMgr, index);
}

// A traffic car starts to crash because of racer `index`, whose own crash then lasts at least another second. By chance
// half of the traffic cars may roll over later (UpdateCrashingTraffic).
// FUNCTION: 0x0010e580
void StartTrafficCrashing(CRecordTable *table, ICrashSlotOwner *owner, int index)
{
    owner->StartCrashing(index, 0);
    table->rec[index].f[2] = 1.0f;
    SCrashedTrafficMark *m = &table->marks[g_numCrashedTraffic];
    m->target = 0;
    m->slideTime = 0.0f;
    m->thrown = false;
    m->bA = true;
    table->m_rng.Int();
    float r = (float)(unsigned)table->m_rng.a * g_breakerRandScale;
    if (r > 0.5f)
        m->rolled = true;
    else
        m->rolled = false;
}

// FUNCTION: 0x0010e610
// Blows a car up here and now: the explosion effect, burnt paint and the worst damage model, and the smoke and fire of its
// air rams end. The place and the time are kept in explosionPos and explosionTime.
void IgniteVehicle(const CPartVec3 *target, CVehicle *car)
{
    SCarDamage *s = car->m_damage;
    int *t = (int *)s->explosionPos;
    t[0] = ((const int *)target)[0];
    t[1] = ((const int *)target)[1];
    t[2] = ((const int *)target)[2];
    float time = g_worldTime;
    s->pending |= DAMAGEFX_EXPLOSION | DAMAGEFX_BURNT;
    s->explosionTime = time;
    car->m_damage->pointMask |= 0xF0;
    s->pending &= ~(DAMAGEFX_RAM_SMOKE | DAMAGEFX_RAM_FIRE);
    if (DAMAGELEVEL_WORST != s->level) {
        s->level = DAMAGELEVEL_WORST;
        s->pending |= DAMAGEFX_GLASS;
    }
}

#define g_trafficCarIds IN_OBJECT(g_world, 0x39170, CgsID (*)[])  // 0x00647B70 (one per traffic index)

static __forceinline bool CrashRand(CRandom *rng, float below)
{
    rng->Int();
    return (float)(unsigned)rng->a * g_breakerRandScale < below;
}

// The last draw of 0x10E690: the limit is the mean of two terms. The sum must be two statements.
static __forceinline bool CrashRandMix(CRandom *rng, float a, float b)
{
    float p = a * 0.5f;
    p += b * 0.5f;
    rng->Int();
    return p >= (float)(unsigned)rng->a * g_breakerRandScale;
}

// 0x10E690 must call 0x10EC10 through this wrapper.
static __forceinline void CrashStartPart(CPoolCar *traffic, const CVec4 *boxMax, CRandom *rng, float hitZ)
{
    traffic->ExplodeVehicle((const CPartVec3 *)boxMax, (int)rng, hitZ, false);
}

// A vector over a scalar. The scalar must be passed by value.
static __forceinline CVec4 Vec4Div(const CVec4 &a, float s)
{
    CVec4 r;
    r.v = _mm_div_ps(a.v, _mm_load1_ps(&s));
    return r;
}

// A box's two corners. Must be one struct.
struct SHitBox { CVec4 hi, lo; };

// `at` must be a pointer; the temporary it points at lives until the end of the caller's statement.
static __forceinline void SubBoxCentre(CVec4 &out, const CVec4 *at, const SHitBox &box)
{
    float half = 0.5f;
    out.v = _mm_sub_ps(at->v, _mm_mul_ps(_mm_add_ps(box.hi.v, box.lo.v), _mm_load1_ps(&half)));
}

// FUNCTION: 0x0010e690
// A hit between two crashed cars: the harder the hit and the more a car is worn, the more likely it begins to smoke or burn
// (pointMask). In a hit with a big traffic vehicle (`traffic`), one kind of it (id 0x77042838671E0800) may blow up; the chance
// is higher for a harder hit, near its middle and from the side (0x10EC10). Otherwise the other car (`other`) may blow up
// (IgniteVehicle), the likelier the more it is worn. type of the two is the slot type.
// The masks of traffic types (m_type): 0x930 = big rig, bus, tram and trailer, 2 = car.
// The box corners must be copied through .v. Either car can be a racer's, of which only the members up to +0x1360 and those
// of CVehicle may be read.
void __stdcall HandleCrashingVehicleVehicleCollision(CRandom *rng, SCrashHit *hit)
{
    char typeA = hit->m_a->type;
    bool aIsRacer = typeA == SLOTTYPE_PLAYER_CAR || typeA == SLOTTYPE_AI_CAR || typeA == SLOTTYPE_NETWORK_CAR;
    char typeB = hit->m_b->type;
    bool bIsRacer = typeB == SLOTTYPE_PLAYER_CAR || typeB == SLOTTYPE_AI_CAR || typeB == SLOTTYPE_NETWORK_CAR;
    CPoolCar *carA = hit->m_a->m_car;
    CPoolCar *carB = hit->m_b->m_car;
    CPoolCar *traffic, *other;
    float hardness, wornness;
    // Smoke or fire, for a racer's car and an ordinary traffic car.
    if (hit->m_energy > krSmallHitEnergyMin) {
        float chance = (hit->m_energy - krSmallHitEnergyMin) * 4e-05f;
        if (aIsRacer || ((1 << carA->m_type) & 2)) {
            if (CrashRand(rng, carA->m_damage->fx.totalWear - 0.5f) && CrashRand(rng, chance))
                carA->m_damage->pointMask |= 0xF0;
        }
        if (bIsRacer || ((1 << carB->m_type) & 2)) {
            if (CrashRand(rng, carB->m_damage->fx.totalWear - 0.5f) && CrashRand(rng, chance))
                carB->m_damage->pointMask |= 0xF0;
        }
    }
    // Which may blow up: a racer's car or an ordinary traffic car that hit a big vehicle.
    if (aIsRacer) {
        if (bIsRacer)
            return;
        traffic = carB;
        other = carA;
    } else if (!bIsRacer) {
        unsigned ma = 1u << carA->m_type;
        if ((ma & 0x930) == 0 || ((1 << carB->m_type) & 2) == 0) {
            if (((1 << carB->m_type) & 0x930) == 0)
                return;
            if ((ma & 2) == 0)
                return;
            other = carA;
        } else {
            other = carB;
        }
        hardness = (hit->m_energy - krTrafficHitEnergyMin) * 2.5e-05f;
        wornness = (other->m_damage->fx.totalWear - 0.5f) * 2.0f;
        goto tail;                              // past the test of the vehicle that blows up, which is for racers only
    } else {
        traffic = carA;
        other = carB;
    }
    if (((1 << traffic->m_type) & 0x930) == 0)
        return;
    if (g_trafficCarIds[traffic->m_modelIndex] == 0x77042838671E0800ULL) {
        float speed = other->m_speed;
        if (speed > krFastHitSpeed && hit->m_energy > krFastHitEnergyMin) {
            float hitShare = (hit->m_energy - krFastHitEnergyMin) * 5.6818182e-05f;
            float along = Abs(Vec4Div(other->Velocity(), speed).Dot(traffic->m_matrix->row[2]));    // 0 = from the side
            SHitBox box;
            box.hi.v = traffic->m_boxMax.v;
            box.lo.v = traffic->m_boxMin.v;
            CMatrix *om = other->m_matrix;
            CVec4 rel;              // the other car's offset from the box centre
            SubBoxCentre(rel, &TransformPoint(traffic->m_invMatrix, om->row[3]), box);
            float fromMiddle = Abs(rel.z);
            float f1 = MinF(hitShare, 1.0f);
            float f2 = MinF(hitShare, 1.0f);
            float chance = ((1.0f - (1.0f / ((box.hi.z - box.lo.z) * 0.475f)) * fromMiddle) + (1.0f - along * 2.0f) + f2 + f1) * 0.25f;
            if (g_game.IsCrashMode())
                chance *= krCrashModeExplodeScale;
            if (rng->Float() < chance) {
                CrashStartPart(traffic, &box.hi, rng, rel.z);
                if (!g_game.IsCrashMode())
                    return;
                if (g_onlineStage)
                    return;
                ((CVehicle *)other)->m_lastExplosionTime = g_worldTime;
                return;
            }
        }
    }
    hardness = (hit->m_energy - krHitEnergyMin) * 2e-05f;
    wornness = (other->m_damage->fx.totalWear - krIgniteMinWear) * 1.6666666f;
tail:
    if ((other->m_damage->pending & DAMAGEFX_BURNT) == 0 && CrashRandMix(rng, wornness, hardness))
        IgniteVehicle(&hit->m_pos, (CVehicle *)other);
}

// FUNCTION: 0x0010ec10
// Blows a traffic car up. In the crash modes also a shock wave that pushes the cars around it, a message to the other players
// and a kick up, at its front, middle or rear by where it was hit (`hitZ`, from the middle of the box; `boxMax` = its front
// corner); a trailer comes off its truck, whose rear is kicked up if the trailer's front was hit.
void CPoolCar::ExplodeVehicle(const CPartVec3 *boxMax, int unused, float hitZ, bool noNet)
{
    CONV_STACK(unused);
    IgniteVehicle((const CPartVec3 *)&m_matrix->row[3], (CVehicle *)this);
    if (g_game.IsCrashMode()) {
        CVec4 buf;
        DoCrashBreakerBlast((CCarMgr *)&g_carMgr, (CCarView *)this, 1, 0);
        if (!noNet)
            g_netSession.SendExplodedTraffic(m_driver);
        if (g_onlineStage) {
            buf = kPartAxisY;
            ((CSlotCar *)this)->FireAirRamWithDirection(RAM_LIFT, 0.5f, &buf);
        } else if (hitZ > ((const float *)boxMax)[2] * krEndHitShare) {
            buf = kPartAxisY;
            ((CSlotCar *)this)->FireAirRamWithDirection(RAM_FRONT, 0.5f, &buf);
            if (m_isTrailer) {
                buf = kPartAxisY;
                ((CSlotCar *)m_towPartner)->FireAirRamWithDirection(RAM_REAR, 0.5f, &buf);
            }
        } else if (hitZ > ((const float *)boxMax)[2] * -krEndHitShare) {
            buf = kPartAxisY;
            ((CSlotCar *)this)->FireAirRamWithDirection(RAM_LIFT, 0.5f, &buf);
        } else {
            buf = kPartAxisY;
            ((CSlotCar *)this)->FireAirRamWithDirection(RAM_REAR, 0.5f, &buf);
        }
        if (m_isTrailer)
            ((CCarView *)this)->ReleaseTowed();
    }
}

// FUNCTION: 0x0010ed30
// A car that fell more than 30 m since its crash began may blow up when it lands: the harder the hit (m_hitStrength, 8000 to
// 25000), the more likely.
void HandleCrashingVehicleWorldCollision(CRecordTable *table, CVehicle *car)
{
    CVehicle *c = car;
    if (c->m_damage->pending & DAMAGEFX_BURNT)
        return;
    float v = c->m_hitStrength;
    CVec4 pos = c->m_contactPoint;
    if (c->m_crashStartHeight - pos.y > krDropHeight) {
        table->m_rng.Int();
        float r = (float)(unsigned)table->m_rng.a * g_breakerRandScale;
        if ((v - 8000.0f) * (1.0f / 17000.0f) > r)      // must be numbers, not the constants above
            IgniteVehicle((const CPartVec3 *)&pos, car);
    }
}

// ==== data this file owns ====
// ==== end of data ====
