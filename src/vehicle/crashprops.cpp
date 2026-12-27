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
#include "vehicle/surfaces.h"
#include "net/netsession_min.h"
#include "gamemodes/offlinemodes.h"
#include "audio/sound3d.h"
#include "game/raceobj.h"
#include "app/racetask.h"
#include "vehicle/netsnapshot.h"
#include "core/conv.h"
#include "vehicle/vehiclesim.h"
#include "debug/entitymgr.h"
#include "race/flowrecord.h"
#include "fx/fxtypes.h"
#include "audio/trackaudio.h"
#include "core/maths.h"

// The file's own constants, in the original's order. Keep their names: they decide where some of them are stored.
const float krBombTime          = 15.0f;
const float krBombTime50Hz      = 17.0f;
const float krShortBombTime     = 3.0f;
const float krBombShare         = 0.25f;
const float krCornerShare       = 0.3f;
const float krBreakUpMph        = 130.0f;
const float krMaxBreakUpScale   = 2.0f;
const float krHitEnergyMin      = 10000.0f;
const float krHitEnergyMax      = 60000.0f;
const float krHitFlatMin        = 0.4f;
const float krHitFull           = 1.0f;
const float krFastHitSpeed      = 31.286112f;
const float krFastestHitSpeed   = 62.572224f;
const float krFastHitEnergyMin  = 2400.0f;
const float krFastHitEnergyMax  = 20000.0f;
const float krPartFlatMin       = 0.5f;
const float krSteerDamping      = 0.95f;
const float krHitScoreScale     = 8.0f;
const float krPartEnergyMin     = 20000.0f;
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
const float krSideHitShare      = 0.3f;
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

void __stdcall ClearCrashingBodies(CEntityTable *table, int index);     // 0x00114D10 (surfaces.cpp)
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
CVec4 CCrashProp::GetVec() const
{
    return m_direction;
}

// FUNCTION: 0x0010c550
// Must be `extern inline`.
extern inline __declspec(noinline) bool CrashKindIsLow(const unsigned char *kind)
{
    return *kind == 2 || *kind == 0 || *kind == 1;
}

// FUNCTION: 0x0010c570
bool CrashPairBytesSet(const unsigned char *x)
{
    return x[0x19] != 0 && x[0x18] != 0;
}

// FUNCTION: 0x0010c590
bool CrashPairPtrsSet(const int *x)
{
    return x[3] != 0 && x[5] != 0;
}

// FUNCTION: 0x0010c5b0
void CNetSession::SendExplodedTraffic(unsigned char b)
{
    struct CPlayerInput { char pad[0x4D9C]; unsigned char m_4d9c; char pad4d9d[3]; int m_4da0; };
    for (int i = 0; i < m_numPlayers; i++) {
        CPlayerInput *p = (CPlayerInput *)m_players[i];
        if (p) {
            p->m_4da0 = 5;
            p->m_4d9c = b;
        }
    }
}

// The interface at g_session+0x1B8 (the game-mode object); only slot 40 (+0xA0) is called here.
struct CSessionMode
{
    virtual void S00(); virtual void S01(); virtual void S02(); virtual void S03();
    virtual void S04(); virtual void S05(); virtual void S06(); virtual void S07();
    virtual void S08(); virtual void S09(); virtual void S10(); virtual void S11();
    virtual void S12(); virtual void S13(); virtual void S14(); virtual void S15();
    virtual void S16(); virtual void S17(); virtual void S18(); virtual void S19();
    virtual void S20(); virtual void S21(); virtual void S22(); virtual void S23();
    virtual void S24(); virtual void S25(); virtual void S26(); virtual void S27();
    virtual void S28(); virtual void S29(); virtual void S30(); virtual void S31();
    virtual void S32(); virtual void S33(); virtual void S34(); virtual void S35();
    virtual void S36(); virtual void S37(); virtual void S38(); virtual void S39();
    virtual bool IsReplayLike();        // slot 40 (+0xA0)
};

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
    table->m_0d = false;
    for (int i = 0; i < 6; i++) {
        table->slots[i].quadrant = 0; table->slots[i].kind = 0; table->slots[i].quadA = 0;
        table->slots[i].edgeA = 0; table->slots[i].quadB = 0; table->slots[i].edgeB = 0;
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
    if (table->m_598 == 0)
        table->m_598 = 1;
    table->m_0e = false;
    table->m_seedB = 0x2B9D6F8;
    table->m_seedA = (int)0xFD462907;
    return true;
}

// ---- 0x10CD10 ----
// 0x0012B390 (partdamage.cpp): called with the racer's record at +0x390.
void __stdcall BlendPartSkin(void *record);
// A slot car as the crash-prop update reads it: velocity, contact vectors, the matrix, wheel flags.
struct SPropCar
{
    char       pad000[0xB0];
    CVec4      m_velocity;                    // +0xB0 (w lane = speed, +0xBC)
    CVec4      m_direction;                    // +0xC0
    CVec4      m_angVelocity;                    // +0xD0
    char       padE0[0x204 - 0xE0];
    CMatrix   *m_matrix;                // +0x204
    char       pad208[0x870 - 0x208];
    struct { char pad00[0x63]; char m_63; char pad64[0xC0 - 0x64]; } m_wheels[4];   // +0x870
    char       padB70[0x1169 - 0xB70];
    signed char m_numWheels;            // +0x1169
};

// FUNCTION: 0x0010cd10
// Extra kicks for a racer's crashed car while it slides on its wheels (three or more touching for over 0.1 s), each kind
// once per crash: a random one along its length or round its up axis if it still drives straight and fast, or a roll if
// it slides sideways. Not in the game modes with number 6 or state 3 to 5.
void __stdcall UpdateCrashingRaceCar(int index, CRecordTable *table, int unused, float dt)
{
    CONV_STACK(table);
    CONV_STACK(unused);
    BlendPartSkin((char *)g_raceState.racers[index] + 0x390);
    SPropCar *car = (SPropCar *)g_slotCars[index].car;
    CMatrix *m = car->m_matrix;
    int bare = 0;
    for (int w = 0; w < car->m_numWheels; w++) {
        if (!car->m_wheels[w].m_63)
            bare++;
    }
    if (bare <= 2)
        table->rec[index].f[6] = table->rec[index].f[6] + dt;
    else
        table->rec[index].f[6] = 0.0f;
    CVec4 vel;
    vel = car->m_velocity;
    CVec4 contact = car->m_direction;
    if (table->rec[index].f[6] > 0.1f) {
        if (g_session) {
            CB3StageLogic *mode = *(CB3StageLogic **)((char *)g_session + 0x1B8);
            if (mode) {
                if (mode->GetOfflineGameModeType() == 6)
                    return;
                if (mode->GetOnlineGameModeType() == 3)
                    return;
                if (mode->GetOnlineGameModeType() == 4)
                    return;
                if (mode->GetOnlineGameModeType() == 5)
                    return;
            }
        }
        float f = Sqrt(Abs(m->row[0].Dot(vel)));
        float angle = AngleBetween(&m->row[2], &contact);
        if (20.0f > angle) {
            CVec4 d0 = car->m_angVelocity;
            float len = d0.Length();
            if (1.0f > len && *(int *)&table->rec[index].f[4] == 0 && car->m_velocity.w > 25.0f) {
                if (car->m_velocity.w > 50.0f) {
                    CVec4 v = car->m_angVelocity;
                    int kind = 0x20;
                    if (!(0.0f > v.y))
                        kind = 0x40;
                    float amount = ClampF(table->m_rng.Float() * 1.2f, 0.6f, 1.2f);
                    ((CCarView *)car)->FireAirRam(kind, amount, 0);
                    *(int *)&table->rec[index].f[4] = 1;
                    return;
                }
                float dp = m->row[2].Dot(contact);
                int kind = 1;
                // ONLY-MATCHING: the second half of the test says the same as the first, but must stay.
                if (!(0.0f > dp) && !(dp < 0.0f))
                    kind = 2;
                float amount = ClampF(table->m_rng.Float() * 3.0f, 1.8f, 3.0f);
                ((CCarView *)car)->FireAirRam(kind, amount, 0);
                *(int *)&table->rec[index].f[4] = 1;
                return;
            }
        }
        if (f > 15.0f && *(int *)&table->rec[index].f[5] == 0) {
            float k = (f - 14.0f) * 0.1f;
            float side = m->row[0].Dot(contact);
            table->m_rng.Int();
            float amount = ClampF((1.0f / k) * ((float)(unsigned)table->m_rng.a * g_breakerRandScale * 1.4f + 1.0f), 0.7f, 1.4f);
            if (side > 0.5f)
                ((CSlotCar *)car)->FireAirRamWithDirection(8, amount, (char *)car->m_matrix + 0x10);
            else if (-0.5f > side)
                ((CSlotCar *)car)->FireAirRamWithDirection(4, amount, (char *)car->m_matrix + 0x10);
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
// twice) while the car still moves or f[2] has not run out, and ends the crash at zero (0x114D10). Then updates the mark
// of every traffic car.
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
    bool skip;
    if (!g_session) {
        skip = false;
    } else {
        CB3StageLogic *mode = *(CB3StageLogic **)((char *)g_session + 0x1B8);
        if (!mode) {
            skip = false;
        } else {
            if (mode->GetOfflineGameModeType() == 6 || mode->GetOnlineGameModeType() == 3 || mode->GetOnlineGameModeType() == 4 || mode->GetOnlineGameModeType() == 5)
                skip = true;
            else
                skip = false;
        }
    }
    float t = dt;
    float step = t;
    for (int i = 0; i < numRacers; i++) {
        if ((&tbl->rec[i])->f[0] > 0.0f) {
            CRacer *racer = g_raceState.racers[i];
            SCarBody *car = (SCarBody *)g_slotCars[i].car;
            ((CPartDyn *)((char *)car->damage + 0x300))->Update();
            (&tbl->rec[i])->f[0] = t = (&tbl->rec[i])->f[0] - step;
            if ((&tbl->rec[i])->f[2] > 0.0f)
                (&tbl->rec[i])->f[2] = ((&tbl->rec[i])->f[2]) - dt;
            if (!skip) {
                if (t <= 0.5f) {
                    if (!((char *)tbl)[0xD]) {
                        if (!((&tbl->rec[i])->f[1] < 2.0f) || (!((&tbl->rec[i])->f[2] > 0.0f) && !(car->vel.w > 5.0f) && !(CVec4(car->angVel).Length() > 1.0f))) {
                            if (racer->progress.kind == 0) {
                                *((char *)table + 0xD) = 1;
                                *((char *)&g_trackAudio + 0x8DD) = 1;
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
        while (i < g_hudCarCount) {
            UpdateCrashingTraffic((CFlowCarView *)g_flowCars[i], &table->marks[i], (CRandom *)table, dt);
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
static __forceinline CVec4 FlowPredict(const CFlowCarView *c, float t)
{
    float s = t;
    CVec4 r;
    r.v = _mm_add_ps(c->m_matrix->row[3].v, _mm_mul_ps(c->m_vel.v, _mm_load1_ps(&s)));
    return r;
}
// FUNCTION: 0x0010d490
// One step of a traffic car near a crash. A car with a target (mark->target) steers by its angle to where the target will be
// in a second, a little at random, and keeps up its speed; once it is close or has turned away too far it lets go of the
// target and is thrown into a spin (or its trailer is). Any other car that slides sideways for over half a second is
// rolled over, once.
void __stdcall UpdateCrashingTraffic(CFlowCarView *car, CFlowMark *mark, CRandom *rng, float dt)
{
    CONV_STACK(rng);
    // 0x0041A4B0: speed to keep, the two steer steps, steer limit. Must not be const.
    static float g_flowTune[4] = { 40.0f, 1.0f, 0.5f, 10.0f };
    if (car->m_isTrailer)
        return;
    CMatrix *m = car->m_matrix;
    CFlowCarView *target = (CFlowCarView *)mark->target;
    if (target && car->m_follow == 1) {
        CVec4 d = FlowPredict(target, 1.0f);
        d -= m->row[3];
        float dist = FlowDot(&m->row[2], d);
        float angle = SignedAngleAbout(&d, &m->row[2], &m->row[1]);
        if (angle > 180.0f)
            angle -= 360.0f;
        float a = (rng->Float() - 0.5f) * 10.0f + angle;
        float nv;
        float maxSteer = g_flowTune[3];         // must be a local
        CONV_EXPOSE(a);                         // ONLY-MATCHING: `a` must be read again for each test
        if (dist < 15.0f) {
            if (a > 0.0f && car->m_steer < maxSteer)
                nv = car->m_steer + g_flowTune[1];
            else if (a < 0.0f && 0.0f - maxSteer < car->m_steer)
                nv = car->m_steer - g_flowTune[1];
            else
                nv = car->m_steer * krSteerDamping;
        } else if (Abs(a) > 10.0f) {
            if (a > 0.0f && 0.0f - maxSteer < car->m_steer)
                nv = car->m_steer - g_flowTune[2];
            else if (a < 0.0f && car->m_steer < maxSteer)
                nv = car->m_steer + g_flowTune[2];
            else
                nv = car->m_steer * krSteerDamping;
        } else
            nv = car->m_steer * krSteerDamping;
        car->m_steer = nv;
        float half = (maxSteer - Abs(nv)) / maxSteer * 0.5f;   // must be a local
        float k = half + 0.5f;
        float speed = car->m_vel.w;
        if (speed < g_flowTune[0]) {
            float lim = g_flowTune[0] - speed;
            if (k * 0.5f < lim)
                lim = k * 0.5f;
            CVec4 v = car->m_up;
            v = v * (lim + speed);
            ((CVehicle *)car)->SetVelocity(v);
        }
        if (mark->thrown)
            return;
        if (car->m_towed) {
            if (!(dist < 15.0f))                // must not be `dist >= 15.0f`
                return;
            car->m_follow = 0;
            mark->target = 0;
            float r1 = rng->Float() - 0.5f;
            float r2 = rng->Float();
            float f = r2 * 0.4f;
            if (r1 < 0.0f)
                f = f * -1.0f;
            ((CSlotCar *)car->m_towed)->FireAirRamWithDirection(0x40, f, ((CFlowCarView *)car->m_towed)->m_matrix);
            mark->thrown = true;
            mark->rolled = true;
            return;
        }
        if (!(Abs(a) > 75.0f) && !(dist < 15.0f))
            return;
        car->m_follow = 0;
        mark->target = 0;
        float f = rng->Float();
        f = f * 0.25f;                          // must be its own statement
        if (car->m_steer > 0.0f)
            f = f * -1.0f;
        ((CSlotCar *)car)->FireAirRamWithDirection(0x40, f, car->m_matrix);
        mark->thrown = true;
        return;
    }
    float timer;
    bool allOn = true;
    for (int w = 0; w < car->m_numWheels; w++)
        if (car->m_wheels[w].m_flag == 0)
            allOn = false;
    if (allOn == true)
        timer = mark->slideTime + dt;
    else
        timer = 0.0f;
    mark->slideTime = timer;
    if (!mark->rolled && timer > 0.5f) {
        CVec4 v(car->m_vel.v);
        float s = Abs(m->row[0].Dot(v));
        if (s > 5.0f) {
            float angle = SignedAngleAbout(&v, &m->row[2], &m->row[1]);
            if (angle > 180.0f)
                angle -= 360.0f;
            float amp = ClampF(s * 0.05f, 0.4f, 1.0f);
            if (angle > 60.0f && angle < 120.0f) {
                ((CSlotCar *)car)->FireAirRamWithDirection(4, amp, &car->m_matrix->row[1]);
                mark->rolled = true;
                return;
            }
            if (angle < -60.0f && angle > -120.0f) {
                ((CSlotCar *)car)->FireAirRamWithDirection(8, amp, &car->m_matrix->row[1]);
                mark->rolled = true;
            }
        }
    }
}
#pragma inline_depth()

// FUNCTION: 0x0010d9e0
// Where a contact point (in the car's space) lies on the car's box, seen from above: the side (*quadrant: 0 = +z, 1 = -z,
// 2 = -x, 3 = +x) and the corner (*edge: 1 to 4, 0 = no corner).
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
bool __stdcall DebugCrashEffect(int flags, const CVec4 *pts, SCrashModeObj *obj, CCarView *car, CMatrix *m)
{
    CONV_STACK(obj);
    switch (obj->m_mode) {
    case 1: {
        float v = obj->m_ramFrontCorner;
        car->FireAirRam(flags | 1, v, 0);
        ((CSlotCar *)car)->FireAirRamWithDirection(0x10, v, (char *)car->m_matrix + 0x10);
        return true;
    }
    case 2: {
        float v = obj->m_ramBackCorner;
        car->FireAirRam(flags | 2, v, 0);
        ((CSlotCar *)car)->FireAirRamWithDirection(0x10, v, (char *)car->m_matrix + 0x10);
        return true;
    }
    case 3: {
        float v = obj->m_ramSide;
        car->FireAirRam(flags, v, 0);
        ((CSlotCar *)car)->FireAirRamWithDirection(0x10, v, (char *)car->m_matrix + 0x10);
        return true;
    }
    case 4: {
        float v = obj->m_ramFront;
        car->FireAirRam(1, v, 0);
        ((CSlotCar *)car)->FireAirRamWithDirection(0x10, v, (char *)car->m_matrix + 0x10);
        return true;
    }
    case 5: {
        float v = obj->m_ramBack;
        car->FireAirRam(2, v, 0);
        ((CSlotCar *)car)->FireAirRamWithDirection(0x10, v, (char *)car->m_matrix + 0x10);
        return true;
    }
    case 6: {
        CVec4 q, p;
        float dx = pts[0].x - pts[1].x;
        float dy = pts[0].y - pts[1].y;
        q.y = dy;
        q.x = dx;
        q.z = dx;
        p.x = 0.0f;
        p.y = 0.0f;
        p.z = pts[0].x;
        p.v = TransformPoint(*m, p).v;
        car->ApplyRamp(&q, &p, &m->row[2]);
        return true;
    }
    }
    return false;
}
#pragma inline_depth()

// FUNCTION: 0x0010dca0
void __stdcall StartCrashOfRaceCar(void *table, CSlotCar *car, int slot, int zeroB, int zeroA)
{
    CONV_STACK(car);
    CSessionMode *mode = *(CSessionMode **)((char *)g_session + 0x1B8);
    if (!mode->IsReplayLike()) {
        if (g_session) {
            void *m = *(void **)((char *)g_session + 0x1B8);
            if (m == (char *)&g_game + 0x2DB54 || m == (char *)&g_game + 0x2DC04 || m == g_modeA)
                goto usePlayerSlot;
        }
        car->StartRaceCarCrashing(table, zeroB, slot, zeroA);
        return;
    }
usePlayerSlot:
    car->StartRaceCarCrashing(table, zeroB, *(signed char *)(*(char **)((char *)car + 0x13F4) + 0x19BC), zeroA);
}
template <class T> static inline T &CrashAt(const void *p, int off) { return *(T *)((char *)p + off); }

// The game mode's virtual slot 18 (+0x48) and the car's slot 2 (+8: CVehicle::StartCrashing, or 0x118E30 for the
// player's car), as 0x10DD20 calls them.
struct IMvpCrashMode
{
    virtual void S0(); virtual void S1(); virtual void S2(); virtual void S3(); virtual void S4();
    virtual void S5(); virtual void S6(); virtual void S7(); virtual void S8(); virtual void S9();
    virtual void S10(); virtual void S11(); virtual void S12(); virtual void S13(); virtual void S14();
    virtual void S15(); virtual void S16(); virtual void S17();
    virtual void S18(void *car, void *crash);
};
struct IMvpCrashCar
{
    virtual void S0(); virtual void S1();
    virtual void S2(int slot, void *crash);
};
struct IMvpCrashFlow
{
    virtual void S0(); virtual void S1(); virtual void S2();
    virtual void Slot3(int what, void *arg);
};

// One racer slot's crash record in the crash table (g_crashActionDirector + 0x110 + slot * 0x3C).
struct SMvpCrashRec
{
    int   quadrant;     // +0x00 0..3 from the signs of the two local contact z
    int   kind;         // +0x04 crash kind: 1..10 car pairs, 0xB wall, 0xC another slot's record
    int   quadA;        // +0x08 FindBoxSide of the own box
    int   edgeA;        // +0x0C
    int   quadB;        // +0x10 FindBoxSide of the other box
    int   edgeB;        // +0x14
    char  side;         // +0x18 hit at 45..135 degrees to the other's heading
    char  hard;         // +0x19 the other is of type 3/4/5/8/11
    char  fast;         // +0x1A over 130 mph
    char  pad1B;
    int   otherType;    // +0x1C
    float time;         // +0x20 crash time left (0x10D1C0 counts it down, then 0x114D10)
    float f24;          // +0x24
    char  pad28[4];
    float f2C;          // +0x2C 0.25
    int   i30;          // +0x30
    int   i34;          // +0x34
    float f38;          // +0x38
};
// The crash table's per-slot records. Must be indexed as an array of this type.
struct SMvpCrashTable
{
    char         pad000[0x110];
    SMvpCrashRec recs[1];   // +0x110, one per slot
};

// FUNCTION: 0x0010dd20 ?StartRaceCarCrashing@CSlotCar@@
// The crash start of a racer's car (zeroB = the contact pair with another car, or 0; zeroA = the crash). Tells the
// game mode (slot 18) and the car (slot 2: crashed state, flow message 0x15, jolt), then fills the slot's crash
// record: a car pair (pair != 0) picks a kick from the contact quadrants (FireAirRam + FireAirRamWithDirection up the car), a
// wall hit (pair == 0) kicks a head-on car (fwd . wall normal < -0.707) twice by table+0x590. Then the crash time
// (3 s in a race) and message 0x13 to the player's flow (the crash camera and HUD).
void CSlotCar::StartRaceCarCrashing(void *table, int zeroB, int slot, int zeroA)
{
    char *c = (char *)this;
    if (CrashAt<char>(c, 0x210) || slot == -1)
        return;
    bool replay = g_game.IsCrashMode();
    char *racer = CrashAt<char *>(c, 0x13F4);
    (*(IMvpCrashMode **)((char *)g_session + 0x1B8))->S18(c, (void *)zeroA);
    ((IMvpCrashCar *)c)->S2(slot, (void *)zeroA);
    SMvpCrashRec *rec = &((SMvpCrashTable *)table)->recs[slot];
    rec->kind = 0;
    if (CrashAt<signed char>(racer, 0x19BC) != slot) {
        if (CrashAt<int>(racer, 0x1920) != 0)
            return;
        rec->kind = 0xC;
        ((IMvpCrashFlow *)&g_playerFlows[CrashAt<int>(racer, 0x27D0)])->Slot3(0x13, rec);
        return;
    }
    if (((SMvpCrashTable *)table)->recs[slot].time > g_k3B16E0)     // must not be rec->time
        return;
    CrashAt<char>(table, 0xD) = 0;
    char *r2 = CrashAt<char *>(c, 0x13F4);
    bool player = r2 && CrashAt<int>(r2, 0x1920) == 0;
    float b;        // the kick strength (must be one variable); unset if the quadrant is out of range, in the original too
    char *pair = (char *)zeroB;
    if (pair) {
        CMatrix *m = CrashAt<CMatrix *>(c, 0x204);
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
            la = TransformPoint(inv, *(const CVec4 *)pair);
#pragma inline_depth()
        }
        {   // this block must end at the last use of lb
            CVec4 lb;       // the contact point in the other car's space
            mb = CrashAt<CMatrix *>(CrashAt<char *>(pair, 0x28), 4);
            fwdB = &mb->row[2];
            {
                CMatrix inv;
                inv = *mb;
                NormaliseLook(&inv);
#pragma inline_depth(0)
                lb = TransformPoint(inv, *(const CVec4 *)pair);
#pragma inline_depth()
            }
            boxB = CrashAt<const CVec4 *>(CrashAt<char *>(pair, 0x28), 8);
            FindBoxSide(&la, CrashAt<const CVec4 *>(CrashAt<char *>((char *)zeroB, 0x24), 8), &rec->quadA, &rec->edgeA);
            FindBoxSide(&lb, boxB, &rec->quadB, &rec->edgeB);
            rec->side = 0;
            if (la.z > 0.0f) {
                float ang = AngleBetween(fwd, fwdB);
                if (ang > 45.0f && 135.0f > ang)
                    rec->side = 1;
            }
            if (CrashAt<float>(c, 0xBC) * 2.2369363f > krBreakUpMph)
                rec->fast = 1;
            else
                rec->fast = 0;
            flags = 4;
            if (!(la.x > 0.0f))
                flags = 8;
            char *hullB = CrashAt<char *>((char *)zeroB, 0x28);
            char ty = *hullB;
            if (ty == 4)
                rec->otherType = CrashAt<int>(CrashAt<char *>(hullB, 0xC), 0x2420);
            else if (ty == 3)
                rec->otherType = CrashAt<signed char>(CrashAt<char *>(hullB, 0xC), 0x173);
            else
                rec->otherType = 1;
            int k = rec->otherType;
            if (k == 3 || k == 4 || k == 5 || k == 8 || k == 11)
                rec->hard = 1;
            else
                rec->hard = 0;
            if (la.z > 0.0f) {
                if (lb.z > 0.0f)
                    rec->quadrant = 0;
                else
                    rec->quadrant = 1;
            } else {
                if (lb.z > 0.0f)
                    rec->quadrant = 2;
                else
                    rec->quadrant = 3;
            }
        }
        char *t = (char *)table;
        CRandomGen *rng = (CRandomGen *)t;
        if (DebugCrashEffect(flags, boxB, (SCrashModeObj *)t, (CCarView *)c, mb))
            goto tail;
        if (player && 120.0f > CrashAt<float>(c, 0xBC) * 2.2369363f && (rng->Next() & 3) == 0)
            goto tail;
        {
            CVec4 v = ((const CCrashProp *)c)->GetVec();
            if (CrashPairBytesSet((const unsigned char *)rec)) {
                b = CrashAt<float>(t, 0x580);
                ((CCarView *)c)->FireAirRam(flags | 2, b, 0);
                FireAirRamWithDirection(0x10, b, &CrashAt<CMatrix *>(c, 0x204)->row[1]);
                rec->kind = 1;
                goto tail;
            }
            if (50.0f > CrashAt<float>(c, 0xBC) && (unsigned)rng->Next() % 5 == 0 && fwd->Dot(v) > 0.9f) {
                flags = 0.0f > fwd->Dot(v) ? 1 : 2;
                float s = ((CRandom *)t)->Float();
                b = ClampF(s + s, 1.0f, krMaxBreakUpScale);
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
        if (CrashPairPtrsSet((const int *)rec)) {
            b = CrashAt<float>(t, 0x584);
            ((CCarView *)c)->FireAirRam(flags, b, 0);
            FireAirRamWithDirection(0x10, b, &CrashAt<CMatrix *>(c, 0x204)->row[1]);
            rec->kind = 3;
            goto tail;
        }
        switch (rec->quadrant) {
        case 0:
        case 3:
            if (!rec->hard && (rng->Next() & 1)) {
                b = CrashAt<float>(t, 0x584);
                rec->kind = 4;
            } else {
                b = CrashAt<float>(t, 0x57C);
                if (rec->fast) {
                    flags |= 2;
                    rec->kind = 5;
                } else {
                    flags = 1;
                    rec->kind = 6;
                }
            }
            break;
        case 1:
            if (!rec->hard && (rng->Next() & 1)) {
                b = CrashAt<float>(t, 0x57C);
                flags |= 1;
                rec->kind = 7;
            } else if (rec->fast) {
                b = CrashAt<float>(t, 0x57C);
                flags |= 1;
                rec->kind = 8;
            } else {
                b = CrashAt<float>(t, 0x580);
                flags |= 2;
                rec->kind = 9;
            }
            break;
        case 2:
            b = CrashAt<float>(t, 0x580);
            flags |= 2;
            rec->kind = 10;
            break;
        }
        if (100.0f > CrashAt<float>(c, 0xBC) * 2.2369363f)
            b = CrashAt<float>(t, 0x594) * b;
        ((CCarView *)c)->FireAirRam(flags, b, 0);
        FireAirRamWithDirection(0x10, b, &CrashAt<CMatrix *>(c, 0x204)->row[1]);
    } else {
        CCrashState st;
        ((const CCrashState *)(c + 0x160))->CopyTo(&st);
        CMatrix *m = CrashAt<CMatrix *>(c, 0x204);
        if (-0.70710677f > st.b.Dot(m->row[2])) {
            b = CrashAt<float>(table, 0x590);
            FireAirRamWithDirection(2, b, &m->row[1]);
            FireAirRamWithDirection(0x10, b, &CrashAt<CMatrix *>(c, 0x204)->row[1]);
        }
        rec->kind = 0xB;
    }
tail:
    if (CrashAt<int>(racer, 0x1920) == 2) {
        rec->time = replay ? 15.0f : 7.0f;
        rec->f2C = krBombShare;
        rec->f38 = 0.0f;
        rec->i30 = 0;
        rec->i34 = 0;
        rec->f24 = 2.0f;
    } else {
        float tm;
        if (replay)
            tm = g_game.Is390() ? krBombTime50Hz : krBombTime;
        else
            tm = krShortBombTime;
        rec->time = tm;
        rec->f2C = krBombShare;
        rec->f38 = 0.0f;
        rec->i30 = 0;
        rec->i34 = 0;
        rec->f24 = 0.0f;
    }
    if (CrashAt<int>(racer, 0x1920) == 0)
        ((IMvpCrashFlow *)&g_playerFlows[CrashAt<int>(racer, 0x27D0)])->Slot3(0x13, rec);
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

// FUNCTION: 0x0010e580
void StartTrafficCrashing(CRecordTable *table, ICrashSlotOwner *owner, int index)
{
    owner->ResetSlot(index, 0);
    table->rec[index].f[2] = 1.0f;
    CFlowMark *m = &table->marks[g_hudCarCount];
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
// Puts a car's damage in its last state (m_mode 2) from now on, with the point it starts from (probably burning or
// blown up; 0x10EC10 calls this for an explosion).
void SetPartTarget(const CPartVec3 *target, CVehicle *car)
{
    CPartState *s = (CPartState *)car->m_partState;
    int *t = (int *)((char *)s + 0x1000);
    t[0] = ((const int *)target)[0];
    t[1] = ((const int *)target)[1];
    t[2] = ((const int *)target)[2];
    float time = g_worldTime;
    s->m_flags |= 0x18;
    s->m_targetTime = time;
    ((CPartState *)car->m_partState)->m_dirty |= 0xF0;
    s->m_flags &= 0xF9;
    if (2 != s->m_mode) {
        s->m_mode = 2;
        s->m_flags |= 1;
    }
}

// The car as 0x10E690 sees it.
struct SCrashPartView { char pad000[0x370]; float m_370; char pad374[0x1015 - 0x374]; unsigned char m_flags; unsigned char m_dirty; };
struct SCrashCarView
{
    char            pad000[0x70];
    CMatrix         m_invMatrix;               // +0x70
    CVec4           m_vel;              // +0xB0 (speed in w)
    char            padC0[0x1D0 - 0xC0];
    CVec4           m_hi;               // +0x1D0
    CVec4           m_lo;               // +0x1E0
    char            pad1F0[0x204 - 0x1F0];
    CMatrix        *m_matrix;           // +0x204
    char            pad208[0xCC4 - 0x208];
    SCrashPartView *m_part;             // +0xCC4
    char            padCC8[0x2420 - 0xCC8];
    int             m_slot;             // +0x2420
    char            pad2424[0x242A - 0x2424];
    unsigned char   m_idx;              // +0x242A
    char            pad242B[0x3A74 - 0x242B];
    float           m_boostTime;        // +0x3A74
};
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
static __forceinline void CrashStartPart(SCrashCarView *dyn, const CVec4 *vel, CRandom *rng, float limit)
{
    ((SCrashCar *)dyn)->ExplodeVehicle((const CPartVec3 *)vel, (int)rng, limit, false);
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
// A hit between two cars, of which one may be a traffic car ("dyn" below): the harder the hit and the more a car is worn,
// the more likely its damage is marked as changed. One kind of traffic vehicle (id 0x77042838671E0800) blows up, with a
// chance that depends on the speed, the energy and how squarely it is hit in the middle (0x10EC10). Otherwise the other
// car may go to its last damage state (SetPartTarget).
// 0x930 and 2 are masks of vehicle kinds (m_slot, +0x2420). The box corners must be copied through .v.
void __stdcall HandleCrashingVehicleVehicleCollision(CRandom *rng, SCrashHit *hit)
{
    char sa = hit->m_a->m_state;
    bool aStatic = sa == 2 || sa == 0 || sa == 1;
    char sb = hit->m_b->m_state;
    bool bStatic = sb == 2 || sb == 0 || sb == 1;
    SCrashCarView *carA = hit->m_a->m_car;
    SCrashCarView *carB = hit->m_b->m_car;
    SCrashCarView *dyn, *oth;
    float local58, fval;
    if (hit->m_energy > krSmallHitEnergyMin) {
        float e = (hit->m_energy - krSmallHitEnergyMin) * 4e-05f;
        if (aStatic || ((1 << carA->m_slot) & 2)) {
            if (CrashRand(rng, carA->m_part->m_370 - 0.5f) && CrashRand(rng, e))
                carA->m_part->m_dirty |= 0xF0;
        }
        if (bStatic || ((1 << carB->m_slot) & 2)) {
            if (CrashRand(rng, carB->m_part->m_370 - 0.5f) && CrashRand(rng, e))
                carB->m_part->m_dirty |= 0xF0;
        }
    }
    if (aStatic) {
        if (bStatic)
            return;
        dyn = carB;
        oth = carA;
    } else if (!bStatic) {
        unsigned ma = 1u << carA->m_slot;
        if ((ma & 0x930) == 0 || ((1 << carB->m_slot) & 2) == 0) {
            if (((1 << carB->m_slot) & 0x930) == 0)
                return;
            if ((ma & 2) == 0)
                return;
            oth = carA;
        } else {
            oth = carB;
        }
        local58 = (hit->m_energy - krPartEnergyMin) * 2.5e-05f;
        fval = (oth->m_part->m_370 - 0.5f) * 2.0f;
        goto tail;
    } else {
        dyn = carA;
        oth = carB;
    }
    if (((1 << dyn->m_slot) & 0x930) == 0)
        return;
    if (g_trafficCarIds[dyn->m_idx] == 0x77042838671E0800ULL) {
        float spd = oth->m_vel.w;
        if (spd > krFastHitSpeed && hit->m_energy > krFastHitEnergyMin) {
            float f = (hit->m_energy - krFastHitEnergyMin) * 5.6818182e-05f;
            float c = Abs(Vec4Div(oth->m_vel, spd).Dot(dyn->m_matrix->row[2]));
            SHitBox box;
            box.hi.v = dyn->m_hi.v;
            box.lo.v = dyn->m_lo.v;
            CMatrix *om = oth->m_matrix;
            CVec4 rel;              // the other car's offset from the box centre
            SubBoxCentre(rel, &TransformPoint(dyn->m_invMatrix, om->row[3]), box);
            float fa = Abs(rel.z);
            float f1 = MinF(f, 1.0f);
            float f2 = MinF(f, 1.0f);
            float score = ((1.0f - (1.0f / ((box.hi.z - box.lo.z) * 0.475f)) * fa) + (1.0f - c * 2.0f) + f2 + f1) * 0.25f;
            if (g_game.IsCrashMode())
                score *= krHitScoreScale;
            if (rng->Float() < score) {
                CrashStartPart(dyn, &box.hi, rng, rel.z);
                if (!g_game.IsCrashMode())
                    return;
                if (g_onlineStage)
                    return;
                oth->m_boostTime = g_worldTime;
                return;
            }
        }
    }
    local58 = (hit->m_energy - krHitEnergyMin) * 2e-05f;
    fval = (oth->m_part->m_370 - krHitFlatMin) * 1.6666666f;
tail:
    if ((oth->m_part->m_flags & 0x10) == 0 && CrashRandMix(rng, fval, local58))
        SetPartTarget(&hit->m_pos, (CVehicle *)oth);
}

// FUNCTION: 0x0010ec10
// Blows a traffic car up: last damage state, then a shock wave that pushes the cars around it, a message to the other
// players and a kick along or up, by where it was hit. Lets go of its trailer.
void SCrashCar::ExplodeVehicle(const CPartVec3 *vel, int unused, float limit, bool noNet)
{
    CONV_STACK(unused);
    SetPartTarget((const CPartVec3 *)&m_matrix->row[3], (CVehicle *)this);
    if (g_game.IsCrashMode()) {
        CVec4 buf;
        DoCrashBreakerBlast((CCarMgr *)&g_carMgr, (CCarView *)this, 1, 0);
        if (!noNet)
            g_netSession.SendExplodedTraffic(m_2429);
        if (g_onlineStage) {
            buf = kPartAxisY;
            ((CSlotCar *)this)->FireAirRamWithDirection(0x10, 0.5f, &buf);
        } else if (limit > ((const float *)vel)[2] * krSideHitShare) {
            buf = kPartAxisY;
            ((CSlotCar *)this)->FireAirRamWithDirection(1, 0.5f, &buf);
            if (m_isTrailer) {
                buf = kPartAxisY;
                m_towed->FireAirRamWithDirection(2, 0.5f, &buf);
            }
        } else if (limit > ((const float *)vel)[2] * -krSideHitShare) {
            buf = kPartAxisY;
            ((CSlotCar *)this)->FireAirRamWithDirection(0x10, 0.5f, &buf);
        } else {
            buf = kPartAxisY;
            ((CSlotCar *)this)->FireAirRamWithDirection(2, 0.5f, &buf);
        }
        if (m_isTrailer)
            ((CCarView *)this)->ReleaseTowed();
    }
}

// The car fields 0x10ED30 reads.
struct SBreakCar
{
    char       pad000[0x160];
    CVec4      m_contactPoint;               // +0x160 position
    char       pad170[0x194 - 0x170];
    float      m_hitStrength;               // +0x194
    char       pad198[0xCC4 - 0x198];
    CPartState *m_partState;        // +0xCC4
    char       padCC8[0x116C - 0xCC8];
    float      m_116C;              // +0x116C
};

// FUNCTION: 0x0010ed30
// A car that fell more than 30 m since its crash began may go to its last damage state when it lands: the harder the
// hit (m_hitStrength, 8000 to 25000), the more likely.
void HandleCrashingVehicleWorldCollision(CRecordTable *table, CVehicle *car)
{
    SBreakCar *c = (SBreakCar *)car;
    if (c->m_partState->m_flags & 0x10)
        return;
    float v = c->m_hitStrength;
    CVec4 pos = c->m_contactPoint;
    if (c->m_116C - pos.y > krDropHeight) {
        table->m_rng.Int();
        float r = (float)(unsigned)table->m_rng.a * g_breakerRandScale;
        if ((v - 8000.0f) * (1.0f / 17000.0f) > r)      // must be numbers, not the constants above
            SetPartTarget((const CPartVec3 *)&pos, car);
    }
}

// ==== data this file owns ====
// ==== end of data ====
