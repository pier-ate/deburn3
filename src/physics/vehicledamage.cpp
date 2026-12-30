// Damage to a car from outside a collision (0x127080-0x127340): one hit at a point of its box (0x1270D0), or hits on five
// of its sides (0x127180), for example when it blows up.
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/randomfloat.h"
#include "core/inobject.h"
#include "core/defs.h"
#include "vehicle/carentity.h"
#include "game/racers.h"
#include "traffic/carview.h"
#include "vehicle/poolcar.h"
#include "vehicle/entitytable.h"        // SLOTTYPE_
#include "core/matrix.h"
#include "core/rdataconst.h"

// The file's own constant.
const float krDebrisValueA = 0.1f;                                      // no reader found, the meaning is not known

// The original file has this constant too, but where it reads it is not known. This function only keeps it.
inline float UnplacedConstants379(float r) { return r * krDebrisValueA; }

// Traffic vehicles' ids, by traffic index (CCarEntity +0x242A).
#define g_trafficCarIds IN_OBJECT(g_world, 0x39170, CgsID (*)[])  // 0x00647B70

// FUNCTION: 0x00127080
// The id of the vehicle's model: the racer's for player, AI and network cars, that of the model for a crashed traffic car,
// 0 for anything else.
CgsID VehicleIdOf(const CCarEntity *car)
{
    char driver = car->m_driverKind;
    if (driver == DRIVERKIND_TRAFFIC || driver == DRIVERKIND_TRAFFIC_5)
        return g_trafficCarIds[((const CPoolCar *)car)->m_modelIndex];
    if (driver == DRIVERKIND_LOCAL || driver == DRIVERKIND_AI || driver == DRIVERKIND_NETWORK)
        return car->m_racer->progress.CarId();
    return 0;
}

// 0x12FA40 (partdamage.cpp): one hit on the car's parts. `dist` is the strength of the hit, damageCause an EDamageCause
// (physics/cardamage.h).
void __stdcall ImpactVehicleDeform(SCarDamage *damage, int trafficType, SCarPartFx *block, CCarView *car, SCarDefinition *def,
                                CgsID owner, int slotType, int damageCause, const CVec4 *pos, const CVec4 *dir,
                                float dist, bool atOnce);

// A 3-vector local; must be aligned to 16 bytes.
struct __declspec(align(16)) CVec3A : CVec3 { CVec3A(float a, float b, float c) : CVec3(a, b, c) {} };

// FUNCTION: 0x001270d0
// Applies one hit of the strength `dist` to the car's parts, at a point given as fractions (a) of its box, 0 = the smallest corner,
// 1 = the greatest, and in the direction dir; both are taken to world space by the car's matrix.
void CCarView::HitAtBoxPoint(const CVec3 &a, const CVec3 *dir, float dist)
{
    CVec4 *lo = &m_boxMin;
    CVec4 *hi = &m_boxMax;
    CVec4 d;
    CVec4 local;
    local.v = _mm_add_ps(lo->v, _mm_mul_ps(((const CVec4 *)&a)->v, _mm_sub_ps(hi->v, lo->v)));
    CVec4 pos;
    CMatrix *mat = m_matrix;
    pos = TransformPoint(*mat, local);
    d = TransformDirection(*m_matrix, *(const CVec4 *)dir);
    CgsID owner = VehicleIdOf((const CCarEntity *)this);
    if (owner != 0)     // 0xC: no traffic type; the last 1: all at once
        ImpactVehicleDeform(m_damage, 0xC, &m_damage->fx, this, m_def, owner, SLOTTYPE_PLAYER_CAR, DAMAGECAUSE_WORLD, &pos, &d, dist, 1);
}

// FUNCTION: 0x00127180
// Hits the car very hard on five of its sides (all but the bottom), so that all its parts are damaged. (sic) At the rear and on
// one side it uses -1 for the smallest corner, which is 0: those two points lie a whole car outside the car.
void CCarView::HitAllSides()
{
    float d = 1000000.0f;                   // the strength
    {
        CVec3A dir(0.0f, -1.0f, 0.0f); CVec3A a(0.5f, 1.0f, 0.5f);
        HitAtBoxPoint(a, &dir, d);
    }
    {
        CVec3A dir(0.0f, 0.0f, -1.0f); CVec3A a(kPoint8, kPoint8, 1.0f);
        HitAtBoxPoint(a, &dir, d);
    }
    {
        CVec3A dir(0.0f, 0.0f, 1.0f); CVec3A a(kFifth, kFifth, -1.0f);
        HitAtBoxPoint(a, &dir, d);
    }
    {
        CVec3A dir(-1.0f, 0.0f, 0.0f); CVec3A a(1.0f, kFifth, kPoint9);
        HitAtBoxPoint(a, &dir, d);
    }
    {
        CVec3A dir(1.0f, 0.0f, 0.0f); CVec3A a(-1.0f, kFifth, kTenth);
        HitAtBoxPoint(a, &dir, d);
    }
}
