// The race snapshot of an online game: a header and the packed state of every racer, exchanged by the consoles
// (g_snapshot at 0x0064B288; src/vehicle/netsnapshot.cpp).
#ifndef VEHICLE_NETSNAPSHOT_H
#define VEHICLE_NETSNAPSHOT_H

#include "core/inobject.h"
#include "game/racers.h"
#include "gamemodes/stagelogic.h"       // CB3StageLogic, the class of g_session->m_mode

enum { SNAP_MAX_RACERS = kMaxRacers };

struct CSnapRacer                       // 8 bytes per racer at header+0x28
{
    int a;                              // racer+0x1970
    int b;                              // racer+0x1974
};

struct CSnapHeader                      // 0x60 bytes, sent as-is
{
    int        type;                    // +0x00 session type (0, 3, 4, 6, 7)
    int        state;                   // +0x04
    int        f08;                     // +0x08
    int        numLocal;                // +0x0C
    int        numAIDrivers;               // +0x10 computer drivers (CRaceState::numAIDrivers)
    unsigned   size;                    // +0x14 payload bytes
    int        trackLo, trackHi;                // +0x18
    __int64    sessionId;               // +0x20
    CSnapRacer racers[SNAP_MAX_RACERS]; // +0x28
    char       racerFlag[SNAP_MAX_RACERS]; // +0x58
    char       pad5E[2];
};

// The snapshot being built or read.
struct CSnapshotBuffer
{
    CSnapHeader hdr;                    // +0x00
    int         f60;
    unsigned    base;                   // +0x64
    unsigned    end;                    // +0x68
    unsigned    highWater;              // +0x6C
    int         f70, f74;
    void       *data;                   // +0x78
    int         packetsRead, packetsWritten;               // +0x7C (packetsRead: packets read, packetsWritten: packets written)
    bool        replaying;                    // +0x84 set: replay mode, read packets aren't re-written

    bool FillHeader();                  // 0x190110, this in EAX
    bool Prepare();                     // 0x190220, this in ESI
};

#ifndef OWN_g_snapshot
#define g_snapshot IN_OBJECT(g_world, 0x3c888, CSnapshotBuffer *)  // 0x0064B288
#else
extern CSnapshotBuffer g_snapshot;  // 0x0064B288
#endif

// --- Other modules' state read by FillHeader -----------------
// The race state (counts at 0x73A1C0/4, racers) is include/game/racers.h.
struct CSnapSession                     // the running stage (CB3Stage, game/eventrequest.h)
{
    char    pad00[0x70];
    __int64 id;                         // +0x70
    char    pad78[0xA8 - 0x78];
    int     m_numPlayerCars;            // +0xA8 cars of local players (SRaceSetupData::numA)
    char    padAC[0x1B8 - 0xAC];
    class CB3StageLogic *m_mode;        // +0x1B8 the mode's rules object
    struct CTask *m_owner;              // +0x1BC the owning task, the series for one (CStageBase::owner)
};
#define g_session IN_OBJECT(g_game, 0x2e1d0, CSnapSession **)  // 0x004D5370

#define g_gameMode IN_OBJECT(g_eventRequest, 0x4, int *)  // 0x00463AF4 (1, 3, ...)
#define g_gameSubMode IN_OBJECT(g_eventRequest, 0x8, int *)  // 0x00463AF8 (0..3)

#endif
