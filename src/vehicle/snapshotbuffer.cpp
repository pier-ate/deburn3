// Fills the header of the recording of a race (0x190110): the kind of race, its track and the racers in it.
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
#include "vehicle/snapshotbuffer.h"

// Not read by anything, but g_gameMode must have its address taken, or FillHeader reads it too early.
__declspec(selectany) void *volatile g_linkEscapeSnapshot[] = { &g_gameMode };

// FUNCTION: 0x00190110
// Called for g_snapshot only, when an online crash turn is over and its recording is about to be sent (onlineturncrash.cpp,
// onlinemode.cpp). Returns false when the racer counts don't add up.
bool CSnapshotBuffer::FillHeader()
{
    hdr.packetsWritten = packetsWritten;
    hdr.state = SNAPSTATE_FILLED;
    hdr.numLocal = g_raceState.numLocal;
    hdr.numAIDrivers = g_raceState.numAIDrivers;
    hdr.trackLo = g_raceState.trackIdLo;
    hdr.trackHi = g_raceState.trackIdHi;
    hdr.sessionId = g_session->setup.event;

    // Must be a switch with case 1 written out.
    bool online;
    switch (g_gameMode) {
    case GAMEMODE_SINGLE_EVENT:
        online = false;
        break;
    case GAMEMODE_ONLINE:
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
        case SINGLE_RACE: hdr.type = 0; break;
        case SINGLE_BURNING_LAP: hdr.type = 4; break;
        case SINGLE_ROAD_RAGE: hdr.type = 3; break;
        case SINGLE_CRASH: hdr.type = 6; break;
        }
    }

    hdr.size = highWater - base;
    if (hdr.numLocal + hdr.numAIDrivers != g_raceState.numRacers)
        return false;

    for (int i = 0; i < SNAP_MAX_RACERS; i++) {
        CSnapRacer &out = hdr.racers[i];
        if (i < g_raceState.numRacers) {
            CRacer *r = g_raceState.racers[i];
            out.carIdLow = r->progress.carIdLow;
            out.carIdHigh = r->progress.carIdHigh;
            hdr.colours[i] = r->colour;
        } else {
            out.carIdLow = 0;
            out.carIdHigh = 0;
            hdr.colours[i] = 0;
        }
    }
    return true;
}
