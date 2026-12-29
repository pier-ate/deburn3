// The count of a crash (g_crashScore, 0x739C60; vtable 0x3B122C): which cars are in it and what each is worth, how they are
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
#include "core/rdataconst.h"
#include "net/netsession.h"
#include "core/conv.h"
#include "game/b3game.h"
#include "game/racers.h"
#include "physics/cardamage.h"
#include "traffic/trafficcar.h"
#include "app/racetask.h"
#include "audio/sfxplayer.h"
#include "score/boostbar.h"
#include "cg1/intersection.h"
#include "core/maths.h"
#include "render/viewrender.h"
#include "world/entitymgr.h"
#include "game/eventrequest.h"
#include <string.h>
#include "vehicle/snapshotbuffer.h"
#include "world/eventdata.h"
#include "audio/sound3d.h"
#include "gamemodes/offlinemodes.h"
#include "render/graphicsmgr.h"

#include "physics/physicsdebug.h"
#include "rw/rwcore.h"
#include "core/matrix.h"
#include "core/colour.h"
#include "race/playerflow.h"
#include "world/eventmarkers.h"
#include <xtl.h>

// The file's own constants, in the game's order.
const float krLeastShareA  = 0.1f;
const float krLeastShareB  = 0.1f;
const float krNoTime         = 1.0f;
const float krBreakerWearScale = 1.69f;
const float krBreakerLowest  = -3.0f;
const float krBreakerHighest = 3.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants480(float r) { return r * krBonusStep3 + r * krBreakerLowest + r * krBreakerHighest; }
extern float g_debugQuadAlpha;          // 0x004A1D34
#include "core/vec4init.h"

static __forceinline int CrashScoreFindCar(const CB3CrashScore *state, int car)
{
    for (int i = 0; i < state->m_numCars; i++) {
        if (state->m_cars[i] == car)
            return i;
    }
    return -1;
}

// FUNCTION: 0x0017d790 ?Prepare@CB3CrashScore@@UAE_NXZ
// Resets the count for a new race: seeds its random numbers, clears the 66 cars, both players' shares, cash bonuses (9 = none)
// and pickups and the ring of the last eight wrecks (times -1), and asks the current game mode for three of its rules (all false
// without one).
bool CB3CrashScore::Prepare()
{
    m_randB = 0x2b9d6f8;
    m_randA = (int)0xfd462907;
    for (int i = 0; i < 0x42; i++) {
        m_cars[i] = 0;
        m_carValues[i] = 0;
        m_hit[i] = false;
    }
    for (int k = 0; k < 2; k++) {
        memset(m_shares[k], 0, sizeof(m_shares[k]));
        for (int j = 0; j < 5; j++)
            m_cashBonuses[k][j] = 9;
        memset(m_multiplierPickups[k], 0, sizeof(m_multiplierPickups[k]));
        memset(m_multiplierPickups[k], 0, sizeof(m_multiplierPickups[k]));
        m_460[k] = 0;
        m_numCashBonuses[k] = 0;
        m_breakerGiven[k] = 0;
        m_breakerUsed[k] = 0;
    }
    m_08 = 0;
    m_numCars = 0;
    m_scoreStealer = false;
    if (g_game.current->mode) {
        // must stay: the first call through a local, the other two through g_game
        CB3StageLogic *mode = g_game.current->mode;
        m_battleScoring = mode->UseCrashBattleScoring();
        m_crashBattle = g_game.current->mode->IsCrashBattle();
        m_cooperative = g_game.current->mode->IsCooperative();
    } else {
        m_battleScoring = false;
        m_crashBattle = false;
        m_cooperative = false;
    }
    for (int i = 0; i < 8; i++)
        m_recentCars[i] = 0;
    for (int i = 0; i < 8; i++)
        m_recentTimes[i] = -krNoTime;
    m_recentHead = 0;
    m_override = -1;
    return true;
}

// Adds a racer's car to the list of cars that count. If it is a traffic model it has a worth and counts for its driver at once.
// FUNCTION: 0x0017d980
void CrashScoreAddCar(CB3CrashScore *state, char *car)
{
    if (CrashScoreFindCar(state, (int)car) != -1)
        return;
    int n = state->m_numCars;
    CRacer *racer = ((SFxCar *)car)->m_racer;
    int side = racer->progress.slot;
    int lo = racer->progress.carIdLow;     // the id of the racer's car
    int hi = racer->progress.carIdHigh;
    for (int i = 0; i < 128; i++) {
        if (lo == g_trafficVehicleIds[i].lo && hi == g_trafficVehicleIds[i].hi) {
            state->m_hit[n] = true;
            state->m_carValues[state->m_numCars] = g_vehicleCrashValues[i];
            state->m_shares[0][side * 0x42 + state->m_numCars] = kHundred;
            break;
        }
    }
    state->m_cars[state->m_numCars] = (int)car;
    state->m_numCars++;
}

// Adds a traffic car (`obj` is its traffic record) with the worth of its model.
// FUNCTION: 0x0017da40
void __stdcall CrashScoreAddTracked(CB3CrashScore *state, char *car, char *obj, bool hit)
{
    if (CrashScoreFindCar(state, (int)car) != -1)
        return;
    state->m_hit[state->m_numCars] = hit;
    state->m_cars[state->m_numCars] = (int)car;
    state->m_carValues[state->m_numCars] = g_trafficCrashValues[((CB3TrafficVehicle *)obj)->m_modelIndex];
    state->m_numCars++;
}

// `player`'s car has crashed `car` (0: the racer whose crash the wreck belongs to, CCarFields::m_racerIndex): it counts from now
// on, with a share of at least 0.1 for that player.
// FUNCTION: 0x0017dab0
void CrashScoreHit(char *player, char *car, CB3CrashScore *state)
{
    int n = state->m_numCars;
    for (int i = 0; i < n; i++) {
        if (state->m_cars[i] == (int)car) {
            if (i == -1)
                return;
            int side;
            if (player)
                side = ((SFxCar *)player)->m_racer->progress.slot;
            else
                side = ((SFxCar *)car)->m_slot;
            state->m_hit[i] = true;
            float *t = &state->m_shares[0][side * 0x42 + i];
            if (*t < kTenth)
                *t = kTenth;
            return;
        }
    }
}

// FUNCTION: 0x0017db20 ?CrashDamageOf@@YGHPAVCB3CrashScore@@H@Z
// The worth of all cars for one player. With m_battleScoring each car's worth is shared between the two players by their m_shares.
// `(a > b) == 0` must stay.
int __stdcall CrashDamageOf(CB3CrashScore *state, int slot)
{
    CONV_STACK(slot);
    int total = 0;
    for (int i = 0; i < state->m_numCars; i++) {
        {
            int worth = CrashedCarValue(state, state->m_cars[i]);
            if (worth > 0) {
                bool add = true;
                if (state->m_battleScoring) {
                    float frac = 0.0f;
                    if (!(state->m_shares[slot][i] > 0.0f)) {
                        add = false;
                    } else {
                        int other = slot == 0;
                        if ((kTenth > state->m_shares[slot][i]) == 0)
                            frac = state->m_shares[slot][i] / (state->m_shares[other][i] + state->m_shares[slot][i]);
                        worth = (int)((float)worth * frac);
                    }
                }
                if (add)
                    total += worth;
            }
        }
    }
    return total;
}

// FUNCTION: 0x0017dbe0 ?AwardTotal@CB3CrashScore@@QAEHH@Z
// The sum of the player's cash bonuses. Must stay the named constants 0x3A3408 / 0x3A340C / 0x3A35E4, not numbers.
int CB3CrashScore::AwardTotal(int slot)
{
    float total = 0.0f;
    int n = m_numCashBonuses[slot];
    if (n > 0) {
        const int *p = m_cashBonuses[slot];
        do {
            switch (*p) {
            case PICKUP_CASH_1: total += krBonusStep1; break;
            case PICKUP_CASH_2: total += krBonusStep2; break;
            case PICKUP_CASH_3: total += k20000; break;
            }
            p++;
            n--;
        } while (n != 0);
    }
    return (int)total;
}

// Which pickup changes the score (EPickupKind, 9: none), from the flags of the player and of the partner (1 heartbreaker, 2 x2,
// 4 x4). In a co-operative event a multiplier needs both players, the heartbreaker only one.
// FUNCTION: 0x0017dc40
int MultiplierKind(const CB3CrashScore *state, unsigned char pickups, unsigned char partnerPickups)
{
    if (pickups & 1)
        return PICKUP_HEARTBREAKER;
    if (state->m_cooperative) {
        if (partnerPickups & 1)
            return PICKUP_HEARTBREAKER;
        if ((pickups & 4) && (partnerPickups & 4))
            return PICKUP_MULTIPLIER_2;
        if ((pickups & 2) && (partnerPickups & 2))
            return PICKUP_MULTIPLIER_1;
        return 9;
    }
    if (pickups & 4)
        return PICKUP_MULTIPLIER_2;
    return (pickups & 2) == 2 ? PICKUP_MULTIPLIER_1 : 9;
}

// The sum of the two amounts, multiplied as `multiplier` (ECrashMultiplier) says. m_override replaces the result unless it is -1.
// FUNCTION: 0x0017dca0
int CrashScoreScale(int b, int a, int multiplier)
{
    int r = a + b;
    switch (multiplier) {
    case CRASHMULTIPLIER_FOUR:
        r = (int)((float)r * krBonusFourfold);
        break;
    case CRASHMULTIPLIER_DOUBLE:
        r = (int)((float)r * krBonusDouble);
        break;
    case CRASHMULTIPLIER_HALF:
        r = (int)((float)r * krBonusHalf);
        break;
    }
    if (g_crashScore.m_override != -1)
        r = g_crashScore.m_override;
    return r;
}

// FUNCTION: 0x0017dcf0
// A cash bonus for the player, of the kind PICKUP_CASH_1, _2 or _3; a sixth one is not counted.
void CB3CrashScore::AddAward(int slot, int kind)
{
    if (m_numCashBonuses[slot] < 5) {
        m_cashBonuses[slot][m_numCashBonuses[slot]] = kind;
        m_numCashBonuses[slot]++;
    }
}

// Two crashed cars touch: the players who have shares of one get more of the other, `added` of `car` and `addedOther` of `other`,
// split between them by the shares they have. A share is at least 0.1.
// FUNCTION: 0x0017dd20 ?ShareContact@CB3CrashScore@@QAEXPADMM0@Z
void CB3CrashScore::ShareContact(char *car, float added, float addedOther, char *other)
{
    CONV_STACK(other);
    int index = CrashScoreFindCar(this, (int)car);
    int otherIndex = CrashScoreFindCar(this, (int)other);
    float share0 = m_shares[0][index];
    float share1 = m_shares[1][index];
    float otherShare0 = m_shares[0][otherIndex];
    float otherShare1 = m_shares[1][otherIndex];
    m_shares[0][index] = 1.0f / (otherShare1 + otherShare0) * otherShare0 * added + share0;
    m_shares[1][index] = 1.0f / (otherShare1 + otherShare0) * otherShare1 * added + share1;
    m_shares[0][otherIndex] = 1.0f / (share1 + share0) * share0 * addedOther + otherShare0;
    m_shares[1][otherIndex] = 1.0f / (share1 + share0) * share1 * addedOther + otherShare1;
    if (m_shares[0][index] > 0.0f && 0.1f > m_shares[0][index])
        m_shares[0][index] = krLeastShareA;
    if (m_shares[1][index] > 0.0f && 0.1f > m_shares[1][index])
        m_shares[1][index] = krLeastShareB;
    if (m_shares[0][otherIndex] > 0.0f && 0.1f > m_shares[0][otherIndex])
        m_shares[0][otherIndex] = 0.1f;
    if (m_shares[1][otherIndex] > 0.0f && 0.1f > m_shares[1][otherIndex])
        m_shares[1][otherIndex] = 0.1f;
}

// How many cars the player has a share of, less one: probably his own.
// FUNCTION: 0x0017deb0
unsigned char CarsCrashedBy(CB3CrashScore *state, int slot)
{
    unsigned char n = 0;
    for (int i = 0; i < state->m_numCars; i++) {
        if (state->m_shares[slot][i] > 0.0f)
            n++;
    }
    if (n > 0)
        n--;
    return n;
}


static __forceinline int CrashScoreFindCarN(const CB3CrashScore *state, int car)
{
    int n = state->m_numCars;
    for (int i = 0; i < n; i++) {
        if (state->m_cars[i] == car)
            return i;
    }
    return -1;
}

// The worth of a wreck: that of its model by how damaged it is, at most 100,000, less a random amount of up to 25 so that the
// numbers do not look round.
// FUNCTION: 0x0017df50 ?CrashedCarValue@@YAHPAVCB3CrashScore@@H@Z
int CrashedCarValue(CB3CrashScore *state, int car)
{
    int i = CrashScoreFindCarN(state, car);
    if (i == -1) {
        return 0;
    }
    float f = ((SFxCar *)car)->m_damage->fx.totalWear;
    if (f < 0.1f) {
        f = 0.1f;
    }
    f *= krBreakerWearScale;
    if (1.0f < f) {
        f = 1.0f;
    }
    int v = (int)(state->m_carValues[i] * f);
    if (100000 < v) {
        v = 100000;
    }
    int a = state->m_randA;
    a = (a << 16) + (a >> 16);
    a = state->m_randA = a + state->m_randB;
    state->m_randB = a + state->m_randB;
    float r = g_breakerRandScale * (unsigned)state->m_randA;
    r *= -1.0f;
    r *= -25.0f;
    return v - (int)r;
}

// FUNCTION: 0x0017e030 ?CrashBreakerVehiclesRemaining@@
// How many more cars have to crash before the player gets the crash breaker (m_crashBreakerCars is the event's number).
// The order of the parameters must stay.
int __stdcall CrashBreakerVehiclesRemaining(int slot, CB3CrashScore *state)
{
    CONV_STACK(state);
    if (g_game.IsCrashMode() && !state->m_breakerGiven[slot]) {
        int left;
        if (state->m_cooperative) {
            left = g_currentEvent->m_crashBreakerCars - state->m_numCars;
            if (g_raceState.racers[0]->progress.crashing)
                left++;
            if (g_raceState.racers[1]->progress.crashing)
                left++;
        } else {
            left = g_currentEvent->m_crashBreakerCars - CarsCrashedBy(state, slot);
        }
        if (left >= 0)
            return left;
    }
    return 0;
}

// At the start of the aftermath (crashmode.cpp): the worth of every model becomes that of its wreck, for the amounts shown over the
// wrecks. The players' totals have been worked out before (FillCrashScore), with random numbers of their own.
// FUNCTION: 0x0017e0c0
void CrashScoreRefresh(CB3CrashScore *state)
{
    for (int i = 0; i < 0x42; i++) {
        if (state->m_cars[i])
            state->m_carValues[i] = CrashedCarValue(state, state->m_cars[i]);
    }
    state->m_recentHead = 0;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
// ==== end of data ====
