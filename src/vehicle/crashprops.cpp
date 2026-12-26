// Crash-physics object accessors (config/tu_split.csv: 0x10C3B0-0x10EDF0).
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

// The file's own constants, in the game's order (row 368 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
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

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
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

void __stdcall Func_114D10(CEntityTable *table, int index);     // 0x00114D10 (surfaces.cpp)
#define g_carMgr IN_OBJECT(g_world, 0x3c910, CEntityTable *)  // 0x0064B310

// CVec4::NormaliseFast (0xFF030) as the game inlines it here, by value (as in AngleBetween 0xFF160).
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

// ---- The crash start (round 51 draft; esc685: built everywhere, stand-ins in harness/vehicle/crashprops.esc685.cpp). ----
#include "race/playerflow.h"
#include "game/gameobj.h"
#include "render/water.h"

// FUNCTION: 0x0010c3b0
// Signed angle in degrees from a to b about axis (0..360). The cross product is open-coded with
// the shuffles in a1, a2, b1, b2 order (Vec4Cross's a1, b1, a2, b2 order schedules differently).
// esc516: `extern inline` (COMDAT): callers spill across it (2 of 8 sites, none kept); neutral in the harness.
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
    return m_c0;
}

// FUNCTION: 0x0010c550
// h9v: `extern inline` (a COMDAT): 0x113960 reloads `pair` from the stack after its call, as for a standard clobber set.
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

// An inlined CValueRegistry::RegisterFloat (Register + the entry set-up): the game expands both here,
// down to FindFreeSlot's ring search and the unused "GtCommVa%04d" tag.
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
bool __stdcall Func_10C5F0(SCrashTableInit *table)
{
    table->m_0d = false;
    for (int i = 0; i < 6; i++) {
        table->slots[i].i00 = 0; table->slots[i].i04 = 0; table->slots[i].i08 = 0;
        table->slots[i].i0c = 0; table->slots[i].i10 = 0; table->slots[i].i14 = 0;
        table->slots[i].b18 = false; table->slots[i].b19 = false; table->slots[i].b1a = false;
        table->slots[i].i1c = 0;
        table->slots[i].f20 = 0.0f; table->slots[i].f24 = 0.0f; table->slots[i].f28 = 0.0f; table->slots[i].f2c = 0.0f;
        table->slots[i].i30 = 0; table->slots[i].i34 = 0;
        table->slots[i].f38 = 0.0f;
    }
    for (int j = 0; j < 64; j++) {
        table->marks[j].f0 = 0.0f; table->marks[j].i4 = 0;
        table->marks[j].b8 = false; table->marks[j].b9 = false; table->marks[j].bA = false;
    }
    if (!table->m_registered) {
        char tag[16];   // one tag buffer shared by the seven expansions (esc641/esc644: the game's single frame slot)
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

// esc659 (0x10CD10, 7 more forms, none below 8): the Dot call behind an inline wrapper (FlowDot, or a by-reference
// helper with a named result) 8 (still forwarded); an inline helper holding the whole straight body and returning
// kind 37; an inline `bool Behind(row, c) { return 0 > row->Dot(c); }` tested directly or through a bool local 31;
// a copy of `contact` as the Dot argument 287; the rng call hoisted between the Dot and the kind select 192.
// FUNCTION: 0x0010cd10 (f4a 8 -> MATCH: esc658's "second live use of dp that folds away late" is a second compare, `if (!(0.0f > dp) && !(dp < 0.0f)) kind = 2;` (also 0: nested `if (dp >= 0.0f)`, `&& dp >= 0.0f`; not: `dp >= 0.0f && !(0.0f > dp)` 25, if/else-if arms 168, volatile kind 8, one function-scope `side` for both Dot results 8). Earlier, esc436: 309 -> 8; left then: the game stores `kind = 1` after the Dot call (`call; xorps; comiss; mov [esp+0x18],1; ja`), ours before it; tried for that: ternary (150), if/else assignments (150), one `kind` shared by both arms (8); esc569 (all 8 unless noted): `int kind = 1` before the Dot call, Dot inline in the test, `kind++`, kind declared at function scope, a `const CVec4 *row2` / `const CVec4 &c` local, a named CCarView pointer, the f[4] store through a named `int *` local (one or both arms), a call-free CRandom::Float stand-in (driver), a `bool neg` local (176), `kind = 2; if (0 > dp) kind = 1` (168), permuter 600 s mix 363 variants; the matching first arm has the same store-before-ja shape, so the second arm's Dot call is what lets ours hoist the store. esc658: the game's arm 2 is the SELECT shape (`call; xorps; comiss; mov [kind],1; ja; mov [kind],2`), which ours emits only for a diamond (`kind = 0.0f > dp ? 1 : 2`, if/else, goto, switch, an inline helper returning the ternary: `call; xorps; comiss; mov edi,1; ja; mov edi,2`), but the diamond's kind then takes EDI for the whole function (the rec pointer `table + index*0x3C` is spilled to [esp+0x18], mode/m move into EDI: 150); arm 1 written as a ternary gives the same code as the straight form (8), so the game's source is probably a ternary in both arms and the open question is why its kind stays in the slot shared with f/mode. Every straight form keeps `mov [kind],1` above the call whatever the statement order (8 each: a `SideKind(float)` inline/forceinline helper with the straight body, `dp = Dot(), kind = 1` comma, dp stored into len / angle / f / dt, `!(dp < 0)`, a zero local, a one-pass while); diamond + CONV_EXPOSE(kind) 125 / straight + CONV_EXPOSE 85 / shared exposed kind 31 / CONV_EXPOSE(dp) 50 (an exposed local gets its own slot), CONV_STACK(kind) 150, diamond with one kind shared by both arms 150, `2 - neg` forms 167-168, a `double dp` 37, a `float *rf = table->rec[index].f` local (straight 196, ternary 184), diamond + a named `int *done` / CONV_STACK(mode) 150. Cause of the hoist, proven: VC forward-substitutes the single-use `dp = Dot()` into the compare, so the IL is `kind = 1; if (0 > Dot())`; with CONV_EXPOSE(dp) (a def it cannot forward) the straight form gives the game's `call; xorps; comiss; mov [kind],1; ja; mov [kind],2` with rec still in EDI, but dp then owns a slot and a `movss [dp],xmm0` (50: 30 stack-slot rows). So the game's dp was a real, unforwarded def that left no store; forms that did NOT block the forwarding (8 each): dp as a field of a local CVec4 / float[1] / struct / union, as d0.x / d0.w / vel.w, a dead `if (0) dt = dp` before or after, `while (0)`, an unused copy, a `dp;` statement, `dp = dp`, a dead `dp = 0` afterwards, `kind = sizeof(dp) / 4`, the amount expression inline in the call; the ternary as the call argument (with or without dp, amount inline or not, both arms) 150-164. Next idea: a second LIVE use of dp that folds away late. esc436 fixes: rng.a converted as unsigned (behaviour fix: the game's fild+2^32, the whole k/amount expression then runs on x87), the Func_125100 point re-read through car->m_matrix, m_D0 copied to a local before Length() (the game's int copy), Dot called on the row (0x13C60 this=ECX))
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
            CB3GameMode *mode = *(CB3GameMode **)((char *)g_session + 0x1B8);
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
            CVec4 d0 = car->m_D0;
            float len = d0.Length();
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
                float dp = m->row[2].Dot(contact);          // Dot 0x13C60: this=ECX (the row), o=EAX
                int kind = 1;
                // f4a: dp is tested twice (the second test folds away): with one use VC forwards the call into
                // the compare and stores `kind = 1` above it; the game stores it after the comiss.
                if (!(0.0f > dp) && !(dp < 0.0f))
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
            float amount = ClampF((1.0f / k) * ((float)(unsigned)table->m_rng.a * g_breakerRandScale * 1.4f + 1.0f), 0.7f, 1.4f);
            if (side > 0.5f)
                ((CSlotCar *)car)->Func_125100(8, amount, (char *)car->m_matrix + 0x10);
            else if (-0.5f > side)
                ((CSlotCar *)car)->Func_125100(4, amount, (char *)car->m_matrix + 0x10);
            else
                return;
            *(int *)&table->rec[index].f[5] = 1;
        }
    }
}

// ---- p409_vehi: 0x10D1C0 ----
CFlowEntry *FlowFastestEntry(CFlowRecord *rec);     // 0x00164830 (src/race/race_001.cpp; rec=EDX)
#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0

#pragma inline_depth(0)
// FUNCTION: 0x0010d1c0
// Per-frame update of the crash-prop timers of every racer's slot record, then of every flow car's mark.
// table = the record table at 0x64ACE8 (g_64ACE8, caller 0x110ECB); ret 8.
void __stdcall Func_10D1C0(CRecordTable *table, float dt)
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
        CB3GameMode *mode = *(CB3GameMode **)((char *)g_session + 0x1B8);
        if (!mode) {
            skip = false;
        } else {
            if (mode->V36() == 6 || mode->V37() == 3 || mode->V37() == 4 || mode->V37() == 5)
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
            ((CPartDyn *)((char *)car->damage + 0x300))->Func_12F820();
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
                Func_114D10(&g_carMgr, slot);
            } else {
                Func_10CD10(i, table, (int)car, dt);
            }
        }
    }
    {
        int i = 0;
        while (i < g_hudCarCount) {
            Func_10D490((CFlowCarView *)g_flowCars[i], &table->marks[i], (CRandom *)table, dt);
            i++;
        }
    }
}
#pragma inline_depth()

// The game calls CVec4::Dot (0x13C60) out of line for 0x10D490's `dist` only: under inline_depth(1) the header
// inlines expand, the Dot inside this wrapper sits at depth 2 and stays a call (playercarrumble's WheelDot, esc265).
#pragma inline_depth(0)
static inline float FlowDot(const CVec4 *a, const CVec4 &b)
{
    return a->Dot(b);
}

#pragma inline_depth(1)
// A car's position t seconds ahead at its present velocity (0x10D490 asks for 1.0f: the `* 1.0f` in the game's
// code is this parameter). One expression, so the position row is loaded after the product.
static __forceinline CVec4 FlowPredict(const CFlowCarView *c, float t)
{
    float s = t;
    CVec4 r;
    r.v = _mm_add_ps(c->m_matrix->row[3].v, _mm_mul_ps(c->m_vel.v, _mm_load1_ps(&s)));
    return r;
}
// FUNCTION: 0x0010d490 (f4a 15 -> MATCH: `d = FlowPredict(target, 1.0f); d -= m->row[3]` (15 -> 8: the target's row is loaded after the product and m's row before it; 9 forms with the header operators and Vec4Add/Vec4Sub stayed 15-29, the helper with a `CVec4 r(row3)` copy first 172), and the last arm's `f = rng->Float(); f = f * 0.25f;` as two statements (8 -> 0: the fmul then follows the m_steer compare; `Float() / 4.0f`, `*=`, a steer local 8, if/else arms 45-59). Earlier: w23a 202 -> 15: CRandom::Float stand-in is the real leaf body (harness/vehicle/crashprops.p301.cpp; the opaque g_fp301 call let ours keep r1 on the x87 stack across the 2nd Float call, the game spills it: 202 -> 133), `lim = min(lim, k*0.5)` written as `if (k * 0.5f < lim) lim = k * 0.5f` (k*0.5 used twice keeps `half`/`k` before the speed test: 158), the wheel scan a plain `for (w < car->m_numWheels)` and `if (allOn == true)` (-> 133 .. 84 .. 19), the last two Func_125100 calls use `car->m_matrix->row[1]` (re-read after the calls, not `m`), the 75/15 exit as `!(Abs(a) > 75) && !(dist < 15)`, `CVec4 d(row3); d += vel*1.0f; d -= m->row[3]`; left (15): the game loads m->row[3] before the 1.0f temp (xmm1/xmm2 swap in the first block) and delays the x87 `fmul 0.25` of the last arm after the m_steer compare (ours multiplies at once); earlier note: first draft: structure/callees/constants written from the disassembly; differs: the game calls CVec4::Dot (0x13C60) out of line for `dist` and keeps m in a stack slot, ours inlines it; rng is loaded at entry (game: just before the Float call); g_flowTune[3] is hoisted into XMM1 in the game; tried: CONV_STACK(rng), /d2 inliner thresholds (made it worse for the TU, removed); esc180: one Abs(a) test guarding both turn arms with m_steer re-read per use (462 -> 408), an x87-returning CRandom::Float stand-in (408 -> 350); esc438: 350 -> 202: the first Dot through FlowDot (defined under inline_depth(0), so its own body keeps the call; the function under inline_depth(1)): 269; g_flowTune[3] in one `maxSteer` local: 265; CONV_EXPOSE(a) (the game re-reads a from its slot): 223; `half` named before `+ 0.5f` (else (x+1)*0.5): 211; speed = m_vel.w local and `r1 = Float() - 0.5f`: 205; `!(dist < 15)`: 202. Left: the game computes k before the `speed < g_flowTune[0]` test (ours sinks it into the if), 0.5 held in XMM3; the towed arm's r1 kept in a slot; best score 202)
void __stdcall Func_10D490(CFlowCarView *car, CFlowMark *mark, CRandom *rng, float dt)
{
    CONV_STACK(rng);
    // 0x0041A4B0 (.data, a function static): speed cap, the two steer steps, steer limit
    static float g_flowTune[4] = { 40.0f, 1.0f, 0.5f, 10.0f };
    if (car->m_2428)
        return;
    CMatrix *m = car->m_matrix;
    CFlowCarView *target = (CFlowCarView *)mark->i4;
    if (target && car->m_follow == 1) {
        CVec4 d = FlowPredict(target, 1.0f);
        d -= m->row[3];
        float dist = FlowDot(&m->row[2], d);
        float angle = SignedAngleAbout(&d, &m->row[2], &m->row[1]);
        if (angle > 180.0f)
            angle -= 360.0f;
        float a = (rng->Float() - 0.5f) * 10.0f + angle;
        float nv;
        float maxSteer = g_flowTune[3];         // esc438: one load (the game keeps it in XMM1), 269 -> 265
        CONV_EXPOSE(a);                         // esc438: the game keeps `a` in its stack slot (re-read per test): 265 -> 223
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
        float half = (maxSteer - Abs(nv)) / maxSteer * 0.5f;   // esc435: named, else VC folds to (x + 1) * 0.5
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
        if (mark->b9)
            return;
        if (car->m_towed) {
            if (!(dist < 15.0f))                // the game's `comiss 15,dist; jbe` (202; `dist >= 15` 205)
                return;
            car->m_follow = 0;
            mark->i4 = 0;
            float r1 = rng->Float() - 0.5f;
            float r2 = rng->Float();
            float f = r2 * 0.4f;
            if (r1 < 0.0f)
                f = f * -1.0f;
            ((CSlotCar *)car->m_towed)->Func_125100(0x40, f, ((CFlowCarView *)car->m_towed)->m_matrix);
            mark->b9 = true;
            mark->b8 = true;
            return;
        }
        if (!(Abs(a) > 75.0f) && !(dist < 15.0f))
            return;
        car->m_follow = 0;
        mark->i4 = 0;
        float f = rng->Float();
        f = f * 0.25f;                          // f4a: its own statement (the game multiplies after the m_steer compare)
        if (car->m_steer > 0.0f)
            f = f * -1.0f;
        ((CSlotCar *)car)->Func_125100(0x40, f, car->m_matrix);
        mark->b9 = true;
        return;
    }
    float timer;
    bool allOn = true;
    for (int w = 0; w < car->m_numWheels; w++)
        if (car->m_wheels[w].m_flag == 0)
            allOn = false;
    if (allOn == true)
        timer = mark->f0 + dt;
    else
        timer = 0.0f;
    mark->f0 = timer;
    if (!mark->b8 && timer > 0.5f) {
        CVec4 v(car->m_vel.v);
        float s = Abs(m->row[0].Dot(v));
        if (s > 5.0f) {
            float angle = SignedAngleAbout(&v, &m->row[2], &m->row[1]);
            if (angle > 180.0f)
                angle -= 360.0f;
            float amp = ClampF(s * 0.05f, 0.4f, 1.0f);
            if (angle > 60.0f && angle < 120.0f) {
                ((CSlotCar *)car)->Func_125100(4, amp, &car->m_matrix->row[1]);
                mark->b8 = true;
                return;
            }
            if (angle < -60.0f && angle > -120.0f) {
                ((CSlotCar *)car)->Func_125100(8, amp, &car->m_matrix->row[1]);
                mark->b8 = true;
            }
        }
    }
}
#pragma inline_depth()

// FUNCTION: 0x0010d9e0
void __stdcall Func_10D9E0(const CVec4 *pt, const CVec4 *box, int *quadrant, int *edge)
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
            if (m == (char *)&g_game + 0x2DB54 || m == (char *)&g_game + 0x2DC04 || m == g_modeA)
                goto usePlayerSlot;
        }
        car->Func_10DD20(table, zeroB, slot, zeroA);
        return;
    }
usePlayerSlot:
    car->Func_10DD20(table, zeroB, *(signed char *)(*(char **)((char *)car + 0x13F4) + 0x19BC), zeroA);
}
template <class T> static inline T &CrashAt(const void *p, int off) { return *(T *)((char *)p + off); }

// The game mode's virtual slot 18 (+0x48) and the car's slot 2 (+8: CVehicle::Func_11FC60, or 0x118E30 for the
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

// One racer slot's crash record in the crash table (g_64ACE8 + 0x110 + slot * 0x3C).
struct SMvpCrashRec
{
    int   quadrant;     // +0x00 0..3 from the signs of the two local contact z
    int   kind;         // +0x04 crash kind: 1..10 car pairs, 0xB wall, 0xC another slot's record
    int   quadA;        // +0x08 Func_10D9E0 of the own box (esc685: quadrant at +8, edge at +0xC; the draft had
    int   edgeA;        // +0x0C  the two outputs swapped)
    int   quadB;        // +0x10 Func_10D9E0 of the other box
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
// The crash table's per-slot records (i8p: indexed as a typed array, not by byte arithmetic: 0x10DD20 139 -> 63).
struct SMvpCrashTable
{
    char         pad000[0x110];
    SMvpCrashRec recs[1];   // +0x110, one per slot
};

// h5v (193 holds, 32 forms): each point copy in its own block, the TransformPoint result named by reference (241-266), five
// forms of CrashCopyVec4 (void 193, returning 233 / 388), one matrix per car (221), the quadrant test as an else-if chain
// (230-259), four spellings of the record address (193). In the game la / lb rank above the call temporaries.
// FUNCTION: 0x0010dd20 ?Func_10DD20@CSlotCar@@ (k2p 63 -> MATCH: the game's slot table shows one kick strength `b` for the pair and the wall arm (63 -> 25) and the fast hit's point `p` as a local of its own (-> 0). Older notes: i8p 140 -> 63: the slot's record as an element of a typed array, Func_10D9E0 without its pin; only stack slots differ now. i3v 144 -> 140, frame 0xC8 as in the game: lb's block ends with lb's last use; left: the slots {la} 0x20 and {lb, v, q} 0x40 are exchanged (about 400 forms of the scopes, orders and reuse), the record's address. h16v 167 -> 144: the harness's Is390 is a real leaf (164), la reused for the fast hit's point, lb in a block to the end of the arm, the three transforms with both calls out of line at the statement (the third site called a wrapper before). Left: slot roles, game {first transform's result, lb, v, q} at 0x20, {la, p} at 0x40, racer at 0x3c between them, frame 0xc8 (ours la / p at 0x20, frame 0xd8); flags / fwd and boxB / fwdB slots swapped; `lea eax,[ecx+edx]` for the record. h13v 167, no change: 177 forms of the la / lb / inv / q / p scopes and orders, the transform as a helper (by value or into a reference), the record's address. h11v 168 -> 167: the wall test's Dot is called on st.b with the car's forward row (argroles.py: ECX / EAX were exchanged); h8v 193 -> 175: Func_10D9E0's parameters are (pt, box, quadrant, edge); h3c 214 -> 193: la / lb at the pair arm's scope; the frame is 0x10 too big because the game puts the first TransformPoint temporary in lb's slot and the later ones apart (0x20 / 0x50 / 0xC0, operator= results 0x50 / 0xC0 / 0x50) where ours keeps one slot for all three; worse: named points (241-266), a point helper (642), q / p reusing la / lb (206-226), v at the outer scope (231). esc685 916 -> 214, harness-visible now: the game's convention (this=EBX, zeroA=EAX, slot=ECX, table/zeroB pushed, ret 8), same instruction count +-2, and the caller Func_10DCA0 0x10DCA0 keeps its MATCH against the real body. What fixed the convention: the body follows the game's structure (pair arm first; one `inv` assigned twice; row-2 pointers fwd/fwdB kept; TransformPoint 0x13CA0 and operator= called out of line; the kick strength a float local stored once per arm; ClampF; the two tail arms each store the whole record) and the params are declared stack-first, EAX one last (esc224: declared (zeroA, slot, table, zeroB) slot took EAX). Left: 86 stack-slot rows (game frame 0xC8: lb/v/q share +0x20, la/p +0x40, temporaries +0x50/+0xC0, inv/st +0x60; ours la +0x50, lb +0x60, inv +0x70: a namesearch.py / scope job), `lea eax,[ecx+edx]` for the record address, lea order at the two Func_10D9E0 calls; 3 variants)
// The crash start of a racer's car (this=EBX, crash=EAX, slot=ECX, table and pair on the stack, ret 8). Tells the
// game mode (slot 18) and the car (slot 2: crashed state, flow message 0x15, jolt), then fills the slot's crash
// record: a car pair (pair != 0) picks a kick from the contact quadrants (Func_125380 + Func_125100 up the car), a
// wall hit (pair == 0) kicks a head-on car (fwd . wall normal < -0.707) twice by table+0x590. Then the crash time
// (3 s in a race) and message 0x13 to the player's flow (the crash camera and HUD).
void CSlotCar::Func_10DD20(void *table, int zeroB, int slot, int zeroA)
{
    char *c = (char *)this;
    if (CrashAt<char>(c, 0x210) || slot == -1)
        return;
    bool replay = g_game.IsShowingReplay();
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
    if (((SMvpCrashTable *)table)->recs[slot].time > g_k3B16E0)     // not rec->time: the game reads it from the table entry
        return;
    CrashAt<char>(table, 0xD) = 0;
    char *r2 = CrashAt<char *>(c, 0x13F4);
    bool player = r2 && CrashAt<int>(r2, 0x1920) == 0;
    float b;        // the kick strength of both arms; unset when the quadrant is out of range, as in the game
    char *pair = (char *)zeroB;
    if (pair) {
        CMatrix *m = CrashAt<CMatrix *>(c, 0x204);
        const CVec4 *fwd = &m->row[2];
        CMatrix *mb;
        const CVec4 *fwdB;
        const CVec4 *boxB;
        int flags;
        // TransformPoint and CVec4::operator= (0x116A0) are both out-of-line calls here, as in the game.
        CVec4 la;           // the contact point in this car's space
        {
            CMatrix inv;
            inv = *m;
            NormaliseLook(&inv);
#pragma inline_depth(0)
            la = TransformPoint(inv, *(const CVec4 *)pair);
#pragma inline_depth()
        }
        {   // i3v: closing this block at the last use of lb gives the game's frame (v and q share its slot)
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
            Func_10D9E0(&la, CrashAt<const CVec4 *>(CrashAt<char *>((char *)zeroB, 0x24), 8), &rec->quadA, &rec->edgeA);
            Func_10D9E0(&lb, boxB, &rec->quadB, &rec->edgeB);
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
        if (Func_10DAC0(flags, boxB, (SCrashModeObj *)t, (CCarView *)c, mb))
            goto tail;
        if (player && 120.0f > CrashAt<float>(c, 0xBC) * 2.2369363f && (rng->Next() & 3) == 0)
            goto tail;
        {
            CVec4 v = ((const CCrashProp *)c)->GetVec();
            if (CrashPairBytesSet((const unsigned char *)rec)) {
                b = CrashAt<float>(t, 0x580);
                ((CCarView *)c)->Func_125380(flags | 2, b, 0);
                Func_125100(0x10, b, &CrashAt<CMatrix *>(c, 0x204)->row[1]);
                rec->kind = 1;
                goto tail;
            }
            if (50.0f > CrashAt<float>(c, 0xBC) && (unsigned)rng->Next() % 5 == 0 && fwd->Dot(v) > 0.9f) {
                flags = 0.0f > fwd->Dot(v) ? 1 : 2;
                float s = ((CRandom *)t)->Float();
                b = ClampF(s + s, 1.0f, krMaxBreakUpScale);
                ((CCarView *)c)->Func_125380(flags, b, 0);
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
            ((CCarView *)c)->Func_125490(&q, &p, fwdB);
            rec->kind = 2;
            goto tail;
        }
        if (CrashPairPtrsSet((const int *)rec)) {
            b = CrashAt<float>(t, 0x584);
            ((CCarView *)c)->Func_125380(flags, b, 0);
            Func_125100(0x10, b, &CrashAt<CMatrix *>(c, 0x204)->row[1]);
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
        ((CCarView *)c)->Func_125380(flags, b, 0);
        Func_125100(0x10, b, &CrashAt<CMatrix *>(c, 0x204)->row[1]);
    } else {
        CCrashState st;
        ((const CCrashState *)(c + 0x160))->CopyTo(&st);
        CMatrix *m = CrashAt<CMatrix *>(c, 0x204);
        if (-0.70710677f > st.b.Dot(m->row[2])) {
            b = CrashAt<float>(table, 0x590);
            Func_125100(2, b, &m->row[1]);
            Func_125100(0x10, b, &CrashAt<CMatrix *>(c, 0x204)->row[1]);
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
void ClearRecordSpeed(int index, CCrashRecords *records)
{
    records->rec[index].f[0] = -1.0f;
    Func_114D10(&g_carMgr, index);
}

// FUNCTION: 0x0010e580
void Func_10E580(CRecordTable *table, ICrashSlotOwner *owner, int index)
{
    owner->ResetSlot(index, 0);
    table->rec[index].f[2] = 1.0f;
    CFlowMark *m = &table->marks[g_hudCarCount];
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

// FUNCTION: 0x0010e610
// (history: was NONMATCHING: ours does `or byte ptr [eax+0x1015],0x18` where the game loads the flag byte into BL, loads the time into XMM0, then ors and stores; tried: struct copy, int fields, float/flags locals, second pointer copy, time store before flags, raw unsigned char* flags, raw int* target at +0x1000 (16 -> 12), bitfield view of +0x1015/+0x1016 (35, worse); suspect: the flag RMW is a separate load/or/store through a local or an inline helper; best score 12)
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

// ---- 0x10EC10: point the part target at the car, then start the crash-sound/rumble slots ----
// The car as 0x10E690 sees it (placeholder view; offsets from the disassembly).
struct SCrashPartView { char pad000[0x370]; float m_370; char pad374[0x1015 - 0x374]; unsigned char m_flags; unsigned char m_dirty; };
struct SCrashCarView
{
    char            pad000[0x70];
    CMatrix         m_70;               // +0x70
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

// The tail draw of 0x10E690: the threshold is the mean of two terms, computed on the x87 stack before the generator step.
// `p += b * 0.5f` as its own statement keeps the game's two multiplies (one expression folds to `(a + b) * 0.5f`).
static __forceinline bool CrashRandMix(CRandom *rng, float a, float b)
{
    float p = a * 0.5f;
    p += b * 0.5f;
    rng->Int();
    return p >= (float)(unsigned)rng->a * g_breakerRandScale;
}

// The game's 0x10E690 holds CVec4 temporaries and still passes 0x10EC10's `this` in EBX. A direct call from a body
// with any 16-aligned value (even an __m128 expression) re-homes that EBX on the stack under LTCG; a call made from a
// forceinline wrapper with no aligned object of its own does not (esc44: the pre-inlining direct caller decides).
static __forceinline void CrashStartPart(SCrashCarView *dyn, const CVec4 *vel, CRandom *rng, float limit)
{
    ((SCrashCar *)dyn)->Func_10EC10((const CPartVec3 *)vel, (int)rng, limit, false);
}

// A vector over a scalar (the divisor by value: the game keeps the tested speed in XMM1 and stores a copy for the splat).
static __forceinline CVec4 Vec4Div(const CVec4 &a, float s)
{
    CVec4 r;
    r.v = _mm_div_ps(a.v, _mm_load1_ps(&s));
    return r;
}

// A box's two corners: one 32-byte local, which VC places above the 16-byte ones.
struct SHitBox { CVec4 hi, lo; };

// `at` by pointer (a reference costs the match); the temporary it points at lives until the end of the caller's statement.
static __forceinline void SubBoxCentre(CVec4 &out, const CVec4 *at, const SHitBox &box)
{
    float half = 0.5f;
    out.v = _mm_sub_ps(at->v, _mm_mul_ps(_mm_add_ps(box.hi.v, box.lo.v), _mm_load1_ps(&half)));
}

// h9v 2 -> MATCH: the box copies are one {hi, lo} struct, and direction, TransformPoint result and offset are separate
// locals that share the slot below it. The copies go through `.v`: in the whole-program link operator= was called.
// FUNCTION: 0x0010e690 (history: h8v 57 -> 2: the tail draw's mean summed in two statements (57 -> 17), oth->m_matrix read
// into a local before the TransformPoint call (17 -> 2: ends the register rotation). h3c 134 -> 67: `oth` set in each arm of the both-dynamic test (carA is no longer spilled: 44 points), a
// `spd` local read inside the id test and tested before it is divided by, the 0.5f splat written out; left: dyn->m_matrix is loaded above the
// speed division (that starts an EAX/ECX rotation), TransformPoint's result temp has its own slot (frame 0x68 for 0x58; `CVec4 rel =
// TransformPoint(..)` with a separate direction vector gives 0x58 but puts that vector in lo's slot: 97), and the two halves of the last
// threshold are folded to one fmul (LerpF, weights as arguments, / 2.0f, doubles, casts: no gain).
// w50a 163 -> 134:one CVec4 `rel` for the velocity direction, the transformed point and the offset
// (`rel = TransformPoint(..); rel = Vec4Sub(rel, ..)`): the frame's vector slots now follow the game's (rel at [esp+0x38], hi 0x44, lo 0x58;
// stack-slot rows 9 -> 3, insns 349 = game); `CVec4 rel = TransformPoint(..)` + separate v 156 (v shares lo's slot), v in a block 156, hi/lo copies
// first 214-217, dyn/oth initialised at the declaration 461, `mb` local for the second shift 206; left: the TransformPoint result goes through a
// temporary at [esp+0x68] (game: straight into rel's slot), carA spilled to [esp+0x18] because the first shift temp takes EDX (game: EBX, carA stays in EDX),
// carA/carB loaded before the first comiss (game: between the comiss and the jbe). esc458 623 -> 163:the selection as `if (aStatic) {..} else if (!bStatic) { both dynamic; goto tail; } else {..}`
// (the old `else { dyn=..; if (!bStatic) {..goto tail;} }` put the both-dynamic block at the function end: 508 -> 194),
// hi/lo copied with `.v` (movaps, not the copy-construct's four dword moves), MinF clamps, the speed divide through
// _mm_load1_ps(&spd), the CrashRand thresholds as argument expressions (623 -> 607), `CVec4 tp = TransformPoint(..)`
// before Vec4Sub (the game calls TransformPoint before it sums hi + lo: 194 -> 163; a const reference is the same);
// left: ours spills carA ([esp+0x18], frame 0x68 vs 0x58) because the both-dynamic `1 << carB->m_slot` temp takes EDX
// where the game uses EBX, and the tail folds `fval * 0.5f + local58 * 0.5f` into one multiply (game: two fmuls; two
// named halves 203, worse); no better: the state tests through a `return s==2||s==0||s==1` helper (same), `spd` hoisted above the
// id test (178))
void __stdcall Func_10E690(CRandom *rng, SCrashHit *hit)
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
            SubBoxCentre(rel, &TransformPoint(dyn->m_70, om->row[3]), box);
            float fa = Abs(rel.z);
            float f1 = MinF(f, 1.0f);
            float f2 = MinF(f, 1.0f);
            float score = ((1.0f - (1.0f / ((box.hi.z - box.lo.z) * 0.475f)) * fa) + (1.0f - c * 2.0f) + f2 + f1) * 0.25f;
            if (g_game.IsShowingReplay())
                score *= krHitScoreScale;
            if (rng->Float() < score) {
                CrashStartPart(dyn, &box.hi, rng, rel.z);
                if (!g_game.IsShowingReplay())
                    return;
                if (g_fe_5A3759)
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
void SCrashCar::Func_10EC10(const CPartVec3 *vel, int unused, float limit, bool noNet)
{
    CONV_STACK(unused);
    SetPartTarget((const CPartVec3 *)&m_matrix->row[3], (CVehicle *)this);
    if (g_game.IsShowingReplay()) {
        CVec4 buf;
        CarMgrCall((CCarMgr *)&g_carMgr, (CCarView *)this, 1, 0);
        if (!noNet)
            g_netSession.Func_10C5B0(m_2429);
        if (g_fe_5A3759) {
            buf = kPartAxisY;
            ((CSlotCar *)this)->Func_125100(0x10, 0.5f, &buf);
        } else if (limit > ((const float *)vel)[2] * krSideHitShare) {
            buf = kPartAxisY;
            ((CSlotCar *)this)->Func_125100(1, 0.5f, &buf);
            if (m_2428) {
                buf = kPartAxisY;
                m_towed->Func_125100(2, 0.5f, &buf);
            }
        } else if (limit > ((const float *)vel)[2] * -krSideHitShare) {
            buf = kPartAxisY;
            ((CSlotCar *)this)->Func_125100(0x10, 0.5f, &buf);
        } else {
            buf = kPartAxisY;
            ((CSlotCar *)this)->Func_125100(2, 0.5f, &buf);
        }
        if (m_2428)
            ((CCarView *)this)->ReleaseTowed();
    }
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
    if (c->m_116C - pos.y > krDropHeight) {
        table->m_rng.Int();
        float r = (float)(unsigned)table->m_rng.a * g_breakerRandScale;
        if ((v - 8000.0f) * (1.0f / 17000.0f) > r)      // literal: the value's address is the pool's (q24x)
            SetPartTarget((const CPartVec3 *)&pos, car);
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
// ==== end of data ====
