// Score light/shadow view (config/tu_split.csv score_007, 0x19A3E0-0x19A9E0; partial: only
// 0x19A3E0 so far). See include/score/scoreshadow.h.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "score/scoreshadow.h"
#include "game/racers.h"
#include "render/graphicsmgr.h"
#include "world/environment.h"
#include "core/maths.h"
#include "core/conv.h"
#include "game/raceobj.h"
#include "race/playerflow.h"
#include "world/trafficnet.h"

// The file's own constants, in the game's order (row 497 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krShadowPlaneOffset = 0.06f;                                // shadow caster: the third argument of DrawShadow
const float krShadowValueA      = 1.25f;                                // A to D: no reader found, the meaning is not known
const float krShadowValueB      = 5.0f;
const float krShadowGrowth      = 0.4f;                                 // the shadow grows with the height above the ground
const float krShadowValueC      = 0.7f;
const float krShadowValueD      = 0.4f;
const float krShadowRange200    = 200.0f;                               // five distances, of which the squares are taken below; no reader found
const float krShadowRange40     = 40.0f;
const float krShadowRange15     = 15.0f;
const float krShadowRange30     = 30.0f;
const float krShadowRange50     = 50.0f;

const float krFar200Sq = krShadowRange200 * krShadowRange200;           // 0x0060E670 40000
const float krFar40Sq = krShadowRange40 * krShadowRange40;              // 0x0060E6C4 1600
const float krFar15Sq = krShadowRange15 * krShadowRange15;              // 0x0060E678 225
const float krLimit30Sq = krShadowRange30 * krShadowRange30;            // 0x0060E65C 900
const float krShadowFar50SquaredDistance = krShadowRange50 * krShadowRange50; // 0x0060E660 2500

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants497(float r) { return r * krShadowValueA + r * krShadowValueB + r * krShadowValueC + r * krShadowValueD; }

class CWorldStream;
#define g_worldStreams IN_OBJECT(g_world, 0x12adc8, CWorldStream (*)[])  // 0x007397C8 (world/worldstream.h; stride 0x1CC)
struct CHudCar;
#define g_hudCarCount IN_OBJECT(g_world, 0x12359c, int *)  // 0x00731F9C (vehicle_012.cpp)
#define g_hudCars IN_OBJECT(g_world, 0x123490, CHudCar *(*)[])  // 0x00731E90 (vehicle_012.cpp)

template <class T> static inline T &RawAt(void *base, int off) { return *(T *)((char *)base + off); }

struct CLightBlock { unsigned int v[4]; };
struct CRows3 { CVec4 r[3]; };          // the rotation rows of a CMatrix (esc672)

// FUNCTION: 0x0019a3e0
// (MATCH since esc673: `base` used for the +0xB38 read, scored against the real ShadowDrawSegments body
// (harness/score/score_007.shadow.cpp). The scores in the history below were taken against a stand-in that stored
// its pointer arguments, which made a/b/m escape; they do not rank forms. History: the original loads the car pointer (racer+0x50) and a.from (+0xE80) before the row3 constant, keeps the car in EDI and holds a.from in XMM1 across the block; ours loads them after the row3 stores, car in EAX, a.from in XMM0 (sub esp 0xf8 vs 0xb8); tried: dir/a/b scope blocks (dir+a/b blocks = best), b.z store before b.from, a.to before a.from, car reloaded per access (49), car at top (58), a.from hoisted before row3 (80), a.from first in block (29); suspect: the car-pointer load placement/register (EDI home) and the racer local's lifetime; best score 25; esc586 25 -> 17: a block ending m's scope before SetAlphaBlendStages hoists the car load above the row-3 stores (block around the whole body incl. racer 25, without the inner a/b block 54); left: the game also hoists a.from into XMM1 above the row-2 store and moves the car to EDI before the lane load; typed car struct, const char *, a seg pointer, a named copy of a.from: no change; esc671 (17 holds; none better): the game's `mov edi,eax` is a second copy of the car used only for the +0xD index and the +0xB38 read (a.from/a.to/+0xBF8 go through EAX). Tried on the esc586 form: a second `char *car2 = racer+0x50` for the index (27, CSE'd without a copy), the index read through an inline helper / an inline member / a helper building both segments (17 each, identical code), racer reassigned to the car (17), a `wheel = car + idx * 0x40` local (17), racer+0x50 re-read for: to/from/bf8 (19), from only (19), index only (30), bf8 only (23), the inner or outer index term only (27 / 17), everything with no local (41), a CMoveSegment struct copy of car+0xE80 (24), `__m128 from` read before the row-3 stores + an index local (27); esc672 17 -> 9: (1) the copy is a pair of adjacent re-reads of racer+0x50 right after a.to (`int i = car2->idx; char *base = car2;`, both through the racer): together they form one temporary that stays a register copy of `car`; one re-read alone, a second local = car, references, casts, struct/union wrappers, out-params, a by-value/modified inline parameter, 21 pointer-arithmetic spellings of the index expression: no copy (all 17); (2) `from` in an __m128 local before the row-3 stores keeps XMM1 once the LookAt result is copied as three rows through the returned pointer (the whole-matrix assignment brings back a dead row-3 copy, 29). Left (9): the from load sits after the row-2 store instead of before it, and the copy takes ECX and dies at the index read: the game's copy is EDI and also bases the +0xB38 read. `base` used for +0xB38 gives exactly that but moves `push 0` behind the b.from store and takes EAX for &m (21; also with the index statements after a.to.y 29, base first 21, +0xBF8 through base 35 / through the racer 27, b.from.z first 26, b.from before b.to 24, a.from before a.to.y 44, a `float &z` reference to the wheel field 19 (lea), three row statements through a pointer 9 (same code), _mm_load_ps 9, a CVec4 from local 70, a const-reference LookAt result 33-35 (rows read from the stack), the segment code in an inline member of the caster 28); a 400 s permuter run from the 9 form: see docs/research/batches/esc672.md)
// Builds the light view for the racer's score shadow: the graphics manager's light vector, the
// negated sun direction, and a segment pair (the car's two tracked points) drawn with a look-at
// matrix.
void SetupScoreShadow(CScoreShadowView *view, int racerIndex)
{
    CRacer *racer = g_raceState.racers[racerIndex];
    RawAt<CLightBlock>(view, 0) = RawAt<CLightBlock>(&g_graphicsManager, 0x660);

    {
        CVec4 dir = *(CVec4 *)&g_environment.m_entries[g_environment.m_130];
        view->negSun = -dir;
    }
    SetupBlobShadow();

    {
        // esc586: m's scope ends before SetAlphaBlendStages (25 -> 17: the car pointer is loaded before the
        // row-3 stores, as in the game; the same statements without this block score 25).
        CMatrix m;
        {
            CVec4 dir2;
            dir2.x = 0.0f;
            dir2.y = 1.0f;
            dir2.z = 0.0f;
            // esc672: only the three rotation rows are copied (through the returned pointer); with the
            // whole-matrix assignment the car/from loads below bring back a dead row-3 copy.
            *(CRows3 *)&m = *(const CRows3 *)&LookAt(dir2, RawAt<CVec4>(racer, 0x30));
        }
        // esc672: the car and its `from` point are read before the row-3 stores (the game holds from in
        // XMM1 across them).
        char *car = RawAt<char *>(racer, 0x50);
        __m128 from = RawAt<CVec4>(car, 0xE80).v;
        m.row[3].v = _mm_setzero_ps();
        m.row[3].y = 0.005f;

        {
            CMoveSegment a;
            a.to = RawAt<CVec4>(car, 0xE90);
            // esc672: the wheel index and the car pointer are re-read from the racer right after a.to.
            // Two adjacent re-reads of memory a named local already holds become one temporary that is
            // a register COPY of that local (the game's `mov edi,eax`); one re-read alone folds into
            // the local with no copy. `base` (the copy, EDI) is the base of the +0xB38 read (esc673).
            int i = RawAt<signed char>(RawAt<char *>(racer, 0x50), 0xD);
            char *base = RawAt<char *>(racer, 0x50);
            a.to.y = 0.0f;
            a.from.v = from;
            a.from.y = 0.0f;
            CMoveSegment b;
            b.to = a.to;
            b.from = a.from;
            b.to.z = RawAt<float>(base, i * 0x40 + 0xB38);
            b.from.z = RawAt<float>(car, 0xBF8);
            ShadowDrawSegments(&a, &b, &m, 1.0f, 1.0f, 0.0f);
        }
    }
    SetAlphaBlendStages();
}

// FUNCTION: 0x0019a580 ?DrawBlobShadows@@YGXPAUCScoreShadowView@@H@Z
// view = g_environment+0x640 (0x60E680), on the stack with the view index (ret 8). Fills the light
// block, then draws a DrawShadow 0x19A7C0 for every visible racer (caster racer+0x10), every near
// traffic car of this view's racer (caster driver+0x70) and every HUD car (caster +0x1360).
// (Was the MVP draft Mvp_ScoreShadow_19A580 in render/render_006.cpp.)
void __stdcall DrawBlobShadows(CScoreShadowView *sv, int view)
{
    CONV_STACK(sv);
    CONV_STACK(view);
    int numRacers = g_raceState.numRacers;
    if (!RawAt<char>(&g_graphicsManager, 0x5F))
        return;
    RawAt<void *>(sv, 0x10) = (char *)g_worldStreams + view * 0x1CC;
    RawAt<CLightBlock>(sv, 0) = RawAt<CLightBlock>(&g_graphicsManager, 0x660);
    {
        CVec4 dir = *(CVec4 *)&g_environment.m_entries[g_environment.m_130];
        sv->negSun = -dir;
    }
    int idx = RawAt<signed char>(&g_raceState, 0x4C + view * 0x27E0 + 0x19BC);
    SetupBlobShadow();
    for (int i = 0; i < numRacers; i++) {
        char *r = (char *)g_raceState.racers[i];
        if (!r[0x18F8])
            continue;
        if (RawAt<int>(r, 0x1920) == 0) {
            if (((CPlayerFlow *)((char *)&g_game + 0x28980 + view * 0xC50))->CanContinue()) {
                ((CScoreShadowCaster *)(r + 0x10))->DrawShadow(&CVec4(RawAt<CVec4>(r, 0x520).v), RawAt<float>(r, 0x52C), krShadowPlaneOffset);
            }
        } else {
            ((CScoreShadowCaster *)(r + 0x10))->DrawShadow(&CVec4(RawAt<CVec4>(r, 0x520).v), RawAt<float>(r, 0x52C), krShadowPlaneOffset);
        }
    }
    char *tw = (char *)&g_trafficSystem;
    for (int i = 0; i < (unsigned char)tw[0x36350 + idx]; i++) {
        char *d = tw + 0x127D0 + (unsigned char)tw[0x35C24 + idx * 0xFE + i] * 0x180;
        if (d[0x174] & 4)
            continue;
        if (d[0x17A] & 2)
            continue;
        if (!d[0xCB])
            continue;
        char *model = RawAt<char *>(tw, 0x343F0 + (unsigned char)d[0x176] * 4);
        if (!model)
            continue;
        ((CScoreShadowCaster *)(d + 0x70))->DrawShadow((const CVec4 *)(d + 0x80), RawAt<float>(model, 0x18), krShadowPlaneOffset);
    }
    for (int i = 0; i < g_hudCarCount; i++) {
        char *c = (char *)g_hudCars[i];
        if (!c[0x13BB])
            continue;
        ((CScoreShadowCaster *)(c + 0x1360))->DrawShadow(&CVec4(RawAt<CVec4>(c, 0x1870).v), RawAt<float>(c, 0x187C), krShadowPlaneOffset);
    }
    SetAlphaBlendStages();
}


// FUNCTION: 0x0019a7c0 ?DrawShadow@CScoreShadowCaster@@QAEXPBUCVec4@@MM@Z
// (MATCH since esc673 with the esc672 source unchanged: the harness now links the real ShadowDrawSegments body;
// the 27 below was the old stand-in storing its pointer arguments. History: esc395 124 -> 64: `strength * 2` its own statement (the game multiplies twice, ours folded 2 * 10/3: 120), the segments in an inner block after the m2 statements (the LookAt temp shares their slots: frame 0xbc as the game, 87), the car's ground height read before k (68), MinF(age * 0.8f, 1.0f) operand order (game slot order), a.to before a.from (64); left: the game loads a.from into XMM1 before the m2.row[3] stores (a.from read above the row[3] lines: 73; a CVec4 `from` local: 150), b.to.z indexes with a copy of car in ESI (ours the other way round), fade pushed first; esc395 end. Older: frame 0xdc vs 0xbc: orig shares the LookAt result slot (esp+0x40) with the two segments and holds the 1.0 constant in XMM2 / the car pointer in EAX early; ours keeps the LookAt result in its own slot (esp+0xa0), loads 1.0 into XMM1, and copies the x/k arguments into temps before the pushes; operations and order otherwise as the original; tried: separate matrix m + rows copy, m2 = LookAt() directly, x as a single in-place variable, MinF chain; esc672 64 -> 27: `char *c = car` for the points and +0xBF8 with the member re-read twice in the wheel expression gives the game's `mov esi,eax` copy (33), a.to.y right after a.to (27). Left: the from load is not hoisted above the row-3 statements (XMM1 held across them) and the copy + index read sit after the b.from store instead of after the a.to store. Index + base as two early locals (`int i = car[0xD]; char *base = car;` after a.to) puts the copy where the game has it but rotates EAX/ECX/EDX in the scale/argument tail (37); with SetupScoreShadow's three-row copy + early __m128 from, from takes XMM0 and every other temporary XMM1 (39-51; row 3 is a 16-byte copy of pos here, not a constant); base unused 46; the member for all five reads 64, c for the index too 52, c for one of the two index reads 52, an index local 50-64, from before to 34-35, b.to.z before b.from 27-42, a.from in a by-value helper / struct copy 34-36)
// Draws the shadow of the car under the caster: a look-along matrix at the caster's position
// (lowered by `height`), the car's two tracked points scaled by 1 + 0.4 * age and faded by
// x = 1 - min(0.8 * age, 1), age = height - car+0x18. Note for readers of the disassembly: LookAt
// 0x11A720 leaves its hidden result pointer on the stack until the final add esp,0x14, so every esp
// offset after that call is 4 higher (mvp_loop48: the scale is age-based, a = x, b = k, verified by
// dumping the original's ShadowDrawSegments arguments: a = 1.0/0.99, b = 1.0, c = 0.06).
void CScoreShadowCaster::DrawShadow(const CVec4 *fwd, float height, float fade)
{
    float s2 = strength * 2.0f;
    float ground = RawAt<float>(car, 0x18);
    float k = MinF(1.0f, s2 * (10.0f / 3.0f));
    float age = height - ground;
    float x = MinF(age * 0.8f, 1.0f);
    x = 1.0f - x;
    if (x > 0.0f) {
        CMatrix m2;
        m2 = LookAt(*fwd, up);
        m2.row[3] = pos;
        m2.row[3].y -= height;
        {
        // esc672: the points and +0xBF8 go through a local copy of the car pointer, the wheel read
        // re-reads the member twice in one expression: the pair becomes a register copy of c
        // (`mov esi,eax`), as in the game (64 -> 27 with a.to.y right after a.to).
        char *c = car;
        CMoveSegment a;
        a.to = RawAt<CVec4>(c, 0xE90);
        a.to.y = 0.0f;
        a.from = RawAt<CVec4>(c, 0xE80);
        a.from.y = 0.0f;
        CMoveSegment b;
        b.to = a.to;
        b.from = a.from;
        b.to.z = RawAt<float>(car, RawAt<signed char>(car, 0xD) * 0x40 + 0xB38);
        b.from.z = RawAt<float>(c, 0xBF8);
        age = age * krShadowGrowth + 1.0f;        // the shadow grows with the height above the ground...
        a.to = a.to * age;
        a.from = a.from * age;
        b.to = b.to * age;
        b.from = b.from * age;
        ShadowDrawSegments(&a, &b, &m2, x, k, fade);   // ...and fades out (x) as it rises
        }
    }
}
