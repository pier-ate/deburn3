// The order of the racers in a race (0x18E820-0x18EA50).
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
#include "game/b3game.h"
#include "gamemodes/gamemode.h"
#include "vehicle/raceposition.h"
#include "vehicle/snapshotbuffer.h"
#include <string.h>
#include <stdlib.h>

// The file's own constants, in the original's order.
const float krResultRow   = 200.0f;
const float krResultScale = 1.2f;
extern const CgsID kResultCarIds[7] = { 0x961647D181EB4000ui64, 0x961647D182AE9000ui64, 0x5B55839B95EE2E00ui64, 0x961647D181EE2E00ui64, 0x5C3791C1E2EE2E00ui64, 0xB8A15FE921EE2E00ui64, 0xB959BADE4FEE2E00ui64 };  // 0x003A4610 no reader known

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants491(float r) { return r * krResultRow + r * krResultScale; }

// FUNCTION: 0x0018e820
bool CB3RacePosition::Prepare()
{
    count = 0;
    localSlot = g_raceState.racerPool[0].progress.slot;
    for (int i = 0; i < 6; i++)
        enabled[i] = 1;
    positionType = g_game.current->mode->GetRacePositionType();
    return true;
}

// qsort order: racers ahead first. IsAheadOf (0x194200) must be called as a member of a.
// FUNCTION: 0x0018e860
int CompareRacers(const void *a, const void *b)
{
    return (*(CRacer *const *)a)->progress.IsAheadOf(&(*(CRacer *const *)b)->progress) ? -1 : 1;
}

// FUNCTION: 0x0018e890 UpdateRacePosition
// Called every frame; works out the order again every 30th call: `rank` by IsAheadOf, and in a Road Rage also
// `takedownRank`: those who take part first, then most takedowns, fewest crashes, highest slot. localSlot becomes the best
// placed local player, but not one who is last.
void __stdcall UpdateRacePosition(CB3RacePosition *r)
{
    if (r->count == 0)
    {
        union { CRacer *p[kMaxRacers]; int rank[kMaxRacers]; } buf;
        int n = g_raceState.numRacers;
        if (n > 0)
            memcpy(buf.p, g_raceState.racers, n * sizeof(CRacer *));
        qsort(buf.p, n, sizeof(CRacer *), CompareRacers);
        for (int i = 0; i < n; i++)
            buf.p[i]->progress.rank = (short)(i + 1);
        CStageBase *s = g_session;
        CB3StageLogic *mode = s ? s->mode : 0;
        if (s && mode && mode->IsRoadRage())
        {
            for (int i = 0; i < n; i++)
            {
                // Its place is one more than the number of racers that are ahead of it.
                CRacer *racer = g_raceState.racers[i];
                int rank = 1;
                for (int j = 0; j < n; j++)
                {
                    CRacer *other = g_raceState.racers[j];
                    if (other == racer)
                        continue;
                    CRacer *self = racer->progress.racer;
                    CRacer *otherSelf = other->progress.racer;
                    if (otherSelf->progress.active == self->progress.active)
                    {
                        int count = racer->progress.takedowns, otherCount = other->progress.takedowns;
                        if (otherCount > count)
                            goto ahead;
                        if (otherCount < count)
                            continue;
                        count = racer->progress.crashes; otherCount = other->progress.crashes;
                        if (otherCount < count)
                            goto ahead;
                        if (otherCount > count)
                            continue;
                        if (otherSelf->progress.slot > self->progress.slot)
                            goto ahead;
                        continue;
                    }
                    if (!otherSelf->progress.active)
                        continue;
                ahead:
                    rank++;
                }
                buf.rank[i] = rank;
            }
            for (int i = 0; i < n; i++)
            {
                CRacer *c = g_raceState.racers[i];
                c->progress.takedownRank = buf.rank[i];
            }
        }
        int best = g_raceState.numRacers;
        for (int i = 0; i < g_raceState.numRacers; i++)
        {
            CRacer *c = g_raceState.racers[i];
            if (c->progress.kind == RACERKIND_PLAYER && c->progress.rank < best)
            {
                r->localSlot = i;
                best = c->progress.rank;
            }
        }
    }
    if (++r->count >= 30)
        r->count = 0;
}
