// Racer score tags (provisional; config/tu_split.csv tu 481, 0x17E100-0x17E490, .CRT$XCU seg
// 462). AddHit (0x17E150) and Draw (0x17E2F0) are not decompiled yet.
#include "core/hconst.h"                // H1 H2 H3 H5 H4 (+ H6 H7 per seg 462)
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "fx/racertags.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "cg1/twod.h"
#include "core/conv.h"
#include <stdlib.h>
#include "app/racetask.h"
#include "fx/fxtypes.h"
#include "audio/soundmgr.h"
#include "gamemodes/modec.h"
#include "game/eventrequest.h"
#include "game/racers.h"
#include "vehicle/netsnapshot.h"

// FUNCTION: 0x0017e100
void CRacerTags::Render()
{
    CONV_STACK_THIS();
    if (g_race.current->mode->Slot63() && !g_tagsHidden) {
        if (Draw()) {
            if (g_2dBatchCount > 0)
                Flush2D();
            HudEndBatch();
        }
    }
}

static __forceinline int BreakerFindCarIdx(const C_vt_003B122C *state, int car)
{
    for (int i = 0; i < state->m_numCars; i++) {
        if (state->m_cars[i] == car)
            return i;
    }
    return -1;
}

// Crash Breaker cap of local player p: racerPool[p]+0x1754 (0x73B924, 0x73E104).
#define BreakerPoolCap(p) (*(int *)((char *)&g_raceState.racerPool[p] + 0x1754))

// FUNCTION: 0x0017e150 ?BreakerAddHit@@YAXPAVC_vt_003B122C@@PAD@Z (NONMATCHING only register roles/load order in the three clamp tails: the game loads g_breakerTotals before cvtsi2ss (total in ESI, cap in EDX); ours loads it after (total in EDX, cap in ESI); layout, branches and arithmetic otherwise agree; tried: caps hoisted vs re-read, if/else zero arm first, t0/t1 locals, += on the global, `x = cvt + g` reversed operands (41: total load moves before cvtsi2ss but roles stay swapped), `cap < total` compare, forceinline BreakerAddTo(p,n) helper (41); suspect: cap/total register roles from a different cap source such as a CRacer field accessor; best score 40)
void BreakerAddHit(C_vt_003B122C *state, char *car)
{
    if (!g_752D80)
        return;
    state->m_recentCars[state->m_recentHead] = (int)car;
    state->m_recentTimes[state->m_recentHead] = g_audioTime;
    state->m_recentHead = state->m_recentHead + 1;
    if (state->m_recentHead >= 8)
        state->m_recentHead = 0;
    int idx = BreakerFindCarIdx(state, (int)car);
    int id = state->m_ids[idx];
    if ((void *)g_session != 0 && (void *)g_session == (void *)&g_race.crashSetup2P) {
        float f0, f1;
        if (0.1f > state->m_times[0][idx])
            f0 = 0.0f;
        else
            f0 = state->m_times[0][idx] / (state->m_times[1][idx] + state->m_times[0][idx]);
        int t0 = g_breakerTotals[0];
        t0 += (int)((float)id * f0);
        g_breakerTotals[0] = t0;
        if (t0 > BreakerPoolCap(0))
            g_breakerTotals[0] = BreakerPoolCap(0);
        if (0.1f > state->m_times[1][idx])
            f1 = 0.0f;
        else
            f1 = state->m_times[1][idx] / (state->m_times[1][idx] + state->m_times[0][idx]);
        int t1 = g_breakerTotals[1];
        t1 += (int)((float)id * f1);
        g_breakerTotals[1] = t1;
        if (t1 > BreakerPoolCap(1))
            g_breakerTotals[1] = BreakerPoolCap(1);
    } else {
        g_breakerTotals[0] += id;
        if (g_breakerTotals[0] > BreakerPoolCap(0))
            g_breakerTotals[0] = BreakerPoolCap(0);
    }
}

// FUNCTION: 0x0017e2c0
int __cdecl CompareTagDistance(const void *a, const void *b)
{
    const CTagEntry *ta = (const CTagEntry *)a;
    const CTagEntry *tb = (const CTagEntry *)b;
    if (ta->distance < tb->distance)
        return -1;
    if (ta->distance > tb->distance)
        return 1;
    return 0;
}

// The HUD car drawn by DrawTag (same view as src/vehicle/vehicle_012.cpp).
struct CHudCar
{
    void DrawTag(int idx, void *tags, int money, float scale, bool flag);   // 0x0018EF10 (this=ESI, idx=EAX, ret 0x10)
};
extern char g_tagText[];                // 0x00735550 (text/tag block handed to DrawTag)
struct CTagViewRaw { char pad[0x68]; SFxCarVecs *m_pos; };    // CViewCamera: +0x68 -> object with a position at +0x30

// FUNCTION: 0x0017e2f0 ?Draw@CRacerTags@@QAE_NXZ (NONMATCHING frame 0x534 vs 0x564 and the ring walk is based on m_recentTimes (ECX=+0x488) instead of m_recentCars (+0x468), entry stores shifted by one field in the induction pointer; qsort stand-in is not opaque enough (harness: needs a nogl stand-in); tried: viewPos copy-construct vs assign, CTagEntry.age int->float)
bool CRacerTags::Draw()
{
    C_vt_003B122C *s = (C_vt_003B122C *)this;
    float now = g_audioTime;
    CVec4 viewPos;
    viewPos = ((CTagViewRaw *)g_currentView)->m_pos->v30;
    CTagEntry ents[64];
    int n = 0;
    bool drew = false;
    for (int k = 0; k < 8; k++) {
        SFxCar *car = (SFxCar *)s->m_recentCars[k];
        if (car) {
            CVec4 carPos = car->m_vecs->v30;
            CVec4 d;
            d.v = _mm_sub_ps(carPos.v, viewPos.v);
            int idx = BreakerFindCarIdx(s, (int)car);
            float dist = d.Length();
            ents[n].car = car;
            ents[n].distance = dist;
            ents[n].value = s->m_ids[idx];
            ents[n].index = k;
            ents[n].age = now - s->m_recentTimes[k];
            n++;
        }
    }
    qsort(ents, n, sizeof(CTagEntry), CompareTagDistance);
    for (int i = n - 1; i >= 0; i--) {
        if (ents[i].value >= 100) {
            if (!drew) {
                drew = true;
                HudBeginBatch();
                Set2DMode(0);
                Set2DStateB(0);
            }
            ((CHudCar *)ents[i].car)->DrawTag(ents[i].index, g_tagText, ents[i].value, ents[i].age, false);
        }
    }
    return drew;
}
