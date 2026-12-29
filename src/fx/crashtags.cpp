// The amounts of money that appear over the wrecks while the camera flies along them at the end of a crash event (CB3CrashScore): the
// last eight cars it has come to, drawn from far to near.
#include "core/inobject.h"
#include "fx/crashtags.h"
#include "game/b3game.h"
#include "gamemodes/gamemode.h"
#include "cg1/twod.h"
#include "core/conv.h"
#include <stdlib.h>
#include "app/racetask.h"
#include "fx/fxtypes.h"
#include "audio/soundmgr.h"
#include "gamemodes/onlinemodeglobals.h"
#include "game/eventrequest.h"
#include "game/racers.h"
#include "vehicle/snapshotbuffer.h"
#include "render/graphicsmgr.h"

// FUNCTION: 0x0017e100
void CB3CrashScore::Render()
{
    CONV_STACK_THIS();
    if (g_game.current->mode->IsAftermathPlaying() && !g_tagsHidden) {
        if (Draw()) {
            if (g_2dBatchCount > 0)
                Flush2D();
            HudEndBatch();
        }
    }
}

static __forceinline int CrashScoreFindCarIdx(const CB3CrashScore *state, int car)
{
    for (int i = 0; i < state->m_numCars; i++) {
        if (state->m_cars[i] == car)
            return i;
    }
    return -1;
}

// The most the tags of local player p can add up to: the crash damage of the player's final score (0x73B924, 0x73E104).
#define PoolCrashDamage(p) (g_raceState.racerPool[p].progress.finalScore.crashDamage)

// FUNCTION: 0x0017e150 ?CrashScoreAddWreck@@YAXPAVCB3CrashScore@@PAD@Z
// The camera has come to a wreck (FlowScanEntries in race/crashcamera.cpp; nothing is hit any more):
// puts it into the ring of recent cars and adds its worth to the totals (shared between the two players
// by their m_shares in the two-player crash game), up to each player's limit. The limits must stay locals.
void CrashScoreAddWreck(CB3CrashScore *state, char *car)
{
    if (!g_crashSceneActive)
        return;
    state->m_recentCars[state->m_recentHead] = (int)car;
    state->m_recentTimes[state->m_recentHead] = g_audioTime;
    state->m_recentHead = state->m_recentHead + 1;
    if (state->m_recentHead >= 8)
        state->m_recentHead = 0;
    int idx = CrashScoreFindCarIdx(state, (int)car);
    int worth = state->m_carValues[idx];
    if (g_session != 0 && g_session == &g_splitScreenStage) {
        float share0, share1;
        if (0.1f > state->m_shares[0][idx])
            share0 = 0.0f;
        else
            share0 = state->m_shares[0][idx] / (state->m_shares[1][idx] + state->m_shares[0][idx]);
        g_breakerTotals[0] += (int)((float)worth * share0);
        int cap0 = PoolCrashDamage(0);
        if (g_breakerTotals[0] > cap0)
            g_breakerTotals[0] = cap0;
        if (0.1f > state->m_shares[1][idx])
            share1 = 0.0f;
        else
            share1 = state->m_shares[1][idx] / (state->m_shares[1][idx] + state->m_shares[0][idx]);
        g_breakerTotals[1] += (int)((float)worth * share1);
        int cap1 = PoolCrashDamage(1);
        if (g_breakerTotals[1] > cap1)
            g_breakerTotals[1] = cap1;
    } else {
        int cap = PoolCrashDamage(0);
        g_breakerTotals[0] += worth;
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

// The HUD car drawn by DrawTag (same view as src/vehicle/cartags.cpp).
struct CHudCar
{
    void DrawTag(int idx, void *tags, int money, float age, bool centred);  // 0x0018EF10
};
#define g_tagText IN_OBJECT(g_world, 0x126b50, char (*)[])  // 0x00735550 (text/tag block handed to DrawTag)
struct CTagViewRaw { char pad[0x68]; CMatrix *m_matrix; };    // CViewCamera: its world matrix

// FUNCTION: 0x0017e2f0 ?Draw@CB3CrashScore@@QAE_NXZ
// Draws the amounts from 100 on, the farthest car first; true if there was one. Must stay: m_recentCars[k] read twice, and
// distance stored before car.
bool CB3CrashScore::Draw()
{
    CB3CrashScore *s = this;
    CTagEntry ents[0x42];               // one per tracked car (m_cars[0x42]); the game's frame is sized for 0x42
    float now = g_audioTime;
    CVec4 viewPos;
    viewPos = ((CTagViewRaw *)g_graphicsManager.m_currentView)->m_matrix->row[3];
    int n = 0;
    bool drew = false;
    for (int k = 0; k < 8; k++) {
        if (s->m_recentCars[k]) {
            SFxCar *car = (SFxCar *)s->m_recentCars[k];
            CVec4 carPos = car->m_matrix->row[3];
            CVec4 d;
            d.v = _mm_sub_ps(carPos.v, viewPos.v);
            int idx = CrashScoreFindCarIdx(s, (int)car);
            ents[n].distance = d.Length();
            ents[n].car = car;
            ents[n].value = s->m_carValues[idx];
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
                Set2DTextureFilter(0);
            }
            ((CHudCar *)ents[i].car)->DrawTag(ents[i].index, g_tagText, ents[i].value, ents[i].age, false);
        }
    }
    return drew;
}
