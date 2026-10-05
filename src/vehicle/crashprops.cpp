// Crash-physics object accessors (config/tu_split.csv: 0x10C3B0-0x10EDF0).
#include "core/defs.h"
#include "vehicle/crashprops.h"
#include "vehicle/entitytable.h"
#include "vehicle/surfaces.h"
#include "net/netsession_min.h"
#include "gamemodes/modes007.h"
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
// traffic/carview.h declares g_carMgr as a CCarMgr; this file sees it as a CEntityTable (below).
#define g_carMgr g_carMgr_carview
#include "traffic/carview.h"
#include "gamemodes/gamemode.h"
#include "game/racers.h"
#undef g_carMgr

void __stdcall Func_114D10(CEntityTable *table, int index);     // 0x00114D10 (surfaces.cpp)
extern CEntityTable g_carMgr;                                   // 0x0064B310

// CVec4::NormaliseFast (0xFF030) as the game inlines it here, plus the AngleBetween (0xFF160) body.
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

// FUNCTION: 0x0010c3b0 (NONMATCHING the original loads both vectors (xmm1, xmm2) before normalising either, like AngleBetween 0xFF160, and loads the axis early into xmm3; ours reloads b and loads the axis later; tried: float-returning NormaliseFast, real-body ClampedDot stand-in with clobber, __m128 loads first, axis local, ternary)
float SignedAngleAbout(const CVec4 *a, const CVec4 *b, const CVec4 *axis)
{
    CVec4 na, nb;
    __m128 va = a->v;
    __m128 vb = b->v;
    na.v = va;
    nb.v = vb;
    NormaliseFastInline(na);
    NormaliseFastInline(nb);
    float c = ClampedDot(nb, na);
    float angle = (PI / 2 - ATan2(c, Sqrt(1.0f - c * c))) * RAD_TO_DEG;
    CVec4 cross = Vec4Cross(na, nb);
    if (cross.Dot(*axis) < 0.0f)
        return 360.0f - angle;
    return angle;
}

// FUNCTION: 0x0010c520
CVec4 CCrashProp::GetVec() const
{
    return m_c0;
}

// FUNCTION: 0x0010c5b0
void CNetSession::Func_10C5B0(unsigned char b)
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

// FUNCTION: 0x0010d9e0
void __stdcall Func_10D9E0(const CVec4 *box, int *edge, int *quadrant, const CVec4 *pt)
{
    CONV_STACK(pt);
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
    if (0.3f > u) {
        if (0.3f > v)
            *edge = 2;
        else if (v > 0.7f)
            *edge = 1;
    } else if (u > 0.7f) {
        if (0.3f > v)
            *edge = 4;
        else if (v > 0.7f)
            *edge = 3;
    }
}

#pragma inline_depth(0)
// FUNCTION: 0x0010dac0
// Applies the mode's float of a crash object to a car view (modes 1-5), or places a point (mode 6);
// returns false for any other mode. flags = ECX, pts = EDX, obj/car/m on the stack.
bool __stdcall Func_10DAC0(int flags, const CVec4 *pts, SCrashModeObj *obj, CCarView *car, CMatrix *m)
{
    CONV_STACK(obj);
    switch (obj->m_mode) {
    case 1: {
        float v = obj->m_f57C;
        car->Func_125380(flags | 1, v, 0);
        ((CSlotCar *)car)->Func_125100(0x10, v, (char *)car->m_matrix + 0x10);
        return true;
    }
    case 2: {
        float v = obj->m_f580;
        car->Func_125380(flags | 2, v, 0);
        ((CSlotCar *)car)->Func_125100(0x10, v, (char *)car->m_matrix + 0x10);
        return true;
    }
    case 3: {
        float v = obj->m_f584;
        car->Func_125380(flags, v, 0);
        ((CSlotCar *)car)->Func_125100(0x10, v, (char *)car->m_matrix + 0x10);
        return true;
    }
    case 4: {
        float v = obj->m_f588;
        car->Func_125380(1, v, 0);
        ((CSlotCar *)car)->Func_125100(0x10, v, (char *)car->m_matrix + 0x10);
        return true;
    }
    case 5: {
        float v = obj->m_f58C;
        car->Func_125380(2, v, 0);
        ((CSlotCar *)car)->Func_125100(0x10, v, (char *)car->m_matrix + 0x10);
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
        car->Func_125490(&q, &p, &m->row[2]);
        return true;
    }
    }
    return false;
}
#pragma inline_depth()

// FUNCTION: 0x0010dca0
void __stdcall Func_10DCA0(void *table, CSlotCar *car, int slot, int zeroB, int zeroA)
{
    CONV_STACK(car);    // the game loads car from the stack (memory-homed; no code)
    CSessionMode *mode = *(CSessionMode **)((char *)g_session + 0x1B8);
    if (!mode->IsReplayLike()) {
        if (g_session) {
            void *m = *(void **)((char *)g_session + 0x1B8);
            if (m == (char *)&g_race + 0x2DB54 || m == (char *)&g_race + 0x2DC04 || m == g_modeA)
                goto usePlayerSlot;
        }
        car->Func_10DD20(zeroA, slot, table, zeroB);
        return;
    }
usePlayerSlot:
    car->Func_10DD20(zeroA, *(signed char *)(*(char **)((char *)car + 0x13F4) + 0x19BC), table, zeroB);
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
void ClearRecordSpeed(int index, CCrashRecords *records)
{
    records->rec[index].f[0] = -1.0f;
    Func_114D10(&g_carMgr, index);
}

// FUNCTION: 0x0010e610 (NONMATCHING: the original loads the flag byte [+0x1015] after the three target stores, ours hoists it above them (everything else identical); tried: struct copy, int fields, float/flags locals)
void SetPartTarget(const CPartVec3 *target, CVehicle *car)
{
    CPartState *s = (CPartState *)car->m_partState;
    s->m_target.x = target->x;
    s->m_target.y = target->y;
    s->m_target.z = target->z;
    s->m_flags |= 0x18;
    s->m_targetTime = g_worldTime;
    ((CPartState *)car->m_partState)->m_dirty |= 0xF0;
    s->m_flags &= 0xF9;
    if (s->m_mode != 2) {
        s->m_mode = 2;
        s->m_flags |= 1;
    }
}

// FUNCTION: 0x0010e580
void Func_10E580(int index, ICrashSlotOwner *owner, CRecordTable *table)
{
    owner->ResetSlot(index, 0);
    table->rec[index].f[2] = 1.0f;
    CFlowMark *m = &table->marks[g_numFlowCars];
    m->i4 = 0;
    m->f0 = 0.0f;
    m->b9 = false;
    m->bA = true;
    table->m_rng.Int();
    float r = (float)(unsigned)table->m_rng.a * g_breakerRandScale;
    if (r > 0.5f)
        m->b8 = true;
    else
        m->b8 = false;
}

// The car fields 0x10ED30 reads.
struct SBreakCar
{
    char       pad000[0x160];
    CVec4      m_160;               // +0x160 position
    char       pad170[0x194 - 0x170];
    float      m_194;               // +0x194
    char       pad198[0xCC4 - 0x198];
    CPartState *m_partState;        // +0xCC4
    char       padCC8[0x116C - 0xCC8];
    float      m_116C;              // +0x116C
};

// FUNCTION: 0x0010ed30
void Func_10ED30(CRecordTable *table, CVehicle *car)
{
    SBreakCar *c = (SBreakCar *)car;
    if (c->m_partState->m_flags & 0x10)
        return;
    float v = c->m_194;
    CVec4 pos = c->m_160;
    if (c->m_116C - pos.y > 30.0f) {
        table->m_rng.Int();
        float r = (float)(unsigned)table->m_rng.a * g_breakerRandScale;
        if ((v - 8000.0f) * (1.0f / 17000.0f) > r)
            SetPartTarget((const CPartVec3 *)&pos, car);
    }
}

// ---- 0x10EC10: point the part target at the car, then start the crash-sound/rumble slots ----
// FUNCTION: 0x0010ec10
void SCrashCar::Func_10EC10(const CPartVec3 *vel, int unused, float limit, bool noNet)
{
    CONV_STACK(unused);
    SetPartTarget((const CPartVec3 *)&m_matrix->row[3], (CVehicle *)this);
    if (g_race.IsShowingReplay()) {
        CVec4 buf;
        CarMgrCall((CCarMgr *)&g_carMgr, (CCarView *)this, 1, 0);
        if (!noNet)
            g_netSession.Func_10C5B0(m_2429);
        if (g_fe_5A3759) {
            buf = g_40ADF0;
            ((CSlotCar *)this)->Func_125100(0x10, 0.5f, &buf);
        } else if (limit > ((const float *)vel)[2] * 0.3f) {
            buf = g_40ADF0;
            ((CSlotCar *)this)->Func_125100(1, 0.5f, &buf);
            if (m_2428) {
                buf = g_40ADF0;
                m_towed->Func_125100(2, 0.5f, &buf);
            }
        } else if (limit > ((const float *)vel)[2] * -0.3f) {
            buf = g_40ADF0;
            ((CSlotCar *)this)->Func_125100(0x10, 0.5f, &buf);
        } else {
            buf = g_40ADF0;
            ((CSlotCar *)this)->Func_125100(2, 0.5f, &buf);
        }
        if (m_2428)
            ((CCarView *)this)->ReleaseTowed();
    }
}

// ---- p301_vehi: 0x10CD10 ----
// 0x0012B390 (one stack argument, ret 4; physics_002.cpp): called with the racer's record at +0x390.
void __stdcall Func_12B390(void *record);
// A slot car as the crash-prop update reads it: velocity, contact vectors, the matrix, wheel flags.
struct SPropCar
{
    char       pad000[0xB0];
    CVec4      m_B0;                    // +0xB0 (w lane = speed, +0xBC)
    CVec4      m_C0;                    // +0xC0
    CVec4      m_D0;                    // +0xD0
    char       padE0[0x204 - 0xE0];
    CMatrix   *m_matrix;                // +0x204
    char       pad208[0x870 - 0x208];
    struct { char pad00[0x63]; char m_63; char pad64[0xC0 - 0x64]; } m_wheels[4];   // +0x870
    char       padB70[0x1169 - 0xB70];
    signed char m_numWheels;            // +0x1169
};

// FUNCTION: 0x0010cd10 (NONMATCHING all calls, constants and branch structure written; differs: the game computes the record pointer (imul/add) in each arm of the bare-wheel test and stores f[6] once at the join (ours stores in each arm), keeps the record in EDI and the session mode in a stack slot (ours: record spilled, mode in EDI), so register homes and offsets shift; tried: CONV_STACK on table/unused, record local vs repeated table->rec[index], arm order, dropping the numWheels>0 test)
void __stdcall Func_10CD10(int index, CRecordTable *table, int unused, float dt)
{
    CONV_STACK(table);
    CONV_STACK(unused);
    Func_12B390((char *)g_raceState.racers[index] + 0x390);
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
    vel = car->m_B0;
    CVec4 contact = car->m_C0;
    if (table->rec[index].f[6] > 0.1f) {
        if (g_session) {
            CGameMode *mode = *(CGameMode **)((char *)g_session + 0x1B8);
            if (mode) {
                if (mode->V36() == 6)
                    return;
                if (mode->V37() == 3)
                    return;
                if (mode->V37() == 4)
                    return;
                if (mode->V37() == 5)
                    return;
            }
        }
        float f = Sqrt(Abs(m->row[0].Dot(vel)));
        float angle = AngleBetween(&m->row[2], &contact);
        if (20.0f > angle) {
            float len = car->m_D0.Length();
            if (1.0f > len && *(int *)&table->rec[index].f[4] == 0 && car->m_B0.w > 25.0f) {
                if (car->m_B0.w > 50.0f) {
                    CVec4 v = car->m_D0;
                    int kind = 0x20;
                    if (!(0.0f > v.y))
                        kind = 0x40;
                    float amount = ClampF(table->m_rng.Float() * 1.2f, 0.6f, 1.2f);
                    ((CCarView *)car)->Func_125380(kind, amount, 0);
                    *(int *)&table->rec[index].f[4] = 1;
                    return;
                }
                int kind = 1;
                if (!(0.0f > contact.Dot(m->row[2])))
                    kind = 2;
                float amount = ClampF(table->m_rng.Float() * 3.0f, 1.8f, 3.0f);
                ((CCarView *)car)->Func_125380(kind, amount, 0);
                *(int *)&table->rec[index].f[4] = 1;
                return;
            }
        }
        if (f > 15.0f && *(int *)&table->rec[index].f[5] == 0) {
            float k = (f - 14.0f) * 0.1f;
            float side = m->row[0].Dot(contact);
            table->m_rng.Int();
            float amount = ClampF((1.0f / k) * ((float)table->m_rng.a * g_breakerRandScale * 1.4f + 1.0f), 0.7f, 1.4f);
            if (side > 0.5f)
                ((CSlotCar *)car)->Func_125100(8, amount, (char *)m + 0x10);
            else if (-0.5f > side)
                ((CSlotCar *)car)->Func_125100(4, amount, (char *)m + 0x10);
            else
                return;
            *(int *)&table->rec[index].f[5] = 1;
        }
    }
}
