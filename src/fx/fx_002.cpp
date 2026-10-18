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
    if (g_game.current->mode->Slot63() && !g_tagsHidden) {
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

// FUNCTION: 0x0017e150 ?BreakerAddHit@@YAXPAVC_vt_003B122C@@PAD@Z
// esc150: matched by reading each cap into a local once (`g += n; int cap = ...; if (g > cap) g = cap;`);
// the cap re-read in the condition and the store swapped the total/cap registers.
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
    if ((void *)g_session != 0 && (void *)g_session == (void *)&g_game.crashSetup2P) {
        float f0, f1;
        if (0.1f > state->m_times[0][idx])
            f0 = 0.0f;
        else
            f0 = state->m_times[0][idx] / (state->m_times[1][idx] + state->m_times[0][idx]);
        g_breakerTotals[0] += (int)((float)id * f0);
        int cap0 = BreakerPoolCap(0);
        if (g_breakerTotals[0] > cap0)
            g_breakerTotals[0] = cap0;
        if (0.1f > state->m_times[1][idx])
            f1 = 0.0f;
        else
            f1 = state->m_times[1][idx] / (state->m_times[1][idx] + state->m_times[0][idx]);
        g_breakerTotals[1] += (int)((float)id * f1);
        int cap1 = BreakerPoolCap(1);
        if (g_breakerTotals[1] > cap1)
            g_breakerTotals[1] = cap1;
    } else {
        int cap = BreakerPoolCap(0);
        g_breakerTotals[0] += id;
        if (g_breakerTotals[0] > cap)
            g_breakerTotals[0] = cap;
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

// FUNCTION: 0x0017e2f0 ?Draw@CRacerTags@@QAE_NXZ (NONMATCHING frame 0x534 vs 0x564 (game has 3 more CVec4 slots); ring walk now keyed on the m_recentCars pointer (cp++, age = ((float*)cp)[8]) which fixed the induction pointer; tried: viewPos copy-construct vs assign, CTagEntry.age int->float, index-form times pointer (worse 83), direct _mm_sub on car pos (206), age-before-carPos (126), distance inline (78), ents declared first (78); suspect: a missing block-scope CVec4 temp in the game's car branch; best score 78)
bool CRacerTags::Draw()
{
    C_vt_003B122C *s = (C_vt_003B122C *)this;
    CTagEntry ents[64];
    float now = g_audioTime;
    CVec4 viewPos;
    viewPos = ((CTagViewRaw *)g_currentView)->m_pos->v30;
    int n = 0;
    bool drew = false;
    int *cp = s->m_recentCars;
    for (int k = 0; k < 8; k++, cp++) {
        SFxCar *car = (SFxCar *)*cp;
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
            ents[n].age = now - ((float *)cp)[8];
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
