// AI avoidance (config/tu_split.csv tu 469, 0x16C370-0x1706A0). Placeholder names.
extern const float krInvMoveTime;       // (q35x) visible outside: aiavoidance.h's g_aiRiskScale
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/movetime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fardistance.h"
#include "ai/aiavoidance.h"
#include "ai/aituning.h"
#include "core/rdataconst.h"
#include "ai/aidriver.h"
#include "game/racers.h"
#include "audio/sound3d.h"
#include "vehicle/vehiclemodel.h"
#include "core/maths.h"
#include "core/conv.h"
#include "hud/racestate.h"
#include "ai/airoad.h"
#include "world/worldenv.h"
#include "race/flowrecord.h"
#include "core/normaliseone.h"

// The file's own constants, in the game's order (row 468 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krFreeSpaceMargin = 0.2f;
const float krMinAvoidSpeed   = 50.0f;

extern int g_ai3F72C4;                  // 0x003F72C4 (starts at -1)
extern int g_ai3F72C8;                  // 0x003F72C8
extern int g_ai3F72CC;                  // 0x003F72CC
extern int g_ai3F72D0;                  // 0x003F72D0
extern int g_ai3F72D4;                  // 0x003F72D4

// p5x: one name per function: these are the inline members GenerateTarget 0x16C4B0 calls (18 sites; the compiler keeps them out of line there).
// m65x (found by m60x): the table entry in a local gives GenerateTarget one symbol more per call, which decides the order of its reloads
// (20 without, 0 with).
// FUNCTION: 0x0016c370 ?GetFreeSpace@CB3AIAvoidanceMap@@
inline float CB3AIAvoidanceMap::GetFreeSpace(int i) const
{
    int n = m_b[i];
    return (float)n * (8.0f / 255.0f);
}

// FUNCTION: 0x0016c390 ?GetCoverValue@CB3AIAvoidanceMap@@
inline float CB3AIAvoidanceMap::GetCoverValue(int i) const
{
    int n = m_c[i];
    return (float)n * (500.0f / 32767.0f);
}

// FUNCTION: 0x0016c3b0
// Caller 0x16AAA8 (the planner's InitSteering).
bool CB3AIAvoidance::Prepare()
{
    CB3AIAvoidanceMap::Prepare(m_owner);
    m_460.v = _mm_setzero_ps();
    m_470.v = _mm_setzero_ps();
    m_4ad = false;
    m_4ae = false;
    m_484 = 1.0f;
    m_480 = 0.0f;
    m_488 = 0.0f;
    m_490 = 0.0f;
    m_494 = 0.0f;
    m_498 = 0.0f;
    m_49c = 0.0f;
    m_48c = 0.0f;
    m_4ac = 0x10;
    m_tick = m_owner->m_slot % 3;
    return true;
}

// FUNCTION: 0x0016c450
// Caller 0x16AADD (the planner's UpdateSteering): every third frame.
void CB3AIAvoidance::Update()
{
    if (++m_tick >= 3) {
        m_tick = 0;
        CCarEntity *car = m_owner->m_car;
        CB3AIAvoidanceMap::Update(car ? car->m_1550 : false);
        GenerateTarget();
    }
}

// The car's position by value: the call argument's copy is made after the forward * speed product (i4a, 0x16C4B0).
static __forceinline CVec4 CarPosition(CCarEntity *car)
{
    return car->m_matrix->row[3];
}

// m60x: the racer is turning: its planner (racer +0x1A00) knows the next corner (+0x1FC == 0) and follows it (+0x1F8 = 1 or 2). Three tests, each with a
// result of its own: the compiler numbers one compare more per result, and those three numbers decide the operand order of the averages and of the two
// side sums in GenerateTarget (30 -> 11; the code of the test itself is the same with one, two or three of them).
static __forceinline bool CornerIsKnown(CAIAvoidRacer *racer)
{
    if (*(int *)((char *)racer + 0x1BFC) == 0)
        return true;
    return false;
}

static __forceinline bool IsCornerFollowed(int state)
{
    return state == 1 || state == 2;
}

static __forceinline bool IsTurning(CAIAvoidRacer *racer)
{
    return CornerIsKnown(racer) && IsCornerFollowed(*(int *)((char *)racer + 0x1BF8));
}

// m5s (34 forms, 52 holds): equal arms on R / t2 / the width 56, loop shapes 52-177, the clamp's arguments 174, forms of the inverse 52-60.
// m12s (10 builds, 52 holds): equal arms on m_441 (either read) / m_442 56, on m_440 63; m_490 read volatile 52, through a local 56.
// m21s (19 forms, 52 holds): the reciprocal as a running product 56-60, on the members 242; R through a local 174-373; the m walk as for / while 173-177.
// m47x (25 builds, 30 holds): the four operand orders (wl, wr, leftSum, rightSum) agree if the temporaries of the m_490 .. m_49c loads had numbers 2 lower
// (mod 8); dead locals move only the reciprocal (15). The copy of owner before the 1AD0h product goes with the product in a local of its own (22) or in m_owner
// read again (22, EBX / EDI exchanged). Compares turned round, helpers without a local, m_owner in a local at the top: 15-23 with 88 dead locals.
// m53x (30 holds, 35 builds): the 15 hangs on ONE product, the reciprocal's (opsort.py --force 6e:27a:4ca): any 0x40 to 0x1E0 numbers more in front of it.
// Accessors for the raw casts add none; `int n = m_b[i];` inside GetFreeSpace / GetCoverValue adds 0x20 with the same code (30), one chunk (0x20) more is
// missing: on top of that form 8 dead locals do not open it (34), 14 do (15).
// m60x (30 -> MATCH, 80 builds), three causes. 1. The class (number mod 4) of the pointer temporaries of the m_490 .. m_49c loads can be COUNTED: the head must
// number three expressions more (IsTurning's three results; 30 -> 11). Out parameters, a switch, one or two bool helpers, zero stores in another order: 30-161.
// 2. `car` and `owner` of the clear-road arm set in front of the GetSpeed call (11 -> 2). 3. The averages read back from the members (the reloads of the right and
// the left one) and the getters' local (the reload of `acc`), 2 -> 0 only together: 20 with one of them.
// FUNCTION: 0x0016c4b0
// (formerly not matching: t5x 52 -> 30 (50 builds): the last search is `if (..) while (..)` like the first one, and the car's position
// comes from CarPosition() at the third place too; the EAX/ECX/EDX rotation is then the game's. About 120 or 285 symbols more in front (dead locals,
// a measuring device) give 15, 810 of 810 instructions: the shared reciprocal's copy and the pad fall into place. Left then: the operand order of
// leftSum / rightSum (temporary numbers of wl and wr) and the copy of the owner in front of `lea edx,[ebx+1AD0h]`. k1a unchanged, 141 generated forms of the side sums and the inverse length (52 or 56+); i4a 166 -> 52 (about 2,950 climbed forms): the car's position as a by-value
// helper, the clear-road arm keeps &m_owner->m_car (set after GetSpeed in each arm, the owner behind it) and reads the
// car through it once more after operator*, no `thr` / `lo` locals, `b` before `a`, and the two averages written as
// divisions by n (VC makes the shared reciprocal; an `inv` local gave the wrong XMM order). Left: the reciprocal copied
// before the first multiply (ours loads the sum and multiplies it), an EAX/ECX/EDX rotation, one owner copy. i2a 281 -> 166 (about 370 climbed forms): the min scan calls MinF on
// both values, the free space spelled out at each use of the first search, minC reused after the scan, R before L,
// `acc /= n * 8.0f` in place of a ratio local, the second search as an `if` around the while; older scores: h11a no change, 122 climbed forms; w51r 281 re-measured, no change (conv lines all SAME, 810 vs 805 insns, 70 stack-slot / 59 regalloc rows); w49m 281 unchanged (re-measured): the last `CVec4 pos` (the game's slot 0x30, shared with a dword; ours 0x50 above the 0x38/0x40 MMX Clamp qword temps, the game has them at 0x48/0x50) hoisted to function scope and assigned at the end (`CVec4 pos; ... pos = ..`) scores 313 and drops 9 instructions (796 vs the game's 810): not a slot lever here; the second-last diff rows: ours puts minC at 0x1c and mc at 0x24 where the game shares slot 8 for both; f26a 455 -> 281: the risk loop indexes m_a off the member at each use, no `idx` local (VC then walks a pointer over m_a and rebuilds the index, the game's `lea edi,[edi+esi+0x40]` / `lea ecx,[ebx+edi]`, count in a stack slot: 422 -> 294); L and R take the midpoint first and are clamped in place (`L = (i + j) / 2; L = Clamp(L, 1, 0xFF);`: the game's final L/R copies sit in the Clamp inputs' slots 0x48/0x50: 455 -> 422); `i = lo; prev = minFree` above the `t1 < 0` clamp and `if (i > lo)` (294 -> 281); neutral: minC reused for mc (alone 0, with the clamp form +21), `wl = m_490 * inv`, no `first` local in the min scan, `0.0f > t1`, a `risk` byte local (426), an idx counter stepped in the for header (430); left: the scale constants xmm3/xmm4 swap and its register rows, the else branch's &m_owner->m_car in EDI, the R copy two instructions early, slots. w29a 455 (no change): the call set equals the game's (16 FreeSpaceAt, 2 CoverValueAt, both out of line by the inline budget); the scale constants take xmm4/xmm3 (free/cover) vs the game's xmm3/xmm4 whatever the order of the first minFree/minC statements (swapped: 461, same registers); the game's L/R copies (read as bytes at the end) sit at its qword slots 0x48/0x50 (the Clamp `a` temps' slots), ours at 0x30/0x34 beside the Clamp results; minC shares the game's lowest slot with `mc`, ours with an int; stmtsweep (24 moves): none better; the else-branch `for (i = m_441; i >= m_441 + 4; i++)` is the game's dead loop (lea eax,[ebx+4]; cmp ebx,eax; jl skip), keep it; w9d 836 -> 455, frame 0x68 = the game's: the four scan loops are plain loops (`i--; break;` for the exit that steps back, the d <= hi8 arm as `else if (t > f) { if (!(f >= minFree)) break; continue; }` = the game's layout, the `!(f >= minFree)` form gives its comiss/jb), the m_490/m_494 averages and the two side sums are locals (wl, wr, leftSum before rightSum) computed before the risk loop like the game, the L arm is the fall-through (`if (!(R-conditions)) {L} else {R}`), the mc chain is one else-if chain in both branches (no guard, no goto), `lo` is re-read after the min scan, the done tail re-reads m_owner->m_car (no `car` local); remaining: the scale constants take xmm4/xmm3 where the game has xmm3/xmm4 (free/cover swapped; swapping the min-loop statements made it worse, 502), the spill slots sit 8 higher than the game's (qword Clamp temps are separate slots at 0x48/0x50 in the game), the risk loop is an index loop (a pointer walk with `risk - m_a` gives a second induction variable, 544/603), the else branch holds m_owner->m_car in EBX where the game keeps &m_owner->m_car in EDI and reloads it after the operator* call; tried: owner/p4a0 locals vs reloads, bool common flag vs goto-into-arm, ge flag vs f>=prev, goto exit tails, Lout/Rout copies (copy-propagated, no change), opaque GetSpeed stand-in (514); permuter candidate)
// Picks the point the AI aims at from the map: finds how clear the channels around the racer are
// (m_b = free space, m_c = cover value), then either heads for the best channel (clear road) or steers
// to the wider side of the gap it is in (m_4ac 1 = left, 2 = right, 0x10 = none); m_460 is the target,
// m_470 the direction to it, m_484 the time to reach it and m_488 the speed to ask for.
void CB3AIAvoidance::GenerateTarget()
{
#define P4A0 (*(char **)((char *)this + 0x4A0))
    int mode = 0;
    if (IsTurning(m_owner))             // m60x: three helpers, see there
        mode = *(int *)((char *)m_owner + 0x1BF4);
    int first = m_442;
    float minFree, minC;
    m_494 = 0.0f;
    m_490 = 0.0f;
    m_4ac = 0x10;
    minFree = GetFreeSpace(first);
    minC = GetCoverValue(first);
    for (int i = first + 1; i <= m_441; i++) {
        float f = GetFreeSpace(i);
        minFree = MinF(minFree, f);
        float c = GetCoverValue(i);
        minC = MinF(minC, c);
    }
    int L, R;
    if (4.0f > minFree) {
        int i = m_442;
        float t1 = minFree - krFreeSpaceMargin;
        float prev = minFree;
        if (t1 < 0.0f)
            t1 = 0.0f;
        if (i <= 0xFF) {
            int hi8 = m_441;
            int d = i - m_440;
            do {
                // i2a: the free space is spelled out at each use (its scale constant then outranks the cover one)
                if (d > hi8) {
                    if (t1 > GetFreeSpace(i)) {
                        i--;
                        break;
                    }
                } else if (t1 > GetFreeSpace(i)) {
                    if (!(GetFreeSpace(i) >= minFree))
                        break;
                    i++;
                    d++;
                    continue;
                }
                if (GetFreeSpace(i) >= prev)
                    t1 = GetFreeSpace(i) - krFreeSpaceMargin;
                prev = GetFreeSpace(i);
                i++;
                d++;
            } while (i <= 0xFF);
        }
        int j = i;
        if (i > m_442) {
            while (j > m_442) {
                if (t1 > GetFreeSpace(j)) {
                    j++;
                    break;
                }
                j--;
            }
        }
        // the midpoint goes into L itself and is clamped in place: the game's final L copy sits in the slot of
        // the Clamp input (f26a, 455 -> 422 with R below)
        L = (j + i) / 2;
        L = Clamp(L, 1, 0xFF);
        float prev2 = minFree;
        int k = m_441;
        float t2 = minFree - krFreeSpaceMargin;
        if (t2 < 0.0f)
            t2 = 0.0f;
        if (k >= 0) {
            int d2 = m_440 + k;
            do {
                if (d2 < m_442) {
                    if (t2 > GetFreeSpace(k)) {
                        k++;
                        break;
                    }
                } else if (t2 > GetFreeSpace(k)) {
                    if (!(GetFreeSpace(k) >= minFree))
                        break;
                    k--;
                    d2--;
                    continue;
                }
                if (GetFreeSpace(k) >= prev2)
                    t2 = GetFreeSpace(k) - krFreeSpaceMargin;
                prev2 = GetFreeSpace(k);
                k--;
                d2--;
            } while (k >= 0);
        }
        int m = k;
        if (k < m_441) {
            while (m < m_441) {
                if (t2 > GetFreeSpace(m)) {
                    m--;
                    break;
                }
                m++;
            }
        }
        R = (m + k) / 2;
        R = Clamp(R, 0, 0xFE);
        m_490 = 0.0f;
        for (int q = 0; q < m_440; q++)
            m_490 += 8.0f - GetFreeSpace(L - q);
        float n = (float)m_440;
        // m60x: both averages stay in the members and are read back from them below, no locals (their reloads then stand in the game's order)
        m_490 /= n;                     // VC turns the two divisions by n into one reciprocal, as in the game (i4a)
        m_498 = 0.0f;
        for (int j2 = m_442; j2 <= L; j2++) {
            if (GetFreeSpace(j2) < 2.0f)
                m_498 += 8.0f - GetFreeSpace(j2);
        }
        m_494 = 0.0f;
        for (int q = 0; q < m_440; q++)
            m_494 += 8.0f - GetFreeSpace(R + q);
        m_494 /= n;
        m_49c = 0.0f;
        for (int j2 = m_441; j2 >= R; j2--) {
            if (GetFreeSpace(j2) < 2.0f)
                m_49c += 8.0f - GetFreeSpace(j2);
        }
        float leftSum = m_498 + m_490;
        float rightSum = m_494 + m_49c;
        float acc = 0.0f;
        for (int q = 0; q < m_440; q++) {
            // indexed off the member at each use, no index local: VC then walks a pointer over m_a and rebuilds
            // the index from it like the game (f26a, 422 -> 294)
            if (m_a[m_442 + q] > 1 && m_a[m_442 + q] < 5)
                acc += 8.0f - GetFreeSpace(m_442 + q);
        }
        acc /= n * 8.0f;                // from here the share of risky channels (0..1)
        if ((m_494 == 8.0f || (mode != 4 && m_490 != 8.0f)) && m_441 != L &&
            ((m_490 != 8.0f && (mode == 2 || m_494 == 8.0f)) || m_442 == R || rightSum > leftSum)) {
            m_460 = *(CVec4 *)((char *)m_owner + 0x1AE0) * ((float)(L - m_441) * 0.2f);
            m_4ac = 1;
        } else {
            m_460 = *(CVec4 *)((char *)m_owner + 0x1AE0) * ((float)(R - m_442) * 0.2f);
            m_4ac = 2;
        }
        float ms = MaxF(5.0f, (minC / g_aiTuning.m_avoidSteeringFactor) * 2.0f);
        CVec4 pos = CarPosition(m_owner->m_car);
        m_460 += Vec4Add(*(CVec4 *)((char *)m_owner + 0x1AD0) * ms, pos);
        minC = g_k3A2808;               // the same variable again: both share the game's lowest slot (i2a)
        int q4 = (m_441 - m_442) / 4;
        int b = m_441 - q4;
        int a = m_442 + q4;
        for (; a < b; a++) {
            if (krMinAvoidSpeed > m_48c || m_a[a] != 6)
                minC = MinF(minC, GetCoverValue(a));
        }
        if (minC < 10.0f)
            m_488 = g_aiTuning.m_speedCarLt10mAway;
        else if (minC < 20.0f)
            m_488 = g_aiTuning.m_speedCarLt20mAway;
        else if (minC < 30.0f)
            m_488 = g_aiTuning.m_speedCarLt30mAway;
        else if (acc > 0.9f) {
            if (acc > 0.95f)
                m_488 = g_aiTuning.m_speedRiskGt095;
            else
                m_488 = g_aiTuning.m_speedRiskGt09;
        } else {
            m_488 = *(float *)(P4A0 + 0x1D0);
        }
    } else {
        int best = AIFindBestChannel(this);
        m_460 = *(CVec4 *)((char *)m_owner + 0x1AE0) * ((float)(best - 0x80) * 0.2f);
        // Each arm leaves the address of the owner's car pointer; the car is read again through it after the
        // operator* call (i4a: the game's `lea edi,[ebx+0x2440]` in both arms, then `mov edi,[edi]`).
        // m60x: both locals are set in front of the call, `car` first: `owner` then lives across the call, only EBX is left for it, and its copy
        // disappears (11 -> 2). Behind the call it took EAX.
        CAIAvoidRacer *owner;
        CCarEntity **car;
        float speed;
        if (*(int *)(P4A0 + 0x1FC) == 0 && *(int *)(P4A0 + 0x1F8) != 0) {
            car = &m_owner->m_car;
            owner = m_owner;
            speed = ((CPlayerCar *)m_owner->m_car)->GetSpeed();
        } else {
            car = &m_owner->m_car;
            owner = m_owner;
            speed = ((CPlayerCar *)m_owner->m_car)->GetSpeed() * 4.0f;
        }
        m_460 = Vec4Add(CarPosition(*car), Vec4Add(*(CVec4 *)((char *)owner + 0x1AD0) * speed, m_460));
        for (int i = m_442; i >= m_442 - 4; i--) {
            if (i >= 0 && GetFreeSpace(i) < 1.0f) {
                m_494 = 1.0f;
                if (best < m_442) {
                    CVec4 p = m_owner->m_car->m_matrix->row[3];
                    float sp = ((CPlayerCar *)m_owner->m_car)->GetSpeed() * 10.0f;
                    m_460 = Vec4Add(p, *(CVec4 *)((char *)m_owner + 0x1AD0) * sp);
                }
            }
        }
        for (int i = m_441; i >= m_441 + 4; i++) {
            if (i < 0x100 && GetFreeSpace(i) < 1.0f) {
                m_490 = 1.0f;
                if (best > m_441) {
                    CVec4 p = m_owner->m_car->m_matrix->row[3];
                    float sp = ((CPlayerCar *)m_owner->m_car)->GetSpeed() * 10.0f;
                    m_460 = Vec4Add(p, *(CVec4 *)((char *)m_owner + 0x1AD0) * sp);
                }
            }
        }
        L = best;
        R = best;
        minC = g_k3A2808;               // i2a: the scan's minimum is reused, not a new local
        int q4 = (m_441 - m_442) / 4;
        int b = m_441 - q4;
        int a = m_442 + q4;
        for (; a < b; a++) {
            if (krMinAvoidSpeed > m_48c || m_a[a] != 6)
                minC = MinF(minC, GetCoverValue(a));
        }
        if (minC < 10.0f)
            m_488 = g_aiTuning.m_speedCarLt10mAway;
        else if (minC < 20.0f)
            m_488 = g_aiTuning.m_speedCarLt20mAway;
        else if (minC < 30.0f)
            m_488 = g_aiTuning.m_speedCarLt30mAway;
        else
            m_488 = *(float *)(P4A0 + 0x1D0);
    }
    m_470 = Vec4Sub(m_460, CarPosition(m_owner->m_car));
    if (IsNearZero(m_470))
        m_470 = m_owner->m_car->m_matrix->row[2];
    if (((CPlayerCar *)m_owner->m_car)->GetSpeed() > 1.0f)
        m_484 = m_470.Length() / ((CPlayerCar *)m_owner->m_car)->GetSpeed();
    else
        m_484 = m_470.Length();
    m_470.Normalise();
    *(unsigned char *)&m_4ae = (unsigned char)L;
    *(unsigned char *)&m_4ad = (unsigned char)R;
}
#undef P4A0

// Clears the three per-channel tables (shared by Prepare and Update).
static __forceinline void ClearTables(CB3AIAvoidanceMap *map)
{
    for (int i = 0; i < 256; i++) {
        map->m_b[i] = 0xFF;
        float scaled = ClampF(g_k3A2808, -500.0f, g_k3A2808) * 32767.0f;
        map->m_c[i] = (short)(scaled * 0.002f);
        map->m_a[i] = 0;
    }
}

// FUNCTION: 0x0016d200
bool CB3AIAvoidanceMap::Prepare(CAIAvoidRacer *racer)
{
    m_racer = racer;
    ClearTables(this);
    m_10.v = _mm_setzero_ps();
    m_00.v = _mm_setzero_ps();
    m_20.v = _mm_setzero_ps();
    m_444 = 0.0f;
    m_448 = 0.0f;
    m_44c = 0.0f;
    m_30.v = _mm_setzero_ps();
    m_440 = 0;
    m_441 = 0;
    m_442 = 0;
    m_450 = 0.0f;
    return true;
}

// FUNCTION: 0x0016d2f0
// Callers 0x16C487 and 0x16C498.
void CB3AIAvoidanceMap::Update(bool crashing)
{
    bool blind = false;
    ClearTables(this);
    CalculateCarPositionInMap();
    CAIAvoidProgress *progress = (CAIAvoidProgress *)((char *)m_racer + 0x10D0);
    if (!(progress->m_racer->m_1598 < 0.0f)) {
        if (!(progress->m_racer->m_time > progress->m_racer->m_1598 + 2.0f))
            blind = true;
    }
    if (!(m_racer->m_1654 + g_aiTuning.m_longRubbedAICarGoesBlind > m_racer->m_time)) {
        if (!blind) {
            CheckNoGoZones();
            CheckTraffic();
            if (crashing) {
                AddTrafficCars();
                CheckCrashingTraffic();
            }
        }
    }
    CalculateCarCoverage();
}

// CRoadTrack::ClearAhead (0x173C60) expanded in place (the game inlines it here).
static __forceinline bool ClearAheadInline(CRoadTrack *t, unsigned short from, unsigned short count)
{
    while (count != 0) {
        count--;
        if ((t->m_nodes[from].m_flags & 7) == 5)
            return false;
        from++;
        if (from >= t->m_count) {
            if (!t->m_loops)
                return true;
            from = 0;
        }
    }
    return true;
}

// LaneIsDriveable 0x173C40 expanded in place (n1x): node `node` of road segment `id` exists (0xFF = no link) and is no stop. As a loop's condition it gives
// the game's lane walks, tested at the top, without dead assembler in the body.
static __forceinline bool LaneIsDriveable(unsigned char id, unsigned short node)
{
    if (id == 0xFF)
        return false;
    return ClearAheadInline(g_roadSegs[id].m_track, node, 1);
}

// m65x: as in ai_016.cpp (m60x), for AIAddSweptBox 0x16D420: the game reads fields again behind ClearAhead 0x173C60, which writes nothing.
// The compiler barrier says that and makes no code; no effect on behaviour. MATCH-only form.
#if defined(_M_IX86) && defined(_MSC_VER) && _MSC_VER < 1400
extern "C" void _ReadWriteBarrier(void);       // an intrinsic of this compiler (/O2 turns intrinsics on)
#define FIELDS_READ_AGAIN() _ReadWriteBarrier()
#else
#define FIELDS_READ_AGAIN()
#endif
static __forceinline bool ClearAheadSeen(CRoadTrack *t, unsigned short from, unsigned short count)
{
    bool clear = t->ClearAhead(from, count);
    FIELDS_READ_AGAIN();
    return clear;
}

// An entry of a track's cumulative length table (m_04): the distance reached at each node.
struct SSweepDist { float m_d, m_e; };
// An entry of a track's point list: two indices into the road point table.
struct SSweepPtPair { unsigned short m_a, m_b; };

// AIAddSweptBox's walks are inlined helpers that work on their own copy of the (segment, node) pair and hand the result
// out through pointers at the end, like KeyLookup 0x175570: that keeps the pair in stack slots while `dir` has ESI (i6a).

// The road node that holds the position of `ctx`: starts at the racer's node (`side` metres behind it when positive)
// and follows the node flags, at most 0x80 steps.
static __forceinline void SweepKey(CB3AIAvoidanceMap *map, float side, CKeyCtx *ctx, CRoadSeg **outSeg, unsigned short *outNode)
{
    int dir = 0x10;
    int iter = 0;
    unsigned short node;
    // MATCH_VOLATILE (n1x), this one read: the game loads map->m_racer three times here (0x16D43B, 0x16D468, 0x16D47A); VC otherwise keeps the first load for
    // both arms (154). A compiler barrier in both arms (m65x) is joined above the compare and holds the comiss back (8); other shapes of this read or of
    // the arms' reads (another type, a reference, a by-value position, helpers with their own parameter) score 151 at best.
    CRoadSeg *seg = (CRoadSeg *)(*(CAIAvoidRacer *MATCH_VOLATILE *)&map->m_racer)->m_lane;
    if (side > 0.0f)
        node = map->m_racer->m_seg - (int)(side * (-1.0f / 6.0f));
    else
        node = map->m_racer->m_seg;
    if (node >= seg->m_track->m_count) {
        if (seg->m_track->m_loops)
            node -= seg->m_track->m_count;
        else
            node = seg->m_track->m_count - 1;
    }
    unsigned f = seg->KeyNodeFlags(node, ctx);
    for (;;) {
        LOOP_UNROTATED();
        if (!f)
            break;
        if (++iter == 0x80)
            break;
        if (f & 4) {
            if (dir == 8)
                break;
            node++;
            if (node >= seg->m_track->m_count) {
                if (!seg->m_track->m_loops) {
                    node = seg->m_track->m_count - 1;
                    break;
                }
                node -= seg->m_track->m_count;
            }
            dir = 4;
        } else if (f & 8) {
            if (dir == 4)
                break;
            if (node == 0) {
                if (!seg->m_track->m_loops)
                    break;
                node = seg->m_track->m_count - 1;
            } else {
                node--;
            }
            dir = 8;
        } else if (f & 1) {
            if (dir == 2)
                break;
            unsigned char id = seg->m_track->m_nodes[node].m_seg[0];
            unsigned short next = seg->m_track->m_nodes[node].m_next[0];
            if (id == 0xFF || !ClearAheadSeen(g_roadSegs[id].m_track, next, 1))
                break;
            node = next;
            dir = 1;
            seg = &g_roadSegs[id];
        } else if (f & 2) {
            if (dir == 1)
                break;
            unsigned char id = seg->m_track->m_nodes[node].m_seg[1];
            unsigned short next = seg->m_track->m_nodes[node].m_next[1];
            if (id == 0xFF || !ClearAheadSeen(g_roadSegs[id].m_track, next, 1))
                break;
            node = next;
            dir = 2;
            seg = &g_roadSegs[id];
        }
        f = seg->KeyNodeFlags(node, ctx);
    }
    *outSeg = seg;
    *outNode = node;
}

// Does the lane behind node `start` of `from` reach segment `to` along `link`? *out is the node reached in it.
static __forceinline int SweepFind(CRoadSeg *from, unsigned short start, const CRoadSeg *to, int link, unsigned short *out)
{
    const CRoadNode *nd = &from->m_track->m_nodes[start];
    unsigned char id = nd->m_seg[link];
    unsigned short at = nd->m_next[link];
    while (LaneIsDriveable(id, at)) {               // n1x
        CRoadSeg *s2 = &g_roadSegs[id];
        if (s2 == to) {
            *out = at;
            return 1;
        }
        nd = &s2->m_track->m_nodes[at];
        id = nd->m_seg[link];
        at = nd->m_next[link];
    }
    return 0;
}

// Steps the pair along the road by `side` metres, at most 0x10 nodes, unless the node itself is not clear. k1a: `side` is the
// caller's own parameter (the game counts it down in its stack slot), the subtraction is written in each arm, the count is a local.
static __forceinline void SweepStep(CRoadSeg **outSeg, unsigned short *outNode, float &side)
{
#define DIST(n) (((const SSweepDist *)seg->m_track->m_04)[n].m_d)
    CRoadSeg *seg = *outSeg;
    unsigned short node = *outNode;
    if (!seg->m_track->ClearAhead(node, 1)) {
        for (int n = 0; n < 0x10; n++) {
            if (side < 0.0f)
                break;
            if (node > 0)
                side -= DIST(node) - DIST(node - 1);
            else
                side -= DIST(node);
            node++;
            unsigned short count = seg->m_track->m_count;
            if (node >= count) {
                if (seg->m_track->m_loops) {
                    node -= count;
                } else {
                    node = count - 1;
                    unsigned char id = seg->m_track->m_nodes[node].m_seg[0];
                    unsigned short nx = seg->m_track->m_nodes[node].m_next[0];
                    if (id == 0xFF || !g_roadSegs[id].m_track->ClearAhead(nx, 1)) {
                        id = seg->m_track->m_nodes[node].m_seg[1];
                        nx = seg->m_track->m_nodes[node].m_next[1];
                        if (id == 0xFF || !g_roadSegs[id].m_track->ClearAhead(nx, 1))
                            continue;
                    }
                    node = nx;
                    seg = &g_roadSegs[id];
                }
            }
        }
    }
    *outSeg = seg;
    *outNode = node;
#undef DIST
}

// CVec4::Normalise and CVec4::Dot on a value held in a register (the game keeps the normalised b and c of
// AIAddSweptBox in XMM registers, never stored back to their slots).
static __forceinline __m128 NormalisedV(__m128 v)
{
    __m128 sq = _mm_mul_ps(v, v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    len = _mm_sqrt_ss(len);
    __m128 inv = _mm_div_ss(NormaliseOne(), len);       // q27x
    return _mm_mul_ps(v, _mm_shuffle_ps(inv, inv, 0));
}

static __forceinline float DotV(__m128 a, const CVec4 &o)
{
    __m128 sq = _mm_mul_ps(a, o.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    float r;
    _mm_store_ss(&r, len);
    return r;
}

// n11x: CVec4::Length expanded in place. AIAddSweptBox computes the length of the vector to the edge and never uses it (0x16DEEE..0x16DF26). Called directly
// there, Length is above the inliner's limit for a program of this size: it stays a call, and a call without a use goes away (141 in the whole-program link).
static __forceinline float LengthV(const CVec4 &a)
{
    return a.Length();
}

// n1x: the lane's average vector to its left (0x1746F0) and to its right (0x174880) at `node`, expanded in the second half of AIAddSweptBox. The forward
// vector is the helper's own local (stack slots counted backwards from the game's frame).
static __forceinline void SweepLeftVec(CRoadSeg *s, unsigned short node, CVec4 *out)
{
    CVec4 v;
    s->Point(node, &v);
    *out = Vec4Cross(g_vecUp, v);
}
static __forceinline void SweepRightVec(CRoadSeg *s, unsigned short node, CVec4 *out)
{
    CVec4 v;
    s->Point(node, &v);
    *out = Vec4Cross(v, g_vecUp);
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
// (q35x) aiavoidance.h's name for this file's krInvMoveTime (core/consts/movetime.h); it was a float of its own.
#pragma comment(linker, "/alternatename:?g_aiRiskScale@@3MA=?krInvMoveTime@@3MB")          // 0x005A96EC

// n1x 259 -> 12 -> MATCH: the last 12 went with the dead assembler in the walks of AILaneLength 0x1742F0 (ai_016.cpp): an exposed node there
// makes it a memory writer for LTCG, and then the z extent of E0 (0x16E181) is loaded in front of `az * 0.3f`. What each step gave: one set of five vectors, the
// forward vectors inside the lane helpers 259 -> 218; the fill loop on `lo` itself in both arms, map read plainly 163; t0 for both lengths of the first half 39;
// E0's factors in locals, b.y before c.y 35; one volatile read at the start for the barrier in both arms 27; the second walk's lane 12.
// m65x: a compiler barrier behind the walk's two ClearAhead calls (355 -> 313). The same barrier in SweepStep: first call no change, the two in its loop + 84.
// FUNCTION: 0x0016d420 (MATCH n1x; history: 259 (m65x); 357 (m30s); m12s 368; k2a 484 -> 449 (~350 forms): d, cr, pt at function scope, b and c per block, d exposed, the cross
// input of the second half in its own vector. With cr exposed too all five vector slots agree (d 0x20, cr 0x30, b 0x40, c 0x50, pt 0x60), but
// cr is then loaded in front of d's store (463): cr needs one more reference that emits nothing. The scalar slots of the first half agree
// with `id` / `n` declared inside the walk's loop (`while (!done) { id = ..; n = ..; if (id == 0xFF) ..`), 469 because n then is a 16-bit
// spill and the track is not read again at the wrap test; `unsigned n` 483. b.Dot() for DotV(bn, ..) 485; k1a 640 -> 484 (~600 generated forms): SweepStep works on the caller's `side`, one subtraction per arm
// through the full member path, the node count in a local; B summed in three statements. Left: the five vectors of each half are
// d 0x20, cr 0x30, b 0x40, c 0x50, pt 0x60 in the game (ours permuted, ~93 slot rows), and the walk calls KeyNodeFlags at the loop head
// and again in the arms 4 and 8 (copying that shape scores worse with the registers as they are); i7a 817 -> 640: SweepKey's walk as a `for` with the flags call in the increment, m_racer re-read as in the game, `map` read from its parameter slot at A and B; a flags call per arm (the game's shape) 1023+; i6a 960 -> 817, link 1014 -> 894 at the 825 form (about 1,100 generated forms): the walk, the two lane searches and the step loop as
// inlined helpers on their own copies of (segment, node), handed out through pointers (rule in ltcg-matching.md: KeyLookup's shape); if / else
// halves with their own vectors, short scopes for b and c, whose slots the square-root scratch then shares. The rows now align from end to end
// (28 missing, 16 extra of 1174); most of the score is one displacement: frame 0x74 for 0x64, because ours needs a sixth scalar slot. Left: the
// game keeps `map` in EDI at the start and reads map->m_racer again in each arm (ours keeps the racer), and in the first half has the node in EBX
// and reads `map` from [ebp+8] (ours has map in EBX and the node in memory, which takes that sixth slot). Tried for it: seg / node / rn / map
// exposed (874-1308), the start written through the out pointers (888-913). Older: i3a 993 -> 960, ~1,200 generated forms: the starting node as one conditional, its wrap through a helper
// that writes the node by pointer, `node > 0` in the step loop, b normalised before c. Read off the game: `found` is an int kept across
// the two racer walks (neg / sbb / inc), each walk is one helper that hands out the node reached, then a plain if / else of the two
// halves; written that way it aligns better but scores 970-1141 (node and seg stay in registers). h16a 1082 -> 993, link 1060 -> 1050: AILanePoint's driver stand-in no longer pins `out`
// (1046), one set of vectors for both halves (every declaration order gives 1007). Not kept: Normalise() for b and c in the
// second half, 994 here but 1307 in the whole-program link, which calls it. Worse:
// `unsigned short node` 1262, the walk as while / for (;;) 1321; h12a 1092 -> 1082: E0 / E1 weight the cosines first, `(z extent) * (az * 0.3f)` (0x16DA90,
// 0x16E19C, 0x16E2E7; another rounding than `z * az * 0.3f`). Read off the game, not yet reached: ONE set of five vectors for
// both halves (d 0x20, cr 0x30, b 0x40, c 0x50, pt 0x60, frame 0x64) and five scalars [esp+0xc..0x1c], node [esp+0xc] / seg
// [esp+0x10] in memory during the walk with dir in ESI. An inlined walk helper (seg by value, `unsigned short *at`,
// build/agent_h12a/p16e.best) gives the walk's registers but adds two spilled copies: 1079 with the E0 / E1 change in it; h11a 1252 -> 1092 (~310 climbed forms): each half (Common / NonCommon) has its own five
// vectors, declaration order, Vec4Sub for the first difference; the Normalise of `cr` in the second half expanded (whole-program
// link 1397 -> 1267 by itself); w48d 1252 unchanged, nothing edited (re-measured, orig 1174 insns / ours 1156): the first rows show a register-home difference rather than a structure one: the game keeps `map` in EDI from the prologue (`mov edi,[ebp+8]`) and reloads map->m_racer ([edi+0x454]) three separate times (for seg, in the side > 0 arm after the ftol2 call, and in the else arm), while ours loads it once into ESI (CSE'd) and keeps map in memory until later; the else arm's reload is not killed by any store or call in the game, so the original's source reached it in a form the optimiser did not CSE (not found; a `racer` local or a repeated `map->m_racer->` chain both fold to one load here); t10 1267 -> 1252 (harness/ai/ai_014.sweep.cpp: the CRoadSeg::Point stand-in took node in ECX where the game has EAX, and the Func1746F0 stand-in then had `this` on the stack instead of ECX; the first use `g_sinkSweep2 = (int)node / g_sinkSweep` (idiv wants the dividend in EAX) puts node in EAX: both stand-ins conv SAME); w32d 1267 unchanged, nothing edited: the structure already agrees (same call sequence of 33 calls in the same order: 0x174050/0x173c60 walks, 0x1746f0, Normalise, 0x1748d0 SegLength x2/x3, 0x174740, 0x174880, 0x175390 AILanePoint, 0x1742f0 AILaneLength x4; the three SweepFill loop copies: the game has the same two ftol2 copies (0x16E3D0 / 0x16E510) in its A > B / else arms plus the first (int) at 0x16D463, 1174 vs 1156 insns); the skeleton diff of 588 is local differences inside blocks (the walk loops' g_roadSegs[id] indexing `movzx edi,al; shl edi,3` vs ours lea-based, the Common path's Dot/Abs rows scheduled after the SegLength calls); w14a 1294 -> 1267 (the tail's Point output goes through `d` (dead there) before the cross into cr; the sqrt scratch stays unshared, frame 0x74: see docs/research/batches/w14a.md); w13d 1431 -> 1294 (frame 0x74 vs the game's 0x64: the sqrtss temp of the three inline Normalise/Length sites has its own slot where the game puts it in the dead b/c slot): (1) the first two chain walks read `id` as `unsigned` (the game zero-extends it in a register: 1382 -> 1327 for the first walk, -33 for the second; the Common walk and the StepLink / step-loop ids stay `unsigned char`, `unsigned` there cost +70..+170); (2) node is `unsigned` and the f&1 / f&2 arms are CRoadSeg::StepLink expanded in place on `(unsigned short *)&node` (SweepStepLink: node lives in [esp+0xC] like the game; with the next change 1431 -> 1457, frame 0x84); (3) the non-common tail keeps the normalised b/c in __m128 locals (NormalisedV/DotV, no store back to b/c) 1457 -> 1381; (4) the Fill arms are `if (A > B) {E0+A, B-E1} else {E1+B, A-E0}` (1382 -> 1373); (5) the second chain walk re-reads `rl2->m_track->m_nodes[map->m_racer->m_seg]` for id; (6) `if (f == 0) break; if (++iter == 0x80) break;` and `side -= node == 0 ? ..` (permuter, neutral-better); the Common block now precedes the non-common one in the source (neutral); tried and worse: b/c copies (`CVec4 bn = b`: frame 0x84, 1528), per-path b/c locals (0x84), `NormalisedV` taking the CVec4 and using n.v as the sqrt scratch (1413), a bool SweepStepLink(&seg, &node) (1488), NormalisedV in the Common path (1589: the game calls 0x11640 there); w7d 1719 -> 1431: (1) the s-vs-half test is `if (s > m_444 * 0.5f) {else-arm} else {..}`: the game lays the s > half arm (AILanePoint side 1) out as the fall-through, ours had the two arms swapped (1719 -> 1493); (2) the Common path computes A = (acc + t0) - m_44c right after the acc loop, before the Point/AILaneRight calls (1493 -> 1431); (3) `s = d.Dot(cr)` straight on cr (the __m128 dirA copy changed nothing); harness: AILanePoint stand-in clobbers XMM0 only (game, tools/xmmclobber.py), no score change. Evidence the game's node/seg/rn are address-taken memory objects (node [esp+0xC], seg [esp+0x10], rn [esp+0x14], 32-bit stores, a reload right after each store, `cmp word [esp+0xC],0`): the f&1/f&2 arms are probably CRoadSeg::StepLink (0x175020: `s = seg->StepLink(link, &node)`, null = break, *node written only after ClearAhead succeeds) expanded in place and the walk is KeyLookupSeg 0x1756E0's body: a static __forceinline StepLink copy taking (unsigned short *)&node with `unsigned node` puts node in [esp+0xC] like the game but scored 1463 (kept out: 1431 is better; also tried &seg through a bool helper 1481, node as plain unsigned 1755, escape store of &node 1830). Earlier: esc231: the span clamps in the game's form (`hi = (int)(..) + 0x80; if (hi >= 0)`, `lo = (int)(..) + 0x80; if (lo < 0x100) { lo--; hi++; .. if (hi >= 0x100) hi = 0xFF; }`; fieldcheck IMM rows cmp 0x100 / add 0x80) 1789 -> 1745; a shift-pinned KeyNodeFlags stand-in (node as the shift count) put node on the stack (1753), reverted; best score 1745. Earlier: semantics follow the original (1066 vs 1074 instructions) but the frame is 0x94 vs 0x64 (extra CVec4 spill slots) and the walk loop keeps node/seg in registers where the game keeps them in stack slots (esp+0xC/0x10) with dir in ESI; tried: __m128 dirA instead of a CVec4 copy, .v assignments instead of CVec4 operator=, _mm_sub_ps for the differences, volatile node (worse); not tried: node as unsigned int with 16-bit casts, per-site Normalise inlining (game calls 0x11640 out of line in the Common path and the s>half arm only); permuter candidate; esc166: the node walk is now the esc164 do-while (`do { f = KeyNodeFlags(); if (f == 0 || ...) break; ... } while (f != 0);`), unrotated like the game's (the for(;;) peeled the call); score 1936 -> 1945 because the game sets up the call's arguments in a shared latch block (node/seg reloaded from stack slots) and ours at the loop head; also KeyNodeFlags' stand-in takes node in EAX in our build (game ECX; a `<<= node` use sent every arg to the stack, reverted); three more unrotated `while (id != 0xFF)` loops (+0x2A2, +0x350, +0x4D5) are not converted: their bottom test cannot be folded from an in-body exit; esc171: they are done-flag loops (`bool done = false; while (!done) { if (id == 0xFF) done = true; else {..} }`) with &g_roadSegs[id] taken after the ClearAhead test: 1945 -> 1789 (done-flag alone 1837, late address alone 1953))
// Adds the box swept by a car (the two world rows p0/p1, at0/at1 the matching directions, `box` its two corner
// rows) to the map's channels: finds the road node holding p0 (walking the lanes from the racer node), turns
// p0/p1 into offsets along the road, and lowers the free-space (m_b, with its kind in m_a) and cover (m_c)
// of every channel between them. `side` > 0 starts that many metres behind the racer node.
void __stdcall AIAddSweptBox(CB3AIAvoidanceMap *map, int kind, float side, float dist, float cover,
                             CVec4 *p0, CVec4 *p1, CVec4 *at0, CVec4 *at1, const CVec4 *box)
{
    CKeyCtx *ctx = (CKeyCtx *)p0;
    CRoadSeg *seg;
    unsigned short node;
    unsigned short rn;                  // the node of `seg` that the racer's lane reaches (set when `found`)
    __m128 bn, cn;
    float A, B, E0, E1, t0, t1, acc, s, lenL, lenR;

    // n1x: one set of five vectors for both halves, as the game's frame has it (15, 10, 7, 7 and 6 references: d 0x20, cr 0x30, b 0x40, c 0x50, pt 0x60).
    CVec4 d, cr, b, c, pt;
    CB3AIAvoidanceMap *const &mapRef = map;     // m30s: the walk reads `map` through a reference (n1x: map itself 113, one symbol number fewer)
    SweepKey(mapRef, side, ctx, &seg, &node);
    int found = seg->KeyNodeFlags(node, ctx) == 0;
    if (found) {
        CRoadSeg *lane = (CRoadSeg *)map->m_racer->m_lane;
        unsigned short start = map->m_racer->m_seg;
        if (lane == seg) {
            rn = start;
        } else {
            found = SweepFind(lane, start, seg, 0, &rn);
            if (!found) {
                // n1x: `found ? lane :` is decided here (found is 0) and makes no code. Without it the lane is a one-use temporary and takes a step of the
                // scratch register ring (0x16D744..0x16D764: 15).
                CRoadSeg *again = found ? lane : (CRoadSeg *)map->m_racer->m_lane;
                found = SweepFind(again, map->m_racer->m_seg, seg, 1, &rn);
            }
        }
    }

    if (found) {
    {
        const SSweepPtPair *lk = (const SSweepPtPair *)seg->m_track->m_points;
        pt.v = ((const CVec4 *)g_pickupState[4])[lk[node].m_b].v;
    }
    seg->Func1746F0(node, &cr);
    cr.y = 0.0f;
    cr.Normalise();
    d = Vec4Sub(*p0, pt);
    d.y = 0.0f;
    s = d.Dot(cr);
    lenL = ((CAILaneView *)seg)->SegLength(node);
    lenR = ((CAILaneView *)seg)->SegLength(rn);
    if (!IsNearZero(lenL) && !IsNearZero(lenR))
        t0 = (s / lenL) * lenR;
    else
        t0 = 0.0f;
    acc = 0.0f;
    {
        const CRoadNode *nd = &seg->m_track->m_nodes[rn];
        unsigned char id = nd->m_seg[1];
        unsigned short n = nd->m_next[1];
        while (LaneIsDriveable(id, n)) {            // n1x
            CRoadSeg *s2 = &g_roadSegs[id];
            acc = ((CAILaneView *)s2)->SegLength(n) + acc;
            nd = &s2->m_track->m_nodes[n];
            id = nd->m_seg[1];
            n = nd->m_next[1];
        }
    }
    A = acc + t0 - map->m_44c;
    {
        seg->Point(node, &b);
        AILaneRight((CAISegHolder *)seg, node, &c);
        b.y = 0.0f;
        c.y = 0.0f;
        b.Normalise();
        c.Normalise();
        // h12a: the weights belong to the cosines (0x16DA85..0x16DAA5), not to the finished products.
        {
            bn = b.v;
            float ax = Abs(DotV(bn, *at0));
            cn = c.v;
            float az = Abs(DotV(cn, *at0));
            E0 = (box[0].z - box[1].z) * (az * 0.3f) + (box[0].x - box[1].x) * (ax * 0.5f);
        }
        d = Vec4Sub(*p1, pt);
        d.y = 0.0f;
        s = d.Dot(cr);
        lenL = ((CAILaneView *)seg)->SegLength(node);
        lenR = ((CAILaneView *)seg)->SegLength(rn);
        if (IsNearZero(lenL) || IsNearZero(lenR))
            t0 = 0.0f;                      // n1x: t0 again, no second variable: then both sums have the game's operand order (163 -> 39)
        else
            t0 = (s / lenL) * lenR;
        B = acc + t0 - map->m_44c;
        {
            float ax = Abs(DotV(bn, *at1));
            float az = Abs(DotV(cn, *at1));
            E1 = (box[0].z - box[1].z) * (az * 0.3f) + (box[0].x - box[1].x) * (ax * 0.5f);
        }
    }
    } else {
    // The racer's lane does not reach the node: step along the road by `side` metres.
    SweepStep(&seg, &node, side);
    AILanePoint((CAISegHolder *)seg, node, 2, &pt);
    SweepLeftVec(seg, node, &cr);
    cr.y = 0.0f;
    cr.v = NormalisedV(cr.v);           // h11a: expanded in the game (0x16DD57..), the other four are calls; the whole-program link called it
    d = Vec4Sub(*p0, pt);
    d.y = 0.0f;
    s = d.Dot(cr);
    if (s > map->m_444 * 0.5f) {
        CVec4 edge, right;              // n1x: this arm's own pair
        AILanePoint((CAISegHolder *)seg, node, 1, &edge);
        SweepRightVec(seg, node, &right);
        right.y = 0.0f;
        right.Normalise();
        d = Vec4Sub(*p0, edge);
        d.y = 0.0f;
        float s2 = d.Dot(right);
        LengthV(right);                 // n11x: the game drops the result too
        lenL = AILaneLength(node, (CAISegHolder *)seg, node);
        if (IsNearZero(lenL)) {
            t0 = 0.0f;
        } else {
            lenR = AILaneLength(map->m_racer->m_seg, map->m_racer->m_lane, map->m_racer->m_seg);
            t0 = lenR * (s2 / lenL);
        }
        A = map->m_448 - t0;
    } else {
        lenL = AILaneLength(node, (CAISegHolder *)seg, node);
        if (IsNearZero(lenL)) {
            t0 = 0.0f;
        } else {
            lenR = AILaneLength(map->m_racer->m_seg, map->m_racer->m_lane, map->m_racer->m_seg);
            t0 = lenR * (s / lenL);
        }
        A = t0 - map->m_44c;
    }
    seg->Point(node, &b);
    SweepRightVec(seg, node, &c);
    b.y = 0.0f;
    c.y = 0.0f;
    bn = b.v;
    cn = c.v;
    bn = NormalisedV(bn);
    cn = NormalisedV(cn);
    {
        float ax = Abs(DotV(bn, *at0));
        float az = Abs(DotV(cn, *at0));
        float wz = az * 0.3f, ez = box[0].z - box[1].z, wx = ax * 0.5f, ex = box[0].x - box[1].x;       // n1x
        E0 = ez * wz + ex * wx;
    }
    d = Vec4Sub(*p1, pt);
    d.y = 0.0f;
    s = d.Dot(cr);
    lenL = AILaneLength(node, (CAISegHolder *)seg, node);
    if (IsNearZero(lenL)) {
        t1 = 0.0f;                          // t1 here, t0 at the same place of the first half (n1x: t0 here too 3)
    } else {
        lenR = AILaneLength(map->m_racer->m_seg, map->m_racer->m_lane, map->m_racer->m_seg);
        t1 = lenR * (s / lenL);
    }
    B = t1 - map->m_44c;
    {
        float ax = Abs(DotV(bn, *at1));
        float az = Abs(DotV(cn, *at1));
        E1 = (box[0].z - box[1].z) * (az * 0.3f) + (box[0].x - box[1].x) * (ax * 0.5f);
    }
    }

    // Lowers the free-space and cover values of the channels between the two ends. n1x: as in AddSpan 0x16F400, `lo` itself is the index and the loop stands
    // in both arms: a helper's parameter or a second variable gives lo and hi each other's register (240 -> 163).
    cover = (8.0f - cover) * map->m_450 + cover;
    dist = (g_k3A2808 - dist) * map->m_450 + dist;
    if (A > B) {
        int hi = (int)((E0 + A) * krInvMoveTime) + 0x80;
        if (hi >= 0) {
            int lo = (int)((B - E1) * krInvMoveTime) + 0x80;
            if (lo < 0x100) {
                lo--;
                hi++;
                if (lo < 0)
                    lo = 0;
                if (hi >= 0x100)
                    hi = 0xFF;
                for (; lo <= hi; lo++) {
                    if (map->m_b[lo] * (8.0f / 255.0f) > cover) {
                        float bytes = cover * 255.0f;
                        map->m_b[lo] = (unsigned char)(bytes * 0.125f);
                        map->m_a[lo] = (signed char)kind;
                    }
                    if (map->m_c[lo] * (500.0f / 32767.0f) > dist * 1.5f) {
                        float scaled = ClampF(dist * 1.5f, -500.0f, g_k3A2808) * 32767.0f;
                        map->m_c[lo] = (short)(scaled * 0.002f);
                    }
                }
            }
        }
    } else {
        int hi = (int)((E1 + B) * krInvMoveTime) + 0x80;
        if (hi >= 0) {
            int lo = (int)((A - E0) * krInvMoveTime) + 0x80;
            if (lo < 0x100) {
                lo--;
                hi++;
                if (lo < 0)
                    lo = 0;
                if (hi >= 0x100)
                    hi = 0xFF;
                for (; lo <= hi; lo++) {
                    if (map->m_b[lo] * (8.0f / 255.0f) > cover) {
                        float bytes = cover * 255.0f;
                        map->m_b[lo] = (unsigned char)(bytes * 0.125f);
                        map->m_a[lo] = (signed char)kind;
                    }
                    if (map->m_c[lo] * (500.0f / 32767.0f) > dist * 1.5f) {
                        float scaled = ClampF(dist * 1.5f, -500.0f, g_k3A2808) * 32767.0f;
                        map->m_c[lo] = (short)(scaled * 0.002f);
                    }
                }
            }
        }
    }
}

// A flow car's position, returned by value: the game copies the row through a stack temporary with integer moves.
static __forceinline CVec4 FlowCarPosition(const CAIFlowCar *c)
{
    return c->m_matrix->row[3];
}

// FUNCTION: 0x0016e5e0 (MATCH h2a, 43 -> 0: the last tail reads the car's position through a by-value getter (22); the crashing tail moves `end` in place and builds `start` last from a saved __m128; before that: h1a 80 -> 43: the racer row's address taken first and copied after start / end, one function-scope toBox for both tails (the game's frame 0x58), start before the time step, the time step read from the tuning at both uses; left: start's copy stored after the first pushes, half in XMM2, the box push; worse: tail through a pointer local 171, carPos shared 143, `CVec4 start = *pos` 135; the permuter's 39 truncates a float through int (wrong); esc467 1040 (stub) -> 96 with the real body, CheckTraffic 0x16EA40 and AddTrafficCars
// still MATCH: m_racer->m_car re-read per use, `racecar` a bool the game reads as a byte (CONV_EXPOSE: re-loaded into
// CL, not cached in BL), `pos = &m->row[3]` its own pointer (EDI) beside m (EBX), so `this` stays in ESI; maths.h MaxF
// for the clamps (asm maxss through slots), `dir(diff.v)` / `start(pos->v)` vector copies, `v * t` (operator* load1).
// Left: frame 0x48 vs 0x58 (the game's crashing block keeps start in its own slot above end/toBox) and the crashing
// block's schedule (the game loads dt and pos before copying carPos); tried: start/end before carPos (156, v in EBX),
// split += (neutral). Earlier: mvploop63 draft; 0x16E910 is its own tail block, not a separate function.)
// esc60: CheckTraffic's loop counter moves because this body takes `this` in EDI, not the game's ESI. The game
// keeps m in EBX and &m->row[3] in EDI, re-reads m_racer->m_car into scratch registers, and calls 0x2C0D0
// (twice) and 0x13C60 out of line. Ours caches car (in EBX) and puts m in ESI. Re-reading m_racer->m_car alone
// did not move `this` (frame 0x38 vs the game's 0x58). The body needs matching work. build/agent_esc60/ai.
// Adds one car (racecar or traffic) to the racer's avoidance map as a box swept along the closing direction:
// rel = our velocity - its velocity (normalised; the racer's forward row when tiny), dir/dist = from the map origin
// to the car. A crashing racecar adds the box from where it is to where it will be in dtBetweenEndVehicle; any
// other car adds it at its position, with the time (m_b, "free space") and distance (cover) it will take to reach.
void CB3AIAvoidanceMap::AddBox(const CMatrix *m, const CVec4 &v, bool crashing, bool racecar, int kind, const CVec4 *box)
{
    CONV_STACK(m); CONV_STACK_ASM(v); CONV_STACK(crashing); CONV_EXPOSE(racecar); CONV_STACK(kind); CONV_STACK(box);
    // The game re-reads m_racer->m_car at every use (a cached local took EBX and pushed `this` out of ESI).
#define car ((CAIFlowCar *)m_racer->m_car)
    CVec4 rel(_mm_sub_ps(car->m_vel.v, v.v));
    float relSpeed;
    if (2.3283064e-10f > rel.Dot(rel)) {
        relSpeed = 0.1f;
        rel = m_racer->m_matrix.row[2];
    } else {
        relSpeed = rel.NormaliseLength();
        if (0.1f > relSpeed)
            relSpeed = 0.1f;
    }
    const CVec4 *pos = &m->row[3];                             // its own register (EDI) next to m (EBX)
    CVec4 diff(_mm_sub_ps(pos->v, m_20.v));
    if (Abs(diff.y) > g_aiTuning.m_vertDistDiscardTrafficRacecars)
        return;
    CVec4 dir(diff.v);
    float dist = dir.NormaliseLength();
    CVec4 toBox;                                               // one variable for both tails: its own slot (h1a)
    if (crashing) {
        if (dist > g_aiTuning.m_distanceDiscardFatallyCollidingRacecar)
            return;
        CVec4 carDir = *(const CVec4 *)((const char *)car + 0xC0);     // car +0xC0 (unit velocity direction)
        if (-0.3f > carDir.Dot(dir))
            return;
        const CVec4 *racerPos = &car->m_matrix->row[3];         // address first, copied after end (h1a)
        // end starts as the position and is moved in place; start is built last from the saved position (h2a)
        CVec4 end(pos->v);
        __m128 from = end.v;
        end.v = _mm_add_ps(end.v, (v * g_aiTuning.m_dtBetweenEndVehicle).v);
        CVec4 carPos = *racerPos;
        CVec4 start(from);
        toBox.v = _mm_sub_ps(start.v, carPos.v);
        float side = m_racer->m_1af0.Dot(toBox);
        AIAddSweptBox(this, kind, side, dist, g_aiTuning.m_dtBetweenEndVehicle * 0.5f, &start, &end,
                      (CVec4 *)&m->row[2], (CVec4 *)&m->row[2], box);
        return;
    }
    if (racecar && dist > g_aiTuning.m_avoidLookAheadDistRacecars)
        return;
    float lat = m_racer->m_1af0.Dot(diff);
    if (racecar && m_racer->m_2448 * -0.5f > lat)
        return;
    float closing = rel.Dot(dir);
    if (0.1f > closing)
        closing = 0.1f;
    float time, reach;
    if (12.0f > dist) {
        time = 0.0f;
        reach = 0.0f;
    } else {
        float t = dist / (closing * relSpeed);
        if (0.0f > t)
            return;
        time = t - g_aiTuning.m_dtBetweenEndVehicle * 0.5f;
        if (time > 8.0f)
            return;
        reach = car->m_vel.w * t * closing;
    }
    if (racecar) {
        time += g_aiTuning.m_aggressionTimeVariationFactor;
        reach += g_aiTuning.m_aggressionDistVariationFactor;
        time += g_aiTuning.m_aggressionTimeVariationOffset;
        reach += g_aiTuning.m_aggressionDistVariationOffset;
        time = MaxF(time, 0.0f);                                // maths.h asm maxss through stack slots
        reach = MaxF(reach, 0.0f);
    } else {
        time = MaxF(time, 0.0f) * 2.0f;
    }
    toBox.v = _mm_sub_ps(pos->v, FlowCarPosition(car).v);
    float side = m_racer->m_1af0.Dot(toBox);
    AIAddSweptBox(this, kind, side, reach * 0.6666667f, time, (CVec4 *)pos, (CVec4 *)pos,
                  (CVec4 *)&m->row[2], (CVec4 *)&m->row[2], box);
#undef car
}

// FUNCTION: 0x0016ea40
// Adds the racers close enough to matter as boxes (kind 5 for a human-controlled one, else 6).
void CB3AIAvoidanceMap::CheckTraffic()
{
    if (m_racer->m_state == 0)
        return;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CAIAvoidRacer *o = (CAIAvoidRacer *)g_raceState.racers[i];
        if (o == m_racer)
            continue;
        if (m_racer->m_time > g_k3A7F34) {
            if (o == m_racer->m_1bb8)
                continue;
            if (!o->m_18fa && o->m_kind == 0 && !o->m_out)
                continue;
        }
        if (o->m_18fa && o->m_15dc == m_racer)
            continue;
        if (Abs(m_racer->m_matrix.row[3].y - o->m_matrix.row[3].y) > g_aiTuning.m_vertDistDiscardTrafficRacecars)
            continue;
        AddBox(&o->m_matrix, CVec4(g_slotCars[o->m_slot].car->velocity.v), o->m_18fa, 1, o->m_18fa ? 5 : 6, &o->m_body->boxMin);
    }
}

// FUNCTION: 0x0016eb60
// Adds the near traffic cars as boxes (kind 4) unless they tow a trailer. The velocity is the frame's forward
// row (+0x20: 0x16EC02 `add ecx, 0x642C30`, g_trafficFrames = 0x642C10) times the route speed; the draft read
// the up row, which the harness cannot see (masked address) and which made the rival's traffic boxes too big
// (mvploop75/80).
void CB3AIAvoidanceMap::AddTrafficCars()
{
    int slot;
    for (int i = 0; i < g_aiNearCarCount[slot = m_racer->m_slot]; i++) {
        CB3TrafficVehicle *d = &g_trafficDrivers[g_aiNearCarIds[slot][i]];
        CVec4 vel;
        if (!d->m_route) {
            // m_10c is the lead car (a CB3TrafficVehicle *), cast at every use: a named local lets the
            // compiler reuse the tested route instead of reloading it as the game does.
            if (!d->m_10c || !((CB3TrafficVehicle *)d->m_10c)->m_route)
                continue;
            vel = g_trafficFrames[((CB3TrafficVehicle *)d->m_10c)->m_route->m_49].m.row[2] *
                  ((CB3TrafficVehicle *)d->m_10c)->m_route->m_speed;
        } else
            vel = g_trafficFrames[d->m_route->m_49].m.row[2] * d->m_route->m_speed;
        if (d->m_174 & 2)
            continue;
        AddBox(&d->m_matrix, vel, false, 0, 4, &d->m_body->boxMin);
    }
}

// w49ak (122, unchanged): tried, all worse: no r0 local (`m_racer->` at both uses: the head loads matrix then racer as the game, 208 overall:
// the rest regalloc moves), `pos` row loaded before `m1.row[2]` (197), `q` declared after `v0` (127: the game's q copy is interleaved with the
// cover/e splats but ours keeps row 3 sunk to the add either way). Row 3 (`pos`) is the one load the game issues with rows 0-2 and keeps in XMM1
// (addps xmm1, xmm7 = pos + v0, v0 in XMM7 copied from vel in XMM0); ours reloads it from [eax+0x30] after v0.
// h2a (about 600 forms on the last block): all of it now runs in the game's order; what is left is one XMM rotation (game: cover XMM3, dt XMM4,
// rows 0-1 XMM5 / XMM6, v0 XMM7; ours rows 4 / 5, cover 6, dt 7, v0 3), rows 2 / 3 loaded in the other order, and the head's racer load one
// row early. `m1.row[i].v = cm->row[i].v; m2.row[i].v = m1.row[i].v` gives the game's XMM homes, but stores m1's rows 0-1 at once.
// m3s: 34 -> 28 found, not used: equal arms on the time step taken off `cover` (`r ? step : step`) give rows 0-1 their XMM5 / XMM6;
// cover then sits in XMM4 (game XMM3) and the step in XMM7 (XMM4). 29 forms; arms on any other operand change nothing.
// m7s (12 builds): equal arms on whole statements (cover's division, its subtraction, the clamp, `e`), with or without that form: 45-124.
// m13s 34 unchanged (30 builds): equal arms on `cover > m_dtBetweenEndVehicle` round `cover = cover - dt * 0.5f` score 47 but give dt / right / up
// the game's XMM4 / 5 / 6; then cover is in XMM7 for XMM3 and the first corner in XMM3 for XMM7.
// t7x 179 -> 26 (31 builds; every instruction now): the two matrices are whole copies (`m1 = *car->m_matrix; .. m2 = m1;`), row 3 taken out of m1 first,
// both row 3 sums behind the racer position.
// m47x 26 -> 0, plain C++: (1) m1's row 3 in ONE expression with the product inside, in front of `m2 = m1`: the product is then no named value (web, key 256)
// but a temporary, which gets its register last (XMM7), and one matrix row goes through memory as in the game (26 -> 2). `vel * cover` (operator*) stays a
// web (26). (2) The matrix pointer in a local with BOTH uses, in front of the racer's: a single-use local is moved to its use (2), two uses keep its place.
// FUNCTION: 0x0016ec70 (MATCH, m47x; history: before t7x: k1a 34 unchanged, 1,290 generated forms of the matrix block, `rel` and `cover`. h15a, link score 179: ai_016's real bodies called from AIAddSweptBox 0x16D420 (0x173C60, 0x174050,
// 0x1742F0, ..) let LTCG see that the row pointers do not escape, which moves the racer position's read (TU alone in the link: 81);
// it hangs on 0x16D420's body. h5a 34 unchanged: hill climb over statement orders and the forms of the last block. h2a 122 -> 34: the racer car's position through FlowCarPosition (116), the time step read from the tuning at
// each use (106), then both steps and the racer position computed before the first row 3 add, and row 3 read before the m1.row[2] store (34).
// h1a 122 unchanged: AddBox's row-address-first form 174-177, every row through matrix locals 141; w49ac 208 -> 122: `CAIAvoidRacer *r0 = m_racer` read into a local at the top of the body (the rel computation and the zero-length fallback use r0), then a second `r = m_racer` before `dir` (the game's racer load sits in EAX right after car->m_matrix, and re-read into EBX after the NormaliseLength call): the first half of the loop now matches row for row; one local used for both = this in EBX (conv DIFF, 148); `cm` at the top of the body = 204 (this in EBX); fwd temp / dt before dist / m2 rows from m1: no change or worse; left: dt/cover XMM homes (game xmm4/xmm3, ours xmm7/xmm2: the allocator gives the rows (right/up/row2: 3 refs each) xmm4-6 before dt), the game loads row 3 with the three other rows and keeps it in xmm1 (ours sinks the load) and stores m1/m2 rows 0-1 after the pushes in xmm5/xmm6; earlier: the game keeps len/cover in stack slots ([esp+0x10]/[esp+0x14]) and holds the car matrix rows in xmm5/xmm6, storing rows 0-1 of both matrices only after the pushes, with row 2 stored early; this build keeps len/cover in XMM registers and orders the matrix copies/spills differently (frame size 0xF8 and the 0x28-byte callee-pop call match); tried: member-wise row copies, CMatrix copy-construct, rcar local first, copy2; esc436 295 -> 223: `dir.v = r->m_1af0.v` (the game's movaps copy; `CVec4 dir = ..` is the dword copy-ctor), m1 rows copied with .v and m2 rows 0-2 read from m1 (the game forwards m1's registers), m1.row[3] += v0 in place, dt read once into a local (game xmm4); left: the game stores m1/m2 rows 0-1 only after the pushes and m1.row[2] early (only the address-taken rows go to memory early), ours stores all m1 rows at once; tried: m2 copies before q/v0 (235), vel as a .v local (229); f13b 223 -> 208: the game keeps rows 0-1 only in XMM5/XMM6 and stores them into m1 and m2 last (after the pushes), stores m1.row[2] at once and reloads it for m2.row[2], and loads car->m_vel once: rows 0-1 and row 3 as named locals (right/up/pos), vel as a .v local, m1/m2 rows 0-1 written after s2; this also gives the game's rel/d/dir slots 0x60/0x50/0x70. Left: the game loads row 3 with the other rows (ours sinks the load to the add), which leaves it no free register for row 2 (hence its reload from m1), dt in XMM4/cover in XMM3 (ours XMM7/XMM2), our m1 rows 0-1 stores land before the pushes; `m1.row[3].v = cm->row[3].v; m1.row[3] += v0` loads row 3 early but stores it twice and reloads dt (223), `m2.row[2] = m1.row[2]` through operator= same 208)
// For every flow car that would cross the racer's path soon: the car's velocity relative to the racer gives
// the time until they meet (`cover`, 0 when already within 12 m), and the box swept by the car's matrix over
// the next stretch (from `cover` to `cover` + the end-vehicle time) is added to the map.
void CB3AIAvoidanceMap::CheckCrashingTraffic()
{
    for (int i = 0; i < g_hudCarCount; i++) {
        CAIFlowCar *car = (CAIFlowCar *)g_flowCars[i];
        const CMatrix *cm = car->m_matrix;          // (m47x) used twice, in front of r0
        CAIAvoidRacer *r0 = m_racer;
        CVec4 rel = Vec4Sub(((CAIFlowCar *)r0->m_car)->m_vel, cm->row[2] * car->m_vel.w);
        float len;
        if (kVec4ZeroLenSq > LengthSq(rel)) {
            len = 0.01f;
            rel = r0->m_matrix.row[2];
        } else {
            len = rel.NormaliseLength();
            if (len < 0.01f)
                len = 0.01f;
        }
        CVec4 d = Vec4Sub(cm->row[3], m_20);
        if (Abs(d.y) > g_aiTuning.m_vertDistDiscardTrafficRacecars)
            continue;
        CAIAvoidRacer *r = m_racer;
        CVec4 dir;
        dir.v = r->m_1af0.v;
        float side = dir.Dot(d);
        float lim = 0.0f - r->m_2448;
        if (lim > side)
            continue;
        // A block of its own from here: it gives rel / d / dir / m1 the game's stack slots (77 -> 34, h2a).
        {
        float dist = d.NormaliseLength();
        float cover;
        if (dist < 12.0f) {
            cover = 0.0f;
        } else {
            float dp = d.Dot(rel);
            if (dp < 0.01f)
                continue;
            cover = dist / (dp * len);
            if (cover < 0.0f)
                continue;
            cover = cover - g_aiTuning.m_dtBetweenEndVehicle * 0.5f;
            if (cover < 0.0f)
                cover = 0.0f;
            else if (cover > 8.0f)
                continue;
        }
        CMatrix m1;
        m1 = *car->m_matrix;
        CVec4 pos = m1.row[3];
        CVec4 vel;
        vel.v = car->m_vel.v;
        float t = cover;
        m1.row[3].v = _mm_add_ps(pos.v, _mm_mul_ps(vel.v, _mm_load1_ps(&t)));   // (m47x) one expression, no named product
        CMatrix m2;
        m2 = m1;
        float e = g_aiTuning.m_dtBetweenEndVehicle + cover;
        CVec4 v1 = vel * e;
        CVec4 racerPos = FlowCarPosition((CAIFlowCar *)r->m_car);
        m2.row[3] = Vec4Add(m1.row[3], v1);
        float s2 = dir.Dot(Vec4Sub(m1.row[3], racerPos));
        AIAddSweptBox(this, 3, s2, dist, cover, &m1.row[3], &m2.row[3], &m1.row[2], &m2.row[2],
                      &g_trafficDrivers[car->m_slot].m_body->boxMin);
        }
    }
}

// FUNCTION: 0x0016f000 (perm2 MATCH: the permuter's extra parentheses around b's first cast, `((float)((i - lo) * 2))`,
// gave the game's `lea ebp,[ecx+eax]`. Before: esc556: 226 -> 1 by the hoisted-constant register order (game xmm4=0.2,
// xmm5=8/255, xmm6=1/128 = w and w*=k written before a): w, w *= k, a, b; the frame now matches too. Left: one
// operand order, `lea ebp,[ecx+eax]` (game) vs `[eax+ecx]` for i+1 in the second unrolled copy; tried esc556:
// a = i/128.0f, i declared outside the loop, a hi-3 end local (all 1). Older: esc451: 563 -> 226 by the game's statement order in the loop: the five-byte
// sum first, then a, w = sum*0.2, b, w *= 8/255, then both clamps (best/pick now live in [esp+0x10]/[esp+0x18]
// as in the game); left: our scheduler hoists b's cvtsi2ss/divss above the sum's adds (the game computes it after
// w), and the frame is 4 bytes bigger (0x28 vs 0x24, hi-3 at [esp+0x34] vs 0x30). Tried esc451: score = b*w*a
// (no change: same code), the a clamp before b (479). Older note: the game keeps
// best score and pick in stack slots with xmm0/xmm3-xmm7 holding constants (2.0 reloaded per use), pushes ebx/ebp/esi/edi at entry and loads the map into EDI; this build keeps best in a register and shrink-wraps; tried: volatile best, clamp forms (>0xFF vs >=0x100), separate w = sum*0.2f; w *= k)
// Picks the channel the AI should aim at: every channel between the two risk-scale edges of the map
// (0 and m_444, shifted by m_44c) is scored by how free its neighbourhood is (five samples of the free
// space byte), weighted by a triangle over the map and a triangle over the span; the best score wins.
int __stdcall AIFindBestChannel(CB3AIAvoidanceMap *map)
{
    int lo = (int)((0.0f - map->m_44c) * krInvMoveTime) + 0x80;
    if (lo < 0)
        lo = 0;
    else if (lo >= 0x100)
        lo = 0xFF;
    int hi = (int)((map->m_444 - map->m_44c) * krInvMoveTime) + 0x80;
    if (hi < 0)
        hi = 0;
    else if (hi >= 0x100)
        hi = 0xFF;
    float best = -0.1f;
    int pick = 0x80;
    for (int i = lo + 3; i < hi - 3; i++) {
        int sum = map->m_b[i - 3] + map->m_b[i - 1] + map->m_b[i] + map->m_b[i + 1] + map->m_b[i + 3];
        float w = (float)sum * 0.2f;
        w *= 8.0f / 255.0f;
        float a = (float)i * (1.0f / 128.0f);
        float b = ((float)((i - lo) * 2)) / (float)(hi - lo);
        if (a > 1.0f)
            a = 2.0f - a;
        if (b > 1.0f)
            b = 2.0f - b;
        float score = b * a * w;
        if (score >= best) {
            best = score;
            pick = i;
        }
    }
    return pick;
}

// FUNCTION: 0x0016f400
// Marks the channels the car's path covers between two road points: the two edges of the strip from the road
// point `node` to the next are interpolated by how far along the racer is (+0x18CC), each turned into a signed
// channel by its distance across the map; every channel from one edge to the other whose stored risk is below
// `cover` gets `cover` (risk byte, in 1/8 steps) and `risk`, and whose stored value (+0x240) is above `c` gets `c`.
void CB3AIAvoidanceMap::AddSpan(CRoadSeg *seg, unsigned short node, signed char risk, float cover, float c)
{
    const CAILaneLink *pts = (const CAILaneLink *)seg->m_track->m_points;
    unsigned a0 = pts[node].m_a, b0 = pts[node].m_b, a1 = pts[node + 1].m_a, b1 = pts[node + 1].m_b;
    float t = MaxF(MinF(*(float *)((char *)m_racer + 0x18CC), 1.0f), 0.0f);
    const CVec4 *T = (const CVec4 *)g_pickupState[4];
    CVec4 q0 = Lerp(T[a0], T[a1], t);
    float d0 = Vec4Sub(q0, m_10).Dot(m_30) - m_44c;
    T = (const CVec4 *)g_pickupState[4];
    CVec4 q1 = Lerp(T[b0], T[b1], t);
    float d1 = Vec4Sub(q1, m_10).Dot(m_30) - m_44c;
    int hi = (int)(krInvMoveTime * d0) + 0x80;
    int lo = (int)(d1 * krInvMoveTime) + 0x80;
    if (hi < 0 || lo >= 0x100)
        return;
    if (lo < 0)
        lo = 0;
    if (hi >= 0x100)
        hi = 0xFF;
    for (; lo <= hi; lo++) {
        if (m_b[lo] * (8.0f / 255.0f) > cover) {
            float bytes = cover * 255.0f;
            m_b[lo] = (unsigned char)(bytes * 0.125f);
            m_a[lo] = risk;
        }
        if (m_c[lo] * (500.0f / 32767.0f) > c) {
            float scaled = ClampF(c, -500.0f, g_k3A2808) * 32767.0f;
            m_c[lo] = (short)(scaled * 0.002f);
        }
    }
}

// FUNCTION: 0x0016f6c0 (MATCH h1a, 191 -> 0)
// h1a: no node pointer locals anywhere (each field through seg->m_track->m_nodes[..], id read before next: 191 ->
// 145 with the kind-4 walks as for(;;), 99 with their done-flag form), then the second kind-4 walk's node index in
// a local instead of m_racer->m_seg twice (99 -> 0).
// (Attempts before h1a, for the record: f42n 201 -> 191 (stmtsweep: the second walk's start reads nx = m_next[1] before id = m_seg[1]); f19a 213 -> 201: the second walk's start as two reads through seg->Node(node) (`id = seg->Node(node)->m_seg[1]; nx = seg->Node(node)->m_next[1];`, no nd pointer): the game re-reads seg->m_track there and reads id through the folded address before it forms the pointer; the same two-read form in the kind-5 latches is worse (250 with a `next` temporary, 209 with the start form too), `n2 = s->Node(nx)` in the latches changes nothing; left as before: the latches' `lea ecx,[eax+edi]` and the kind-4 walks' registers; w25a 213 unchanged; tried (all 213 or worse): n2 declared once at function scope, the kind-5 latches re-reading through `nd` instead of `n2`, `id` read before `nx` in the latch (261); the second pass's kind-5 walk start is where the game re-reads seg->m_track after the wrap join (`mov eax,[ecx+4]`) while ours keeps the track in ECX across it, and the game's kind-5 latch uses `lea ecx,[eax+edi]; mov al,[ecx+4]` (pointer kept apart from `id`) where ours does `add eax,edi; mov al,[eax+4]`; the second kind-4 walk keeps nx in EDX and the nodes pointer in EBP (ours nx in EBP); earlier: structure/ops match but registers differ: the game holds m_racer in EAX and the track in ECX (ours the reverse) and loads m_nodes after the node*10 index; tried: no/with a CRoadTrack local, load order of next/seg in the chains, inlined ClearAhead count=1; permuter candidate; esc171: the two kind-4 walks as done-flag loops with &g_roadSegs[id] taken after the ClearAhead test: both unrotated like the game, 327 -> 220 (done-flag alone 293); esc425 220 -> 213: the game keeps the second loop's counter in the first loop's slot [esp+0x18] (one `int i` for both loops) and dist/time at +0x10/+0x14 (declared once at the top, before i; shared `i` alone with per-loop dist/time 240); left: the second pass re-reads seg->m_track for m_nodes after the wrap (ours CSEs it), the g_roadSegs[id].m_track load scheduled before nx*10, and the kind-4 loop's latch reloads (ours reloads ecx/ebp in a block before the head))
// Marks the road's no-go zones in the map: for each of the next ten road points (the first with the hard
// offsets, the rest with the soft ones plus a growing future extra) the junction nodes (kind 5) and the
// lanes joining them are added as spans, then (for a car that is not flagged) the kind-4 nodes ahead.
void CB3AIAvoidanceMap::CheckNoGoZones()
{
    CONV_STACK_THIS();
    float dist, time;
    int i;
    for (i = 0; i < 10; i++) {
        if (i == 0) {
            dist = g_aiTuning.m_hardNoGoOffsetDistance;
            time = g_aiTuning.m_hardNoGoOffsetTime;
        } else {
            dist = (float)i * g_aiTuning.m_extraSoftNoGoOffsetDistFuture + g_aiTuning.m_avoidSoftNoGoOffsetDistance;
            time = (float)i * g_aiTuning.m_extraSoftNoGoOffsetTimeFuture + g_aiTuning.m_avoidSoftNoGoOffsetTime;
        }
        CRoadSeg *seg = (CRoadSeg *)m_racer->m_lane;
        CRoadTrack *t = seg->m_track;
        unsigned short node = m_racer->m_seg + i;
        if (node >= t->m_count) {
            if (!t->m_loops)
                break;
            node -= t->m_count;
        }
        // h1a: every node field is read afresh through the segment (no node pointer locals), id before next.
        if ((seg->m_track->m_nodes[node].m_flags & 7) == 5)
            AddSpan(seg, node,
                    (seg->m_track->m_nodes[node].m_seg[0] == 0xFF || seg->m_track->m_nodes[node].m_seg[1] == 0xFF) ? 1 : 2,
                    time, dist);
        unsigned char id = seg->m_track->m_nodes[node].m_seg[0];
        unsigned short nx = seg->m_track->m_nodes[node].m_next[0];
        while (id != 0xFF) {
            CRoadSeg *s = &g_roadSegs[id];
            if ((s->m_track->m_nodes[nx].m_flags & 7) == 5) {
                if (s->m_track->m_nodes[nx].m_seg[0] != 0xFF && s->m_track->m_nodes[nx].m_seg[1] != 0xFF)
                    AddSpan(s, nx, 2, time, dist);
                else if (i == 0)
                    AddSpan(s, nx, 1, time, dist);
            }
            id = s->m_track->m_nodes[nx].m_seg[0];
            nx = s->m_track->m_nodes[nx].m_next[0];
        }
        seg = (CRoadSeg *)m_racer->m_lane;
        node = m_racer->m_seg + i;
        if (node >= seg->m_track->m_count && seg->m_track->m_loops)
            node -= seg->m_track->m_count;
        id = seg->Node(node)->m_seg[1];
        nx = seg->Node(node)->m_next[1];
        while (id != 0xFF) {
            CRoadSeg *s = &g_roadSegs[id];
            if ((s->m_track->m_nodes[nx].m_flags & 7) == 5) {
                if (s->m_track->m_nodes[nx].m_seg[0] != 0xFF && s->m_track->m_nodes[nx].m_seg[1] != 0xFF)
                    AddSpan(s, nx, 2, time, dist);
                else if (i == 0)
                    AddSpan(s, nx, 1, time, dist);
            }
            id = s->m_track->m_nodes[nx].m_seg[1];
            nx = s->m_track->m_nodes[nx].m_next[1];
        }
    }
    if (*((unsigned char *)m_racer + 0x1B90))
        return;
    for (i = 0; i < 1; i++) {
        CRoadSeg *seg = (CRoadSeg *)m_racer->m_lane;
        unsigned short node = m_racer->m_seg + i;
        dist = (float)i * g_aiTuning.m_extraSoftNoGoOffsetDistFuture + g_aiTuning.m_avoidSoftNoGoOffsetDistance;
        time = (float)i * g_aiTuning.m_extraSoftNoGoOffsetTimeFuture + g_aiTuning.m_avoidSoftNoGoOffsetTime;
        if (node >= seg->m_track->m_count) {
            if (!seg->m_track->m_loops)
                return;
            node -= seg->m_track->m_count;
        }
        if ((seg->m_track->m_nodes[node].m_flags & 7) == 4)
            AddSpan(seg, node, 7, time, dist);
        unsigned char id = seg->m_track->m_nodes[node].m_seg[0];
        unsigned short nx = seg->m_track->m_nodes[node].m_next[0];
        // Done-flag walks: c2 merges their two `id == 0xFF` tests, so both stay top-tested as in the
        // game (esc171); the segment address is only taken once the node ahead is clear.
        bool done = false;
        while (!done) {
            if (id == 0xFF) {
                done = true;
            } else {
                if (!ClearAheadInline(g_roadSegs[id].m_track, nx, 1))
                    break;
                CRoadSeg *s = &g_roadSegs[id];
                if ((s->m_track->m_nodes[nx].m_flags & 7) == 4)
                    AddSpan(s, nx, 7, time, dist);
                id = s->m_track->m_nodes[nx].m_seg[0];
                nx = s->m_track->m_nodes[nx].m_next[0];
            }
        }
        seg = (CRoadSeg *)m_racer->m_lane;
        node = m_racer->m_seg;
        id = seg->m_track->m_nodes[node].m_seg[1];
        nx = seg->m_track->m_nodes[node].m_next[1];
        done = false;
        while (!done) {
            if (id == 0xFF) {
                done = true;
            } else {
                if (!ClearAheadInline(g_roadSegs[id].m_track, nx, 1))
                    break;
                CRoadSeg *s = &g_roadSegs[id];
                if ((s->m_track->m_nodes[nx].m_flags & 7) == 4)
                    AddSpan(s, nx, 7, time, dist);
                id = s->m_track->m_nodes[nx].m_seg[1];
                nx = s->m_track->m_nodes[nx].m_next[1];
            }
        }
    }
}

// FUNCTION: 0x0016fb50
// esc283 (behaviour fix, MATCH): the offset is divided by THIS lane's length (`here`, spilled to [esp+0xC] right
// after the first call) and scaled by the signed merged length (the racer's lane, or `here`), which the game keeps
// in |here|'s dead slot [esp+4] (the store at 0x16FBF6 overwrites it; no fabs in the tail). esc253's imported body
// divided by the merged length and scaled by |here|, which scored 12.
int CB3AIAvoidanceMap::CalcRiskOfPosition(CAISegHolder *lane, unsigned short seg, const CVec4 *pos,
                                          float *a, float *b, float *c)
{
    *a = 0.0f;
    *b = 0.0f;
    *c = 0.0f;
    if (m_444 == 0.0f)
        return 0;
    float here = AILaneLength(seg, lane, seg);
    if (Abs(here) <= g_k384208)
        return 0;
    float len = (seg != m_racer->m_seg || lane != m_racer->m_lane)
                    ? AILaneLength(m_racer->m_seg, m_racer->m_lane, m_racer->m_seg)
                    : here;
    CVec4 p;
    AILanePoint(lane, seg, 1, &p);
    CVec4 dir;
    AILaneRight(lane, seg, &dir);
    dir.y = 0.0f;
    dir.Normalise();
    float d = Vec4Sub(*pos, p).Dot(dir);
    float v = (d / here - (m_444 - m_44c) / m_444) * len;
    v *= krInvMoveTime;
    int iv = (int)(-v - -128.0f);
    iv = Max(iv, 0);
    int idx = Min(iv, 255);
    GetChannelRisk(idx, a, b, c);
    return m_a[idx];
}
// ==== end datadefs ====

// FUNCTION: 0x0016fcd0
// (l2a 6 -> MATCH: the store to *c in both arms of an if. History: h15a 6 unchanged: every order of the three zero stores x AssignRef on any subset, 6-20; only the stack slots of the two inline MaxF operand spills differ ([esp+0x1c]/[0x24] swapped in the first loop, 0x24/0x1c in the second); every other instruction matches; tried: width!=0 arm first, MaxF through a named copy, direct *a stores; esc46: per-loop float v, one shared int i, *c straight into MaxF, swapped-param MaxF2 (no change); esc50_slots: 0x1C and 0x24 are not locals but the caller's dead incoming stack-parameter homes (probably a at +0x1C and c at +0x24 after the pushes; not verified): the game homes MaxF's first operand (*c) at 0x1C and v at 0x24, ours the reverse, so the knob is which parameter slot frees first, not any local's declaration; sv47_07: the colouring is the game's ({v loop1, i loop2} share one home, {cur loop1, v loop2} the other), only the two classes' homes are swapped; MaxF(*c, v) without the cur copy: no change; sv82_07: swapping the arms (`channel >= 0x80` first) flips the block layout, 177; permuter 450 s reached 7 with a contorted body (float *c_0 = c copy, chained `*a = *c_0 = 0.0f`, int i_0 hoisted for loop 2: build/agent_sv82_07/perm), not applied; lead: a copy of c or the zeroing order may decide which dead param home each class gets; esc133: the MaxF spill homes follow the IL order of the three zero stores: chained `*a = *b = *c = 0.0f` (c stored first) gives the game's homes (9 -> 6), but then the stores come out c, b, a (game a, b, c; separate statements a, b, c give the swapped homes; *c = *b = *a, a then c=b, b=a then c, a c0 copy: all 9); the game's source references c first yet stores a first, form unknown; best score 6; esc323 class: stack-slot packing (dead param homes), skip; esc566: the homes follow the FIRST pointer
// stored: `*c = zero, *a = zero; *b = zero;` has the game's homes but the c-first store order (8); a-first forms
// (`*c = *b = (*a = 0)`, c-first pointer copies, an inline Clear(c, b, a)) all 9; permuter 600 s mix: 6;
// f2b (still 6): the spill temps are the inlined MaxF's a/b/r (core/maths.h, __asm). Game slots: +0x24 (c's dead
// home) = {MaxF b loop 1, i loop 2}, +0x1C (a's dead home) = {MaxF a loop 1, MaxF b loop 2}, +0x10 = {r loop 1,
// MaxF a loop 2}, +0x14 = r loop 2: first fit over the temps in creation order (b, a, r; i, b, a, r) with the
// free homes listed c's first, a's second; ours with a stored first lists a's home first. The list order
// follows the IL order of the first STORE through each pointer and nothing else: `*c = 0` first then the
// three stores a, b, c (the dead store is removed early) 9, an inline ClearRisk(a, b, c) (arguments evaluated
// c first, stores a, b, c) 9, tools/namesearch.py on a, b, c, v, i, j, f, width INSENSITIVE (17 builds).
// l2a: a store in both arms is merged late, so c's home is listed first while the store is still emitted last.)
// Risk summary of one channel: *a = average risk over the car's width (the m_440 channels from `channel`
// outwards; a blocked (7) channel counts as 0), *b = the sum of the risk of free channels beyond the car's
// edge, *c = the largest per-channel risk inside the width.
void __fastcall CB3AIAvoidanceMap::GetChannelRisk(int channel, float *a, float *b, float *c)
{
    const float k = 8.0f / 255.0f;
    *a = 0.0f;
    *b = 0.0f;
    if (channel < 0x80)     // both arms clear c: matching only (order of MaxF's spill homes)
        *c = 0.0f;
    else
        *c = 0.0f;
    if (m_444 == 0.0f)
        return;
    unsigned char width = m_440;
    float v;
    if (channel < 0x80) {
        if (width != 0) {
            for (int i = 0; i < m_440; i++) {
                v = 8.0f - m_b[channel + i] * k;
                if (m_a[channel + i] == 7)
                    v = 0.0f;
                *a = *a + v;
                *c = MaxF(*c, v);
            }
            *a = *a / (float)m_440;
        } else {
            *a = 8.0f - m_b[channel] * k;
        }
        int j = m_442;
        for (; j >= channel; j--) {
            float f = m_b[j] * k;
            if (f < 2.0f && m_a[j + channel] != 7)
                *b = (8.0f - f) + *b;
        }
    } else {
        if (width != 0) {
            for (int i = 0; i < m_440; i++) {
                v = 8.0f - m_b[channel - i] * k;
                if (m_a[channel - i] == 7)
                    v = 0.0f;
                *a = *a + v;
                *c = MaxF(*c, v);
            }
            *a = *a / (float)m_440;
        } else {
            *a = 8.0f - m_b[channel] * k;
        }
        int j = m_441;
        for (; j <= channel; j++) {
            float f = m_b[j] * k;
            if (f < 2.0f && m_a[j + channel] != 7)
                *b = (8.0f - f) + *b;
        }
    }
}

// FUNCTION: 0x00170100
// Sets how much of the car's width is covered, per side, from how far the car is tilted.
void CB3AIAvoidanceMap::CalculateCarCoverage()
{
    float a = Abs(m_racer->m_1af0.Dot(m_racer->m_car->m_matrix->row[2]));
    float b = Abs(m_racer->m_1b00.Dot(m_racer->m_car->m_matrix->row[2]));
    float sa = a * 0.5f;
    sa *= m_racer->m_2444;
    float sb = b * 0.3f;
    sb *= m_racer->m_2448;
    float sum = sb + sa;
    float k = krInvMoveTime;
    float s = k * sum;
    int t = (int)s;
    int l = t + 0x81, r;
    if (l >= 0x100) {
        l = 0xFF;
        r = l - 2 * t;
    } else {
        r = (int)((0.0f - sum) * k) + 0x7F;
        if (r < 0) {
            r = 0;
            l = 2 * t;
        }
    }
    m_441 = (unsigned char)l;
    m_442 = (unsigned char)r;
    unsigned char c = (unsigned char)s;
    m_440 = (unsigned char)((c + 1) * 2);
}

// FUNCTION: 0x00170260 (f28a 43 -> MATCH: (1) the point table g_pickupState[4] read at each of the four uses
// instead of through a `T` local reassigned between the Lerps (43 -> 15: with the local, b1 joined the later
// `movzx edx` index and took DX; without it b1 takes the dying pts register AX and the m_racer load moves
// above the b1 read, the row f20a / f21a chased through 75 forms of the reads); (2) the racer's car in a
// `car` local before the position copy (15 -> MATCH: car in EAX, matrix row in EDX; `r = m_racer` 3, a matrix
// local 15, a row pointer 21, the direct assignment 45). History: f20a 66 -> 43: no separate index local: the far arm writes its stepped
// node back into n (`n = a;`) and the points are indexed by n; the first pass is now the game's (track in EAX,
// points in EDX, `lea`, a0 then a1 through the pointer). Left: one EAX/EDX flip in the second pass: the game
// loads m_racer into EDX BEFORE the b1 read and reads t through it after, so b1 has to take AX (the dying pts
// register) and T / the m_00 copy pointer take EDX; ours reads b1 first into DX (its later movzx home) and
// everything after is the other register, down to the tail's rotation. Tried, no change (43): `r = m_racer`
// before b1 with t through r, t through a `const float *` formed before b1, `float t; b1; t = ..`, b1 first,
// `b1 == a1`; worse: t declared between b0 and b1 (48: racer is dead before b1 and b1 still takes DX), t before
// both (51), b1 as unsigned / int / short (60 / 60 / 55), `pts[1].m_b` at each use (68), `b0 == a0` (44);
// per-arm `->m_track` reads into a track local also give 43 (same code). f21a (27 more forms, 43): b1 takes DX
// in ours whatever the order (with t read between b0 and b1 the racer load moves above b0 and b1 still takes DX:
// 48), so the cause is that b1's web joins the later `movzx edx` index while the game's does not; no change:
// a `same0` bool before the reads, t through a char pointer, `b0 == a0` second, a second points variable,
// `pts++`; worse: t assigned in an else chain / from 1.0f (60 / 61), `pts[1].m_b` in the test with b1 read
// after (51), b1 read in both arms (48), ternary (60). Earlier: f19a 146 -> 66, see the f19a note below; f13b 211 -> 146: the game's block order is test 1, test 2, the plain
// StepSeg(&n) arm, then the g_roadSegs arm, and it reloads lane->m_track->m_nodes for the second test: the far
// side's segment read into an `other` byte (0xFF by default) inside the first test, ONE if/else on it after, and
// the node taken through a re-read of m_racer->m_lane (stops the CSE of the node base); the `&&`-with-comma form
// and its `||` inverse both put the g_roadSegs arm first (198), duplicated plain arms hoist `push 0` (204); n
// read before lane gives the game's `xor r,r; mov r16,[..]` load. Left: registers only: the game holds m_racer
// in ECX and n in EAX (ours EAX/ECX) and stores n before the index is built, copies lane (`mov ecx,esi`) for
// the reload and builds the node as index + base (`add eax,ecx`); `&pts[i]` as a pointer local: 147 -> 146;
// esc458: no better (211): `lane->Node(n)` for the node pointer in the comma test
// or in both tests (211), `int n/a/b` with `(unsigned short *)&n` casts plus Node(n) (211; Node only in the comma 214,
// plain ints 215): ours keeps `movzx eax,word [..]` where the game loads n and a with `xor eax,eax; mov ax,[..]` and
// stores the dword (a ushort widened with don't-care upper bits) and CSEs the node base the game reloads;
// older: the original reloads lane->m_track->m_nodes inside the arm (`mov ecx,esi; mov edx,[ecx+4]; mov ecx,[edx+8]; add eax,ecx`) and keeps node*10 in EAX, loads the node with `xor eax,eax; mov ax,[..]`, and uses separate StepSeg tails; this build CSEs the node pointer and uses movzx (0x345 bytes vs 0x382); tried: shared vs separate node variables, nd pointer vs repeated m_track->m_nodes[n] expressions; StepSeg stand-in needs the real body + an ALIGN_NEED RoadStepFind stand-in to keep this=ESI/node=EDI; esc380: vec4.h's stack-convention pin for the out-of-line Lerp (dead `__asm mov eax, a/b`) moved this function's two inlined Lerps 211 -> 233; the game's sites spill both addresses (a=[esp+0x14], b=[esp+0x18]) as vec4.h does; esc383: pin removed (LerpCall for the out-of-line sites), back to 211)
// f19a 146 -> 66 (242 instructions as the game): `CAIAvoidRacer *r = m_racer` read into a local for n and
// lane gives the game's head (racer ECX, n EAX, n stored before the index: 115); the far side's segment and
// node as TWO reads through the re-read lane's Node(n) (`..->Node(n)->m_seg[1]`, `..->Node(n)->m_next[1]`,
// no `nd` local) give `add eax,ecx` (index + base), `other` in CL and the `xor edx,edx; mov dx` load (66).
// Left: the lane-point reads (the game loads m_points, widens i in place, forms the pointer and reads a0 then
// a1 through it; ours reads a1 through the folded address first) and the EAX/EDX rotation that follows from
// it down to the tail. Tried there: a0/a1 as two statements, reversed, `pts->` / `(pts + 1)->` (all 66),
// indexing m_points with i and i + 1 (78), unsigned a0/a1 (107), `unsigned i` (127). Also no better: the
// first test through a forceinline predicate, `lane->Node(n)->m_seg[0]`, a `nodes` local (146 at the time),
// `lane->Node(n)` without the m_racer re-read (154 / 160), `m_nodes + n` and `n + m_nodes` (same code),
// m_next before m_seg (94), `int n` (150).
// Places the racer in the map: m_00/m_10 are the two edges of the road at the racer's position (the road
// points of its node and the next, interpolated by how far along it is), m_30 the flat direction from
// edge 1 to edge 0 (the map's width axis, from the racer's velocity if the edges coincide), m_444 the road
// width, m_20 the car's position, and m_44c / m_448 its signed offsets from the two edges.
void CB3AIAvoidanceMap::CalculateCarPositionInMap()
{
    CAIAvoidRacer *r = m_racer;
    unsigned short n = r->m_seg;
    CRoadSeg *lane = (CRoadSeg *)r->m_lane;
    unsigned short a;
    CRoadSeg *s;
    unsigned char other = 0xFF;
    if (lane->m_track->m_nodes[n].m_seg[0] == 0xFF) {
        other = ((CRoadSeg *)m_racer->m_lane)->Node(n)->m_seg[1];
        a = ((CRoadSeg *)m_racer->m_lane)->Node(n)->m_next[1];
    }
    if (other == 0xFF) {
        s = lane->StepSeg(&n, 0);
    } else {
        s = g_roadSegs[other].StepSeg(&a, 0);
        n = a;                          // f20a: the stepped node goes back into n (no separate index local)
    }
    const CAILaneLink *pts = &((const CAILaneLink *)s->m_track->m_points)[n];
    unsigned short a0 = pts[0].m_a, a1 = pts[1].m_a;

    r = m_racer;
    n = r->m_seg;
    lane = (CRoadSeg *)r->m_lane;
    unsigned short b;
    other = 0xFF;
    if (lane->m_track->m_nodes[n].m_seg[1] == 0xFF) {
        other = ((CRoadSeg *)m_racer->m_lane)->Node(n)->m_seg[0];
        b = ((CRoadSeg *)m_racer->m_lane)->Node(n)->m_next[0];
    }
    if (other == 0xFF) {
        s = lane->StepSeg(&n, 1);
    } else {
        s = g_roadSegs[other].StepSeg(&b, 1);
        n = b;
    }
    pts = &((const CAILaneLink *)s->m_track->m_points)[n];
    unsigned short b0 = pts[0].m_b, b1 = pts[1].m_b;

    float t = *(float *)((char *)m_racer + 0x18CC);
    if (a0 == b0)
        t = 1.0f;
    else if (a1 == b1)
        t = 0.0f;
    // f28a: the point table read at each use (no table local)
    m_00 = Lerp(((const CVec4 *)g_pickupState[4])[a0], ((const CVec4 *)g_pickupState[4])[a1], t);
    m_10 = Lerp(((const CVec4 *)g_pickupState[4])[b0], ((const CVec4 *)g_pickupState[4])[b1], t);
    m_30 = Vec4Sub(m_00, m_10);
    m_30.y = 0.0f;
    if (kVec4ZeroLenSq > LengthSq(m_30))
        m_30 = -Vec4Cross(g_vecUp, *(CVec4 *)((char *)m_racer + 0x18E0));
    m_444 = m_30.NormaliseLength();
    CAIFlowCar *car = (CAIFlowCar *)m_racer->m_car;
    CVec4 q = car->m_matrix->row[3];
    m_20 = q;
    m_44c = Vec4Sub(m_20, m_10).Dot(m_30);
    m_448 = 0.0f - Vec4Sub(m_20, m_00).Dot(m_30);
}

// FUNCTION: 0x001705f0
// esc231: matched by writing planner+0 as `raw[0x1A00 / 4] = planner` (self-based, like the other eight) instead of
// `*(void **)planner = planner`: a store through a second base pointer may alias the self-based ones, so the
// scheduler chained them and `mov eax,esi` could only rise past the stores after it (score 8). c2 still emits the
// zero-displacement store as `[edi]` (the lea'd planner). Earlier tries: planner local placement, self copy,
// LinkAIDriver forceinline helper, planner-based `void **pp` (24).
// Callers 0x1A9EC0 / 0x1A9F00 (CB3World::Construct): resets one AI driver (this=ESI).
void ResetAIDriver(CB3AICar *self, int)
{
    if (g_ai3F72C4 == -1)
        g_ai3F72C4 = 0;
    if (g_ai3F72D0 == -1)
        g_ai3F72D0 = 0;
    if (g_ai3F72C8 == -1)
        g_ai3F72C8 = 0;
    if (g_ai3F72CC == -1)
        g_ai3F72CC = 0;
    self->m_2464 = 0;
    if (g_ai3F72D4 == -1)
        g_ai3F72D4 = 0;
    CAIPlanner *planner = &self->m_planner;
    AIResetShared();
    void **raw = (void **)self;
    raw[0x21A0 / 4] = self;
    raw[0x2160 / 4] = self;
    raw[0x2164 / 4] = planner;
    raw[0x1A00 / 4] = planner;
    raw[0x1A04 / 4] = self;
    raw[0x1A08 / 4] = planner;
    raw[0x2150 / 4] = planner;
    raw[0x2154 / 4] = self;
    raw[0x2158 / 4] = planner;
    ResetModelState(self);
    self->m_1920 = 1;
    self->m_2464 = 1;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
int g_ai3F72C0 = -1;                                     // 0x003F72C0 (q31x: with g_ai3F72D8, from ai_005.cpp)
int g_ai3F72C4 = -1;                                     // 0x003F72C4
int g_ai3F72C8 = -1;                                     // 0x003F72C8
int g_ai3F72CC = -1;                                     // 0x003F72CC
int g_ai3F72D0 = -1;                                     // 0x003F72D0
int g_ai3F72D4 = -1;                                     // 0x003F72D4
int g_ai3F72D8 = -1;                                     // 0x003F72D8
// ==== end of data ====
