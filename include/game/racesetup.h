// SRaceSetupData: which race a stage runs, that is the track, the cars and the files. It is the member CStageBase::setup
// (app/stagebase.h); src/game/eventrecords.cpp fills it from what the player chose, the series and the online snapshot change it.
#ifndef GAME_RACESETUP_H
#define GAME_RACESETUP_H

#include "core/defs.h"                  // CgsID

// A car id as the car slots take it: two words, passed by value (CgsID's layout).
struct SCarId
{
    unsigned lo;
    unsigned hi;
};

// Cleared as a whole and filled through a pointer (0x5FB20, 0x5FD30, 0x5FF80).
struct SRaceSetupData
{
    CgsID  track;                       // +0x000 (stage +0x08)
    // [0] and [1] the local players' cars, from [2] on the AI's, from [7] on those of the online opponents
    SCarId cars[12];                    // +0x008 (+0x10)
    CgsID  event;                       // +0x068 (+0x70) the event on that track
    int    colours[12];                 // +0x070 (+0x78) of the cars
    int    numLocal;                        // +0x0A0 (+0xA8) cars of local players
    int    numAIDrivers;                        // +0x0A4 (+0xAC) cars of the AI
    int    numOpponents;                // +0x0A8 (+0xB0) cars of online opponents
    char   trackPath[0x1AC - 0xAC];     // +0x0AC (+0xB4) "tracks/US/C1_V1/Gamedata.bgd"
    bool   traffic;                        // +0x1AC (+0x1B4) there is traffic (CB3Game::StartTask copies it to g_trafficActive)

    // A car's id as one number.
    __forceinline CgsID &CarId(int i) { return *(CgsID *)&cars[i]; }
};
typedef char CheckSize_SRaceSetupData[sizeof(SRaceSetupData) == 0x1B0 ? 1 : -1];

#endif
