// Race results (provisional; config/tu_split.csv tu 491, 0x18E820-0x18EA50, .CRT$XCU segment
// 472; header blocks H1 H2 H3 H5 H4 H6 H7).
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
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "core/consts/oldnames.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "vehicle/raceresults.h"
#include "vehicle/netsnapshot.h"
#include <string.h>
#include <stdlib.h>

// The file's own constants, in the game's order (row 491 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krResultRow   = 200.0f;
const float krResultScale = 1.2f;
extern const CgsID kResultCarIds[7] = { 0x961647D181EB4000ui64, 0x961647D182AE9000ui64, 0x5B55839B95EE2E00ui64, 0x961647D181EE2E00ui64, 0x5C3791C1E2EE2E00ui64, 0xB8A15FE921EE2E00ui64, 0xB959BADE4FEE2E00ui64 };  // 0x003A4610 no reader known

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants491(float r) { return r * krResultRow + r * krResultScale; }

// FUNCTION: 0x0018e820
bool CRaceResults::Init()
{
    count = 0;
    localSlot = g_raceState.racerPool[0].progress.slot;
    for (int i = 0; i < 6; i++)
        enabled[i] = 1;
    modeValue = g_game.current->mode->Slot11();
    return true;
}

// qsort order: racers ahead first. 0x194200 is a member called on a (this=EDX, b=ECX): the
// member call sets up b first, as the game does; the __fastcall form loads a first.
// FUNCTION: 0x0018e860
int CompareRacers(const void *a, const void *b)
{
    return (*(CRacer *const *)a)->progress.IsAheadOf(&(*(CRacer *const *)b)->progress) ? -1 : 1;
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

struct SRaceNetView { char pad[0x1B8]; CB3GameMode *peer; };     // g_session+0x1B8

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
        CB3GameMode *gm = s ? s->peer : 0;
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
