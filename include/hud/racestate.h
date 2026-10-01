// The race state the HUD reads: racers, their progress and the track's split distances.
//
// MERGE ITEM: this belongs to the race/game code, not the HUD. Everything here is a placeholder
// layout reconstructed from the HUD's accesses (hud_004 0x503E0, hud_007 0x51650/0x51910).
#ifndef HUD_RACESTATE_H
#define HUD_RACESTATE_H

struct CRacerAI
{
    char  pad[0x4D8C];
    bool  disabled;                     // 0x4D8C
};

// Per-racer race progress, embedded at CRacer+0x10D0 (and running to the end of the racer).
struct CRaceProgress
{
    short     rank;                     // 0x000 (compared as a short; lower is further ahead)
    char      pad002[0x14 - 0x2];
    int       lap;                      // 0x014
    char      pad018[0xA0 - 0x18];
    bool      finished;                 // 0x0A0 (racer+0x1170)
    bool      retired;                  // 0x0A1 (racer+0x1171)
    char      pad0A2[0x28C - 0xA2];
    float     lapStart;                 // 0x28C distance at the start of the lap, -1 if none
    char      pad290[0x2C4 - 0x290];
    int       numLaps;                  // 0x2C4
    char      pad2C8[0x348 - 0x2C8];
    float     splitFrac;                // 0x348 fraction through the current split
    int       split;                    // 0x34C current split index
    char      pad350[0x5FC - 0x350];
    float     distanceOffset;           // 0x5FC
    char      pad600[0x850 - 0x600];
    int       kind;                     // 0x850 (racer+0x1920; 2 = AI-controlled?)
    char      pad854[0x9C8 - 0x854];
    CRacerAI *ai;                       // 0x9C8 (racer+0x1A98)
    char      pad9CC[0x1710 - 0x9CC];

    float LapDistance();                // 0x00194380 (this=ECX, ret XMM0)

    // Distance covered within the current lap, interpolated between splits.
    inline float SplitDistance();
    // Distance covered since lapStart, or 0 if there is no lap start.
    float LapProgress()
    {
        if (lapStart == -1.0f)
            return 0.0f;
        return LapDistance() - lapStart;
    }
};

// 0x27E0 bytes; the objects follow the pointer table in CRaceState.
struct CRacer
{
    char          pad0000[0x10D0];
    CRaceProgress progress;             // 0x10D0
};

struct CSplit
{
    float distance;
    float pad;
};

// At 0x0073A184.
struct CRaceState
{
    CSplit  *splits;                    // 0x00 (0x73A184)
    int      numSplits;                 // 0x04 (0x73A188)
    char     pad08[0x14 - 0x08];
    bool     pointToPoint;              // 0x14 (0x73A198) placeholder meaning
    char     pad15[0x18 - 0x15];
    int      numRacers;                 // 0x18 (0x73A19C)
    char     pad1C[0x20 - 0x1C];
    int      numHumanRacers;            // 0x20 (0x73A1A4) placeholder meaning
    CRacer  *racers[10];                // 0x24 (0x73A1A8)
    CRacer   racerPool[8];              // 0x4C (0x73A1D0)
};
extern CRaceState g_raceState;          // 0x0073A184

inline float CRaceProgress::SplitDistance()
{
    if (g_raceState.numSplits == 0)
        return 0.0f;
    float start = 0.0f;
    if (split)
        start = g_raceState.splits[split - 1].distance;
    return splitFrac * (g_raceState.splits[split].distance - start) + start;
}

// Total race distance for numLaps laps.
inline float RaceLength(int numLaps)
{
    return (float)numLaps * g_raceState.splits[g_raceState.numSplits - 1].distance;
}

// The human players' cars: 2 x 0x4AD0 at 0x0060EA00+0x59490 (vtable 0x3B1160, classes.md 4.1).
struct CPlayerCar
{
    char  pad0000[0xBC];
    float speed;                        // 0x0BC metres per second
    char  pad00C0[0x1408 - 0xC0];
    float steerRight;                   // 0x1408 (hud_003; placeholder meaning)
    float steerLeft;                    // 0x140C
    char  pad1410[0x1530 - 0x1410];
    float boost;                        // 0x1530 (hud_006: > 2 hides the prompt)
    char  pad1534[0x3A74 - 0x1534];
    float lastBoostTime;                // 0x3A74
    char  pad3A78[0x4AD0 - 0x3A78];
};
extern CPlayerCar g_playerCars[2];      // 0x00667E90
extern int        g_numPlayers;         // 0x00731F90

inline CPlayerCar *GetPlayerCar(int player)
{
    if (player < g_numPlayers)
        return &g_playerCars[player];
    return 0;
}

#endif
