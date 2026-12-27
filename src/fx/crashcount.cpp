// The count of a crash (g_breakerState, 0x739C60; vtable 0x3B122C): which cars are in it and what each is worth, how they are
// shared out between two players, the bonuses taken, and how many cars the crash breaker still needs.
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
const float krBonusStep1    = 5000.0f;                   // 0x003A3408 (must stay without external linkage, like the next)
const float krBonusStep2    = 10000.0f;                  // 0x003A340C
const float krBonusStep3    = 20000.0f;
extern __declspec(selectany) const float g_k3A3408 = 5000.0f;       // names of the same numbers for other files (carbody.cpp reads this object)
extern __declspec(selectany) const float g_k3A340C = 10000.0f;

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
#include "cg1/intersection.h"
#include "core/maths.h"
#include "render/water.h"
#include "debug/entitymgr.h"
#include "game/eventrequest.h"
#include <string.h>
#include "vehicle/netsnapshot.h"
#include "world/worldenv.h"
#include "audio/sound3d.h"
#include "gamemodes/offlinemodes.h"
#include "render/graphicsmgr.h"

#include "physics/physicsdebug.h"
#include "rw/rwcore.h"
#include "core/matrix.h"
#include "core/colour.h"
#include "race/playerflow.h"
#include "vehicle/vehiclemodelset.h"
#include <xtl.h>

// The file's own constants, in the game's order.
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


// FUNCTION: 0x0017d790 ?Init@CB3CrashScore@@UAE_NXZ
// Resets the breaker tracker (see BreakerAddCar) for a new race: seeds the m_10/m_14 words, clears the 66 car
// slots, both players' times, awards (9 = none) and flags, the recent-car ring (times -1), and copies
// three rule flags from the current game mode (all false without one).
bool CB3CrashScore::Init()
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
        // must stay: the first call through a local, the other two through g_game
        CB3StageLogic *mode = g_game.current->mode;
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
        if (lo == g_trafficVehicleIds[i].lo && hi == g_trafficVehicleIds[i].hi) {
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

// FUNCTION: 0x0017db20 ?BreakerSlotShare@@YGHPAUCBreakerState@@H@Z
// The worth of all cars for one player. With m_4f8 each car's worth is shared between the two players by their m_times.
// `(a > b) == 0` must stay.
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
// The sum of the player's cash bonuses. Must stay the named constants 0x3A3408 / 0x3A340C / 0x3A35E4, not numbers.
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
// How many more cars have to crash before the player gets the crash breaker (g_735524+0x3AC is the event's number).
// The order of the parameters must stay.
int __stdcall CrashBreakersLeft(int slot, CBreakerState *state)
{
    CONV_STACK(state);
    if (g_game.IsCrashMode() && !BreakerFlags(state)[slot]) {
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
// ==== end of data ====
