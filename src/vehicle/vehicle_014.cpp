// Network snapshot header (provisional; config/tu_split.csv tu 494, 0x190110-0x190220).
// The TU split puts 0x190110 alone; CSnapshotBuffer::Prepare (0x190220) follows it directly.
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
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "vehicle/netsnapshot.h"

// Link-only (RULES p572): the game reloads g_gameMode after the header stores and never takes its address; the harness
// escapes it, in the final link LTCG would hoist the load. /OPT:REF drops the array.
__declspec(selectany) void *volatile g_linkEscapeSnapshot[] = { &g_gameMode };

// FUNCTION: 0x00190110
// this in EAX (always &g_snapshot); returns false when the racer counts don't add up.
bool CSnapshotBuffer::FillHeader()
{
    hdr.f08 = f80;
    hdr.state = 1;
    hdr.numLocal = g_raceState.numLocal;
    hdr.numRemote = g_raceState.numRemote;
    hdr.f18 = g_raceState.f0c;
    hdr.f1c = g_raceState.f10;
    hdr.sessionId = g_session->id;

    // A switch that sets a flag, with case 1 written out: its label survives lowering and gives the
    // game's `dec ecx; je; sub ecx,2; jne` dispatch. Folding it into `if (g_gameMode == 3)` (or
    // `case 1: default:`) drops the case-1 test.
    bool online;
    switch (g_gameMode) {
    case 1:
        online = false;
        break;
    case 3:
        online = true;
        break;
    default:
        online = false;
        break;
    }
    if (online) {
        hdr.type = 7;
    } else {
        switch (g_gameSubMode) {
        case 0: hdr.type = 0; break;
        case 1: hdr.type = 4; break;
        case 2: hdr.type = 3; break;
        case 3: hdr.type = 6; break;
        }
    }

    hdr.size = highWater - base;
    if (hdr.numLocal + hdr.numRemote != g_raceState.numRacers)
        return false;

    for (int i = 0; i < SNAP_MAX_RACERS; i++) {
        CSnapRacer &out = hdr.racers[i];
        if (i < g_raceState.numRacers) {
            CRacer *r = g_raceState.racers[i];
            out.a = r->progress.snapA;
            out.b = r->progress.snapB;
            hdr.racerFlag[i] = r->snapFlag;
        } else {
            out.a = 0;
            out.b = 0;
            hdr.racerFlag[i] = 0;
        }
    }
    return true;
}
