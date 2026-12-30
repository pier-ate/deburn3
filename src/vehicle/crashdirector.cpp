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
#include "vehicle/crashdirector.h"
#include "core/rdataconst.h"
#include "vehicle/entitytable.h"
#include "vehicle/entitycontacts.h"
#include "net/netsession.h"
#include "gamemodes/offlinemodes.h"
#include "audio/sound3d.h"
#include "game/b3game.h"
#include "app/racetask.h"
#include "vehicle/snapshotbuffer.h"
#include "core/conv.h"
#include "vehicle/vehiclesim.h"
#include "world/entitymgr.h"
#include "race/flowrecord.h"
#include "fx/fxtypes.h"
#include "audio/trackaudio.h"
#include "core/maths.h"

const char *g_cadCfgPath = "../Export/ValueDB/Physics/cad.cfg"; // 0x003EBDC8 (kpcCADPropertiesFile in the PS2 version)

// The file's own constants, in the original's order. Keep their names: they decide where some of them are stored.
const float krCrashModeTime          = 15.0f;
const float krSplitScreenCrashTime      = 17.0f;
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
#include "physics/cardamage.h"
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
#include "render/viewrender.h"

// FUNCTION: 0x0010c3b0
// Angle in degrees from `from` to `to` about axis (0..360). Must be `extern inline`, and the cross product must be written out.
extern inline __declspec(noinline) float SignedAngleAbout(const CVec4 *from, const CVec4 *to, const CVec4 *axis)
{
    __m128 fromRaw = from->v;
    __m128 toRaw = to->v;
    CVec4 fromUnit, toUnit;
    fromUnit.v = NormFastV(fromRaw);
    toUnit.v = NormFastV(toRaw);
    float cosAngle = ClampedDotR(fromUnit, toUnit);
    float angle = (PI / 2 - ATan2(cosAngle, Sqrt(1.0f - cosAngle * cosAngle))) * RAD_TO_DEG;
    __m128 fromYzx = _mm_shuffle_ps(fromUnit.v, fromUnit.v, 0xC9);
    __m128 fromZxy = _mm_shuffle_ps(fromYzx, fromYzx, 0xC9);
    __m128 toZxy = _mm_shuffle_ps(toUnit.v, toUnit.v, 0xD2);
    __m128 toYzx = _mm_shuffle_ps(toZxy, toZxy, 0xD2);
    CVec4 cross;
    cross.v = _mm_sub_ps(_mm_mul_ps(fromYzx, toZxy), _mm_mul_ps(fromZxy, toYzx));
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
// Whether a slot (by its first byte, CEntitySlot::type) is that of a racer's car. Must be `extern inline`.
extern inline __declspec(noinline) bool IsRacerSlot(const unsigned char *kind)
{
    return *kind == SLOTTYPE_PLAYER_CAR || *kind == SLOTTYPE_AI_CAR || *kind == SLOTTYPE_NETWORK_CAR;
}

// FUNCTION: 0x0010c570
bool HitSideOfHeavy(const SCrashRecord *record)
{
    return record->hard && record->side;
}

// FUNCTION: 0x0010c590
bool BothHitAtCorners(const SCrashRecord *record)
{
    return record->cornerA != 0 && record->cornerB != 0;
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
bool __stdcall PrepareCrashDirector(CB3CrashActionDirector *table)
{
    table->m_crashStreamHeld = false;
    for (int i = 0; i < 6; i++) {
        table->slots[i].ends = 0; table->slots[i].kind = 0; table->slots[i].sideA = 0;
        table->slots[i].cornerA = 0; table->slots[i].sideB = 0; table->slots[i].cornerB = 0;
        table->slots[i].side = false; table->slots[i].hard = false; table->slots[i].fast = false;
        table->slots[i].otherType = 0;
        table->slots[i].time = 0.0f; table->slots[i].addedTime = 0.0f; table->slots[i].holdTime = 0.0f; table->slots[i].f2c = 0.0f;
        table->slots[i].spun = 0; table->slots[i].rolled = 0;
        table->slots[i].slideTime = 0.0f;
    }
    for (int j = 0; j < 64; j++) {
        table->marks[j].slideTime = 0.0f; table->marks[j].target = 0;
        table->marks[j].rolled = false; table->marks[j].thrown = false; table->marks[j].noTarget = false;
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
    table->m_rng.b = 0x2B9D6F8;
    table->m_rng.a = (int)0xFD462907;
    return true;
}

// ---- 0x10CD10 ----
void __stdcall MovePartsWithBones(SCarPartFx *solver);      // 0x0012B390 (physics/partdamage.cpp)

// FUNCTION: 0x0010cd10
// Extra kicks for a racer's crashed car while it slides on its wheels (at most two of them off the ground for over 0.1 s), of
// random strength, not in the crash modes. One if it still drives straight and fast without turning: above 50 m/s sideways at the
// front or rear, so that it spins, above 25 m/s from below at the rear, so that it tips over its nose. One if it slides sideways,
// so that it rolls; but the limit is on the square root of the sideways speed, 225 m/s are needed, so that one never comes.
void __stdcall UpdateCrashingRaceCar(int index, CB3CrashActionDirector *table, int unused, float dt)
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
        table->slots[index].slideTime = table->slots[index].slideTime + dt;
    else
        table->slots[index].slideTime = 0.0f;
    CVec4 vel;
    vel = car->Velocity();
    CVec4 travelDir = car->m_direction;
    if (table->slots[index].slideTime > 0.1f) {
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
            if (1.0f > turnRate && table->slots[index].spun == 0 && car->m_speed > 25.0f) {
                if (car->m_speed > 50.0f) {
                    CVec4 v = car->m_angVelocity;
                    int flags = RAM_FRONT_QUIET;
                    if (!(0.0f > v.y))
                        flags = RAM_REAR_QUIET;
                    float amount = ClampF(table->m_rng.Float() * 1.2f, 0.6f, 1.2f);
                    ((CCarView *)car)->FireAirRam(flags, amount, 0);
                    table->slots[index].spun = 1;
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
                table->slots[index].spun = 1;
                return;
            }
        }
        if (sidewaysRoot > 15.0f && table->slots[index].rolled == 0) {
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
            table->slots[index].rolled = 1;
        }
    }
}

// ---- 0x10D1C0 ----
CB3ChildBody *FlowFastestEntry(CB3CrashAnalyser *rec);     // 0x00164830 (src/race/flowrecord.cpp)
#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0

#pragma inline_depth(0)
// FUNCTION: 0x0010d1c0
// Per-frame update of the crash director (0x64ACE8): counts down every racer's crash time, adds a second in its last half
// second (at most twice, and not in the crash modes) while the car still moves or holdTime has not run out, and ends the
// crash at zero (ClearCrashingBodies). holdTime is set to 0.75 s while two cars of a local player's crash are about to meet
// at speed (FlowFastestEntry). Once a player's crash gets no more time, no crash does until the next one begins
// (m_crashStreamHeld). Then updates the mark of every crashed traffic car.
void __stdcall UpdateCrashDirector(CB3CrashActionDirector *table, float dt)
{
    CB3CrashActionDirector *tbl = table;
    int numRacers = g_raceState.numRacers;
    {
        long i = 0;
        while (i < g_numLocalRacers) {
            if (FlowFastestEntry(&g_flowRecords[i]))
                tbl->slots[g_raceState.racerPool[i].progress.slot].holdTime = 0.75f;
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
        // Must be read as (&tbl->slots[i])-> at each use.
        if ((&tbl->slots[i])->time > 0.0f) {
            CRacer *racer = g_raceState.racers[i];
            CSlotCar *car = g_slotCars[i].car;
            car->m_damage->fx.Update();
            (&tbl->slots[i])->time = t = (&tbl->slots[i])->time - step;
            if ((&tbl->slots[i])->holdTime > 0.0f)
                (&tbl->slots[i])->holdTime = ((&tbl->slots[i])->holdTime) - dt;
            if (!crashMode) {
                if (t <= 0.5f) {
                    if (!tbl->m_crashStreamHeld) {
                        if (!((&tbl->slots[i])->addedTime < 2.0f) || (!((&tbl->slots[i])->holdTime > 0.0f) && !(car->m_speed > 5.0f) && !(CVec4(car->m_angVelocity).Length() > 1.0f))) {
                            if (racer->progress.kind == RACERKIND_PLAYER) {
                                table->m_crashStreamHeld = true;
                                g_trackAudio.m_holdCrashStream = true;
                            }
                        } else {
                            (&tbl->slots[i])->addedTime += 1.0f;
                            (&tbl->slots[i])->time = t + 1.0f;
                        }
                    }
                }
            }
            if ((&tbl->slots[i])->time <= 0.0f) {
                int slot = car->m_racerIndex;
                table->slots[slot].time = -1.0f;
                ClearCrashingBodies(&g_carMgr, slot);
            } else {
                UpdateCrashingRaceCar(i, table, (int)car, dt);
            }
        }
    }
    {
        int i = 0;
        while (i < g_numCrashedTraffic) {
            UpdateCrashingTraffic(g_crashedTraffic[i], &table->marks[i], &table->m_rng, dt);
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
// One step of a crashed traffic car. A car with a target (mark->target) steers by its angle to where the target will be in a
// second, a little at random, and keeps up its speed; once that place is less than 15 m ahead (or behind it) or more than 75
// degrees to a side, it lets go of the target and is thrown into a spin (or the other half of its rig is; a rig does not mind
// the angle). Any other car that has had all wheels on the ground for over half a second and slides sideways is rolled over,
// once.
void __stdcall UpdateCrashingTraffic(CPoolCar *car, SCrashedTrafficMark *mark, CRandom *rng, float dt)
{
    CONV_STACK(rng);
    // 0x0041A4B0: speed to keep, the two steer steps, steer limit. Must not be const.
    static float g_flowTune[4] = { 40.0f, 1.0f, 0.5f, 10.0f };
    if (car->m_isTrailer)
        return;
    CMatrix *matrix = car->m_matrix;
    CPoolCar *target = mark->target;    // the car of a racer, or 0
    if (target && car->m_crashSteering == 1) {
        CVec4 toTarget = FlowPredict(target, 1.0f);
        toTarget -= matrix->row[3];
        float dist = FlowDot(&matrix->row[2], toTarget);
        float angle = SignedAngleAbout(&toTarget, &matrix->row[2], &matrix->row[1]);
        if (angle > 180.0f)
            angle -= 360.0f;
        float aimAngle = (rng->Float() - 0.5f) * 10.0f + angle;
        float newSteer;
        float maxSteer = g_flowTune[3];         // must be a local
        CONV_EXPOSE(aimAngle);                         // ONLY-MATCHING: must be read again for each test
        if (dist < 15.0f) {                     // its last step with this target: it steers the other way
            if (aimAngle > 0.0f && car->m_steerAngle < maxSteer)
                newSteer = car->m_steerAngle + g_flowTune[1];
            else if (aimAngle < 0.0f && 0.0f - maxSteer < car->m_steerAngle)
                newSteer = car->m_steerAngle - g_flowTune[1];
            else
                newSteer = car->m_steerAngle * krSteerDamping;
        } else if (Abs(aimAngle) > 10.0f) {
            if (aimAngle > 0.0f && 0.0f - maxSteer < car->m_steerAngle)
                newSteer = car->m_steerAngle - g_flowTune[2];
            else if (aimAngle < 0.0f && car->m_steerAngle < maxSteer)
                newSteer = car->m_steerAngle + g_flowTune[2];
            else
                newSteer = car->m_steerAngle * krSteerDamping;
        } else
            newSteer = car->m_steerAngle * krSteerDamping;
        car->m_steerAngle = newSteer;
        // It gains up to 0.5 m/s in a step until it is at 40 m/s, half as much with the wheels turned fully.
        float half = (maxSteer - Abs(newSteer)) / maxSteer * 0.5f;   // must be a local
        float share = half + 0.5f;
        float speed = car->m_speed;
        if (speed < g_flowTune[0]) {
            float gain = g_flowTune[0] - speed;
            if (share * 0.5f < gain)
                gain = share * 0.5f;
            CVec4 newVelocity = car->m_direction;
            newVelocity = newVelocity * (gain + speed);
            ((CVehicle *)car)->SetVelocity(newVelocity);
        }
        if (mark->thrown)
            return;
        if (car->m_towPartner) {
            if (!(dist < 15.0f))                // must not be `dist >= 15.0f`
                return;
            car->m_crashSteering = 0;
            mark->target = 0;
            float sideRoll = rng->Float() - 0.5f;
            float strengthRoll = rng->Float();
            float strength = strengthRoll * 0.4f;
            if (sideRoll < 0.0f)
                strength = strength * -1.0f;
            ((CSlotCar *)car->m_towPartner)->FireAirRamWithDirection(RAM_REAR_QUIET, strength, car->m_towPartner->m_matrix);
            mark->thrown = true;
            mark->rolled = true;
            return;
        }
        if (!(Abs(aimAngle) > 75.0f) && !(dist < 15.0f))
            return;
        car->m_crashSteering = 0;
        mark->target = 0;
        float strength = rng->Float();
        strength = strength * 0.25f;                          // must be its own statement
        if (car->m_steerAngle > 0.0f)
            strength = strength * -1.0f;
        ((CSlotCar *)car)->FireAirRamWithDirection(RAM_REAR_QUIET, strength, car->m_matrix);
        mark->thrown = true;
        return;
    }
    // No target: roll it over if it slides sideways after more than half a second with all its wheels on the ground.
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
        CVec4 velocity(car->Velocity().v);
        float sideways = Abs(matrix->row[0].Dot(velocity));
        if (sideways > 5.0f) {
            float angle = SignedAngleAbout(&velocity, &matrix->row[2], &matrix->row[1]);
            if (angle > 180.0f)
                angle -= 360.0f;
            float amp = ClampF(sideways * 0.05f, 0.4f, 1.0f);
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
// The crashes that can be forced for a test (m_debugEffect, EDebugCrash). Returns false for DEBUGCRASH_NONE or any other number:
// then the crash is chosen as usual.
// `flags` = the side that was hit, RAM_LEFT or RAM_RIGHT; `otherBox` and `m` are the box and the matrix of the other car.
// The ramp stands where the other car is: its half width and its length are the width of that car (q), and it begins half a
// width ahead of the car's middle (p.z is the box's x, not its z; perhaps a mistake of the original).
bool __stdcall DebugCrashEffect(int flags, const CVec4 *otherBox, CB3CrashActionDirector *obj, CCarView *car, CMatrix *m)
{
    CONV_STACK(obj);
    switch (obj->m_debugEffect) {
    case DEBUGCRASH_FRONT_CORNER: {
        float v = obj->m_ramFrontCorner;
        car->FireAirRam(flags | RAM_FRONT, v, 0);
        ((CSlotCar *)car)->FireAirRamWithDirection(RAM_LIFT, v, &car->m_matrix->row[1]);
        return true;
    }
    case DEBUGCRASH_BACK_CORNER: {
        float v = obj->m_ramBackCorner;
        car->FireAirRam(flags | RAM_REAR, v, 0);
        ((CSlotCar *)car)->FireAirRamWithDirection(RAM_LIFT, v, &car->m_matrix->row[1]);
        return true;
    }
    case DEBUGCRASH_SIDE: {
        float v = obj->m_ramSide;
        car->FireAirRam(flags, v, 0);
        ((CSlotCar *)car)->FireAirRamWithDirection(RAM_LIFT, v, &car->m_matrix->row[1]);
        return true;
    }
    case DEBUGCRASH_FRONT: {
        float v = obj->m_ramFront;
        car->FireAirRam(RAM_FRONT, v, 0);
        ((CSlotCar *)car)->FireAirRamWithDirection(RAM_LIFT, v, &car->m_matrix->row[1]);
        return true;
    }
    case DEBUGCRASH_BACK: {
        float v = obj->m_ramBack;
        car->FireAirRam(RAM_REAR, v, 0);
        ((CSlotCar *)car)->FireAirRamWithDirection(RAM_LIFT, v, &car->m_matrix->row[1]);
        return true;
    }
    case DEBUGCRASH_RAMP: {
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
// A racer's car starts to crash, in the crash slot of racer `slot`; always in its own in the crash modes for several players:
// Double Impact and the online one against each other (IsCrashBattle), Team Crush, Crash Party with two controllers and the
// online team mode.
void __stdcall StartCrashOfRaceCar(CB3CrashActionDirector *table, CSlotCar *car, int slot, const CSlotContact *contactPair,
                                   const CRaceResult *crashInfo)
{
    CONV_STACK(car);
    CB3StageLogic *mode = g_session->mode;
    if (!mode->IsCrashBattle()) {
        if (g_session) {
            void *m = g_session->mode;
            if (m == g_game.teamCrashLogic || m == g_game.crashParty2PLogic || m == g_onlineCoOpCrash)
                goto usePlayerSlot;
        }
        car->StartRaceCarCrashing(table, contactPair, slot, crashInfo);
        return;
    }
usePlayerSlot:
    car->StartRaceCarCrashing(table, contactPair, ((CVehicle *)car)->m_racer->progress.slot, crashInfo);
}

// FUNCTION: 0x0010dd20 ?StartRaceCarCrashing@CSlotCar@@
// The crash start of a racer's car (contactPair = the contact with another car, or 0; crashInfo = what caused it, or 0). Tells the
// game mode (OnCrashStart) and the car (CVehicle::StartCrashing: crashed state, camera, jolt), then fills the slot's crash
// record (rec->kind says which way was chosen). After a hit with another car it works out where both cars were hit, how
// fast this one was and of what type the other is, and gives the car a push that fits (FireAirRam, and one straight up); some
// of it by chance, and a player below 120 mph gets none one time in four. After a hit with a wall only a
// head-on car (fwd . wall normal < -0.707) is pushed. Then the crash time (3 s in a race, 15 s in the crash
// modes, 17 s in those on a split screen; 7 s and 15 s for a network player), and the player's camera manager is told.
void CSlotCar::StartRaceCarCrashing(CB3CrashActionDirector *table, const CSlotContact *contactPair, int slot, const CRaceResult *crashInfo)
{
    CVehicle *car = (CVehicle *)this;
    if (car->m_crashed || slot == -1)
        return;
    bool crashMode = g_game.IsCrashMode();
    CRacer *racer = car->m_racer;
    g_session->mode->OnCrashStart(car, crashInfo);
    ((CBodySlots *)car)->StartCrashing(slot, (int)crashInfo);
    SCrashRecord *rec = &table->slots[slot];
    rec->kind = CRASHKIND_NONE;
    if (racer->progress.slot != slot) {
        if (racer->progress.kind != RACERKIND_PLAYER)
            return;
        rec->kind = CRASHKIND_OTHER_SLOT;
        ((CStateMachine *)&g_playerFlows[racer->progress.playerIndex])->Notify(CAMEVENT_CRASH_RECORD, (int)rec);
        return;
    }
    if (table->slots[slot].time > kZero)        // must not be rec->time
        return;
    table->m_crashStreamHeld = false;
    CRacer *carRacer = car->m_racer;
    bool player = carRacer && carRacer->progress.kind == RACERKIND_PLAYER;
    float strength;        // the kick strength (must be one variable); unset if the quadrant is out of range, in the original too
    const CSlotContact *pair = contactPair;
    if (pair) {
        CMatrix *matrix = car->m_matrix;
        const CVec4 *fwd = &matrix->row[2];
        CMatrix *otherMatrix;
        const CVec4 *fwdB;
        const CVec4 *boxB;
        int flags;
        // TransformPoint and CVec4::operator= (0x116A0) must both stay calls here: that is what the pragmas are for.
        CVec4 hitOwn;           // the contact point in this car's space
        {
            CMatrix inv;
            inv = *matrix;
            InvertRigid(&inv);
#pragma inline_depth(0)
            hitOwn = TransformPoint(inv, pair->point);
#pragma inline_depth()
        }
        {   // this block must end at the last use of hitOther
            CVec4 hitOther;       // the contact point in the other car's space
            otherMatrix = (CMatrix *)pair->b->model;
            fwdB = &otherMatrix->row[2];
            {
                CMatrix inv;
                inv = *otherMatrix;
                InvertRigid(&inv);
#pragma inline_depth(0)
                hitOther = TransformPoint(inv, pair->point);
#pragma inline_depth()
            }
            boxB = pair->b->box;
            FindBoxSide(&hitOwn, contactPair->a->box, &rec->sideA, &rec->cornerA);
            FindBoxSide(&hitOther, boxB, &rec->sideB, &rec->cornerB);
            rec->side = false;
            if (hitOwn.z > 0.0f) {
                float ang = AngleBetween(fwd, fwdB);
                if (ang > 45.0f && 135.0f > ang)
                    rec->side = true;
            }
            if (car->m_speed * 2.2369363f > krFastCrashMph)       // m/s to mph, here and below
                rec->fast = true;
            else
                rec->fast = false;
            flags = RAM_LEFT;
            if (!(hitOwn.x > 0.0f))
                flags = RAM_RIGHT;
            const CEntitySlot *other = contactPair->b;
            char slotType = other->type;
            if (slotType == SLOTTYPE_WRECK)
                rec->otherType = ((const CPoolCar *)other->obj)->m_type;
            else if (slotType == SLOTTYPE_TRAFFIC)
                rec->otherType = ((const CB3TrafficVehicle *)other->obj)->m_type;
            else
                rec->otherType = TRAFFICTYPE_CAR;
            int type = rec->otherType;
            if (type == TRAFFICTYPE_TRUCK || type == TRAFFICTYPE_BIG_RIG || type == TRAFFICTYPE_BUS || type == TRAFFICTYPE_TRAM
                || type == TRAFFICTYPE_TRAILER)
                rec->hard = true;
            else
                rec->hard = false;
            if (hitOwn.z > 0.0f) {
                if (hitOther.z > 0.0f)
                    rec->ends = ENDS_NOSE_TO_NOSE;
                else
                    rec->ends = ENDS_NOSE_TO_TAIL;
            } else {
                if (hitOther.z > 0.0f)
                    rec->ends = ENDS_TAIL_TO_NOSE;
                else
                    rec->ends = ENDS_TAIL_TO_TAIL;
            }
        }
        CB3CrashActionDirector *director = table;
        CRandomGen *rng = (CRandomGen *)&director->m_rng;      // Next is a method of this class only
        if (DebugCrashEffect(flags, boxB, director, (CCarView *)car, otherMatrix))
            goto tail;
        if (player && 120.0f > car->m_speed * 2.2369363f && (rng->Next() & 3) == 0)
            goto tail;
        {
            CVec4 travelDir = ((const CCrashProp *)car)->GetDirection();
            if (HitSideOfHeavy(rec)) {
                strength = director->m_ramBackCorner;
                ((CCarView *)car)->FireAirRam(flags | RAM_REAR, strength, 0);
                FireAirRamWithDirection(RAM_LIFT, strength, &car->m_matrix->row[1]);
                rec->kind = CRASHKIND_HEAVY_SIDE;
                goto tail;
            }
            // Below 50 m/s and driving straight ahead, one time in five: a kick up at the rear. Always the rear: the car drives
            // forwards here.
            if (50.0f > car->m_speed && (unsigned)rng->Next() % 5 == 0 && fwd->Dot(travelDir) > 0.9f) {
                flags = 0.0f > fwd->Dot(travelDir) ? RAM_FRONT : RAM_REAR;
                float roll = director->m_rng.Float();
                strength = ClampF(roll + roll, 1.0f, krMaxRamScale);
                ((CCarView *)car)->FireAirRam(flags, strength, 0);
                goto tail;
            }
        }
        if (rec->fast && (unsigned)rng->Next() % 5 == 0) {
            // The other car as a ramp, as in DebugCrashEffect.
            CVec4 rampSize;
            float dx = boxB[0].x - boxB[1].x;
            float dy = boxB[0].y - boxB[1].y;
            rampSize.y = dy;
            rampSize.x = dx;
            rampSize.z = dx;
            CVec4 rampPlace;
            rampPlace.x = 0.0f;
            rampPlace.y = 0.0f;
            rampPlace.z = boxB[0].x;
#pragma inline_depth(0)
            rampPlace = TransformPoint(*otherMatrix, rampPlace);
#pragma inline_depth()
            ((CCarView *)car)->ApplyRamp(&rampSize, &rampPlace, fwdB);
            rec->kind = CRASHKIND_RAMP;
            goto tail;
        }
        if (BothHitAtCorners(rec)) {
            strength = director->m_ramSide;
            ((CCarView *)car)->FireAirRam(flags, strength, 0);
            FireAirRamWithDirection(RAM_LIFT, strength, &car->m_matrix->row[1]);
            rec->kind = CRASHKIND_CORNERS;
            goto tail;
        }
        // The usual push: to a side or along the car, by which ends of the two cars met.
        switch (rec->ends) {
        case ENDS_NOSE_TO_NOSE:
        case ENDS_TAIL_TO_TAIL:
            if (!rec->hard && (rng->Next() & 1)) {
                strength = director->m_ramSide;
                rec->kind = CRASHKIND_SAME_ENDS_SIDE;
            } else {
                strength = director->m_ramFrontCorner;
                if (rec->fast) {
                    flags |= RAM_REAR;
                    rec->kind = CRASHKIND_SAME_ENDS_FAST;
                } else {
                    flags = RAM_FRONT;
                    rec->kind = CRASHKIND_SAME_ENDS;
                }
            }
            break;
        case ENDS_NOSE_TO_TAIL:
            if (!rec->hard && (rng->Next() & 1)) {
                strength = director->m_ramFrontCorner;
                flags |= RAM_FRONT;
                rec->kind = CRASHKIND_NOSE_TAIL_FRONT;
            } else if (rec->fast) {
                strength = director->m_ramFrontCorner;
                flags |= RAM_FRONT;
                rec->kind = CRASHKIND_NOSE_TAIL_FAST;
            } else {
                strength = director->m_ramBackCorner;
                flags |= RAM_REAR;
                rec->kind = CRASHKIND_NOSE_TAIL;
            }
            break;
        case ENDS_TAIL_TO_NOSE:
            strength = director->m_ramBackCorner;
            flags |= RAM_REAR;
            rec->kind = CRASHKIND_TAIL_NOSE;
            break;
        }
        if (100.0f > car->m_speed * 2.2369363f)
            strength = director->m_ramLowSpeed * strength;
        ((CCarView *)car)->FireAirRam(flags, strength, 0);
        FireAirRamWithDirection(RAM_LIFT, strength, &car->m_matrix->row[1]);
    } else {
        CCrashState contact;
        ((const CCrashState *)&car->m_contactPoint)->CopyTo(&contact);
        CMatrix *matrix = car->m_matrix;
        if (-0.70710677f > contact.normal.Dot(matrix->row[2])) {
            strength = table->m_ramWorld;
            FireAirRamWithDirection(RAM_REAR, strength, &matrix->row[1]);
            FireAirRamWithDirection(RAM_LIFT, strength, &car->m_matrix->row[1]);
        }
        rec->kind = CRASHKIND_NO_CAR;
    }
tail:
    if (racer->progress.kind == RACERKIND_NETWORK) {
        rec->time = crashMode ? 15.0f : 7.0f;
        rec->f2c = krBombShare;
        rec->slideTime = 0.0f;
        rec->spun = 0;
        rec->rolled = 0;
        rec->addedTime = 2.0f;                  // no more is added to it here
    } else {
        float crashTime;
        if (crashMode)
            crashTime = g_game.IsSplitScreen() ? krSplitScreenCrashTime : krCrashModeTime;
        else
            crashTime = krRaceCrashTime;
        rec->time = crashTime;
        rec->f2c = krBombShare;
        rec->slideTime = 0.0f;
        rec->spun = 0;
        rec->rolled = 0;
        rec->addedTime = 0.0f;
    }
    if (racer->progress.kind == RACERKIND_PLAYER)
        ((CStateMachine *)&g_playerFlows[racer->progress.playerIndex])->Notify(CAMEVENT_CRASH_RECORD, (int)rec);
}

// FUNCTION: 0x0010e510
void CCrashState::CopyTo(CCrashState *out) const
{
    out->point.v = point.v;
    out->normal.v = normal.v;
    out->push.v = push.v;
    out->surface = surface;
    out->hitStrength = hitStrength;
    out->kind = kind;
    out->endA.v = endA.v;
    out->endB.v = endB.v;
}

// FUNCTION: 0x0010e550
void StopRaceCarCrashing(int index, CB3CrashActionDirector *records)
{
    records->slots[index].time = -1.0f;
    ClearCrashingBodies(&g_carMgr, index);
}

// A traffic car starts to crash because of racer `index`, whose own crash may then be made longer for another second (holdTime, see
// UpdateCrashDirector: not in the crash modes, and by two seconds in all). By chance half of the traffic cars may roll over later
// (UpdateCrashingTraffic).
// FUNCTION: 0x0010e580
void StartTrafficCrashing(CB3CrashActionDirector *table, CPoolCar *car, int index)
{
    ((CBodySlots *)car)->StartCrashing(index, 0);
    table->slots[index].holdTime = 1.0f;
    SCrashedTrafficMark *m = &table->marks[g_numCrashedTraffic];
    m->target = 0;
    m->slideTime = 0.0f;
    m->thrown = false;
    m->noTarget = true;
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
static __forceinline void ExplodeTrafficCall(CPoolCar *traffic, const CVec4 *boxMax, CRandom *rng, float hitZ)
{
    traffic->ExplodeVehicle(boxMax, (int)rng, hitZ, false);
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

// Sets of traffic types, a bit for each m_type.
enum
{
    TRAFFICMASK_CAR = 1 << TRAFFICTYPE_CAR,
    TRAFFICMASK_BIG = 1 << TRAFFICTYPE_BIG_RIG | 1 << TRAFFICTYPE_BUS | 1 << TRAFFICTYPE_TRAM | 1 << TRAFFICTYPE_TRAILER   // 0x930
};

// FUNCTION: 0x0010e690
// A hit between two crashed cars: the harder the hit and the more a car is worn, the more likely it begins to smoke or burn
// (0xF0 in pointMask: all its fire points). In a hit of a racer with a big traffic vehicle (`traffic`), one kind of it (id
// 0x77042838671E0800, HEVYCAR29) may blow up (ExplodeVehicle); the chance is higher for a harder hit, near its middle and from
// the side. Otherwise the car that hit the big vehicle (`other`: a racer's or an ordinary traffic car) may blow up
// (IgniteVehicle), the likelier the more it is worn.
// The factors behind a hit's strength are 1 / (greatest - least): from 5000 to 30000 (4e-05), 20000 to 60000, 2400 to 20000 and
// 10000 to 60000.
// The box corners must be copied through .v. Either car can be a racer's, of which only the members up to +0x1360 and those
// of CVehicle may be read.
void __stdcall HandleCrashingVehicleVehicleCollision(CRandom *rng, CSlotContact *hit)
{
    char typeA = hit->a->type;
    bool aIsRacer = typeA == SLOTTYPE_PLAYER_CAR || typeA == SLOTTYPE_AI_CAR || typeA == SLOTTYPE_NETWORK_CAR;
    char typeB = hit->b->type;
    bool bIsRacer = typeB == SLOTTYPE_PLAYER_CAR || typeB == SLOTTYPE_AI_CAR || typeB == SLOTTYPE_NETWORK_CAR;
    CPoolCar *carA = (CPoolCar *)hit->a->obj;
    CPoolCar *carB = (CPoolCar *)hit->b->obj;
    CPoolCar *traffic, *other;
    float hardness, wornness;
    // Smoke or fire, for a racer's car and an ordinary traffic car.
    if (hit->strength > krSmallHitEnergyMin) {
        float chance = (hit->strength - krSmallHitEnergyMin) * 4e-05f;
        if (aIsRacer || ((1 << carA->m_type) & TRAFFICMASK_CAR)) {
            if (CrashRand(rng, carA->m_damage->fx.totalWear - 0.5f) && CrashRand(rng, chance))
                carA->m_damage->pointMask |= 0xF0;
        }
        if (bIsRacer || ((1 << carB->m_type) & TRAFFICMASK_CAR)) {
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
        if ((ma & TRAFFICMASK_BIG) == 0 || ((1 << carB->m_type) & TRAFFICMASK_CAR) == 0) {
            if (((1 << carB->m_type) & TRAFFICMASK_BIG) == 0)
                return;
            if ((ma & TRAFFICMASK_CAR) == 0)
                return;
            other = carA;
        } else {
            other = carB;
        }
        hardness = (hit->strength - krTrafficHitEnergyMin) * 2.5e-05f;
        wornness = (other->m_damage->fx.totalWear - 0.5f) * 2.0f;
        goto tail;                              // past the test of the vehicle that blows up, which is for racers only
    } else {
        traffic = carA;
        other = carB;
    }
    if (((1 << traffic->m_type) & TRAFFICMASK_BIG) == 0)
        return;
    if (g_trafficCarIds[traffic->m_modelIndex] == 0x77042838671E0800ULL) {
        float speed = other->m_speed;
        if (speed > krFastHitSpeed && hit->strength > krFastHitEnergyMin) {
            float hitShare = (hit->strength - krFastHitEnergyMin) * 5.6818182e-05f;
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
            // The mean of four terms: near the middle, from the side, and the strength of the hit twice.
            float chance = ((1.0f - (1.0f / ((box.hi.z - box.lo.z) * 0.475f)) * fromMiddle) + (1.0f - along * 2.0f) + f2 + f1) * 0.25f;
            if (g_game.IsCrashMode())
                chance *= krCrashModeExplodeScale;
            if (rng->Float() < chance) {
                ExplodeTrafficCall(traffic, &box.hi, rng, rel.z);
                if (!g_game.IsCrashMode())
                    return;
                if (g_onlineStage)
                    return;
                ((CVehicle *)other)->m_lastExplosionTime = g_worldTime;
                return;
            }
        }
    }
    hardness = (hit->strength - krHitEnergyMin) * 2e-05f;
    wornness = (other->m_damage->fx.totalWear - krIgniteMinWear) * 1.6666666f;
tail:
    if ((other->m_damage->pending & DAMAGEFX_BURNT) == 0 && CrashRandMix(rng, wornness, hardness))
        IgniteVehicle((const CPartVec3 *)&hit->point, (CVehicle *)other);
}

// FUNCTION: 0x0010ec10
// Blows a traffic car up. In the crash modes also a shock wave that pushes the cars around it, a message to the other players
// and a kick up, at its front, middle or rear by where it was hit (`hitZ`, from the middle of the box; `boxMax` = its front
// corner); a trailer comes off its truck, whose rear is kicked up if the trailer's front was hit.
void CPoolCar::ExplodeVehicle(const CVec4 *boxMax, int unused, float hitZ, bool noNet)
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
        } else if (hitZ > boxMax->z * krEndHitShare) {
            buf = kPartAxisY;
            ((CSlotCar *)this)->FireAirRamWithDirection(RAM_FRONT, 0.5f, &buf);
            if (m_isTrailer) {
                buf = kPartAxisY;
                ((CSlotCar *)m_towPartner)->FireAirRamWithDirection(RAM_REAR, 0.5f, &buf);
            }
        } else if (hitZ > boxMax->z * -krEndHitShare) {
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
void HandleCrashingVehicleWorldCollision(CB3CrashActionDirector *table, CVehicle *car)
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
