// In-game effects, second half (config/tu_split.csv tu 480, 0x17C0F0-0x17E100): the Crash Breaker
// state object at 0x739C60 and a few helpers over the net session. Placeholder names.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"

const float krBonusHalf     = 0.5f;
const float krBonusDouble   = 2.0f;
const float krBonusFourfold = 4.0f;
const float krBonusStep1    = 5000.0f;
const float krBonusStep2    = 10000.0f;
const float krBonusStep3    = 20000.0f;

#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "fx/fxtypes.h"
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "net/netsession_min.h"
#include "core/conv.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "app/racetask.h"
#include "audio/sfxplayer.h"
#include "score/boostbar.h"
#include "cg1/math_001.h"
#include "core/maths.h"
#include "render/water.h"
#include "debug/entitymgr.h"
#include "game/eventrequest.h"
#include <string.h>
#include "vehicle/netsnapshot.h"
#include "world/worldenv.h"
#include "audio/sound3d.h"
#include "gamemodes/modes007.h"
#include "render/graphicsmgr.h"

// ---- CModelFx1::Update (0x17CBB0): the shadow-quad overlay of a model effect ----------------------------------
#include "physics/physicsdebug.h"
#include "rw/rwcore.h"
#include "core/matrix.h"
#include "core/colour.h"
#include "race/playerflow.h"
#include "vehicle/vehiclemodelset.h"
#include <xtl.h>

// The file's own constants, in the game's order (row 480 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krShortestTimeA  = 0.1f;
const float krShortestTimeB  = 0.1f;
const float krNoTime         = 1.0f;
const float krBreakerIdScale = 1.69f;
const float krBreakerLowest  = -3.0f;
const float krBreakerHighest = 3.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants480(float r) { return r * krBonusStep3 + r * krBreakerLowest + r * krBreakerHighest; }
extern float g_debugQuadAlpha;          // 0x004A1D34
#include "core/vec4init.h"
extern SVec4Init g_fxModelExtentData;  // 0x00415EC0 (half extents of the box)
extern SVec4Init g_fxModelColourData;  // 0x00415EF0 (vertex colour, set through CRGBA::Set)
// A texture coordinate pair; the game copies whole pairs (two integer moves), not the floats.
struct SModelFxUV { float u, v; };
// (q34x) The same pair made from two numbers: LTCG runs the constructor itself and leaves the bytes in the game's block of such objects.
struct SModelFxUVInit : SModelFxUV { SModelFxUVInit(float au, float av) { u = au; v = av; } };
extern SModelFxUVInit g_fxModelUV[3];   // 0x00415ED0 (u, v of the lo and left/right corners)
extern SModelFxUVInit g_fxModelUV2;     // 0x004A3ED0

// Raw byte/field access to the parts of CBreakerState fxtypes.h leaves as padding.
static inline char *BreakerFlags(CBreakerState *s) { return (char *)s + 0x4f4; }   // per-slot flag bytes
static inline bool &BreakerFlag4F8(CBreakerState *s) { return *(bool *)((char *)s + 0x4f8); }

static __forceinline int BreakerFindCar(const CBreakerState *state, int car)
{
    for (int i = 0; i < state->m_numCars; i++) {
        if (state->m_cars[i] == car)
            return i;
    }
    return -1;
}

// The session's host object (g_session+0x1b8): only vtable slots 39, 40 and 42 are used here.
class CSessionHost
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14();
    virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23(); virtual void V24();
    virtual void V25(); virtual void V26(); virtual void V27(); virtual void V28(); virtual void V29();
    virtual void V30(); virtual void V31(); virtual void V32(); virtual void V33(); virtual void V34();
    virtual void V35(); virtual void V36(); virtual void V37(); virtual void V38();
    virtual bool V39(); virtual bool V40(); virtual void V41(); virtual bool V42();
};
// The game re-reads g_session and the host pointer for each call.
#define SESSION_HOST() (*(CSessionHost **)((char *)g_session + 0x1b8))

extern SVec4Init g_fxModel2ColourData;  // 0x00416010 (vertex colour of the second debug box)

// FUNCTION: 0x0017d790 ?Init@C_vt_003B122C@@UAE_NXZ
// Resets the breaker tracker (see BreakerAddCar) for a new race: seeds the m_10/m_14 words, clears the 66 car
// slots, both players' times, awards (9 = none) and flags, the recent-car ring (times -1), and copies
// three rule flags from the current game mode (all false without one).
bool C_vt_003B122C::Init()
{
    m_14 = 0x2b9d6f8;
    m_10 = (int)0xfd462907;
    for (int i = 0; i < 0x42; i++) {
        m_cars[i] = 0;
        m_ids[i] = 0;
        m_hit[i] = false;
    }
    for (int k = 0; k < 2; k++) {
        memset(m_times[k], 0, sizeof(m_times[k]));
        for (int j = 0; j < 5; j++)
            m_awards[k][j] = 9;
        memset(m_flags3[k], 0, sizeof(m_flags3[k]));
        memset(m_flags3[k], 0, sizeof(m_flags3[k]));
        m_460[k] = 0;
        m_4f2[k] = 0;
        m_4f4[k] = 0;
        m_4f6[k] = 0;
    }
    m_08 = 0;
    m_numCars = 0;
    m_4fb = false;
    if (g_game.current->mode) {
        // matching: the first vcall goes through a local copy of the mode pointer (three direct
        // g_game.current->mode reads: 12, the mode loads take EAX)
        CB3GameMode *mode = g_game.current->mode;
        m_4f8 = mode->V42();
        m_4f9 = g_game.current->mode->V40();
        m_4fa = g_game.current->mode->V39();
    } else {
        m_4f8 = false;
        m_4f9 = false;
        m_4fa = false;
    }
    for (int i = 0; i < 8; i++)
        m_recentCars[i] = 0;
    for (int i = 0; i < 8; i++)
        m_recentTimes[i] = -krNoTime;
    m_recentHead = 0;
    m_override = -1;
    return true;
}

// FUNCTION: 0x0017d980
void BreakerAddCar(CBreakerState *state, char *car)
{
    if (BreakerFindCar(state, (int)car) != -1)
        return;
    int n = state->m_numCars;
    char *prog = *(char **)(car + 0x13f4);
    int side = *(char *)(prog + 0x19bc);
    int lo = *(int *)(prog + 0x1970);
    int hi = *(int *)(prog + 0x1974);
    for (int i = 0; i < 128; i++) {
        if (lo == g_laneKeys[i].lo && hi == g_laneKeys[i].hi) {
            state->m_hit[n] = true;
            state->m_ids[state->m_numCars] = g_laneValues[i];
            state->m_times[0][side * 0x42 + state->m_numCars] = g_k3A2928;
            break;
        }
    }
    state->m_cars[state->m_numCars] = (int)car;
    state->m_numCars++;
}

// FUNCTION: 0x0017da40
void __stdcall BreakerAddTracked(CBreakerState *state, char *car, char *obj, bool hit)
{
    if (BreakerFindCar(state, (int)car) != -1)
        return;
    state->m_hit[state->m_numCars] = hit;
    state->m_cars[state->m_numCars] = (int)car;
    state->m_ids[state->m_numCars] = g_breakerIdBase[*(unsigned char *)(obj + 0x176)];
    state->m_numCars++;
}

// FUNCTION: 0x0017dab0
void BreakerHit(char *player, char *car, CBreakerState *state)
{
    int n = state->m_numCars;
    for (int i = 0; i < n; i++) {
        if (state->m_cars[i] == (int)car) {
            if (i == -1)
                return;
            int side;
            if (player)
                side = *(char *)(*(char **)(player + 0x13f4) + 0x19bc);
            else
                side = *(char *)(car + 0x218);
            state->m_hit[i] = true;
            float *t = &state->m_times[0][side * 0x42 + i];
            if (*t < g_k3A69C4)
                *t = g_k3A69C4;
            return;
        }
    }
}

// FUNCTION: 0x0017db20 ?BreakerSlotShare@@YGHPAUCBreakerState@@H@Z (w2c MATCH 25 -> 0 (permuter, 7 s): no `k` local, the compare written `(g_k3A69C4 > times) == 0` instead of `!(k > times)`, which puts the slot==0 sete before the comiss; history: NONMATCHING structure/stack slot and loop match; differs in total/pointer register roles (ebx/ebp swapped), (slot==0) lowered via neg/sbb vs xor/cmp-mem/sete, 0.1 constant load order; tried: 2D vs flat index, pointer vs index walk, local for slot==0, volatile slot, decl order. esc331: a plain `for (i < m_numCars)` loop indexing m_cars[i] (the pointer walk is the compiler's): the game's `jbe` entry test and the EBP push after it (EBP only lives in the loop) now match, 41 -> 25. Left: the time's address lands in ECX (game EDX) and the game computes slot==0 (xor/cmp/sete) before the 0.1 comiss where ours sinks it after the ja; tried: m_times[slot][i] at every use vs a pointer (same), k inline, ternary frac, a reused flat index variable (25 each), _mm_comigt_ss (86: and-esp frame). Class: register/sink tie)
int __stdcall BreakerSlotShare(CBreakerState *state, int slot)
{
    CONV_STACK(slot);
    int total = 0;
    for (int i = 0; i < state->m_numCars; i++) {
        {
            int id = BreakerId(state, state->m_cars[i]);
            if (id > 0) {
                bool add = true;
                if (BreakerFlag4F8(state)) {
                    float frac = 0.0f;
                    if (!(state->m_times[slot][i] > 0.0f)) {
                        add = false;
                    } else {
                        int sw = slot == 0;
                        if ((g_k3A69C4 > state->m_times[slot][i]) == 0)
                            frac = state->m_times[slot][i] / (state->m_times[sw][i] + state->m_times[slot][i]);
                        id = (int)((float)id * frac);
                    }
                }
                if (add)
                    total += id;
            }
        }
    }
    return total;
}

// FUNCTION: 0x0017dbe0 ?AwardTotal@CBreakerState@@QAEHH@Z
// The scores are the named .rdata const objects 0x3A3408/0x3A340C/0x3A35E4 (outside the LTCG float pool), not
// literals: with literals the hoisted loads took XMM1/XMM3 the other way round (sv63_03).
// Whole-program link (w51p, score 3): LTCG folds g_k3A3408 into the pool literal 5000.0f that trafficmodels.obj also
// holds while g_k3A340C / g_k3A35E4 stay objects, so the hoisted loads come out xmm1=10000 xmm2=20000 xmm3=5000 and
// the case blocks lay out [2,1,3] (game [3,2,1]). Literals in the source give 2 in the link and the harness; opaque
// non-/GL consts 21; case order 3,2,1 gives 2 in the harness.
// f38ab: the cause is outside this file. LTCG keeps one symbol per float value for the whole program, chosen by the
// first function compiled that uses it (highest address first). In our link that is CB3TrafficSystem::UpdateLoad
// 0x1A13F0 through CVehicleSprings::SetDefaults' literal 5000.0f, so `__real@459c4000` represents 5000 and this
// function's g_k3A3408 read is re-routed to it; in the game all 12 users of 5000 read the named object 0x3A3408.
// f39d: SetDefaults reads g_k3A3408 now (include/physics/vehiclestats.h); relink f39d_k1: this function matches in
// the link, 0 lost. Literals
// 5000.0f / 10000.0f here with g_k3A35E4 kept: 2 (loads 20000, 10000, 5000). docs/research/batches/f38ab.md.
int CBreakerState::AwardTotal(int slot)
{
    float total = 0.0f;
    int n = m_numAwards[slot];
    if (n > 0) {
        const int *p = m_awards[slot];
        do {
            switch (*p) {
            case 1: total += krBonusStep1; break;
            case 2: total += krBonusStep2; break;
            case 3: total += g_k3A35E4; break;
            }
            p++;
            n--;
        } while (n != 0);
    }
    return (int)total;
}

// FUNCTION: 0x0017dc40
int BreakerKind(const CBreakerState *state, unsigned char a, unsigned char b)
{
    if (a & 1)
        return 4;
    if (state->m_4fa) {
        if (b & 1)
            return 4;
        if ((a & 4) && (b & 4))
            return 6;
        if ((a & 2) && (b & 2))
            return 5;
        return 9;
    }
    if (a & 4)
        return 6;
    return (a & 2) == 2 ? 5 : 9;
}

// FUNCTION: 0x0017dca0
int BreakerScale(int b, int a, int mode)
{
    int r = a + b;
    switch (mode) {
    case 4:
        r = (int)((float)r * krBonusFourfold);
        break;
    case 2:
        r = (int)((float)r * krBonusDouble);
        break;
    case -2:
        r = (int)((float)r * krBonusHalf);
        break;
    }
    if (g_breakerState.m_override != -1)
        r = g_breakerState.m_override;
    return r;
}

// FUNCTION: 0x0017dcf0
void CBreakerState::AddAward(int slot, int kind)
{
    if (m_numAwards[slot] < 5) {
        m_awards[slot][m_numAwards[slot]] = kind;
        m_numAwards[slot]++;
    }
}

// FUNCTION: 0x0017dd20 ?Func_17DD20@CBreakerState@@QAEXPADMM0@Z
void CBreakerState::Func_17DD20(char *car, float a, float b, char *other)
{
    CONV_STACK(other);
    int ia = BreakerFindCar(this, (int)car);
    int ib = BreakerFindCar(this, (int)other);
    float x1 = m_times[0][ia];
    float x2 = m_times[1][ia];
    float x3 = m_times[0][ib];
    float x4 = m_times[1][ib];
    m_times[0][ia] = 1.0f / (x4 + x3) * x3 * a + x1;
    m_times[1][ia] = 1.0f / (x4 + x3) * x4 * a + x2;
    m_times[0][ib] = 1.0f / (x2 + x1) * x1 * b + x3;
    m_times[1][ib] = 1.0f / (x2 + x1) * x2 * b + x4;
    if (m_times[0][ia] > 0.0f && 0.1f > m_times[0][ia])
        m_times[0][ia] = krShortestTimeA;
    if (m_times[1][ia] > 0.0f && 0.1f > m_times[1][ia])
        m_times[1][ia] = krShortestTimeB;
    if (m_times[0][ib] > 0.0f && 0.1f > m_times[0][ib])
        m_times[0][ib] = 0.1f;
    if (m_times[1][ib] > 0.0f && 0.1f > m_times[1][ib])
        m_times[1][ib] = 0.1f;
}

// FUNCTION: 0x0017deb0
unsigned char BreakerPlayedCount(CBreakerState *state, int slot)
{
    unsigned char n = 0;
    for (int i = 0; i < state->m_numCars; i++) {
        if (state->m_times[slot][i] > 0.0f)
            n++;
    }
    if (n > 0)
        n--;
    return n;
}


static __forceinline int BreakerFindCarN(const CBreakerState *state, int car)
{
    int n = state->m_numCars;
    for (int i = 0; i < n; i++) {
        if (state->m_cars[i] == car)
            return i;
    }
    return -1;
}

// FUNCTION: 0x0017df50 ?BreakerId@@YAHPAUCBreakerState@@H@Z
int BreakerId(CBreakerState *state, int car)
{
    int i = BreakerFindCarN(state, car);
    if (i == -1) {
        return 0;
    }
    float f = *(float *)(*(char **)(car + 0xcc4) + 0x370);
    if (f < 0.1f) {
        f = 0.1f;
    }
    f *= krBreakerIdScale;
    if (1.0f < f) {
        f = 1.0f;
    }
    int v = (int)(state->m_ids[i] * f);
    if (100000 < v) {
        v = 100000;
    }
    int a = state->m_10;
    a = (a << 16) + (a >> 16);
    a = state->m_10 = a + state->m_14;
    state->m_14 = a + state->m_14;
    float r = g_breakerRandScale * (unsigned)state->m_10;
    r *= -1.0f;
    r *= -25.0f;
    return v - (int)r;
}

// FUNCTION: 0x0017e030 ?CrashBreakersLeft@@
// match_m25: the game's [esi+ebx+0x4f4] (slot as the SIB base) needs slot declared before state: in
// [a + b + K] VC makes the earlier-declared variable the base. The parameter order is otherwise invisible
// (slot=ESI, state is the only stack argument).
int __stdcall CrashBreakersLeft(int slot, CBreakerState *state)
{
    CONV_STACK(state);
    if (g_game.IsShowingReplay() && !BreakerFlags(state)[slot]) {
        int left;
        if (state->m_4fa) {
            left = *(int *)((char *)g_735524 + 0x3ac) - state->m_numCars;
            if (*((char *)g_raceState.racers[0] + 0x18fa))
                left++;
            if (*((char *)g_raceState.racers[1] + 0x18fa))
                left++;
        } else {
            left = *(int *)((char *)g_735524 + 0x3ac) - BreakerPlayedCount(state, slot);
        }
        if (left >= 0)
            return left;
    }
    return 0;
}

// FUNCTION: 0x0017e0c0
void BreakerRefresh(CBreakerState *state)
{
    for (int i = 0; i < 0x42; i++) {
        if (state->m_cars[i])
            state->m_ids[i] = BreakerId(state, state->m_cars[i]);
    }
    state->m_4a8 = false;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/vec4init.h"
extern const float g_k3A3408 = 5000.0f;                  // 0x003A3408   // q6x: until C_vt_003B1188.cpp, race_001.cpp, rdataconst.h, trafficmodels.cpp, vehiclestats.h read krBonusStep1
extern const float g_k3A340C = 10000.0f;                 // 0x003A340C   // q6x: until profile_001.cpp, race_001.cpp, radialblur.cpp, rdataconst.h read krBonusStep2
extern const float g_k3A35E4 = 20000.0f;                 // 0x003A35E4
SVec4Init g_fxModelExtentData(0.0f, 1.4f, 0.0f, 0.0f);   // 0x00415EC0
SModelFxUVInit g_fxModelUV[3] = {                        // 0x00415ED0
    SModelFxUVInit(1.0f, 1.0f), SModelFxUVInit(0.0f, 1.0f), SModelFxUVInit(1.0f, 0.0f),
};
SVec4Init g_fxModelColourData(0.6f, 0.6f, 0.6f, 1.0f);   // 0x00415EF0
SVec4Init g_fxModel2ColourData(0.5f, 0.5f, 0.5f, 1.0f);  // 0x00416010
SModelFxUVInit g_fxModelUV2(0.0f, 0.0f);                 // 0x004A3ED0
// ==== end of data ====
