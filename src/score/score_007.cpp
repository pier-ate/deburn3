// Score light/shadow view (config/tu_split.csv score_007, 0x19A3E0-0x19A9E0; partial: only
// 0x19A3E0 so far). See include/score/scoreshadow.h.
#include "score/scoreshadow.h"
#include "game/racers.h"
#include "render/graphicsmgr.h"
#include "world/environment.h"
#include "core/maths.h"
#include "core/conv.h"
#include "game/raceobj.h"
#include "race/playerflow.h"
#include "world/trafficnet.h"

class CWorldStream;
extern CWorldStream g_worldStreams[];   // 0x007397C8 (world/worldstream.h; stride 0x1CC)
struct CHudCar;
extern int      g_hudCarCount;          // 0x00731F9C (vehicle_012.cpp)
extern CHudCar *g_hudCars[];            // 0x00731E90 (vehicle_012.cpp)

template <class T> static inline T &RawAt(void *base, int off) { return *(T *)((char *)base + off); }

struct CLightBlock { unsigned int v[4]; };

// FUNCTION: 0x0019a3e0 (NONMATCHING: the original loads the car pointer (racer+0x50) and a.from (+0xE80) before the row3 constant, keeps the car in EDI and holds a.from in XMM1 across the block; ours loads them after the row3 stores, car in EAX, a.from in XMM0 (sub esp 0xf8 vs 0xb8); tried: dir/a/b scope blocks (dir+a/b blocks = best), b.z store before b.from, a.to before a.from, car reloaded per access (49), car at top (58), a.from hoisted before row3 (80), a.from first in block (29); suspect: the car-pointer load placement/register (EDI home) and the racer local's lifetime; best score 25; esc586 25 -> 17: a block ending m's scope before SetAlphaBlendStages hoists the car load above the row-3 stores (block around the whole body incl. racer 25, without the inner a/b block 54); left: the game also hoists a.from into XMM1 above the row-2 store and moves the car to EDI before the lane load; typed car struct, const char *, a seg pointer, a named copy of a.from: no change; esc671 (17 holds; none better): the game's `mov edi,eax` is a second copy of the car used only for the +0xD index and the +0xB38 read (a.from/a.to/+0xBF8 go through EAX). Tried on the esc586 form: a second `char *car2 = racer+0x50` for the index (27, CSE'd without a copy), the index read through an inline helper / an inline member / a helper building both segments (17 each, identical code), racer reassigned to the car (17), a `wheel = car + idx * 0x40` local (17), racer+0x50 re-read for: to/from/bf8 (19), from only (19), index only (30), bf8 only (23), the inner or outer index term only (27 / 17), everything with no local (41), a CMoveSegment struct copy of car+0xE80 (24), `__m128 from` read before the row-3 stores + an index local (27))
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
    ShadowBeginState();

    {
        // esc586: m's scope ends before SetAlphaBlendStages (25 -> 17: the car pointer is loaded before the
        // row-3 stores, as in the game; the same statements without this block score 25).
        CMatrix m;
        {
            CVec4 dir2;
            dir2.x = 0.0f;
            dir2.y = 1.0f;
            dir2.z = 0.0f;
            m = LookAt(dir2, RawAt<CVec4>(racer, 0x30));
        }
        m.row[3].v = _mm_setzero_ps();
        m.row[3].y = 0.005f;

        char *car = RawAt<char *>(racer, 0x50);
        {
            CMoveSegment a;
            a.to = RawAt<CVec4>(car, 0xE90);
            a.to.y = 0.0f;
            a.from = RawAt<CVec4>(car, 0xE80);
            a.from.y = 0.0f;
            CMoveSegment b;
            b.to = a.to;
            b.from = a.from;
            b.to.z = RawAt<float>(car, RawAt<signed char>(car, 0xD) * 0x40 + 0xB38);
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
    ShadowBeginState();
    for (int i = 0; i < numRacers; i++) {
        char *r = (char *)g_raceState.racers[i];
        if (!r[0x18F8])
            continue;
        if (RawAt<int>(r, 0x1920) == 0) {
            if (((CPlayerFlow *)((char *)&g_game + 0x28980 + view * 0xC50))->CanContinue()) {
                ((CScoreShadowCaster *)(r + 0x10))->DrawShadow(&CVec4(RawAt<CVec4>(r, 0x520).v), RawAt<float>(r, 0x52C), 0.06f);
            }
        } else {
            ((CScoreShadowCaster *)(r + 0x10))->DrawShadow(&CVec4(RawAt<CVec4>(r, 0x520).v), RawAt<float>(r, 0x52C), 0.06f);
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
        ((CScoreShadowCaster *)(d + 0x70))->DrawShadow((const CVec4 *)(d + 0x80), RawAt<float>(model, 0x18), 0.06f);
    }
    for (int i = 0; i < g_hudCarCount; i++) {
        char *c = (char *)g_hudCars[i];
        if (!c[0x13BB])
            continue;
        ((CScoreShadowCaster *)(c + 0x1360))->DrawShadow(&CVec4(RawAt<CVec4>(c, 0x1870).v), RawAt<float>(c, 0x187C), 0.06f);
    }
    SetAlphaBlendStages();
}


// FUNCTION: 0x0019a7c0 ?DrawShadow@CScoreShadowCaster@@QAEXPBUCVec4@@MM@Z (NONMATCHING esc395 124 -> 64: `strength * 2` its own statement (the game multiplies twice, ours folded 2 * 10/3: 120), the segments in an inner block after the m2 statements (the LookAt temp shares their slots: frame 0xbc as the game, 87), the car's ground height read before k (68), MinF(age * 0.8f, 1.0f) operand order (game slot order), a.to before a.from (64); left: the game loads a.from into XMM1 before the m2.row[3] stores (a.from read above the row[3] lines: 73; a CVec4 `from` local: 150), b.to.z indexes with a copy of car in ESI (ours the other way round), fade pushed first; esc395 end. Older: frame 0xdc vs 0xbc: orig shares the LookAt result slot (esp+0x40) with the two segments and holds the 1.0 constant in XMM2 / the car pointer in EAX early; ours keeps the LookAt result in its own slot (esp+0xa0), loads 1.0 into XMM1, and copies the x/k arguments into temps before the pushes; operations and order otherwise as the original; tried: separate matrix m + rows copy, m2 = LookAt() directly, x as a single in-place variable, MinF chain)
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
        CMoveSegment a;
        a.to = RawAt<CVec4>(car, 0xE90);
        a.from = RawAt<CVec4>(car, 0xE80);
        a.to.y = 0.0f;
        a.from.y = 0.0f;
        CMoveSegment b;
        b.to = a.to;
        b.from = a.from;
        b.to.z = RawAt<float>(car, RawAt<signed char>(car, 0xD) * 0x40 + 0xB38);
        b.from.z = RawAt<float>(car, 0xBF8);
        age = age * 0.4f + 1.0f;        // the shadow grows with the height above the ground...
        a.to = a.to * age;
        a.from = a.from * age;
        b.to = b.to * age;
        b.from = b.from * age;
        ShadowDrawSegments(&a, &b, &m2, x, k, fade);   // ...and fades out (x) as it rises
        }
    }
}
