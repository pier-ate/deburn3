// Race results (provisional; config/tu_split.csv tu 491, 0x18E820-0x18EA50, .CRT$XCU segment
// 472; header blocks H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "vehicle/raceresults.h"
#include "vehicle/netsnapshot.h"
#include <string.h>
#include <stdlib.h>

// FUNCTION: 0x0018e820
bool CRaceResults::Init()
{
    count = 0;
    localSlot = g_raceState.racerPool[0].progress.slot;
    for (int i = 0; i < 6; i++)
        enabled[i] = 1;
    modeValue = g_race.current->mode->Slot11();
    return true;
}

// FUNCTION: 0x0018e860  (NONMATCHING: the game loads the second element first; register roles match; tried (esc80): an inline CompareProgress(a, b) helper calling Ahead(b, a): same)
// qsort order: racers ahead first.
int CompareRacers(const void *a, const void *b)
{
    CRacer *const *pb = (CRacer *const *)b;
    CRacer *const *pa = (CRacer *const *)a;
    return RaceProgressAhead(&(*pb)->progress, &(*pa)->progress) ? -1 : 1;
}

// Raw views of the racer fields used by the placement update (placeholder names).
struct SRacerRankView
{
    char  pad00[0x10D0];
    short rank;                         // +0x10D0
    char  pad10D2[2];
    int   rank2;                        // +0x10D4
    char  pad10D8[0x1138 - 0x10D8];
    int   keyA;                         // +0x1138 (larger is ahead)
    char  pad113C[0x116C - 0x113C];
    int   keyB;                         // +0x116C (smaller is ahead)
    char  pad1170[0x1198 - 0x1170];
    struct SRacerRankView *link;        // +0x1198
    char  pad119C[0x1920 - 0x119C];
    int   kind;                         // +0x1920
    char  pad1924[0x19A8 - 0x1924];
    unsigned char flagA;                // +0x19A8
    char  pad19A9[0x19BC - 0x19A9];
    char  slot;                         // +0x19BC
};

struct SRaceNetView { char pad[0x1B8]; CGameMode *peer; };     // g_session+0x1B8

// Whether racer `b` places ahead of racer `a` in the network ranking.
static inline bool RankAhead(const SRacerRankView *b, const SRacerRankView *a)
{
    const SRacerRankView *bl = b->link;
    const SRacerRankView *al = a->link;
    if (bl->flagA != al->flagA)
        return bl->flagA != 0;
    if (b->keyA > a->keyA)
        return true;
    if (b->keyA < a->keyA)
        return false;
    if (b->keyB < a->keyB)
        return true;
    if (b->keyB > a->keyB)
        return false;
    return bl->slot > al->slot;
}


// FUNCTION: 0x0018e890 UpdateRaceResults
// Called every frame with the results block; recomputes the ordering every 30th call.
void __stdcall UpdateRaceResults(CRaceResults *r)
{
    if (r->count == 0)
    {
        union { SRacerRankView *p[kMaxRacers]; int rank[kMaxRacers]; } buf;
        int n = g_raceState.numRacers;
        if (n > 0)
            memcpy(buf.p, g_raceState.racers, n * sizeof(CRacer *));
        qsort(buf.p, n, sizeof(CRacer *), CompareRacers);
        for (int i = 0; i < n; i++)
            buf.p[i]->rank = (short)(i + 1);
        SRaceNetView *s = (SRaceNetView *)g_session;
        CGameMode *gm = s ? s->peer : 0;
        if (s && gm && gm->Slot44())
        {
            for (int i = 0; i < n; i++)
            {
                SRacerRankView *a = (SRacerRankView *)g_raceState.racers[i];
                int rk = 1;
                for (int j = 0; j < n; j++)
                {
                    SRacerRankView *b = (SRacerRankView *)g_raceState.racers[j];
                    if (b == a)
                        continue;
                    SRacerRankView *al = a->link;
                    SRacerRankView *bl = b->link;
                    if (bl->flagA == al->flagA)
                    {
                        int ka = a->keyA, kb = b->keyA;
                        if (kb > ka)
                            goto ahead;
                        if (kb < ka)
                            continue;
                        ka = a->keyB; kb = b->keyB;
                        if (kb < ka)
                            goto ahead;
                        if (kb > ka)
                            continue;
                        if (bl->slot > al->slot)
                            goto ahead;
                        continue;
                    }
                    if (!bl->flagA)
                        continue;
                ahead:
                    rk++;
                }
                buf.rank[i] = rk;
            }
            for (int i = 0; i < n; i++)
            {
                SRacerRankView *c = (SRacerRankView *)g_raceState.racers[i];
                c->rank2 = buf.rank[i];
            }
        }
        int best = g_raceState.numRacers;
        for (int i = 0; i < g_raceState.numRacers; i++)
        {
            SRacerRankView *c = (SRacerRankView *)g_raceState.racers[i];
            if (c->kind == 0 && c->rank < best)
            {
                r->localSlot = i;
                best = c->rank;
            }
        }
    }
    if (++r->count >= 30)
        r->count = 0;
}
