// The recording of what the local player did with the controls (g_snapshot at 0x0064B288): one packet of CCarControls for each
// frame of a race or a crash, behind a header that says which race it is. A replay feeds the packets back into the game
// (CCarControls::Receive reads them either way). In the online game where crashes are played in turns, the recording of
// a turn is also sent to the other consoles, which replay it (src/gamemodes/onlinemode.cpp).
#ifndef VEHICLE_SNAPSHOTBUFFER_H
#define VEHICLE_SNAPSHOTBUFFER_H

#include "core/inobject.h"
#include "game/racers.h"
#include "app/stagebase.h"              // g_session, the stage that runs
#include "game/gamemodes.h"             // the values of g_gameMode and g_gameSubMode

enum { SNAP_MAX_RACERS = kMaxRacers };

struct CSnapRacer                       // 8 bytes per racer at header+0x28
{
    int carIdLow;                              // racer+0x1970 the car's id, low half
    int carIdHigh;                              // racer+0x1974 high half
};

enum { SNAPSTATE_FILLED = 1 };          // CSnapHeader::state: FillHeader has filled the header in

// Says which race the packets belong to: kind, track, and how many racers of each sort.
struct CSnapHeader                      // 0x60 bytes, sent as-is
{
    int        type;                    // +0x00 the kind of race, by FillHeader's own numbers; no reader found
    int        state;                   // +0x04 SNAPSTATE_FILLED; Prepare refuses any other value
    int        packetsWritten;                     // +0x08 how many packets there are
    int        numLocal;                // +0x0C
    int        numAIDrivers;               // +0x10 computer drivers (CRaceState::numAIDrivers)
    unsigned   size;                    // +0x14 payload bytes
    int        trackLo, trackHi;                // +0x18
    __int64    sessionId;               // +0x20 the event of the stage's set-up (g_session->setup.event)
    CSnapRacer racers[SNAP_MAX_RACERS]; // +0x28
    char       colours[SNAP_MAX_RACERS]; // +0x58 the colour of each racer's car
    char       pad5E[2];
};

// The recording being made or played back. The members from m_error to m_align are a CMemStream (cg1/memstream.h), and the code that
// reads and writes packets casts &m_error to one.
struct CSnapshotBuffer
{
    CSnapHeader hdr;                    // +0x00
    int         m_error;                // +0x60 the first of the CMemStream
    unsigned    base;                   // +0x64 m_base: the first packet
    unsigned    cur;                    // +0x68 m_cur: where the next packet is read or written
    unsigned    highWater;              // +0x6C m_high: the end of the packets
    int         m_size, m_align;        // +0x70, +0x74
    void       *data;                   // +0x78
    int         packetsRead, packetsWritten;               // +0x7C
    bool        replaying;                    // +0x84 playing back; clear: every packet is replaced by the player's controls

    bool FillHeader();                  // 0x190110, this in EAX
    bool Prepare();                     // 0x190220, this in ESI: gets the memory for the packets, once (src/score/score.cpp)
};

#ifndef OWN_g_snapshot
#define g_snapshot IN_OBJECT(g_world, 0x3c888, CSnapshotBuffer *)  // 0x0064B288
#else
extern CSnapshotBuffer g_snapshot;  // 0x0064B288
#endif

// --- Other modules' state read by FillHeader -----------------
// The race state (counts at 0x73A1C0/4, racers) is include/game/racers.h.
#define g_gameMode IN_OBJECT(g_eventRequest, 0x4, int *)  // 0x00463AF4 GAMEMODE_
#define g_gameSubMode IN_OBJECT(g_eventRequest, 0x8, int *)  // 0x00463AF8 SINGLE_

#endif
