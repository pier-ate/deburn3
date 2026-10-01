// Network race snapshot buffer (provisional), global g_snapshot at 0x0064B288.
// Prepare (0x190220, this=ESI) was matched in research/phase1/harness/flags/flags_memcpy.cpp;
// FillHeader (0x190110) is in src/vehicle/vehicle_014.cpp. Both callers (0x2AD63, 0x2B9A5) pass
// this=EAX and ignore the result.
#ifndef VEHICLE_NETSNAPSHOT_H
#define VEHICLE_NETSNAPSHOT_H

enum { SNAP_MAX_RACERS = 6 };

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
    int         f7c, f80;               // +0x7C

    bool FillHeader();                  // 0x190110, this in EAX
};

extern CSnapshotBuffer g_snapshot;      // 0x0064B288

// --- Other modules' state read by FillHeader (TODO(merge): owners' headers) -----------------
// Race state at 0x0073A184 (include/hud/racestate.h has the HUD's view as CRaceState; its
// racers[10] is really racers[6] followed by the two counts below).
struct CSnapRaceRacer
{
    char pad000[0x69];
    char flag;                          // +0x69
    char pad06A[0x1970 - 0x6A];
    int  snapA;                         // +0x1970
    int  snapB;                         // +0x1974
};

struct CSnapRaceState                   // view of 0x0073A184
{
    char            pad00[0x0C];
    int             f0c, f10;           // 0x73A190, 0x73A194
    char            pad14[0x18 - 0x14];
    int             numRacers;          // 0x73A19C
    char            pad1C[0x24 - 0x1C];
    CSnapRaceRacer *racers[SNAP_MAX_RACERS];   // 0x73A1A8
    int             numLocal;           // 0x73A1C0
    int             numRemote;          // 0x73A1C4
};
extern CSnapRaceState g_snapRaceState;  // 0x0073A184

struct CSnapSession { char pad[0x70]; __int64 id; };
extern CSnapSession *g_session;         // 0x004D5370

extern int g_gameMode;                  // 0x00463AF4 (1, 3, ...)
extern int g_gameSubMode;               // 0x00463AF8 (0..3)

#endif
