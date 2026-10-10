// In-game effects, second half (config/tu_split.csv tu 480, 0x17C0F0-0x17E100): the Crash Breaker
// state object at 0x739C60 and a few helpers over the net session. Placeholder names.
#include "fx/fxtypes.h"
#include "net/netsession_min.h"
#include "core/conv.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "app/racetask.h"

// FUNCTION: 0x0017c0f0
void NetPlayersFlag4D9A(CNetSession *s)
{
    for (int i = 0; i < s->m_numPlayers; i++) {
        char *p = (char *)s->m_players[i];
        if (p) {
            *(int *)(p + 0x4da0) = 5;
            *(bool *)(p + 0x4d9a) = true;
        }
    }
}

// FUNCTION: 0x0017c130
void NetPlayersFlag4D9B(CNetSession *s)
{
    for (int i = 0; i < s->m_numPlayers; i++) {
        char *p = (char *)s->m_players[i];
        if (p) {
            *(int *)(p + 0x4da0) = 5;
            *(bool *)(p + 0x4d9b) = true;
        }
    }
}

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
            state->m_times[0][side * 0x42 + state->m_numCars] = 100.0f;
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
            if (*t < 0.1f)
                *t = 0.1f;
            return;
        }
    }
}

// FUNCTION: 0x0017db20 ?BreakerSlotShare@@YGHPAUCBreakerState@@H@Z (NONMATCHING structure/stack slot and loop match; differs in total/pointer register roles (ebx/ebp swapped), (slot==0) lowered via neg/sbb vs xor/cmp-mem/sete, 0.1 constant load order; tried: 2D vs flat index, pointer vs index walk, local for slot==0, volatile slot, decl order)
int __stdcall BreakerSlotShare(CBreakerState *state, volatile int slot)
{
    const int *p = state->m_cars;
    int total = 0;
    int i = 0;
    if (state->m_numCars != 0) {
        do {
            int id = BreakerId(state, *p);
            if (id > 0) {
                bool add = true;
                if (BreakerFlag4F8(state)) {
                    float frac = 0.0f;
                    const float *t = &((float *)state->m_times)[slot * 0x42 + i];
                    if (!(*t > 0.0f)) {
                        add = false;
                    } else {
                        int sw = slot == 0;
                        if (*t >= 0.1f)
                            frac = *t / (((float *)state->m_times)[sw * 0x42 + i] + *t);
                        id = (int)((float)id * frac);
                    }
                }
                if (add)
                    total += id;
            }
            i++;
            p++;
        } while (i < state->m_numCars);
    }
    return total;
}

// FUNCTION: 0x0017dbe0 ?AwardTotal@CBreakerState@@QAEHH@Z (NONMATCHING only the order of the three addss blocks (original lays out case 3, 2, 1; compiler gives 1, 2, 3); tried: switch with case orders 1-2-3/3-2-1/2-3-1/3-1-2/2-1-3, default label, if-chain, for loop, unsigned/int count)
int CBreakerState::AwardTotal(int slot)
{
    float total = 0.0f;
    int n = m_numAwards[slot];
    if (n > 0) {
        const int *p = m_awards[slot];
        do {
            switch (*p) {
            case 1: total += 5000.0f; break;
            case 2: total += 10000.0f; break;
            case 3: total += 20000.0f; break;
            }
            p++;
            n--;
        } while (n != 0);
    }
    return (int)total;
}

// FUNCTION: 0x0017dc40
int BreakerKind(unsigned char a, unsigned char b, const CBreakerState *state)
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
int BreakerScale(int a, int mode, int b)
{
    int r = a + b;
    switch (mode) {
    case 4:
        r = (int)((float)r * 4.0f);
        break;
    case 2:
        r = (int)((float)r * 2.0f);
        break;
    case -2:
        r = (int)((float)r * 0.5f);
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
    const int *p = state->m_cars;
    for (int i = 0; i < n; i++, p++) {
        if (*p == car)
            return i;
    }
    return -1;
}

// FUNCTION: 0x0017df50 ?BreakerIdBody@@YAHPAUCBreakerState@@H@Z (NONMATCHING body and loop shape match; only the entry registers differ: ours state=ECX car=EAX, original state=EAX car=ECX. Named BreakerIdBody so that BreakerRefresh/BreakerSlotShare keep calling the harness stand-in BreakerId with the original convention; tried: for/while/pointer loops, hoisted n, swapped param order, inline find helper)
int BreakerIdBody(CBreakerState *state, int car)
{
    int i = BreakerFindCarN(state, car);
    if (i == -1)
        return 0;
    float f = *(float *)(*(char **)(car + 0xcc4) + 0x370);
    if (f < 0.1f)
        f = 0.1f;
    f = f * 1.69f;
    if (f > 1.0f)
        f = 1.0f;
    int v = (int)((float)state->m_ids[i] * f);
    if (v > 100000)
        v = 100000;
    int a = state->m_10;
    int b = state->m_14;
    a = (a << 16) + (a >> 16);
    a += b;
    state->m_10 = a;
    state->m_14 = a + b;
    float r = (float)(unsigned)state->m_10 * g_breakerRandScale;
    r = r * -1.0f;
    r = r * -25.0f;
    return v - (int)(unsigned)r;
}

// FUNCTION: 0x0017e030 ?CrashBreakersLeft@@
// match_m25: the game's [esi+ebx+0x4f4] (slot as the SIB base) needs slot declared before state: in
// [a + b + K] VC makes the earlier-declared variable the base. The parameter order is otherwise invisible
// (slot=ESI, state is the only stack argument).
int __stdcall CrashBreakersLeft(int slot, CBreakerState *state)
{
    CONV_STACK(state);
    if (g_race.IsShowingReplay() && !BreakerFlags(state)[slot]) {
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
