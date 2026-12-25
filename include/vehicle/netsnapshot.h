// Network race snapshot buffer (provisional), global g_snapshot at 0x0064B288.
// Prepare (0x190220, this=ESI) was matched in research/phase1/harness/flags/flags_memcpy.cpp;
// FillHeader (0x190110) is in src/vehicle/vehicle_014.cpp. Both callers (0x2AD63, 0x2B9A5) pass
// this=EAX and ignore the result.
#ifndef VEHICLE_NETSNAPSHOT_H
#define VEHICLE_NETSNAPSHOT_H

#include "core/inobject.h"
#include "game/racers.h"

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
    int        numRemote;               // +0x10
    unsigned   size;                    // +0x14 payload bytes
    int        f18, f1c;                // +0x18
    __int64    sessionId;               // +0x20
    CSnapRacer racers[SNAP_MAX_RACERS]; // +0x28
    char       racerFlag[SNAP_MAX_RACERS]; // +0x58
    char       pad5E[2];
};

struct CSnapshotBuffer
{
    CSnapHeader hdr;                    // +0x00
    int         f60;
    unsigned    base;                   // +0x64
    unsigned    end;                    // +0x68
    unsigned    highWater;              // +0x6C
    int         f70, f74;
    void       *data;                   // +0x78
    int         f7c, f80;               // +0x7C (f7c: packets read, f80: packets written)
    bool        f84;                    // +0x84 set: replay mode, read packets aren't re-written

    bool FillHeader();                  // 0x190110, this in EAX
    bool Prepare();                     // 0x190220, this in ESI (flags_memcpy case)
};

#ifndef OWN_g_snapshot
#define g_snapshot IN_OBJECT(g_world, 0x3c888, CSnapshotBuffer *)  // 0x0064B288
#else
extern CSnapshotBuffer g_snapshot;  // 0x0064B288 (config/inobject_keep.txt)
#endif

// --- Other modules' state read by FillHeader -----------------
// The race state (counts at 0x73A1C0/4, racers) is include/game/racers.h.
struct CSnapSession { char pad[0x70]; __int64 id; };
#define g_session IN_OBJECT(g_game, 0x2e1d0, CSnapSession **)  // 0x004D5370

#define g_gameMode IN_OBJECT(g_eventRequest, 0x4, int *)  // 0x00463AF4 (1, 3, ...)
#define g_gameSubMode IN_OBJECT(g_eventRequest, 0x8, int *)  // 0x00463AF8 (0..3)

#endif
